#ifndef DATA_PUSH_STATE_MACHINE_H
#define DATA_PUSH_STATE_MACHINE_H

#include <HTTPClient.h>
#include <WiFiClientSecure.h>

#include "config-model/configuration.h"
#include "communication/queues.h"
#include "utilities.h"

class DataPushStateMachine {
   public:
    enum class PushState {
        START_PUSHING,
        PUSHING_LIVE_DATA
    };

    DataPushStateMachine(SimpleQueue<char[DATA_POINT_QUEUE_ITEM_SIZE]>* sensorDataQueue,
                         HTTPClient* http, WiFiClientSecure* client)
        : pushState(PushState::START_PUSHING),
          sensorDataQueue(sensorDataQueue),
          http(http),
          client(client) {}

    void reset();

    void updateConfigValues(Configuration* conf);

    void updateClients(HTTPClient* http_, WiFiClientSecure* client_);

    bool executeStep();

   private:
    static constexpr const char* TOKEN_FROM_FLASH_KEY = "datanodeToken";
    static constexpr const char* TAG = "DataPushStateMachine";
    PushState pushState;

    SimpleQueue<char[DATA_POINT_QUEUE_ITEM_SIZE]>* sensorDataQueue;

    HTTPClient* http;
    WiFiClientSecure* client;

    JsonDocument sensorDataJson;
    String datanodeAddress = "";
    String tokenFromConfig = "";
    String tokenFromFlash = "";
    std::vector<SensorParameter> params = std::vector<SensorParameter>();
    bool authFailed = false;
    bool firstConfig = true;

    void updateTokenFromDatanode(const String& respBody);
    bool sendDatapoint();

    void stateStartPushing();
    bool statePushingLiveData();
};

#endif