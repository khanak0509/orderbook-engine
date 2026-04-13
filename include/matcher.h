#pragma once

#include "orderbook.h"

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>

namespace obe {

enum class command_type : std::uint8_t {
    add_limit,
    add_market,
    cancel
};

class command {
public:
    command_type type = command_type::add_limit;
    std::uint64_t order_id = 0;
    bool is_bid = true;
    std::int64_t price = 0;
    std::uint32_t qty = 0;
};

template <std::size_t capacity>
class ring_buffer {
public:
    bool push(const command& cmd) {
        const auto head_now = head.load(std::memory_order_relaxed);
        const auto next = (head_now + 1) % capacity;
        if (next == tail.load(std::memory_order_acquire)) {
            return false;
        }
        slots[head_now] = cmd;
        head.store(next, std::memory_order_release);
        return true;
    }

    std::optional<command> pop() {
        const auto tail_now = tail.load(std::memory_order_relaxed);
        if (tail_now == head.load(std::memory_order_acquire)) {
            return std::nullopt;
        }
        command out = slots[tail_now];
        tail.store((tail_now + 1) % capacity, std::memory_order_release);
        return out;
    }

private:
    alignas(64) std::array<command, capacity> slots{};
    alignas(64) std::atomic<std::size_t> head{0};
    alignas(64) std::atomic<std::size_t> tail{0};
};

class matcher {
public:
    explicit matcher(orderbook& book);

    bool submit(const command& cmd);
    std::size_t drain();

private:
    void apply(const command& cmd);

    static constexpr std::size_t queue_capacity = 1 << 20;
    orderbook& book;
    std::unique_ptr<ring_buffer<queue_capacity>> ingress;
};

}  // namespace obe
