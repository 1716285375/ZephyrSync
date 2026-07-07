#pragma once

#include <cstdint>
#include <random>
#include <queue>
#include <chrono>
#include <vector>
#include <cstddef>

namespace zephyr::transport {

struct ImpairmentConfig {
    float latency_ms    = 0.0f;
    float jitter_ms     = 0.0f;
    float packet_loss   = 0.0f;   // 0.0 - 1.0
    float reorder_rate  = 0.0f;
    float duplicate_rate = 0.0f;
    std::uint32_t seed  = 42;
};

struct DelayedPacket {
    std::vector<std::byte> data;
    std::chrono::steady_clock::time_point deliver_at;
};

class NetworkImpairment {
public:
    NetworkImpairment() : rng_(42) {}
    explicit NetworkImpairment(const ImpairmentConfig& cfg)
        : config_(cfg), rng_(cfg.seed) {}
    NetworkImpairment(NetworkImpairment&&) = default;
    NetworkImpairment& operator=(NetworkImpairment&&) = default;

    // Queue for sending (will be flushed later)
    void send(std::span<const std::byte> data) {
        std::uniform_real_distribution<float> dist(0.0f, 1.0f);
        if (dist(rng_) < config_.packet_loss) return;
        if (dist(rng_) < config_.duplicate_rate) enqueue_delayed(data);
        enqueue_delayed(data);
    }

    // Feed received data through impairment (for incoming packets)
    void receive(std::span<const std::byte> data) {
        enqueue_delayed(data);
    }

    // Drain outgoing packets: returns packets ready to send to wire
    void drain_outgoing(std::vector<std::vector<std::byte>>& out) {
        drain_ready(out);
    }

    // Drain incoming packets: returns packets ready to process locally
    void drain_incoming(std::vector<std::vector<std::byte>>& out) {
        drain_ready(out);
    }

    [[nodiscard]] std::size_t queued() const noexcept { return queue_.size(); }

private:
    void drain_ready(std::vector<std::vector<std::byte>>& out) {
        auto now = std::chrono::steady_clock::now();
        while (!queue_.empty() && queue_.front().deliver_at <= now) {
            out.push_back(std::move(queue_.front().data));
            queue_.pop();
        }
    }
    void enqueue_delayed(std::span<const std::byte> data) {
        std::uniform_real_distribution<float> jitter_dist(-1.0f, 1.0f);
        float jitter = config_.jitter_ms * jitter_dist(rng_);
        float delay = config_.latency_ms + jitter;
        if (delay < 0.0f) delay = 0.0f;

        auto delay_us = std::chrono::microseconds(
            static_cast<std::int64_t>(delay * 1000.0f));

        DelayedPacket pkt{};
        pkt.data.assign(data.begin(), data.end());
        pkt.deliver_at = std::chrono::steady_clock::now() + delay_us;
        queue_.push(std::move(pkt));
    }

    ImpairmentConfig config_;
    std::mt19937 rng_;
    std::queue<DelayedPacket> queue_;
};

}  // namespace zephyr::transport
