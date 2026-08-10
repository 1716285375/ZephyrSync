#include "framework/platform/socket/socket_runtime.h"
#include "framework/net/udp_socket.h"
#include "framework/platform/socket/endpoint.h"
#include "framework/net/ack_tracker.h"
#include "protocol/binary/protocol_constants.h"
#include "protocol/binary/messages.h"
#include "protocol/binary/byte_writer.h"
#include "protocol/binary/byte_reader.h"
#include "framework/simulation/world.h"
#include "framework/simulation/input_command.h"
#include "framework/replication/snapshot.h"
#include "framework/replication/snapshot_codec.h"
#include "framework/aoi/uniform_grid.h"
#include "framework/aoi/interest_manager.h"
#include "framework/aoi/bandwidth_budget.h"
#include "framework/lag_compensation/history_buffer.h"
#include "framework/lag_compensation/hit_detection.h"
#include "framework/lag_compensation/tick_mapper.h"

#include <iostream>
#include <cstdlib>
#include <cstring>
#include <array>
#include <unordered_map>
#include <chrono>
#include <random>

using namespace zephyr;

constexpr int kPollTimeoutMs = 1;
constexpr int kMaxClients = 64;
constexpr int kSnapshotIntervalTicks = 3;
constexpr int kKeyframeIntervalTicks = 120;
constexpr int kAoiUpdateIntervalTicks = 3;  // 20Hz AOI updates

using EntityHistory = combat::HistoryBuffer<32>;

struct ClientSession {
    net::Endpoint endpoint;
    simulation::EntityId player_entity = simulation::kInvalidEntityId;
    std::uint32_t session_id = 0;
    std::uint16_t next_send_sequence = 0;
    net::AckTracker ack_tracker;
    replication::SnapshotHistory snapshot_history;
    aoi::BandwidthBudget bandwidth_budget;
    combat::TickMapper tick_mapper;
    std::chrono::steady_clock::time_point last_recv_time;
    std::uint16_t last_shot_sequence = 0xFFFF;
    int ticks_since_keyframe = 0;
    int ticks_since_budget_reset = 0;
    bool connected = false;
};

struct ServerState {
    net::UdpSocket socket;
    simulation::World world;
    aoi::UniformGrid grid;
    aoi::InterestManager interest_mgr;
    std::unordered_map<std::uint32_t, ClientSession> sessions;
    std::unordered_map<simulation::EntityId, EntityHistory> entity_histories;
    std::mt19937 rng{std::random_device{}()};
    std::uint32_t server_tick = 0;
    std::uint16_t next_snapshot_id = 0;

    ServerState() : interest_mgr(grid, aoi::GridConfig{}) {}
};

std::uint32_t allocate_session_id(ServerState& state) {
    std::uniform_int_distribution<std::uint32_t> dist(1, 0xFFFFFFFF);
    std::uint32_t id;
    do { id = dist(state.rng); } while (state.sessions.contains(id));
    return id;
}

void send_packet(ServerState& state, ClientSession& session,
                 std::span<const std::byte> payload) {
    std::array<std::byte, net::kMaxDatagramBytes> buffer{};
    protocol::ByteWriter writer(buffer);

    protocol::PacketHeader header{};
    header.session_id = session.session_id;
    header.packet_sequence = session.next_send_sequence++;
    header.ack_sequence = session.ack_tracker.latest_received();
    header.ack_bits = session.ack_tracker.ack_bits();
    header.sender_tick = state.server_tick;
    header.payload_bytes = static_cast<std::uint16_t>(payload.size());

    writer.write_header(header);
    writer.write_bytes(payload);

    std::size_t sent = 0;
    [[maybe_unused]] auto sr = state.socket.send_to(session.endpoint, writer.data());
}

