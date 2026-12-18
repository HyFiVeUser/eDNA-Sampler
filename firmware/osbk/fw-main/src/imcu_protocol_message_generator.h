#ifndef IMCU_PROTOCOLL_MESSAGE_GENERATOR_H
#define IMCU_PROTOCOLL_MESSAGE_GENERATOR_H

#include <Arduino.h>
#include "imcu_protocol_parser.h"

namespace imcu_protocol_message_generator {

imcu_protocol::Message getCurrentTimeMessage();

imcu_protocol::Message getEraseFileMessage(String filename);

imcu_protocol::Message getSensorCodeMessage(String sensorCode, String filename);

imcu_protocol::Message getStartMeasurementMessage();

imcu_protocol::Message getStopMeasurementMessage();

imcu_protocol::Message getSendResetIMCUMessage();

imcu_protocol::Message getImcuMessageRequestMessage();

}  // namespace imcu_protocol_message_generator

#endif