/*
 * Includes
 */

#include "timestamp_helper.h"

/*
 * Functions
 */

/**
 * check if a c-string contains a valid iso-timestamp
 *
 * @param timestamp c-string starting with a timestamp according to ISO 8601
 * @return true for a valid timestamp and false otherwise
 */
bool verifyTimestamp(const char* timestamp) {
    struct tm time_struct;
    // try to parse
    if (strptime(timestamp, "%Y-%m-%dT%H:%M:%S", &time_struct) != NULL) {
        // success
        return true;
    } else {
        // failure
        return false;
    }
}

/**
 * convert an iso-timestamp to unixtime including microseconds
 *
 * @param timestamp a String starting with a timestamp according to ISO 8601
 * @return a struct containing the unixtime and additional microseconds
 */
timeval convertIsoToUnixMicros(const String& timestamp) {
    // read the unix time in seconds and additional milliseconds to compare to timestamps in
    // existing files
    struct tm timeDatapointBd;
    char* formattedMillis = strptime(timestamp.c_str(), "%Y-%m-%dT%H:%M:%S", &timeDatapointBd);

    timeval unixTime;
    unixTime.tv_sec = mktime(&timeDatapointBd);

    // try to read additional milliseconds, otherwise set 0ms
    if (formattedMillis == NULL || sscanf(formattedMillis, ".%6ldZ", &(unixTime.tv_usec)) != 1) {
        unixTime.tv_usec = 0;
    }
    return unixTime;
}

/**
 * convert an iso-timestamp to unixtime including milliseconds
 *
 * @param timestamp a String starting with a timestamp according to ISO 8601
 * @return a struct containing the unixtime and additional milliseconds
 */
unixTimeAndMillis_t convertIsoToUnix(const String& timestamp) {
    // read the unix time in seconds and additional milliseconds to compare to timestamps in
    // existing files
    struct tm timeDatapointBd;
    char* formattedMillis = strptime(timestamp.c_str(), "%Y-%m-%dT%H:%M:%S", &timeDatapointBd);

    unixTimeAndMillis_t unixTime;
    unixTime.seconds = mktime(&timeDatapointBd);

    // try to read additional milliseconds, otherwise set 0ms
    if (formattedMillis == NULL ||
        sscanf(formattedMillis, ".%3huZ", &(unixTime.milliseconds)) != 1) {
        unixTime.milliseconds = 0;
    }
    return unixTime;
}

/**
 * convert unixtime to an iso-timestamp
 *
 * @param unixtime seconds since epoch
 * @return an ISO 8601 timestamp in UTC
 */
String convertUnixToIso(const time_t unixTime) {
    char buf[21];
    strftime(buf, 21, "%Y-%m-%dT%H:%M:%SZ", gmtime(&unixTime));
    return String(buf);
}

/**
 * convert unixtime to an iso-timestamp
 *
 * @param unixtime a struct containing the seconds since epoch and additional milliseconds
 * @return an ISO 8601 timestamp with additional milliseconds in UTC
 */
String convertUnixToIso(const unixTimeAndMillis_t& unixTime) {
    char buf[26];
    strftime(buf, 20, "%Y-%m-%dT%H:%M:%S", gmtime(&(unixTime.seconds)));
    int ret = snprintf(buf + 20, sizeof(buf), ".%03dZ", unixTime.milliseconds);
    if (ret < 0) {
        ESP_LOGE("timestamp_helper", "snprintf in convertUnixToIso returned %d", ret);
    }
    return String(buf);
}