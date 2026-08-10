#include "framework/platform/socket_runtime.h"
#include "framework/net/udp_socket.h"
#include "framework/net/endpoint.h"
#include "framework/net/network_impairment.h"
#include "framework/net/ack_tracker.h"
#include "protocol/binary/protocol_constants.h"
#include "protocol/binary/messages.h"
#include "protocol/binary/byte_writer.h"
#include "protocol/binary/byte_reader.h"
#include "framework/replication/snapshot.h"
#include "framework/replication/snapshot_codec.h"
#include "framework/metrics/csv_writer.h"
#include "framework/metrics/stats.h"

#include <iostream>
#include <cstdlib>
#include <array>
#include <chrono>
#include <vector>
#include <random>
#include <cstring>

using namespace zephyr;

struct BotConfig {
    std::string host = "127.0.0.1";
    int port = 27020;
    int client_count = 50;
    int duration_seconds = 60;
    float latency_ms = 50.0f;
    float jitter_ms = 10.0f;
    float packet_loss = 0.02f;
    std::uint32_t seed = 42;
};

struct BotClient {
    net::UdpSocket socket;
    net::NetworkImpairment impairment;
    net::Endpoint server_ep;
    std::uint32_t session_id = 0;
    std::uint32_t player_entity = 0;
    std::uint16_t send_sequence = 0;
    std::uint16_t input_sequence = 0;
    std::uint32_t client_tick = 0;
    net::AckTracker ack_tracker;
    bool connected = false;
    std::mt19937 rng;

    std::int8_t move_x = 0;
    std::int8_t move_y = 0;
    int move_timer = 0;

    int snapshots_received = 0;
};

BotConfig parse_args(int argc, char* argv[]) {
    BotConfig cfg;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--host" && i + 1 < argc) cfg.host = argv[++i];
        else if (arg == "--port" && i + 1 < argc) cfg.port = std::stoi(argv[++i]);
        else if (arg == "--clients" && i + 1 < argc) cfg.client_count = std::stoi(argv[++i]);
        else if (arg == "--duration" && i + 1 < argc) cfg.duration_seconds = std::stoi(argv[++i]);
        else if (arg == "--latency" && i + 1 < argc) cfg.latency_ms = std::stof(argv[++i]);
        else if (arg == "--jitter" && i + 1 < argc) cfg.jitter_ms = std::stof(argv[++i]);
        else if (arg == "--packet-loss" && i + 1 < argc) cfg.packet_loss = std::stof(argv[++i]);
        else if (arg == "--seed" && i + 1 < argc) cfg.seed = static_cast<std::uint32_t>(std::stoul(argv[++i]));
    }
    return cfg;
}

void send_connect(BotClient& bot) {
    std::array<std::byte, net::kMaxDatagramBytes> buf{};
    protocol::ByteWriter writer(buf);
    protocol::PacketHeader hdr{};
    hdr.packet_sequence = bot.send_sequence++;
    hdr.payload_bytes = protocol::MessageFrame::header_size;
    writer.write_header(hdr);
    protocol::MessageFrame frame{};
    frame.message_type = static_cast<std::uint8_t>(protocol::MessageType::ConnectRequest);
    writer.write_frame(frame);
    bot.impairment.send(writer.data());
}

void send_input(BotClient& bot) {
    std::array<std::byte, net::kMaxDatagramBytes> buf{};
    protocol::ByteWriter writer(buf);
    protocol::PacketHeader hdr{};
    hdr.session_id = bot.session_id;
    hdr.packet_sequence = bot.send_sequence++;
    hdr.ack_sequence = bot.ack_tracker.latest_received();
    hdr.ack_bits = bot.ack_tracker.ack_bits();
    hdr.sender_tick = bot.client_tick;

    std::array<std::byte, 128> body{};
    protocol::ByteWriter bw(body);
    bw.write_u32(bot.client_tick);
    bw.write_u16(0);
    bw.write_u8(1);
    bw.write_u16(bot.input_sequence++);
    bw.write_u32(bot.client_tick);
    bw.write_u8(static_cast<std::uint8_t>(bot.move_x));
    bw.write_u8(static_cast<std::uint8_t>(bot.move_y));
    bw.write_u16(0);
    bw.write_u16(0);

    protocol::MessageFrame frame{};
    frame.message_type = static_cast<std::uint8_t>(protocol::MessageType::InputBundle);
    frame.body_bytes = static_cast<std::uint16_t>(bw.written());
    hdr.payload_bytes = static_cast<std::uint16_t>(protocol::MessageFrame::header_size + bw.written());

    writer.write_header(hdr);
    writer.write_frame(frame);
    writer.write_bytes(bw.data());
    bot.impairment.send(writer.data());
}

