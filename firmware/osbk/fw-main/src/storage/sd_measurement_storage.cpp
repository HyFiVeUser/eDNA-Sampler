/*
 * Includes
 */

#include "sd_measurement_storage.h"

#include "main.h"
#include "measurement_file_csv.h"
#include "sd_storage_helpers.h"
// #include "profile_data_upload.h"

String SdMeasurementStorage::stripToFilename(const String& path) {
    int start = path.lastIndexOf('/') + 1;
    int end = path.lastIndexOf('.');
    if (end == -1) {
        end = path.length();
    }
    if (end > start) {
        return path.substring(start, end);
    } else {
        return "";
    }
}

void SdMeasurementStorage::stripToFilename(char* dest, size_t n, const String& path) {
    memcpy(dest, stripToFilename(path).c_str(), n);
}

String SdMeasurementStorage::buildPath(const char* filename) {
    return baseDir + '/' + String(filename);
}

int SdMeasurementStorage::parseFileNum(const char* filename) {
    int fileNum = 0;
    int ret = sscanf(filename, FNAME_SCAN_FMT, &fileNum);
    if (ret != 1) {
        ESP_LOGE(TAG, "Couldn't parse file-number from file '%s'", filename);
        return -1;
    }
    return fileNum;
}

int SdMeasurementStorage::parseFileNum(const String& filename) {
    return parseFileNum(filename.c_str());
}

int SdMeasurementStorage::buildFileName(char* dest, size_t n, size_t fileNum) {
    int ret = snprintf(dest, 8, FNAME_PRINT_FMT, fileNum);
    if (ret < 0 || 8 <= ret) {
        ESP_LOGE(TAG, "snprintf returned %d on creating a new filename.", ret);
    }
    return ret;
}

/**
 * creates a dir if it is not present
 *
 * @param dirname path for the directory to create
 * @return true if present or created, false if reading or creating failed
 */
bool SdMeasurementStorage::createDirIfNotPresent(const char* dirname) {
    // check for measurements directory on sd card, and create if not present
    if (!sdCard->exists(dirname)) {
        if (!sdCard->mkdir(dirname)) {
            ESP_LOGE(TAG, "Failed to create directory %s", dirname);
            return false;
        } else {
            ESP_LOGD(TAG, "Directory %s created.", dirname);
        }
    } else {
        ESP_LOGD(TAG, "Directory %s found.", dirname);
    }
    return true;
}

/**
 * recursively deletes all files and directories inside the direcory given by path.
 *
 * @param path path to the base directory to delete everything in
 */
void SdMeasurementStorage::deleteAllFiles(const char* path) {
    // Open the directory
    File dir = sdCard->open(path);
    if (!dir) {
        ESP_LOGE(TAG, "Failed to open directory: %s", path);
        return;
    }
    if (!dir.isDirectory()) {
        ESP_LOGE(TAG, "Not a directory: %s", path);
        dir.close();
        return;
    }

    // Iterate over all files in the directory
    File file = dir.openNextFile();
    while (file) {
        if (file.isDirectory()) {
            // If the file is a directory, recursively call the function
            deleteAllFiles(file.path());
            // Remove the directory after its contents are deleted
            if (sdCard->rmdir(file.path())) {
                ESP_LOGD(TAG, "Removed directory: %s", file.name());
            } else {
                ESP_LOGE(TAG, "Failed to remove directory: %s", file.name());
            }
        } else {
            // If the file is a regular file, delete it
            if (sdCard->remove(file.path())) {
                ESP_LOGD(TAG, "Removed file: %s", file.name());
            } else {
                ESP_LOGE(TAG, "Failed to remove file: %s", file.name());
            }
        }
        file.close();
        file = dir.openNextFile();
    }
    dir.close();
}

void SdMeasurementStorage::copyFile(File& dst, File& src) {
    constexpr size_t BUF_SIZE = 512;
    char buf[BUF_SIZE];
    while (src.available()) {
        size_t read = src.readBytes(buf, BUF_SIZE);
        dst.write((uint8_t*)buf, read);
    }
}

