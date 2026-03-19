#include "thread_pool.hpp"
#include "traffic_simulator.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>

struct BenchmarkConfig {
  std::size_t queue_capacity = 100;
  std::size_t high_watermark = 80;
  std::size_t low_watermark = 20;
  std::size_t num_workers = 8;
  std::size_t num_producers = 8;
  std::size_t requests_per_producer = 100000;
  std::string output = "../benchmarks/benchmark.csv";
};

static BenchmarkConfig parse_args(int argc, char* argv[]) {
  BenchmarkConfig cfg;
  for (int i = 1; i < argc; i += 2) {
    if (i + 1 >= argc) {
      std::cerr << "Missing value for " << argv[i] << "\n";
      std::exit(1);
    }
    std::string flag = argv[i];
    std::size_t val = 0;
    bool is_string = false;

    if (flag == "--output" || flag == "-o") {
      cfg.output = argv[i + 1];
      is_string = true;
    }

    if (!is_string) {
      val = std::stoull(argv[i + 1]);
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
                  << "Usage: benchmark [--workers N] [--producers N] "
                     "[--requests N] [--queue N] [--high N] [--low N] "
                     "[--output PATH]\n";
        std::exit(1);
      }
    }
  }
  return cfg;
}

int main(int argc, char* argv[]) {
  auto cfg = parse_args(argc, argv);
  constexpr auto sample_interval = std::chrono::milliseconds(100);

  TaskQueue queue(cfg.queue_capacity);
  DataStore store;
  Metrics metrics;

  ThreadPool pool(cfg.num_workers, queue, store, metrics);

  LoadManager load_manager(queue, metrics, cfg.high_watermark, cfg.low_watermark);

  TrafficConfig config{
      .num_producers = cfg.num_producers,
      .requests_per_producer = cfg.requests_per_producer,
      .key_space = 200,
  };

  std::size_t total_tasks = cfg.num_producers * cfg.requests_per_producer;

  std::ofstream csv(cfg.output);
  if (!csv.is_open()) {
    std::cerr << "Failed to open " << cfg.output << "\n";
    return 1;
  }
  csv << "time_ms,processed,throughput,queue_depth,avg_exec_latency_us,"
         "overload_events,retries,misses,gets,puts,deletes\n";

  std::cout << "Running: workers=" << cfg.num_workers
            << " producers=" << cfg.num_producers
            << " requests=" << cfg.requests_per_producer
            << " queue=" << cfg.queue_capacity << "\n";

  auto start = std::chrono::steady_clock::now();
  std::uint64_t prev_processed = 0;

  // Start traffic in a separate thread so we can sample while it runs
  std::jthread traffic_thread([&] {
    TrafficSimulator simulator(queue, metrics, load_manager, config);
    simulator.run();
  });

  // Sample loop — runs until all tasks are processed
  while (metrics.processed() < total_tasks) {
    std::this_thread::sleep_for(sample_interval);

    auto now = std::chrono::steady_clock::now();
    auto elapsed_ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(now - start)
            .count();

    std::uint64_t current_processed = metrics.processed();
    std::uint64_t interval_processed = current_processed - prev_processed;
    // Throughput for this interval (tasks/sec)
    std::uint64_t throughput =
        interval_processed * 1000 /
        static_cast<std::uint64_t>(sample_interval.count());

    csv << elapsed_ms << "," << current_processed << "," << throughput << ","
        << queue.approximate_size() << "," << metrics.average_latency_us()
        << "," << metrics.overload_activations() << "," << metrics.retries()
        << "," << metrics.misses() << "," << metrics.gets() << ","
        << metrics.puts() << "," << metrics.deletes() << "\n";

    prev_processed = current_processed;
  }

  auto end = std::chrono::steady_clock::now();
  auto total_ms =
      std::chrono::duration_cast<std::chrono::milliseconds>(end - start)
          .count();

  csv.close();

  std::cout << "Benchmark complete: " << total_tasks << " tasks in " << total_ms
            << " ms\n"
            << "Overall throughput: "
            << (total_ms > 0
                    ? total_tasks * 1000 / static_cast<std::uint64_t>(total_ms)
                    : 0)
            << " tasks/sec\n"
            << "Results written to " << cfg.output << "\n";

  return 0;
}
