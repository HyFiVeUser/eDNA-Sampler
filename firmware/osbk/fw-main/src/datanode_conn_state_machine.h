#ifndef DATANODE_CONN_STATE_MACHINE
#define DATANODE_CONN_STATE_MACHINE

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

#include "config-model/configuration.h"
#include "utilities.h"

class DatanodeConnStateMachine {
   public:
    enum class ConnState {
        NO_NETWORK,
        WIFI_CONNECTED,
        DATANODE_CONNECTED
    };

    DatanodeConnStateMachine(HTTPClient* http, WiFiClientSecure* client)
        : connState(ConnState::NO_NETWORK), http(http), client(client) {};

    void reset();

    void updateConfigValues(Configuration* conf);

    void updateClients(HTTPClient* http_, WiFiClientSecure* client_);

    bool executeStep();

    ConnState getState();

   private:
    static constexpr const char* TAG = "DatanodeConnStateMachine";
    ConnState connState;

    HTTPClient* http;
    WiFiClientSecure* client;

    String datanodeAddress;
    String ssid;
    String password;

    void connectToWiFi();
    void checkDatanodeConnection();

    void stateNoNetwork();
    void stateWifiConnected();
    void stateDatanodeConnected();
};

#endif