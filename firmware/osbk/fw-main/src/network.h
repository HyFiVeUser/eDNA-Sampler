#ifndef NETWORK
#define NETWORK
/*
 * Includes
 */
#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

#include "task-base/task-base.h"
#include "utilities.h"
#include "datanode_conn_state_machine.h"
#include "data_push_state_machine.h"

class NetworkTask : public TaskBase {
   private:
    static constexpr const char* TAG = "NetworkTask";
    static constexpr TickType_t NETWORK_TASK_INTERVAL_MS = 100;

    WiFiClientSecure* client;
    HTTPClient* http;

    SimpleQueue<char[DATA_POINT_QUEUE_ITEM_SIZE]> sensorDataToHTTPQueue;

    DatanodeConnStateMachine connSM;
    DataPushStateMachine pushSM;

    void refreshConnections();

    void run() override;

    const char* getTaskName() override {
        return "networkTask";
    }
    uint32_t getTaskStackSize() override {
        return 8192;
    }
    UBaseType_t getTaskPriority() override {
        return 2;
    }

   public:
    NetworkTask(SimpleQueue<char[DATA_POINT_QUEUE_ITEM_SIZE]>* sensorDataToHTTPQueue)
        : TaskBase(),
          client(new WiFiClientSecure()),
          http(new HTTPClient()),
          sensorDataToHTTPQueue(*sensorDataToHTTPQueue),
          connSM(http, client),
          pushSM(sensorDataToHTTPQueue, http, client) {}

    ~NetworkTask() {
        delete http;
        delete client;
    }
};

#endif