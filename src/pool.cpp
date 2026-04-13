#include "pool.h"

#include <stdexcept>

using namespace std;

namespace obe {

order_pool::order_pool(size_t capacity) : pool_buf(capacity), free_slots(capacity) {
    for (uint32_t slot = 0; slot < capacity; ++slot) {
        free_slots[slot] = static_cast<uint32_t>(capacity - 1 - slot);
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
    const auto idx = static_cast<size_t>(slot - pool_buf.data());
    if (idx >= pool_buf.size()) {
        throw out_of_range("order_pool release out of range");
    }
    *slot = order{};
    free_slots[pool_head++] = static_cast<uint32_t>(idx);
}

size_t order_pool::capacity() const {
    return pool_buf.size();
}

size_t order_pool::in_use() const {
    return pool_buf.size() - pool_head;
}

}  // namespace obe
