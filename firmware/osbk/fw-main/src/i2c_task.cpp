/*
 * Includes
 */
#include "i2c_task.h"

#include "main.h"

#include <Wire.h>
#include <esp_sntp.h>
#include <time.h>

#include "bluetooth_task.h"
#include "config_handler_task.h"
#include "interface_mcu_uart_task.h"
#include "network.h"
#include "sd_card_handler_task.h"
#include "nfc_control.h"
#include "board_config/board_config.h"
#include "rv8263c7_adapter.h"
#include "rv3028c7_adapter.h"
#include "internal_rtc_adapter.h"

void I2cTask::setupExternalRtc() {
    // skip if we don't have rtc
    if (BoardConfig::instance().getParameters().has_rtc) {
        if (BoardConfig::instance().getParameters().use_rv8263c7) {
            rtc = std::make_shared<Rv8263c7Adapter>();
        } else if (BoardConfig::instance().getParameters().use_rv3028c7) {
            rtc = std::make_shared<Rv3028c7Adapter>();
        } else {
            ESP_LOGE(
                TAG,
                "Model of external RTC not specified for this board falling back to internal RTC.");
            rtc = std::make_shared<InternalRtcAdapter>();
        }
    } else {
        rtc = std::make_shared<InternalRtcAdapter>();
    }
    rtc->setup();

    // if it is an external rtc we have to sync to it periodically
    if (BoardConfig::instance().getParameters().has_rtc) {
        // callback for setting the resync flag
        auto rtcSyncTimerCb = [](TimerHandle_t timer) {
            // workaround to have access to the I2cTaskInstance since xTimerCreate only takes raw
            // c-functions. Therefore we give a pointer to the i2c-task instance as TimerID. See:
            // https://stackoverflow.com/questions/71199868/c-use-a-class-non-static-method-as-a-function-pointer-callback-in-freertos-xti
            I2cTask *taskPtr = static_cast<I2cTask *>(pvTimerGetTimerID(timer));
            if (timer == taskPtr->rtcSyncTimer) {
                taskPtr->resyncToExtRtc = true;
            }
        };
        // timer for synchronization
        rtcSyncTimer = xTimerCreate("RTC-sync-timer", RTC_SYNC_INTERVAL_MS / portTICK_PERIOD_MS,
                                    pdTRUE, static_cast<void *>(this), rtcSyncTimerCb);
    }
}

void I2cTask::synchronizeToExternalRtc() {
    auto setTime = [](const timeval time) { settimeofday(&time, &TZ_UTC); };
    if (rtc->synchronizeToClock(setTime)) {
        // if rtc didn't loose power since last ntp update, time should be ok
        stateTime.set(TimeSource::RTC);
    }

    resyncToExtRtc = false;
}

void I2cTask::updateExternalRtc() {
    // write the esp32 time to the external rtc (takes around 2ms)
    rtc->updateClock(time(NULL));
}

void I2cTask::setupSntp() {
    configTime(0, 0, "pool.ntp.org", "time.google.com");
}

String I2cTask::getCurrentIsoTime() {
    struct timeval nowWithMicroS;
    struct tm *nowBrokenDown;

    gettimeofday(&nowWithMicroS, NULL);
    nowBrokenDown = localtime(&(nowWithMicroS.tv_sec));

    char buf[31];
    strftime(buf, 31, "%Y-%m-%dT%H:%M:%S", nowBrokenDown);

    char millis[7];
    int ret = snprintf(millis, sizeof(millis), ".%03ldZ", nowWithMicroS.tv_usec / 1000);
    if (ret < 0) {
        ESP_LOGE("i2c_task", "snprintf in getCurrentIsoTime returned %d", ret);
    }
    strcat(buf, millis);

    return String(buf);
}

void I2cTask::signalBtTimeUpdate() {
    xSemaphoreGive(btTimeSemaphore);
}

void I2cTask::requestImcuForceReset() {
    xEventGroupSetBits(imcuForceResetEventGroup, UART_TASK_RESET_REQUEST_EVENT);
}

