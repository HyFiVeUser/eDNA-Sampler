#include "rv8263c7_adapter.h"

void Rv8263c7Adapter::setup() {
    if (!rtc.begin()) {
        ESP_LOGE(TAG, "Couldn't set up connect to rtc.");
    }
    // disable clkout
    char ctrl2 = rtc.readRegister(RV8263_CTRL2);
    rtc.writeRegister(RV8263_CTRL2, ctrl2 | 0b111);

    valid = rtc.readBit(0x03, 0);
}

bool Rv8263c7Adapter::synchronizeToClock(std::function<void(const timeval)> setTime) {
    // use rtc ram bit 0 to check if rtc lost power
    // if rtc didn't loose power since last ntp update, time should be ok
    bool ret = rtc.readBit(0x03, 0);

    // either way synchronize to the external rtc (takes around 3ms)
    rtc.updateTime();
    tm datetime;
    datetime.tm_sec = rtc.getSeconds();
    datetime.tm_min = rtc.getMinutes();
    datetime.tm_hour = rtc.getHours();
    datetime.tm_mday = rtc.getDate();
    datetime.tm_mon = rtc.getMonth() - 1;
    datetime.tm_year = rtc.getYear() - 1900;
    datetime.tm_isdst = 0;

    timeval currentTime = {.tv_sec = mktime(&datetime), .tv_usec = 0};
    setTime(currentTime);

    return ret;
}

bool Rv8263c7Adapter::updateClock(const time_t now) {
    tm timeStruct = *gmtime(&now);
    return rtc.setTime(timeStruct.tm_sec, timeStruct.tm_min, timeStruct.tm_hour, timeStruct.tm_wday,
                       timeStruct.tm_mday, timeStruct.tm_mon + 1, timeStruct.tm_year + 1900);
}

void Rv8263c7Adapter::setValid(const bool _valid) {
    valid = _valid;
    if (_valid) {
        rtc.setBit(0x03, 0);
    } else {
        rtc.clearBit(0x03, 0);
    }
}

bool Rv8263c7Adapter::getValid() {
    return valid;
}

time_t Rv8263c7Adapter::getAlarmTime() {
    time_t now = time(NULL);
    tm bdTime = *gmtime(&now);

    uint8_t sec;
    uint8_t min;
    uint8_t hour;
    uint8_t date;
    uint8_t weekday;
    rtc.getAlarmTime(&sec, &min, &hour, &date, &weekday);

    bdTime.tm_sec = sec;
    bdTime.tm_min = min;
    bdTime.tm_hour = hour;
    bdTime.tm_mday = date;

    return mktime(&bdTime);
}

void Rv8263c7Adapter::setAlarm(const time_t alarmTime) {
    tm alarmBd = *gmtime(&alarmTime);
    Serial.printf("Alarm at: %04d-%02d-%02dT%02d:%02d:%02d\n", 1900 + alarmBd.tm_year,
                  alarmBd.tm_mon + 1, alarmBd.tm_mday, alarmBd.tm_hour, alarmBd.tm_min,
                  alarmBd.tm_sec);
    rtc.enableAlarmInterrupt(alarmBd.tm_sec, alarmBd.tm_min, alarmBd.tm_hour, alarmBd.tm_mday, 0,
                             0b10000);
}

bool Rv8263c7Adapter::alarmHappened() {
    return rtc.readAlarmInterruptFlag();
}

void Rv8263c7Adapter::clearAlarmHappened() {
    rtc.clearAlarmInterruptFlag();
}