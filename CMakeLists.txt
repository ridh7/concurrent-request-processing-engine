cmake_minimum_required(VERSION 3.20)
project(concurrent-engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra -Wpedantic)

find_package(Threads REQUIRED)

add_executable(engine src/main.cpp)
target_include_directories(engine PRIVATE include)
target_link_libraries(engine PRIVATE Threads::Threads)

add_executable(benchmark src/benchmark.cpp)
target_include_directories(benchmark PRIVATE include)
target_link_libraries(benchmark PRIVATE Threads::Threads)

enable_testing()
find_package(Catch2 REQUIRED)

add_executable(tests
  tests/test_data_store.cpp
  tests/test_queue.cpp
  tests/test_thread_pool.cpp
  tests/test_load_manager.cpp
  tests/test_traffic_simulator.cpp
)
target_include_directories(tests PRIVATE include)
target_link_libraries(tests PRIVATE Catch2::Catch2WithMain)
add_test(NAME all_tests COMMAND tests)