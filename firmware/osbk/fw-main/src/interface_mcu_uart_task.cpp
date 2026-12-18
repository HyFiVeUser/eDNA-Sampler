/*
 * Includes
 */
#include "main.h"
#include "interface_mcu_uart_task.h"

void InterfaceMcuUartTask::updateBitmaskForPoweroff(int id) {
    // because ids start at 1 but bitmask at 0
    id = id - 1;

    // update the bitmask for received ids
    if (0 <= id && id < MAX_SENSOR_PARAMETERS) {
        idsReceivedMask |= 1 << id;
    }
}

bool InterfaceMcuUartTask::checkBitmaskReadyForPoweroff() {
    // check if we received all ids
    // what we expect, a one for every id we need
    uint32_t should = (1 << sensorParamsUart.size()) - 1;
    // Serial.println("should: " + String(should));
    // Serial.println("mask: " + String(idsReceivedMask));
    if ((idsReceivedMask & should) == should &&
        imcuCodeTransferController.state == imcu_code_transfer::States::NO_TRANSFER) {
        return true;
    }
    // Serial.println("not ready");
    return false;
}

void InterfaceMcuUartTask::tryShutdown(bool hibernateImmediately) {
    if (stateTaskShutdown.get() == TaskShutdownState::SHUTDOWN) {
        return;
    }

    if (hibernateImmediately || checkBitmaskReadyForPoweroff()) {
        Serial.println("UART Task is ready for shutdown");
        stateTaskShutdown.set(TaskShutdownState::SHUTDOWN);
    }
}

void InterfaceMcuUartTask::checkForWakeup() {
    // if the alarm for the next measurement happens while we are still powered by the user
    // button get the shutdown semaphore back and resume
    if (stateTaskShutdown.get() == TaskShutdownState::SHUTDOWN &&
        receiveSignal() == TaskSignal::SIGNAL_RESUME) {
        // Serial.println("[uart]: Trying to take uartSemaphore");
        stateTaskShutdown.set(TaskShutdownState::RUNNING);
        idsReceivedMask = 0;
        // Serial.println("[uart]: got uartSemaphore");
    }
}

void InterfaceMcuUartTask::handleImcuForceReset() {
    if (i2cTask.developmentModeActive.get()) {
        return;
    }

    int timeout = (interfaceMcuReady) ? 10000 : 2000;

    // when the interfaceMcu was not ready before we ping it every 2s and expect it to answer every
    // 2 seconds
    // if the interfaceMcu was alread ready we ping it at least every 6 seconds but after
    // 10 seconds we want to force a reset
    if ((millis() - timeOfLastMessageRequest) > 2000 &&
        (millis() - timeOfLastMessageReceived) > timeout) {
        // initiate reset
        if (imcuForceResetLast + IMCU_FORCE_RESET_TIMEOUT < millis()) {
            i2cTask.requestImcuForceReset();
            Serial.println("Request force reset");
            // then wait for the reset to be done
            if (i2cTask.waitImcuForceResetComplete(portMAX_DELAY)) {
                // discard any ready message that maybe got through before the reset
                Serial2.readString();
                imcuForceResetLast = millis();
                Serial.println("Force reset done");
                // we also have to reset the code-transfer-controller to start measuring on the imcu
                imcuCodeTransferController.markPendingTransfer();
            }
        }
    }
}

void InterfaceMcuUartTask::checkForNewConfiguration() {
    EventGroupHandle_t configChange = configHandlerTask.getConfigChangeEventGroup();
    if (xEventGroupGetBits(configChange) & UART_TASK_CONFIG_EVENT) {
        Configuration* conf = configHandlerTask.getConfig();
        poweroffThreshMs = conf->getPoweroffThresholdMs();
        poweroffEn = conf->getPoweroffEnable();
        sampleIntervalSave = conf->getSampleIntervalMs();
        sensPrepMs = conf->getSensorPrepMs();
        sensorParamsUart = conf->getParameters();
        imcuCodeTransferController.markPendingTransfer();

        xEventGroupClearBits(configChange, UART_TASK_CONFIG_EVENT);
        poweroff = sampleIntervalSave - sensPrepMs >= poweroffThreshMs && poweroffEn;
    }
}

