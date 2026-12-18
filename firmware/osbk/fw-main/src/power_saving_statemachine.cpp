#include "power_saving_statemachine.h"

#include "main.h"
#include "bluetooth_task.h"
#include "config_handler_task.h"
#include "interface_mcu_uart_task.h"
#include "network.h"
#include "sd_card_handler_task.h"
#include "board_config/board_config.h"
#include "esp_sleep.h"

void PowerSavingStateMachine::stateWokeUp() {
    time_t now;
    bool inMeasurement;
    // check how we can do power saving on this board
    Config boardConfig = BoardConfig::instance().getParameters();
    if (boardConfig.has_rtc && boardConfig.has_poweroff_circuit) {
        // we have full power-off capabilities
        ESP_LOGD(TAG, "power-saving mode: power-off");
        powerSavingMode = PowerSavingMode::POWER_OFF;
    } else if (boardConfig.has_rtc && boardConfig.pin_rtc_interrupt.is_set) {
        // we can trigger the wakeup from sleep by the external rtc
        ESP_LOGD(TAG, "power-saving mode: deep-sleep with interrupt");
        powerSavingMode = PowerSavingMode::DEEP_SLEEP_EXT_WAKEUP;
    } else {
        // we have to do it with timed deepsleeps
        ESP_LOGD(TAG, "power-saving mode: deep-sleep with timer");
        powerSavingMode = PowerSavingMode::DEEP_SLEEP_TIMER_WAKEUP;
    }

    // if rtc-poweroff is disabled or there is no rtc we don't have to check anything here
    if (!configValues.poweroffEnable) {
        ESP_LOGI(TAG, "RTC-Poweroff is disabled. Staying powered.");
        state = PowerdownState::STAYING_POWERED;
        return;
    }

    // check if we should be measuring
    now = time(NULL);

    // we are after the measurement start time
    inMeasurement = configValues.measurementStart - configValues.sensorPrepMs / 1000 <= now;
    // and the measurement should run forever or we are also before the stop time
    inMeasurement =
        inMeasurement && (configValues.measurementStop <= configValues.measurementStart ||
                          now < configValues.measurementStop);

    ESP_LOGI(TAG, "I2C-Task inMeasurement: %d", inMeasurement);
    if (inMeasurement) {
        // if we should be currently measuring check if the downtime in between
        // measurements is enough to power down
        bool withPowerOff = configValues.poweroffThresholdMs >= 0 &&
                            configValues.poweroffEnable;  // we have a valid threshold configured

        // calculate the downtime
        int downtime = configValues.sampleIntervalMs -
                       configValues.sensorPrepMs;  // interval minus the preheat time
        ESP_LOGD(TAG, "downtime=%d", downtime);
        // and compare with threshold
        withPowerOff = withPowerOff && downtime >= configValues.poweroffThresholdMs;
        ESP_LOGD(TAG, "withPowerOff: %d", withPowerOff);
        if (withPowerOff) {
            // to keep a consistent interval use the previous alarm time as base for the
            // next alarm
            time_t pastAlarm = rtc->getAlarmTime();
            if (wokenUpByAlarm && pastAlarm + configValues.sampleIntervalMs / 1000 > now) {
                // but only if we woke up by alarm and the alarm is not too old
                now = pastAlarm;
            }
            // set the alarm
            time_t alarmTime = now + configValues.sampleIntervalMs / 1000;
            struct tm nowBd = *gmtime(&now);
            ESP_LOGI(TAG, "Woke up at: %04d-%02d-%02dT%02d:%02d:%02d\n", 1900 + nowBd.tm_year,
                     nowBd.tm_mon + 1, nowBd.tm_mday, nowBd.tm_hour, nowBd.tm_min, nowBd.tm_sec);
            if (alarmTime + configValues.sensorPrepMs / 1000 < configValues.measurementStop ||
                configValues.measurementStop <= configValues.measurementStart) {
                rtc->setAlarm(alarmTime);
            } else {
                ESP_LOGI(TAG,
                         "Next Measurement would be outside of configured timespan so just "
                         "powering down.");
            }
            // and power down
            ESP_LOGI(TAG, "trying to power down");
            state = PowerdownState::POWERING_DOWN;
        } else {
            // or stay powered
            ESP_LOGI(TAG, "staying powered");
            state = PowerdownState::STAYING_POWERED;
        }
    } else {
        // we are currently not measuring
        // check if there is a measurement interval coming up
        ESP_LOGI(TAG, "Not in Measurement");
        ESP_LOGI(TAG, "now: %ld", now);
        ESP_LOGI(TAG, "measurementStart: %ld", configValues.measurementStart);
        ESP_LOGI(TAG, "measurementStop: %ld", configValues.measurementStop);
        if (now < configValues.measurementStart - configValues.sensorPrepMs / 1000) {
            ESP_LOGI(TAG, "Measurement coming up");
            time_t wakeupTime = configValues.measurementStart - configValues.sensorPrepMs / 1000;
            if (wakeupTime - now >= configValues.poweroffThresholdMs / 1000 &&
                configValues.poweroffThresholdMs >= 0) {
                // we can sleep until then
                rtc->setAlarm(wakeupTime);
                state = PowerdownState::POWERING_DOWN;
            } else {
                // just stay powered
                // but keep checking until we are in the interval
                ESP_LOGI(TAG, "Just staying powered until then");
            }
        } else {
            // there is no measurement coming up so power down
            ESP_LOGI(TAG, "No measurement coming up so powering down");
            state = PowerdownState::POWERING_DOWN;
        }
    }
}

