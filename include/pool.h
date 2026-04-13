#pragma once

#include <cstdint>
#include <vector>

namespace obe {

class order {
public:
    std::uint64_t order_id = 0;
    bool is_bid = true;
    std::int64_t price = 0;
    std::uint32_t qty = 0;
};

class order_pool {
public:
    explicit order_pool(std::size_t capacity);

    order* acquire();
    void release(order* slot);
    std::size_t capacity() const;
    std::size_t in_use() const;

private:
    std::vector<order> pool_buf;
    std::vector<std::uint32_t> free_slots;
    std::size_t pool_head = 0;
};

}  // namespace obe