void InterfaceMcuUartTask::sendSensorData(JsonDocument& doc) {
    char serializedData[DATA_POINT_QUEUE_ITEM_SIZE];
    serializeJson(doc, serializedData);
#if ENABLE_NETWORK_TASK
    sensorDataToHTTPQueueSender.send(serializedData, 0);
#endif
    bluetoothMeasurementQueueSender.send(serializedData, 0);
    sdMeasurementQueueSender.send(serializedData, 0);
}

void InterfaceMcuUartTask::queueMessageToImcu(imcu_protocol::Message message) {
    messageOutQueue.push(message);
}

void InterfaceMcuUartTask::sendCurrentTimeToImcu() {
    // send out timestamp regularly
    int timeSinceBootInSeconds;
    if (imcuCodeTransferController.state == imcu_code_transfer::States::NO_TRANSFER ||
        imcuCodeTransferController.state == imcu_code_transfer::States::PENDING_TRANSFER ||
        imcuCodeTransferController.state == imcu_code_transfer::States::WAIT_FOR_RESET) {
        if (interfaceMcuReady &&
            imcuCodeTransferController.state != imcu_code_transfer::States::WAIT_FOR_RESET) {
            timeSinceBootInSeconds = millis() / 10000;
        } else {
            timeSinceBootInSeconds = millis() / 1000;
        }

        if (timeOfLastTimestampSend != timeSinceBootInSeconds) {
            timeOfLastTimestampSend = timeSinceBootInSeconds;
            queueMessageToImcu(imcu_protocol_message_generator::getCurrentTimeMessage());
        }
    }
}

void InterfaceMcuUartTask::processSensorData(imcu_protocol::Message message) {
    sensorDataJsonToSend["id"] = message.payloadFields[SENSOR_DATA_ID_FIELD_ID];
    sensorDataJsonToSend["nvalue"] = message.payloadFields[DATA_FIELD_ID];
    sensorDataJsonToSend["timestamp"] = (message.commandField == "I_DataTimestamp")
                                            ? message.payloadFields[TIMESTAMP_FIELD_ID]
                                            : "";
    sendSensorData(sensorDataJsonToSend);
    updateBitmaskForPoweroff(message.payloadFields[SENSOR_DATA_ID_FIELD_ID].toInt());
    timeOfLastMeasurementReceived = millis();
}

void InterfaceMcuUartTask::sendMessageFromQueue() {
    if (busState == RECEIVING) {
        return;
    }
    if (messageOutQueue.empty()) {
        return;
    }
    imcu_protocol::Message message = messageOutQueue.front();
    String serializedMessage = message.serialize();
    Serial2.print(serializedMessage);
    if (!message.commandField.equals("M_?")) {
        ESP_LOGI("MMCU-Message", "%s", serializedMessage.c_str());
    }
    messageOutQueue.pop();

    if (busState == SENDING && message.commandField == "M_?") {
        Serial2.flush();
        busState = RECEIVING;
    }
}

void InterfaceMcuUartTask::checkForNewImcuMessages() {
    if (stateTaskShutdown.get() == TaskShutdownState::SHUTDOWN) {
        return;
    }
    if (Serial2.available() && imcuProtocolParser.parseMessageChar(Serial2.read()) == 1) {
        if (!imcuProtocolParser.returnMessage.commandField.equals("I_!")) {
            ESP_LOGI("IMCU-Message", "%s",
                     imcuProtocolParser.returnMessage.toPrintableString().c_str());
        }
        timeOfLastMessageReceived = millis();
        busReceiveTimeouts = 0;
        imcu_protocol::Message returnMessage = imcuProtocolParser.returnMessage;
        if (busState == RECEIVING && returnMessage.commandField == "I_!") {
            busState = SENDING;
        }
        if (returnMessage.commandField == "I_Data" ||
            returnMessage.commandField == "I_DataTimestamp") {
            processSensorData(returnMessage);
        } else if (returnMessage.commandField == "I_Ready") {
            if (interfaceMcuReady == false) {
                interfaceMcuReady = true;
            }
        }
        if (imcuCodeTransferController.state != imcu_code_transfer::States::NO_TRANSFER) {
            imcuCodeTransferController.handleNewMessage(returnMessage);
        }
    }
}

