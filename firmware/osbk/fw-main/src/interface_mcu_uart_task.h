#ifndef INTERFACE_MCU_UART_TASK
#define INTERFACE_MCU_UART_TASK
/*
 * Includes
 */
#include "task-base/task-base.h"
#include "utilities.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <queue>
#include <vector>

#include "imcu_protocol_parser.h"
#include "imcu_code_transfer_controller.h"
#include "imcu_protocol_message_generator.h"
#include "bluetooth_task.h"
#include "config_handler_task.h"
#include "i2c_task.h"
#include "sd_card_handler_task.h"
#include "communication/queues.h"
#include "communication/status.h"
#include "config-model/sensor_parameter.h"

/*
 * Public macros
 */
constexpr const char* SENT_FILE_SUF = ".sent";

enum BusState {
    RECEIVING,
    SENDING,
    FULL_DUPLEX
};

class InterfaceMcuUartTask : public TaskBase {
   private:
    static constexpr TickType_t RECEIVE_DATA_TASK_INTERVAL_MS = 1;
    static constexpr uint8_t MAX_SENSORS = 32;

    static constexpr uint8_t TIMESTAMP_FIELD_ID = 0;
    static constexpr uint8_t SENSOR_DATA_ID_FIELD_ID = 1;
    static constexpr uint8_t DATA_FIELD_ID = 2;

    SimpleQueueSender<char[DATA_POINT_QUEUE_ITEM_SIZE]> bluetoothMeasurementQueueSender;
    SimpleQueueSender<char[DATA_POINT_QUEUE_ITEM_SIZE]> sensorDataToHTTPQueueSender;
    SimpleQueueSender<char[DATA_POINT_QUEUE_ITEM_SIZE]> sdMeasurementQueueSender;

    std::queue<imcu_protocol::Message> messageOutQueue;
    BusState busState;
    int timeOfLastMessageRequest = 0;

    ImcuProtocolParser imcuProtocolParser;

    ImcuCodeTransferController imcuCodeTransferController;

    int sampleIntervalSave = 0;
    int poweroffThreshMs = 0;
    bool poweroffEn = false;
    int sensPrepMs = 0;
    std::vector<SensorParameter> sensorParamsUart;

    bool poweroff = false;
    bool readyForPoweroff = false;
    uint32_t idsReceivedMask = 0;

    int timeOfLastTimestampSend = 0;  // seconds since boot, rolls over when millis() rolls over

    int timeOfLastMessageReceived = 0;
    int timeOfLastMeasurementReceived = 0;

    size_t busReceiveTimeouts = 0;
    static constexpr size_t BUS_RECEIVE_TIMEOUTS_FOR_ERROR = 5;

    bool interfaceMcuReady = false;

    unsigned long imcuForceResetLast = 0;
    static const int IMCU_FORCE_RESET_TIMEOUT = 2000;

    JsonDocument sensorDataJsonToSend;

    void updateBitmaskForPoweroff(int id);
    bool checkBitmaskReadyForPoweroff();
    void sendMessageFromQueue();
    void checkForNewImcuMessages();
    void sendImcuMessageRequest();
    void checkForWakeup();
    void sendCurrentTimeToImcu();
    void handleImcuForceReset();
    void processSensorData(imcu_protocol::Message message);
    void sendSensorData(JsonDocument& doc);
    void queueMessageToImcu(imcu_protocol::Message message);
    void tryShutdown(bool hibernateImmediately = false);
    void checkForNewConfiguration();

    void run() override;

    const char* getTaskName() override {
        return "interfaceMcuUartTask";
    }
    uint32_t getTaskStackSize() override {
        return 8192;
    }
    UBaseType_t getTaskPriority() override {
        return 4;
    }

   public:
    InterfaceMcuUartTask(
        SimpleQueueSender<char[DATA_POINT_QUEUE_ITEM_SIZE]> bluetoothMeasurementQueueSender,
        SimpleQueueSender<char[DATA_POINT_QUEUE_ITEM_SIZE]> sensorDataToHTTPQueueSender,
        SimpleQueueSender<char[DATA_POINT_QUEUE_ITEM_SIZE]> sdMeasurementQueueSender)
        : TaskBase(),
          bluetoothMeasurementQueueSender(bluetoothMeasurementQueueSender),
          sensorDataToHTTPQueueSender(sensorDataToHTTPQueueSender),
          sdMeasurementQueueSender(sdMeasurementQueueSender),
          stateFirmwareTransferRunning(false),
          stateMeasurementsComingIn(false),
          stateImcuConnected(true) {}

    Status<bool> stateFirmwareTransferRunning;
    Status<bool> stateMeasurementsComingIn;
    Status<bool> stateImcuConnected;
};

#endif