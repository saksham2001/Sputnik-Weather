#pragma once

#include "Outside.h"
#include <ArduinoJson.h>
#include <ctime>

namespace meteo {

enum class Feed { Weather, Air };

struct Reading {
    float value = NAN;
    time_t at = 0;

    bool store(float candidate, time_t stamp) {
        if (!std::isfinite(candidate) || stamp < at) return false;
        value = candidate;
        at = stamp;
        return true;
    }

    float get(time_t now, int interval = 900) const {
        // Allow two missed 15-minute polls after the model interval ends.
        const double age = difftime(now, at);
        return age >= -120 && age < interval + 1800 ? value : NAN;
    }
};

inline float number(JsonVariantConst item, JsonVariantConst unit, const char* expected,
                    float low, float high) {
    if (unit != expected || !item.is<float>()) return NAN;
    const float value = item.as<float>();
    return value >= low && value <= high ? value : NAN;
}

struct Cache {
    Reading temperature, air, high, low, precip;
    time_t midnight = 0;

    Outside get(time_t now) const {
        Outside out{temperature.get(now), air.get(now, 3600)};
        if (now >= midnight && now - midnight < 86400) {
            out.highC = high.get(now);
            out.lowC = low.get(now);
            out.precipPct = precip.get(now);
        }
        return out;
    }

    // Keep valid fields independently. An incomplete reply requests a quicker retry.
    bool update(Feed feed, time_t now, const char* data, size_t size) {
        JsonDocument doc;
        if (deserializeJson(doc, data, size) || doc["error"] == true) return false;
        JsonObjectConst units = doc["current_units"];
        JsonObjectConst current = doc["current"];
        if (units["time"] != "unixtime" || !current["time"].is<time_t>()) return false;
        const time_t at = current["time"].as<time_t>();
        const double age = difftime(now, at);
        if (age < -120 || age > (feed == Feed::Air ? 3600 : 900) + 300) return false;
        if (feed == Feed::Air) {
            return air.store(number(current["us_aqi"], units["us_aqi"], "USAQI", 0, 500), at);
        }

        const bool tempOK = temperature.store(
            number(current["temperature_2m"], units["temperature_2m"], "°C", -95, 65), at);

        // The API gives local midnight as a Unix timestamp, including fractional zones.
        JsonObjectConst daily = doc["daily"];
        JsonObjectConst dailyUnits = doc["daily_units"];
        if (!doc["utc_offset_seconds"].is<int>() || dailyUnits["time"] != "unixtime" ||
            daily["time"].size() != 1 || !daily["time"][0].is<time_t>()) return false;
        const int offset = doc["utc_offset_seconds"];
        if (offset < -43200 || offset > 50400 || offset % 900) return false;
        const time_t start = now - (now + offset) % 86400;
        if (daily["time"][0] != start || at < start || at >= start + 86400) return false;
        if (midnight != start) {
            midnight = start;
            high = low = precip = {};
        }

        auto today = [&](const char* key, const char* unit, float min, float max) -> float {
            if (daily[key].size() != 1) return NAN;
            return number(daily[key][0], dailyUnits[key], unit, min, max);
        };
        const float hi = today("temperature_2m_max", "°C", -95, 65);
        const float lo = today("temperature_2m_min", "°C", -95, 65);
        const bool precipOK = precip.store(today("precipitation_probability_max", "%", 0, 100), at);
        if (lo > hi) return false;
        const bool highOK = high.store(hi, at);
        const bool lowOK = low.store(lo, at);
        // A partial correction can invalidate the opposite, previously cached extreme.
        if (high.value < low.value) {
            if (highOK) low = {};
            else high = {};
        }
        return tempOK && precipOK && highOK && lowOK;
    }
};

}  // namespace meteo