void SdMeasurementStorage::saveOldConfiguration() {
    // copy the configuration
    if (xSemaphoreTake(configHandlerTask.configFlashMutex, 1000 / portTICK_RATE_MS) == pdPASS) {
        File src = LittleFS.open("/old.json");
        if (!src) {
            // if old doesn't exist yet, this task was faster than the config task getting the new
            // config so the "old" config is still in /config.json
            ESP_LOGW(TAG, "old.json didn't exist. Trying config.json.");
            src = LittleFS.open("/config.json");
        }
        File dst = sdCard->open(baseDir + "/config/config.json", "w", true);
        if (!src || !dst) {
            ESP_LOGE(TAG, "Couldn't copy config.json.");
        } else {
            copyFile(dst, src);
        }
        src.close();
        dst.close();
        xSemaphoreGive(configHandlerTask.configFlashMutex);
    } else {
        ESP_LOGE(TAG, "Couldn't take config-flash mutex to archive the configuration.");
    }
}

void SdMeasurementStorage::archive() {
    // TODO move config into directory
    File root = sdCard->open("/");

    if (!root) {
        ESP_LOGE(TAG, "Couldn't open sd-filesystem.");
        return;
    }

    saveOldConfiguration();

    // find out the next archive dir number
    uint16_t nextArchiveNum = 0;
    bool isDir;
    String name = root.getNextFileName(&isDir);
    while (name != "") {
        if (!isDir) {
            // skip files
            continue;
        }
        uint16_t dirNum;
        if (sscanf(name.c_str(), ARCHIVE_DNAME_SCAN_FMT, &dirNum) == 1) {
            // it's a match
            nextArchiveNum = std::max<uint16_t>(nextArchiveNum, dirNum + 1);
        }

        name = root.getNextFileName(&isDir);
    }
    root.close();

    // rename the directory
    constexpr size_t NAME_LEN = 10;
    char nextName[NAME_LEN];
    // but never more than arch9999
    nextArchiveNum = std::min<uint16_t>(nextArchiveNum, MAX_ARCH_NUM);
    int ret = snprintf(nextName, NAME_LEN, ARCHIVE_DNAME_PRINT_FMT, nextArchiveNum);
    if (ret > 0) {
        ESP_LOGI(TAG, "Archiving measurements into %s.", nextName);
        bool success = sdCard->rename(baseDir.c_str(), nextName);
        if (!success) {
            ESP_LOGE(TAG, "Couldn't rename directory to %s.", nextName);
        }
    }
}

void SdMeasurementStorage::initCount() {
    ESP_LOGD(TAG, "Initialising the measurement counts.");
    std::vector<NumberedFileNames> files =
        listMeasurementFiles(baseDir, sdCard, StoragePositions::FILE_NAME);

    String currentWriteFileName = stripToFilename(positions.getCurrentWriteFile());
    String newDataStartFileName = stripToFilename(positions.getNewDataStart().filename);
    ESP_LOGD(TAG, "currentWriteFileName=%s, newDataStartFileName=%s", currentWriteFileName.c_str(),
             newDataStartFileName.c_str());

    totalCount = 0;
    newCount = 0;
    uint64_t numOld = 0;
    // go over all the files
    for (NumberedFileNames f : files) {
        // how many datapoints are in this file?
        size_t numInFile;
        if (currentWriteFileName.equals(f.name)) {
            // if its the current write File we reached the end and should get the accurate count.
            numInFile = file.countMeasurementsInFile();
            ESP_LOGD(TAG, "Found the current write-file. numInFile=%d", numInFile);
        } else {
            // otherwise the file is full
            numInFile = MeasurementFileCsv::MAX_MEASUREMENTS_PER_FILE;
        }

        // if we reached the newDataStart we know the difference between allCount and newCount
        if (newDataStartFileName.equals(f.name)) {
            // numOld is the allCount up to the start of the file plus the old measurements in the
            // file
            numOld = totalCount + positions.getNewDataStart().index;
            ESP_LOGD(TAG, "Found the newDataStart. numOld=%llu", numOld);
        }

        totalCount += numInFile;
        ESP_LOGD(TAG, "totalCount=%llu", totalCount);
    }
    newCount = totalCount - numOld;
    ESP_LOGD(TAG, "Result: totalCount=%llu, newCount=%llu", totalCount, newCount);
}

/**
 * initializing an object of this class setting the base directory, parameter-uuid and Filesystem
 *
 * @param dir the base directory
 * @param parameterUuid the parameter-uuid
 * @param sd the filesystem most likely the SD-singleton
 * @return true if successful, false if the base directory couldn't be created
 */
