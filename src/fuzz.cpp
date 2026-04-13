#include "orderbook.h"
#include "pool.h"

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <random>
#include <vector>

using namespace std;

static constexpr size_t pool_size = 50'000;
static constexpr int sequences = 1'000'000;
static constexpr int max_ops_per_seq = 30;
static constexpr int64_t price_lo = 90;
static constexpr int64_t price_hi = 110;
static constexpr uint32_t qty_max = 50;

class fuzz_ctx {
public:
    obe::order_pool pool{pool_size};
    obe::orderbook book{pool};
    mt19937_64 rng;
    uint64_t next_id = 1;
    vector<uint64_t> live_ids;
    uint64_t total_matched = 0;

    explicit fuzz_ctx(uint64_t seed) : rng(seed) {}
};

static bool check_no_cross(const obe::orderbook& book, int seq) {
    const auto bb = book.best_bid();
    const auto ba = book.best_ask();
    if (bb && ba && *bb >= *ba) {
        cerr << "FAIL crossed book at seq " << seq
             << ": best_bid=" << *bb << " best_ask=" << *ba << '\n';
        return false;
    }
    return true;
}

static bool run_one(fuzz_ctx& ctx, int seq) {
    uniform_int_distribution<int> op_dist(0, 2);
    uniform_int_distribution<int64_t> price_dist(price_lo, price_hi);
    uniform_int_distribution<uint32_t> qty_dist(1, qty_max);
    uniform_int_distribution<int> side_dist(0, 1);

    const int ops = uniform_int_distribution<int>(1, max_ops_per_seq)(ctx.rng);
    for (int i = 0; i < ops; ++i) {
        const int op = op_dist(ctx.rng);
        const bool is_bid = side_dist(ctx.rng) == 0;

        if (op == 0) {
            const auto id = ctx.next_id++;
            const auto r = ctx.book.add_limit(id, is_bid, price_dist(ctx.rng), qty_dist(ctx.rng));
            ctx.total_matched += r.filled_qty;
            if (r.remaining_qty > 0) ctx.live_ids.push_back(id);
        } else if (op == 1) {
            const auto id = ctx.next_id++;
            const auto r = ctx.book.add_market(id, is_bid, qty_dist(ctx.rng));
            ctx.total_matched += r.filled_qty;
        } else {
            if (!ctx.live_ids.empty()) {
                uniform_int_distribution<size_t> idx_dist(0, ctx.live_ids.size() - 1);
                const auto idx = idx_dist(ctx.rng);
                ctx.book.cancel(ctx.live_ids[idx]);
                ctx.live_ids[idx] = ctx.live_ids.back();
                ctx.live_ids.pop_back();
            }
        }

        if (!check_no_cross(ctx.book, seq)) return false;
    }
    return true;
}

int main() {
    fuzz_ctx ctx(42);

    for (int seq = 0; seq < sequences; ++seq) {
        if (!run_one(ctx, seq)) return 1;
    }

    const auto resting = ctx.book.bid_qty() + ctx.book.ask_qty();
    cout << "PASS (" << sequences << " sequences, "
         << ctx.next_id - 1 << " orders generated, "
         << ctx.total_matched << " qty matched, "
         << resting << " qty resting, "
         << ctx.pool.in_use() << " pool slots in use)\n";
}
