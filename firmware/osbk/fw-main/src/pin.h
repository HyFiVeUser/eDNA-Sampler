#ifndef OSBK_PIN_H
#define OSBK_PIN_H

#include <Arduino.h>
#include <Adafruit_PCF8574.h>

class Pin {
   public:
    static void setPortExpander(Adafruit_PCF8574* instance);

    Pin() : num(-1), onPortExpander(false) {};

    void begin(int _num, uint8_t mode, bool initialValue = 0);

    void write(bool val);

    bool read();

    bool isOnPortExpander();

    void addToPortExpanderInitState(uint8_t* initState);

    void hold(bool enable);

   private:
    static constexpr const char* TAG = "Pin";
    static Adafruit_PCF8574* portExpanderInstance;
    int16_t num;
    bool initial;

    bool onPortExpander;
};
#endif