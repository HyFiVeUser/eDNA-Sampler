#ifndef SD_MEASUREMENT_TYPES
#define SD_MEASUREMENT_TYPES

#include "Arduino.h"

/**
 * Response codes
 */
enum class storage_response_status : uint8_t {
    OK = 0,
    SD_UNREACHABLE,
};

/**
 * For requesting measurements in the measurementRequestQueue.
 */
typedef struct measurements_request_s {
    /** wether only new or all measurements are requested */
    bool includeOld;
    /** index of the first measurement inside the timerange to transmit */
    uint64_t startIndex;
    /** index of the last measurement to transmit (inclusive) */
    uint64_t endIndex;
    /** task-handle of the requesting task */
    TaskHandle_t caller;
} measurements_request_t;

/**
 * The response to a measurements_request_t.
 */
typedef struct measurements_response_s {
    /** wether request was to include only new or all measurements */
    bool includeOld;
    /** pointer to a string containing the requested measurements */
    char* measurements;
    /** the index (in the requested timerange) of the first measurement in this response */
    uint64_t startIndex;
    /** the index (in the requested timerange) of the last measurement in this response */
    uint64_t endIndex;
    /** the total number of measurements that fit the request */
    uint64_t allCount;
    /** response code */
    storage_response_status status;
} measurements_response_t;

/**
 * For requesting the number of measurements
 * masurementCountRequestsQueue.
 */
typedef struct measurement_count_request_s {
    /** wether all or only new data is requested */
    bool includeOld;
} measurement_count_request_t;

/**
 * Response to a measurement_count_request_t.
 */
typedef struct measurement_count_response_s {
    /** wether request was to include only new or all measurements */
    bool includeOld;
    /** the number of measurements fitting the request. */
    uint64_t count;
    /** response code */
    storage_response_status status;
} measurement_count_response_t;

/**
 * For requesting to mark measurements until the given time as old.
 */
typedef struct mark_sent_request_s {
    /** unix-time to indicate the end of the requested timerange */
    time_t endTime;
} mark_sent_request_t;

#endif
