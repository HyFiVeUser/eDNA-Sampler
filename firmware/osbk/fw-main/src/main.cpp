/*
 * Includes
 */
#include "main.h"

#include <Preferences.h>
#include <esp_freertos_hooks.h>

#include "version.h"
#include "utilities.h"

/*
 * Macros
 */
#define PRINT_FREERTOS_STATISTICS 0
#define PRINT_CUSTOM_STATISTICS 0

/*
 * Constants
 */
constexpr TickType_t STATISTICS_INTERVAL_MS = 10000;

constexpr uint32_t MEASUREMENT_QUEUE_SIZE = 10;

/*
 * Variables
 */

#if PRINT_FREERTOS_STATISTICS
char statisticsBuf[40 * 50];
#endif

Preferences preferences;

// all mailboxes

SimpleMailbox<bool> developmentModeChangeMailbox;
SimpleMailboxSender<bool> developmentModeChangeMailboxSender(&developmentModeChangeMailbox);

// all queues:
SimpleQueue<char[DATA_POINT_QUEUE_ITEM_SIZE]> bluetoothMeasurementQueue(MEASUREMENT_QUEUE_SIZE,
                                                                        true);

#if ENABLE_NETWORK_TASK
SimpleQueue<char[DATA_POINT_QUEUE_ITEM_SIZE]> sensorDataToHTTPQueue(MEASUREMENT_QUEUE_SIZE, true);
#endif

SimpleQueue<char[DATA_POINT_QUEUE_ITEM_SIZE]> sdMeasurementQueue(MEASUREMENT_QUEUE_SIZE, true);
DynamicMailbox<JsonDocument> newGlobalConfigQueue;

SimpleRequestQueue<measurements_request_t, measurements_response_t> measurementRequestsQueue(2);
SimpleRequestQueue<measurement_count_request_t, measurement_count_response_t>
    measurementCountRequestsQueue(2);
SimpleQueue<mark_sent_request_t> markSentRequestsQueue(2);

// task objects
InterfaceMcuUartTask interfaceMcuUartTask{
    SimpleQueueSender<char[DATA_POINT_QUEUE_ITEM_SIZE]>(&bluetoothMeasurementQueue),
    SimpleQueueSender<char[DATA_POINT_QUEUE_ITEM_SIZE]>(&sensorDataToHTTPQueue),
    SimpleQueueSender<char[DATA_POINT_QUEUE_ITEM_SIZE]>(&sdMeasurementQueue)};

ConfigHandlerTask configHandlerTask{&newGlobalConfigQueue};

BluetoothTask bluetoothTask{
    &bluetoothMeasurementQueue, DynamicMailboxSender<JsonDocument>(&newGlobalConfigQueue),
    SimpleRequestSender<measurements_request_t, measurements_response_t>(&measurementRequestsQueue),
    SimpleRequestSender<measurement_count_request_t, measurement_count_response_t>(
        &measurementCountRequestsQueue),
    SimpleQueueSender<mark_sent_request_t>(&markSentRequestsQueue)};

SdCardHandlerTask sdCardHandlerTask{&sdMeasurementQueue, &measurementCountRequestsQueue,
                                    &measurementRequestsQueue, &markSentRequestsQueue,
                                    DynamicMailboxSender<JsonDocument>(&newGlobalConfigQueue)};

I2cTask i2cTask{&developmentModeChangeMailbox};

NetworkTask networkTask{&sensorDataToHTTPQueue};

/**
 * Callback for printing the firmware version when user inputs "v", "ver" or "version".
 */

void processSerialCommand(const String& input) {
    String cmd = input;
    cmd.trim(); // Remove extra whitespace

    if (cmd.equalsIgnoreCase("v") ||
        cmd.equalsIgnoreCase("ver") ||
        cmd.equalsIgnoreCase("version")) {
        
        Serial.printf("%s %s\n", FIRMWARE_NAME, FIRMWARE_VERSION);
        Serial.printf("Variant: %s | Version Minor: %d | Version Fix: %d | Batch: %d\n",
                      BoardConfig::instance().getVariant().c_str(),
                      BoardConfig::instance().getVersionMinor(),
                      BoardConfig::instance().getVersionFix(),
                      BoardConfig::instance().getBatch());
    } else if (cmd.equalsIgnoreCase("dev_mode on")) {
        developmentModeChangeMailboxSender.send(true);
    } else if (cmd.equalsIgnoreCase("dev_mode off")) {
        developmentModeChangeMailboxSender.send(false);
    } else {
        Serial.printf("Unknown command: %s\n", cmd.c_str());
    }
}

String inputBuffer = "";
void serialInputCallback() {
    while (Serial.available() > 0) {
        char c = Serial.read();

        // Handle line endings (both \r\n and \n)
        if (c == '\n' || c == '\r') {
            if (inputBuffer.length() > 0) {
                // Process complete message
                processSerialCommand(inputBuffer);
                inputBuffer = ""; // Clear buffer for next message
            }
        } else {
            // Accumulate character
            inputBuffer += c;
        }
    }
}

