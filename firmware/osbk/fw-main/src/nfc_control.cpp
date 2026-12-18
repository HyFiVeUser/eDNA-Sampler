#include "nfc_control.h"
#include "board_config/board_config.h"

void NfcControl::begin(TwoWire* interface) {
    TinyOpt<int> pinGpo = BoardConfig::instance().getParameters().pin_nfc_gpo;
    TinyOpt<int> pinLpd = BoardConfig::instance().getParameters().pin_nfc_lpd;

    st25dv =
        new ST25DV(pinGpo.is_set ? pinGpo.value : -1, pinLpd.is_set ? pinLpd.value : -1, interface);
    String uri_write_message = "connect?address=";  // Uri message to write in the tag
    const String uri_write_protocol = "osbk://";    // Uri protocol to write in the tag

    if (st25dv->begin() != 0) {
        Serial.println("Initializing NFC-Tag failed");
        return;
    }

    uint8_t bt_mac[6] = {0};
    if (esp_read_mac(&bt_mac[0], ESP_MAC_BT) != ESP_OK) {
        Serial.println("Reading Mac-Adress for writing NFC-Tag failed.");
        return;
    }
    char buf[18];
    snprintf(&buf[0], 18, MACSTR, MAC2STR(bt_mac));
    uri_write_message += buf;

    if (st25dv->writeURI(uri_write_protocol, uri_write_message, "bt-address")) {
        Serial.println("Writing to NFC-Tag failed");
    }
}