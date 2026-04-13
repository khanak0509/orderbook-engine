#pragma once

#include "orderbook.h"
#include "pool.h"

#include <string>
#include <unordered_map>

namespace obe {

class symbol_registry {
public:
    explicit symbol_registry(std::size_t pool_capacity_per_symbol);

    orderbook& get(const std::string& symbol);
    bool has(const std::string& symbol) const;
    std::size_t size() const;

private:
    class book_slot {
    public:
        order_pool pool;
        orderbook book;
        book_slot(std::size_t cap) : pool(cap), book(pool) {}
    };

    std::size_t cap_per_symbol;
    std::unordered_map<std::string, std::unique_ptr<book_slot>> books;
};

}  // namespace obe
