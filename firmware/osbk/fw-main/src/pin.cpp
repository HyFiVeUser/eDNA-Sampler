#include "pin.h"

Adafruit_PCF8574* Pin::portExpanderInstance;

void Pin::setPortExpander(Adafruit_PCF8574* instance) {
    portExpanderInstance = instance;
}

void Pin::begin(int _num, uint8_t mode, bool initialValue) {
    ESP_LOGD(TAG, "Initializing pin %d.", _num);
    if (_num >= 1000) {
        onPortExpander = true;
        ESP_LOGD(TAG, "Is on port expander.");
    }

    if (_num < 0) {
        return;
    }
    if (_num % 1000 <= INT16_MAX) {
        num = _num % 1000;
        ESP_LOGD(TAG, "Parsed pin number is %hd", num);
    }

    // if it's not on the port-expander we can initilise the pin here.
    // Otherwise we should do all port-expander pins at once outside of this class
    if (!onPortExpander) {
        pinMode(num, mode);
        hold(false);
        if (mode == OUTPUT || OUTPUT_OPEN_DRAIN) {
            digitalWrite(num, initialValue);
        }
    } else {
        // Otherwise we should do all port-expander pins at once outside of this class
        // but we must set the initial value correctly
        if (mode == INPUT || mode == INPUT_PULLUP) {
            ESP_LOGD(TAG, "Setting pullup.");
            initial = true;  // write high for pullup
        } else {
            ESP_LOGD(TAG, "Setting initial output %d.", initialValue);
            initial = initialValue;  // otherwise is output and use what is specified
        }
    }
}

void Pin::write(bool val) {
    if (num < 0) {
        return;
    }

    if (onPortExpander) {
        ESP_LOGD(TAG, "Writing pin %d on port-expander: %d", num, val);
        portExpanderInstance->digitalWrite(num, val);
    } else {
        ESP_LOGD(TAG, "Writing native pin %d: %d", num, val);
        digitalWrite(num, val);
    }
}

bool Pin::read() {
    if (num < 0) {
        return false;
    }

    if (onPortExpander) {
        return portExpanderInstance->digitalRead(num);
    } else {
        return digitalRead(num);
    }
}

bool Pin::isOnPortExpander() {
    return onPortExpander;
}

void Pin::addToPortExpanderInitState(uint8_t* initState) {
    // only do something if pin is on port-expander
    if (onPortExpander && num < 8) {
        *initState |= (uint8_t)initial << num;
        ESP_LOGD(TAG, "Adding port expander init pin %hd (0x%x)", num, (uint8_t)initial << num);
    }
}

void Pin::hold(bool enable) {
    if (onPortExpander) {
        // portexpander pins always hold the state
        return;
    }

    if (num < -1 || GPIO_NUM_MAX <= num) {
        // not a supported pin num
        return;
    }

    if (enable) {
        if (gpio_hold_en((gpio_num_t)num) != ESP_OK) {
            ESP_LOGE(TAG, "Couldn't activate to hold pin %hd.", num);
        } else {
            ESP_LOGD(TAG, "Holding pin.");
        }
    } else {
        if (gpio_hold_dis((gpio_num_t)num) != ESP_OK) {
            ESP_LOGE(TAG, "Couldn't deactivate to hold pin %hd.", num);
        }
    }
}