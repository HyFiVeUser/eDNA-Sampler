#ifndef CONFIGURATION
#define CONFIGURATION
/*
 * Includes
 */
#include <ArduinoJson.h>
#include <vector>

#include <Arduino.h>

#include "sensor_parameter.h"
#include "json_helper.h"

class Configuration {
   public:
    Configuration();
    Configuration(JsonVariantConst configJson);
    String getDatanodeAddress();
    String getWifiSsid();
    String getWifiPassword();
    String getItemUuid();
    String getItemToken();
    String getBluetoothName();
    int getPoweroffThresholdMs();
    bool getPoweroffEnable();
    int64_t getMeasurementStart();
    int64_t getMeasurementStop();
    std::vector<String> getSensorInterfaces();
    int getSensorBaudrate();
    int getI2cFrequency();
    float getSensorVoltage();
    int getSampleIntervalMs();
    String getSampleIntervalStart();
    int getSensorPrepMs();
    std::vector<String> getPythonFileNames();
    std::vector<SensorParameter> getParameters();
    String getCustomFields();

    void updateConfiguration(JsonVariantConst configJson);
    JsonDocument getJson() const;
    void getJson(JsonVariant config) const;
    String toString();

   private:
    String datanodeAddress;
    String wifiSsid;
    String wifiPassword;
    String itemUuid;
    String itemToken;
    String bluetoothName;
    int poweroffThresholdMs;
    bool poweroffEnable;
    int64_t measurementStart;
    int64_t measurementStop;
    std::vector<String> sensorInterfaces;
    int sensorBaudrate;
    int i2cFrequency;
    float sensorVoltage;
    int sampleIntervalMs;
    String sampleIntervalStart;
    int sensorPrepMs;
    std::vector<String> pythonFileNames;
    std::vector<SensorParameter> parameters;
    String customFields;

    SemaphoreHandle_t xReadWriteLock;

    void init(JsonVariantConst configJson);

    template <typename T>
    T getThreadsafe(T& attribute) {
        T ret{};
        // take the readWriteLock
        if (xSemaphoreTake(xReadWriteLock, portMAX_DELAY) == pdTRUE) {
            // copy the value
            ret = attribute;
            // release the readWriteLock
            xSemaphoreGive(xReadWriteLock);
        }

        return ret;
    }
};

namespace ArduinoJson {

/**
 * custom ArduinoJson converter for JsonArrays to std::vector
 */
template <typename T>
struct Converter<std::vector<T>> {
    static void toJson(const std::vector<T>& in, JsonVariant out) {
        JsonArray jsonArr = out.to<JsonArray>();
        for (const T& element : in) {
            jsonArr.add(element);
        }
    }

    static std::vector<T> fromJson(JsonVariantConst in) {
        std::vector<T> out;
        // if not an array return empty
        if (!in.is<JsonArrayConst>()) {
            return out;
        }
        JsonArrayConst array = in.as<JsonArrayConst>();
        for (JsonVariantConst element : array) {
            out.push_back(element.as<T>());
        }
        return out;
    }

    static bool checkJson(JsonVariantConst in) {
        if (in.isNull() || !in.is<JsonArrayConst>()) {
            return false;
        }
        JsonArrayConst array = in.as<JsonArrayConst>();
        for (JsonVariantConst element : array) {
            // if elem can't be converted to T, check fails
            if (!element.is<T>()) {
                return false;
            }
        }
        return true;
    }
};

template <>
struct Converter<Configuration> {
    static void toJson(const Configuration& in, JsonVariant out) {
        in.getJson(out);
    }

    static Configuration fromJson(JsonVariantConst in) {
        return Configuration(in);
    }

    static bool checkJson(JsonVariantConst in) {
        bool ret = true;

        JsonObjectConst mmcuConf = in["mainMcu"];
        JsonObjectConst imcuConf = in["interfaceMcu"];

        ret &= JsonHelper::exists<int>(mmcuConf["poweroffThresholdMs"]);
        ret &= JsonHelper::exists<bool>(mmcuConf["poweroffEnable"]);
        ret &= JsonHelper::exists<std::vector<String>>(imcuConf["sensorInterfaces"]);
        ret &= JsonHelper::exists<int>(imcuConf["sensorBaudrate"]);
        ret &= JsonHelper::exists<int>(imcuConf["i2cFrequency"]);
        ret &= JsonHelper::exists<float>(imcuConf["sensorVoltage"]);
        ret &= JsonHelper::exists<int>(imcuConf["sampleIntervalMs"]);
        ret &= JsonHelper::exists<String>(imcuConf["sampleIntervalStart"]);
        ret &= JsonHelper::exists<int>(imcuConf["sensorPrepMs"]);
        ret &= JsonHelper::exists<std::vector<String>>(imcuConf["pythonFileNames"]);
        ret &= JsonHelper::exists<std::vector<SensorParameter>>(imcuConf["parameters"]);

        return ret;
    }
};
}  // namespace ArduinoJson
#endif