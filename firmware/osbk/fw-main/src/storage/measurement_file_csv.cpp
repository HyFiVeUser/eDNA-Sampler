/*
 * Includes
 */

#include "measurement_file_csv.h"

#include <limits.h>
#include "is_number.h"
#include "timestamp_helper.h"
// #include "profile_data_upload.h"

int MeasurementFileCsv::fieldPos[NUM_FIELDS];
bool MeasurementFileCsv::fieldPosInitialised = false;
constexpr const char* MeasurementFileCsv::FIELD_KEYS[NUM_FIELDS];
constexpr const int MeasurementFileCsv::FIELD_SIZES[NUM_FIELDS];

/*
 * Function implementations
 */

void MeasurementFileCsv::initFieldPositions() {
    // initialise the positions of each field in a record only once
    if (fieldPosInitialised) {
        return;
    }
    fieldPos[0] = 0;
    for (int i = 1; i < NUM_FIELDS; i++) {
        fieldPos[i] = fieldPos[i - 1] + FIELD_SIZES[i - 1];
    }
    fieldPosInitialised = true;
}

/**
 * start a new file by writing the header
 */
void MeasurementFileCsv::startFile() {
    // open the file
    if (mode != FileMode::APPEND) {
        if (mode != FileMode::CLOSED) {
            file.close();
        }
        file = sdCard->open(path, "a", true);
        mode = FileMode::APPEND;
        if (!file) {
            ESP_LOGE(TAG, "Couldn't open file %s.", path.c_str());
        }
    }
    // build the header
    ESP_LOGV(TAG, "Building header for new File.");
    char header[RECORD_SIZE + 1];  // plus one for terminating NULL
    for (int i = 0; i < NUM_FIELDS; i++) {
        ESP_LOGV(TAG, "Field number: %d", i);
        char delim;
        if (i == NUM_FIELDS - 1) {
            delim = RECORD_DELIM;
            ESP_LOGV(TAG, "Using record delimiter: %c", delim);
        } else {
            delim = FIELD_DELIM;
            ESP_LOGV(TAG, "Using field delimiter: %c", delim);
        }
        int ret = snprintf(header + fieldPos[i], FIELD_SIZES[i] + 1, "%-*.*s%c", FIELD_SIZES[i] - 1,
                           FIELD_SIZES[i] - 1, FIELD_KEYS[i], delim);
        ESP_LOGV(TAG, "snprintf'ing '%s' at idx=%d with n=%d. Returns %d.", FIELD_KEYS[i],
                 fieldPos[i], FIELD_SIZES[i] + 1, ret);
        ESP_LOGV(TAG, "header=%s", header);
        if (ret < 0) {
            // encoding error
            ESP_LOGE(TAG, "Encoding Error for snprintf on field %s. snprintf returns %d",
                     FIELD_KEYS[i], ret);
        } else if (ret >= FIELD_SIZES[i] + 1) {
            ESP_LOGW(TAG, "While building a record: Had to truncate field %s. snprintf returns %d",
                     FIELD_KEYS[i], ret);
        }
    }

    file.seek(0, SeekSet);
    file.write((uint8_t*)header, RECORD_SIZE);
    file.flush();
}

void MeasurementFileCsv::begin(const String& _path, fs::FS* _sd, bool create) {
    if (mode != FileMode::CLOSED) {
        close();
    }
    path = _path + ".csv";
    sdCard = _sd;

    if (create) {
        file = sdCard->open(path, "a", true);
        mode = FileMode::APPEND;
        if (!file) {
            Serial.println("Couldn't open file " + path);
        }
    }
}

void MeasurementFileCsv::changeFile(const String& _path, bool create) {
    close();
    path = _path + ".csv";
    if (create) {
        bool existedBefore = sdCard->exists(path);
        file = sdCard->open(path, "a", true);
        mode = FileMode::APPEND;
        if (!file) {
            Serial.println("Couldn't open file " + path);
        }
        if (!existedBefore) {
            startFile();
        }
    }
}

String MeasurementFileCsv::getPath() {
    return path.substring(0, path.lastIndexOf('.'));
}

/**
 * append a measurement to the given file
 *
 * measurement should be a single object not an array of objects
 *
 * @param measurement the JsonDocument containing the measurement
 * @return 0 on success, 1 on file error, 2 on file too big
 */
