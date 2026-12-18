#ifndef RV3028C7_ADAPTER_H
#define RV3028C7_ADAPTER_H

#include <Arduino.h>
#include <RV-3028-C7.h>

#include "real_time_clock.h"

class Rv3028c7Adapter : public RealTimeClock {
   public:
    void setup() override;
    bool synchronizeToClock(std::function<void(const timeval)> setTime) override;
    bool updateClock(const time_t now) override;
    void setValid(const bool valid = true) override;
    bool getValid() override;
    time_t getAlarmTime() override;
    void setAlarm(const time_t alarmTime) override;
    bool alarmHappened() override;
    void clearAlarmHappened() override;

   private:
    static constexpr const char* TAG = "Rv3028c7Adapter";

    static constexpr uint8_t ADDR_STATUS = 0x0E;
    static constexpr uint8_t STATUS_PORF_BIT = 0;
    static constexpr uint8_t ADDR_RAM1 = 0x1F;
    static constexpr uint8_t ADDR_EEPROM_BACKUP = 0x37;
    static constexpr uint8_t EEPROM_BACKUP_BSIE = 6;
    RV3028 rtc;
    bool valid = false;
};

#endif