bool SdMeasurementStorage::begin(const char* dir, const std::vector<SensorParameter>& params,
                                 fs::FS* sd) {
    ESP_LOGD(TAG, "Begin SdMeasurementStorage.");
    baseDir = dir;
    sdCard = sd;
    parameters = params;
    // make sure the directory for measurement-data exists
    bool ret = createDirIfNotPresent(baseDir.c_str());
    if (ret) {
        // initialize the positions for where to append and what data is not transmitted yet
        positions.begin(baseDir, sd);
        // prepare the measurement-file, and create if neccessary
        bool create = !sd->exists(positions.getCurrentWriteFile());
        file.begin(positions.getCurrentWriteFile(), sd, create);
        // reset the transmitStatus
        resetTransmitStatus();
        // and initialize the count
        initCount();
    } else {
        ESP_LOGW(TAG, "Couldn't write to sd-card.");
    }
    return ret;
}

/**
 * Closes all files to be able to reopen them when sd-card is reconnected.
 */
void SdMeasurementStorage::stop() {
    file.close();
    readFile.close();
    positions.close();
}

/**
 * changes the parameter uuid which will be attached to the retrieved measurements
 *
 * @param uuid a String containing the uuid
 */
void SdMeasurementStorage::setParameters(const std::vector<SensorParameter> params) {
    ESP_LOGD(TAG, "Updating parameters-json.");
    parameters = params;
}

/**
 * stores a measurement by first finding or creating the correct file.
 *
 * measurement should be a single object not an array of measurements
 *
 * @param measurement a JSONdocument containing one measurement
 */
bool SdMeasurementStorage::storeMeasurement(JsonDocument& measurement) {
    ESP_LOGD(TAG, "Storing measurement: %s", measurement.as<String>().c_str());

    // add a timestamp if not present
    const char* timestamp = measurement["timestamp"].as<String>().c_str();
    if (!verifyTimestamp(timestamp)) {
        measurement["timestamp"] = i2cTask.getCurrentIsoTime();
        ESP_LOGD(TAG, "Updated timestamp: %s", measurement["timestamp"].as<String>().c_str());
    }

    int ret = file.writeMeasurement(measurement);

    // if file was full start new
    if (ret == 2) {
        ESP_LOGD(TAG, "Current write file was full. Starting new.");
        // build filename by increasing the number
        size_t fileNum = -1;
        String path = file.getPath();
        fileNum = parseFileNum(stripToFilename(path));
        ESP_LOGD(TAG, "Current file (%s) has number %d", path.c_str(), fileNum);
        fileNum += 1;
        char fname[8];
        (void)buildFileName(fname, sizeof fname, fileNum);
        // concatenate the path
        String newPath = buildPath(fname);
        // write to the new file
        ESP_LOGD(TAG, "File too big, opening '%s' instead.", newPath.c_str());
        file.changeFile(newPath, true);
        ret = file.writeMeasurement(measurement);
        // and update the current write-file
        positions.setCurrentWriteFile(newPath);
    }
    // keep count if write was successfull
    if (ret == 0) {
        totalCount += 1;
        newCount += 1;
        ESP_LOGD(TAG, "Updating count: totalCount=%llu, newCount=%llu", totalCount, newCount);
    }
    // we couldn't store the measurement
    else if (ret == 1) {
        return false;
    }
    // if it wasn't a file error it's ok
    return true;
}

/**
 * search the sd card and count the number of stored datapoints that fit the request
 *
 * @param request the struct containing the request
 * @return the response struct
 */
measurement_count_response_t SdMeasurementStorage::countMeasurements(
    const measurement_count_request_t& request) {
    measurement_count_response_t response;
    response.includeOld = request.includeOld;
    if (request.includeOld) {
        ESP_LOGD(TAG, "Got count request including old ones.");
        response.count = totalCount;
    } else {
        ESP_LOGD(TAG, "Got count request with only new ones");
        response.count = newCount;
    }
    ESP_LOGD(TAG, "Responding with %llu.", response.count);
    return response;
}

/**
 * collect the requested measurements inside the timerange and indexrange (chunk)
 *
 * the response is put into the struct pointed to by response
 *
 * @param response the result of this function
 * @param buf a char buffer to store measurements in. Is referenced within response
 * @param buf_size size of buf
 * @param request the struct containing the request
 *
 * @return true if successfull, false if we couldn't access the the sd-card
 */
