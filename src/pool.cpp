#include "pool.h"

#include <stdexcept>

namespace obe {

order_pool::order_pool(std::size_t capacity) : pool_buf(capacity), free_slots(capacity) {
    for (std::uint32_t slot = 0; slot < capacity; ++slot) {
        free_slots[slot] = static_cast<std::uint32_t>(capacity - 1 - slot);
    }
    pool_head = capacity;
}

order* order_pool::acquire() {
    if (pool_head == 0) {
        return nullptr;
    }
    const auto slot = free_slots[--pool_head];
    return &pool_buf[slot];
}

void order_pool::release(order* slot) {
    if (slot == nullptr) {
        return;
    }
    const auto idx = static_cast<std::size_t>(slot - pool_buf.data());
    if (idx >= pool_buf.size()) {
        throw std::out_of_range("order_pool release out of range");
    }
    *slot = order{};
    free_slots[pool_head++] = static_cast<std::uint32_t>(idx);
}

std::size_t order_pool::capacity() const {
    return pool_buf.size();
}

std::size_t order_pool::in_use() const {
    return pool_buf.size() - pool_head;
}

}  // namespace obe
