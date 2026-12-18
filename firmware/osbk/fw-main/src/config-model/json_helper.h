#ifndef JSON_HELPER_H
#define JSON_HELPER_H

#include <ArduinoJson.h>
#include <Arduino.h>

namespace JsonHelper {
template <typename T>
bool exists(JsonVariantConst src) {
    return !src.isNull() && src.is<T>();
}

template <typename T>
T getTypesafe(JsonVariantConst src, T defaultVal = T()) {
    if (exists<T>(src)) {
        return src.as<T>();
    }
    return defaultVal;
}
}  // namespace JsonHelper
#endif