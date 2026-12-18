#ifndef POWER_SAVING_STATEMACHINE_H
#define POWER_SAVING_STATEMACHINE_H

#include <Arduino.h>
#include <memory>

#include "real_time_clock.h"
#include "general_io.h"
#include "config-model/configuration.h"

// the states for powering down or staying powered
enum class PowerdownState {
    WOKE_UP,
    STAYING_POWERED,
    POWERING_DOWN
};

class PowerSavingStateMachine {
   private:
    static constexpr const char* TAG = "PowerSavingStateMachine";

    static constexpr TickType_t USER_WAKE_TIME_MS = 30000;  // 30 seconds

    std::shared_ptr<RealTimeClock> rtc;
    GeneralIo* io;

    bool wokenUpByAlarm = false;
    unsigned long lastUserActivity = 0;

    PowerdownState state = PowerdownState::WOKE_UP;

    // for keeping track of which tasks are ready to shutdown
    struct TasksReady {
        bool uart = false;
        bool bluetooth = false;
        bool network = false;
        bool config = false;
        bool sd = false;
    } tasksReady;

    // for the config value this statemachine needs
    struct ConfigValues {
        int poweroffThresholdMs;
        bool poweroffEnable;
        time_t measurementStart;
        time_t measurementStop;
        int sampleIntervalMs;
        int sensorPrepMs;
    } configValues;

    enum class PowerSavingMode {
        DEEP_SLEEP_TIMER_WAKEUP,  // can be done with only esp32
        DEEP_SLEEP_EXT_WAKEUP,    // requires external rtc with interrupt-signal to esp32
        POWER_OFF                 // requires external rtc with poweroff circuitry
    };

    PowerSavingMode powerSavingMode = PowerSavingMode::DEEP_SLEEP_TIMER_WAKEUP;

    void stateWokeUp();

    void statePoweringDown();

    void resumeAllTasks();

    void powerOff();
    void deepSleepInterrupt();
    void deepSleepTimed();

   public:
    PowerSavingStateMachine(std::shared_ptr<RealTimeClock> rtc, GeneralIo* io) : rtc(rtc), io(io) {}

    void reset();

    void userActivity();

    PowerdownState getState();

    void updateConfigValues(Configuration* conf);

    void executeStep();
};
#endif