int MeasurementFileCsv::writeMeasurement(JsonDocument& measurement, bool newFile) {
    // open the file
    if (mode != FileMode::APPEND) {
        if (mode != FileMode::CLOSED) {
            file.close();
        }
        // Try to open the file
        file = sdCard->open(path, "a", newFile);
        mode = FileMode::APPEND;
        if (!file) {
            Serial.println("Couldn't open file " + path);
            return 1;
        }
    }

    // if file is empty start with header
    // Serial.println("File Size " + String(file.size()));
    // file size sometimes is a big number after creation of a new file
    if (newFile || file.size() == 0) {
        startFile();
    }

    // if file would be bigger than max-size signal to start a new one
    // sometimes if file was just created file.size is huge. maybe there is a better way to handle
    // this instead of !newFile
    if (file.size() + RECORD_SIZE > MAX_FILE_SIZE && !newFile) {
        return 2;
    }

    // otherwise add the datapoint
    // build the record
    char measurementString[RECORD_SIZE + 1];
    ESP_LOGV(TAG, "Building record for %s.", measurement.as<String>().c_str());
    for (int field = 0; field < NUM_FIELDS; field++) {
        ESP_LOGV(TAG, "Field number: %d", field);
        char delim;
        if (field == NUM_FIELDS - 1) {
            delim = RECORD_DELIM;
            ESP_LOGV(TAG, "Using record delimiter: %c", delim);
        } else {
            delim = FIELD_DELIM;
            ESP_LOGV(TAG, "Using field delimiter: %c", delim);
        }

        String fieldContent;
        if (measurement[FIELD_KEYS[field]].is<JsonVariant>()) {
            fieldContent = measurement[FIELD_KEYS[field]].as<String>();
            ESP_LOGV(TAG, "Found content in json: %s", fieldContent.c_str());
        } else {
            fieldContent = "";
        }
        int ret =
            snprintf(measurementString + fieldPos[field], FIELD_SIZES[field] + 1, "%-*.*s%c",
                     FIELD_SIZES[field] - 1, FIELD_SIZES[field] - 1, fieldContent.c_str(), delim);
        ESP_LOGV(TAG, "snprintf'ing '%s' at idx=%d with n=%d. Returns %d.", FIELD_KEYS[field],
                 fieldPos[field], FIELD_SIZES[field] + 1, ret);
        ESP_LOGV(TAG, "record=%s", measurementString);
        if (ret < 0) {
            // encoding error
            ESP_LOGE(TAG, "Encoding Error for snprintf on field %s. snprintf returns %d",
                     FIELD_KEYS[field], ret);
        } else if (ret >= FIELD_SIZES[field] + 1) {
            ESP_LOGW(TAG, "While building a record: Had to truncate field %s. snprintf returns %d",
                     FIELD_KEYS[field], ret);
        }
    }

    // and write it
    size_t written = file.write((uint8_t*)measurementString, RECORD_SIZE);
    if (written == 0) {
        ESP_LOGE(TAG, "Write failed to %s", path.c_str());
        return 1;
    }
    file.flush();
    return 0;
}

/**
 * count the number of measurements in the file, which is the number of lines without the header
 *
 * @return the number of measurements found.
 */
int MeasurementFileCsv::countMeasurementsInFile() {
    // open the file
    if (mode != FileMode::READ) {
        if (mode != FileMode::CLOSED) {
            file.close();
        }
        file = sdCard->open(path, "r");
        mode = FileMode::READ;
    }

    // the result
    // number of bytes / size of one record - the header
    int count = file.size() / (size_t)RECORD_SIZE - 1;
    if (count < 0) {
        count = 0;
    }
    return count;
}

/**
 * append measurements from a given file,
 *
 * @param measurementsDest the JsonDocument where the measurements will be appended as an array
 * @param idxFirstMeasurement the index of the first measurement to retrieve
 * @param numMeasurements the number of total measurements to retrieve
 * @param params the mapping between internal id and paramUuid
 * @return the number of measurements appended, -1 if file couldn't be accessed
 */
