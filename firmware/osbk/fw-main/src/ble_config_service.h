#ifndef BLE_CONFIG_SERVICE_H
#define BLE_CONFIG_SERVICE_H

#include <Arduino.h>
#include <NimBLEDevice.h>

#include "utilities.h"
#include "ble_abstract_service.h"
#include "ble_transport.h"
#include "config_handler_task.h"

#define BLE_CONFIG_SERVICE_UUID "00010000" BLE_BASE_UUID
#define BLE_CS_CONFIG_UUID "00010100" BLE_BASE_UUID

class Config_Callbacks : public NimBLECharacteristicCallbacks {
    static constexpr const char* TAG = "Config_Callbacks";
    Transfer_Packet_Receiver config_request_receiver = {};
    uint16_t last_connection_mtu = DEFAULT_ATT_MTU;

    DynamicMailboxSender<JsonDocument> configQueueSender;
    /**
     * list filenames present in the imcu-code folder and return as string containing json array.
     *
     * @return json-array of files as String
     */
    String listFiles();

    /**
     * Save a file in the imcu-code folder.
     *
     * @param filename the name
     * @param content file content as String
     */
    void saveFile(String filename, String content);

    /**
     * Read the content of a file in the imcu-code folder.
     *
     * @param filename name of the file to read
     * @param content pointer to a string to write the content to
     * @return 0 if successful, -1 if opening file failed
     */
    int readFile(String filename, String* content);

    /**
     * Remove the files from the imcu-code folder, that are not referenced in the current
     * configuration.
     *
     * @return 0 on success. 1 if opening directory failed
     */
    int cleanupCodeFiles(const JsonArray& necessaryFiles);

    String strip_filename(const String& rx_msg, int max_filename_sz);

    void parseMessage(const String& msg, NimBLECharacteristic* chr);

    void onWrite(NimBLECharacteristic* pCharacteristic, NimBLEConnInfo& connInfo) override;

   public:
    Config_Callbacks(const DynamicMailboxSender<JsonDocument>& configQueueSender)
        : configQueueSender(configQueueSender) {}
};

/**
 * Class implementing the BLE-Service for transmitting collected data.
 */
class BleConfigService : public BleAbstractService {
   private:
    static constexpr const char* TAG = "BleConfigService";
    Config_Callbacks config_files_chr_cb;

    void addCharacteristic(NimBLECharacteristic** chr, const char* uuid, uint32_t props);

    void setupCharacteristics();

   public:
    BleConfigService(const DynamicMailboxSender<JsonDocument>& configQueueSender)
        : config_files_chr_cb(configQueueSender) {}

    void begin(NimBLEServer* bleServer) {
        BleAbstractService::begin(bleServer, NimBLEUUID(BLE_CONFIG_SERVICE_UUID));
    }
    NimBLECharacteristic* config_files_chr;
};
#endif
