/*
 * Includes
 */
#include "sd_card_handler_task.h"

#include <FS.h>
#include <SD.h>
#include <SPI.h>
#include <SD_MMC.h>

#include "bluetooth_task.h"
#include "config_handler_task.h"
#include "is_number.h"
#include "network.h"
#include "i2c_task.h"
#include "main.h"
// #include "profile_data_upload.h"
#include "board_config/board_config.h"

char* SdCardHandlerTask::selectMeasurementsBuf(measurements_request_t request) {
    // select the buffer according to the calling task
    if (request.caller == bluetoothTask.getTaskHandle()) {
        return measurementsBuf[(int)MeasurementsBufIndex::BT];
    } else if (request.caller == networkTask.getTaskHandle()) {
        return measurementsBuf[(int)MeasurementsBufIndex::NET];
    } else {
        ESP_LOGE(TAG, "Unknown caller for measurements request.");
        return NULL;
    }
}

/**
 * Signal the sd-card task, that it should delete its measurements.
 */
void SdCardHandlerTask::clearMeasurements() {
    xEventGroupSetBits(xClearMeasurementsEventGroup, CLEAR_MEASUREMENTS_EVENT);
}

bool SdCardHandlerTask::connectSdCard() {
    // SPI and SD-card library initializations
    TinyOpt<int> pinSClk = BoardConfig::instance().getParameters().pin_sd_card_sclk;
    TinyOpt<int> pinCmd = BoardConfig::instance().getParameters().pin_sd_card_cmd;
    TinyOpt<int> pinD0 = BoardConfig::instance().getParameters().pin_sd_card_d0;
    TinyOpt<int> pinD1 = BoardConfig::instance().getParameters().pin_sd_card_d1;
    TinyOpt<int> pinD2 = BoardConfig::instance().getParameters().pin_sd_card_d2;
    TinyOpt<int> pinD3 = BoardConfig::instance().getParameters().pin_sd_card_d3;

    if (BoardConfig::instance().getParameters().sd_card_use_spi) {
        ESP_LOGD(TAG, "Starting sd-card in SPI-mode. Clk=%d, Cmd=%d, D0=%d, CS=%d", pinSClk.value,
                 pinCmd.value, pinD0.value, pinD3.is_set ? pinD3.value : -1);
        if (!pinSClk.is_set || !pinD0.is_set || !pinCmd.is_set) {
            ESP_LOGE(TAG,
                     "One of the pins necessary for sd-card in SPI mode is not defined. Shutting "
                     "down sd-card-handler-task.");
            vTaskDelete(NULL);
        }
        SPI.begin(pinSClk.value, pinD0.value, pinCmd.value, pinD3.is_set ? pinD3.value : -1);
        SD.begin(pinD3.is_set ? pinD3.value : 32);
        // check that sd-card is present
        if (SD.cardType() == CARD_NONE) {
            ESP_LOGE(TAG, "SD-Card not present.");
            return false;
        }
        sdFilesystem = &SD;
    } else {
        if (!pinSClk.is_set || !pinCmd.is_set || !pinD0.is_set) {
            ESP_LOGE(TAG,
                     "One of the pins necessary for sd-card in MMC mode ist not defined. Shutting "
                     "down sd-card-handler-task.");
            vTaskDelete(NULL);
        }
        ESP_LOGD(TAG, "Starting sd-card in MMC-Mode");

        // determine if configured for 4-line or 1-line mode
        bool fourLine = pinD1.is_set && pinD2.is_set && pinD3.is_set;

        // on normal esp32 chips we can't change the sd-pins
        esp_chip_info_t chipInfo = {};
        esp_chip_info(&chipInfo);
        if (chipInfo.model == CHIP_ESP32S3) {
            // so only change if running on s3-chip
            ESP_LOGD(TAG, "Running on ESP32S3. Setting sd-pins first.");
            if (!fourLine) {
                ESP_LOGD(TAG, "SDMMC in 1-line mode.");
                SD_MMC.setPins(pinSClk.value, pinCmd.value, pinD0.value);
            } else {
                ESP_LOGD(TAG, "SDMMC in 4-line mode.");
                SD_MMC.setPins(pinSClk.value, pinCmd.value, pinD0.value, pinD1.value, pinD2.value,
                               pinD3.value);
            }
        } else {
            ESP_LOGD(TAG, "Running on ESP32. Not able to set sd-pins.");
        }

        if (!SD_MMC.begin("/sdcard", !fourLine)) {
            ESP_LOGD(TAG, "Initializing sd-card in MMC mode failed.");
            return false;
        }

        // check that sd-card is present
        if (SD_MMC.cardType() == CARD_NONE) {
            ESP_LOGE(TAG, "SD-Card not present.");
            return false;
        }
        sdFilesystem = &SD_MMC;
    }

    checkForConfig();

    Configuration* conf = configHandlerTask.getConfig();
    return measurementStorage.begin(MEASUREMENTS_DIRNAME, conf->getParameters(), sdFilesystem);
}

