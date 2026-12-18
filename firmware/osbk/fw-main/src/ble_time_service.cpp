#include "ble_time_service.h"

#include "main.h"

void Time_Set_Callbacks::updateTime(const String& new_time_str) {
    if (!verifyTimestamp(new_time_str.c_str())) {
        Serial.println("no valid time");
        return;
    }
    Serial.println("new timestamp: " + new_time_str);
    timeval newTime = convertIsoToUnixMicros(new_time_str);
    // set the internal clock to the new time
    settimeofday(&newTime, &TZ_UTC);
    Serial.println("new time sec=" + String(newTime.tv_sec) + " usec=" + String(newTime.tv_usec));

    // signal the i2c task to update the external rtc
    i2cTask.signalBtTimeUpdate();
}

void Time_Set_Callbacks::onWrite(NimBLECharacteristic* pCharacteristic,
                                 NimBLEConnInfo& /*connInfo*/) {
    const String& timestamp = pCharacteristic->getValue();
    updateTime(timestamp);
}

void BleTimeService::setupCharacteristics() {
    time_set_chr = time_set_chr
                       ? time_set_chr
                       : service->createCharacteristic(BLE_TIME_TS_UUID, NIMBLE_PROPERTY::WRITE);
    if (!time_set_chr) {
        Serial.println("Couldn't create characteristic");
    } else {
        time_set_chr->setCallbacks(&time_set_cb);
    }
}