void PowerSavingStateMachine::statePoweringDown() {
    bool readyToPowerDown = false;

    if (lastUserActivity != 0 && millis() - lastUserActivity < USER_WAKE_TIME_MS) {
        // stay powered when user woke module up for a period of time since the last bt
        // activity
        return;
    }

    // check if we already paused the tasks by taking their semaphore
    // and try to get all the semaphores in the specific order and also checking that
    // the queues between them are empty

    // start with the uart task
    if (!tasksReady.uart &&
        interfaceMcuUartTask.stateTaskShutdown.get() != TaskShutdownState::SHUTDOWN) {
        interfaceMcuUartTask.hibernate();
        return;
    } else {
        tasksReady.uart = true;
    }

    // once it is empty shut down the bluetooth and network task
    if (!tasksReady.bluetooth &&
        bluetoothTask.stateTaskShutdown.get() != TaskShutdownState::SHUTDOWN) {
        // bt is not ready
        ESP_LOGW(TAG, "BT not ready");
        // signal the bt task to pause
        bluetoothTask.hibernate();
        return;
    } else {
        ESP_LOGD(TAG, "I2C Task paused BT");
        tasksReady.bluetooth = true;
    }
#if ENABLE_NETWORK_TASK
    // TODO: if we are connected to network also check network queue
    if (!tasksReady.network && networkTask.stateTaskShutdown.get() != TaskShutdownState::SHUTDOWN) {
        // network is not ready
        ESP_LOGW(TAG, "Network not ready");
        // signal the network task to pause
        networkTask.hibernate();
        return;
    } else {
        ESP_LOGD(TAG, "paused Network");
        tasksReady.network = true;
    }

#endif

    // once the config queue is empty try to shutdown the config task
    if (!tasksReady.config &&
        configHandlerTask.stateTaskShutdown.get() != TaskShutdownState::SHUTDOWN) {
        // config task is not ready
        // signal the config task to pause
        ESP_LOGW(TAG, "Config not ready");
        configHandlerTask.hibernate();
        return;
    } else {
        ESP_LOGD(TAG, "paused config");
        tasksReady.config = true;
    }

    // now we can shutdown the sd card task
    if (!tasksReady.sd &&
        sdCardHandlerTask.stateTaskShutdown.get() != TaskShutdownState::SHUTDOWN) {
        // not ready
        ESP_LOGW(TAG, "SD not ready");
        // signal the sd task to pause
        sdCardHandlerTask.hibernate();
        return;
    } else {
        ESP_LOGD(TAG, "paused SD");
        tasksReady.sd = true;
    }

    readyToPowerDown =
        tasksReady.uart && tasksReady.bluetooth && tasksReady.config && tasksReady.sd;
#if ENABLE_NETWORK_TASK
    readyToPowerDown = readyToPowerDown && tasksReady.network;
#endif
    if (readyToPowerDown) {
        // finally power down
        ESP_LOGI(TAG, "ready to power down - POWERING DOWN");
        ESP_LOGD(TAG, "powerSavingMode=%d", (int)powerSavingMode);
        switch (powerSavingMode) {
            case PowerSavingMode::POWER_OFF:
                ESP_LOGD(TAG, "method: power-off");
                powerOff();
                break;
            case PowerSavingMode::DEEP_SLEEP_EXT_WAKEUP:
                ESP_LOGD(TAG, "method: deepsleep with interrupt");
                deepSleepInterrupt();
                break;
            case PowerSavingMode::DEEP_SLEEP_TIMER_WAKEUP:
            default:
                ESP_LOGD(TAG, "method: deepsleep with timer");
                deepSleepTimed();
                break;
        }
        vTaskDelay(100 / portTICK_RATE_MS);
    }
    return;
}

