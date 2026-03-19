#pragma once
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <string>
#include <unordered_map>

class DataStore {
public:
  DataStore() = default;
  // Non-copyable and non-movable: std::shared_mutex is neither copyable nor movable,
  // so copying/moving a DataStore would be undefined. Deleting copy also implicitly
  // deletes move constructors/assignment since user-declared copy operations suppress
  // implicit move generation.
  DataStore(const DataStore&) = delete;
  DataStore& operator=(const DataStore&) = delete;

  std::optional<std::string> get(const std::string& key) const {
    std::shared_lock lock(shared_mutex_);
    auto it = store_.find(key);
    if (it != store_.end())
      return it->second;
    return std::nullopt;
  }

  bool put(std::string key, std::string value) {
    std::unique_lock lock(shared_mutex_);
    store_.insert_or_assign(std::move(key), std::move(value));
    return true;
  }

  bool remove(const std::string& key) {
    std::unique_lock lock(shared_mutex_);
    return store_.erase(key) > 0;
  }

  bool contains(const std::string& key) const {
    std::shared_lock lock(shared_mutex_);
    return store_.contains(key);
  }

  std::size_t size() const {
    std::shared_lock lock(shared_mutex_);
    return store_.size();
  }

private:
  std::unordered_map<std::string, std::string> store_;
  mutable std::shared_mutex shared_mutex_;
};