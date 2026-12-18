#include "imcu_code_transfer_controller.h"

#include <Arduino.h>

#include "imcu_protocol_message_generator.h"
#include "interface_mcu_uart_task.h"
#include "sd_card_handler_task.h"
#include "config_handler_task.h"
#include "main.h"

ImcuCodeTransferController::ImcuCodeTransferController()
    : state(imcu_code_transfer::States::NO_TRANSFER),
      codeTransferFilenameCounter(0),
      imcuRestartRequired(false),
      newFiles(false) {}

void ImcuCodeTransferController::markPendingTransfer() {
    state = imcu_code_transfer::States::PENDING_TRANSFER;
}

void ImcuCodeTransferController::startCodeTransfer() {
    Configuration* conf = configHandlerTask.getConfig();
    filenamesForCodeTransfer = conf->getPythonFileNames();

    // Serial.println("Stop measurement");
    outboundMessageQueue.push(imcu_protocol_message_generator::getStopMeasurementMessage());
    state = imcu_code_transfer::INIT_CONFIG_TRANSFER;
    imcuRestartRequired = false;
    newFiles = false;
    codeTransferFilenameCounter = 0;
}

void ImcuCodeTransferController::handleNewMessage(imcu_protocol::Message newMessage) {
    if (newMessage.commandField == "I_Ready") {
        if (state == imcu_code_transfer::States::WAIT_FOR_RESET) {
            state = imcu_code_transfer::States::RESET_DONE;
        }
    } else if (newMessage.commandField == "I_ImcuRestartAck") {
        if (state == imcu_code_transfer::States::WAIT_FOR_RESET_ACK) {
            state = imcu_code_transfer::States::WAIT_FOR_RESET;
        }
    } else if (newMessage.commandField == "I_SensorCodeAck") {
        if (state == imcu_code_transfer::States::WAIT_FOR_FILE_SEGMENT_TRANSFER_ACK) {
            state = imcu_code_transfer::States::TRANSFER_MULTI_SEGMENT_FILE;
        }
    }
}

imcu_protocol::Message ImcuCodeTransferController::getNextMessageToSend() {
    updateTransferState();
    imcu_protocol::Message returnMessage;
    if (outboundMessageQueue.empty()) {
        returnMessage = imcu_protocol::Message();
    } else {
        returnMessage = outboundMessageQueue.front();
        outboundMessageQueue.pop();
    }
    return returnMessage;
}

void ImcuCodeTransferController::updateTransferState() {
    if (state == imcu_code_transfer::States::INIT_CONFIG_TRANSFER) {
        // skip if config didn't change since last transmission
        if (LittleFS.exists("/config.json" + String(SENT_FILE_SUF))) {
            state = imcu_code_transfer::States::INIT_FILE_TRANSFER;
        } else {
            outboundMessageQueue.push(
                imcu_protocol_message_generator::getEraseFileMessage("config.json"));
            (void)xSemaphoreTake(configHandlerTask.configFlashMutex, portMAX_DELAY);
            currentFilenameForCodeTransfer = "config.json";
            currentCodeFile = LittleFS.open("/config.json");
            state = imcu_code_transfer::States::TRANSFER_MULTI_SEGMENT_FILE;
            imcuRestartRequired = true;
        }
    } else if (state == imcu_code_transfer::States::INIT_FILE_TRANSFER) {
        // skip files that already have been sent
        while (codeTransferFilenameCounter < filenamesForCodeTransfer.size() &&
               LittleFS.exists("/imcu-code/" +
                               filenamesForCodeTransfer[codeTransferFilenameCounter] +
                               SENT_FILE_SUF)) {
            codeTransferFilenameCounter++;
        }
        if (codeTransferFilenameCounter < filenamesForCodeTransfer.size()) {
            currentFilenameForCodeTransfer =
                filenamesForCodeTransfer[codeTransferFilenameCounter++];
            // Serial.println("erase file");
            outboundMessageQueue.push(imcu_protocol_message_generator::getEraseFileMessage(
                currentFilenameForCodeTransfer));
            currentCodeFile = LittleFS.open("/imcu-code/" + currentFilenameForCodeTransfer);

            state = imcu_code_transfer::States::TRANSFER_MULTI_SEGMENT_FILE;
            imcuRestartRequired = true;
            newFiles = true;
        } else if (imcuRestartRequired) {
            // restart the imcu if we transmitted new files
            // Serial.println("reset imcu");
            outboundMessageQueue.push(imcu_protocol_message_generator::getSendResetIMCUMessage());
            state = imcu_code_transfer::States::WAIT_FOR_RESET_ACK;

            if (newFiles) {
                // then we can send the clear event to the sd-card-task to clear saved measurements
                // and the queue
                sdCardHandlerTask.clearMeasurements();
            }
        } else {
            // no restart required so we can continue with sending a start-measurement
            // command
            state = imcu_code_transfer::States::RESET_DONE;
        }
    } else if (state == imcu_code_transfer::States::TRANSFER_MULTI_SEGMENT_FILE) {
        int currentSegmentSize;
        int availableCharacters = currentCodeFile.available();
        if (availableCharacters != 0) {
            if (availableCharacters > CODE_TRANSFER_MAX_SEGMENT_SIZE) {
                currentSegmentSize = CODE_TRANSFER_MAX_SEGMENT_SIZE;
            } else {
                currentSegmentSize = availableCharacters;
            }
            uint8_t sliceBuffer[currentSegmentSize] = {0};

            currentCodeFile.read(&sliceBuffer[0], currentSegmentSize);
            String sliceString = "";
            for (int i = 0; i < currentSegmentSize; i++) {
                sliceString += char(sliceBuffer[i]);
            }

            // Serial.println("Send sensor Code");
            outboundMessageQueue.push(imcu_protocol_message_generator::getSensorCodeMessage(
                sliceString, currentFilenameForCodeTransfer));

            if (currentSegmentSize == availableCharacters &&
                currentFilenameForCodeTransfer == "config.json") {
                xSemaphoreGive(configHandlerTask.configFlashMutex);
            }
            state = imcu_code_transfer::States::WAIT_FOR_FILE_SEGMENT_TRANSFER_ACK;
        } else {
            state = imcu_code_transfer::States::INIT_FILE_TRANSFER;
            // file has been transmitted so create the .sent file
            File f =
                LittleFS.open(currentCodeFile.path() + String(SENT_FILE_SUF), FILE_WRITE, true);
            f.close();
        }
    } else if (state == imcu_code_transfer::States::WAIT_FOR_FILE_SEGMENT_TRANSFER_ACK) {
    } else if (state == imcu_code_transfer::States::WAIT_FOR_RESET_ACK) {
    } else if (state == imcu_code_transfer::States::WAIT_FOR_RESET) {
    } else if (state == imcu_code_transfer::States::RESET_DONE) {
        // Serial.println("Send start measurement");
        outboundMessageQueue.push(imcu_protocol_message_generator::getStartMeasurementMessage());

        state = imcu_code_transfer::States::NO_TRANSFER;  // or send once
        Serial.println("UART_TASK: code transfer to imcu is done");
    }
}