#pragma once

struct Outside {
    float tempC, aqi;
};

void beginOutside(const char* ssid, const char* password, float latitude, float longitude);
Outside readOutside();
