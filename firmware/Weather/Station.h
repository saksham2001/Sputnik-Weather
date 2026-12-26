#pragma once

#include "Outside.h"
#include "Room.h"
#include "Segments.h"

struct Station {
    bool outside = false;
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
        if (room.iaq <= 100) return 0x100002;
        if (room.iaq <= 150) return 0x081800;
        return 0x001800;
    }

    bool due(uint32_t now, const Room& room) const {
        if (!attempted) return std::isfinite(room.tempC) || now >= 8000;
        return now - checked >= 180000;
    }

    // The first page is local. Skip an expired feed even when pinned.
    bool nextPage(const Room& room, const Outside& weather) {
        const bool local = std::isfinite(room.tempC) || std::isfinite(room.humidity);
        const bool remote = std::isfinite(weather.tempC) || std::isfinite(weather.aqi);
        // Release an obsolete lock before starting the transfer. A hold during
        // BUSY then applies to the incoming page.
        if (outside ? !remote : !local) locked = false;
        if (!remote) return false;
        if (!local) return true;
        return locked ? outside : (shown && !outside);
    }

    bool needsWrite(const Frame& next, uint32_t now) {
        checked = now;
        attempted = true;
        return !shown || next != last || now - refreshed >= 12 * 3600000u;
    }

    void displayed(const Frame& frame, bool outdoor, uint32_t now) {
        outside = outdoor;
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
