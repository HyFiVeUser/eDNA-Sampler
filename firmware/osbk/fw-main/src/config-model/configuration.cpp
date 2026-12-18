/*
 * Includes
 */
#include "configuration.h"
#include "json_helper.h"

/*
 * Constants
 */
constexpr int MAX_READERS = 5;

constexpr const char* INITIAL_CONFIG = "{}";

/*
 * Public methods
 */

Configuration::Configuration(JsonVariantConst configJson) {
    init(configJson);
}

Configuration::Configuration() {
    JsonDocument configJson;
    deserializeJson(configJson, INITIAL_CONFIG);
    init(configJson.as<JsonVariantConst>());
}

String Configuration::getDatanodeAddress() {
    return getThreadsafe(datanodeAddress);
}

String Configuration::getWifiSsid() {
    return getThreadsafe(wifiSsid);
}

String Configuration::getWifiPassword() {
    return getThreadsafe(wifiPassword);
}

String Configuration::getItemUuid() {
    return getThreadsafe(itemUuid);
}

String Configuration::getItemToken() {
    return getThreadsafe(itemToken);
}

String Configuration::getBluetoothName() {
    return getThreadsafe(bluetoothName);
}

int Configuration::getPoweroffThresholdMs() {
    return getThreadsafe(poweroffThresholdMs);
}

bool Configuration::getPoweroffEnable() {
    return getThreadsafe(poweroffEnable);
}

int64_t Configuration::getMeasurementStart() {
    return getThreadsafe(measurementStart);
}

int64_t Configuration::getMeasurementStop() {
    return getThreadsafe(measurementStop);
}

std::vector<String> Configuration::getSensorInterfaces() {
    return getThreadsafe(sensorInterfaces);
}

int Configuration::getSensorBaudrate() {
    return getThreadsafe(sensorBaudrate);
}

int Configuration::getI2cFrequency() {
    return getThreadsafe(i2cFrequency);
}

float Configuration::getSensorVoltage() {
    return getThreadsafe(sensorVoltage);
}

int Configuration::getSampleIntervalMs() {
    return getThreadsafe(sampleIntervalMs);
}

String Configuration::getSampleIntervalStart() {
    return getThreadsafe(sampleIntervalStart);
}

int Configuration::getSensorPrepMs() {
    return getThreadsafe(sensorPrepMs);
}

std::vector<String> Configuration::getPythonFileNames() {
    return getThreadsafe(pythonFileNames);
}

std::vector<SensorParameter> Configuration::getParameters() {
    return getThreadsafe(parameters);
}

String Configuration::getCustomFields() {
    return getThreadsafe(customFields);
}

// This function returns a JsonDocument containing the configuration parameters
JsonDocument Configuration::getJson() const {
    JsonDocument config;
    getJson(config);
    return config;
}
void Configuration::getJson(JsonVariant out) const {
    JsonObject config = out.to<JsonObject>();
    // take the readWriteLock as reader (only once)
    if (xSemaphoreTake(xReadWriteLock, portMAX_DELAY) == pdTRUE) {
        // Populate the JsonDocument with the configuration parameters
        if (datanodeAddress != "") {
            config["mainMcu"]["datanodeAddress"] = datanodeAddress;
        }
        if (wifiSsid != "") {
            config["mainMcu"]["wifiSsid"] = wifiSsid;
        }
        if (wifiPassword != "") {
            config["mainMcu"]["wifiPassword"] = wifiPassword;
        }
        if (itemUuid != "") {
            config["mainMcu"]["itemUuid"] = itemUuid;
        }
        if (itemToken != "") {
            config["mainMcu"]["itemToken"] = itemToken;
        }
        if (bluetoothName != "") {
            config["mainMcu"]["bluetoothName"] = bluetoothName;
        }
        config["mainMcu"]["poweroffThresholdMs"] = poweroffThresholdMs;
        config["mainMcu"]["poweroffEnable"] = poweroffEnable;
        if (measurementStart != -1) {
            config["mainMcu"]["measurementStart"] = measurementStart;
        }
        if (measurementStop != -1) {
            config["mainMcu"]["measurementStop"] = measurementStop;
        }
        config["interfaceMcu"]["sensorInterfaces"] = sensorInterfaces;
        config["interfaceMcu"]["sensorBaudrate"] = sensorBaudrate;
        config["interfaceMcu"]["i2cFrequency"] = i2cFrequency;
        config["interfaceMcu"]["sensorVoltage"] = sensorVoltage;
        config["interfaceMcu"]["sampleIntervalMs"] = sampleIntervalMs;
        config["interfaceMcu"]["sampleIntervalStart"] = sampleIntervalStart;
        config["interfaceMcu"]["sensorPrepMs"] = sensorPrepMs;
        config["interfaceMcu"]["pythonFileNames"] = pythonFileNames;
        config["interfaceMcu"]["parameters"] = parameters;
        if (customFields.equals("")) {
            config["customFields"].to<JsonObject>();
        } else {
            deserializeJson(config["customFields"], customFields);
        }

        // release the readWriteLock
        xSemaphoreGive(xReadWriteLock);
    }
}