/**
 * Overload for the usb cdc event handler
 */
void serialOnEventCallback(void* event_handler_arg, esp_event_base_t event_base, int32_t event_id,
                           void* event_data) {
    serialInputCallback();
}



#if PRINT_CUSTOM_STATISTICS
TickType_t idleTicksCpu0 = 0;
TickType_t idleTicksCpu1 = 0;

TickType_t lastTicks = 0;

// tick hooks to measure idle time on both cpus
// TODO how accurate is this?
void IRAM_ATTR countIdleTicksCpu0() {
    if (xTaskGetCurrentTaskHandleForCPU(0) == xTaskGetIdleTaskHandleForCPU(0)) {
        idleTicksCpu0++;
    }
}

void IRAM_ATTR countIdleTicksCpu1() {
    if (xTaskGetCurrentTaskHandleForCPU(1) == xTaskGetIdleTaskHandleForCPU(1)) {
        idleTicksCpu1++;
    }
}
#endif

// print FreeRTOS information for visualization
void printTaskInformation(TaskHandle_t task) {
    Serial.print(pcTaskGetName(task));
    Serial.print("\t| ");
    Serial.print(uxTaskPriorityGet(task));
    Serial.print("\t\t| ");
    Serial.print(eTaskGetState(task));
    Serial.print("\t\t| ");
    Serial.println(uxTaskGetStackHighWaterMark(task));
}

/*
 * Entry point
 */
