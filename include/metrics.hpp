#pragma once
#include <atomic>
#include <cstdint>

static_assert(std::atomic<std::uint64_t>::is_always_lock_free);

class Metrics {
public:
  Metrics() = default;
  Metrics(const Metrics&) = delete;
  Metrics& operator=(const Metrics&) = delete;

  void record_submitted() {
    tasks_submitted_.fetch_add(1, std::memory_order_relaxed);
  }

  void record_processed() {
    tasks_processed_.fetch_add(1, std::memory_order_relaxed);
  }

  void record_retry() { retries_.fetch_add(1, std::memory_order_relaxed); }

  void record_back_pressured() {
    back_pressured_.fetch_add(1, std::memory_order_relaxed);
  }

  void record_get() { get_count_.fetch_add(1, std::memory_order_relaxed); }

  void record_put() { put_count_.fetch_add(1, std::memory_order_relaxed); }

  void record_delete() {
    delete_count_.fetch_add(1, std::memory_order_relaxed);
  }

  void record_miss() { misses_.fetch_add(1, std::memory_order_relaxed); }

  void record_overload_activated() {
    overload_activation_.fetch_add(1, std::memory_order_relaxed);
  }

  void record_overload_deactivated() {
    overload_deactivation_.fetch_add(1, std::memory_order_relaxed);
  }

  void record_latency(std::uint64_t us) {
    total_latency_us_.fetch_add(us, std::memory_order_relaxed);
  }

  std::uint64_t submitted() const {
    return tasks_submitted_.load(std::memory_order_relaxed);
  }

  std::uint64_t processed() const {
    return tasks_processed_.load(std::memory_order_relaxed);
  }

  std::uint64_t retries() const {
    return retries_.load(std::memory_order_relaxed);
  }

  std::uint64_t back_pressured() const {
    return back_pressured_.load(std::memory_order_relaxed);
  }

  std::uint64_t gets() const {
    return get_count_.load(std::memory_order_relaxed);
  }

  std::uint64_t puts() const {
    return put_count_.load(std::memory_order_relaxed);
  }

  std::uint64_t deletes() const {
    return delete_count_.load(std::memory_order_relaxed);
  }

  std::uint64_t misses() const {
    return misses_.load(std::memory_order_relaxed);
  }

  std::uint64_t overload_activations() const {
    return overload_activation_.load(std::memory_order_relaxed);
  }

  std::uint64_t overload_deactivations() const {
    return overload_deactivation_.load(std::memory_order_relaxed);
  }

  std::uint64_t latency_us() const {
    return total_latency_us_.load(std::memory_order_relaxed);
  }

  std::uint64_t average_latency_us() const {
    std::uint64_t p = processed();
    return p > 0 ? latency_us() / p : 0;
  }

private:
  std::atomic<std::uint64_t> tasks_submitted_{0};
  std::atomic<std::uint64_t> tasks_processed_{0};
  std::atomic<std::uint64_t> retries_{0};
  std::atomic<std::uint64_t> back_pressured_{0};
  std::atomic<std::uint64_t> get_count_{0};
  std::atomic<std::uint64_t> put_count_{0};
  std::atomic<std::uint64_t> delete_count_{0};
  std::atomic<std::uint64_t> misses_{0};
  std::atomic<std::uint64_t> overload_activation_{0};
  std::atomic<std::uint64_t> overload_deactivation_{0};
  std::atomic<std::uint64_t> total_latency_us_{0};
};
