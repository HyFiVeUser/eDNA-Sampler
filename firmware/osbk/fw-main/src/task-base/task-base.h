#ifndef TASK_BASE_H
#define TASK_BASE_H

#include <Arduino.h>

#include "communication/mailboxes.h"
#include "communication/status.h"

// @TODO: not to confuse with FreeRTOS task-states Ready, Running, Suspended, Blocked. Do we want to
// combine them?
enum class TaskShutdownState {
    RUNNING,
    SHUTDOWN,
    PENDING_SHUTDOWN
};

enum class TaskErrorState {
    OK,
    ERROR
};

enum class TaskSignal {
    NO_SIGNAL,
    SIGNAL_HIBERNATE,
    SIGNAL_HIBERNATE_IMMEDIATELY,
    SIGNAL_RESUME
};

class TaskBase {
   protected:
    TaskHandle_t taskHandle = NULL;

    TaskSignal receiveSignal();

    virtual const char* getTaskName() = 0;
    virtual uint32_t getTaskStackSize() = 0;
    virtual UBaseType_t getTaskPriority() = 0;

    // @TODO:
    // - Do we need parameters?
    // - We could also do the Arduino setup() and loop() thing to enforce shutdowns in between loop
    // iterations
    virtual void run() = 0;

    // Declare taskFunctionCaller as friend so that the taskFunction can stay protected
    friend void runCaller(void* pvParameters);

   public:
    Status<TaskShutdownState> stateTaskShutdown;
    Status<TaskErrorState> stateTaskError;

    TaskBase()
        : stateTaskShutdown(TaskShutdownState::RUNNING), stateTaskError(TaskErrorState::OK) {}

    ~TaskBase() {
        if (taskHandle != NULL) {
            vTaskDelete(taskHandle);
            taskHandle = NULL;
        }
    }

    TaskHandle_t getTaskHandle();

    // @TODO: Could be pause and resume as before?
    void hibernate();
    void hibernateImmediately();
    void resume();

    // @TODO: Could be create or something because technically it starts only after
    // vTaskStartScheduler() is called (automatically at the end of setup())
    bool startThread();
};

#endif