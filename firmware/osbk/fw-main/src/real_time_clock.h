#ifndef REAL_TIME_CLOCK_H
#define REAL_TIME_CLOCK_H

#include <Arduino.h>
#include <time.h>

class RealTimeClock {
   public:
    virtual void setup() = 0;
    virtual bool synchronizeToClock(std::function<void(const timeval)>) = 0;
    virtual bool updateClock(const time_t now) = 0;
    virtual void setValid(const bool valid = true) = 0;
    virtual bool getValid() = 0;
    virtual time_t getAlarmTime() = 0;
    virtual void setAlarm(const time_t alarmTime) = 0;
    virtual bool alarmHappened() = 0;
    virtual void clearAlarmHappened() = 0;
};
#endif