void send_connect_accept(ServerState& state, ClientSession& session) {
    std::array<std::byte, 64> body{};
    protocol::ByteWriter writer(body);
    protocol::MessageFrame frame{};
    frame.message_type = static_cast<std::uint8_t>(protocol::MessageType::ConnectAccept);
    frame.body_bytes = 8;
    writer.write_frame(frame);
    writer.write_u32(session.session_id);
    writer.write_u32(session.player_entity);
    send_packet(state, session, writer.data());
}

replication::SnapshotEntity entity_to_snapshot(const simulation::Entity& entity) {
    replication::SnapshotEntity se{};
    se.entity_id    = entity.id;
    se.prefab_id    = 1;
    se.position_x   = entity.position.x;
    se.position_y   = entity.position.y;
    se.velocity_x   = entity.velocity.x;
    se.velocity_y   = entity.velocity.y;
    se.rotation_deg = entity.rotation;
    se.health       = entity.health;
    return se;
}

replication::Snapshot build_snapshot_for_client(ServerState& state, ClientSession& session,
                                                  const aoi::InterestResult& interest) {
    replication::Snapshot snap{};
    snap.snapshot_id = state.next_snapshot_id;
    snap.baseline_id = 0xFFFF;
    snap.server_tick = state.server_tick;

    // Always include player's own entity
    auto* player_ent = state.world.get_entity(session.player_entity);
    if (player_ent && player_ent->active) {
        replication::SnapshotEntity se{};
        se.entity_id    = player_ent->id;
        se.prefab_id    = 1;
        se.position_x   = player_ent->position.x;
        se.position_y   = player_ent->position.y;
        se.velocity_x   = player_ent->velocity.x;
        se.velocity_y   = player_ent->velocity.y;
        se.rotation_deg = player_ent->rotation;
        se.health       = player_ent->health;
        snap.entities.push_back(se);
    }

    // Add visible entities with bandwidth budget
    for (auto eid : interest.stayed) {
        if (eid == session.player_entity) continue;
        auto* ent = state.world.get_entity(eid);
        if (!ent || !ent->active) continue;
        snap.entities.push_back(entity_to_snapshot(*ent));
    }
    for (auto eid : interest.entered) {
        if (eid == session.player_entity) continue;
        auto* ent = state.world.get_entity(eid);
        if (!ent || !ent->active) continue;
        snap.entities.push_back(entity_to_snapshot(*ent));
    }
    return snap;
}

void send_snapshot_to_client(ServerState& state, ClientSession& session,
                             const replication::Snapshot& snap, bool force_keyframe) {
    std::array<std::byte, net::kMaxDatagramBytes> body{};
    protocol::ByteWriter writer(body);
    protocol::MessageFrame frame{};
    frame.message_type = static_cast<std::uint8_t>(protocol::MessageType::Snapshot);
    writer.write_frame(frame);
    std::size_t body_start = writer.written();

    bool use_delta = !force_keyframe && !session.snapshot_history.empty();
    bool ok = false;
    if (use_delta) {
        ok = replication::encode_snapshot_delta(snap, session.snapshot_history.back(), writer);
    } else {
        ok = replication::encode_snapshot_full(snap, writer);
    }
    if (!ok) return;

    std::size_t body_end = writer.written();
    std::uint16_t body_len = static_cast<std::uint16_t>(body_end - body_start);

    std::array<std::byte, net::kMaxDatagramBytes> patched{};
    protocol::ByteWriter pw(patched);
    frame.body_bytes = body_len;
    pw.write_frame(frame);
    std::memcpy(patched.data() + pw.written(), body.data() + body_start, body_len);

    send_packet(state, session,
                std::span<const std::byte>(patched.data(),
                                           body_len + protocol::MessageFrame::header_size));
}

