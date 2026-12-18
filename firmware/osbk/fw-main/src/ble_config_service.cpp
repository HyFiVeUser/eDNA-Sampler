#include "ble_config_service.h"

#include <LittleFS.h>
#include <FS.h>

#include "main.h"

/**
 * list filenames present in the imcu-code folder and return as string containing json array.
 *
 * @return json-array of files as String
 */
String Config_Callbacks::listFiles() {
    // open the code folder
    File root = LittleFS.open(IMCU_CODE_FOLDER);
    if (!root) {
        Serial.println("Failed to open code directory.");
        return "";
    }

    // json-object for the results
    JsonDocument fileList;

    // open every file and put the name in the json-array
    File file = root.openNextFile();
    while (file) {
        if (!file.isDirectory() && !String(file.name()).endsWith(SENT_FILE_SUF)) {
            fileList.add(file.name());
        }
        file.close();
        file = root.openNextFile();
    }
    file.close();
    root.close();

    // return as string
    String result;
    serializeJson(fileList, result);
    return result;
}

/**
 * Save a file in the imcu-code folder.
 *
 * @param filename the name
 * @param content file content as String
 */
void Config_Callbacks::saveFile(String filename, String content) {
    // take the mutex protecting the configuration
    if (xSemaphoreTake(configHandlerTask.configFlashMutex, portMAX_DELAY) != pdTRUE) {
        ESP_LOGE(TAG, "Bluetooth task couldn't take configFlashMutex.");
    }

    // create and open the file
    File file = LittleFS.open(filename, FILE_WRITE, true);
    if (!file) {
        ESP_LOGE(TAG, "Failed to open file %s for writing.", filename.c_str());
        xSemaphoreGive(configHandlerTask.configFlashMutex);
        return;
    }

    // write the content
    if (!file.print(content)) {
        ESP_LOGE(TAG, "Write failed on file %s", filename.c_str());
    }
    file.close();

    // and delete the .sent file to indicate it has changed
    if (LittleFS.exists(filename + SENT_FILE_SUF)) {
        LittleFS.remove(filename + SENT_FILE_SUF);
    }

    // release the mutex
    xSemaphoreGive(configHandlerTask.configFlashMutex);
}

/**
 * Read the content of a file in the imcu-code folder.
 *
 * @param filename name of the file to read
 * @param content pointer to a string to write the content to
 * @return 0 if successful, -1 if opening file failed
 */
int Config_Callbacks::readFile(String filename, String* content) {
    // take the mutex protecting the configuration
    if (xSemaphoreTake(configHandlerTask.configFlashMutex, portMAX_DELAY) != pdTRUE) {
        ESP_LOGE(TAG, "Bluetooth task couldn't take configFlashMutex.");
    }

    // opening the file
    File file = LittleFS.open(filename);

    if (!file || file.isDirectory()) {
        ESP_LOGE(TAG, "Failed to open file %s", filename.c_str());
        xSemaphoreGive(configHandlerTask.configFlashMutex);
        return -1;
    }

    // read the content
    while (file.available()) {
        *content += file.readString();
    }
    file.close();

    // release the mutex
    xSemaphoreGive(configHandlerTask.configFlashMutex);
    return 0;
}

/**
 * Remove the files from the imcu-code folder, that are not referenced in the current
 * configuration.
 *
 * @return 0 on success. 1 if opening directory failed
 */
int Config_Callbacks::cleanupCodeFiles(const JsonArray& necessaryFiles) {
    // take the mutex protecting the configuration
    if (xSemaphoreTake(configHandlerTask.configFlashMutex, portMAX_DELAY) != pdTRUE) {
        ESP_LOGE(TAG, "Bluetooth task couldn't take configFlashMutex.");
    }

    // open the code folder
    File root = LittleFS.open(IMCU_CODE_FOLDER);
    if (!root) {
        ESP_LOGE(TAG, "Failed to open root directory.");
        xSemaphoreGive(configHandlerTask.configFlashMutex);
        return 1;
    }

    // walk through all files in the folder
    String filename = root.getNextFileName();
    while (filename != "") {
        bool removeFile = true;
        // skip miscellaneous .sent-files indicating that a file has been sent to the imcu
        if (filename.endsWith(SENT_FILE_SUF)) {
            filename = root.getNextFileName();
            continue;
        }
        // compare to pythonFileNames in config
        for (const JsonVariant& name : necessaryFiles) {
            if (filename.equals(IMCU_CODE_FOLDER + name.as<String>())) {
                removeFile = false;
                break;
            }
        }

        // if not part of current config
        if (removeFile) {
            // remove the file itself and the according .sent file
            LittleFS.remove(filename);
            if (LittleFS.exists(filename + SENT_FILE_SUF)) {
                LittleFS.remove(filename + SENT_FILE_SUF);
            }
        }
        filename = root.getNextFileName();
    }
    root.close();

    // release the mutex
    xSemaphoreGive(configHandlerTask.configFlashMutex);

    return 0;
}

