#include "config_control.h"

#include "interface_mcu_uart_task.h"

/**
 * Parses a received configuration in the config-object and triggers the
 * config-change-event.
 *
 * Also sends the imcu-specific part to the imcu-uart-task.
 *
 * @param config the config to parse and distribute
 */
void ConfigControl::parseAndDistributeConfiguration(JsonVariantConst config) {
    // store the configuration values for the main mcu globally
    mainMcuConfiguration.updateConfiguration(config);

    // signal that the configuration has changed
    xEventGroupSetBits(xConfigChangeEventGroup, bitsToNotify);
    ESP_LOGD(TAG, "Config in flash:%s", config.as<String>().c_str());
    ESP_LOGD(TAG, "Parsed Config:%s", mainMcuConfiguration.getJson().as<String>().c_str());
}

/** Loads configuration from flash or falls back to defaults and saves them to flash. */
void ConfigControl::begin(FS* fs, SemaphoreHandle_t* mutex) {
    flashMutex = mutex;
    filesystem = fs;
    // check for configuration in flash
    xSemaphoreTake(*flashMutex, portMAX_DELAY);
    if (filesystem->exists(CONFIG_FILE_NAME)) {
        ESP_LOGI(TAG, "Found Configuration in Flash");
        File f = filesystem->open(CONFIG_FILE_NAME, FILE_READ);
        // and read if available
        JsonDocument receivedConfig;
        DeserializationError error = deserializeJson(receivedConfig, f);
        f.close();
        if (error) {
            ESP_LOGE(TAG, "on parsing a configuration from flash deserializeJson() failed: %s",
                     error.c_str());
        } else {
            parseAndDistributeConfiguration(receivedConfig);
        }
    } else {
        File f = filesystem->open(CONFIG_FILE_NAME, FILE_WRITE, true);
        serializeJson(mainMcuConfiguration.getJson(), f);
        f.close();
        filesystem->remove(String(CONFIG_FILE_NAME) + SENT_FILE_SUF);
        ESP_LOGI(TAG, "Created default configuration");
        ESP_LOGD(TAG, "Config: %s", mainMcuConfiguration.getJson().as<String>().c_str());
    }
    xSemaphoreGive(*flashMutex);
}

void ConfigControl::processNewConfig(const JsonDocument& receivedConfig) {
    if (!filesystem || !flashMutex) {
        ESP_LOGE(TAG, "ConfigControl: Call begin first!");
        return;
    }
    xSemaphoreTake(*flashMutex, portMAX_DELAY);
    // save the current configuration as old for archiving with the data later
    if (filesystem->exists(OLD_CONFIG_FILE_NAME)) {
        filesystem->remove(OLD_CONFIG_FILE_NAME);
    }
    filesystem->rename(CONFIG_FILE_NAME, OLD_CONFIG_FILE_NAME);
    ESP_LOGI(TAG, "Saved old configuration.");

    // store the configuration to flash for next poweron
    File file = filesystem->open(CONFIG_FILE_NAME, FILE_WRITE, true);
    if (!file) {
        ESP_LOGE(TAG, "Failed to open file config.json for writing.");
        xSemaphoreGive(*flashMutex);
        return;
    }
    if (!serializeJson(receivedConfig, file)) {
        ESP_LOGE(TAG, "Write failed on file config.json");
    }
    file.close();
    // and delete the .sent file to indicate that the config has changed
    if (filesystem->exists(CONFIG_FILE_NAME + String(SENT_FILE_SUF))) {
        filesystem->remove(CONFIG_FILE_NAME + String(SENT_FILE_SUF));
    }
    xSemaphoreGive(*flashMutex);

    // and distribute the new configuration to main-mcu tasks and the interface-mcu
    parseAndDistributeConfiguration(receivedConfig);
}

/**
 * Returns the complete configuration including the interface-mcu part as string from flash.
 *
 * @return String of the configuration formatted as json
 */
String ConfigControl::getCompleteConfiguration() {
    String configuration;
    JsonDocument confJson = mainMcuConfiguration.getJson();
    serializeJson(confJson, configuration);
    return configuration;
}

EventGroupHandle_t ConfigControl::getConfigChangeEventGroup() {
    return xConfigChangeEventGroup;
}

// This could be a proper view for model-view-control but this is fine for now
Configuration* ConfigControl::getConfig() {
    return &mainMcuConfiguration;
}