void broadcast_snapshot(ServerState& state) {
    state.next_snapshot_id++;

    // Sync entity positions to grid
    for (const auto& [id, entity] : state.world.entities()) {
        if (!entity.active) continue;
        state.grid.update_entity(entity.id, entity.position.x, entity.position.y);
    }

    // Compute AOI interest for each player
    for (auto& [sid, session] : state.sessions) {
        if (!session.connected) continue;

        auto* ent = state.world.get_entity(session.player_entity);
        if (!ent) continue;

        state.interest_mgr.update(session.player_entity,
                                  ent->position.x, ent->position.y);
        auto interest = state.interest_mgr.compute(session.player_entity);

        auto snap = build_snapshot_for_client(state, session, interest);

        ++session.ticks_since_keyframe;
        bool force_keyframe = session.ticks_since_keyframe >= kKeyframeIntervalTicks;

        send_snapshot_to_client(state, session, snap, force_keyframe);

        if (force_keyframe) session.ticks_since_keyframe = 0;
        session.snapshot_history.push(snap);

        // Reset bandwidth budget periodically
        ++session.ticks_since_budget_reset;
        if (session.ticks_since_budget_reset >= 60) {  // ~1s
            session.bandwidth_budget.reset();
            session.ticks_since_budget_reset = 0;
        }
    }
}

void handle_connect_request(ServerState& state, const net::Endpoint& src,
                            [[maybe_unused]] protocol::ByteReader& reader) {
    if (state.sessions.size() >= kMaxClients) return;

    auto entity_id = state.world.spawn_player();
    auto session_id = allocate_session_id(state);

    auto& session = state.sessions[session_id];
    session.endpoint = src;
    session.session_id = session_id;
    session.player_entity = entity_id;
    session.last_recv_time = std::chrono::steady_clock::now();

    send_connect_accept(state, session);
    session.connected = true;

    std::cout << "[server] client connected session=" << session_id
              << " entity=" << entity_id << " from=" << src.ip_str() << "\n";
}

void send_server_event(ServerState& state, ClientSession& session,
                       std::uint32_t event_type, std::uint32_t target_entity,
                       bool hit, std::uint32_t rewind_tick) {
    std::array<std::byte, 128> body{};
    protocol::ByteWriter writer(body);
    protocol::MessageFrame frame{};
    frame.message_type = static_cast<std::uint8_t>(protocol::MessageType::ServerEvent);
    frame.body_bytes = 13;
    writer.write_frame(frame);
    writer.write_u32(event_type);
    writer.write_u32(target_entity);
    writer.write_u8(hit ? 1 : 0);
    writer.write_u32(rewind_tick);
    send_packet(state, session, writer.data());
}

void handle_fire_command(ServerState& state, ClientSession& session,
                         protocol::ByteReader& reader) {
    combat::FireCommand cmd{};
    if (!reader.read_u16(cmd.input_sequence)) return;
    if (!reader.read_u32(cmd.client_tick)) return;
    if (!reader.read_u16(cmd.weapon_id)) return;
    if (!reader.read_u16(cmd.aim_angle)) return;
    if (!reader.read_u16(cmd.shot_sequence)) return;

    // Validate
    if (cmd.shot_sequence == session.last_shot_sequence) return;
    session.last_shot_sequence = cmd.shot_sequence;

    // Estimate the server tick the client was aiming at
    session.tick_mapper.update_from_rtt(cmd.client_tick, state.server_tick, 50.0f);
    auto rewind_tick = session.tick_mapper.estimate_server_tick(cmd.client_tick);

    // Clamp to max rewind window
    if (rewind_tick + combat::kMaxRewindTicks < state.server_tick) {
        rewind_tick = state.server_tick - combat::kMaxRewindTicks;
    }

    // Get shooter position from history
    auto* player_ent = state.world.get_entity(session.player_entity);
    if (!player_ent) return;

    float origin_x = player_ent->position.x;
    float origin_y = player_ent->position.y;

    // Check hit against all other entities
    combat::HitResult best_hit{};
    best_hit.hit_distance = 9999.0f;

    for (const auto& [eid, entity] : state.world.entities()) {
        if (eid == session.player_entity || !entity.active) continue;

        auto history_it = state.entity_histories.find(eid);
        if (history_it == state.entity_histories.end()) continue;

        auto hit = combat::detect_hit(
            cmd, rewind_tick, origin_x, origin_y, history_it->second);

        if (hit.hit && hit.hit_distance < best_hit.hit_distance) {
            best_hit = hit;
            best_hit.target_entity = eid;
        }
    }

    if (best_hit.hit) {
        std::cout << "[server] HIT! shooter=" << session.player_entity
                  << " target=" << best_hit.target_entity
                  << " dist=" << best_hit.hit_distance
                  << " rewind_tick=" << rewind_tick << "\n";

        // Apply damage
        auto* target = state.world.get_entity(best_hit.target_entity);
        if (target) {
            if (target->health > 10) target->health -= 10;
            else target->active = false;
        }
    }

    send_server_event(state, session, 1, best_hit.target_entity,
                      best_hit.hit, rewind_tick);
}

