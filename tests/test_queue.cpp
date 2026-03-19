#include <catch2/catch_test_macros.hpp>
#include "task_queue.hpp"
#include <thread>

TEST_CASE("Queue push and pop", "[queue]") {
  TaskQueue queue(10);
  queue.try_push(PutRequest("key1", "value1"));

  std::stop_source ss;
  auto task = queue.pop(ss.get_token());
  REQUIRE(task.has_value());
}

TEST_CASE("Queue back-pressure rejects when full", "[queue]") {
  TaskQueue queue(2);
  REQUIRE(queue.try_push(GetRequest("a")) == true);
  REQUIRE(queue.try_push(GetRequest("b")) == true);
  REQUIRE(queue.try_push(GetRequest("c")) == false);
}

TEST_CASE("Queue pop returns nullopt on stop", "[queue]") {
  TaskQueue queue(10);
  std::stop_source ss;
  ss.request_stop();

  auto task = queue.pop(ss.get_token());
  REQUIRE(!task.has_value());
}

TEST_CASE("Queue pop blocks then receives", "[queue]") {
  TaskQueue queue(10);
  std::stop_source ss;
  std::optional<Task> received;

  std::jthread consumer([&] {
    received = queue.pop(ss.get_token());
  });

  std::this_thread::sleep_for(std::chrono::milliseconds(50));
  queue.try_push(GetRequest("key1"));

  consumer.join();
  REQUIRE(received.has_value());
}

TEST_CASE("Queue size", "[queue]") {
  TaskQueue queue(10);
  REQUIRE(queue.size() == 0);
  queue.try_push(GetRequest("a"));
  queue.try_push(GetRequest("b"));
  REQUIRE(queue.size() == 2);
}

TEST_CASE("Queue FIFO order", "[queue]") {
  TaskQueue queue(10);
  queue.try_push(PutRequest("first", "1"));
  queue.try_push(PutRequest("second", "2"));

  std::stop_source ss;
  auto task1 = queue.pop(ss.get_token());
  auto task2 = queue.pop(ss.get_token());

  REQUIRE(std::get<PutRequest>(*task1).key() == "first");
  REQUIRE(std::get<PutRequest>(*task2).key() == "second");
}
