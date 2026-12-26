#pragma once

#include "Outside.h"
#include "Room.h"
#include "Segments.h"

enum class Page : uint8_t { room, air, high, low, outside };

inline Frame pageFrame(Page page, const Room& room, const Outside& weather, bool fahrenheit) {
    switch (page) {
        case Page::air: return airFrame(room.iaq);
        case Page::high: return forecastFrame(Extreme::high, weather.highC, weather.precipPct, fahrenheit);
        case Page::low: return forecastFrame(Extreme::low, weather.lowC, weather.precipPct, fahrenheit);
        case Page::outside: return outdoorFrame(weather.tempC, weather.aqi, fahrenheit);
        default: return roomFrame(room.tempC, room.humidity, fahrenheit);
    }
}

struct Station {
    Page page = Page::room;
    bool locked = false;
    bool light = true;

    // Debounce SW2. A hold pins the page, but its readings still refresh.
    void button(bool down, uint32_t now) {
        if (raw != down) {
            raw = down;
            changed = now;
        }
        if (now - changed < 30) return;
        if (down && !pressed) {
            pressed = true;
            held = false;
            started = now;
        } else if (down && !held && now - started >= 1500) {
            held = true;
            locked = !locked;
            feedback = now;
            pulses = locked ? 1 : 2;
        } else if (!down && pressed) {
            pressed = false;
            if (!held) light = !light;
        }
    }

    // Packed GRB for Sputnik's single Würth LED. Keep its meaning independent
    // of the outdoor US AQI. Bosch accuracy < 3 is reported as NaN.
    uint32_t lamp(const Room& room, uint32_t now) {
        const uint32_t elapsed = now - feedback;
        if (elapsed < pulses * 400u) return (elapsed % 400 < 200) ? 0x101010 : 0;
        pulses = 0;
        if (!light || !std::isfinite(room.tempC)) return 0;
        if (!std::isfinite(room.iaq)) return 0x040010;  // learning
        const long score = std::lround(room.iaq);
        if (score <= 100) return 0x100002;
        if (score <= 150) return 0x081800;
        return 0x001800;
    }

    bool due(uint32_t now, const Room& room) const {
        if (!attempted) return std::isfinite(room.tempC) || now >= 8000;
        return now - checked >= 180000;
    }

    // Rotate through available pages only. A pin expires with its data.
    Page nextPage(const Room& room, const Outside& weather) {
        const bool available[] = {
            std::isfinite(room.tempC) || std::isfinite(room.humidity),
            std::isfinite(room.iaq),
            std::isfinite(weather.highC),
            std::isfinite(weather.lowC),
            std::isfinite(weather.tempC) || std::isfinite(weather.aqi)
        };
        constexpr unsigned count = sizeof(available) / sizeof(available[0]);
        const auto current = static_cast<unsigned>(page);
        if (locked && available[current]) return page;
        locked = false;
        const unsigned start = shown ? current + 1 : 0;
        for (unsigned i = 0; i < count; ++i) {
            const auto candidate = (start + i) % count;
            if (available[candidate]) return static_cast<Page>(candidate);
        }
        return Page::room;  // Dashes if all sources failed.
    }

    bool needsWrite(const Frame& next, uint32_t now) {
        checked = now;
        attempted = true;
        return !shown || next != last || now - refreshed >= 12 * 3600000u;
    }

    void displayed(const Frame& frame, Page next, uint32_t now) {
        page = next;
        shown = true;
        last = frame;
        refreshed = now;
    }

    void failed() { shown = false; }

private:
    bool raw = false, pressed = false, held = false;
    uint32_t changed = 0, started = 0, feedback = 0, pulses = 0;
    uint32_t checked = 0, refreshed = 0;
    bool shown = false, attempted = false;
    Frame last{};
};