bool SdMeasurementStorage::getMeasurements(measurements_response_t* response, char* buf,
                                           size_t buf_size, const measurements_request_t& request) {
    ESP_LOGD(TAG, "Got measurement request: includeOld=%d, startIndex=%llu, endIndex=%llu",
             request.includeOld, request.startIndex, request.endIndex);
    // set the all-count in the response and use the given buffer in the response
    if (request.includeOld) {
        response->allCount = totalCount;
    } else {
        response->allCount = newCount;
    }
    ESP_LOGD(TAG, "response->allCount=%llu", response->allCount);
    response->measurements = buf;
    // fill out the start- and end-index in the response
    response->startIndex = request.startIndex;
    response->endIndex = request.endIndex;
    response->includeOld = request.includeOld;
    // for collecting the measurements before serializing into the buffer
    JsonDocument measurementsJson;

    // check if the request is a continuation of an ongoing transmission aka fits transmissionStatus
    if (request.includeOld != transmitStatus.includeOld ||
        request.startIndex != transmitStatus.startIndexTotal) {
        ESP_LOGD(TAG, "Didn't fit an ongoing transmission.");
        // if not we have to find out which file to look into
        transmitStatus.includeOld = request.includeOld;
        transmitStatus.startIndexTotal = request.startIndex;

        // calculate the index of the first measurement requested over all the datapoints (even with
        // the old ones) to make it easier to find the right file
        uint64_t indexWithOlds;
        if (request.includeOld) {
            indexWithOlds = request.startIndex;
        } else {
            indexWithOlds = request.startIndex + (totalCount - newCount);
        }
        ESP_LOGD(TAG, "Index of the first requested datapoint is %llu.", indexWithOlds);

        // then we can calculate which file to look into and at which position
        size_t fileNum =
            (indexWithOlds + (uint64_t)1) / MeasurementFileCsv::MAX_MEASUREMENTS_PER_FILE;
        (void)buildFileName(transmitStatus.filename, sizeof transmitStatus.filename, fileNum);
        transmitStatus.indexInFile = indexWithOlds % MeasurementFileCsv::MAX_MEASUREMENTS_PER_FILE;
    } else {
        ESP_LOGD(TAG, "Can reuse transmitStatus from last request.");
    }
    // duProfiler.measTemp.sdFoundLocation = millis();
    // otherwise we already know that
    ESP_LOGD(TAG, "Position where requested datapoints start: '%s' at index %d",
             transmitStatus.filename, transmitStatus.indexInFile);

    // the file we need to read
    String readPath = buildPath(transmitStatus.filename);
    ESP_LOGD(TAG, "readPath is '%s'", readPath.c_str());
    ESP_LOGD(TAG, "file.getPath() is '%s'", file.getPath().c_str());

    // the number of measurements we want to retrieve
    size_t numMeasurements = request.endIndex - request.startIndex + 1;
    ESP_LOGD(TAG, "numMeasurements=%d", numMeasurements);

    size_t count = 0;
    // if the file we want to read is the same as the one we're appending new measurements to
    if (readPath.equals(file.getPath())) {
        // we should use the write-file
        ESP_LOGD(TAG, "Using the current writeFile.");
        count = file.retrieveMeasurementsFromFile(&measurementsJson, transmitStatus.indexInFile,
                                                  numMeasurements, parameters);
    } else if (readPath.equals(readFile.getPath())) {
        // maybe we can reuse the already open read-file
        ESP_LOGD(TAG, "Reusing the readFile.");
        count = readFile.retrieveMeasurementsFromFile(&measurementsJson, transmitStatus.indexInFile,
                                                      numMeasurements, parameters);
    } else {
        // otherwise we need to open the readFile ourselves
        ESP_LOGD(TAG, "Opening a new readFile.");
        readFile.begin(readPath, sdCard, false);
        count = readFile.retrieveMeasurementsFromFile(&measurementsJson, transmitStatus.indexInFile,
                                                      numMeasurements, parameters);
    }
    if (count == -1) {
        // File couldn't be accesed clear the buffer and abort
        memset(buf, 0, buf_size);
        return false;
    }
    ESP_LOGD(TAG, "Retrieved %d datapoints.", count);
    transmitStatus.indexInFile += count;

    // if we didn't get all the measurements we need
    if (count < numMeasurements) {
        // we didn't get all the measurements in this file we need to open the next one
        size_t fileNum = parseFileNum(stripToFilename(readPath));
        fileNum += 1;
        (void)buildFileName(transmitStatus.filename, sizeof transmitStatus.filename, fileNum);
        transmitStatus.indexInFile = 0;
        readPath = buildPath(transmitStatus.filename);
        ESP_LOGD(TAG, "Retrieving %d more from '%s'", numMeasurements - count, readPath.c_str());
        size_t additionalCount = 0;
        if (readPath.equals(file.getPath())) {
            // we should use the write-file
            ESP_LOGD(TAG, "Using the current write file.");
            additionalCount = file.retrieveMeasurementsFromFile(
                &measurementsJson, transmitStatus.indexInFile, numMeasurements - count, parameters);
        } else if (readPath.equals(readFile.getPath())) {
            ESP_LOGD(TAG, "Reusing the readFile.");
            // we can reuse the read-file
            additionalCount = readFile.retrieveMeasurementsFromFile(
                &measurementsJson, transmitStatus.indexInFile, numMeasurements - count, parameters);
        } else {
            ESP_LOGD(TAG, "Opening a new readFile.");
            // otherwise we need to open the readFile
            readFile.begin(readPath, sdCard, false);
            int ret = readFile.retrieveMeasurementsFromFile(
                &measurementsJson, transmitStatus.indexInFile, numMeasurements - count, parameters);
            if (ret >= 0) {
                additionalCount = ret;
            } else {
                additionalCount = 0;
            }
        }
        transmitStatus.indexInFile += additionalCount;
        count += additionalCount;
    }
    if (count == 0) {
        response->endIndex = response->startIndex;
    } else {
        response->endIndex = response->startIndex + count - 1;
    }

    // serialize the measurements into the string buffer
    serializeJson(measurementsJson, (char*)response->measurements, buf_size);
    // duProfiler.measTemp.sdParsedAllMeasurements = millis();

    // finally we should update the transmit status with what we expect for the next request
    transmitStatus.startIndexTotal = request.endIndex + 1;
    ESP_LOGD(TAG,
             "transmitStatus after retrieval: includeOld=%d, startIndexTotal=%llu, filename=%.*s,"
             " indexInFile = %zu ",
             transmitStatus.includeOld, transmitStatus.startIndexTotal,
             sizeof transmitStatus.filename, String(transmitStatus.filename).c_str(),
             transmitStatus.indexInFile);
    // Serial.println(
    //     "transmitStatus after retrieval: includeOld=" + String(transmitStatus.includeOld) +
    //     ", startIndexTotal=" + String(transmitStatus.startIndexTotal) +
    //     "indexInFile=" + String(transmitStatus.indexInFile));
    return true;
}

