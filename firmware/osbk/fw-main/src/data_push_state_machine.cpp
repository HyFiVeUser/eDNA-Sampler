#include "data_push_state_machine.h"
#include "utilities.h"
#include "datanode_api.h"

void DataPushStateMachine::reset() {
    ESP_LOGD(TAG, "Resetting.");
    pushState = PushState::START_PUSHING;
}

void DataPushStateMachine::updateConfigValues(Configuration* conf) {
    ESP_LOGD(TAG, "Updating config values.");
    tokenFromConfig = conf->getItemToken();
    datanodeAddress = conf->getDatanodeAddress();
    params = conf->getParameters();

    // if we don't have a token in flash yet
    if (!preferences.isKey(TOKEN_FROM_FLASH_KEY)) {
        // use the token from the config and put it in flash
        preferences.putString(TOKEN_FROM_FLASH_KEY, tokenFromConfig);
        tokenFromFlash = tokenFromConfig;
    }
    // we have a new configuration so we should try to connect and authenticate at the datanode
    // again
    authFailed = false;
}

void DataPushStateMachine::updateClients(HTTPClient* http_, WiFiClientSecure* client_) {
    http = http_;
    client = client_;
}

bool DataPushStateMachine::executeStep() {
    bool ret = true;
    switch (pushState) {
        default:
        case PushState::START_PUSHING:
            ESP_LOGV(TAG, "Executing step StartPushing.");
            stateStartPushing();
            break;
        case PushState::PUSHING_LIVE_DATA:
            ESP_LOGV(TAG, "Executing step StartPushing.");
            ret = statePushingLiveData();
            break;
    }
    return ret;
}

void DataPushStateMachine::updateTokenFromDatanode(const String& respBody) {
    JsonDocument resp;
    deserializeJson(resp, respBody);
    if (resp["token"].is<String>()) {
        tokenFromFlash = resp["token"].as<String>();
        preferences.putString(TOKEN_FROM_FLASH_KEY, tokenFromFlash);
    } else {
        ESP_LOGE(TAG, "Didn't get new token from Datanode. Datanode-Response: %s",
                 resp.as<String>().c_str());
    }
}

bool DataPushStateMachine::sendDatapoint() {
    bool ret = true;
    ESP_LOGD(TAG, "Trying to push datapoint.");
    if (authFailed) {
        ESP_LOGD(TAG, "No valid token.");
        return ret;
    }
    if (WiFi.status() == WL_CONNECTED) {
        // if WiFi is connected, post the datapoint
        String msg;
        serializeJson(sensorDataJson, msg);
        ESP_LOGI(TAG, "Pushing datapoint: %s", msg.c_str());

        DatanodeApi dn(datanodeAddress, tokenFromFlash.c_str(), http, client);
        HttpResponse response = dn.postData(msg.c_str(), true);

        if (response.code == 403) {
            ESP_LOGD(TAG, "http post response (%d):%s", response.code, response.payload.c_str());
            // try other token from config
            ESP_LOGD(TAG, "Token from flash failed. Retrying with token from config.");
            dn.setToken(tokenFromConfig.c_str());
            response = dn.postData(msg.c_str(), true);
            if (response.code == 403) {
                // if authentication still fails we don't have a valid token
                ESP_LOGD(TAG, "Token from config also failed.");
                ESP_LOGE(TAG, "We have no valid token for uploading to the datanode.");
                authFailed = true;
                ret = true;
            } else if (response.code != 200) {
                ESP_LOGE(TAG, "Couldn't push datapoint. (%d)", response.code);
                ret = false;
            } else {
                ESP_LOGI(TAG, "Pushing Datapoint successfull.");
                updateTokenFromDatanode(response.payload);
                ret = true;
            }
        } else if (response.code != 200) {
            ESP_LOGE(TAG, "Couldn't push datapoint. (%d)", response.code);
            ret = false;
        } else {
            ESP_LOGI(TAG, "Pushing Datapoint successfull.");
            updateTokenFromDatanode(response.payload);
            ret = true;
        }
        ESP_LOGD(TAG, "http post response (%d):%s", response.code, response.payload.c_str());
    }
    return ret;
}

void DataPushStateMachine::stateStartPushing() {
    // For now we don't need this so we just proceed to PUSHING_LIVE_DATA
    // in the future we could check if we need to push data from the sd-card
    tokenFromFlash = preferences.getString(TOKEN_FROM_FLASH_KEY, "");
    pushState = PushState::PUSHING_LIVE_DATA;
}

bool DataPushStateMachine::statePushingLiveData() {
    char sensorDataJsonSerialized[DATA_POINT_QUEUE_ITEM_SIZE];
    if (sensorDataQueue->receive(&sensorDataJsonSerialized, 0)) {
        deserializeJson(sensorDataJson[0], sensorDataJsonSerialized, DATA_POINT_QUEUE_ITEM_SIZE);
        sensorDataJson[0]["paramUuid"] = "";
        for (int i = 0; i < params.size(); i++) {
            if (params[i].id.equals(sensorDataJson[0]["id"].as<String>())) {
                sensorDataJson[0]["paramUuid"] = params[i].uuid;
            }
        }
        sensorDataJson[0].remove("id");  // maybe add internal id to metadata at some point
        return sendDatapoint();
    }
    return true;
}