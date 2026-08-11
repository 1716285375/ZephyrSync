#pragma once

#include "framework/platform/io/io_completion.h"

#include <atomic>
#include <cstddef>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

namespace zephyr::platform::io {

class IocpService;

/// Pool of worker threads that all wait on the same IOCP.
///
/// Each worker calls GetQueuedCompletionStatusEx, converts completions
/// via IocpService::process_entry(), and pushes them to a thread-safe
/// queue.  The game thread drains the queue with drain().
///
/// Lifecycle:
///   1. create WorkerPool with IocpService reference
///   2. start() — spawns workers
///   3. ... I/O in flight ...
///   4. drain() from game thread to consume completions
///   5. stop() — graceful shutdown
class WorkerPool {
public:
    /// Callback type for received completions (optional, for fire-and-forget).
    using CompletionHandler = std::function<void(IoCompletion&&)>;

    WorkerPool(IocpService& service, std::size_t worker_count);
    ~WorkerPool();

    WorkerPool(const WorkerPool&)            = delete;
    WorkerPool& operator=(const WorkerPool&) = delete;
    WorkerPool(WorkerPool&&)                 = delete;
    WorkerPool& operator=(WorkerPool&&)      = delete;

    /// Spawn worker threads.
    void start();

    /// Graceful shutdown: signal quit, join all workers.
    void stop();

    /// Drain all pending completions from the queue (call from game thread).
    std::vector<IoCompletion> drain();

    /// Set an optional handler invoked directly from worker threads.
    void set_handler(CompletionHandler handler);

    [[nodiscard]] std::size_t worker_count() const noexcept {
        return worker_count_;
    }

private:
    void worker_loop();

    IocpService&     service_;
    std::size_t      worker_count_;
    std::atomic<bool> running_{false};
    std::vector<std::thread> threads_;

    std::mutex              queue_mutex_;
    std::vector<IoCompletion> queue_;

    CompletionHandler handler_;
};

}  // namespace zephyr::platform::io
