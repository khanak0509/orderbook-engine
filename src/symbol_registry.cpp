#include "symbol_registry.h"

using namespace std;

namespace obe {

symbol_registry::symbol_registry(size_t pool_capacity_per_symbol)
    : cap_per_symbol(pool_capacity_per_symbol) {}

orderbook& symbol_registry::get(const string& symbol) {
    auto it = books.find(symbol);
    if (it != books.end()) {
        return it->second->book;
    }
    auto slot = make_unique<book_slot>(cap_per_symbol);
    auto& ref = slot->book;
    books.emplace(symbol, std::move(slot));
    return ref;
}

bool symbol_registry::has(const string& symbol) const {
    return books.contains(symbol);
}

size_t symbol_registry::size() const {
    return books.size();
}

}  // namespace obe
