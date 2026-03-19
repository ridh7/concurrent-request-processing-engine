#include "thread_pool.hpp"
#include "traffic_simulator.hpp"
#include <chrono>
#include <iostream>
#include <string>
#include <thread>

struct EngineConfig {
  std::size_t queue_capacity = 100;
  std::size_t high_watermark = 80;
  std::size_t low_watermark = 20;
  std::size_t num_workers = 8;
  std::size_t num_producers = 8;
  std::size_t requests_per_producer = 100000;
};

static EngineConfig parse_args(int argc, char* argv[]) {
  EngineConfig cfg;
  for (int i = 1; i < argc; i += 2) {
    if (i + 1 >= argc) {
      std::cerr << "Missing value for " << argv[i] << "\n";
      std::exit(1);
    }
    std::string flag = argv[i];
    std::size_t val = std::stoull(argv[i + 1]);

    if (flag == "--workers" || flag == "-w")
      cfg.num_workers = val;
    else if (flag == "--producers" || flag == "-p")
      cfg.num_producers = val;
    else if (flag == "--requests" || flag == "-r")
      cfg.requests_per_producer = val;
    else if (flag == "--queue" || flag == "-q")
      cfg.queue_capacity = val;
    else if (flag == "--high")
      cfg.high_watermark = val;
    else if (flag == "--low")
      cfg.low_watermark = val;
    else {
      std::cerr << "Unknown flag: " << flag << "\n"
                << "Usage: engine [--workers N] [--producers N] "
                   "[--requests N] [--queue N] [--high N] [--low N]\n";
      std::exit(1);
    }
  }
  return cfg;
}

int main(int argc, char* argv[]) {
  auto cfg = parse_args(argc, argv);

  std::size_t num_workers = cfg.num_workers > 0
                                ? cfg.num_workers
                                : std::max(1u, std::thread::hardware_concurrency());

  // Declaration order defines destruction order (reverse).
  // queue, store, metrics must outlive pool and load_manager,
  // since worker/monitor threads hold references to them.
  TaskQueue queue(cfg.queue_capacity);
  DataStore store;
  Metrics metrics;

  ThreadPool pool(num_workers, queue, store, metrics);

  LoadManager load_manager(queue, metrics, cfg.high_watermark, cfg.low_watermark);

  TrafficConfig config{
      .num_producers = cfg.num_producers,
      .requests_per_producer = cfg.requests_per_producer,
  };

  std::cout << "Running: workers=" << num_workers
            << " producers=" << cfg.num_producers
            << " requests=" << cfg.requests_per_producer
            << " queue=" << cfg.queue_capacity << "\n\n";

  auto sim_start = std::chrono::steady_clock::now();

  TrafficSimulator simulator(queue, metrics, load_manager, config);
  simulator.run(); // blocks until all producers finish

  // Drain: wait for workers to finish all queued tasks.
  // Both are relaxed atomics so there's a theoretical TOCTOU race, but in
  // practice submitted is stable (producers are done) and processed only grows.
  while (metrics.processed() < metrics.submitted())
    std::this_thread::sleep_for(std::chrono::milliseconds(10));

  auto sim_end = std::chrono::steady_clock::now();
  auto total_ms =
      std::chrono::duration_cast<std::chrono::milliseconds>(sim_end - sim_start)
          .count();

  std::cout << "=== Metrics ===" << "\n"
            << "Submitted:      " << metrics.submitted() << "\n"
            << "Processed:      " << metrics.processed() << "\n"
            << "Retries:        " << metrics.retries() << "\n"
            << "Back-pressured: " << metrics.back_pressured() << "\n"
            << "Overloads on:   " << metrics.overload_activations() << "\n"
            << "Overloads off:  " << metrics.overload_deactivations() << "\n"
            << "GETs:           " << metrics.gets() << "\n"
            << "PUTs:           " << metrics.puts() << "\n"
            << "DELETEs:        " << metrics.deletes() << "\n"
            << "Misses:         " << metrics.misses() << "\n"
            << "Avg exec latency: " << metrics.average_latency_us()
            << " us (excludes queue wait)\n"
            << "Total time:     " << total_ms << " ms\n"
            << "Throughput:     "
            << (total_ms > 0 ? metrics.processed() * 1000 /
                                   static_cast<std::uint64_t>(total_ms)
                             : 0)
            << " tasks/sec\n";

  return 0;
}
