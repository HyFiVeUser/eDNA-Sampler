#include "ble_calibration_service.h"

#include <string>

void Calibration_Callbacks::onWrite(NimBLECharacteristic* pCharacteristic,
                                    NimBLEConnInfo& connInfo) {
    Serial.println("New Calibration Service Request Received\n");

    const std::string raw_packet = pCharacteristic->getValue();
    const auto status = calibration_request_receiver.Process_incoming_Bytes(
        reinterpret_cast<const uint8_t*>(raw_packet.data()), raw_packet.size());

    // todo could also be lambdas
    if (status == Transfer_Packet_Receiver::Transfer_Status::Error_Detected) {
        // Reset State
    } else if (status == Transfer_Packet_Receiver::Transfer_Status::Finished) {
        // where does it belong? what do the steps do? TODO
        // XXX_Push_Message(calibration_request_receiver.whole_content);
        constexpr auto max_cal_json_str_sz = 256;  // or more
        const String& calibration_json_str =
            calibration_request_receiver.whole_content.substring(0, max_cal_json_str_sz);

        JsonDocument calibration_json_doc;
        const auto error = deserializeJson(calibration_json_doc, calibration_json_str);
        if (error) {
            Serial.printf("Error on json-deserialize calibration message: %s\n", error.c_str());
        }

        // to do process it in other thread and send a string here with push Bt_Push_Message

        calibration_request_receiver.Reset();
    }
}
