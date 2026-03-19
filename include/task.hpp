#pragma once
#include "data_store.hpp"
#include <concepts>
#include <optional>
#include <string>
#include <string_view>

enum class RequestType { GET, PUT, DELETE };

struct RequestResult {
  bool success;
  std::optional<std::string> value;
};

template <typename T>
concept Executable = requires(const T task, DataStore& store) {
  { task.execute(store) } -> std::same_as<RequestResult>;
  { task.type() } -> std::same_as<RequestType>;
  { task.key() } -> std::convertible_to<std::string_view>;
};

class GetRequest {
public:
  explicit GetRequest(std::string key) : key_(std::move(key)) {}

  RequestResult execute(DataStore& store) const {
    auto result = store.get(key_);
    return {result.has_value(), result};
  }

  RequestType type() const { return RequestType::GET; }

  std::string_view key() const { return key_; }

private:
  std::string key_;
};

class PutRequest {
public:
  PutRequest(std::string key, std::string value)
      : key_(std::move(key)), value_(std::move(value)) {}

  RequestResult execute(DataStore& store) const {
    return {store.put(key_, value_), std::nullopt};
  }

  RequestType type() const { return RequestType::PUT; }

  std::string_view key() const { return key_; }

private:
  std::string key_;
  std::string value_;
};

class DeleteRequest {
public:
  explicit DeleteRequest(std::string key) : key_(std::move(key)) {}

  RequestResult execute(DataStore& store) const {
    return {store.remove(key_), std::nullopt};
  }

  RequestType type() const { return RequestType::DELETE; }

  std::string_view key() const { return key_; }

private:
  std::string key_;
};

static_assert(Executable<GetRequest>);
static_assert(Executable<PutRequest>);
static_assert(Executable<DeleteRequest>);