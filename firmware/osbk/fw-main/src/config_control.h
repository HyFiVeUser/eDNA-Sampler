#ifndef CONFIG_CONTROL_H
#define CONFIG_CONTROL_H
#include <Arduino.h>
#include <ArduinoJson.h>
#include <FS.h>
#include "config-model/configuration.h"

class ConfigControl {
   private:
    static constexpr const char* TAG = "ConfigControl";
    // filename of the config on the littleFS-flash
    static constexpr const char* CONFIG_FILE_NAME = "/config.json";
    static constexpr const char* OLD_CONFIG_FILE_NAME = "/old.json";

    /** containing the main mcus configuration */
    Configuration mainMcuConfiguration;

    /** event group for signaling a change in configuration */
    EventGroupHandle_t xConfigChangeEventGroup;

    /** to store the received configuration */

    /** the interface-mcu-specific part of the configuration */
    JsonDocument interfaceConfJson;

    EventBits_t bitsToNotify;

    SemaphoreHandle_t* flashMutex = nullptr;

    FS* filesystem = nullptr;

    void parseAndDistributeConfiguration(JsonVariantConst config);

   public:
    ConfigControl(EventBits_t bitsToNotify) : mainMcuConfiguration(), bitsToNotify(bitsToNotify) {
        xConfigChangeEventGroup = xEventGroupCreate();
    }

    void begin(FS* fs, SemaphoreHandle_t* mutex);

    void processNewConfig(const JsonDocument& receivedConfig);

    String getCompleteConfiguration();

    EventGroupHandle_t getConfigChangeEventGroup();

    Configuration* getConfig();
};
#endif