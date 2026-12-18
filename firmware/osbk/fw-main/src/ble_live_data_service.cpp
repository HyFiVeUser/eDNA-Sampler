#include "ble_live_data_service.h"

void BleLiveDataService::setupCharacteristics() {
    if (!countCharacteristic) {
        countCharacteristic =
            service->createCharacteristic(BLE_LDS_PARAM_COUNT_CHR_UUID, NIMBLE_PROPERTY::READ);
    }
    if (!countCharacteristic) {
        ESP_LOGE(TAG, "Couldn't create characteristic for the parameter count.");
    }

    updateCount();

    if (!readingCharacteristic) {
        readingCharacteristic = service->createCharacteristic(
            BLE_LDS_PARAM_READING_CHR_UUID, NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);
    }
    if (!readingCharacteristic) {
        ESP_LOGE(TAG, "Couldn't create characteristic for readings.");
    }
}

void BleLiveDataService::updateCount() {
    size_t num_params = params.size();
    if (num_params > MAX_SENSOR_PARAMETERS) {
        num_params = MAX_SENSOR_PARAMETERS;
    }
    countCharacteristic->setValue(num_params);
}

void BleLiveDataService::begin(NimBLEServer* bleServer,
                               const std::vector<SensorParameter>& sensorParameters) {
    params = sensorParameters;
    BleAbstractService::begin(bleServer, NimBLEUUID(BLE_LIVE_DATA_SERVICE_UUID));
}

void BleLiveDataService::setParameters(const std::vector<SensorParameter>& sensorParameters) {
    params = sensorParameters;
    updateCount();
}

void BleLiveDataService::updateMeasurement(const char* measurementJson) {
    readingCharacteristic->setValue(measurementJson);
    readingCharacteristic->notify();
}

void BleLiveDataService::updateMeasurement(const String& measurementJson) {
    updateMeasurement(measurementJson.c_str());
}