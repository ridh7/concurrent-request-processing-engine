#include "data_store.hpp"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("DataStore put and get", "[data_store]") {
  DataStore store;
  store.put("key1", "value1");
  auto result = store.get("key1");
  REQUIRE(result.has_value());
  REQUIRE(result.value() == "value1");
}

TEST_CASE("DataStore get missing key", "[data_store]") {
  DataStore store;
  auto result = store.get("nonexistent");
  REQUIRE(!result.has_value());
}

TEST_CASE("DataStore put overwrites", "[data_store]") {
  DataStore store;
  store.put("key1", "old");
  store.put("key1", "new");
  REQUIRE(store.get("key1").value() == "new");
}

TEST_CASE("DataStore remove existing", "[data_store]") {
  DataStore store;
  store.put("key1", "value1");
  REQUIRE(store.remove("key1") == true);
  REQUIRE(!store.get("key1").has_value());
}

TEST_CASE("DataStore remove missing", "[data_store]") {
  DataStore store;
  REQUIRE(store.remove("nonexistent") == false);
}

TEST_CASE("DataStore contains", "[data_store]") {
  DataStore store;
  REQUIRE(!store.contains("key1"));
  store.put("key1", "value1");
  REQUIRE(store.contains("key1"));
}

TEST_CASE("DataStore size", "[data_store]") {
  DataStore store;
  REQUIRE(store.size() == 0);
  store.put("a", "1");
  store.put("b", "2");
  REQUIRE(store.size() == 2);
  store.remove("a");
  REQUIRE(store.size() == 1);
}
