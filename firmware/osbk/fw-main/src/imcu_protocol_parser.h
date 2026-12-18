#ifndef IMCU_PROTOCOL_PARSER_H
#define IMCU_PROTOCOL_PARSER_H

#include <Arduino.h>


#define MAX_PAYLOAD_FIELDS 10

namespace imcu_protocol
{
    struct Message
{
    String commandField;
    String payloadFields[MAX_PAYLOAD_FIELDS];
    int payloadFieldCounter;

    String toPrintableString();
    String serialize();
    bool isEmpty();

    Message();
    Message(const String commandField, int payloadFieldCounter);
    Message(const String commandField, const String *payloadFieldsArgument, int payloadFieldCounter);
};


enum Fields
{
    COMMAND,
    PAYLOAD
};


int generateChecksum(String message);
int appendToChecksum(String message, int currentChecksum);
String escapeControlCharacters(String rawMessage);


} // namespace imcu_protocol




class ImcuProtocolParser
{
public:
    imcu_protocol::Message returnMessage;
    ImcuProtocolParser();
    int parseMessageChar(char newChar);

private:
    bool parseMessageEnd();
    void resetState();
    String fieldBuffer;
    int intermediateChecksum;
    bool nextCharIsEscaped;
    String commandField;
    String payloadFields[MAX_PAYLOAD_FIELDS];
    imcu_protocol::Fields currentField;
    int payloadFieldCounter;
};











#endif 