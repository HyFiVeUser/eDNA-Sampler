#ifndef BLE_LIVE_DATA_SERVICE_H
#define BLE_LIVE_DATA_SERVICE_H

#include <Arduino.h>
#include <NimBLEDevice.h>

#include "utilities.h"
#include "ble_abstract_service.h"
#include "config-model/sensor_parameter.h"

#define BLE_LIVE_DATA_SERVICE_UUID "00000000" BLE_BASE_UUID
#define BLE_LDS_PARAM_COUNT_CHR_UUID "00000100" BLE_BASE_UUID
#define BLE_LDS_PARAM_READING_CHR_UUID "00000200" BLE_BASE_UUID

/**
 * Class implementing the BLE-Service for publishing live measurements to the app.
 */
class BleLiveDataService : public BleAbstractService {
   private:
    static constexpr const char* TAG = "BLELiveDataService";
    NimBLECharacteristic* countCharacteristic;
    NimBLECharacteristic* readingCharacteristic;
    std::vector<SensorParameter> params;

    void setupCharacteristics();
    void updateCount();

   public:
    // BleLiveDataService();
    void begin(NimBLEServer* bleServer, const std::vector<SensorParameter>& sensorParameters);
    void setParameters(const std::vector<SensorParameter>& sensorParameters);
    void updateMeasurement(const String& measurementJson);
    void updateMeasurement(const char* measurementJson);
};
#endif