void Configuration::updateConfiguration(JsonVariantConst configJson) {
    // take the readWriteLock semaphore until its count is 0 so no one can read or write the
    // configuration
    for (int i = 0; i < MAX_READERS; i++) {
        if (xSemaphoreTake(xReadWriteLock, portMAX_DELAY) != pdTRUE) {
            // if we can't take the semaphore, return
            return;
        }
    }

    JsonObjectConst mmcuConf = configJson["mainMcu"];
    JsonObjectConst imcuConf = configJson["interfaceMcu"];

    // update the configuration values
    datanodeAddress = JsonHelper::getTypesafe(mmcuConf["datanodeAddress"], "");
    wifiSsid = JsonHelper::getTypesafe(mmcuConf["wifiSsid"], "");
    wifiPassword = JsonHelper::getTypesafe(mmcuConf["wifiPassword"], "");
    itemUuid = JsonHelper::getTypesafe(mmcuConf["itemUuid"], "");
    itemToken = JsonHelper::getTypesafe(mmcuConf["itemToken"], "");
    bluetoothName = JsonHelper::getTypesafe(mmcuConf["bluetoothName"], "");
    poweroffThresholdMs = JsonHelper::getTypesafe(mmcuConf["poweroffThresholdMs"], 0);
    poweroffEnable = JsonHelper::getTypesafe(mmcuConf["poweroffEnable"], false);
    measurementStart = JsonHelper::getTypesafe(mmcuConf["measurementStart"], -1);
    measurementStop = JsonHelper::getTypesafe(mmcuConf["measurementStop"], -1);
    sensorInterfaces = JsonHelper::getTypesafe(imcuConf["sensorInterfaces"], std::vector<String>());
    sensorBaudrate = JsonHelper::getTypesafe(imcuConf["sensorBaudrate"], 9600);
    i2cFrequency = JsonHelper::getTypesafe(imcuConf["i2cFrequency"], 100000);
    sensorVoltage = JsonHelper::getTypesafe(imcuConf["sensorVoltage"], 0.0f);
    sampleIntervalMs = JsonHelper::getTypesafe(imcuConf["sampleIntervalMs"], 1000);
    sampleIntervalStart = JsonHelper::getTypesafe(imcuConf["sampleIntervalStart"], "immediate");
    sensorPrepMs = JsonHelper::getTypesafe(imcuConf["sensorPrepMs"], 0);
    pythonFileNames = JsonHelper::getTypesafe(imcuConf["pythonFileNames"], std::vector<String>());
    parameters = JsonHelper::getTypesafe(imcuConf["parameters"], std::vector<SensorParameter>());

    // also save the customFields as serialized string
    if (JsonHelper::exists<JsonObjectConst>(configJson["customFields"])) {
        serializeJson(configJson["customFields"], customFields);
    }

    // release the readWriteLock again
    for (int i = 0; i < MAX_READERS; i++) {
        xSemaphoreGive(xReadWriteLock);
    }
}

/*
 * Private methods
 */
void Configuration::init(JsonVariantConst configJson) {
    xReadWriteLock = xSemaphoreCreateCounting(MAX_READERS, 5);
    updateConfiguration(configJson);
}

String Configuration::toString() {
    String interfacesString;
    for (String elem : sensorInterfaces) {
        interfacesString.concat(elem + ", ");
    }
    String fnamesString;
    for (String elem : pythonFileNames) {
        fnamesString.concat(elem + ", ");
    }
    String paramsString;
    for (SensorParameter elem : parameters) {
        JsonDocument doc;
        doc.set(elem);
        String elemStr;
        serializeJson(doc, elemStr);
        fnamesString.concat(elemStr + ", ");
    }
    return "Configuration:\ndatanodeAddress: " + datanodeAddress + "\nwifiSsid: " + wifiSsid +
           "\nwifiPassword: " + wifiPassword + "\nitemUuid: " + itemUuid +
           "\nitemToken: " + itemToken + "\nbluetoothName: " + bluetoothName +
           "\npoweroffThresholdMs: " + String(poweroffThresholdMs) +
           "\npoweroffEnable: " + String(poweroffEnable) +
           "\nmeasurementStart: " + String(measurementStart) +
           "\nmeasurementStop: " + String(measurementStop) +
           "\nsensorInterfaces: " + interfacesString +
           "\nsensorBaudrate: " + String(sensorBaudrate) +
           "\ni2cFrequency: " + String(i2cFrequency) + "\nsensorVoltage: " + String(sensorVoltage) +
           "\nsampleIntervalMs: " + String(sampleIntervalMs) +
           "\nsampleIntervalStart: " + sampleIntervalStart +
           "\nsensorPrepMs: " + String(sensorPrepMs) + "\npythonFileNames: " + fnamesString +
           "\nparameters: " + paramsString;
}