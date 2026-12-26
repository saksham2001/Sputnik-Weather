#pragma once

#include <array>
#include <cmath>
#include <cstdint>

using Frame = std::array<uint8_t, 16>;

namespace segments {

// Each numeral has five strokes per side and three horizontal strokes.
// The top and bottom small digits live at offsets 11 and 9 respectively.
inline void digit(Frame& f, int pos, int n) {
    static constexpr uint16_t masks[] = {
        0xbf1f, 0x001f, 0xfd17, 0xf51f, 0x471f,
        0xf71d, 0xff1d, 0x211f, 0xff1f, 0xf71f
    };
    f[pos] = masks[n] >> 8;
    f[pos + 1] = masks[n] & 0xff;
}

inline void dash(Frame& f, int pos) {
    f[pos] = 0x44;
    f[pos + 1] = 0x04;
}

inline void largeDigits(Frame& f, int pos, int n) {
    if (n >= 10) digit(f, pos, n / 10 % 10);
    digit(f, pos + 2, n % 10);
}

inline Frame temperature(float tempC, bool fahrenheit) {
    Frame f{};
    f[13] = fahrenheit ? 0x06 : 0x05;
    const float tenths = std::round(fahrenheit ? tempC * 18 + 320 : tempC * 10);
    if (!(tenths >= -999 && tenths <= 1999)) {
        dash(f, 1);
        dash(f, 3);
        return f;
    }

    // The narrow leading 1 can also show its middle stroke as a short minus.
    if (tenths >= 1000) f[0] = 0x1f;
    else if (tenths <= -100) f[0] = 0x04;
    else if (tenths < 0) dash(f, 1);
    const int magnitude = static_cast<int>(std::abs(tenths));
    largeDigits(f, 1, magnitude / 10);
    f[4] |= 0x20;
    digit(f, 11, magnitude % 10);
    return f;
}

// Three-digit integers borrow the small digit, with the decimal point off.
inline void whole(Frame& f, int n) {
    if (n >= 100) {
        digit(f, 9, n % 10);
        n /= 10;
    }
    largeDigits(f, 5, n);
}

}  // namespace segments

inline Frame roomFrame(float tempC, float rh, bool fahrenheit) {
    Frame f = segments::temperature(tempC, fahrenheit);
    if (!(rh >= 0 && rh <= 100)) {
        segments::dash(f, 5);
        segments::dash(f, 7);
    } else {
        const int tenths = std::lround(rh * 10);
        if (tenths == 1000) {
            segments::whole(f, 100);
        } else {
            segments::largeDigits(f, 5, tenths / 10);
            f[8] |= 0x20;
            segments::digit(f, 9, tenths % 10);
        }
    }
    f[10] |= 0x20;  // Percent also distinguishes a missing room reading.
    return f;
}

inline Frame outdoorFrame(float tempC, float aqi, bool fahrenheit) {
    Frame f = segments::temperature(tempC, fahrenheit);
    if (aqi >= 0 && aqi <= 500) {
        segments::whole(f, std::lround(aqi));
    } else {
        segments::dash(f, 5);
        segments::dash(f, 7);
    }
    return f;
}
