#pragma once
#include "metrics.hpp"
#include "task_queue.hpp"
#include <atomic>
#include <chrono>
#include <stdexcept>
#include <thread>

class LoadManager {
public:
  LoadManager(const LoadManager&) = delete;
  LoadManager& operator=(const LoadManager&) = delete;

  LoadManager(TaskQueue& queue, Metrics& metrics, std::size_t high_watermark,
              std::size_t low_watermark)
      : queue_(queue), metrics_(metrics), high_watermark_(high_watermark),
        low_watermark_(low_watermark) {
    if (low_watermark >= high_watermark)
      throw std::invalid_argument("low_watermark must be < high_watermark");
    monitor_ = std::jthread([this](std::stop_token st) { monitor_loop(st); });
  }

  bool is_overloaded() const {
    return overloaded_.load(std::memory_order_acquire);
  }

private:
  void monitor_loop(std::stop_token st) {
    while (!st.stop_requested()) {
      auto depth = queue_.approximate_size();

      if (depth > high_watermark_ &&
          !overloaded_.load(std::memory_order_relaxed)) {
        overloaded_.store(true, std::memory_order_release);
        metrics_.record_overload_activated();
      } else if (depth <= low_watermark_ &&
                 overloaded_.load(std::memory_order_relaxed)) {
        overloaded_.store(false, std::memory_order_release);
        metrics_.record_overload_deactivated();
      }

      std::this_thread::sleep_for(std::chrono::microseconds(500));
    }
  }

  TaskQueue& queue_;
  Metrics& metrics_;
  std::size_t high_watermark_;
  std::size_t low_watermark_;
  std::atomic<bool> overloaded_{false};
  // Must be declared last: threads access the members above immediately on
  // construction.
  std::jthread monitor_;
};