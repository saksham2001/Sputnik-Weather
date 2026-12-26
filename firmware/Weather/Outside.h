#pragma once

#include <cmath>

struct Outside {
    float tempC = NAN, aqi = NAN;
    float highC = NAN, lowC = NAN, precipPct = NAN;
};

void beginOutside(const char* ssid, const char* password, float latitude, float longitude);
Outside readOutside();
