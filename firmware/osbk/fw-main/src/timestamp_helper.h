#ifndef TIMESTAMP_HELPER
#define TIMESTAMP_HELPER
/*
 * Includes
 */

#include "utilities.h"
#include <Arduino.h>

/*
 * Structs
 */

/**
 * for combining unixtime and milliseconds
 */
typedef struct unixTimeAndMillis_s {
    /** the seconds since epoch */
    time_t seconds;
    /** additional milliseconds */
    uint16_t milliseconds;
} unixTimeAndMillis_t;

/*
 * Functions
 */
bool verifyTimestamp(const char* timestamp);
timeval convertIsoToUnixMicros(const String& timestamp);
unixTimeAndMillis_t convertIsoToUnix(const String& timestamp);
String convertUnixToIso(time_t unixTime);
String convertUnixToIso(unixTimeAndMillis_t& unixTime);

#endif