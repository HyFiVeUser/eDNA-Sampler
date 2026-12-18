#ifndef BLE_ABSTRACT_SERVICE_H
#define BLE_ABSTRACT_SERVICE_H

#include <Arduino.h>
#include <NimBLEDevice.h>
#include <ArduinoJson.h>

#define BLE_BASE_UUID "-83a3-449e-afeb-52e55909e63c"

/**
 * Abstract class implementing a template for the different BLE-Services
 */
class BleAbstractService {
   protected:
    NimBLEServer* server;
    NimBLEService* service;

    void setupService(NimBLEUUID uuid_);
    void startService();

    virtual void setupCharacteristics() = 0;  // todo can be input to begin?

   public:
    void begin(NimBLEServer* bleServer, NimBLEUUID uuid_);
    NimBLEUUID getUuid();
};
#endif