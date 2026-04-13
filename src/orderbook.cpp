#include "orderbook.h"

#include <algorithm>
#include <limits>

namespace obe {

orderbook::orderbook(order_pool& pool_ref) : pool(pool_ref) {
    order_by_id.reserve(pool.capacity());
}

match_result orderbook::add_limit(std::uint64_t order_id, bool is_bid, std::int64_t price, std::uint32_t qty) {
    if (qty == 0 || order_by_id.contains(order_id)) {
        return {};
    }
    order* incoming = pool.acquire();
    if (incoming == nullptr) {
        return {};
    }
    incoming->order_id = order_id;
    incoming->is_bid = is_bid;
    incoming->price = price;
    incoming->qty = qty;
    const auto matched = is_bid ? match_against_asks(*incoming) : match_against_bids(*incoming);
    if (incoming->qty > 0) {
        auto& level = ensure_level(is_bid, price);
        level.queue.push_back(incoming);
        level.level_qty += incoming->qty;
        order_by_id.emplace(order_id, incoming);
        if (is_bid) {
            total_bid_qty += incoming->qty;
        } else {
            total_ask_qty += incoming->qty;
        }
    } else {
        pool.release(incoming);
    }
    return {.filled_qty = matched, .remaining_qty = incoming->qty};
}

match_result orderbook::add_market(std::uint64_t order_id, bool is_bid, std::uint32_t qty) {
    if (qty == 0 || order_by_id.contains(order_id)) {
        return {};
    }
    order* incoming = pool.acquire();
    if (incoming == nullptr) {
        return {};
    }
    incoming->order_id = order_id;
    incoming->is_bid = is_bid;
    incoming->qty = qty;
    incoming->price = is_bid ? std::numeric_limits<std::int64_t>::max() : std::numeric_limits<std::int64_t>::min();
    const auto matched = is_bid ? match_against_asks(*incoming) : match_against_bids(*incoming);
    const auto left = incoming->qty;
    pool.release(incoming);
    return {.filled_qty = matched, .remaining_qty = left};
}

bool orderbook::cancel(std::uint64_t order_id) {
    auto it = order_by_id.find(order_id);
    if (it == order_by_id.end()) {
        return false;
    }
    order* resting_order = it->second;
    order_by_id.erase(it);
    erase_from_level(resting_order);
    pool.release(resting_order);
    return true;
}

std::optional<std::int64_t> orderbook::best_bid() const {
    if (bids.empty()) {
        return std::nullopt;
    }
    return bids.rbegin()->first;
}

std::optional<std::int64_t> orderbook::best_ask() const {
    if (asks.empty()) {
        return std::nullopt;
    }
    return asks.begin()->first;
}

std::uint64_t orderbook::bid_qty() const {
    return total_bid_qty;
}

std::uint64_t orderbook::ask_qty() const {
    return total_ask_qty;
}

orderbook::price_level& orderbook::ensure_level(bool is_bid, std::int64_t price) {
    auto& side = is_bid ? bids : asks;
    auto it = side.find(price);
    if (it != side.end()) {
        return it->second;
    }
    return side.try_emplace(price).first->second;
}

bool orderbook::crosses(std::int64_t price, bool incoming_bid, std::int64_t resting_price) const {
    if (incoming_bid) {
        return price >= resting_price;
    }
    return price <= resting_price;
}

std::uint32_t orderbook::match_against_asks(order& incoming) {
    std::uint32_t filled = 0;
    while (incoming.qty > 0 && !asks.empty()) {
        auto best_it = asks.begin();
        if (!crosses(incoming.price, true, best_it->first)) {
            break;
        }
        auto& level = best_it->second;
        order* resting_order = level.queue.front();
        const auto traded = std::min(incoming.qty, resting_order->qty);
        incoming.qty -= traded;
        resting_order->qty -= traded;
        filled += traded;
        level.level_qty -= traded;
        total_ask_qty -= traded;
        if (resting_order->qty == 0) {
            order_by_id.erase(resting_order->order_id);
            level.queue.pop_front();
            pool.release(resting_order);
        }
        if (level.queue.empty()) {
            asks.erase(best_it);
        }
    }
    return filled;
}

std::uint32_t orderbook::match_against_bids(order& incoming) {
    std::uint32_t filled = 0;
    while (incoming.qty > 0 && !bids.empty()) {
        auto best_it = std::prev(bids.end());
        if (!crosses(incoming.price, false, best_it->first)) {
            break;
        }
        auto& level = best_it->second;
        order* resting_order = level.queue.front();
        const auto traded = std::min(incoming.qty, resting_order->qty);
        incoming.qty -= traded;
        resting_order->qty -= traded;
        filled += traded;
        level.level_qty -= traded;
        total_bid_qty -= traded;
        if (resting_order->qty == 0) {
            order_by_id.erase(resting_order->order_id);
            level.queue.pop_front();
            pool.release(resting_order);
        }
        if (level.queue.empty()) {
            bids.erase(best_it);
        }
    }
    return filled;
}

void orderbook::erase_from_level(order* resting_order) {
    auto& side = resting_order->is_bid ? bids : asks;
    auto level_it = side.find(resting_order->price);
    if (level_it == side.end()) {
        return;
    }
    auto& level = level_it->second;
    auto queue_it = std::find(level.queue.begin(), level.queue.end(), resting_order);
    if (queue_it == level.queue.end()) {
        return;
    }
    level.queue.erase(queue_it);
    level.level_qty -= resting_order->qty;
    if (resting_order->is_bid) {
        total_bid_qty -= resting_order->qty;
    } else {
        total_ask_qty -= resting_order->qty;
    }
    if (level.queue.empty()) {
        side.erase(level_it);
    }
}

}  // namespace obe
