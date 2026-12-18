#include "ble_abstract_service.h"

void BleAbstractService::setupService(NimBLEUUID uuid_) {
    if (service) {
        Serial.println("Deleting preexisting service");
        NimBLEServer* srv = service->getServer();
        srv->removeService(service, true);
        service->dump();
    }
    service = server->createService(uuid_);
    if (!service) {
        Serial.println("Creating collected data service failed.");
    }
}

void BleAbstractService::startService() {
    bool ret = service->start();
    if (!ret) {
        Serial.println("service->start() failed.");
    }
}

void BleAbstractService::begin(NimBLEServer* bleServer, NimBLEUUID uuid_) {
    server = bleServer;
    setupService(uuid_);
    setupCharacteristics();
    startService();
}

NimBLEUUID BleAbstractService::getUuid() {
    return service->getUUID();
}