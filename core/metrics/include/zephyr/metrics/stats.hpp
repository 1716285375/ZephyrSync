#pragma once

#include <cstdint>
#include <algorithm>
#include <vector>
#include <numeric>
#include <cmath>

namespace zephyr::metrics {

struct TickStats {
    std::int64_t tick_duration_ns = 0;

    // Running statistics
    double p50_ns = 0.0;
    double p95_ns = 0.0;
    double p99_ns = 0.0;
    double avg_ns = 0.0;
    std::int64_t min_ns = 0;
    std::int64_t max_ns = 0;
    std::size_t sample_count = 0;

    void add_sample(std::int64_t duration_ns) noexcept {
        if (sample_count == 0 || duration_ns < min_ns) min_ns = duration_ns;
        if (sample_count == 0 || duration_ns > max_ns) max_ns = duration_ns;
        ++sample_count;

        double alpha = 0.05;  // EMA smoothing
        avg_ns = avg_ns * (1.0 - alpha) + static_cast<double>(duration_ns) * alpha;
    }

    void compute_percentiles(std::vector<std::int64_t>& samples) {
        if (samples.empty()) return;
        std::sort(samples.begin(), samples.end());
        auto idx = [&](double pct) -> std::size_t {
            auto idx_sz = static_cast<std::size_t>(pct * static_cast<double>(samples.size()));
            return std::min(idx_sz, samples.size() - 1);
        };
        p50_ns = static_cast<double>(samples[idx(0.50)]);
        p95_ns = static_cast<double>(samples[idx(0.95)]);
        p99_ns = static_cast<double>(samples[idx(0.99)]);
    }
};

struct NetworkStats {
    std::size_t packets_sent = 0;
    std::size_t packets_recv = 0;
    std::size_t bytes_sent = 0;
    std::size_t bytes_recv = 0;
    std::size_t snapshots_full = 0;
    std::size_t snapshots_delta = 0;
    std::size_t entities_per_snapshot = 0;
};

}  // namespace zephyr::metrics
