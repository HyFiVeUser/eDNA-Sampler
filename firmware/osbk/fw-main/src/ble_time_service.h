#ifndef BLE_TIME_SERVICE_H
#define BLE_TIME_SERVICE_H

#include <Arduino.h>
#include <NimBLEDevice.h>

#include "ble_abstract_service.h"
#include "i2c_task.h"
#include "timestamp_helper.h"

#define BLE_TIME_SERVICE_UUID "00030000" BLE_BASE_UUID

#define BLE_TIME_TS_UUID "00030100" BLE_BASE_UUID

class Time_Set_Callbacks : public NimBLECharacteristicCallbacks {
    void updateTime(const String& new_time_str);

    void onWrite(NimBLECharacteristic* pCharacteristic, NimBLEConnInfo& /*connInfo*/) override;
};

class BleTimeService : public BleAbstractService {
   private:
    Time_Set_Callbacks time_set_cb = {};
    void setupCharacteristics();

   public:
    void begin(NimBLEServer* bleServer) {
        BleAbstractService::begin(bleServer, NimBLEUUID(BLE_TIME_SERVICE_UUID));
    }

    NimBLECharacteristic* time_set_chr = nullptr;
};

#endif