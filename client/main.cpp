#include "framework/platform/socket_runtime.h"
#include "framework/net/udp_socket.h"
#include "framework/net/endpoint.h"
#include "framework/net/ack_tracker.h"
#include "protocol/binary/protocol_constants.h"
#include "protocol/binary/messages.h"
#include "protocol/binary/byte_writer.h"
#include "protocol/binary/byte_reader.h"
#include "framework/replication/snapshot.h"
#include "framework/replication/snapshot_codec.h"

#include <iostream>
#include <cstdlib>
#include <array>
#include <chrono>
#include <vector>
#include <random>
#include <cmath>

using namespace zephyr;

struct ClientState {
    net::UdpSocket socket;
    net::Endpoint server_ep;
    std::uint32_t session_id = 0;
    std::uint32_t player_entity = 0;
    std::uint16_t send_sequence = 0;
    std::uint16_t input_sequence = 0;
    std::uint32_t client_tick = 0;
    net::AckTracker ack_tracker;
    replication::SnapshotHistory snapshot_history;
    bool connected = false;
    std::mt19937 rng{std::random_device{}()};

    // Movement state
    float pos_x = 0.0f, pos_y = 0.0f;
    std::int8_t current_mx = 0, current_my = 0;
    int move_timer = 0;

    // Shooting
    std::uint16_t shot_sequence = 0;
    int fire_timer = 120;  // fire every ~2 seconds

    // Stats
    int snapshot_count = 0;
    int hit_count = 0;
    int miss_count = 0;
    std::chrono::steady_clock::time_point start_time;
};

void send_connect_request(ClientState& state) {
    std::array<std::byte, net::kMaxDatagramBytes> buffer{};
    protocol::ByteWriter writer(buffer);

    protocol::PacketHeader header{};
    header.packet_sequence = state.send_sequence++;
    header.payload_bytes = protocol::MessageFrame::header_size;

    writer.write_header(header);
    protocol::MessageFrame frame{};
    frame.message_type = static_cast<std::uint8_t>(protocol::MessageType::ConnectRequest);
    writer.write_frame(frame);

    std::size_t sent = 0;
    state.socket.send_to(state.server_ep, writer.data(), sent);
}

void send_input(ClientState& state) {
    std::array<std::byte, net::kMaxDatagramBytes> buffer{};
    protocol::ByteWriter writer(buffer);

    protocol::PacketHeader header{};
    header.session_id = state.session_id;
    header.packet_sequence = state.send_sequence++;
    header.ack_sequence = state.ack_tracker.latest_received();
    header.ack_bits = state.ack_tracker.ack_bits();
    header.sender_tick = state.client_tick;

    // Build InputBundle body
    std::array<std::byte, 256> body{};
    protocol::ByteWriter bw(body);
    bw.write_u32(state.client_tick);     // latest_client_tick
    bw.write_u16(0);                      // latest_snapshot_ack
    bw.write_u8(1);                       // command_count = 1

    // Single input command
    bw.write_u16(state.input_sequence++);
    bw.write_u32(state.client_tick);
    std::uint8_t mx = static_cast<std::uint8_t>(static_cast<int>(state.current_mx));
    std::uint8_t my = static_cast<std::uint8_t>(static_cast<int>(state.current_my));
    bw.write_u8(mx);
    bw.write_u8(my);
    bw.write_u16(0);   // aim_angle
    bw.write_u16(0);   // buttons

    protocol::MessageFrame frame{};
    frame.message_type = static_cast<std::uint8_t>(protocol::MessageType::InputBundle);
    frame.body_bytes = static_cast<std::uint16_t>(bw.written());

    header.payload_bytes = static_cast<std::uint16_t>(
        protocol::MessageFrame::header_size + bw.written());

    writer.write_header(header);
    writer.write_frame(frame);
    writer.write_bytes(bw.data());

    std::size_t sent = 0;
    state.socket.send_to(state.server_ep, writer.data(), sent);
}

