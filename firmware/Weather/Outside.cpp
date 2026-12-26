#include "Outside.h"
#include "Meteo.h"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_crt_bundle.h>
#include <esp_http_client.h>

namespace {
struct {
    char ssid[33], password[65];
    float latitude, longitude;
} config;

meteo::Cache latest;
portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;

bool fetch(meteo::Cache& cache, meteo::Feed feed) {
    const bool weather = feed == meteo::Feed::Weather;
    const char* endpoint = weather ? "https://api.open-meteo.com/v1/forecast"
                                   : "https://air-quality-api.open-meteo.com/v1/air-quality";
    const char* fields = weather
        ? "temperature_2m&timezone=auto&forecast_days=1"
          "&daily=temperature_2m_max,temperature_2m_min,precipitation_probability_max"
        : "us_aqi";
    char url[256];
    const int len = snprintf(url, sizeof(url), "%s?latitude=%.4f&longitude=%.4f&current=%s&timeformat=unixtime",
                             endpoint, config.latitude, config.longitude, fields);
    if (len <= 0 || len >= int(sizeof(url))) return false;

    esp_http_client_config_t options{};
    options.url = url;
    options.crt_bundle_attach = esp_crt_bundle_attach;
    options.timeout_ms = 10000;
    auto client = esp_http_client_init(&options);
    if (!client) return false;

    char body[1024];
    int size = 0;
    if (esp_http_client_open(client, 0) == ESP_OK &&
        esp_http_client_fetch_headers(client) >= 0 && esp_http_client_get_status_code(client) == 200) {
        size = esp_http_client_read(client, body, sizeof(body));
        if (!esp_http_client_is_complete_data_received(client)) size = 0;
    }
    esp_http_client_cleanup(client);
    return size > 0 && size < int(sizeof(body)) && cache.update(feed, time(nullptr), body, size);
}

void poll(void*) {
    WiFi.persistent(false);
    WiFi.setAutoReconnect(false);
    bool clockStarted = false;
    meteo::Cache cache;
    for (;;) {
        if (!WiFi.isConnected()) {
            WiFi.begin(config.ssid, config.password);
            for (int i = 0; i < 30 && !WiFi.isConnected(); ++i) delay(1000);
            if (!WiFi.isConnected()) continue;
        }
        if (!clockStarted) {
            configTime(0, 0, "time.cloudflare.com", "pool.ntp.org");
            clockStarted = true;
        }
        if (time(nullptr) < 1704067200) {  // Wait for a plausible UTC clock (2024+).
            delay(1000);
            continue;
        }

        const bool weather = fetch(cache, meteo::Feed::Weather);
        const bool air = fetch(cache, meteo::Feed::Air);
        portENTER_CRITICAL(&lock);
        latest = cache;
        portEXIT_CRITICAL(&lock);
        // Poll just after each quarter hour, including the location's midnight.
        const time_t now = time(nullptr);
        if (weather && now >= cache.midnight + 86400) continue;  // Midnight during the air request.
        const int interval = weather && air ? 900 : 180;
        delay((interval - now % interval + 5) * 1000);
    }
}
}  // namespace

void beginOutside(const char* ssid, const char* password, float latitude, float longitude) {
    static TaskHandle_t worker = nullptr;
    if (worker || !ssid || !*ssid || !password || strlen(ssid) > 32 || strlen(password) > 64 ||
        !(fabsf(latitude) <= 90 && fabsf(longitude) <= 180)) return;
    strcpy(config.ssid, ssid);
    strcpy(config.password, password);
    config.latitude = latitude;
    config.longitude = longitude;
    xTaskCreate(poll, "weather", 12288, nullptr, 1, &worker);
}

Outside readOutside() {
    portENTER_CRITICAL(&lock);
    const meteo::Cache snapshot = latest;
    portEXIT_CRITICAL(&lock);
    return snapshot.get(time(nullptr));
}
