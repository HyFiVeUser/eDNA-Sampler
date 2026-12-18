#ifndef BLE_COLLECTED_DATA_SERVICE_H
#define BLE_COLLECTED_DATA_SERVICE_H

#include <Arduino.h>
#include <NimBLEDevice.h>

#include "ble_abstract_service.h"
#include "ble_transport.h"
#include "sd_card_handler_task.h"

#define BLE_COLLECTED_DATA_SERVICE_UUID "00020000" BLE_BASE_UUID
#define BLE_CDS_DATA_SD_CARD_CHR_UUID "00020100" BLE_BASE_UUID

enum class req_type : uint8_t {
    MGC = 0,  // Measurements get count
    MNC,      // Measurements new count
    MGR,      // Measurements get range
    MNR       // Measurements new range
};

class PendingRequest {
   public:
    void markPending(req_type cmd);
    void clearPending();
    bool pollWatchdog();
    bool hasPending() const;
    req_type getCmd();

   private:
    static constexpr uint32_t TIMEOUT_MS = 2000;

    bool pending = false;
    req_type cmd = req_type::MGC;
    uint32_t deadline_ms = 0;
};

class CollectedData_Callbacks : public NimBLECharacteristicCallbacks {
    Transfer_Packet_Receiver sdCard_request_receiver;
    static constexpr const char* TAG = "CollectedData_Callbacks";
    uint16_t current_connection_mtu = DEFAULT_ATT_MTU;
    uint16_t* last_connection_mtu = nullptr;

    SimpleRequestSender<measurement_count_request_t, measurement_count_response_t> countRequest;
    SimpleQueue<measurement_count_response_t>* countResponseQueue;
    SimpleRequestSender<measurements_request_t, measurements_response_t> measurementsRequest;
    SimpleQueue<measurements_response_t>* measurementsResponseQueue;

    bool lastCountRequestOnlyNew = false;
    PendingRequest* pending;

    // @TODO move to something like time-helpers.h
    /**
     * Check that a string is a valid datarange. A dash between two numbers.
     *
     * @param range the string to check
     * @return true if valid, false otherwise
     */
    static bool checkDatarange(const String& range);

    // @TODO move to something like time-helpers.h
    enum duration_units {
        YEARS,
        MONTHS,
        WEEKS,
        DAYS,
        HOURS,
        MINUTES,
        SECONDS
    };

    // @TODO move to something like time-helpers.h
    /**
     * Parses an ISO-8601 time-duration into a time_t array.
     *
     * @param durationString the string to parse
     * @param durationArray array of length 7 is fileed with the numbers for each unit
     * @return 0 on success, 1 if format is wrong
     */
    static int parseDuration(const String& durationString, time_t* durationArray);

    // @TODO move to something like time-helpers.h
    /**
     * Parses a ISO-8601 timerange to the corresponding start- and end-time in unix-seconds.
     *
     * @param timerange the timerange string to parse
     * @param startEndArray array of length 2 for the start- (idx 0) and end-time (idx 1)
     * @return 0: success, 1: no slash for the duration, 2: need at least one absolute time, 3:
     * invalid period format
     */
    static int getTimeRange(const String& timerange, time_t* startEndArray);

    String getFieldStripped(const String& msg, int start, int stop);

    void sendResponse(const String& resp, NimBLECharacteristic* chr);

    void parseMessage(const String& msg, NimBLECharacteristic* chr);

    void onWrite(NimBLECharacteristic* pCharacteristic, NimBLEConnInfo& connInfo) override;

   public:
    CollectedData_Callbacks(const SimpleRequestSender<measurement_count_request_t,
                                                      measurement_count_response_t>& countRequest,
                            SimpleQueue<measurement_count_response_t>* countResponseQueue,
                            const SimpleRequestSender<measurements_request_t,
                                                      measurements_response_t>& measurementsRequest,
                            SimpleQueue<measurements_response_t>* measurementsResponseQueue,
                            uint16_t* lastConnectionMtu, PendingRequest* pending)
        : countRequest(countRequest),
          countResponseQueue(countResponseQueue),
          measurementsRequest(measurementsRequest),
          measurementsResponseQueue(measurementsResponseQueue),
          last_connection_mtu(lastConnectionMtu),
          pending(pending) {}
};

/**
 * Class implementing the BLE-Service for transmitting collected data.
 */
class BleCollectedDataService : public BleAbstractService {
   private:
    static constexpr const char* TAG = "BleCollectedDataService";
    CollectedData_Callbacks sd_card_chr_cb;

    PendingRequest pending;

    // WORKAROUND: until we do mark as sent correctly indicated by the app
    uint64_t lastCountResponse = UINT64_MAX;

    // only for workaround
    SimpleQueueSender<mark_sent_request_t> markSentRequestSender;
    uint16_t last_connection_mtu = DEFAULT_ATT_MTU;

    void addCharacteristic(NimBLECharacteristic** chr, const char* uuid, uint32_t props);
    void setupCharacteristics();

   public:
    BleCollectedDataService(const SimpleRequestSender<measurement_count_request_t,
                                                      measurement_count_response_t>& countRequest,
                            SimpleQueue<measurement_count_response_t>* countResponseQueue,
                            const SimpleRequestSender<measurements_request_t,
                                                      measurements_response_t>& measurementsRequest,
                            SimpleQueue<measurements_response_t>* measurementsResponseQueue,
                            const SimpleQueueSender<mark_sent_request_t>& markSentRequestSender)
        : sd_card_chr_cb(countRequest, countResponseQueue, measurementsRequest,
                         measurementsResponseQueue, &last_connection_mtu, &pending),
          markSentRequestSender(markSentRequestSender) {}
    void begin(NimBLEServer* bleServer) {
        BleAbstractService::begin(bleServer, NimBLEUUID(BLE_COLLECTED_DATA_SERVICE_UUID));
    }

    void respondCount(measurement_count_response_t resp);

    void respondMeasurements(measurements_response_t resp);

    void pollPending();

    NimBLECharacteristic* sdCard_chr;
};
#endif
