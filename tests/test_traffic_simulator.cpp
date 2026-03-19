#include "thread_pool.hpp"
#include "traffic_simulator.hpp"
#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <stdexcept>
#include <thread>

TEST_CASE("All tasks submitted and processed", "[traffic_simulator]") {
  TaskQueue queue(1000);
  DataStore store;
  Metrics metrics;

  LoadManager lm(queue, metrics, 800, 200);

  {
    ThreadPool pool(4, queue, store, metrics);

    TrafficConfig config;
    config.num_producers = 2;
    config.requests_per_producer = 500;
    config.key_space = 50;

    TrafficSimulator simulator(queue, metrics, lm, config);
    simulator.run();

    while (metrics.processed() < metrics.submitted()) {
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
  }

  REQUIRE(metrics.submitted() == 1000);
  REQUIRE(metrics.processed() == 1000);
}

TEST_CASE("Type distribution matches ratios", "[traffic_simulator]") {
  TaskQueue queue(1000);
  DataStore store;
  Metrics metrics;

  LoadManager lm(queue, metrics, 800, 200);

  {
    ThreadPool pool(4, queue, store, metrics);

    TrafficConfig config;

    TrafficSimulator simulator(queue, metrics, lm, config);
    simulator.run();

    while (metrics.processed() < metrics.submitted()) {
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
  }

  double total = static_cast<double>(metrics.processed());
  REQUIRE(std::abs(static_cast<double>(metrics.gets()) / total - 0.6) < 0.05);
  REQUIRE(std::abs(static_cast<double>(metrics.puts()) / total - 0.3) < 0.05);
  REQUIRE(std::abs(static_cast<double>(metrics.deletes()) / total - 0.1) <
          0.05);
}

TEST_CASE("Rejects negative get ratio", "[traffic_simulator]") {
  TaskQueue queue(100);
  Metrics metrics;
  LoadManager lm(queue, metrics, 80, 20);

  TrafficConfig config;
  config.get_ratio = -0.1;
  REQUIRE_THROWS_AS(TrafficSimulator(queue, metrics, lm, config),
                    std::invalid_argument);
}

TEST_CASE("Rejects ratios summing above 1", "[traffic_simulator]") {
  TaskQueue queue(100);
  Metrics metrics;
  LoadManager lm(queue, metrics, 80, 20);

  TrafficConfig config;
  config.get_ratio = 0.7;
  config.put_ratio = 0.5;
  REQUIRE_THROWS_AS(TrafficSimulator(queue, metrics, lm, config),
                    std::invalid_argument);
}
