#pragma once
#include "data_store.hpp"
#include "metrics.hpp"
#include "task_queue.hpp"
#include <chrono>
#include <thread>
#include <vector>

class ThreadPool {
public:
  ThreadPool(const ThreadPool&) = delete;
  ThreadPool& operator=(const ThreadPool&) = delete;

  ThreadPool(std::size_t num_threads, TaskQueue& queue, DataStore& store,
             Metrics& metrics)
      : queue_(queue), store_(store), metrics_(metrics) {
    for (std::size_t i = 0; i < num_threads; ++i)
      workers_.emplace_back([this](std::stop_token st) { worker_loop(st); });
  }

private:
  void worker_loop(std::stop_token st) {
    while (true) {
      auto task = queue_.pop(st);
      if (!task)
        break;

      auto start = std::chrono::steady_clock::now();

      std::visit(
          [this](const auto& t) {
            auto result = t.execute(store_);
            if (!result.success)
              metrics_.record_miss();

            switch (t.type()) {
            case RequestType::GET:
              metrics_.record_get();
              break;
            case RequestType::PUT:
              metrics_.record_put();
              break;
            case RequestType::DELETE:
              metrics_.record_delete();
              break;
            }
          },
          *task);

      auto end = std::chrono::steady_clock::now();
      auto duration =
          std::chrono::duration_cast<std::chrono::microseconds>(end - start)
              .count();

      metrics_.record_processed();
      metrics_.record_latency(static_cast<std::uint64_t>(duration));
    }
  }

  TaskQueue& queue_;
  DataStore& store_;
  Metrics& metrics_;
  // Must be declared last: threads access the members above immediately on
  // construction.
  std::vector<std::jthread> workers_;
};