void send_fire_command(ClientState& state) {
    std::array<std::byte, net::kMaxDatagramBytes> buffer{};
    protocol::ByteWriter writer(buffer);

    protocol::PacketHeader header{};
    header.session_id = state.session_id;
    header.packet_sequence = state.send_sequence++;
    header.ack_sequence = state.ack_tracker.latest_received();
    header.ack_bits = state.ack_tracker.ack_bits();
    header.sender_tick = state.client_tick;

    // Build FireCommand body
    std::array<std::byte, 64> body{};
    protocol::ByteWriter bw(body);
    bw.write_u16(state.input_sequence - 1);  // input_sequence
    bw.write_u32(state.client_tick);
    bw.write_u16(1);      // weapon_id
    bw.write_u16(32768);  // aim_angle (east)
    bw.write_u16(state.shot_sequence++);

    protocol::MessageFrame frame{};
    frame.message_type = static_cast<std::uint8_t>(protocol::MessageType::FireCommand);
    frame.body_bytes = static_cast<std::uint16_t>(bw.written());

    header.payload_bytes = static_cast<std::uint16_t>(
        protocol::MessageFrame::header_size + bw.written());

    writer.write_header(header);
    writer.write_frame(frame);
    writer.write_bytes(bw.data());

    std::size_t sent = 0;
    state.socket.send_to(state.server_ep, writer.data(), sent);
}

void update_movement(ClientState& state) {
    // Random walk: change direction every ~60 ticks (1 second)
    if (--state.move_timer <= 0) {
        std::uniform_int_distribution<int> dist(-127, 127);
        state.current_mx = static_cast<std::int8_t>(dist(state.rng));
        state.current_my = static_cast<std::int8_t>(dist(state.rng));
        state.move_timer = 60;
    }
}

