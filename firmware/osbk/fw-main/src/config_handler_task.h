#ifndef CONFIG_HANDLER_TASK
#define CONFIG_HANDLER_TASK
/*
 * Includes
 */
#include <Arduino.h>
#include "config-model/configuration.h"
#include "config_control.h"
#include "communication/mailboxes.h"
#include "task-base/task-base.h"

/*
 * Public constants
 */
// Events for each receiving task in the ConfigChangeEventGroup
constexpr EventBits_t NETWORK_TASK_CONFIG_EVENT = 1 << 0;
constexpr EventBits_t SD_TASK_CONFIG_EVENT = 1 << 1;
constexpr EventBits_t BLUETOOTH_TASK_CONFIG_EVENT = 1 << 2;
constexpr EventBits_t I2C_TASK_CONFIG_EVENT = 1 << 3;
constexpr EventBits_t UART_TASK_CONFIG_EVENT = 1 << 4;

class ConfigHandlerTask : public TaskBase {
   private:
    // the task-interval
    static constexpr TickType_t CONFIG_HANDLER_INTERVAL_MS = 100;

    // the object containing the configuration parameters
    ConfigControl configController;

    DynamicMailbox<JsonDocument> newGlobalConfigQueue;

    /** the task-handle for the config-task */
    TaskHandle_t config_handler_task_handle;

    const char* getTaskName() override {
        return "Config Handler Task";
    }

    uint32_t getTaskStackSize() override {
        return 8192;
    }

    UBaseType_t getTaskPriority() override {
        return 2;
    }

    void run() override;

   public:
    /** mutex protecting the configuration in flash */
    SemaphoreHandle_t configFlashMutex;

    ConfigHandlerTask(DynamicMailbox<JsonDocument>* newGlobalconfigQueuePtr)
        : configController(NETWORK_TASK_CONFIG_EVENT | SD_TASK_CONFIG_EVENT |
                           BLUETOOTH_TASK_CONFIG_EVENT | I2C_TASK_CONFIG_EVENT |
                           UART_TASK_CONFIG_EVENT),
          newGlobalConfigQueue(*newGlobalconfigQueuePtr) {
        configFlashMutex = xSemaphoreCreateMutex();
    }

    ~ConfigHandlerTask() {
        vSemaphoreDelete(configFlashMutex);
    }

    EventGroupHandle_t getConfigChangeEventGroup();

    Configuration* getConfig();
};
#endif