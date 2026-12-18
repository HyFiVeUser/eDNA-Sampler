/*
 * The task handling the bluetooth connection.
 */

/*
 * Includes
 */
#include "bluetooth_task.h"
#include "config_handler_task.h"
#include "interface_mcu_uart_task.h"
#include "main.h"
#include "sd_card_handler_task.h"
#include "i2c_task.h"
#include "communication/queues.h"
#include "communication/mailboxes.h"
#include "communication/request_response.h"
// #include "storage/profile_data_upload.h"

/**
 * Determine the bluetooth name from what is configured, or default to the mac-address.
 *
 * Attaches the name prefix.
 *
 * @return the name as string
 */
String BluetoothTask::buildBluetoothName() {
    // if no configured name use mac instead
    if (bluetoothNameSuf.equals("")) {
        uint8_t bt_mac[6] = {0};
        if (esp_read_mac(&bt_mac[0], ESP_MAC_BT) != ESP_OK) {
            Serial.println("Reading Mac-Adress failed");
            bluetoothNameSuf = "module";
        } else {
            char buf[18];
            snprintf(&buf[0], 18, "%02x%02x%02x%02x%02x%02x", MAC2STR(bt_mac));
            bluetoothNameSuf = buf;
        }
    }

    return BLUETOOTH_NAME_PREFIX + bluetoothNameSuf;
}

/**
 * Initializes the bluetooth le device and all services.
 *
 * Uses the configured name or mac address if not configured.
 */
void BluetoothTask::initializeBluetooth() {
    bool ret = NimBLEDevice::init(buildBluetoothName().c_str());
    if (!ret) {
        Serial.println("NimBLEDevice::init() failed.");
    }

    NimBLEDevice::setSecurityAuth(BLE_SM_PAIR_AUTHREQ_SC);
    NimBLEDevice::setMTU(BLE_ATT_MTU_MAX);

    nimbleGattServer = NimBLEDevice::createServer();
    if (!nimbleGattServer) {
        Serial.println("NimBLEDevice::createServer() failed.");
    }

    liveDataService.begin(nimbleGattServer, params);

    configService.begin(nimbleGattServer);

    collectedDataService.begin(nimbleGattServer);

    timeService.begin(nimbleGattServer);

    CalibrationService.begin(nimbleGattServer);

    NimBLEAdvertising* advertising = NimBLEDevice::getAdvertising();
    if (!advertising) {
        Serial.println("NimBLEDevice::getAdvertising() failed.");
    }

    ret = advertising->setName(buildBluetoothName().c_str());
    if (!ret) {
        Serial.println("advertising->setName() failed.");
    }

    ret = advertising->addServiceUUID(liveDataService.getUuid());
    if (!ret) {
        Serial.println("Couldn't add live data service to advertisement.");
    }

    ret = advertising->addServiceUUID(collectedDataService.getUuid());
    if (!ret) {
        Serial.println("Couldn't add collected data service to advertisement.");
    }

    ret = advertising->addServiceUUID(timeService.getUuid());
    if (!ret) {
        Serial.println("Couldn't add time service to advertisement.");
    }

    ret = advertising->addServiceUUID(CalibrationService.getUuid());
    if (!ret) {
        Serial.println("Couldn't add calibration service to advertisement.");
    }
    advertising->enableScanResponse(true);

    ret = advertising->start();
    if (!ret) {
        Serial.println("advertising->start() failed.");
    } else {
        Serial.print("The bluetooth device \"");
        Serial.print(BLUETOOTH_NAME_PREFIX + bluetoothNameSuf);
        Serial.println("\" is now visible.");
    }

    nimbleGattServer->advertiseOnDisconnect(true);
}

/**
 * Task-function for the bluetooth task.
 *
 * initializes the bluetooth connection and its callbacks and waits for new measurements to be
 * sent
 *
 * @param pvParameters possible task parameters currently not used
 */
