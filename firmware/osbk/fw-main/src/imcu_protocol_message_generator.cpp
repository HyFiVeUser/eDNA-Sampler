#include "imcu_protocol_message_generator.h"

imcu_protocol::Message imcu_protocol_message_generator::getCurrentTimeMessage() {
    String payload[1] = {String(time(NULL))};
    return imcu_protocol::Message("M_Time", payload, 1);
}

imcu_protocol::Message imcu_protocol_message_generator::getEraseFileMessage(String filename) {
    String payload[1] = {filename};
    return imcu_protocol::Message("M_EraseFile", payload, 1);
}

imcu_protocol::Message imcu_protocol_message_generator::getSensorCodeMessage(String sensorCode,
                                                                             String filename) {
    String payload[2] = {filename, sensorCode};
    return imcu_protocol::Message("M_SensorCode", payload, 2);
}

imcu_protocol::Message imcu_protocol_message_generator::getStartMeasurementMessage() {
    return imcu_protocol::Message("M_StartMeasurement", 0);
}

imcu_protocol::Message imcu_protocol_message_generator::getStopMeasurementMessage() {
    return imcu_protocol::Message("M_StopMeasurement", 0);
}

imcu_protocol::Message imcu_protocol_message_generator::getSendResetIMCUMessage() {
    return imcu_protocol::Message("M_ImcuRestart", 0);
}

imcu_protocol::Message imcu_protocol_message_generator::getImcuMessageRequestMessage() {
   return imcu_protocol::Message("M_?", 0);
}