#pragma once

#include <array>
#include <cmath>
#include <cstdint>

using Frame = std::array<uint8_t, 16>;

namespace segments {

// Five strokes per side and three horizontal strokes. The top and bottom
// small digits live at offsets 11 and 9 respectively.
inline void glyph(Frame& f, int pos, uint16_t strokes) {
    f[pos] = strokes >> 8;
    f[pos + 1] = strokes & 0xff;
}

inline void digit(Frame& f, int pos, int n) {
    static constexpr uint16_t masks[] = {
        0xbf1f, 0x001f, 0xfd17, 0xf51f, 0x471f,
        0xf71d, 0xff1d, 0x211f, 0xff1f, 0xf71f
    };
    glyph(f, pos, masks[n]);
}

inline void missing(Frame& f, int pos) {
    glyph(f, pos, 0x4404);
    glyph(f, pos + 2, 0x4404);
}

inline void largeDigits(Frame& f, int pos, int n) {
    if (n >= 10) digit(f, pos, n / 10 % 10);
    digit(f, pos + 2, n % 10);
}

// Current readings have tenths. A forecast uses that digit for H or L.
inline Frame temperature(float tempC, bool fahrenheit, uint16_t suffix = 0) {
    Frame f{};
    f[13] = fahrenheit ? 0x06 : 0x05;
    const int scale = suffix ? 1 : 10;
    const float t = std::round((fahrenheit ? tempC * 1.8f + 32 : tempC) * scale);
    if (suffix) glyph(f, 11, suffix);
    if (!(t > -100 * scale && t < 200 * scale)) {
        missing(f, 1);
        return f;
    }

    // The narrow leading 1 can also show its middle stroke as a short minus.
    if (t >= 100 * scale) f[0] = 0x1f;
    else if (t <= -10 * scale) f[0] = 0x04;
    else if (t < 0) glyph(f, 1, 0x4404);
    const int magnitude = static_cast<int>(std::abs(t));
    largeDigits(f, 1, magnitude / scale);
    if (!suffix) {
        f[4] |= 0x20;
        digit(f, 11, magnitude % 10);
    }
    return f;
}

// Whole numbers from 100 to 500 borrow the small digit without the dot.
inline void whole(Frame& f, float value, int limit = 500) {
    if (!(value >= 0 && value <= limit)) {
        missing(f, 5);
        return;
    }
    int n = std::lround(value);
    if (n >= 100) {
        digit(f, 9, n % 10);
        n /= 10;
    }
    largeDigits(f, 5, n);
}

}  // namespace segments

inline Frame roomFrame(float tempC, float rh, bool fahrenheit) {
    Frame f = segments::temperature(tempC, fahrenheit);
    const int tenths = rh >= 0 && rh <= 100 ? std::lround(rh * 10) : -1;
    if (tenths >= 0 && tenths < 1000) {
        segments::largeDigits(f, 5, tenths / 10);
        f[8] |= 0x20;
        segments::digit(f, 9, tenths % 10);
    } else {
        segments::whole(f, rh, 100);
    }
    f[10] |= 0x20;
    return f;
}

inline Frame airFrame(float iaq) {
    Frame f{};
    segments::glyph(f, 1, 0x7f1f);  // A
    segments::glyph(f, 3, 0x001d);  // i
    segments::glyph(f, 11, 0x3f00); // r
    segments::whole(f, iaq);
    return f;
}

inline Frame outdoorFrame(float tempC, float aqi, bool fahrenheit) {
    Frame f = segments::temperature(tempC, fahrenheit);
    segments::whole(f, aqi);
    return f;
}

enum class Extreme : uint16_t { high = 0x5f1f, low = 0x9f10 };

inline Frame forecastFrame(Extreme kind, float tempC, float precipPct, bool fahrenheit) {
    Frame f = segments::temperature(tempC, fahrenheit, static_cast<uint16_t>(kind));
    segments::whole(f, precipPct, 100);
    f[10] |= 0x20;
    return f;
}