void handle_input_bundle(ServerState& state, ClientSession& session,
                         protocol::ByteReader& reader) {
    std::uint32_t latest_client_tick = 0;
    std::uint16_t latest_snapshot_ack = 0;
    std::uint8_t command_count = 0;

    if (!reader.read_u32(latest_client_tick)) return;
    if (!reader.read_u16(latest_snapshot_ack)) return;
    if (!reader.read_u8(command_count)) return;

    for (std::uint8_t i = 0; i < command_count && i < 4; ++i) {
        simulation::InputCommand cmd{};
        std::uint16_t seq = 0;
        std::uint32_t ct = 0;
        std::uint8_t mx = 0, my = 0;
        std::uint16_t aim = 0;
        std::uint16_t btns = 0;

        // Single input frame
        if (!reader.read_u16(seq)) return;
        if (!reader.read_u32(ct)) return;
        if (!reader.read_u8(mx)) return;
        if (!reader.read_u8(my)) return;
        if (!reader.read_u16(aim)) return;
        if (!reader.read_u16(btns)) return;

        cmd.input_sequence = seq;
        cmd.client_tick = ct;
        cmd.move_x = static_cast<std::int8_t>(mx);
        cmd.move_y = static_cast<std::int8_t>(my);
        cmd.aim_angle = aim;
        cmd.buttons = btns;

        state.world.apply_input(session.player_entity, cmd);
    }
}

void process_packet(ServerState& state, const net::Endpoint& src,
                    std::span<std::byte> data, std::size_t len) {
    if (len < protocol::kPacketHeaderSize) return;

    protocol::ByteReader reader(std::span<const std::byte>(data.data(), len));
    protocol::PacketHeader header{};
    if (!reader.read_header(header)) return;
    if (header.magic != protocol::kProtocolMagic) return;
    if (header.protocol_version != protocol::kProtocolVersion) return;
    if (header.payload_bytes > reader.remaining()) return;

    if (header.session_id != 0) {
        auto it = state.sessions.find(header.session_id);
        if (it != state.sessions.end()) {
            it->second.ack_tracker.record_received(header.packet_sequence);
            it->second.last_recv_time = std::chrono::steady_clock::now();
        }
    }

    std::size_t payload_end = reader.position() + header.payload_bytes;
    while (reader.position() < payload_end) {
        protocol::MessageFrame frame{};
        if (!reader.read_frame(frame)) break;
        if (frame.body_bytes > (payload_end - reader.position())) break;

        std::size_t body_start = reader.position();
        auto msg_type = static_cast<protocol::MessageType>(frame.message_type);

        if (msg_type == protocol::MessageType::ConnectRequest) {
            handle_connect_request(state, src, reader);
        } else if (msg_type == protocol::MessageType::InputBundle) {
            if (header.session_id != 0) {
                auto it = state.sessions.find(header.session_id);
                if (it != state.sessions.end() && it->second.connected) {
                    handle_input_bundle(state, it->second, reader);
                }
            }
        } else if (msg_type == protocol::MessageType::FireCommand) {
            if (header.session_id != 0) {
                auto it = state.sessions.find(header.session_id);
                if (it != state.sessions.end() && it->second.connected) {
                    handle_fire_command(state, it->second, reader);
                }
            }
        }

        std::size_t advanced = reader.position() - body_start;
        if (advanced < frame.body_bytes) {
            reader.skip(frame.body_bytes - advanced);
        }
    }
}

