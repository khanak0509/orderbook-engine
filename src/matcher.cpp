#include "matcher.h"

using namespace std;

namespace obe {

matcher::matcher(orderbook& book_ref) : book(book_ref), ingress(make_unique<ring_buffer<queue_capacity>>()) {}

bool matcher::submit(const command& cmd) {
    return ingress->push(cmd);
}

size_t matcher::drain() {
    size_t applied = 0;
    while (true) {
        auto next = ingress->pop();
        if (!next.has_value()) {
            break;
        }
        apply(*next);
        ++applied;
    }
    return applied;
}

void matcher::apply(const command& cmd) {
    if (cmd.type == command_type::add_limit) {
        book.add_limit(cmd.order_id, cmd.is_bid, cmd.price, cmd.qty);
        return;
    }
    if (cmd.type == command_type::add_market) {
        book.add_market(cmd.order_id, cmd.is_bid, cmd.qty);
        return;
    }
    book.cancel(cmd.order_id);
}

}  // namespace obe
