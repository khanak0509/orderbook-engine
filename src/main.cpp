#include "symbol_registry.h"

#include <iostream>
#include <string>

using namespace std;

static void print_book(const string& symbol, obe::orderbook& book) {
    const auto bb = book.best_bid();
    const auto ba = book.best_ask();
    cout << symbol
         << "  best_bid=" << (bb ? to_string(*bb) : "none")
         << "  best_ask=" << (ba ? to_string(*ba) : "none")
         << "  bid_qty=" << book.bid_qty()
         << "  ask_qty=" << book.ask_qty() << '\n';
}

int main() {
    obe::symbol_registry registry(100'000);

    auto& aapl = registry.get("AAPL");
    aapl.add_limit(1, true,  173'00, 100);
    aapl.add_limit(2, true,  172'50, 200);
    aapl.add_limit(3, false, 174'00, 150);
    aapl.add_limit(4, false, 175'00, 80);
    aapl.add_limit(5, true,  174'00, 60);

    auto& tsla = registry.get("TSLA");
    tsla.add_limit(10, true,  245'00, 50);
    tsla.add_limit(11, false, 246'00, 75);
    tsla.add_limit(12, false, 247'00, 100);
    tsla.add_market(13, true, 30);

    auto& nvda = registry.get("NVDA");
    nvda.add_limit(20, true,  880'00, 40);
    nvda.add_limit(21, false, 882'00, 60);
    nvda.add_limit(22, true,  881'00, 25);
    nvda.cancel(21);

    cout << "--- order book snapshot ---\n";
    print_book("AAPL", aapl);
    print_book("TSLA", tsla);
    print_book("NVDA", nvda);
    cout << "symbols loaded: " << registry.size() << '\n';
}
