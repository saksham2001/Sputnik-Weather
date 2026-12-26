#include "../Weather/Station.h"

#include <cassert>

int main() {
    const Room room{22.6f, 46.8f, 80}, learning{22, 47, NAN};
    const Outside weather{18.3f, 42, 27, 14, 65};
    const Frame in = roomFrame(room.tempC, room.humidity, false);

    Station s;
    assert(!s.due(7999, {}) && s.due(8000, {}));
    assert(s.due(3000, room) && s.nextPage(room, weather) == Page::room);
    assert(s.needsWrite(in, 3000));
    s.displayed(in, Page::room, 5000);
    assert(!s.due(182999, room) && s.due(183000, room));
    assert(s.nextPage(learning, {}) == Page::room);
    assert(s.nextPage(room, {}) == Page::air);
    assert(s.nextPage(learning, weather) == Page::high);
    assert(s.nextPage({}, {18, 42}) == Page::outside);

    uint32_t now = 183000;
    for (Page p : {Page::air, Page::high, Page::low, Page::outside, Page::room}) {
        assert(s.nextPage(room, weather) == p);
        const Frame f = pageFrame(p, room, weather, false);
        assert(s.needsWrite(f, now));
        s.displayed(f, p, now + 2000);
        now += 180000;
    }

    // Hold during a refresh to pin the incoming page. A lost calibration releases it.
    const auto air = pageFrame(Page::air, room, weather, false);
    assert(air == airFrame(80) && s.needsWrite(air, now));
    for (uint32_t t = 0; t < 2000; t += 10) s.button(true, now + t);
    s.displayed(air, Page::air, now + 2000);
    s.button(false, now + 2000);
    s.button(false, now + 2040);
    assert(s.light && s.locked && s.nextPage(room, weather) == Page::air);
    assert(s.nextPage(learning, weather) == Page::high && !s.locked);
    assert(pageFrame(Page::high, room, weather, false) == forecastFrame(Extreme::high, 27, 65, false));
    assert(pageFrame(Page::low, room, weather, true) == forecastFrame(Extreme::low, 14, 65, true));

    // An expired forecast must disappear even if the user pinned it.
    s.displayed(pageFrame(Page::high, room, weather, false), Page::high, now);
    s.locked = true;
    assert(s.nextPage(room, weather) == Page::high);
    s.failed();  // Retry the pinned page after a transient panel failure.
    assert(s.nextPage(room, weather) == Page::high && s.locked);
    assert(s.needsWrite(pageFrame(Page::high, room, weather, false), now + 180000));
    assert(s.nextPage(room, {}) == Page::room && !s.locked);
    assert(s.nextPage({}, {}) == Page::room);

    // A failed transfer must not make the cached image look current.
    s.failed();
    assert(s.needsWrite(in, now));
    s.displayed(in, Page::room, now);
    assert(!s.needsWrite(in, now + 180000));
    assert(s.needsWrite(in, now + 12 * 3600000u));

    Station wrap;
    const uint32_t start = UINT32_MAX - 45;
    assert(wrap.needsWrite(in, start));
    wrap.displayed(in, Page::room, start);
    assert(!wrap.due(start + 179999, room) && wrap.due(start + 180000, room));
    assert(wrap.lamp({}, start) == 0);
    assert(wrap.lamp(learning, start) == 0x040010);
    assert(wrap.lamp(room, start) == 0x100002);
    assert(wrap.lamp({21, 50, 100.4f}, start) == 0x100002);
    assert(wrap.lamp({21, 50, 100.5f}, start) == 0x081800);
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
