#ifndef SD_CARD_HANDLER_TASK
#define SD_CARD_HANDLER_TASK
/*
 * Includes
 */
#include "utilities.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include "communication/request_response.h"
#include "task-base/task-base.h"
#include "storage/sd_measurement_storage.h"
#include "storage/sd_measurement_types.h"

/*
 * Public macros
 */

/*
 * Public Structs, Enums
 */

class SdCardHandlerTask : public TaskBase {
   private:
    static constexpr const char* TAG = "SdCardHandlerTask";
    // name of the root directory for measurement storage
    static constexpr const char* MEASUREMENTS_DIRNAME = "/measurements";

    static constexpr unsigned int SD_MEASUREMENT_QUEUE_SIZE = 10;

    // interval to check for sd insertion if not present
    static constexpr unsigned long RECHECK_SD_INTERVAL_MS = 1000;

    // event for triggering a clear of stored measurements
    static constexpr EventBits_t CLEAR_MEASUREMENTS_EVENT = 1 << 0;

    // event group for clearing stored measurements
    EventGroupHandle_t xClearMeasurementsEventGroup;

    // the filesystem in use could either be SD_MMC or SD
    fs::FS* sdFilesystem;

    // object for handling the sd-storage
    SdMeasurementStorage measurementStorage;

    // queues that we need
    SimpleQueue<char[DATA_POINT_QUEUE_ITEM_SIZE]> sdMeasurementQueue;
    SimpleRequestQueue<measurement_count_request_t, measurement_count_response_t>
        measurementCountRequestsQueue;
    SimpleRequestQueue<measurements_request_t, measurements_response_t> measurementRequestsQueue;
    SimpleQueue<mark_sent_request_t> markSentRequestsQueue;
    DynamicMailboxSender<JsonDocument> newConfigQueueSender;

    // to store requests from other tasks
    SimpleRequest<measurement_count_request_t, measurement_count_response_t> countRequest;
    SimpleRequest<measurements_request_t, measurements_response_t> measurementRequest;
    mark_sent_request_t markSentRequest;

    // to store newest Measurement from imcu
    char incomingMeasurement[DATA_POINT_QUEUE_ITEM_SIZE];

    // buffers to pass measurements to bt_task or network task
    // one for each task possibly requesting measurements
    static constexpr int NUMBER_MEASUREMENTS_BUF = 2;
    // size per buffer
    static constexpr int MEASUREMENTS_BUF_SIZE = 10000;
    // enum for referencing each buffer
    enum class MeasurementsBufIndex {
        BT,
        NET
    };

    // wether the sd-card is plugged in or not
    bool sdPresent = false;
    unsigned long lastSdCheck = 0;

    // array of buffers for every requesting task
    char* measurementsBuf[NUMBER_MEASUREMENTS_BUF];

    char* selectMeasurementsBuf(measurements_request_t request);

    bool connectSdCard();
    void disconnectSdCard();

    void checkForConfig();

    void declinePendingRequests();

    const char* getTaskName() override {
        return "SD card Task";
    }

    uint32_t getTaskStackSize() override {
        return 8192;
    }
    UBaseType_t getTaskPriority() override {
        return 2;
    }

    void run() override;

   public:
    SdCardHandlerTask(SimpleQueue<char[DATA_POINT_QUEUE_ITEM_SIZE]>* sdMeasurementQueuePtr,
                      SimpleRequestQueue<measurement_count_request_t, measurement_count_response_t>*
                          measurementCountRequestsQueuePtr,
                      SimpleRequestQueue<measurements_request_t, measurements_response_t>*
                          measurementRequestsQueuePtr,
                      SimpleQueue<mark_sent_request_t>* markSentRequestsQueuePtr,
                      DynamicMailboxSender<JsonDocument> newConfigQueueSender)
        : TaskBase(),
          sdMeasurementQueue(*sdMeasurementQueuePtr),
          measurementCountRequestsQueue(*measurementCountRequestsQueuePtr),
          measurementRequestsQueue(*measurementRequestsQueuePtr),
          markSentRequestsQueue(*markSentRequestsQueuePtr),
          newConfigQueueSender(newConfigQueueSender) {
        xClearMeasurementsEventGroup = xEventGroupCreate();
    }

    void clearMeasurements();
};
#endif