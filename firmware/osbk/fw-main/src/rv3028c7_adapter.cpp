#include "rv3028c7_adapter.h"

void Rv3028c7Adapter::setup() {
    if (!rtc.begin(Wire, true, false, false, false)) {
        ESP_LOGE(TAG, "Couldn't set up connect to rtc.");
    }
    // disable clkout
    rtc.disableClockOut();

    // BSIE bit in eeprom backup register: no interrupt on INT when vbackup is used
    rtc.clearBit(ADDR_EEPROM_BACKUP, EEPROM_BACKUP_BSIE);

    // direct switchover to backup capacitor
    rtc.setBackupSwitchoverMode(1);

    // set trickle charging
    rtc.enableTrickleCharge(TCR_3K);

    valid = !rtc.readBit(ADDR_STATUS, STATUS_PORF_BIT);
}

bool Rv3028c7Adapter::synchronizeToClock(std::function<void(const timeval)> setTime) {
    // use rtc ram bit 0 to check if rtc lost power
    // if rtc didn't loose power since last ntp update, time should be ok
    bool ret = valid;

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

bool Rv3028c7Adapter::updateClock(const time_t now) {
    tm timeStruct = *gmtime(&now);
    return rtc.setTime(timeStruct.tm_sec, timeStruct.tm_min, timeStruct.tm_hour, timeStruct.tm_wday,
                       timeStruct.tm_mday, timeStruct.tm_mon + 1, timeStruct.tm_year + 1900);
}

void Rv3028c7Adapter::setValid(const bool _valid) {
    valid = _valid;
    // for this one we use the power-on-reset-flag which stays 0 if no power-on-reset was detected
    // and 1 otherwise.
    if (_valid) {
        rtc.clearBit(ADDR_STATUS, STATUS_PORF_BIT);
    } else {
        rtc.setBit(ADDR_STATUS, STATUS_PORF_BIT);
    }
}

bool Rv3028c7Adapter::getValid() {
    return valid;
}

time_t Rv3028c7Adapter::getAlarmTime() {
    uint8_t alarmTime[3];

    rtc.readMultipleRegisters(RV3028_MINUTES_ALM, alarmTime, 3);

    time_t now = time(NULL);
    tm bdTime = *gmtime(&now);

    bdTime.tm_sec = rtc.readRegister(ADDR_RAM1);

    // minutes, hours and date come from the alarm registers
    bdTime.tm_min = rtc.BCDtoDEC(alarmTime[0] & 0b01111111);
    bdTime.tm_hour = rtc.BCDtoDEC(alarmTime[1] & 0b00111111);
    bdTime.tm_mday = rtc.BCDtoDEC(alarmTime[2] & 0b00111111);

    return mktime(&bdTime);
}

void Rv3028c7Adapter::setAlarm(const time_t alarmTime) {
    // disable interrupts we don't use
    rtc.disablePeriodicUpdateInterrupt();
    rtc.disableTimerInterrupt();

    tm alarmBd = *gmtime(&alarmTime);

    ESP_LOGI(TAG, "Alarm at: %04d-%02d-%02dT%02d:%02d:%02d\n", 1900 + alarmBd.tm_year,
             alarmBd.tm_mon + 1, alarmBd.tm_mday, alarmBd.tm_hour, alarmBd.tm_min, alarmBd.tm_sec);

    // the rv3028 can only set alarms with minute resolution. For short periods (<4096s) we can use
    // the timer instead.
    // To keep a consistent interval we use the alarm registers + RAM1 (for seconds) to store the
    // alarm-time even if we are using the timer interrupt.
    time_t now = time(nullptr);
    // activate the interrupt
    rtc.enableAlarmInterrupt(alarmBd.tm_min, alarmBd.tm_hour, alarmBd.tm_mday, 0, 0);
    // additionally store the seconds of the next alarm time in the User-RAM1 register
    uint8_t secs = (0 <= alarmBd.tm_sec && alarmBd.tm_sec < 60) ? (uint8_t)alarmBd.tm_sec : 0;
    rtc.writeRegister(ADDR_RAM1, secs);
}

bool Rv3028c7Adapter::alarmHappened() {
    return rtc.readAlarmInterruptFlag();
}

void Rv3028c7Adapter::clearAlarmHappened() {
    // clear all interrupt flags
    rtc.clearPeriodicUpdateInterruptFlag();
    rtc.clearTimerInterruptFlag();
    rtc.clearAlarmInterruptFlag();
}