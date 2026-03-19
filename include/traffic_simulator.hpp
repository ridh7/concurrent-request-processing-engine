#pragma once
#include "load_manager.hpp"
#include "metrics.hpp"
#include "task_queue.hpp"
#include <chrono>
#include <random>
#include <stdexcept>
#include <thread>
#include <vector>

struct TrafficConfig {
  std::size_t num_producers = 4;
  std::size_t requests_per_producer = 2500;
  std::size_t key_space = 100;
  // the ratios should sum to 1.0
  double get_ratio = 0.6;
  double put_ratio = 0.3;
  double delete_ratio = 0.1;
};

class TrafficSimulator {
public:
  TrafficSimulator(const TrafficSimulator&) = delete;
  TrafficSimulator& operator=(const TrafficSimulator&) = delete;

  TrafficSimulator(TaskQueue& queue, Metrics& metrics,
                   LoadManager& load_manager, TrafficConfig config)
      : queue_(queue), metrics_(metrics), load_manager_(load_manager),
        config_(std::move(config)) {
    if (config_.get_ratio < 0.0 || config_.put_ratio < 0.0 ||
        config_.delete_ratio < 0.0 ||
        config_.get_ratio + config_.put_ratio + config_.delete_ratio >
            1.0 + 1e-9)
      throw std::invalid_argument(
          "ratios must be non-negative and sum to <= 1.0");
  }

  // Blocking: spawns producer threads and waits for all to finish.
  // jthreads are joined when `producers` goes out of scope.
  void run() {
    std::vector<std::jthread> producers;

    for (std::size_t i = 0; i < config_.num_producers; ++i)
      producers.emplace_back([this] { produce(); });
  }

private:
  // Each producer thread runs this independently.
  // Thread-local RNG avoids contention (mt19937 is not thread-safe).
  void produce() {
    std::mt19937 rng(std::random_device{}());
    std::uniform_real_distribution<double> type_dist{0.0, 1.0};
    std::uniform_int_distribution<int> key_dist(
        0, static_cast<int>(config_.key_space) - 1);

    for (std::size_t i = 0; i < config_.requests_per_producer; ++i) {
      // Random key from limited key space to simulate realistic contention.
      std::string key = "key_" + std::to_string(key_dist(rng));

      // Map [0, 1) to request type based on configured ratios.
      // e.g. 0.0–0.6 → GET, 0.6–0.9 → PUT, 0.9–1.0 → DELETE
      double roll = type_dist(rng);

      if (roll < config_.get_ratio)
        submit(GetRequest(key));
      else if (roll < config_.get_ratio + config_.put_ratio)
        submit(PutRequest(key, "val_" + std::to_string(i)));
      else
        submit(DeleteRequest(key));
    }
  }

  void submit(auto request) {
    bool retried = false;
    while (load_manager_.is_overloaded() || !queue_.try_push(request)) {
      metrics_.record_retry();
      retried = true;
      std::this_thread::sleep_for(std::chrono::microseconds(100));
    }
    if (retried)
      metrics_.record_back_pressured();
    metrics_.record_submitted();
  }

  TaskQueue& queue_;
  Metrics& metrics_;
  LoadManager& load_manager_;
  TrafficConfig config_;
};