void process_packet(BotClient& bot, std::span<std::byte> data, std::size_t len) {
    if (len < protocol::kPacketHeaderSize) return;
    protocol::ByteReader reader(std::span<const std::byte>(data.data(), len));
    protocol::PacketHeader hdr{};
    if (!reader.read_header(hdr)) return;
    if (hdr.magic != protocol::kProtocolMagic) return;

    bot.ack_tracker.record_received(hdr.packet_sequence);

    std::size_t end = reader.position() + hdr.payload_bytes;
    while (reader.position() < end) {
        protocol::MessageFrame frame{};
        if (!reader.read_frame(frame)) break;
        if (frame.body_bytes > (end - reader.position())) break;

        std::size_t body_start = reader.position();
        auto msg = static_cast<protocol::MessageType>(frame.message_type);

        if (msg == protocol::MessageType::ConnectAccept && frame.body_bytes >= 8) {
            reader.read_u32(bot.session_id);
            reader.read_u32(bot.player_entity);
            bot.connected = true;
        } else if (msg == protocol::MessageType::Snapshot) {
            if (reader.remaining() >= 4) {
                std::uint16_t snap_id=0, base_id=0;
                reader.read_u16(snap_id);
                reader.read_u16(base_id);
                replication::Snapshot snap;
                snap.snapshot_id = snap_id;
                snap.baseline_id = base_id;
                if (base_id == 0xFFFF) {
                    replication::decode_snapshot_full_body(reader, snap);
                }
                ++bot.snapshots_received;
            }
        }

        std::size_t adv = reader.position() - body_start;
        if (adv < frame.body_bytes) reader.skip(frame.body_bytes - adv);
    }
}

void update_movement(BotClient& bot) {
    if (--bot.move_timer <= 0) {
        std::uniform_int_distribution<int> dist(-127, 127);
        bot.move_x = static_cast<std::int8_t>(dist(bot.rng));
        bot.move_y = static_cast<std::int8_t>(dist(bot.rng));
        bot.move_timer = 60 + std::uniform_int_distribution<int>(0, 30)(bot.rng);
    }
}

