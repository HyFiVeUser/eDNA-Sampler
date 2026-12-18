/*
 * A task for testing to receive a configuration over bluetooth.
 */

/*
 * Includes
 */
#include "config_handler_task.h"

#include <ArduinoJson.h>
#include "main.h"

#include "bluetooth_task.h"
#include "interface_mcu_uart_task.h"

EventGroupHandle_t ConfigHandlerTask::getConfigChangeEventGroup() {
    return configController.getConfigChangeEventGroup();
}

Configuration* ConfigHandlerTask::getConfig() {
    return configController.getConfig();
}

/**
 * Waits for new configurations, stores them and notifies other tasks.
 *
 * @param pvParameters possible FreeRtos task-parameters, currently not in use
 */
void ConfigHandlerTask::run() {
    configController.begin(&LittleFS, &configFlashMutex);
    while (true) {
        // check if we got a signal to pause or resume
        TaskSignal signal = receiveSignal();
        if ((signal == TaskSignal::SIGNAL_HIBERNATE && newGlobalConfigQueue.isEmpty()) ||
            signal == TaskSignal::SIGNAL_HIBERNATE_IMMEDIATELY) {
            stateTaskShutdown.set(TaskShutdownState::SHUTDOWN);
            continue;
        } else if (signal == TaskSignal::SIGNAL_RESUME) {
            stateTaskShutdown.set(TaskShutdownState::RUNNING);
        } else if (stateTaskShutdown.get() == TaskShutdownState::SHUTDOWN) {
            // if we are already paused do nothing
            // otherwise execute normally
            vTaskDelay(CONFIG_HANDLER_INTERVAL_MS / portTICK_PERIOD_MS);
            continue;
        }
        // check if new config received
        JsonDocument receivedConfig;
        if (newGlobalConfigQueue.receive(receivedConfig, CONFIG_HANDLER_INTERVAL_MS)) {
            configController.processNewConfig(receivedConfig);
        }
    }
}