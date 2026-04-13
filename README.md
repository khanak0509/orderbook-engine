# orderbook-engine

Ultra-low latency in-memory limit order book matching engine in C++20 with strict price-time priority, fixed-size order pool, and lock-free ingestion queue.

## Features

- Price-time matching with `std::map<price, price_level>` per side.
- FIFO within each level via `std::deque<order*>`.
- O(1) lookup for cancel using `std::unordered_map<order_id, order*>`.
- Fixed-capacity `order_pool` with no `new/delete` in the matching path.
- Lock-free SPSC ring buffer using atomic head/tail for ingestion.
- Limit, market, and cancel-by-id command support.
- Multi-symbol support via `symbol_registry` (`unordered_map<string, orderbook>`).
- Fuzz tester: 1M random sequences with no-crossed-book invariant checking.
- Benchmark harness with Google Benchmark and `mach_absolute_time()` latency capture.

Pool ownership: `order*` pointers stored in the book are owned by `order_pool` until fill or cancel returns them to the pool.

## Layout

```
src/
  orderbook.cpp
  pool.cpp
  matcher.cpp
  symbol_registry.cpp
  main.cpp
  fuzz.cpp
include/
  orderbook.h
  pool.h
  matcher.h
  symbol_registry.h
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

Run demo (3 symbols):

```bash
./build/orderbook_app
```

Run fuzz tester (1M random sequences):

```bash
./build/orderbook_fuzz
```

## Benchmark

Install Google Benchmark:

```bash
brew install google-benchmark
```

Reconfigure and run:

```bash
cmake -S . -B build
cmake --build build -j
./build/orderbook_bench --benchmark_format=console
```

### Results

System: MacBook Air, Apple M4, 10 cores, 16 GB RAM, macOS 26.3

| Metric | Value |
|--------|-------|
| Mean latency | 939 ns |
| p50 | 916 ns |
| p99 | 1,125 ns |
| p99.9 | 4,458 ns |
| Throughput (approx) | ~1,065,000 orders/sec |

Measured over 200,000 iterations of submit + drain (limit order add with possible matching). Throughput derived from mean latency (1 / 939 ns).

### Fuzz tester results

```
PASS (1000000 sequences, 10326781 orders generated, 66151723 qty matched, 0 qty resting, 0 pool slots in use)
```

Invariants checked per operation: no crossed book (best_bid < best_ask). Pool fully recovered at end.

## Perf analysis on macOS

Linux `perf stat` is not available on macOS. Use one of:

- Google Benchmark output from `orderbook_bench` for latency distributions.
- Xcode Instruments (`Time Profiler` and `Counters`) for CPU/cache behavior.
