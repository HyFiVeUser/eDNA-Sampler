#include "datanode_conn_state_machine.h"
#include "datanode_api.h"

void DatanodeConnStateMachine::reset() {
    ESP_LOGD(TAG, "Resetting.");
    connState = ConnState::NO_NETWORK;
}

void DatanodeConnStateMachine::updateConfigValues(Configuration* conf) {
    ESP_LOGD(TAG, "Updating config values.");
    datanodeAddress = conf->getDatanodeAddress();
    ssid = conf->getWifiSsid();
    password = conf->getWifiPassword();
    WiFi.disconnect();
}

void DatanodeConnStateMachine::updateClients(HTTPClient* http_, WiFiClientSecure* client_) {
    http = http_;
    client = client_;
}

bool DatanodeConnStateMachine::executeStep() {
    ConnState prevState = connState;
    switch (connState) {
        default:
        case ConnState::NO_NETWORK:
            // ESP_LOGV(TAG, "executing step NoNetwork.");
            stateNoNetwork();
            break;

        case ConnState::WIFI_CONNECTED:
            ESP_LOGV(TAG, "executing step WiFiConnected.");
            stateWifiConnected();
            break;

        case ConnState::DATANODE_CONNECTED:
            ESP_LOGV(TAG, "executing step DatanodeConnected.");
            stateDatanodeConnected();
            break;
    }
    return prevState != connState;
}

DatanodeConnStateMachine::ConnState DatanodeConnStateMachine::getState() {
    return connState;
}

void DatanodeConnStateMachine::connectToWiFi() {
    if (ssid == "") {
        return;
    }
    if (WiFi.isConnected()) {
        WiFi.disconnect();
    }
    WiFi.begin(ssid, password);
    ESP_LOGI(TAG, "Connecting to WiFi: %s", ssid.c_str());

    int timeout = 10;
    while (WiFi.status() != WL_CONNECTED && timeout > 0) {
        vTaskDelay(500 / portTICK_PERIOD_MS);
        timeout--;
    }
    if (WiFi.isConnected()) {
        ESP_LOGI(TAG, "Connected to WiFi network with IP Address: %s",
                 WiFi.localIP().toString().c_str());
        connState = ConnState::WIFI_CONNECTED;
    }
}

void DatanodeConnStateMachine::checkDatanodeConnection() {
    String url;

    // check if WiFi is connected and there is an address for the datanode configured
    if (datanodeAddress == "") {
        ESP_LOGV(TAG, "Couldnt connect to datanode.\nThere is no valid address configured.\n");
        return;
    }
    if (WiFi.status() != WL_CONNECTED) {
        ESP_LOGW(TAG, "Couldn't connect to datanode.\nThere is no WiFi Connection.\n");
        connState = ConnState::NO_NETWORK;
        return;
    }

    // Check if we can reach the datanode
    DatanodeApi dn(datanodeAddress, "", http, client);
    HttpResponse response = dn.getVersion();
    if (response.code != 200) {
        ESP_LOGW(TAG,
                 "Couldn't reach datanode under the configured address in the current network.");
        ESP_LOGW(TAG, "%d: %s", response.code, response.payload.c_str());
    } else {
        ESP_LOGI(TAG, "We reached the datanode. Response:%s", response.payload.c_str());
        connState = ConnState::DATANODE_CONNECTED;
    }
}

void DatanodeConnStateMachine::stateNoNetwork() {
    // if already connected proceed to next state
    if (WiFi.status() == WL_CONNECTED) {
        connState = ConnState::WIFI_CONNECTED;
        return;
    }

    // otherwise try to connect to network
    connectToWiFi();
}

void DatanodeConnStateMachine::stateWifiConnected() {
    // try to reach the datanode
    checkDatanodeConnection();
}

void DatanodeConnStateMachine::stateDatanodeConnected() {
    // do nothing
    return;
}