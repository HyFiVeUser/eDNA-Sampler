#ifndef RV8263C7_ADAPTER_H
#define RV8263C7_ADAPTER_H

#include <Arduino.h>

#include "real_time_clock.h"
#include "rv8263c7.h"

class Rv8263c7Adapter : public RealTimeClock {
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
    static constexpr const char* TAG = "Rv8263c7Adapter";
    RV8263 rtc;
    bool valid = false;
};

#endif