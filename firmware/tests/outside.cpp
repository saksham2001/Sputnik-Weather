#include "../Weather/Meteo.h"

#include <cassert>
#include <cstdio>
#include <cstring>

using namespace meteo;

int main() {
    constexpr time_t now = 1798303826;
    const char weather[] = R"({"current_units":{"time":"unixtime","temperature_2m":"°C"},
        "current":{"time":1798303500,"temperature_2m":4.3}})";
    const char pollution[] = R"({"current_units":{"time":"unixtime","us_aqi":"USAQI"},
        "current":{"time":1798300800,"us_aqi":45}})";

    Reading t, a;
    assert(std::isnan(t.get(temperature, now)));
    assert(update(t, temperature, now, weather, strlen(weather)));
    assert(update(a, air, now, pollution, strlen(pollution)));
    assert(t.get(temperature, now) == 4.3f && a.get(air, now) == 45);
    assert(std::isnan(t.get(temperature, t.at + 2700)));
    assert(a.get(air, a.at + 5399) == 45 && std::isnan(a.get(air, a.at + 5400)));

    assert(!update(t, temperature, now, weather, strlen(weather) - 1));
    assert(!update(t, temperature, now, pollution, strlen(pollution)));
    assert(!update(t, temperature, now + 1800, weather, strlen(weather)));
    assert(!update(t, temperature, now - 900, weather, strlen(weather)));
    assert(t.get(temperature, now) == 4.3f);

    for (const char* invalid : {"null", "false", "\"42\"", "-1", "501"}) {
        char json[160];
        snprintf(json, sizeof(json), R"({"current_units":{"time":"unixtime","us_aqi":"USAQI"},
            "current":{"time":1798300800,"us_aqi":%s}})", invalid);
        assert(!update(a, air, now, json, strlen(json)));
        assert(a.get(air, now) == 45);
    }
}
