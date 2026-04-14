# orderbook-engine
 
Ultra-low latency in-memory limit order book matching engine in C++20 with strict price-time priority, fixed-size order pool, and lock-free ingestion queue.


## Features

- Price-time matching with `std::map<price, price_level>` per side
- FIFO within each level via `std::deque<order*>`
- O(1) cancel lookup using `std::unordered_map<order_id, order*>`
- Fixed-capacity `order_pool` — zero heap allocations in the matching path
- Lock-free SPSC ring buffer (atomic head/tail) for order ingestion
- Limit order, market order, and cancel-by-id support
- Multi-symbol support via `symbol_registry`
- Fuzz tester: 1M random sequences with no-crossed-book invariant checking
- Benchmark harness with per-operation latency percentiles (p50/p99/p999)

Pool ownership: `order*` pointers in the book are owned by `order_pool` until fill or cancel returns them.

## Layout

```
src/
  orderbook.cpp        matching engine core
  pool.cpp             fixed-size order pool
  matcher.cpp          command dispatcher + ring buffer drain
  symbol_registry.cpp  multi-symbol book management
  main.cpp             demo (3 symbols)
  fuzz.cpp             randomized correctness tester
include/
  orderbook.h
  pool.h
  matcher.h
  symbol_registry.h
bench/
  bench.cpp            latency benchmark
```

## Build

Requires C++20 and CMake 3.20+. Tested on macOS (Apple Silicon) with clang++. Should work on Linux with minor changes to the benchmark timer (replace `mach_absolute_time()` with `clock_gettime`).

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

Requires [Google Benchmark](https://github.com/google/benchmark). On macOS:

```bash
brew install google-benchmark
```

Then rebuild and run:

```bash
cmake -S . -B build
cmake --build build -j
./build/orderbook_bench --benchmark_format=console
```

### Results

Tested on: MacBook Air, Apple M4, 10 cores, 16 GB RAM, macOS 26.3

| Metric | Value |
|--------|-------|
| Mean latency | 939 ns |
| p50 | 916 ns |
| p99 | 1,125 ns |
| p99.9 | 4,458 ns |
| Throughput | ~1.06M orders/sec |

200,000 iterations of submit + drain (limit order add with possible matching). Throughput derived from 1 / mean latency.

### Fuzz tester

```
PASS (1000000 sequences, 10326781 orders generated, 66151723 qty matched, 0 qty resting, 0 pool slots in use)
```

Checks after every operation: book is never crossed (best_bid < best_ask). Pool fully recovers at end.
