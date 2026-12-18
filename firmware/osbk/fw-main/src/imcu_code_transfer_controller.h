#ifndef IMCU_CODE_TRANSFER_CONTROLLER_H
#define IMCU_CODE_TRANSFER_CONTROLLER_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <FS.h>
#include <queue>
#include <vector>

#include "imcu_protocol_parser.h"

#define CODE_TRANSFER_MAX_SEGMENT_SIZE 400

namespace imcu_code_transfer {

enum States {
    NO_TRANSFER,
    PENDING_TRANSFER,
    INIT_CONFIG_TRANSFER,
    INIT_FILE_TRANSFER,
    TRANSFER_MULTI_SEGMENT_FILE,
    WAIT_FOR_FILE_SEGMENT_TRANSFER_ACK,
    WAIT_FOR_RESET,
    WAIT_FOR_RESET_ACK,
    RESET_DONE
};

}  // namespace imcu_code_transfer

class ImcuCodeTransferController {
   public:
    ImcuCodeTransferController();
    imcu_code_transfer::States state;

    void markPendingTransfer();
    void startCodeTransfer();
    void handleNewMessage(imcu_protocol::Message message);
    imcu_protocol::Message getNextMessageToSend();

   private:
    std::vector<String> filenamesForCodeTransfer;
    String currentFilenameForCodeTransfer;
    int codeTransferFilenameCounter = 0;
    File currentCodeFile;
    bool imcuRestartRequired = false;
    bool newFiles = false;
    std::queue<imcu_protocol::Message> outboundMessageQueue;

    void updateTransferState();
};

#endif