//
void BluetoothTask::run() {
    EventGroupHandle_t configChange = configHandlerTask.getConfigChangeEventGroup();

    // wait for initial config from flash if available
    if (xEventGroupWaitBits(configChange, BLUETOOTH_TASK_CONFIG_EVENT, true, false,
                            200 / portTICK_PERIOD_MS) &
        BLUETOOTH_TASK_CONFIG_EVENT) {
        // bluetoothNameSuf = mainMcuConfiguration.getBluetoothName();
        Configuration* conf = configHandlerTask.getConfig();
        params = conf->getParameters();
    }

    // workaround to not block power down if bt couldn't be initialized and is stuck in
    // SerialBT.begin()
    stateTaskShutdown.set(TaskShutdownState::SHUTDOWN);
    initializeBluetooth();
#if ENABLE_BT_INIT_WATCHDOG
    // bluetooth initialization was successfull so no need to restart, give the semaphore
    xSemaphoreGive(btInitSemaphore);
#endif
    if (receiveSignal() == TaskSignal::NO_SIGNAL || receiveSignal() == TaskSignal::SIGNAL_RESUME) {
        stateTaskShutdown.set(TaskShutdownState::RUNNING);
    }

    while (true) {
        vTaskDelay(10 / portTICK_PERIOD_MS);
        // wait for new measurement to send
        char measurementJson[DATA_POINT_QUEUE_ITEM_SIZE];
        bluetoothMeasurementQueue.peek(&measurementJson, BLUETOOTH_TASK_INTERVAL_MS);

        // check if we got a signal to pause or resume
        TaskSignal signal = receiveSignal();
        if (signal == TaskSignal::SIGNAL_HIBERNATE ||
            signal == TaskSignal::SIGNAL_HIBERNATE_IMMEDIATELY) {
            // give the shutdown semaphore if we should pause and do nothing
            stateTaskShutdown.set(TaskShutdownState::SHUTDOWN);
            continue;
        } else if (signal == TaskSignal::SIGNAL_RESUME) {
            // take the shutdown semaphore if we should resume
            stateTaskShutdown.set(TaskShutdownState::RUNNING);
        } else if (stateTaskShutdown.get() == TaskShutdownState::SHUTDOWN) {
            // if we are already paused do nothing
            // otherwise execute normally
            continue;
        }

        // send a new measurement over bluetooth if it is available
        if (bluetoothMeasurementQueue.receive(&measurementJson, 1)) {
            // publish the measurement over bluetooth
            liveDataService.updateMeasurement(measurementJson);
        }

        // signal to the i2c task that there is something happening
        if (nimbleGattServer->getConnectedCount()) {
            // use delay to protect the kernel from spam all the time
            static int8_t sem_delay_cnt = -1;
            if (++sem_delay_cnt == 0) {
                sem_delay_cnt = -50;  // 50 * 10msec  = 0.5 sec
                xSemaphoreGive(btActivitySemaphore);
            }
        }

        if (xEventGroupGetBits(configChange) & BLUETOOTH_TASK_CONFIG_EVENT) {
            Configuration* conf = configHandlerTask.getConfig();
            bluetoothNameSuf = conf->getBluetoothName();
            params = conf->getParameters();
            xEventGroupClearBits(configChange, BLUETOOTH_TASK_CONFIG_EVENT);

            liveDataService.setParameters(params);

            NimBLEDevice::setDeviceName(buildBluetoothName().c_str());
        }

        if (sdBtCountResponseQueue.available()) {
            measurement_count_response_t countResp;
            bool ret = sdBtCountResponseQueue.receive(&countResp, 0);
            // duProfiler.countTemp.btGotResponse = millis();
            if (ret && nimbleGattServer->getConnectedCount()) {
                collectedDataService.respondCount(countResp);
            }
        }
        if (sdBtMeasurementResponseQueue.available()) {
            measurements_response_t measurementResp;
            bool ret = sdBtMeasurementResponseQueue.receive(&measurementResp, 0);
            // duProfiler.measTemp.btGotResponse = millis();
            if (ret && nimbleGattServer->getConnectedCount()) {
                collectedDataService.respondMeasurements(measurementResp);
                // duProfiler.measTemp.btSendingResponseDone = millis();
                // duProfiler.saveChunkResult();
            }
        }

        // poll the watchdog for pending storage requests
        // sends busy message if expired
        collectedDataService.pollPending();
    }
}

static void TEST_BLUETOOTH_CHUNKING() {
    std::string test_str =
        "1234567890123456789012ABCD1234567890123456789012ABCD1234567890123456789012ABCD123456789012"
        "3456789012ABCD1234567890123456789012ABCD1234567890123456789012ABCD1234567890123456789012AB"
        "CD1234567890123456789012ABCD1234567890123456789012ABCD1234567890123456789012ABCD1234567890"
        "123456789012ABCD1234567890123456789012ABCD123456789012"
        "3456789012ABCD1234567890123456789012ABCD1234567890123456789012ABCD1234567890123456789012AB"
        "CD1234567890123456789012ABCD1234567890123456789012ABCD1234567890123456789012ABCD1234567890"
        "123456789012ABCD1234567890123456789012ABCD123456789012"
        "3456789012ABCD1234567890123456789012ABCD1234567890123456789012ABCD1234567890123456789012AB"
        "CD1234567890123456789012ABCD1234567890123456789012ABCD1234567890123456789012ABCD1234567890"
        "123456789012ABCD1234567890123456789012ABCD123456789012"
        "3456789012ABCD1234567890123456789012ABCD1234567890123456789012ABCD1234567890123456789012AB"
        "CD1234567890123456789012ABCD1234567890123456789012ABCD";

    const auto expected_num_of_packets =
        test_str.length() / sizeof(Transfer_Packet_t::chunk_t::payload) +
        ((test_str.length() % sizeof(Transfer_Packet_t::chunk_t::payload)) ? 1 : 0);

    Transfer_Packet_Receiver receive_from_module = {};
    const auto receiver_validator = [&receive_from_module, &test_str, &expected_num_of_packets](
                                        const Transfer_Packet_t& transfer_packet) {
        const auto status = receive_from_module.Process_incoming_Packet(transfer_packet);
        assert(status != Transfer_Packet_Receiver::Transfer_Status::Error_Detected);
        assert(transfer_packet.metadata.total_num_packets == expected_num_of_packets);

        if (status == Transfer_Packet_Receiver::Transfer_Status::Finished) {
            bool equal_strings = receive_from_module.whole_content.equals(test_str.c_str());
            assert(equal_strings == true);
        }
    };
    BleTransmit::Send_Str_by_Chunks(test_str, receiver_validator);
}
