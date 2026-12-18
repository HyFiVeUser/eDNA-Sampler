#ifndef BLE_CALIBRATION_SERVICE_H
#define BLE_CALIBRATION_SERVICE_H

#include <Arduino.h>
#include <NimBLEDevice.h>

#include "ble_abstract_service.h"
#include "ble_transport.h"

#define BLE_CALIBRATION_SERVICE_UUID "00040000" BLE_BASE_UUID

#define BLE_CALIBRATION_REQ_UUID "00040100" BLE_BASE_UUID

class Calibration_Callbacks : public NimBLECharacteristicCallbacks {
    Transfer_Packet_Receiver calibration_request_receiver;

    void onWrite(NimBLECharacteristic* pCharacteristic, NimBLEConnInfo& connInfo) override;
};

class BleCalibrationService : public BleAbstractService {
   private:
    Calibration_Callbacks calibration_chr_cb = {};

    void setupCharacteristics() {
        calibration_chr = calibration_chr ? calibration_chr
                                          : service->createCharacteristic(
                                                BLE_CALIBRATION_REQ_UUID,
                                                NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::INDICATE);
        if (!calibration_chr) {
            Serial.println("Couldn't create characteristic");
        } else {
            calibration_chr->setCallbacks(&calibration_chr_cb);
        }
    }

   public:
    void begin(NimBLEServer* bleServer) {
        BleAbstractService::begin(bleServer, NimBLEUUID(BLE_CALIBRATION_REQ_UUID));
    }

    NimBLECharacteristic* calibration_chr = nullptr;
};

#endif