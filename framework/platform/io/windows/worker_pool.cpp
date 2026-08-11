#include "framework/platform/io/windows/worker_pool.h"
#include "framework/platform/io/windows/iocp_service.h"

#include <WinSock2.h>

namespace zephyr::platform::io {

/// Sentinel completion key posted via PostQueuedCompletionStatus
/// to signal workers to exit.
static constexpr ULONG_PTR kQuitSentinel = 0xFFFFFFFFFFFFFFFF;

WorkerPool::WorkerPool(IocpService& service, std::size_t worker_count)
    : service_(service)
    , worker_count_(worker_count)
    , running_(false) {}

WorkerPool::~WorkerPool() {
    stop();
}

void WorkerPool::start() {
    running_ = true;
    threads_.reserve(worker_count_);
    for (std::size_t i = 0; i < worker_count_; ++i) {
        threads_.emplace_back(&WorkerPool::worker_loop, this);
    }
}

void WorkerPool::stop() {
    if (!running_.exchange(false)) return;

    // Post quit packets to wake all workers
    for (std::size_t i = 0; i < threads_.size(); ++i) {
        ::PostQueuedCompletionStatus(
            service_.iocp_handle(), 0, kQuitSentinel, nullptr);
    }

    for (auto& t : threads_) {
        if (t.joinable()) t.join();
    }
    threads_.clear();
}

std::vector<IoCompletion> WorkerPool::drain() {
    std::lock_guard lock(queue_mutex_);
    std::vector<IoCompletion> result;
    result.swap(queue_);
    return result;
}

void WorkerPool::set_handler(CompletionHandler handler) {
    handler_ = std::move(handler);
}

void WorkerPool::worker_loop() {
    constexpr ULONG kMaxEntries = 64;
    OVERLAPPED_ENTRY entries[kMaxEntries];

    while (running_) {
        ULONG count = 0;
        ::GetQueuedCompletionStatusEx(
            service_.iocp_handle(),
            entries, kMaxEntries, &count,
            50,   // 50ms polling interval
            FALSE);

        for (ULONG i = 0; i < count; ++i) {
            // Check for quit signal
            if (entries[i].lpCompletionKey == kQuitSentinel) {
                return;  // worker exit
            }

            auto comp = service_.process_entry(entries[i]);

            if (handler_) {
                handler_(std::move(comp));
            } else {
                std::lock_guard lock(queue_mutex_);
                queue_.push_back(std::move(comp));
            }
        }
    }
}

}  // namespace zephyr::platform::io