bool I2cTask::waitImcuForceResetComplete(TickType_t timeout) {
    return xEventGroupWaitBits(imcuForceResetEventGroup, UART_TASK_RESET_DONE_EVENT, true, false,
                               timeout) &
           UART_TASK_RESET_DONE_EVENT;
}

void I2cTask::run() {
#if ENABLE_BT_INIT_WATCHDOG
    unsigned long taskStartTime = millis();
    bool btInitSuccess = false;
#endif
    // get development mode state from preferences
    if (!preferences.isKey("dev_mode")){
        preferences.putBool("dev_mode", false);
    }
    developmentModeActive.set(preferences.getBool("dev_mode"));

    // I2C initialization
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);

    if (BoardConfig::instance().getParameters().has_rgb_led_driver) {
        // initialize the led animator
        ledAnimator.setBaseColor(RED);
        ledAnimator.setBaseBrightness(50);
        ledAnimator.setPointBrightness(125);
        ledAnimator.setFadeSteps(5);
        ledAnimator.setDelayTime(200);
        ledAnimator.init();
    }

    io.begin(&Wire);

    // Time synchronization
    setupExternalRtc();
    synchronizeToExternalRtc();
    resyncToExtRtc = false;
    setupSntp();

    PowerSavingStateMachine poweroffSM = PowerSavingStateMachine(rtc, &io);

    // writing the nfc tag
    NfcControl nfcController = NfcControl();
    nfcController.begin(&Wire);

    EventGroupHandle_t configChange = configHandlerTask.getConfigChangeEventGroup();
    // wait for initial config
    if (xEventGroupWaitBits(configChange, I2C_TASK_CONFIG_EVENT, false, false,
                            200 / portTICK_PERIOD_MS) &
        I2C_TASK_CONFIG_EVENT) {
        if (BoardConfig::instance().getParameters().has_rgb_led_driver) {
            ledAnimator.signalEventWithColorBlink(PINK);
        }

        Configuration *conf = configHandlerTask.getConfig();
        poweroffSM.updateConfigValues(conf);
        xEventGroupClearBits(configChange, I2C_TASK_CONFIG_EVENT);
        // and behave as if we just woke up to re-check the time intervals and powerOffThreshold
    }

    // start the poweroff state machine
    poweroffSM.reset();

    while (true) {
#if ENABLE_BT_INIT_WATCHDOG
        // check if the bt-init-watchdog should be triggered
        if (!btInitSuccess && millis() >= taskStartTime + BT_INIT_WATCHDOG_TIME_MS) {
            if (xSemaphoreTake(xBtInitSemaphore, 10) == pdFALSE) {
                // bt didn't initialize try to reboot
                ESP_LOGW(TAG, "BT-Init WATCHDOG TRIGGERED. Trying to reboot");
                portExpander.powerImcuDown();
                vTaskDelay(200 / portTICK_PERIOD_MS);
                ESP.restart();
                vTaskDelay(1000 / portTICK_PERIOD_MS);
            } else {
                btInitSuccess = true;
            }
        }
#endif
        // check if there was an ntp update or an update over bluetooth

        // sntp_sync_status resets automatically with this call
        sntp_sync_status_t sntpSyncStatus = sntp_get_sync_status();

        if (sntpSyncStatus == SNTP_SYNC_STATUS_COMPLETED ||
            uxSemaphoreGetCount(btTimeSemaphore) == 1) {
            if (BoardConfig::instance().getParameters().has_rgb_led_driver) {
                ledAnimator.signalEventWithColorBlink(CYAN);
            }
            // takes the semaphore if it was set and times out instantly if we got here because of
            // ntp
            bool wasBt = pdTRUE == xSemaphoreTake(btTimeSemaphore, 0);
            // update the external rtc if board has one
            if (BoardConfig::instance().getParameters().has_rtc) {
                updateExternalRtc();
            }

            // if this is the first ntp update since the rtc lost power set the rtc valid bit
            if (stateTime.get() == TimeSource::NOT_VALID) {
                rtc->setValid();
            }
            stateTime.set(wasBt ? TimeSource::BT : TimeSource::NTP);

            // no need to synchronize to the external rtc as long as ntp or bt-time is available
            if (BoardConfig::instance().getParameters().has_rtc) {
                xTimerReset(rtcSyncTimer, 100);
            }
        }

        // check if the mcu time should be synced to the external rtc
        if (resyncToExtRtc) {
            if (BoardConfig::instance().getParameters().has_rgb_led_driver) {
                ledAnimator.signalEventWithColorBlink(ORANGE);
            }
            synchronizeToExternalRtc();
            resyncToExtRtc = false;
        }

        // blink the status led
        unsigned long blinkDivider = rtc->getValid() ? 1000 : 250;
        if ((millis() / blinkDivider % 2 == 0) != statusLedState) {
            statusLedState = !statusLedState;  // Toggle LED state
            io.writeStatusLed(statusLedState);
        }

        // check for updated configuration
        if (xEventGroupGetBits(configChange) & I2C_TASK_CONFIG_EVENT) {
            if (BoardConfig::instance().getParameters().has_rgb_led_driver) {
                ledAnimator.signalEventWithColorBlink(PINK);
            }

            Configuration *conf = configHandlerTask.getConfig();
            poweroffSM.updateConfigValues(conf);
            xEventGroupClearBits(configChange, I2C_TASK_CONFIG_EVENT);
            // and behave as if we just woke up to re-check the time intervals and powerOffThreshold
            poweroffSM.reset();
        }

        // keep powered while bluetooth-communication is happening
        if (uxSemaphoreGetCount(bluetoothTask.btActivitySemaphore) > 0) {
            xSemaphoreTake(bluetoothTask.btActivitySemaphore, 10);
            poweroffSM.userActivity();
        }

        poweroffSM.executeStep();

        if (BoardConfig::instance().getParameters().has_rgb_led_driver) {
            if (interfaceMcuUartTask.stateFirmwareTransferRunning.get()) {
                ledAnimator.setBaseColor(BLUE);
            } else if (poweroffSM.getState() == PowerdownState::POWERING_DOWN) {
                ledAnimator.setBaseColor(YELLOW);
            } else if (interfaceMcuUartTask.stateMeasurementsComingIn.get()) {
                ledAnimator.setBaseColor(PURPLE);
            } else {
                ledAnimator.setBaseColor(RED);
            }

            ledAnimator.update();
        }

        // if there is an error led signal some faulty states
        if (!interfaceMcuUartTask.stateImcuConnected.get() || i2cTask.developmentModeActive.get()) {
            // always high
            if (!errorLedState) {
                io.writeErrorLed(true);
                errorLedState = true;
            }
        } else {
            if (errorLedState) {
                io.writeErrorLed(false);
                errorLedState = false;
            }
        }

        // if a force-reset for the imcu is requested do that
        if (xEventGroupClearBits(imcuForceResetEventGroup, UART_TASK_RESET_REQUEST_EVENT) &
            UART_TASK_RESET_REQUEST_EVENT) {
            io.enableImcu(false);
            imcuForceResetStart = millis();
            imcuForceResetNow = true;
        }
        // also if we pulled the run pin low pull it high after the minimum pulse duration
        if (imcuForceResetNow && imcuForceResetStart + IMCU_FORCE_RESET_MIN_DURATION < millis()) {
            io.enableImcu(true);
            imcuForceResetNow = false;
            xEventGroupSetBits(imcuForceResetEventGroup, UART_TASK_RESET_DONE_EVENT);
        }

        //check if development mode changed
        bool newDevelopmentModeState;
        if (developmentModeChangeMailbox->receive(&newDevelopmentModeState, 10)){
            developmentModeActive.set(newDevelopmentModeState);
            ESP_LOGI(TAG, "Development mode changed to %s", newDevelopmentModeState ? "ACTIVE" : "INACTIVE");
            preferences.putBool("dev_mode", newDevelopmentModeState);
        }        

        vTaskDelay(200 / portTICK_PERIOD_MS);
    }
}