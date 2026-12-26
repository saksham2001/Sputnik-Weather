#include "Panel.h"

#include <Arduino.h>
#include <Wire.h>
#include <initializer_list>

namespace {
constexpr uint8_t resetPin = 47;
constexpr uint8_t busyPin = 21;

bool send(uint8_t address, const uint8_t* data, size_t length) {
    Wire.beginTransmission(address);
    const size_t written = Wire.write(data, length);
    return Wire.endTransmission() == 0 && written == length;
}

bool command(std::initializer_list<uint8_t> bytes) {
    return send(0x3c, bytes.begin(), bytes.size());
}

// IST7134 frame time is (divider + 1) * 20 ms. Use local panel temperature,
// falling back to the room-temperature waveform if the sensor is absent.
uint8_t divider(float roomC) {
    if (roomC < 5) return 0x31;
    if (roomC < 10) return 0x22;
    if (roomC < 15) return 0x18;
    if (roomC < 20) return 0x13;
    return 0x0e;
}

bool refresh(const Frame& frame, float roomC, void (*idle)()) {
    if (!command({0x2b})) return false;  // Power on
    delay(10);
    if (!command({0xa7, 0xe0})) return false;
    delay(10);
    if (!command({0x7e, 0x81, 0xb4})) return false;
    delay(10);

    // Waveshare's five-frame full waveform works without a previous image.
    if (!command({0xe7, divider(roomC)}) ||
        !command({0x82, 0x28, 0x20, 0xa8, 0xa0, 0x50, 0x65}) ||
        !command({0xac, 0x2b, 0x40, 0xa9, 0xa8}) ||
        !send(0x3d, frame.data(), frame.size()) ||
        !command({0xab, 0xaa, 0xaf})) return false;

    // BUSY_N goes low during refresh. Require both edges so a loose lead
    // cannot be mistaken for a completed transfer.
    const uint32_t start = millis();
    bool busy = false;
    while (millis() - start < 7000) {
        delay(10);
        if (idle) idle();  // The bus is free during the waveform.
        if (digitalRead(busyPin) == LOW) {
            busy = true;
        } else if (busy) {
            delay(10);
            return true;
        }
    }
    return false;
}
}  // namespace

void beginPanel() {
    pinMode(busyPin, INPUT_PULLUP);
    pinMode(resetPin, OUTPUT);
    digitalWrite(resetPin, HIGH);
}

bool writePanel(const Frame& frame, float roomC, void (*idle)()) {
    auto wait = [idle](uint32_t ms) {
        const uint32_t start = millis();
        while (millis() - start < ms) {
            delay(10);
            if (idle) idle();
        }
    };
    wait(200);
    digitalWrite(resetPin, LOW);
    delay(20);
    digitalWrite(resetPin, HIGH);
    wait(300);

    const bool complete = refresh(frame, roomC, idle);
    // Always disable the high-voltage supply and sleep. RST also gates the
    // module supply, so power-cycle it if shutdown cannot be confirmed.
    if (!command({0xae, 0x28, 0xad}) || !complete) {
        digitalWrite(resetPin, LOW);
        delay(20);
        digitalWrite(resetPin, HIGH);
        return false;
    }
    return true;
}