void SdCardHandlerTask::disconnectSdCard() {
    // deinitialize to close all files
    measurementStorage.stop();

    if (BoardConfig::instance().getParameters().sd_card_use_spi) {
        SD.end();
        SPI.end();
    } else {
        SD_MMC.end();
    }
}

/**
 * checks for new config on sd-card and consumes it.
 *
 * copies a new config over to the internal filesystem, notifies the config-task and deletes it on
 * the sd-card.
 */
void SdCardHandlerTask::checkForConfig() {
    // search for config.json and .py files
    File root = sdFilesystem->open("/");
    if (!root) {
        ESP_LOGW(TAG, "SD-card not mounted. Couldn't check for config.");
        return;
    }
    bool isDir = false;
    bool hasConfig = false;
    String filename = root.getNextFileName(&isDir);
    std::vector<String> filenames;
    while (filename != "" && filenames.size() <= 256) {
        // list python files in vector and check if config.json is also present
        if (filename.endsWith(".py")) {
            if (filenames.size() > 256) {
                ESP_LOGE(
                    TAG,
                    "Too many Files in '/' on sd-card, while searching for a new configuration.");
                break;
            }
            ESP_LOGI(TAG, "Found file on sd-card: %s", filename.c_str());
            filenames.push_back(filename);
        } else if (filename.equals("/config.json")) {
            ESP_LOGI(TAG, "Found config.json on sd-card.");
            hasConfig = true;
        }
        filename = root.getNextFileName(&isDir);
    }
    root.close();

    // copy all files to internal flash and remove on sd-card
    if (!LittleFS.exists("/imcu-code")) {
        // make sure code dir exists
        LittleFS.mkdir("/imcu-code");
    }
    for (String fname : filenames) {
        ESP_LOGD(TAG, "Processing file '%s'.", fname.c_str());
        File src = sdFilesystem->open(fname);
        if (!src) {
            ESP_LOGE(TAG,
                     "Couldn't open file '%s' on sd-card. While copying to internal filesystem. "
                     "Aborting.",
                     fname.c_str());
            return;
        }
        ESP_LOGD(TAG, "Opened src.");
        if (xSemaphoreTake(configHandlerTask.configFlashMutex, portMAX_DELAY)) {
            File dst = LittleFS.open("/imcu-code" + fname, "w", true);
            ESP_LOGD(TAG, "Opened dst.");
            // copy
            ESP_LOGI(TAG, "Copying file %s", fname.c_str());
            char buf[256];
            while (src.available()) {
                size_t len = src.readBytes(buf, sizeof(buf));
                if (dst.write((uint8_t*)buf, len) != len) {
                    ESP_LOGE(TAG,
                             "While copying '%s', couldn't write to internal filesystem. Aborting.",
                             fname.c_str());
                    src.close();
                    dst.close();
                    xSemaphoreGive(configHandlerTask.configFlashMutex);
                    return;
                }
                ESP_LOGD(TAG, "Bytes left: %d", src.available());
            }
            dst.flush();
            dst.close();
            ESP_LOGD(TAG, "Closed dst.");
            // and if .sent file exists remove
            if (LittleFS.exists("/imcu-code" + fname + SENT_FILE_SUF)) {
                ESP_LOGD(TAG, "Removing .sent.");
                LittleFS.remove("/imcu-code" + fname + SENT_FILE_SUF);
            }
            xSemaphoreGive(configHandlerTask.configFlashMutex);
        } else {
            ESP_LOGE(TAG, "While copying %s, getting flash mutex timed out. Aborting.",
                     fname.c_str());
            return;
        }
        src.close();
        ESP_LOGD(TAG, "Closed src.");
        sdFilesystem->remove("/" + fname);
        ESP_LOGD(TAG, "Removed src.");
    }
    // last thing is config.json
    // for config.json instead of copying send to config-task
    if (hasConfig) {
        JsonDocument conf;
        File file = sdFilesystem->open("/config.json");
        if (!file) {
            ESP_LOGE(TAG,
                     "While copying configuration from sd-card, couldn't open file config.json.");
        }
        deserializeJson(conf, file);
        ESP_LOGI(TAG, "Sending config.");
        newConfigQueueSender.overwrite(std::move(conf));
        file.close();
        sdFilesystem->remove("/config.json");
    }
};