int main() {
    std::cout << "ZephyrSync Server v0.2.0\n";

    auto rt_result = platform::SocketRuntime::create();
    if (rt_result.is_err()) {
        const auto& err = rt_result.error();
        std::cerr << "Failed to initialize socket runtime: "
                  << err.message << " (code=" << err.code << ")\n";
        return EXIT_FAILURE;
    }
    auto runtime = std::move(rt_result.value());
    ServerState state;

    auto r = state.socket.create();
    if (r.is_err()) {
        std::cerr << "Failed to create socket: "
                  << r.error().message << "\n";
        return EXIT_FAILURE;
    }

    net::Endpoint bind_ep("0.0.0.0", 27020);
    r = state.socket.bind(bind_ep);
    if (r.is_err()) {
        std::cerr << "Failed to bind port 27020: "
                  << r.error().message << "\n";
        return EXIT_FAILURE;
    }

    std::cout << "Server listening on 0.0.0.0:27020\n";

    using Clock = std::chrono::steady_clock;
    auto previous = Clock::now();
    std::int64_t accumulator_ns = 0;
    constexpr std::int64_t kTickIntervalNs = 16'666'667;  // 1/60 s
    constexpr int kMaxCatchupTicks = 4;

    std::array<std::byte, net::kMaxDatagramBytes> recv_buffer{};
    auto last_stats = Clock::now();

    while (true) {
        auto now = Clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(now - previous).count();
        previous = now;
        accumulator_ns += elapsed;

        // Poll for incoming packets
        if (state.socket.poll_read(kPollTimeoutMs)) {
            net::Endpoint src;
            auto rr = state.socket.recv_from(recv_buffer, src);
            if (rr.is_ok() && rr.value() > 0) {
                process_packet(state, src, recv_buffer, rr.value());
            }
        }

        // Fixed timestep simulation
        int catch_up_ticks = 0;
        while (accumulator_ns >= kTickIntervalNs && catch_up_ticks < kMaxCatchupTicks) {
            state.world.simulate_tick();

            // Save entity history for lag compensation
            for (const auto& [eid, entity] : state.world.entities()) {
                if (!entity.active) continue;
                combat::HistoricalState hs{};
                hs.server_tick = state.server_tick;
                hs.position_x = entity.position.x;
                hs.position_y = entity.position.y;
                hs.rotation_deg = entity.rotation;
                hs.active = entity.active;
                state.entity_histories[eid].push(hs);
            }

            if (state.server_tick % kSnapshotIntervalTicks == 0) {
                broadcast_snapshot(state);
            }

            ++state.server_tick;
            accumulator_ns -= kTickIntervalNs;
            ++catch_up_ticks;
        }

        if (catch_up_ticks == kMaxCatchupTicks && accumulator_ns >= kTickIntervalNs) {
            accumulator_ns = std::min(accumulator_ns, kTickIntervalNs * kMaxCatchupTicks);
        }

        // Periodic stats
        if (now - last_stats > std::chrono::seconds(5)) {
            int connected = 0;
            for (const auto& [id, s] : state.sessions) {
                if (s.connected) ++connected;
            }
            std::cout << "[server] tick=" << state.server_tick
                      << " entities=" << state.world.entity_count()
                      << " clients=" << connected << "\n";
            last_stats = now;
        }
    }
}
