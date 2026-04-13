#pragma once

#include "pool.h"

#include <cstdint>
#include <deque>
#include <map>
#include <optional>
#include <unordered_map>

namespace obe {

class fill {
public:
    std::uint64_t incoming_order_id = 0;
    std::uint64_t resting_order_id = 0;
    std::int64_t fill_price = 0;
    std::uint32_t fill_qty = 0;
};

class match_result {
public:
    std::uint32_t filled_qty = 0;
    std::uint32_t remaining_qty = 0;
};

class orderbook {
public:
    explicit orderbook(order_pool& pool);

    match_result add_limit(std::uint64_t order_id, bool is_bid, std::int64_t price, std::uint32_t qty);
    match_result add_market(std::uint64_t order_id, bool is_bid, std::uint32_t qty);
    bool cancel(std::uint64_t order_id);

    std::optional<std::int64_t> best_bid() const;
    std::optional<std::int64_t> best_ask() const;
    std::uint64_t bid_qty() const;
    std::uint64_t ask_qty() const;

private:
    class price_level {
    public:
        std::deque<order*> queue;
        std::uint64_t level_qty = 0;
    };

    using bid_map = std::map<std::int64_t, price_level>;
    using ask_map = std::map<std::int64_t, price_level>;
    using id_map = std::unordered_map<std::uint64_t, order*>;

    price_level& ensure_level(bool is_bid, std::int64_t price);
    bool crosses(std::int64_t price, bool incoming_bid, std::int64_t resting_price) const;
    std::uint32_t match_against_asks(order& incoming);
    std::uint32_t match_against_bids(order& incoming);
    void erase_from_level(order* resting_order);

    order_pool& pool;
    bid_map bids;
    ask_map asks;
    id_map order_by_id;
    std::uint64_t total_bid_qty = 0;
    std::uint64_t total_ask_qty = 0;
};

}  // namespace obe
