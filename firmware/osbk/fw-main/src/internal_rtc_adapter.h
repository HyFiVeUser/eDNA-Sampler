#ifndef INTERNAL_RTC_ADAPTER_H
#define INTERNAL_RTC_ADAPTER_H

#include <Arduino.h>

#include "real_time_clock.h"

class InternalRtcAdapter : public RealTimeClock {
   public:
    void setup() override;
    bool synchronizeToClock(std::function<void(const timeval)>) override;
    bool updateClock(const time_t now) override;
    void setValid(const bool valid = true) override;
    bool getValid() override;
    time_t getAlarmTime() override;
    void setAlarm(const time_t alarmTime) override;
    bool alarmHappened() override;
    void clearAlarmHappened() override;

   private:
    static constexpr const char* TAG = "InternalRtcAdapter";
};
#endif