/**
 * mark measurements as old that lie in the timerange in the request
 *
 * @param request the request struct containing the timerange to mark as sent
 */
void SdMeasurementStorage::markAsSent(mark_sent_request_t& request) {
    // @TODO: do it correctly
    int newFileNum = parseFileNum(transmitStatus.filename);
    int prevFileNum = parseFileNum(stripToFilename(positions.getNewDataStart().filename));

    ESP_LOGD(TAG, "newFileNum=%d, prevFileNum=%d, newIndex=%zd, prevIndex=%zd", newFileNum,
             prevFileNum, transmitStatus.indexInFile, positions.getNewDataStart().index);
    // check that we don't move the new-data-start back in time
    if (newFileNum < prevFileNum ||
        (newFileNum == prevFileNum &&
         transmitStatus.indexInFile <= positions.getNewDataStart().index)) {
        // either the file is already older
        // or the index in the same file is older so don't update
        ESP_LOGD(TAG, "New start position for new data is older than current one. Not updating.");
        return;
    }
    // otherwise we want to update the new-data-start

    DataPosition newStart = {
        .filename = baseDir + '/' +
                    String((const char*)transmitStatus.filename, sizeof transmitStatus.filename),
        .index = transmitStatus.indexInFile};

    ESP_LOGD(TAG, "Updating new-data-start to file '%s', idx=%zu", newStart.filename.c_str(),
             newStart.index);
    positions.setNewDataStart(newStart);
    initCount();  // @TODO: way too slow i guess
}

/**
 * clears the measurements by deleting all files and folders in the base_dir.
 */
void SdMeasurementStorage::clear() {
    file.close();
    readFile.close();
    positions.close();
    if (ARCHIVE_INSTEAD_OF_DELETE_FILES) {
        archive();
        createDirIfNotPresent(baseDir.c_str());
    } else {
        deleteAllFiles(baseDir.c_str());
    }
    positions.begin(baseDir, sdCard);
    file.changeFile(positions.getCurrentWriteFile(), true);
    resetTransmitStatus();
    totalCount = 0;
    newCount = 0;
}

void SdMeasurementStorage::resetTransmitStatus() {
    transmitStatus.includeOld = false;
    transmitStatus.startIndexTotal = 0;
    stripToFilename(transmitStatus.filename, sizeof transmitStatus.filename,
                    positions.getNewDataStart().filename);
    transmitStatus.indexInFile = positions.getNewDataStart().index;
}
