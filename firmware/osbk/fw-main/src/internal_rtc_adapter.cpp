#include "internal_rtc_adapter.h"

RTC_NOINIT_ATTR bool internalRtcTimeValid;
RTC_NOINIT_ATTR time_t internalRtcAlarmTime;
RTC_NOINIT_ATTR bool internalRtcAlarmCleared;

void InternalRtcAdapter::setup() {
    esp_sleep_wakeup_cause_t wakeup = esp_sleep_get_wakeup_cause();
    if (wakeup == ESP_SLEEP_WAKEUP_UNDEFINED) {
        // we weren't woke up from sleep so we have to initialize the variables in rtc-memory
        internalRtcTimeValid = false;
        internalRtcAlarmTime = 0;
        internalRtcAlarmCleared = true;
        ESP_LOGD(TAG, "Wakeup-cause power-on reset.");
    } else {
        ESP_LOGD(TAG, "Wakeup-cause: %d", wakeup);
    }
    ESP_LOGD(TAG, "internalRtcTimeValid=%d, internalRtcAlarmTime=%ld, internalRtcAlarmCleared=%d",
             internalRtcTimeValid, internalRtcAlarmTime, internalRtcAlarmCleared);
}

bool InternalRtcAdapter::synchronizeToClock(std::function<void(const timeval)>) {
    // we already use the internal clock as system time
    return getValid();
}

bool InternalRtcAdapter::updateClock(const time_t now) {
    // we already use the internal clock as system time
    return true;
}

void InternalRtcAdapter::setValid(const bool valid) {
    internalRtcTimeValid = valid;
}

bool InternalRtcAdapter::getValid() {
    return internalRtcTimeValid;
}

time_t InternalRtcAdapter::getAlarmTime() {
    return internalRtcAlarmTime;
}

void InternalRtcAdapter::setAlarm(const time_t alarmTime) {
    internalRtcAlarmTime = alarmTime;
    internalRtcAlarmCleared = false;
}

bool InternalRtcAdapter::alarmHappened() {
    return !internalRtcAlarmCleared && (getAlarmTime() <= time(NULL));
}

void InternalRtcAdapter::clearAlarmHappened() {
    internalRtcAlarmCleared = true;
}
