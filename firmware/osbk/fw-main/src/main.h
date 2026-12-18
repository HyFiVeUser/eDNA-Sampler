#ifndef MAIN
#define MAIN

#include "bluetooth_task.h"
#include "config_handler_task.h"
#include "interface_mcu_uart_task.h"
#include "network.h"
#include "i2c_task.h"
#include "sd_card_handler_task.h"

extern BluetoothTask bluetoothTask;
extern ConfigHandlerTask configHandlerTask;
extern InterfaceMcuUartTask interfaceMcuUartTask;
extern NetworkTask networkTask;
extern I2cTask i2cTask;
extern SdCardHandlerTask sdCardHandlerTask;

#endif