int MeasurementFileCsv::retrieveMeasurementsFromFile(JsonDocument* measurementsDest,
                                                     size_t idxFirstMeasurement,
                                                     size_t numMeasurements,
                                                     std::vector<SensorParameter> params) {
    int count = 0;

    // open the file
    if (mode != FileMode::READ) {
        if (mode != FileMode::CLOSED) {
            file.close();
        }
        file = sdCard->open(path, "r");
        mode = FileMode::READ;
    }
    // duProfiler.measTemp.sdOpenedFile = millis();

    // get to the position according to idxFirstMeasurement
    uint32_t posFirstMeasurement = RECORD_SIZE + idxFirstMeasurement * RECORD_SIZE;
    // confirm that position is start of a line/record
    file.seek(posFirstMeasurement - 1, SeekSet);
    // duProfiler.measTemp.sdSeekedInFile = millis();
    char c;
    size_t numRead = file.read((uint8_t*)&c, 1);
    if (numRead != 1) {
        ESP_LOGE(TAG, "Couldn't read from file %s.", path.c_str());
        return -1;
    } else if (c != RECORD_DELIM) {
        ESP_LOGE(TAG, "Invalid format in file %s.", path.c_str());
        return 0;
    }
    // duProfiler.measTemp.sdCheckedNewline = millis();

    // as long as we haven't collected all the measurements requested keep reading and parsing
    while (count < numMeasurements) {
        // read either the number of requested measurements or as many as fit in readBuf
        // duProfiler.measTemp.sdStartingLastRead = millis();
        size_t bytesToRead = min(numMeasurements * RECORD_SIZE, sizeof readBuf);
        size_t read = file.read((uint8_t*)readBuf, bytesToRead);
        // duProfiler.measTemp.sdFinishedLastRead = millis();

        // iterate over records and convert to json
        for (int i = 0; i < read; i += RECORD_SIZE) {
            JsonDocument measurement;
            // check that we are at the start of a record
            if (i > 0 && readBuf[i - 1] != RECORD_DELIM) {
                ESP_LOGE(TAG,
                         "Invalid format in file '%s'. Expected end of line %d at column %d (byte "
                         "%d of file). Cancelling read operation.",
                         path.c_str(), count + 1, RECORD_SIZE, (count + 1) * RECORD_SIZE - 1);
                return count;
            }

            // parsing the record
            for (int field = 0; field < NUM_FIELDS; field++) {
                // check that the fields have the specified length
                if (field > 0 && readBuf[i + fieldPos[field] - 1] != FIELD_DELIM) {
                    ESP_LOGE(TAG,
                             "Invalid format in file '%s'. Expected field delimiter in line %d, at "
                             "column %d (byte %d of file). Cancelling read operation.",
                             path.c_str(), count + 2, fieldPos[field],
                             (count + 2) * RECORD_SIZE + fieldPos[field] - 1);
                    return count;
                }

                // read the current field
                String currentFieldContent =
                    String((const char*)&readBuf[i + fieldPos[field]], FIELD_SIZES[field]);
                currentFieldContent =
                    currentFieldContent.substring(0, currentFieldContent.indexOf(' '));

                // parse the content depending on the field
                switch (field) {
                    case (int)MeasurementFields::LAT:
                    case (int)MeasurementFields::LNG:
                    case (int)MeasurementFields::NVALUE:
                        // if it should be a float
                        // don't put empty values in the json object
                        if (!currentFieldContent.equals("")) {
                            measurement[FIELD_KEYS[field]] = currentFieldContent.toFloat();
                        }
                        break;

                    case (int)MeasurementFields::PARAM_ID:
                        // if the measurement from the file has a valid id
                        measurement["paramUuid"] = currentFieldContent;
                        for (int i = 0; i < params.size(); i++) {
                            if (params[i].id.equals(currentFieldContent)) {
                                measurement["paramUuid"] = params[i].uuid;
                            }
                        }
                        break;
                    default:
                        // otherwise keep as string
                        // don't put empty values in the json object
                        if (!currentFieldContent.equals("")) {
                            measurement[FIELD_KEYS[field]] = currentFieldContent;
                        }
                        break;
                }
            }
            measurementsDest->add(measurement);
            count++;
        }
        // duProfiler.measTemp.sdFinishedJsonConversion = millis();

        if (read <= 0) {
            if (!file.available()) {
                ESP_LOGD(TAG, "End of File reached in '%s'.", path.c_str());
            } else {
                ESP_LOGE(TAG, "Error reading file '%s'.", path.c_str());
            }
            break;
        }
    }

    return count;
}

/**
 * close the file
 */
void MeasurementFileCsv::close() {
    file.close();
    mode = FileMode::CLOSED;
}