void process_packet(ClientState& state, std::span<std::byte> data, std::size_t len) {
    if (len < protocol::kPacketHeaderSize) return;

    protocol::ByteReader reader(std::span<const std::byte>(data.data(), len));
    protocol::PacketHeader header{};
    if (!reader.read_header(header)) return;
    if (header.magic != protocol::kProtocolMagic) return;

    state.ack_tracker.record_received(header.packet_sequence);

    std::size_t payload_end = reader.position() + header.payload_bytes;
    while (reader.position() < payload_end) {
        protocol::MessageFrame frame{};
        if (!reader.read_frame(frame)) break;
        if (frame.body_bytes > (payload_end - reader.position())) break;

        std::size_t body_start = reader.position();
        auto msg_type = static_cast<protocol::MessageType>(frame.message_type);

        if (msg_type == protocol::MessageType::ServerEvent && frame.body_bytes >= 13) {
            std::uint32_t event_type = 0, target_entity = 0, rewind_tick = 0;
            std::uint8_t hit = 0;
            reader.read_u32(event_type);
            reader.read_u32(target_entity);
            reader.read_u8(hit);
            reader.read_u32(rewind_tick);
            if (hit) {
                ++state.hit_count;
                std::cout << "[client] HIT! target=" << target_entity
                          << " rew=" << rewind_tick << "\n";
            } else {
                ++state.miss_count;
                std::cout << "[client] miss\n";
            }
        } else if (msg_type == protocol::MessageType::ConnectAccept && frame.body_bytes >= 8) {
            reader.read_u32(state.session_id);
            reader.read_u32(state.player_entity);
            state.connected = true;
            std::cout << "[client] connected session=" << state.session_id
                      << " entity=" << state.player_entity << "\n";
        } else if (msg_type == protocol::MessageType::Snapshot) {
            // Peek at snapshot_id and baseline_id to route full vs delta
            if (reader.remaining() < 4) break;
            std::uint16_t snap_id = 0, base_id = 0;
            if (!reader.read_u16(snap_id) || !reader.read_u16(base_id)) break;
            // Put them back: we need a 4-byte peek, but ByteReader has no peek.
            // Instead, reconstruct the snapshot data prefixed:
            // Use a temp buffer with snap_id + base_id + remaining body

            replication::Snapshot snap;
            snap.snapshot_id = snap_id;
            snap.baseline_id = base_id;
            bool decoded = false;
            if (base_id == 0xFFFF) {
                // Full snapshot — read remaining fields
                if (replication::decode_snapshot_full_body(reader, snap)) decoded = true;
            } else {
                const auto* baseline = state.snapshot_history.find(base_id);
                if (baseline) {
                    if (replication::decode_snapshot_delta_body(reader, snap, *baseline)) decoded = true;
                }
            }

            if (decoded) {
                state.snapshot_history.push(snap);
                ++state.snapshot_count;
                if (state.snapshot_count % 20 == 0) {
                    std::cout << "[client] snapshot #" << state.snapshot_count
                              << " tick=" << snap.server_tick
                              << " entities=" << snap.entities.size();
                    // Show first few entity positions
                    for (std::size_t i = 0; i < snap.entities.size() && i < 3; ++i) {
                        const auto& e = snap.entities[i];
                        std::cout << " [e" << e.entity_id
                                  << " pos=(" << e.position_x << "," << e.position_y << ")"
                                  << " vel=(" << e.velocity_x << "," << e.velocity_y << ")";
                    }
                    std::cout << "\n";
                }
                // Track our own position
                for (const auto& e : snap.entities) {
                    if (e.entity_id == state.player_entity) {
                        state.pos_x = e.position_x;
                        state.pos_y = e.position_y;
                    }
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
    std::cout << "ZephyrSync Test Client v0.2.0\n";

    auto rt_result = platform::SocketRuntime::create();
    if (rt_result.is_err()) {
        const auto& err = rt_result.error();
        std::cerr << "Failed to initialize socket runtime: "
                  << err.message << " (code=" << err.code << ")\n";
        return EXIT_FAILURE;
    }
    auto runtime = std::move(rt_result.value());
    ClientState state;
    state.start_time = std::chrono::steady_clock::now();

    auto err = state.socket.create();
    if (err != net::SocketError::None) {
        std::cerr << "Failed to create socket\n";
        return EXIT_FAILURE;
    }

    net::Endpoint local(0);
    state.socket.bind(local);
    state.server_ep = net::Endpoint("127.0.0.1", 27020);
    std::cout << "Connecting to 127.0.0.1:27020...\n";

    send_connect_request(state);

    auto start = std::chrono::steady_clock::now();
    constexpr auto kDuration = std::chrono::seconds(20);
    constexpr auto kInputIntervalNs = 16'666'667LL;  // ~60Hz
    auto last_input_time = start;
    std::array<std::byte, net::kMaxDatagramBytes> recv_buf{};

    while (std::chrono::steady_clock::now() - start < kDuration) {
        auto now = std::chrono::steady_clock::now();
        auto since_input = std::chrono::duration_cast<std::chrono::nanoseconds>(
            now - last_input_time).count();

        if (state.connected && since_input >= kInputIntervalNs) {
            update_movement(state);
            send_input(state);
            ++state.client_tick;
            last_input_time = now;

            if (--state.fire_timer <= 0) {
                send_fire_command(state);
                state.fire_timer = 120;  // every 2 seconds
            }
        }

        if (state.socket.poll_read(1)) {
            net::Endpoint src;
            std::size_t received = 0;
            err = state.socket.recv_from(recv_buf, src, received);
            if (err == net::SocketError::None && received > 0) {
                process_packet(state, recv_buf, received);
            }
        }
    }

    auto elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - state.start_time).count();
    std::cout << "\n--- Summary ---\n";
    std::cout << "Duration: " << elapsed << "s\n";
    std::cout << "Snapshots received: " << state.snapshot_count << "\n";
    std::cout << "Snapshot rate: " << (state.snapshot_count / elapsed) << " Hz\n";
    std::cout << "Hits: " << state.hit_count << " Misses: " << state.miss_count << "\n";
    std::cout << "Final position: (" << state.pos_x << ", " << state.pos_y << ")\n";

    return EXIT_SUCCESS;
}
