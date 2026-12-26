#include "Room.h"

#include <Preferences.h>
#include <bsec2.h>

namespace {
// BSEC defaults to 1.8 V heater compensation. Sputnik supplies 3.38 V.
constexpr uint8_t profile[] = {
#include "config/bme688/bme688_sel_33v_3s_4d/bsec_selectivity.txt"
};
static_assert(sizeof(profile) == BSEC_MAX_PROPERTY_BLOB_SIZE);
constexpr uint32_t saveInterval = 6 * 60 * 60 * 1000;
constexpr uint32_t staleAfter = 15000;

Bsec2 bsec;
Preferences prefs;
uint8_t state[BSEC_MAX_STATE_BLOB_SIZE];
bool haveState, running;
uint32_t lastSample, lastSave;
int64_t lastStamp;
Room latest;

bool configure() {
    return bsec.begin(BME68X_I2C_ADDR_LOW, Wire) && bsec.setConfig(profile);
}

bool start() {
    latest = {};
    lastSample = millis();
    lastStamp = -1;
    if (!configure()) return false;
    if (haveState && !bsec.setState(state)) {
        // An incompatible snapshot must not prevent a fresh calibration.
        haveState = false;
        lastSave = lastSample - saveInterval;
        if (!configure()) return false;
    }
    bsecSensor outputs[] = {BSEC_OUTPUT_SENSOR_HEAT_COMPENSATED_TEMPERATURE,
                            BSEC_OUTPUT_SENSOR_HEAT_COMPENSATED_HUMIDITY, BSEC_OUTPUT_IAQ};
    return bsec.updateSubscription(outputs, ARRAY_LEN(outputs), BSEC_SAMPLE_RATE_LP);
}
}  // namespace

void beginRoom(float offsetC) {
    bsec.setTemperatureOffset(offsetC);
    haveState = prefs.begin("weather-room") && prefs.isKey("bsec") &&
                prefs.getBytes("bsec", state, sizeof(state)) == sizeof(state);
    lastSave = millis() - (haveState ? 0 : saveInterval);
    running = start();
}

Room readRoom() {
    const uint32_t now = millis();
    if (now - lastSample >= staleAfter) running = start();
    if (!running || !bsec.run()) return latest;

    // run() also succeeds between samples, with the previous outputs still present.
    const auto t = bsec.getData(BSEC_OUTPUT_SENSOR_HEAT_COMPENSATED_TEMPERATURE);
    if (!t.sensor_id || t.time_stamp == lastStamp) return latest;
    const auto h = bsec.getData(BSEC_OUTPUT_SENSOR_HEAT_COMPENSATED_HUMIDITY);
    const auto air = bsec.getData(BSEC_OUTPUT_IAQ);
    lastStamp = t.time_stamp;
    lastSample = now;
    const bool calibrated = air.sensor_id && air.accuracy == 3 && air.signal >= 0 && air.signal <= 500;
    latest = {t.signal, h.sensor_id ? h.signal : NAN, calibrated ? air.signal : NAN};

    if (calibrated && now - lastSave >= saveInterval) {
        lastSave = now;
        haveState = bsec.getState(state);
        if (haveState) prefs.putBytes("bsec", state, sizeof(state));
    }
    return latest;
}
