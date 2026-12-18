#ifndef GENERAL_IO_H
#define GENERAL_IO_H

#include <Arduino.h>
#include <Adafruit_PCF8574.h>

#include "pin.h"

class GeneralIo {
   private:
    static constexpr const char* TAG = "GeneralIo";

    Pin statusLed;
    Pin errorLed;
    Pin resetImcu;
    Pin selfholdGate;
    Pin selfholdSource;
    Pin actionBtn;
    Pin nfcGpo;
    Pin nfcLpd;
    Pin rtcClk;

    Adafruit_PCF8574 portExpander;

    bool ledsActiveLow = false;

   public:
    GeneralIo() : portExpander() {
        Pin::setPortExpander(&portExpander);
    }

    bool begin(TwoWire* interface);

    void writeStatusLed(bool ledState);

    void writeErrorLed(bool ledState);

    void powerBoard(bool powered);

    void enableImcu(bool enabled);

    void prepareDeepSleep();
};
#endif