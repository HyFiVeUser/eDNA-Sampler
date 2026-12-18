#include "imcu_protocol_parser.h"

// generate the 8bit additive checksum
int imcu_protocol::generateChecksum(String message) {
    int sum = 0;
    for (auto messageCharacter : message) {
        sum += messageCharacter;
    }
    return (sum % 256);
}

int imcu_protocol::appendToChecksum(String message, int currentChecksum) {
    return (currentChecksum + imcu_protocol::generateChecksum(message)) % 256;
}

// escape controcl characters before that can be sent.
String imcu_protocol::escapeControlCharacters(String rawMessage) {
    String message = "";
    for (auto messageCharacter : rawMessage) {
        if (messageCharacter == '\n' || messageCharacter == '|' || messageCharacter == '~') {
            message += "~";
        }
        message += messageCharacter;
    }
    return message;
}

ImcuProtocolParser::ImcuProtocolParser()
    : fieldBuffer(""),
      intermediateChecksum(0),
      nextCharIsEscaped(false),
      commandField(""),
      currentField(imcu_protocol::COMMAND),
      payloadFieldCounter(0) {
    for (int i = 0; i < MAX_PAYLOAD_FIELDS; ++i) {
        payloadFields[i] = "";
    }
}

bool ImcuProtocolParser::parseMessageEnd() {
    if (currentField != imcu_protocol::PAYLOAD) {
        // message ended too early to include a payload field. disregarded.
        return false;
    }
    if (fieldBuffer != String(intermediateChecksum)) {
        // wrong checksum
        return false;
    }
    // message is fine
    return true;
}

void ImcuProtocolParser::resetState() {
    currentField = imcu_protocol::COMMAND;
    payloadFieldCounter = 0;
    for (String &payloadField : payloadFields) {
        payloadField = "";
    }
    intermediateChecksum = 0;
    fieldBuffer = "";
    commandField = "";
}

/*
returncodes:
0: character recorded, nothing happend
1: success, received a message with corrent checksum
2: bad message, possibly corrupt
*/
int ImcuProtocolParser::parseMessageChar(char newChar) {
    // Serial.print(newChar);
    if (nextCharIsEscaped) {
        fieldBuffer += newChar;
        nextCharIsEscaped = false;
        return 0;
    }
    if (newChar == '~') {
        nextCharIsEscaped = true;
        return 0;
    }
    if (newChar == '\n') {
        // message empty - this happens between every message as the message deliminator is appended
        // to the start and the end of the message
        if (currentField == imcu_protocol::COMMAND && fieldBuffer == "") {
            resetState();  // not necessarily needed, but ensures that no state can persist into the
                           // next message
            return 0;
        }
        if (parseMessageEnd()) {
            returnMessage =
                imcu_protocol::Message(commandField, payloadFields, payloadFieldCounter);
            resetState();
            return 1;
        } else {
            resetState();
            return 2;
        }
    }
    if (newChar == '|') {
        switch (currentField) {
            case imcu_protocol::COMMAND:
                commandField = fieldBuffer;
                currentField = imcu_protocol::PAYLOAD;
                break;
            case imcu_protocol::PAYLOAD:
                if (payloadFieldCounter >= MAX_PAYLOAD_FIELDS) {
                    log_e(
                        "Message contains more than the specified MAX_PAYLOAD_FIELDS. All "
                        "remaining fields will be omitted.");
                    break;
                }
                payloadFields[payloadFieldCounter++] = fieldBuffer;
                break;
        }
        intermediateChecksum =
            imcu_protocol::appendToChecksum((fieldBuffer + "|"), intermediateChecksum);
        fieldBuffer = "";
        return 0;
    }
    fieldBuffer += newChar;
    return 0;
}

imcu_protocol::Message::Message() : commandField(""), payloadFieldCounter(0) {
    for (int i = 0; i < MAX_PAYLOAD_FIELDS; ++i) {
        payloadFields[i] = "";
    }
}

imcu_protocol::Message::Message(const String commandField, int payloadFieldCounter)
    : commandField(commandField), payloadFieldCounter(payloadFieldCounter) {};

imcu_protocol::Message::Message(const String commandField, const String *payloadFieldsArgument,
                                int payloadFieldCounter)
    : commandField(commandField), payloadFieldCounter(payloadFieldCounter) {
    for (int i = 0; i < payloadFieldCounter && i < MAX_PAYLOAD_FIELDS; ++i) {
        payloadFields[i] = payloadFieldsArgument[i];
    }
    for (int i = payloadFieldCounter; i < MAX_PAYLOAD_FIELDS; ++i) {
        payloadFields[i] = "";
    }
}

String imcu_protocol::Message::toPrintableString() {
    String returnString = "";
    returnString += "Command: " + (String)commandField;
    for (int i = 0; i < payloadFieldCounter; ++i) {
        returnString += "payload" + (String)i + ": " + (String)payloadFields[i];
    }
    return returnString;
}

String imcu_protocol::Message::serialize() {
    String returnString = "";
    returnString += escapeControlCharacters((String)commandField);
    for (int i = 0; i < payloadFieldCounter; ++i) {
        returnString += "|" + escapeControlCharacters((String)payloadFields[i]);
    }
    if (payloadFieldCounter == 0) {
        returnString += "|";
    }
    returnString += "|";
    returnString += imcu_protocol::generateChecksum(returnString);
    returnString = "\n" + returnString + "\n";
    return returnString;
}

bool imcu_protocol::Message::isEmpty() {
    return (commandField == "" && payloadFieldCounter == 0);
}