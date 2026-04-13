#include "matcher.h"
#include "orderbook.h"
#include "pool.h"

#include <iostream>
#include <string>

int main() {
    obe::order_pool pool(1'000'000);
    obe::orderbook book(pool);
    obe::matcher engine(book);

    engine.submit({.type = obe::command_type::add_limit, .order_id = 1, .is_bid = true, .price = 100, .qty = 10});
    engine.submit({.type = obe::command_type::add_limit, .order_id = 2, .is_bid = false, .price = 101, .qty = 12});
    engine.submit({.type = obe::command_type::add_limit, .order_id = 3, .is_bid = true, .price = 101, .qty = 7});
    engine.submit({.type = obe::command_type::cancel, .order_id = 2});
    engine.drain();

    const auto best_bid = book.best_bid();
    const auto best_ask = book.best_ask();
    std::cout << "best_bid=" << (best_bid ? std::to_string(*best_bid) : "none")
              << " best_ask=" << (best_ask ? std::to_string(*best_ask) : "none")
              << " bid_qty=" << book.bid_qty() << " ask_qty=" << book.ask_qty() << '\n';
}
