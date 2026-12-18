#include "unity.h"
#include "task-base/task-base.h"

SemaphoreHandle_t runningSem;

class MinimalTask : public TaskBase {
   protected:
    constexpr static const char* TASK_NAME = "MinimalTask";
    constexpr static uint32_t TASK_STACK_SIZE = 2048;
    constexpr static UBaseType_t TASK_PRIORITY = 4;

    const char* getTaskName() override {
        return TASK_NAME;
    }
    uint32_t getTaskStackSize() override {
        return TASK_STACK_SIZE;
    }
    UBaseType_t getTaskPriority() override {
        return TASK_PRIORITY;
    }

    // for testing purposes
    void processSignal() {
        TaskSignal signal = receiveSignal();
        switch (signal) {
            case TaskSignal::SIGNAL_HIBERNATE:
                if (getShutdownState() == TaskShutdownState::RUNNING) {
                    // on first shutdown signal PENDING
                    updateShutdownState(TaskShutdownState::PENDING_SHUTDOWN);
                } else if (getShutdownState() == TaskShutdownState::PENDING_SHUTDOWN) {
                    // on second shutdown signal SHUTDOWN
                    updateShutdownState(TaskShutdownState::SHUTDOWN);
                }
                break;
            case TaskSignal::SIGNAL_HIBERNATE_IMMEDIATELY:
                updateShutdownState(TaskShutdownState::SHUTDOWN);
                break;
            case TaskSignal::SIGNAL_RESUME:
                updateShutdownState(TaskShutdownState::RUNNING);
                break;
            case TaskSignal::NO_SIGNAL:
            default:
                // do nothing
                break;
        }
    }

    void run() override {
        xSemaphoreGive(runningSem);
        while (true) {
            processSignal();
            vTaskDelay(5 / portTICK_PERIOD_MS);
        }
    }

   public:
    // for testing purposes
    void setError() {
        updateStatus(TaskStatus::ERROR);
    }

    void setOk() {
        updateStatus(TaskStatus::OK);
    }
};

void setUp(void) {
    runningSem = xSemaphoreCreateBinary();
    TEST_ASSERT_NOT_NULL(runningSem);
}

void tearDown(void) {
    vSemaphoreDelete(runningSem);
    runningSem = NULL;
}

void test_task_creation() {
    MinimalTask task = MinimalTask();
    TEST_ASSERT_FALSE(xSemaphoreTake(runningSem, 0) == pdTRUE);
    TEST_ASSERT_TRUE(task.startThread());
    TEST_ASSERT_TRUE(xSemaphoreTake(runningSem, 10) == pdTRUE);
}

void test_task_get_shutdown_state() {
    MinimalTask task = MinimalTask();
    TEST_ASSERT_TRUE(task.startThread());

    TEST_ASSERT_EQUAL(TaskShutdownState::RUNNING, task.getShutdownState());
}

void test_task_get_status() {
    MinimalTask task = MinimalTask();
    TEST_ASSERT_TRUE(task.startThread());

    TEST_ASSERT_TRUE(xSemaphoreTake(runningSem, 10) == pdTRUE);
    TEST_ASSERT_EQUAL(TaskStatus::OK, task.getStatus());
}

void test_task_shutdown() {
    MinimalTask task = MinimalTask();
    TEST_ASSERT_TRUE(task.startThread());

    // send shutdown signal
    task.hibernate();
    vTaskDelay(5 / portTICK_PERIOD_MS);
    TEST_ASSERT_EQUAL(TaskShutdownState::PENDING_SHUTDOWN, task.getShutdownState());

    // send shutdown signal again
    task.hibernate();
    vTaskDelay(5 / portTICK_PERIOD_MS);
    TEST_ASSERT_EQUAL(TaskShutdownState::SHUTDOWN, task.getShutdownState());
}

void test_task_force_shutdown() {
    MinimalTask task = MinimalTask();
    TEST_ASSERT_TRUE(task.startThread());

    // send force shutdown signal
    task.hibernateImmediately();
    vTaskDelay(5 / portTICK_PERIOD_MS);
    TEST_ASSERT_EQUAL(TaskShutdownState::SHUTDOWN, task.getShutdownState());
}

void test_task_resume() {
    MinimalTask task = MinimalTask();
    TEST_ASSERT_TRUE(task.startThread());

    // send shutdown signal
    task.hibernateImmediately();
    vTaskDelay(5 / portTICK_PERIOD_MS);
    TEST_ASSERT_EQUAL(TaskShutdownState::SHUTDOWN, task.getShutdownState());

    // send resume signal
    task.resume();
    vTaskDelay(5 / portTICK_PERIOD_MS);
    TEST_ASSERT_EQUAL(TaskShutdownState::RUNNING, task.getShutdownState());
}

void setup() {
    delay(2000);

    UNITY_BEGIN();
    RUN_TEST(test_task_creation);
    RUN_TEST(test_task_get_shutdown_state);
    RUN_TEST(test_task_get_status);
    RUN_TEST(test_task_shutdown);
    RUN_TEST(test_task_force_shutdown);
    RUN_TEST(test_task_resume);
    UNITY_END();
}

void loop() {}