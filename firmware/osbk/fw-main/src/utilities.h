#ifndef DEFINITIONS_H
#define DEFINITIONS_H
#include <Arduino.h>
#include <Preferences.h>
#include "board_config/board_config.h"

#define ENABLE_NETWORK_TASK 1
#define ENABLE_BT_INIT_WATCHDOG 0
constexpr TickType_t BT_INIT_WATCHDOG_TIME_MS = 2000;

constexpr bool FORMAT_LITTLEFS_IF_FAILED = true;
constexpr const char *IMCU_CODE_FOLDER = "/imcu-code/";

constexpr unsigned int DATA_POINT_QUEUE_ITEM_SIZE = 256;

constexpr uint8_t MAX_SENSOR_PARAMETERS = 32;
extern Preferences preferences;

#endif