void PowerSavingStateMachine::resumeAllTasks() {
    // give all the collected semaphores back
    interfaceMcuUartTask.resume();
    tasksReady.uart = false;

    bluetoothTask.resume();
    tasksReady.bluetooth = false;

#if ENABLE_NETWORK_TASK
    networkTask.resume();
    tasksReady.network = false;
#endif

    sdCardHandlerTask.resume();
    tasksReady.sd = false;

    configHandlerTask.resume();
    tasksReady.config = false;
}

void PowerSavingStateMachine::reset() {
    // reset alarm and see if we woke up by user or alarm
    io->powerBoard(true);
    if (rtc->alarmHappened()) {
        rtc->clearAlarmHappened();
        wokenUpByAlarm = true;
    } else {
        wokenUpByAlarm = false;
        // user pressed the wakeup button
        userActivity();
    }
    state = PowerdownState::WOKE_UP;
    resumeAllTasks();
}

void PowerSavingStateMachine::userActivity() {
    lastUserActivity = millis();
}

PowerdownState PowerSavingStateMachine::getState() {
    return state;
}

void PowerSavingStateMachine::updateConfigValues(Configuration* conf) {
    configValues.poweroffThresholdMs = conf->getPoweroffThresholdMs();
    configValues.poweroffEnable = conf->getPoweroffEnable();
    configValues.measurementStart = conf->getMeasurementStart();
    configValues.measurementStop = conf->getMeasurementStop();
    configValues.sampleIntervalMs = conf->getSampleIntervalMs();
    configValues.sensorPrepMs = conf->getSensorPrepMs();
}

void PowerSavingStateMachine::executeStep() {
    // the flow for powering down in between measurements or staying powered
    switch (state) {
        case PowerdownState::WOKE_UP:
        default:
            stateWokeUp();
            break;
        case PowerdownState::STAYING_POWERED:
            // nothing to do
            break;
        case PowerdownState::POWERING_DOWN:
            statePoweringDown();
            break;
    }

    // if alarm happened before powering down we behave as if we woke up
    if (rtc->alarmHappened()) {
        reset();
    }
}

void PowerSavingStateMachine::powerOff() {
    io->powerBoard(false);
}

void PowerSavingStateMachine::deepSleepInterrupt() {
    TinyOpt<int> pinRtcInterrupt = BoardConfig::instance().getParameters().pin_rtc_interrupt;
    if (pinRtcInterrupt.is_set && -1 <= pinRtcInterrupt.value &&
        pinRtcInterrupt.value < GPIO_NUM_MAX &&
        esp_sleep_is_valid_wakeup_gpio((gpio_num_t)pinRtcInterrupt.value)) {
        // the pin is valid so we use it to wake up. We use ALL_LOW on esp32 because ANY_LOW is not
        // supported there
#if CONFIG_IDF_TARGET_ESP32S3
        esp_sleep_ext1_wakeup_mode_t wakeupMode = ESP_EXT1_WAKEUP_ANY_LOW;
#elif CONFIG_IDF_TARGET_ESP32
        esp_sleep_ext1_wakeup_mode_t wakeupMode = ESP_EXT1_WAKEUP_ALL_LOW;
#endif
        if (esp_sleep_enable_ext1_wakeup(1ull << pinRtcInterrupt.value, wakeupMode) == ESP_OK) {
            io->prepareDeepSleep();
            esp_deep_sleep_start();
        } else {
            deepSleepTimed();
        }
    }
}

void PowerSavingStateMachine::deepSleepTimed() {
    timeval now;
    gettimeofday(&now, (void*)&TZ_UTC);
    uint64_t sleepTimeus = (rtc->getAlarmTime() - now.tv_sec) * 1000ULL * 1000ULL;
    if (sleepTimeus >= now.tv_usec) {
        sleepTimeus -= now.tv_usec;
    }
    ESP_LOGD(TAG, "Alarmtime=%lds Now=%lds %ldus", rtc->getAlarmTime(), now.tv_sec, now.tv_usec);
    ESP_LOGD(TAG, "Sleeping for %lluus", sleepTimeus);
    if (esp_sleep_enable_timer_wakeup(sleepTimeus) == ESP_OK) {
        io->prepareDeepSleep();
        esp_deep_sleep_start();
    } else {
        ESP_LOGE(TAG, "Invalid duration for timed sleep.");
    }
}