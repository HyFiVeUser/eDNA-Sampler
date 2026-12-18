#ifndef SENSOR_PARAMETER_H
#define SENSOR_PARAMETER_H

#include <ArduinoJson.h>

#include <Arduino.h>

struct SensorParameter {
    String id = "";
    String uuid = "";
    String name = "";
    String unit = "";
    String icon = "";
    String type = "";

    SensorParameter(JsonVariantConst json);
};

namespace ArduinoJson {
template <>
struct Converter<SensorParameter> {
    static void toJson(const SensorParameter& in, JsonVariant out) {
        JsonObject obj = out.to<JsonObject>();
        obj["id"] = in.id;
        obj["uuid"] = in.uuid;
        obj["name"] = in.name;
        obj["unit"] = in.unit;
        obj["icon"] = in.icon;
        obj["type"] = in.type;
    }

    static SensorParameter fromJson(JsonVariantConst in) {
        return SensorParameter(in);
    }

    static bool checkJson(JsonVariantConst in) {
        bool ret = true;
        ret &= !in["id"].isNull() && in["id"].is<String>();
        ret &= !in["uuid"].isNull() && in["uuid"].is<String>();
        ret &= !in["name"].isNull() && in["name"].is<String>();
        ret &= !in["unit"].isNull() && in["unit"].is<String>();
        ret &= !in["icon"].isNull() && in["icon"].is<String>();
        ret &= !in["type"].isNull() && in["type"].is<String>();
        return ret;
    }
};
}  // namespace ArduinoJson
#endif