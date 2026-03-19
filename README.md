# Concurrent Request Processing Engine

A high-performance concurrent request processing engine built in C++20, demonstrating modern concurrency patterns, lock-based synchronization, and compile-time polymorphism.

## Architecture

```
Producers (TrafficSimulator)
    │
    ▼
┌──────────┐    is_overloaded()   ┌──────────────┐
│ TaskQueue│◄─────────────────────│ LoadManager  │
│ (bounded)│    monitors depth    │ (hysteresis) │
└────┬─────┘                      └──────────────┘
     │
     ▼
┌────────────┐
│ ThreadPool │──► DataStore (shared_mutex)
│ (jthreads) │──► Metrics   (lock-free atomics)
└────────────┘
```

### Components

| Component            | Description                                                                                                                                       |
| -------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------- |
| **DataStore**        | Thread-safe key-value store using `std::shared_mutex` (shared lock for reads, exclusive lock for writes)                                          |
| **TaskQueue**        | Bounded, thread-safe Multi-Producer Multi-Consumer (MPMC) queue with `std::condition_variable_any` and `std::stop_token` for cooperative shutdown |
| **ThreadPool**       | Worker threads using `std::jthread` that consume tasks via `std::visit` on a `std::variant`, compile-time dispatch, no vtables                    |
| **LoadManager**      | Monitors queue depth with high/low watermarks (hysteresis) to prevent oscillation. Uses `acquire`/`release` memory ordering on the overload flag  |
| **TrafficSimulator** | Generates configurable synthetic load (GET/PUT/DELETE ratios) with thread-local RNGs and backpressure-aware submission                            |
| **Metrics**          | Lock-free counters using `std::atomic` with `memory_order_relaxed`, zero contention on the monitoring path                                        |

## Build & Run

Requires C++20 (clang++ 15+ or g++ 12+) and CMake 3.20+. Tests require [Catch2](https://github.com/catchorg/Catch2).

```bash
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)

# Run the engine
./engine

# Run with custom configuration
./engine --workers 4 --producers 8 --requests 50000 --queue 200

# Run tests
ctest --output-on-failure
```

### CLI Options

| Flag                 | Default | Description                         |
| -------------------- | ------- | ----------------------------------- |
| `--workers` / `-w`   | 8       | Number of worker threads            |
| `--producers` / `-p` | 8       | Number of producer threads          |
| `--requests` / `-r`  | 100000  | Requests per producer               |
| `--queue` / `-q`     | 100     | Queue capacity                      |
| `--high`             | 80      | High watermark (overload threshold) |
| `--low`              | 20      | Low watermark (recovery threshold)  |

The benchmark binary accepts the same flags plus `--output` / `-o` for the CSV path.

## Benchmarks

### Single Run (8 workers, 8 producers, 800K tasks)

![Benchmark Results](benchmarks/benchmark.png)

- **Throughput**: Sustained ~600K tasks/sec with backpressure-driven oscillation
- **Queue depth**: Periodically hits capacity (100), triggering overload events
- **Request distribution**: Matches configured ratios (60% GET, 30% PUT, 10% DELETE)

### Scaling Analysis (Worker x Producer Matrix)

![Matrix Results](benchmarks/matrix/matrix.png)

**Key finding: more workers reduces throughput for this workload.**

| Workers | 2 prod | 4 prod | 8 prod | 16 prod |
| ------- | ------ | ------ | ------ | ------- |
| 1       | 662K   | 1,299K | 1,130K | 1,055K  |
| 2       | 1,000K | 786K   | 880K   | 834K    |
| 4       | 656K   | 797K   | 786K   | 721K    |
| 8       | 490K   | 566K   | 609K   | 513K    |

Each task is a sub-microsecond hash map operation behind a `shared_mutex`. With 1 worker, there is zero lock contention. Each additional worker adds contention overhead that exceeds the parallelism benefit, a direct demonstration of when the shared resource (the mutex) is the bottleneck.

In a production system, this would be addressed with data store sharding, lock-free structures, or batch processing under a single lock acquisition.

### Running Benchmarks

```bash
# Single benchmark run/visualization
cd build && ./benchmark
cd .. && python3 scripts/plot_benchmark.py benchmarks/benchmark.csv

# Full matrix analysis
cd .. && ./scripts/run_matrix.sh
python3 scripts/plot_matrix.py
```

## Tests

27 test cases across 5 test files covering all components:

```bash
cd build && ctest --output-on-failure
```

| Suite            | Tests                                                        |
| ---------------- | ------------------------------------------------------------ |
| DataStore        | put/get, overwrite, remove, contains, size                   |
| TaskQueue        | push/pop, FIFO order, backpressure, blocking pop, stop token |
| ThreadPool       | task processing, data store integration, graceful shutdown   |
| LoadManager      | watermark activation/deactivation, hysteresis, validation    |
| TrafficSimulator | ratio distribution, validation, end-to-end processing        |

## C++ Features Used

| Feature                                   | Where                                                          |
| ----------------------------------------- | -------------------------------------------------------------- |
| Concepts                                  | `Executable` concept for compile-time polymorphism             |
| `std::jthread` + `std::stop_token`        | Cooperative thread lifecycle management                        |
| `std::shared_mutex`                       | Reader-writer locking in DataStore                             |
| `std::variant` + `std::visit`             | Type-safe task dispatch without vtables                        |
| `std::atomic` with explicit memory orders | Lock-free metrics (`relaxed`), load flag (`acquire`/`release`) |
| `std::condition_variable_any`             | Stop-token-aware blocking in TaskQueue                         |
| `constexpr`                               | Compile-time configuration constants                           |
