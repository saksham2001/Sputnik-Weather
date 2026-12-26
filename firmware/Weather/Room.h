#pragma once

#include <cmath>

struct Room {
    float tempC = NAN;
    float humidity = NAN;
    float iaq = NAN;
};

void beginRoom(float offsetC);
Room readRoom();
