#include "general_io.h"
#include "board_config/board_config.h"

bool GeneralIo::begin(TwoWire* interface) {
    bool ret = true;
    Config boardParameters = BoardConfig::instance().getParameters();

    if (boardParameters.has_port_expander) {
        ret = portExpander.begin(0x20, interface);
        if (!ret) {
            ESP_LOGE(TAG, "Couldn't find PCF8574");
            return ret;
        }
    }

    ledsActiveLow = boardParameters.leds_active_low;

    // initialize pins if board has them
    if (boardParameters.pin_status_led.is_set) {
        statusLed.begin(boardParameters.pin_status_led.value, OUTPUT, LOW);
        ESP_LOGD(TAG, "Status-led is on pin %d", boardParameters.pin_status_led.value);
    }
    if (boardParameters.pin_status_led.is_set) {
        errorLed.begin(boardParameters.pin_error_led.value, OUTPUT, LOW);
        ESP_LOGD(TAG, "Error-led is on pin %d", boardParameters.pin_error_led.value);
    }
    if (boardParameters.pin_reset_imcu.is_set) {
        resetImcu.begin(boardParameters.pin_reset_imcu.value, OUTPUT, HIGH);
        ESP_LOGD(TAG, "Reset imcu is on pin %d", boardParameters.pin_reset_imcu.value);
    }
    if (boardParameters.pin_selfhold_gate.is_set) {
        selfholdGate.begin(boardParameters.pin_selfhold_gate.value, OUTPUT, HIGH);
        ESP_LOGD(TAG, "Selfhold gate is on pin %d", boardParameters.pin_selfhold_gate.value);
    }
    if (boardParameters.pin_selfhold_source.is_set) {
        selfholdSource.begin(boardParameters.pin_selfhold_source.value, OUTPUT, LOW);
        ESP_LOGD(TAG, "Selfhold source is on pin %d", boardParameters.pin_selfhold_source.value);
    }
    if (boardParameters.pin_action_btn.is_set) {
        actionBtn.begin(boardParameters.pin_action_btn.value, INPUT_PULLUP);
        ESP_LOGD(TAG, "Action button is on pin %d", boardParameters.pin_action_btn.value);
    }
    if (boardParameters.pin_nfc_gpo.is_set) {
        nfcGpo.begin(boardParameters.pin_nfc_gpo.value, INPUT_PULLUP);
        ESP_LOGD(TAG, "Nfc gpo is on pin %d", boardParameters.pin_nfc_gpo.value);
    }
    if (boardParameters.pin_nfc_lpd.is_set) {
        nfcLpd.begin(boardParameters.pin_nfc_lpd.value, OUTPUT, LOW);
        ESP_LOGD(TAG, "Nfc lpd is on pin %d", boardParameters.pin_nfc_lpd.value);
    }
    if (boardParameters.pin_rtc_clk.is_set) {
        rtcClk.begin(boardParameters.pin_rtc_clk.value, INPUT_PULLUP);
        ESP_LOGD(TAG, "Rtc clk is on pin %d", boardParameters.pin_rtc_clk.value);
    }

    // initialize port-expander at once
    // there is no "real" pinMode for the port expander. pinMode INPUT or INPUT_PULLUP writes a
    // logic high on the port activating the pullup or logic LOW on the port activating the
    // sinking mosfet. Also starting to initialize one pin writes the other pins to logic low
    // because on the library writes the whole byte (8 ports) which is 0 initialized. Therefore
    // it is probably better to just initialize all the pins at the same time and write the
    // whole byte. Especially to not reset the Interface-MCU unneccessarily if it is not the
    // first pin to be initialized.
    if (boardParameters.has_port_expander) {
        uint8_t portExpanderInitState = 0;
        statusLed.addToPortExpanderInitState(&portExpanderInitState);
        errorLed.addToPortExpanderInitState(&portExpanderInitState);
        resetImcu.addToPortExpanderInitState(&portExpanderInitState);
        selfholdGate.addToPortExpanderInitState(&portExpanderInitState);
        selfholdSource.addToPortExpanderInitState(&portExpanderInitState);
        actionBtn.addToPortExpanderInitState(&portExpanderInitState);
        nfcGpo.addToPortExpanderInitState(&portExpanderInitState);
        nfcLpd.addToPortExpanderInitState(&portExpanderInitState);
        rtcClk.addToPortExpanderInitState(&portExpanderInitState);
        ESP_LOGD(TAG, "Initializing port-expander with byte %x.", portExpanderInitState);
        ret = ret && portExpander.digitalWriteByte(portExpanderInitState);
    }

    // We start the status-led low,
    // pull the imcus run-pin high.
    // We set up the power selfhold pins and stay powered
    // this takes around a second to reach. So the user has to hold down the selfhold button for
    // 1s until the blue status led turns on And we configure the other pins as input by
    // activating the pullup, which is the same as writing them high.

    return ret;
}

void GeneralIo::writeStatusLed(bool ledState) {
    if (ledsActiveLow) {
        ledState = !ledState;
    }
    statusLed.write(ledState);
}

void GeneralIo::writeErrorLed(bool ledState) {
    if (ledsActiveLow) {
        ledState = !ledState;
    }
    errorLed.write(ledState);
}

void GeneralIo::powerBoard(bool powered) {
    Config boardConf = BoardConfig::instance().getParameters();
    // If we have the gate of the selfhold transistor (or both) use only the gate to switch.
    // If we only have the source, like on m3 boards use it to switch off.
    if (boardConf.pin_selfhold_gate.is_set) {
        selfholdGate.write(powered);
    } else if (boardConf.pin_selfhold_source.is_set) {
        selfholdSource.write(!powered);
    }
}

void GeneralIo::enableImcu(bool enabled) {
    resetImcu.write(enabled);
}

void GeneralIo::prepareDeepSleep() {
    writeStatusLed(false);
    writeErrorLed(false);

    // hold the imcu in reset and keep it that way while sleeping
    enableImcu(false);
    resetImcu.hold(true);

    nfcLpd.write(HIGH);
    nfcLpd.hold(true);

    gpio_deep_sleep_hold_en();
}