void SdCardHandlerTask::declinePendingRequests() {
    // decline pending requests for sd-card
    if (measurementRequestsQueue.receive(&measurementRequest, 0)) {
        measurements_response_t resp = {
            .includeOld = measurementRequest.content.includeOld,
            .measurements = "[]",
            .startIndex = measurementRequest.content.startIndex,
            .endIndex = measurementRequest.content.endIndex,
            .allCount = 0,
            .status = storage_response_status::SD_UNREACHABLE,
        };
        measurementRequest.responseSender.send(resp, 10);
    }
    if (measurementCountRequestsQueue.receive(&countRequest, 0)) {
        measurement_count_response_t resp = {
            .includeOld = countRequest.content.includeOld,
            .count = 0,
            .status = storage_response_status::SD_UNREACHABLE,
        };
        countRequest.responseSender.send(resp, 10);
    }
}

/**
 * the task function for the sd-card-handler-task
 *
 * It first initializes the queues to communicate with the task.
 * Then it initializes the sd-card and allocates buffers for sending measurements to other tasks.
 *
 * While running it cycles through the queues to check for new requests or measurements. It also
 * periodically checks for a config update.
 *
 * @param pvParameters possible task parameters that are not in use
 */
void SdCardHandlerTask::run() {
    // exit if board has no sd-card
    if (!BoardConfig::instance().getParameters().has_sd_card) {
        ESP_LOGI(TAG, "Board has no sd-card. Shutting down sd-card-handler-task.");
        vTaskDelete(NULL);
    }

    EventGroupHandle_t configChange = configHandlerTask.getConfigChangeEventGroup();

    // initialize the measurement storage
    int sdFastInitTries = 5;
    // start the sd-card initialization a bit delayed, because of connection issues
    vTaskDelay(500 * portTICK_RATE_MS);
    ESP_LOGD(TAG, "Setting up sd-card initially.");
    while (!connectSdCard()) {
        // if something went wrong with the sd card shutdown.
        // maybe there was no sd-card
        if (sdFastInitTries <= 0) {
            // if it is
            declinePendingRequests();
            ESP_LOGD(TAG, "Waiting for SD-Card to be plugged in.");
            vTaskDelay(1000 / portTICK_PERIOD_MS);

        } else {
            // try quickly a few times
            ESP_LOGD(TAG, "Initializing SD-Card failed, trying again.");
            sdFastInitTries--;
            if (sdFastInitTries <= 0) {
                ESP_LOGE(TAG, "SD-card not present. Please insert.");
            }
            vTaskDelay(20 / portTICK_PERIOD_MS);
        }
    }
    sdPresent = true;

    // allocate buffer for passing measurements to bt and network task
    for (int i = 0; i < NUMBER_MEASUREMENTS_BUF; i++) {
        measurementsBuf[i] = (char*)heap_caps_malloc(MEASUREMENTS_BUF_SIZE, MALLOC_CAP_SPIRAM);
        if (measurementsBuf[i] == NULL) {
            ESP_LOGE(TAG, "Malloc failed");
        }
    }

    while (true) {
        measurementRequestsQueue.wait(10);
        // check if we got a signal to pause or resume
        TaskSignal signal = receiveSignal();
        if ((sdMeasurementQueue.isEmpty() && signal == TaskSignal::SIGNAL_HIBERNATE) ||
            signal == TaskSignal::SIGNAL_HIBERNATE_IMMEDIATELY) {
            // give the shutdown semaphore if we should pause and do nothing
            stateTaskShutdown.set(TaskShutdownState::SHUTDOWN);
            // Serial.println("SD Received Signal to pause");
            continue;
        } else if (signal == TaskSignal::SIGNAL_RESUME) {
            // take the shutdown semaphore if we should resume
            TaskShutdownState cur = stateTaskShutdown.get();
            if (cur == TaskShutdownState::SHUTDOWN || cur == TaskShutdownState::PENDING_SHUTDOWN) {
                stateTaskShutdown.set(TaskShutdownState::RUNNING);
            }
            // Serial.println("SD Received Signal to resume");
        } else if (stateTaskShutdown.get() == TaskShutdownState::SHUTDOWN) {
            // if we are already paused do nothing
            // otherwise execute normally
            vTaskDelay(500 / portTICK_PERIOD_MS);
            // Serial.println("SD is paused");
            continue;
        }

        // if sd-card was removed test if inserted again
        if (!sdPresent) {
            if (lastSdCheck + RECHECK_SD_INTERVAL_MS <= millis()) {
                sdPresent = connectSdCard();
            }
            declinePendingRequests();
            vTaskDelay(100 / portTICK_PERIOD_MS);
            continue;
        }

        // check if we should clear the stored measurements because the sensor-code changed
        if (xEventGroupClearBits(xClearMeasurementsEventGroup, CLEAR_MEASUREMENTS_EVENT) &
            CLEAR_MEASUREMENTS_EVENT) {
            sdMeasurementQueue.reset();
            measurementStorage.clear();
        }

        // check for a measurement request
        if (measurementRequestsQueue.receive(&measurementRequest, 0)) {
            ESP_LOGD(TAG, "Got measurement request with datarange = %llu-%llu.",
                     measurementRequest.content.startIndex, measurementRequest.content.endIndex);
            // duProfiler.measTemp.sdReceivedRequest = millis();
            measurements_response_t response;
            char* buf = selectMeasurementsBuf(measurementRequest.content);
            if (buf) {
                // only fill response when buffer for known caller is selected
                sdPresent = measurementStorage.getMeasurements(
                    &response, buf, MEASUREMENTS_BUF_SIZE, measurementRequest.content);
                if (!sdPresent) {
                    // deinitialize to close all files
                    disconnectSdCard();
                }
            }
            if (response.measurements != NULL) {
                // Serial.println(response.measurements);
                response.status = storage_response_status::OK;
                // duProfiler.measTemp.sdRespondingWithMeasurements = millis();
                measurementRequest.responseSender.send(response, 10);
            }
            ESP_LOGD(TAG, "Responded with measurements.");
        }
        // check for a count request
        else if (measurementCountRequestsQueue.receive(&countRequest, 0)) {
            // duProfiler.countTemp.sdReceivedRequest = millis();
            ESP_LOGD(TAG, "Got count request.");
            measurement_count_response_t response =
                measurementStorage.countMeasurements(countRequest.content);
            ESP_LOGD(TAG, "Responding with count = %llu", response.count);
            response.status = storage_response_status::OK;
            // duProfiler.countTemp.sdRespondingCount = millis();
            countRequest.responseSender.send(response, 10);
        }
        // check for a "mark as old"-request
        else if (markSentRequestsQueue.receive(&markSentRequest, 0)) {
            ESP_LOGD(TAG, "Got mark as sent request with endTime: %s.",
                     convertUnixToIso(markSentRequest.endTime).c_str());
            measurementStorage.markAsSent(markSentRequest);
            // duProfiler.saveDetailedResults(&SD);
        }

        // check for new measurements
        if (sdMeasurementQueue.receive(&incomingMeasurement, 0)) {
            JsonDocument datapoint;
            deserializeJson(datapoint, incomingMeasurement, DATA_POINT_QUEUE_ITEM_SIZE);
            ESP_LOGI(TAG, "storing measurement: %s", datapoint.as<String>().c_str());
            if (isNumber(datapoint["nvalue"].as<String>())) {
                sdPresent = measurementStorage.storeMeasurement(datapoint);
                if (!sdPresent) {
                    // deinitialize to close all files
                    disconnectSdCard();
                }
            }
        }
        // check for a config update
        if ((xEventGroupGetBits(configChange) & SD_TASK_CONFIG_EVENT)) {
            // if new config copy the parameter uuid
            Configuration* conf = configHandlerTask.getConfig();
            measurementStorage.setParameters(conf->getParameters());
            // clear the event
            xEventGroupClearBits(configChange, SD_TASK_CONFIG_EVENT);
        }

        // periodically check that sd-card is still inserted
        if (lastSdCheck + 5 * RECHECK_SD_INTERVAL_MS <= millis()) {
            sdPresent = sdFilesystem->exists("/");
            if (!sdPresent) {
                // deinitialize to close all files
                disconnectSdCard();
            }
        }
    }
}
