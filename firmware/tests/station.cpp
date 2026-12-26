#include "../Weather/Station.h"

#include <cassert>

int main() {
    Station s;
    const Room room{22.6f, 46.8f, 80};
    const Outside online{18.3f, 42}, offline{NAN, NAN};
    const auto in = roomFrame(room.tempC, room.humidity, false);
    const auto out = outdoorFrame(online.tempC, online.aqi, false);

    assert(!s.due(7999, {}) && s.due(8000, {}));
    assert(s.due(3000, room) && !s.nextPage(room, online));
    assert(s.needsWrite(in, 3000));
    s.displayed(in, false, 5000);
    assert(!s.due(182999, room) && s.due(183000, room));
    assert(!s.nextPage(room, offline) && s.nextPage(room, online));
    assert(s.needsWrite(out, 183000));

    // Hold during panel BUSY, lock the incoming page, then lose connectivity.
    for (uint32_t t = 183010; t < 185000; t += 10) s.button(true, t);
    s.displayed(out, true, 185000);
    s.button(false, 185000);
    s.button(false, 185040);
    assert(s.light && s.locked && s.nextPage(room, online));
    assert(!s.nextPage(room, offline) && !s.locked);
    assert(s.nextPage({}, online));

    // A failed transfer must not make the cached image look current.
    s.failed();
    assert(s.needsWrite(out, 363000));
    s.displayed(out, true, 365000);
    assert(!s.needsWrite(out, 543000));
    assert(s.needsWrite(out, 365000 + 12 * 3600000u));

    Station wrap;
    const uint32_t start = UINT32_MAX - 45;
    assert(wrap.needsWrite(in, start));
    wrap.displayed(in, false, start);
    assert(!wrap.due(start + 179999, room) && wrap.due(start + 180000, room));
    assert(wrap.lamp({}, start) == 0);
    assert(wrap.lamp({21, 50, NAN}, start) == 0x040010);
    assert(wrap.lamp(room, start) == 0x100002);
    assert(wrap.lamp({21, 50, 150}, start) == 0x081800);
    assert(wrap.lamp({21, 50, 151}, start) == 0x001800);
    wrap.button(true, start);
    wrap.button(false, start + 5);
    wrap.button(true, start + 10);
    wrap.button(true, start + 44);
    wrap.button(false, start + 100);
    wrap.button(false, start + 140);
    assert(!wrap.light && !wrap.locked && wrap.lamp(room, start + 145) == 0);
}
