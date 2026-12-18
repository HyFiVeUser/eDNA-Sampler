#include "task-base.h"

void runCaller(void* pvParameters) {
    TaskBase* task = (TaskBase*)pvParameters;
    task->run();
    vTaskDelete(NULL);
}

/*
 * Protected members
 */

TaskHandle_t TaskBase::getTaskHandle() {
    return taskHandle;
}

TaskSignal TaskBase::receiveSignal() {
    // not actually clearing the value. The second argument specifies that no bits should be cleared
    // this is done to peek the value
    return (TaskSignal)ulTaskNotifyValueClear(taskHandle, 0);
}

/*
 * Public members
 */
bool TaskBase::startThread() {
    if (taskHandle != NULL) {
        return false;  // Task already created
    }

    // Create the task using the taskFunctionCaller and giving a pointer to this object as parameter
    return xTaskCreate(runCaller, getTaskName(), getTaskStackSize(), this, getTaskPriority(),
                       &taskHandle) == pdPASS;
}

void TaskBase::hibernate() {
    if (!taskHandle) {
        return;
    }
    xTaskNotify(taskHandle, (uint32_t)TaskSignal::SIGNAL_HIBERNATE, eSetValueWithOverwrite);
}

void TaskBase::hibernateImmediately() {
    if (!taskHandle) {
        return;
    }
    xTaskNotify(taskHandle, (uint32_t)TaskSignal::SIGNAL_HIBERNATE_IMMEDIATELY,
                eSetValueWithOverwrite);
}

void TaskBase::resume() {
    if (!taskHandle) {
        return;
    }
    xTaskNotify(taskHandle, (uint32_t)TaskSignal::SIGNAL_RESUME, eSetValueWithOverwrite);
}
