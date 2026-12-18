#ifndef I2C_TASK
#define I2C_TASK
/*
 * Includes
 */
#include <Arduino.h>
#include <memory>

#include "utilities.h"
#include "task-base/task-base.h"
#include "communication/status.h"
#include "power_saving_statemachine.h"
#include "led_animator.h"
#include "general_io.h"
#include "real_time_clock.h"

constexpr struct timezone TZ_UTC = {
    .tz_minuteswest = 0,
    .tz_dsttime = DST_NONE,
};

enum class TimeSource {
    NOT_VALID,
    RTC,
    BT,
    NTP,
};

class I2cTask : public TaskBase {
   private:
    static constexpr const char* TAG = "I2cTask";

    static constexpr TickType_t I2C_TASK_INTERVAL_MS = 10;
    static constexpr int PIN_I2C_SDA = 5;
    static constexpr int PIN_I2C_SCL = 4;

    static constexpr EventBits_t UART_TASK_RESET_REQUEST_EVENT = 1 << 0;
    static constexpr EventBits_t UART_TASK_RESET_DONE_EVENT = 1 << 1;

    EventGroupHandle_t imcuForceResetEventGroup;

    SemaphoreHandle_t btTimeSemaphore;

    SimpleMailbox<bool>* developmentModeChangeMailbox;

    /*
     * Variables
     */

    GeneralIo io;

    // the rtc library object
    std::shared_ptr<RealTimeClock> rtc;

    // for periodically syncing to the rtc if ntp is not available
    static constexpr int RTC_SYNC_INTERVAL_MS = 4 * 3600000;  // 4 hours
    bool resyncToExtRtc = false;
    TimerHandle_t rtcSyncTimer;

    // for force resetting the imcu
    unsigned long imcuForceResetStart = 0;
    bool imcuForceResetNow = false;
    static constexpr int IMCU_FORCE_RESET_MIN_DURATION = 100;

    // state of simple leds
    bool statusLedState = false;
    bool errorLedState = false;

    // led animator object
    LedAnimator ledAnimator{4, {0, 1, 3, 2}};

    void setupExternalRtc();
    void synchronizeToExternalRtc();
    void updateExternalRtc();
    void setupSntp();

    const char* getTaskName() override {
        return "i2c Task";
    }

    uint32_t getTaskStackSize() override {
        return 4096;
    }

    UBaseType_t getTaskPriority() override {
        return 3;
    }

    void run() override;

   public:
    Status<TimeSource> stateTime;
    Status<bool> developmentModeActive;

    I2cTask(SimpleMailbox<bool>* developmentModeChangeMailbox) : 
        developmentModeChangeMailbox(developmentModeChangeMailbox), 
        stateTime(TimeSource::NOT_VALID), developmentModeActive(false) {
        // initialize alarm event to signal that the imcu should be measuring
        btTimeSemaphore = xSemaphoreCreateBinary();

        // initialize an event where other tasks can initiating a force reset for the imcu
        imcuForceResetEventGroup = xEventGroupCreate();

    }

    ~I2cTask() {
        vSemaphoreDelete(btTimeSemaphore);
        vEventGroupDelete(imcuForceResetEventGroup);
    }

    String getCurrentIsoTime();

    void signalBtTimeUpdate();

    void requestImcuForceReset();
    /**
     * Checks if the requested imcu force reset happened.
     *
     * @param timeout time in Freertos-ticks to wait. portMAX_DELAY to wait indefinetely.
     * @return true if it happened, false otherwise
     */
    bool waitImcuForceResetComplete(TickType_t timeout);
};
#endif