String Config_Callbacks::strip_filename(const String& rx_msg, int max_filename_sz) {
    // const String& filename = rx_msg.substring(1, max_filename_sz + 1);
    int filename_end = max_filename_sz + 1;
    const int first_zerobyte = rx_msg.indexOf('\0');
    if (first_zerobyte >= 0) {
        filename_end = min(filename_end, first_zerobyte);
    }
    return rx_msg.substring(1, filename_end);
}

void Config_Callbacks::parseMessage(const String& msg, NimBLECharacteristic* chr) {
    static constexpr uint16_t max_filename_sz = 100;
    enum req_type : uint8_t {
        LS = 0,  // list files
        FG,      // file get
        FS,      // file save
        C        // new config file, could be intergrated in FS
    };

    // /** possible Error codes for the Response message */
    enum Error_Codes : uint8_t {
        OK = 0,           // Acknowledge without an error
        UNKNOWN_COMMAND,  // the command-field was invalid
        JSON_ERROR,       // the json-parser had a problem with the sent config
        INVALID_CONFIG,   // placeholder for when we check the config-content
        FILE_NOT_FOUND,   // if we couldn't find the requested file
    };
    const req_type request_type = (req_type)msg[0];

    std::string bt_response_str(1, (char)request_type);
    ESP_LOGI(TAG, "request was %hhu\n", request_type);
    switch (request_type) {
        case LS: {
            ESP_LOGI(TAG, "Received request to list files.");
            bt_response_str.append(listFiles().c_str());
            break;
        }
        case FG: {
            const String filename = strip_filename(msg, max_filename_sz);
            ESP_LOGI(TAG, "Received request for content of file '%s'", filename.c_str());
            String f_data;
            int ret = readFile(filename.equals("config.json") ? "/" + filename
                                                              : String(IMCU_CODE_FOLDER) + filename,
                               &f_data);
            if (ret != 0)
                bt_response_str.append(1, (char)FILE_NOT_FOUND);
            else
                bt_response_str.append(f_data.c_str());

            break;
        }
        case FS: {
            const String filename = strip_filename(msg, max_filename_sz);
            if (filename.equals("")) {
                ESP_LOGW(TAG, "Received file with empty filename");
                bt_response_str.append(1, (char)INVALID_CONFIG);
                break;
            }
            const String& file_content = msg.substring(max_filename_sz + 1);
            saveFile(IMCU_CODE_FOLDER + filename, file_content);
            bt_response_str.append(1, (char)OK);
            ESP_LOGI(TAG, "received file save for '%s' with content:\n%s", filename.c_str(),
                     file_content.c_str());
            break;
        }
        case C: {
            const String& file_content = msg.substring(1);
            ESP_LOGI(TAG, "received new config with content:\n%s", file_content.c_str());
            // parse the message into the json-object
            JsonDocument configJson;  // as json-object
            const DeserializationError error = deserializeJson(configJson, file_content);
            if (error) {
                ESP_LOGE(TAG, "on receiving a configuration deserializeJson() failed: %s",
                         error.c_str());
                bt_response_str.append(1, (char)JSON_ERROR);
                break;
            }
            // remove files not needed for this configuration
            // compare to pythonFileNames in config
            cleanupCodeFiles(configJson["interfaceMcu"]["pythonFileNames"].as<JsonArray>());

            // and send the configuration to the config task
            configQueueSender.overwrite(std::move(configJson));
            bt_response_str.append(1, (char)OK);
            break;
        }

        default: {
            ESP_LOGW(TAG, "received unknown command.");
            bt_response_str.append(1, (char)UNKNOWN_COMMAND);
            break;
        }
    }
    BleTransmit::sendResponse(bt_response_str, chr, last_connection_mtu);
}

void Config_Callbacks::onWrite(NimBLECharacteristic* pCharacteristic, NimBLEConnInfo& connInfo) {
    ESP_LOGI("Config_Callbacks", "It was a request for the File Servie. Responding.");
    last_connection_mtu = connInfo.getMTU();

    const std::string raw_packet = pCharacteristic->getValue();
    const auto status = config_request_receiver.Process_incoming_Bytes(
        reinterpret_cast<const uint8_t*>(raw_packet.data()), raw_packet.size());

    // todo could also be lambdas
    if (status == Transfer_Packet_Receiver::Transfer_Status::Error_Detected) {
        // Reset State
    } else if (status == Transfer_Packet_Receiver::Transfer_Status::Finished) {
        parseMessage(config_request_receiver.whole_content, pCharacteristic);
        config_request_receiver.Reset();
    }
}

void BleConfigService::addCharacteristic(NimBLECharacteristic** chr, const char* uuid,
                                         uint32_t props) {
    if (!*chr) {
        *chr = service->createCharacteristic(uuid, props);
    }
    if (!*chr) {
        ESP_LOGE(TAG, "Couldn't create characteristic");
    }
}

void BleConfigService::setupCharacteristics() {
    addCharacteristic(&config_files_chr, BLE_CS_CONFIG_UUID,
                      NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::INDICATE);
    if (config_files_chr) {
        config_files_chr->setCallbacks(&config_files_chr_cb);
    }
}
