#include <catch2/catch_test_macros.hpp>
#include "load_manager.hpp"
#include <stdexcept>
#include <thread>

TEST_CASE("Starts not overloaded", "[load_manager]") {
  TaskQueue queue(100);
  Metrics metrics;
  LoadManager lm(queue, metrics, 80, 20);


  REQUIRE(!lm.is_overloaded());
}

TEST_CASE("Activates on high watermark", "[load_manager]") {
  TaskQueue queue(100);
  Metrics metrics;
  LoadManager lm(queue, metrics, 5, 2);


  for (int i = 0; i < 10; ++i) {
    queue.try_push(GetRequest("key_" + std::to_string(i)));
  }

  std::this_thread::sleep_for(std::chrono::milliseconds(10));

  REQUIRE(lm.is_overloaded());
}

TEST_CASE("Deactivates on low watermark", "[load_manager]") {
  TaskQueue queue(100);
  Metrics metrics;
  LoadManager lm(queue, metrics, 5, 2);


  for (int i = 0; i < 10; ++i) {
    queue.try_push(GetRequest("key_" + std::to_string(i)));
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(10));
  REQUIRE(lm.is_overloaded());

  std::stop_source ss;
  while (queue.size() > 1) {
    queue.pop(ss.get_token());
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(10));

  REQUIRE(!lm.is_overloaded());
}

TEST_CASE("Hysteresis between watermarks", "[load_manager]") {
  TaskQueue queue(100);
  Metrics metrics;
  LoadManager lm(queue, metrics, 8, 3);


  for (int i = 0; i < 10; ++i) {
    queue.try_push(GetRequest("key_" + std::to_string(i)));
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(10));
  REQUIRE(lm.is_overloaded());

  // Drain to between watermarks (size = 5, between 3 and 8)
  std::stop_source ss;
  while (queue.size() > 5) {
    queue.pop(ss.get_token());
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(10));

  // Should still be overloaded — hasn't dropped below low watermark
  REQUIRE(lm.is_overloaded());
}

TEST_CASE("Rejects equal watermarks", "[load_manager]") {
  TaskQueue queue(100);
  Metrics metrics;
  REQUIRE_THROWS_AS(LoadManager(queue, metrics, 50, 50), std::invalid_argument);
}

TEST_CASE("Rejects low >= high watermark", "[load_manager]") {
  TaskQueue queue(100);
  Metrics metrics;
  REQUIRE_THROWS_AS(LoadManager(queue, metrics, 10, 20), std::invalid_argument);
}
