#include "../src/output/reconnect.h"
#include <cassert>

using Address = PhoneReconnect::Address;
constexpr Address a{1}, b{2}, c{3}, d{4}, e{5}, f{6};

static void priorityAndEviction() {
    PhoneReconnect r;
    for (auto phone : {a, b, c, d, e, f}) r.append(phone);
    assert(!r.connected(a));
    assert(r.connected(c));
    assert(r.connected(f));
    assert((r.history() == PhoneReconnect::History{f, c, a, b, d}));
    r.disconnected(f, false, 100);
    assert(r.dial(1100) == f);
    r.disconnected(f, true, 1200);  // failed attempt, not an intentional disconnect
    assert(r.dial(1700) == c);
    assert(r.history()[0] == f);
}

static void manualConnectionWins() {
    PhoneReconnect r;
    r.append(a);
    r.append(b);
    r.start(0);
    assert(r.dial(1000) == a);
    r.connecting(b);
    assert(r.expired(11000) == Address{});
    r.connected(b);
    r.disconnected(a, false, 12000);  // late failure for the previous attempt
    assert(r.dial(13000) == Address{});
    r.disconnected(b, true, 14000);
    assert(r.dial(15000) == a);
    r.disconnected(a, false, 16000);
    assert(r.dial(16500) == Address{});
    assert(r.dial(31500) == a);  // b stays suppressed across rounds
    r.connected(b);
    r.disconnected(b, false, 32000);
    assert(r.dial(33000) == b);
}

static void timeoutsAndBackoff() {
    PhoneReconnect r;
    r.append(a);
    r.append(b);
    const uint32_t start = UINT32_MAX - 500;
    r.start(start);
    assert(r.dial(start + 999) == Address{});
    assert(r.dial(start + 1000) == a);
    assert(r.expired(start + 10999) == Address{});
    assert(r.expired(start + 11000) == a);
    assert(r.dial(start + 11500) == b);
    assert(r.expired(start + 21500) == b);
    assert(r.dial(start + 22000) == Address{});
    assert(r.dial(start + 36999) == Address{});
    assert(r.dial(start + 37000) == a);
    r.disconnected(a, false, start + 120000);
    assert(r.dial(start + 120500) == b);
    r.disconnected(b, false, start + 121000);
    assert(r.dial(start + 121500) == Address{});
    assert(r.dial(start + 181499) == Address{});
    assert(r.dial(start + 181500) == a);
}

int main() {
    priorityAndEviction();
    manualConnectionWins();
    timeoutsAndBackoff();
}
