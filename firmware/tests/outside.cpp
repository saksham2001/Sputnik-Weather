#include "../Weather/Meteo.h"

#include <cassert>
#include <string>

using namespace meteo;

int main() {
    // 23:59 in Kathmandu (UTC+05:45) on December 26, 2026.
    constexpr time_t midnight = 1798308900;
    constexpr time_t now = midnight - 60;
    const std::string weather = R"({"utc_offset_seconds":20700,
        "current_units":{"time":"unixtime","temperature_2m":"°C"},
        "current":{"time":1798308000,"temperature_2m":13.5},
        "daily_units":{"time":"unixtime","temperature_2m_max":"°C",
            "temperature_2m_min":"°C","precipitation_probability_max":"%"},
        "daily":{"time":[1798222500],"temperature_2m_max":[22.5],
            "temperature_2m_min":[12.5],"precipitation_probability_max":[0]}})";
    const std::string air = R"({"current_units":{"time":"unixtime","us_aqi":"USAQI"},
        "current":{"time":1798308000,"us_aqi":45}})";
    Cache cache;
    auto load = [&](Feed feed, const std::string& json, time_t when = now) {
        return cache.update(feed, when, json.data(), json.size());
    };
    auto change = [](std::string json, const std::string& from, const std::string& to) {
        return json.replace(json.find(from), from.size(), to);
    };

    assert(std::isnan(cache.get(now).tempC));
    assert(load(Feed::Weather, weather) && load(Feed::Air, air));
    const Outside o = cache.get(now);
    assert(o.tempC == 13.5f && o.aqi == 45);
    assert(o.highC == 22.5f && o.lowC == 12.5f && o.precipPct == 0);
    assert(!load(Feed::Weather, weather.substr(0, weather.size() - 1)));
    assert(!load(Feed::Weather, air));
    assert(!load(Feed::Weather, weather, now + 1800));
    assert(!load(Feed::Weather, weather, now - 1000));
    for (const char* invalid : {"null", "false", "\"42\"", "-1", "501"}) {
        assert(!load(Feed::Air, change(air, ":45", std::string(":") + invalid)));
        assert(cache.get(now).aqi == 45);
    }

    const Outside next = cache.get(midnight);
    assert(std::isnan(next.highC) && std::isnan(next.lowC) && std::isnan(next.precipPct));
    assert(next.tempC == 13.5f && next.aqi == 45);
    assert(std::isnan(cache.get(1798308000 + 2700).tempC));
    assert(std::isnan(cache.get(1798308000 + 5400).aqi));

    auto tomorrow = change(weather, "1798308000", "1798308900");
    assert(!load(Feed::Weather, tomorrow, midnight));  // Yesterday's daily array.
    tomorrow = change(tomorrow, "1798222500", "1798308900");
    assert(!load(Feed::Weather, change(tomorrow, "20700", "19800"), midnight));
    assert(!load(Feed::Weather, change(tomorrow, "[0]", "[101]"), midnight));
    assert(cache.get(midnight).highC == 22.5f && std::isnan(cache.get(midnight).precipPct));
    assert(load(Feed::Weather, change(tomorrow, "[0]", "[100]"), midnight));
    assert(cache.get(midnight).precipPct == 100);

    cache = {};
    assert(!load(Feed::Weather, change(weather, "[22.5]", "[null]")));
    assert(std::isnan(cache.get(now).highC) && cache.get(now).lowC == 12.5f);
    cache = {};
    assert(!load(Feed::Weather, change(weather, "[22.5]", "[10]")));
    assert(std::isnan(cache.get(now).lowC) && cache.get(now).precipPct == 0);
    cache = {};
    assert(!load(Feed::Weather, change(weather, "13.5", "null")));
    assert(std::isnan(cache.get(now).tempC) && cache.get(now).highC == 22.5f);
}
