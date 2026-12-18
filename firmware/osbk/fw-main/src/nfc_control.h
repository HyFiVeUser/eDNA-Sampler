#ifndef NFC_CONTROL_H
#define NFC_CONTROL_H
#include <ST25DVSensor.h>

class NfcControl {
   private:
    ST25DV* st25dv;

   public:
    NfcControl() {}

    void begin(TwoWire* interface);
};
#endif