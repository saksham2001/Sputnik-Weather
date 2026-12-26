#include <Wire.h>
#include <esp32-hal-rmt.h>

#include "Panel.h"
#include "Station.h"
#if __has_include("WeatherLocal.h")
#include "WeatherLocal.h"
#endif

constexpr bool fahrenheit = false;
constexpr float offsetC = 0;  // Subtract measured enclosure heating.
constexpr uint8_t buttonPin = 8;
constexpr uint8_t ledPin = 18;

Station station;
Room room;
bool ledReady;

void setLight(uint32_t grb) {
    static uint32_t previous = UINT32_MAX;
    if (!ledReady || previous == grb) return;
    rmt_data_t waveform[24]{};
    for (unsigned i = 0; i < 24; ++i) {
        const bool one = grb & (1u << (23 - i));
        // At 10 MHz D1 expects 0.3/0.9 us for zero and 0.9/0.3 us for one.
        waveform[i].level0 = 1;
        waveform[i].duration0 = one ? 9 : 3;
        waveform[i].duration1 = one ? 3 : 9;
    }
    if (rmtWrite(ledPin, waveform, 24, 100)) previous = grb;
    delayMicroseconds(300);
}

void sample() {
    room = readRoom();
    const uint32_t now = millis();
    station.button(digitalRead(buttonPin) == LOW, now);
    setLight(station.lamp(room, now));
}

void setup() {
    for (int pin : {7, 2, 48}) {  // Amplifier enable, microphone clock, LCD backlight
        pinMode(pin, OUTPUT);
        digitalWrite(pin, LOW);
    }
    pinMode(4, INPUT);
    pinMode(buttonPin, INPUT_PULLUP);
    ledReady = rmtInit(ledPin, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, 10000000) &&
               rmtSetEOT(ledPin, LOW);
    setLight(0);
    Serial.begin(115200);
    Wire.begin(5, 6, 100000);
    beginPanel();
    beginRoom(offsetC);
#if __has_include("WeatherLocal.h")
    beginOutside(ssid, password, latitude, longitude);
#endif
}

void loop() {
    sample();
    const uint32_t now = millis();
    if (station.due(now, room)) {
        const Outside weather = readOutside();
        const bool outdoor = station.nextPage(room, weather);
        const Frame frame = outdoor ? outdoorFrame(weather.tempC, weather.aqi, fahrenheit)
                                    : roomFrame(room.tempC, room.humidity, fahrenheit);
        Serial.printf("Room %.1f C %.1f %% IAQ %.0f | Outside %.1f C AQI %.0f\n",
                      room.tempC, room.humidity, room.iaq, weather.tempC, weather.aqi);
        if (station.needsWrite(frame, now)) {
            if (writePanel(frame, room.tempC, sample)) {
                station.displayed(frame, outdoor, millis());
            } else {
                station.failed();
                Serial.println("Panel write failed. Check power, SDA/SCL, RST and BUSY.");
            }
        }
    }
    delay(10);
}
