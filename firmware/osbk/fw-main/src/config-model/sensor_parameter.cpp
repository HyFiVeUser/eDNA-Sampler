#include "sensor_parameter.h"

#include "json_helper.h"

SensorParameter::SensorParameter(JsonVariantConst json) {
    id = JsonHelper::getTypesafe(json["id"], "");
    uuid = JsonHelper::getTypesafe(json["uuid"], "");
    name = JsonHelper::getTypesafe(json["name"], "");
    unit = JsonHelper::getTypesafe(json["unit"], "");
    icon = JsonHelper::getTypesafe(json["icon"], "");
    type = JsonHelper::getTypesafe(json["type"], "");
}