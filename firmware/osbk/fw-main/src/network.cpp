/*
 * Includes
 */
#include "network.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <WiFi.h>
#include <esp_tls.h>

#include "main.h"
#include "config_handler_task.h"
#include "datanode_api.h"

/*
 * Functions
 */
void NetworkTask::refreshConnections() {
    delete http;
    delete client;
    client = new WiFiClientSecure();
    http = new HTTPClient();
    connSM.updateClients(http, client);
    pushSM.updateClients(http, client);
}

void NetworkTask::run() {
    EventGroupHandle_t configChange = configHandlerTask.getConfigChangeEventGroup();

    while (true) {
        // check if we got a signal to pause or resume
        TaskSignal signal = receiveSignal();
        if (signal == TaskSignal::SIGNAL_HIBERNATE ||
            signal == TaskSignal::SIGNAL_HIBERNATE_IMMEDIATELY) {
            stateTaskShutdown.set(TaskShutdownState::SHUTDOWN);
            continue;
        } else if (signal == TaskSignal::SIGNAL_RESUME) {
            // take the shutdown semaphore if we should resume
            stateTaskShutdown.set(TaskShutdownState::RUNNING);
        } else if (stateTaskShutdown.get() == TaskShutdownState::SHUTDOWN) {
            // if we are already paused do nothing
            // otherwise execute normally
            vTaskDelay(1000 / portTICK_PERIOD_MS);
            continue;
        }

        // check for new config
        if ((xEventGroupGetBits(configChange) & NETWORK_TASK_CONFIG_EVENT)) {
            // if new config copy the datanodeAddress, ssid and password
            ESP_LOGD(TAG, "New Configuration received, resetting state-machines.");
            Configuration* conf = configHandlerTask.getConfig();
            connSM.updateConfigValues(conf);
            pushSM.updateConfigValues(conf);

            // clear the event
            xEventGroupClearBits(configChange, NETWORK_TASK_CONFIG_EVENT);

            // and reconnect Wifi and datanode with new config
            connSM.reset();
            pushSM.reset();

            // but we also have to refresh connections for a clean state of mbedtls
            refreshConnections();
        }

        bool tookTransition = connSM.executeStep();
        switch (connSM.getState()) {
            default:
            case DatanodeConnStateMachine::ConnState::NO_NETWORK:
            case DatanodeConnStateMachine::ConnState::WIFI_CONNECTED:
                if (tookTransition) {
                    // if the connection statemachine changed states we wan't to proceed as fast as
                    // possible to establish a connection
                    vTaskDelay(0);
                } else {
                    // otherwise we can retry in a bit
                    vTaskDelay(100 / portTICK_PERIOD_MS);
                }
                break;

            case DatanodeConnStateMachine::ConnState::DATANODE_CONNECTED:
                if (!pushSM.executeStep()) {
                    // push statemachine had problems reaching the datanode so we try to reconnect
                    ESP_LOGD(
                        TAG,
                        "push-statemachine had problems connecting to the datanode. Resetting.");
                    connSM.reset();
                    pushSM.reset();
                    refreshConnections();
                    vTaskDelay(0);
                } else {
                    // we wait for the next datapoint
                    char buf[DATA_POINT_QUEUE_ITEM_SIZE];
                    sensorDataToHTTPQueue.peek(&buf, NETWORK_TASK_INTERVAL_MS);
                }
                break;
        }
    }
}