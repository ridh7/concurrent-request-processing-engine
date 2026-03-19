#include <catch2/catch_test_macros.hpp>
#include "thread_pool.hpp"
#include <chrono>
#include <thread>

TEST_CASE("Tasks get processed", "[thread_pool]") {
  TaskQueue queue(100);
  DataStore store;
  Metrics metrics;

  {
    ThreadPool pool(2, queue, store, metrics);

    queue.try_push(PutRequest("key1", "value1"));
    queue.try_push(GetRequest("key1"));
    queue.try_push(DeleteRequest("key1"));

    while (metrics.processed() < 3) {
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
  }

  REQUIRE(metrics.processed() == 3);
  REQUIRE(metrics.gets() == 1);
  REQUIRE(metrics.puts() == 1);
  REQUIRE(metrics.deletes() == 1);
}

TEST_CASE("All tasks complete", "[thread_pool]") {
  TaskQueue queue(1000);
  DataStore store;
  Metrics metrics;

  {
    ThreadPool pool(4, queue, store, metrics);

    for (int i = 0; i < 500; ++i) {
      queue.try_push(PutRequest("key_" + std::to_string(i), "val"));
    }

    while (metrics.processed() < 500) {
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
  }

  REQUIRE(metrics.processed() == 500);
}

TEST_CASE("Graceful shutdown", "[thread_pool]") {
  TaskQueue queue(100);
  DataStore store;
  Metrics metrics;

  {
    ThreadPool pool(4, queue, store, metrics);
    for (int i = 0; i < 10; ++i) {
      queue.try_push(PutRequest("k" + std::to_string(i), "v"));
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
  }

  // If we get here, shutdown was clean
  REQUIRE(true);
}

TEST_CASE("Data store integration", "[thread_pool]") {
  TaskQueue queue(100);
  DataStore store;
  Metrics metrics;

  {
    ThreadPool pool(2, queue, store, metrics);

    queue.try_push(PutRequest("greeting", "hello"));

    while (metrics.processed() < 1) {
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
  }

  auto result = store.get("greeting");
  REQUIRE(result.has_value());
  REQUIRE(result.value() == "hello");
}