int main(int argc, char* argv[]) {
    auto cfg = parse_args(argc, argv);
    std::cout << "ZephyrSync Bot v0.1.0\n";
    std::cout << "Clients: " << cfg.client_count
              << " Duration: " << cfg.duration_seconds << "s"
              << " Latency: " << cfg.latency_ms << "ms"
              << " Jitter: " << cfg.jitter_ms << "ms"
              << " Loss: " << (cfg.packet_loss * 100) << "%"
              << " Seed: " << cfg.seed << "\n";

    auto rt_result = platform::SocketRuntime::create();
    if (rt_result.is_err()) {
        const auto& err = rt_result.error();
        std::cerr << "Failed to initialize socket runtime: "
                  << err.message << " (code=" << err.code << ")\n";
        return EXIT_FAILURE;
    }
    auto runtime = std::move(rt_result.value());

    std::vector<BotClient> bots;
    bots.reserve(cfg.client_count);

    net::ImpairmentConfig imp_cfg{};
    imp_cfg.latency_ms = cfg.latency_ms;
    imp_cfg.jitter_ms = cfg.jitter_ms;
    imp_cfg.packet_loss = cfg.packet_loss;
    imp_cfg.seed = cfg.seed;

    // Create bots
    for (int i = 0; i < cfg.client_count; ++i) {
        auto bot_cfg = imp_cfg;
        bot_cfg.seed = cfg.seed + static_cast<std::uint32_t>(i);

        BotClient bot{};
        bot.impairment = net::NetworkImpairment(bot_cfg);
        bot.rng.seed(bot_cfg.seed);
        auto err = bot.socket.create();
        if (err != net::SocketError::None) {
            std::cerr << "Bot " << i << ": socket create failed\n";
            continue;
        }
        net::Endpoint local(0);
        bot.socket.bind(local);
        bot.server_ep = net::Endpoint(cfg.host.c_str(),
            static_cast<std::uint16_t>(cfg.port));
        bot.move_timer = std::uniform_int_distribution<int>(0, 60)(bot.rng);
        bots.push_back(std::move(bot));
    }
    std::cout << bots.size() << " bots created\n";

    // Send initial connect requests
    for (auto& bot : bots) send_connect(bot);
    std::cout << "Connect requests sent\n";

    using Clock = std::chrono::steady_clock;
    auto start = Clock::now();
    auto end_time = start + std::chrono::seconds(cfg.duration_seconds);
    auto last_stats = start;
    auto last_input = start;
    constexpr auto kInputInterval = std::chrono::microseconds(16'667);  // 60Hz
    std::array<std::byte, net::kMaxDatagramBytes> recv_buf{};
    metrics::TickStats tick_stats;
    std::vector<std::int64_t> tick_samples;

    while (Clock::now() < end_time) {
        auto tick_start = Clock::now();

        // Send input at 60Hz (or reconnect if not connected)
        auto now = Clock::now();
        if (now - last_input >= kInputInterval) {
            for (auto& bot : bots) {
                if (bot.connected) {
                    update_movement(bot);
                    send_input(bot);
                    ++bot.client_tick;
                } else if (bot.client_tick > 0 && bot.client_tick % 120 == 0) {
                    send_connect(bot);  // retry every ~2s
                }
                ++bot.client_tick;
            }
            last_input = now;
        }

        // Handle per-bot network
        for (auto& bot : bots) {
            // 1. Drain outgoing (delayed sends) → send to wire
            std::vector<std::vector<std::byte>> outgoing;
            bot.impairment.drain_outgoing(outgoing);
            for (auto& pkt : outgoing) {
                std::size_t sent = 0;
                bot.socket.send_to(bot.server_ep,
                    std::span<const std::byte>(pkt.data(), pkt.size()), sent);
            }

            // 2. Poll real socket → feed incoming through impairment
            if (bot.socket.poll_read(0)) {
                net::Endpoint src;
                std::size_t received = 0;
                auto err = bot.socket.recv_from(recv_buf, src, received);
                if (err == net::SocketError::None && received > 0) {
                    bot.impairment.receive(std::span<const std::byte>(
                        recv_buf.data(), received));
                }
            }

            // 3. Drain incoming (delayed receives) → process
            std::vector<std::vector<std::byte>> incoming;
            bot.impairment.drain_incoming(incoming);
            for (auto& pkt : incoming) {
                process_packet(bot,
                    std::span<std::byte>(pkt.data(), pkt.size()), pkt.size());
            }
        }

        auto tick_end = Clock::now();
        auto tick_dur = std::chrono::duration_cast<std::chrono::nanoseconds>(
            tick_end - tick_start).count();
        tick_stats.add_sample(tick_dur);
        tick_samples.push_back(tick_dur);

        // Periodic stats
        if (now - last_stats > std::chrono::seconds(5)) {
            int connected = 0;
            int total_snaps = 0;
            for (const auto& bot : bots) {
                if (bot.connected) ++connected;
                total_snaps += bot.snapshots_received;
            }
            std::cout << "[bot] " << std::chrono::duration_cast<std::chrono::seconds>(
                now - start).count() << "s"
                      << " connected=" << connected
                      << " avg_snaps=" << (total_snaps / std::max(1, connected))
                      << "\n";
            last_stats = now;
        }
    }

    // Compute percentiles
    tick_stats.compute_percentiles(tick_samples);

    // CSV output
    metrics::CsvWriter csv("bot_metrics.csv");
    csv.write_header({"clients","duration_s","tick_p50_ns","tick_p95_ns","tick_p99_ns",
                      "tick_avg_ns","tick_min_ns","tick_max_ns","latency_ms","jitter_ms",
                      "packet_loss","seed"});
    csv.write_row({
        std::to_string(cfg.client_count),
        std::to_string(cfg.duration_seconds),
        std::to_string(static_cast<std::int64_t>(tick_stats.p50_ns)),
        std::to_string(static_cast<std::int64_t>(tick_stats.p95_ns)),
        std::to_string(static_cast<std::int64_t>(tick_stats.p99_ns)),
        std::to_string(static_cast<std::int64_t>(tick_stats.avg_ns)),
        std::to_string(tick_stats.min_ns),
        std::to_string(tick_stats.max_ns),
        std::to_string(cfg.latency_ms),
        std::to_string(cfg.jitter_ms),
        std::to_string(cfg.packet_loss),
        std::to_string(cfg.seed),
    });

    // Summary
    int connected = 0, total_snaps = 0;
    for (const auto& bot : bots) {
        if (bot.connected) { ++connected; total_snaps += bot.snapshots_received; }
    }
    std::cout << "\n=== Results ===\n";
    std::cout << "Connected: " << connected << "/" << bots.size() << "\n";
    if (connected > 0) {
        std::cout << "Avg snapshots per client: " << (total_snaps / connected) << "\n";
    }
    std::cout << "Tick P50: " << tick_stats.p50_ns << " ns\n";
    std::cout << "Tick P95: " << tick_stats.p95_ns << " ns\n";
    std::cout << "Tick P99: " << tick_stats.p99_ns << " ns\n";
    std::cout << "Tick avg: " << tick_stats.avg_ns << " ns\n";
    std::cout << "Metrics written to bot_metrics.csv\n";

    return EXIT_SUCCESS;
}
