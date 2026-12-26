#include "../Weather/Segments.h"

#include <cassert>

int main() {
    // Full wire frames, including the unused byte and white background.
    const Frame room = {
        0x00, 0xfd, 0x17, 0xf5, 0x3f, 0xf7, 0x1d, 0xff,
        0x3d, 0x21, 0x3f, 0x47, 0x1f, 0x05, 0x00, 0x00
    };
    assert(roomFrame(23.4f, 56.7f, false) == room);

    const Frame outside = {  // 104.0 °F, AQI 123
        0x1f, 0xbf, 0x1f, 0x47, 0x3f, 0x00, 0x1f, 0xfd,
        0x17, 0xf5, 0x1f, 0xbf, 0x1f, 0x06, 0x00, 0x00
    };
    assert(outdoorFrame(40, 123, true) == outside);

    const Frame cold = {  // −9.9 °C, 100% RH
        0x00, 0x44, 0x04, 0xf7, 0x3f, 0x00, 0x1f, 0xbf,
        0x1f, 0xbf, 0x3f, 0xf7, 0x1f, 0x05, 0x00, 0x00
    };
    assert(roomFrame(-9.9f, 100, false) == cold);
    assert(roomFrame(-9.9f, 99.96f, false) == cold);
    const auto ten = outdoorFrame(-9.99f, 42.1f, false);
    assert(ten[0] == 0x04 && ten[1] == 0 && ten[2] == 0x1f && ten[3] == 0xbf);
    assert(ten[5] == 0x47 && ten[6] == 0x1f && ten[7] == 0xfd && ten[8] == 0x17);
    assert(ten[9] == 0 && ten[10] == 0);
    assert(roomFrame(-0.01f, 0, false) == roomFrame(0, 0, false));

    const Frame missing = {
        0x00, 0x44, 0x04, 0x44, 0x04, 0x44, 0x04, 0x44,
        0x04, 0x00, 0x00, 0x00, 0x00, 0x05, 0x00, 0x00
    };
    assert(outdoorFrame(NAN, NAN, false) == missing);
    assert(outdoorFrame(-100, -1, false) == missing);
    assert(outdoorFrame(200, 501, false) == missing);
    assert(outdoorFrame(INFINITY, INFINITY, false) == missing);
    const auto maximum = outdoorFrame(1999 * 0.1f, 500, false);
    assert(maximum[0] == 0x1f && maximum[5] == 0xf7 && maximum[9] == 0xbf);
    assert(roomFrame(23, NAN, false) == roomFrame(23, -1, false));
    assert(roomFrame(23, NAN, false) == roomFrame(23, 101, false));
    const auto humidityOnly = roomFrame(NAN, 56.7f, false);
    assert(humidityOnly[1] == 0x44 && humidityOnly[3] == 0x44);
    for (int i = 5; i <= 10; ++i) assert(humidityOnly[i] == room[i]);
    assert(roomFrame(NAN, NAN, false)[10] == 0x20);

    const Frame indoor = {  // Air, IAQ 68
        0x00, 0x7f, 0x1f, 0x00, 0x1d, 0xff, 0x1d, 0xff,
        0x1f, 0x00, 0x00, 0x3f, 0x00, 0x00, 0x00, 0x00
    };
    assert(airFrame(67.6f) == indoor);
    assert(airFrame(-1) == airFrame(NAN) && airFrame(501) == airFrame(NAN));
    const Frame high = {  // 27 H, 65%
        0x00, 0xfd, 0x17, 0x21, 0x1f, 0xff, 0x1d, 0xf7,
        0x1d, 0x00, 0x20, 0x5f, 0x1f, 0x05, 0x00, 0x00
    };
    assert(forecastFrame(Extreme::high, 26.5f, 65, false) == high);
    const Frame low = {  // −14 L, 100%
        0x04, 0x00, 0x1f, 0x47, 0x1f, 0x00, 0x1f, 0xbf,
        0x1f, 0xbf, 0x3f, 0x9f, 0x10, 0x05, 0x00, 0x00
    };
    assert(forecastFrame(Extreme::low, -14.2f, 100, false) == low);
    const auto hot = forecastFrame(Extreme::high, 40, NAN, true);
    assert(hot[0] == 0x1f && hot[1] == 0xbf && hot[3] == 0x47 && hot[13] == 6);
    assert(hot[5] == 0x44 && hot[7] == 0x44 && hot[10] == 0x20);
    assert(forecastFrame(Extreme::high, 40, 101, true) == hot);
    for (int aqi = 0; aqi <= 500; ++aqi) {
        const auto f = outdoorFrame(0, aqi, false);
        const auto sensor = airFrame(aqi);
        for (int i = 5; i <= 10; ++i) assert(sensor[i] == f[i]);
        assert((f[8] & 0x20) == 0 && (f[10] & 0x20) == 0);
        assert((f[9] != 0 || f[10] != 0) == (aqi >= 100));
    }
}
