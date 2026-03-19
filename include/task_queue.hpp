#pragma once
#include "task.hpp"
#include <condition_variable>
#include <mutex>
#include <optional>
#include <queue>
#include <stop_token>
#include <variant>

using Task = std::variant<GetRequest, PutRequest, DeleteRequest>;

class TaskQueue {
public:
  TaskQueue(const TaskQueue&) = delete;
  TaskQueue& operator=(const TaskQueue&) = delete;

  explicit TaskQueue(std::size_t capacity) : capacity_(capacity) {}

  bool try_push(Task task) {
    std::unique_lock lock(mutex_);

    if (queue_.size() >= capacity_)
      return false;

    queue_.push(std::move(task));
    ++atomic_size_;
    lock.unlock();
    cv_.notify_one();
    return true;
  }

  std::optional<Task> pop(std::stop_token st) {
    std::unique_lock lock(mutex_);
    cv_.wait(lock, st, [this] { return !queue_.empty(); });

    if (queue_.empty())
      return std::nullopt;

    Task task = std::move(queue_.front());
    queue_.pop();
    --atomic_size_;
    return task;
  }

  std::size_t size() const {
    std::lock_guard lock(mutex_);
    return queue_.size();
  }

  // Lock-free approximate size for monitoring.
  // May be slightly stale but avoids contending on the queue mutex.
  std::size_t approximate_size() const {
    return atomic_size_.load(std::memory_order_relaxed);
  }

private:
  std::queue<Task> queue_;
  mutable std::mutex mutex_;
  std::condition_variable_any cv_;
  std::size_t capacity_;
  std::atomic<std::size_t> atomic_size_{0};
};