void InterfaceMcuUartTask::sendImcuMessageRequest() {
    int timeout =
        (imcuCodeTransferController.state == imcu_code_transfer::States::NO_TRANSFER) ? 2000 : 6000;

    if (busState == SENDING) {
        if ((millis() - timeOfLastMessageRequest) > 10) {
            timeOfLastMessageRequest = millis();
            queueMessageToImcu(imcu_protocol_message_generator::getImcuMessageRequestMessage());
        }
    }

    if (busState == RECEIVING) {
        if ((millis() - timeOfLastMessageRequest) > timeout &&
            (millis() - timeOfLastMessageReceived) > timeout) {
            busReceiveTimeouts += 1;
            busState = SENDING;
        }
    }
}

void InterfaceMcuUartTask::run() {
    if (BoardConfig::instance().getParameters().imcu_uart_rs485) {
        busState = SENDING;
    } else {
        busState = FULL_DUPLEX;
    }

    while (true) {
        checkForWakeup();

        if (stateTaskShutdown.get() == TaskShutdownState::SHUTDOWN) {
            vTaskDelay(500 / portTICK_PERIOD_MS);
            continue;
        }

        checkForNewImcuMessages();
        sendCurrentTimeToImcu();
        handleImcuForceReset();

        sendMessageFromQueue();
        sendImcuMessageRequest();

        TaskSignal signal = receiveSignal();
        if (signal == TaskSignal::SIGNAL_HIBERNATE ||
            signal == TaskSignal::SIGNAL_HIBERNATE_IMMEDIATELY) {
            tryShutdown(signal == TaskSignal::SIGNAL_HIBERNATE_IMMEDIATELY ? true : false);
        }

        // if imcu is ready and poweroff is not being prepared, check for code transfer to start or
        // new code transfer messages being queued
        if (interfaceMcuReady && stateTaskShutdown.get() != TaskShutdownState::SHUTDOWN) {
            if (imcuCodeTransferController.state == imcu_code_transfer::States::PENDING_TRANSFER) {
                Serial.println("IMCU_TASK: starting code transfer to imcu");
                imcuCodeTransferController.startCodeTransfer();
            }
            if (imcuCodeTransferController.state != imcu_code_transfer::States::NO_TRANSFER &&
                imcuCodeTransferController.state != imcu_code_transfer::States::PENDING_TRANSFER) {
                imcu_protocol::Message messageToSend =
                    imcuCodeTransferController.getNextMessageToSend();
                if (!messageToSend.isEmpty()) {
                    queueMessageToImcu(messageToSend);
                }
            }
        }

        checkForNewConfiguration();

        if (imcuCodeTransferController.state == imcu_code_transfer::States::NO_TRANSFER) {
            stateFirmwareTransferRunning.set(false);
        } else {
            stateFirmwareTransferRunning.set(true);
        }

        // set measurements_coming_in status flag - used for displaying via led's
        if ((millis() - timeOfLastMeasurementReceived) > (2 * sampleIntervalSave + 500)) {
            stateMeasurementsComingIn.set(false);
        } else {
            stateMeasurementsComingIn.set(true);
        }

        // if we the interface mcu didn't react enough times signal an error
        if (busReceiveTimeouts < BUS_RECEIVE_TIMEOUTS_FOR_ERROR) {
            stateImcuConnected.set(true);
        } else {
            stateImcuConnected.set(false);
        }

        // potentionally too slow for higher data rates. Should be fine for initial tests.
        vTaskDelay(RECEIVE_DATA_TASK_INTERVAL_MS / portTICK_PERIOD_MS);
    }
}