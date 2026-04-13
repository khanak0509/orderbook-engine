# orderbook-engine

Ultra-low latency in-memory limit order book matching engine in C++20 with strict price-time priority, fixed-size order pool, and lock-free ingestion queue.

## Features

- Price-time matching with `std::map<price, price_level>` per side.
- FIFO within each level via `std::deque<order*>`.
- O(1) lookup for cancel using `std::unordered_map<order_id, order*>`.
- Fixed-capacity `order_pool` with no `new/delete` in the matching path.
- Lock-free SPSC ring buffer using atomic head/tail for ingestion.
- Limit, market, and cancel-by-id command support.
- Benchmark harness with Google Benchmark and `mach_absolute_time()` latency capture.

Pool ownership: `order*` pointers stored in the book are owned by `order_pool` until fill or cancel returns them to the pool.

## Layout

```
orderbook-engine/
  src/
    orderbook.cpp
    pool.cpp
    matcher.cpp
    main.cpp
  include/
    orderbook.h
    pool.h
    matcher.h
  bench/
    bench.cpp
  CMakeLists.txt
  README.md
```

## Build (macOS, clang++)

```bash
cmake -S . -B build
cmake --build build -j
```

Run demo:

```bash
./build/orderbook_app
```

## Benchmark

Install Google Benchmark (Homebrew example):

```bash
brew install google-benchmark
```

Reconfigure and run:

```bash
cmake -S . -B build
cmake --build build -j
./build/orderbook_bench --benchmark_format=console
```

The benchmark reports `p50_ns`, `p99_ns`, and `p999_ns` counters from measured per-command latency.

## Perf analysis on macOS

Linux `perf stat` is not available on macOS. Use one of:

- Google Benchmark output from `orderbook_bench` for latency distributions.
- Xcode Instruments (`Time Profiler` and `Counters`) for CPU/cache behavior.
