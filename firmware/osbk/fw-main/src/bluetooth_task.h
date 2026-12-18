#ifndef BLUETOOTH_TASK
#define BLUETOOTH_TASK
/*
 * Includes
 */
#include <Arduino.h>
#include <ArduinoJson.h>
#include <NimBLEDevice.h>

#include "ble_live_data_service.h"
#include "ble_config_service.h"
#include "ble_collected_data_service.h"
#include "ble_time_service.h"
#include "ble_calibration_service.h"
#include "ble_transport.h"
#include "communication/queues.h"
#include "communication/request_response.h"
#include "task-base/task-base.h"
#include "utilities.h"
#include "sd_card_handler_task.h"

class BluetoothTask : public TaskBase {
   private:
    // interval for the bt-task
    static constexpr TickType_t BLUETOOTH_TASK_INTERVAL_MS = 10;

    // name-prefix for the app to filter osbk-devices by
    static constexpr const char* BLUETOOTH_NAME_PREFIX = "osbk-";

    // number of measurements that can be queued for sending over bluetooth as live data
    static constexpr int MEASUREMENT_QUEUE_SIZE = 10;

    SimpleQueue<char[DATA_POINT_QUEUE_ITEM_SIZE]> bluetoothMeasurementQueue;

    DynamicMailboxSender<JsonDocument> newGlobalConfigQueueSender;

    // senders for sd card requests
    SimpleRequestSender<measurements_request_t, measurements_response_t>
        measurementRequestsQueueSender;
    SimpleRequestSender<measurement_count_request_t, measurement_count_response_t>
        measurementCountRequestsQueueSender;
    SimpleQueueSender<mark_sent_request_t> markSentRequestsQueueSender;

    // queues for responses form the sd card task
    SimpleQueue<measurement_count_response_t> sdBtCountResponseQueue;   // to a count request
    SimpleQueue<measurements_response_t> sdBtMeasurementResponseQueue;  // to a measurement request

    NimBLEServer* nimbleGattServer;
    BleLiveDataService liveDataService;
    BleConfigService configService;
    BleCollectedDataService collectedDataService;
    BleTimeService timeService;
    BleCalibrationService CalibrationService;

    // the name for the bluetooth device without the prefix. if empty because not configured default
    // to the bluetooth-mac
    String bluetoothNameSuf = "";

    // the configured parameters to match internal ids with the paramUuids
    std::vector<SensorParameter> params = std::vector<SensorParameter>();

    String buildBluetoothName();

    void initializeBluetooth();

    const char* getTaskName() override {
        return "bluetoothTask";
    }
    uint32_t getTaskStackSize() override {
        return 8192;
    }
    UBaseType_t getTaskPriority() override {
        return 2;
    }

    void run() override;

   public:
    SemaphoreHandle_t btActivitySemaphore;
#if ENABLE_BT_INIT_WATCHDOG
    // semaphore indicating that SerialBT.init() was successfull
    SemaphoreHandle_t btInitSemaphore;
#endif

    BluetoothTask(SimpleQueue<char[DATA_POINT_QUEUE_ITEM_SIZE]>* bluetoothMeasurementQueue,
                  DynamicMailboxSender<JsonDocument> newGlobalConfigQueueSender,
                  SimpleRequestSender<measurements_request_t, measurements_response_t>
                      measurementRequestsQueueSender,
                  SimpleRequestSender<measurement_count_request_t, measurement_count_response_t>
                      measurementCountRequestsQueueSender,
                  SimpleQueueSender<mark_sent_request_t> markSentRequestsQueueSender)

        : TaskBase(),
          bluetoothMeasurementQueue(*bluetoothMeasurementQueue),
          newGlobalConfigQueueSender(newGlobalConfigQueueSender),
          measurementRequestsQueueSender(measurementRequestsQueueSender),
          measurementCountRequestsQueueSender(measurementCountRequestsQueueSender),
          markSentRequestsQueueSender(markSentRequestsQueueSender),
          sdBtCountResponseQueue(1),
          sdBtMeasurementResponseQueue(1),
          liveDataService(),
          configService(newGlobalConfigQueueSender),
          collectedDataService(measurementCountRequestsQueueSender, &sdBtCountResponseQueue,
                               measurementRequestsQueueSender, &sdBtMeasurementResponseQueue,
                               markSentRequestsQueueSender) {
        // create semaphores
        btActivitySemaphore = xSemaphoreCreateBinary();
#if ENABLE_BT_INIT_WATCHDOG
        btInitSemaphore = xSemaphoreCreateBinary();
#endif
    }

    ~BluetoothTask() {
        vSemaphoreDelete(btActivitySemaphore);
#if ENABLE_BT_INIT_WATCHDOG
        vSemaphoreDelete(btInitSemaphore);
#endif
    }
};
#endif