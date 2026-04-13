#include "matcher.h"
#include "orderbook.h"
#include "pool.h"

#include <benchmark/benchmark.h>
#include <algorithm>
#include <cstdint>
#include <mach/mach_time.h>
#include <vector>

namespace {

std::uint64_t now_ns() {
    static mach_timebase_info_data_t timebase = [] {
        mach_timebase_info_data_t info{};
        mach_timebase_info(&info);
        return info;
    }();
    const auto ticks = mach_absolute_time();
    return ticks * timebase.numer / timebase.denom;
}

double percentile(std::vector<std::uint64_t> values, double p) {
    if (values.empty()) {
        return 0.0;
    }
    std::sort(values.begin(), values.end());
    const auto idx = static_cast<std::size_t>((values.size() - 1) * p);
    return static_cast<double>(values[idx]);
}

}  // namespace

static void bm_matcher_latency(benchmark::State& state) {
    obe::order_pool pool(2'000'000);
    obe::orderbook book(pool);
    obe::matcher engine(book);
    std::vector<std::uint64_t> latencies;
    latencies.reserve(static_cast<std::size_t>(state.max_iterations));
    std::uint64_t next_order_id = 10;

    for (auto _ : state) {
        const bool is_bid = (next_order_id & 1ULL) == 0;
        const std::int64_t price = 10'000 + static_cast<std::int64_t>(next_order_id & 31ULL);
        const std::uint32_t qty = 100;
        const auto start = now_ns();
        engine.submit(
            {.type = obe::command_type::add_limit, .order_id = next_order_id, .is_bid = is_bid, .price = price, .qty = qty});
        engine.drain();
        latencies.push_back(now_ns() - start);
        ++next_order_id;
    }

    state.counters["p50_ns"] = percentile(latencies, 0.50);
    state.counters["p99_ns"] = percentile(latencies, 0.99);
    state.counters["p999_ns"] = percentile(latencies, 0.999);
}

BENCHMARK(bm_matcher_latency)->Iterations(200000);
BENCHMARK_MAIN();
