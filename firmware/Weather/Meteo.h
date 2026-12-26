#pragma once

#include <ArduinoJson.h>
#include <cmath>
#include <ctime>

namespace meteo {

struct Field {
    const char* endpoint;
    const char* key;
    const char* unit;
    float low, high;
    int interval;
};

constexpr Field temperature{"https://api.open-meteo.com/v1/forecast",
                            "temperature_2m", "°C", -95, 65, 900};
constexpr Field air{"https://air-quality-api.open-meteo.com/v1/air-quality",
                    "us_aqi", "USAQI", 0, 500, 3600};

struct Reading {
    float value = NAN;
    time_t at = 0;

    float get(const Field& field, time_t now) const {
        // Allow two missed 15-minute polls after the model interval ends.
        const double age = difftime(now, at);
        return age >= -120 && age < field.interval + 1800 ? value : NAN;
    }
};

inline bool update(Reading& reading, const Field& field, time_t now, const char* data, size_t size) {
    JsonDocument doc;
    if (deserializeJson(doc, data, size)) return false;
    JsonObjectConst units = doc["current_units"];
    JsonObjectConst current = doc["current"];
    if (units["time"] != "unixtime" || units[field.key] != field.unit ||
        !current["time"].is<time_t>() || !current[field.key].is<float>()) return false;

    const float value = current[field.key].as<float>();
    const time_t at = current["time"].as<time_t>();
    const double age = difftime(now, at);
    if (!(value >= field.low && value <= field.high) ||
        at < reading.at || age < -120 || age > field.interval + 300) return false;
    reading = {value, at};
    return true;
}

}  // namespace meteo