// @TODO: either this workaround or put testable stuff ini lib folder
#ifndef PIO_UNIT_TESTING
// setup() is run once at boot as normal Arduino
void setup() {
    // Initialize UART-connection
    Serial.begin(115200);

    // on esp32s3 the cdc-serial class has no onReceive
#ifdef CONFIG_IDF_TARGET_ESP32S3
    Serial.onEvent(ARDUINO_HW_CDC_RX_EVENT, serialOnEventCallback);
#endif
#ifdef CONFIG_IDF_TARGET_ESP32
    Serial.onReceive(serialInputCallback);
#endif

    // Initialize board_id singleton
    BoardConfig::instance().init();
    ESP_LOGI("Board_id", "Variant: %s | Version Minor: %d | Version Fix: %d | Batch: %d",
             BoardConfig::instance().getVariant().c_str(),
             BoardConfig::instance().getVersionMinor(), BoardConfig::instance().getVersionFix(),
             BoardConfig::instance().getBatch());
    ESP_LOGI("board_id", "has_sd_card %d",
             BoardConfig::instance().getParameters().pin_reset_imcu.value);

    // turn on power-led
    TinyOpt<int> pinPowerLed = BoardConfig::instance().getParameters().pin_power_led;
    if (pinPowerLed.is_set) {
        pinMode(pinPowerLed.value, OUTPUT);
        digitalWrite(pinPowerLed.value, HIGH);
    }

    Serial2.begin(115200, SERIAL_8N1, BoardConfig::instance().getParameters().pin_imcu_bus_rx.value,
                  BoardConfig::instance().getParameters().pin_imcu_bus_tx.value);
    if (BoardConfig::instance().getParameters().imcu_uart_rs485) {
        Serial2.setPins(-1, -1, -1,
                        BoardConfig::instance()
                            .getParameters()
                            .pin_imcu_bus_de.value);  // set Pin for RS485 DE_RE
        Serial2.setHwFlowCtrlMode(UART_HW_FLOWCTRL_DISABLE, 0);
        Serial2.setMode(UART_MODE_RS485_HALF_DUPLEX);
    }

    preferences.begin("osbk", false);

    // setup littlefs
    if (!LittleFS.begin(FORMAT_LITTLEFS_IF_FAILED)) {
        Serial.println("LittleFS Mount Failed");
    } else {
        // create the folder for imcu python files
        File codeFolder = LittleFS.open(IMCU_CODE_FOLDER);
        if (!codeFolder || !codeFolder.isDirectory()) {
            LittleFS.mkdir("/imcu-code");
        }
        codeFolder.close();
    }

    // start Tasks
    bluetoothTask.startThread();

    configHandlerTask.startThread();

    interfaceMcuUartTask.startThread();

#if ENABLE_NETWORK_TASK
    networkTask.startThread();
#endif

    i2cTask.startThread();

    sdCardHandlerTask.startThread();

#if PRINT_CUSTOM_STATISTICS
    // create tick hooks to measure idle time
    esp_register_freertos_tick_hook_for_cpu(countIdleTicksCpu0, 0);
    esp_register_freertos_tick_hook_for_cpu(countIdleTicksCpu1, 1);
#endif

    Serial.println("Tasks created.");
    Serial.println();

    while (true) {
#if PRINT_CUSTOM_STATISTICS
        // vTaskGetRunTimeStats() could get timing statistics but must be enabled in the FreeRTOS
        // configuration which is only configurable through the esp idf toolchain/framework
        TickType_t idle0 = idleTicksCpu0;
        TickType_t idle1 = idleTicksCpu1;
        TickType_t totalTicks = xTaskGetTickCount();
        // reset for next interval
        idleTicksCpu0 = 0;
        idleTicksCpu1 = 0;

        // uint32_t freeHeap = ESP.getFreeHeap();
        // uint32_t totalHeap = ESP.getHeapSize();
        // uint32_t minFreeHeap = ESP.getMinFreeHeap();

        Serial.println("\nTask overview:");
        Serial.print("Number of Tasks: ");
        Serial.println(uxTaskGetNumberOfTasks());

        // Serial.print("Free/total heap memory: ");
        // Serial.print(freeHeap);
        // Serial.print("/");
        // Serial.print(totalHeap);
        // Serial.print(" (");
        // Serial.print(100.0f * (float) freeHeap / (float) totalHeap);
        // Serial.print("%), Worst case [low watermark]: ");
        // Serial.print(minFreeHeap);
        // Serial.print("/");
        // Serial.print(totalHeap);
        // Serial.print(" (");
        // Serial.print(100.0f * (float) minFreeHeap / (float) totalHeap);
        // Serial.println("%)");

        // Serial.println("Free Data Heap: " + String(xPortGetFreeHeapSize()) +
        //    "[low watermark: " + String(xPortGetMinimumEverFreeHeapSize()) + "]");

        // Serial.println("\nDefault Capability (internal+spi):");
        // heap_caps_print_heap_info(MALLOC_CAP_DEFAULT);
        Serial.println("\nInternal RAM:");
        heap_caps_print_heap_info(MALLOC_CAP_INTERNAL);
        Serial.println("\nSPI-RAM:");
        heap_caps_print_heap_info(MALLOC_CAP_SPIRAM);

        Serial.printf("CPU0: Scheduler Ticks (last %d ms): ", STATISTICS_INTERVAL_MS);
        Serial.print(totalTicks - lastTicks);
        Serial.print(", Idle Ticks: ");
        Serial.print(idle0);
        Serial.print(" (");
        Serial.print(100.0f * (float)idle0 / (float)(totalTicks - lastTicks));
        Serial.println("%)");

        Serial.printf("CPU1: Scheduler Ticks (last %d ms): ", STATISTICS_INTERVAL_MS);
        Serial.print(totalTicks - lastTicks);
        Serial.print(", Idle Ticks: ");
        Serial.print(idle1);
        Serial.print(" (");
        Serial.print(100.0f * (float)idle1 / (float)(totalTicks - lastTicks));
        Serial.println("%)");

        Serial.println("Task-Name \t| Priority \t| State \t| Stack Highwatermark");
        Serial.println("---------------------------------------------------------------------");

        printTaskInformation(bluetoothTask.getTaskHandle());
        printTaskInformation(configHandlerTask.getTaskHandle());
#if ENABLE_NETWORK_TASK
        printTaskInformation(networkTask.getTaskHandle());
#endif
        printTaskInformation(interfaceMcuUartTask.getTaskHandle());
        printTaskInformation(i2cTask.getTaskHandle());
        printTaskInformation(sdCardHandlerTask.getTaskHandle());
        printTaskInformation(xTaskGetHandle("loopTask"));
        printTaskInformation(xTaskGetIdleTaskHandle());
        Serial.println("---------------------------------------------------------------------");

        lastTicks = totalTicks;
        vTaskDelay(STATISTICS_INTERVAL_MS / portTICK_PERIOD_MS);
#elif PRINT_FREERTOS_STATISTICS
        // Serial.println("\nDefault Capability (internal+spi):");
        // heap_caps_print_heap_info(MALLOC_CAP_DEFAULT);
        Serial.println("\nInternal RAM:");
        heap_caps_print_heap_info(MALLOC_CAP_INTERNAL);
        Serial.println("\nSPI-RAM:");
        heap_caps_print_heap_info(MALLOC_CAP_SPIRAM);

        vTaskList(statisticsBuf);
        Serial.println("\nTask overview:");
        Serial.print("Number of Tasks: ");
        Serial.println(uxTaskGetNumberOfTasks());
        Serial.printf("%-16.16s%-8.8s%-8.8s%-8.8s%-8.8s%-8.8s\n", "Name", "State", "Prio", "Stack",
                      "Num", "Core");
        Serial.println("--------------------------------------------------------");
        Serial.println(statisticsBuf);

        vTaskGetRunTimeStats(statisticsBuf);
        Serial.println("Run Time Statistics:");
        Serial.printf("%-16.16s%-16.16s%-8.8s\n", "Task", "Clk Ticks", "% Time");
        Serial.println("----------------------------------------");
        Serial.println(statisticsBuf);

        vTaskDelay(STATISTICS_INTERVAL_MS / portTICK_PERIOD_MS);
#else
        // The loop function is executed as "loopTask" with priority 1
        vTaskDelay(portMAX_DELAY);
#endif
    }
}

// loop should never be called because we loop in setup()
void loop() {}
#endif