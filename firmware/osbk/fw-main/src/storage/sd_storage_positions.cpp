#include "sd_storage_positions.h"

#include <vector>
#include <algorithm>

#include "sd_measurement_storage.h"
#include "sd_storage_helpers.h"

int StoragePositions::fieldPos[NUM_FIELDS];
bool StoragePositions::fieldPosInitialised = false;
constexpr const char* StoragePositions::FIELD_KEYS[NUM_FIELDS];
constexpr const int StoragePositions::FIELD_SIZES[NUM_FIELDS];

void StoragePositions::begin(const String& measurementsDir, fs::FS* sd) {
    path = measurementsDir + FILE_NAME;
    baseDir = measurementsDir;
    sdCard = sd;

    // check that file exists
    if (!sdCard->exists(path)) {
        // if not create
        createPositionsFromDir();
        writeToFile();
    } else {
        readFromFile();
    }
}

String StoragePositions::getCurrentWriteFile() {
    return currentWriteFile;
}
void StoragePositions::setCurrentWriteFile(const String& path) {
    currentWriteFile = path;
    writeToFile();
}

DataPosition StoragePositions::getNewDataStart() {
    return newDataStart;
}
void StoragePositions::setNewDataStart(const DataPosition& pos) {
    newDataStart = pos;
    writeToFile();
}

void StoragePositions::close() {
    positionsFile.close();
    fileMode = FileMode::CLOSED;
}

void StoragePositions::initFieldPositions() {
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

const char* StoragePositions::getModeStr(FileMode mode) {
    if (mode == FileMode::CLOSED) {
        ESP_LOGE(TAG, "File mode CLOSED has no mode-string for open()");
    }
    assert(mode != FileMode::CLOSED);

    switch (mode) {
        default:
        case FileMode::READ:
            return "r";
        case FileMode::APPEND:
            return "a";
        case FileMode::WRITE:
            return "w";
    }
}

bool StoragePositions::openFile(FileMode mode, bool create) {
    if (fileMode != mode) {
        if (fileMode != FileMode::CLOSED) {
            positionsFile.close();
        }
        positionsFile = sdCard->open(path, getModeStr(mode), create);
        fileMode = mode;
        if (!positionsFile) {
            ESP_LOGE(TAG, "Couldn't open file %s (%s)", path.c_str(), getModeStr(mode));
        }
    }
    return (bool)positionsFile;
}

void StoragePositions::createPositionsFromDir() {
    ESP_LOGI(TAG, "Building the positions file by searching the dir.");
    std::vector<NumberedFileNames> files = listMeasurementFiles(baseDir, sdCard, FILE_NAME);

    if (files.size() > 0) {
        ESP_LOGD(TAG, "We found some files.");
        // newDataStart is first file and first datapoint because we don't know anything
        newDataStart.filename = String(baseDir + "/") + files.front().name;
        newDataStart.index = 0;
        // currentWriteFile is latest file
        currentWriteFile = String(baseDir + "/") + files.back().name;
    } else {
        ESP_LOGD(TAG, "We found no files, setting defaults.");
        // There are no files yet, so set it as the first file that would be created
        char fname[MAX_NAME_LEN];
        int ret = snprintf(fname, MAX_NAME_LEN, SdMeasurementStorage::FNAME_PRINT_FMT, 0);
        ESP_LOGV(TAG, "snprintf'ing '%d' into fname with fmt '%s and n=%d. Returns %d. Result=%s",
                 0, SdMeasurementStorage::FNAME_PRINT_FMT, MAX_NAME_LEN, ret, fname);
        newDataStart.filename = String(baseDir + "/") + String(fname, ret);
        newDataStart.index = 0;
        currentWriteFile = String(baseDir + "/") + String(fname, ret);
    }
    ESP_LOGD(TAG, "currentWriteFile=%s, newDataStart.filename=%s, newDataStart.index=%u",
             currentWriteFile.c_str(), newDataStart.filename.c_str(), newDataStart.index);
}

void StoragePositions::readFromFile() {
    ESP_LOGD(TAG, "Loading positions from file.");
    openFile(FileMode::READ);
    positionsFile.seek(0, SeekSet);

    positionsFile.read((uint8_t*)fileBuf, 2 * RECORD_SIZE);

    size_t field = (size_t)FileFields::CURRENT_FILE;
    String fieldContent =
        String((const char*)&fileBuf[RECORD_SIZE + fieldPos[field]], FIELD_SIZES[field]);
    currentWriteFile = baseDir + "/" + fieldContent.substring(0, fieldContent.indexOf(' '));

    field = (size_t)FileFields::NEW_DATA_START_FILE;
    fieldContent = String((const char*)&fileBuf[RECORD_SIZE + fieldPos[field]], FIELD_SIZES[field]);
    newDataStart.filename = baseDir + "/" + fieldContent.substring(0, fieldContent.indexOf(' '));

    field = (size_t)FileFields::NEW_DATA_START_INDEX;
    fieldContent = String((const char*)&fileBuf[RECORD_SIZE + fieldPos[field]], FIELD_SIZES[field]);
    newDataStart.index = fieldContent.substring(0, fieldContent.indexOf(' ')).toInt();
    ESP_LOGD(TAG, "currentWriteFile=%s, newDataStart.filename=%s, newDataStart.index=%u",
             currentWriteFile.c_str(), newDataStart.filename.c_str(), newDataStart.index);
}

void StoragePositions::writeToFile() {
    ESP_LOGD(TAG, "Storing positions in file.");
    ESP_LOGD(TAG, "Building the header.");
    // build the header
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
        int ret = snprintf(fileBuf + fieldPos[i], FIELD_SIZES[i] + 1, "%-*.*s%c",
                           FIELD_SIZES[i] - 1, FIELD_SIZES[i] - 1, FIELD_KEYS[i], delim);
        ESP_LOGV(TAG, "snprintf'ing '%s' at idx=%d with n=%d. Returns %d.", FIELD_KEYS[i],
                 fieldPos[i], FIELD_SIZES[i], ret);
        ESP_LOGV(TAG, "header=%s", fileBuf);
        if (ret < 0) {
            // encoding error
            ESP_LOGE(TAG, "Encoding Error for snprintf on field %s. snprintf returns %d",
                     FIELD_KEYS[i], ret);
        } else if (ret >= FIELD_SIZES[i] + 1) {
            ESP_LOGW(TAG, "While building a record: Had to truncate field %s. snprintf returns %d",
                     FIELD_KEYS[i], ret);
        }
    }

    ESP_LOGD(TAG, "Building the content.");
    // and build the first record
    size_t field = (size_t)FileFields::CURRENT_FILE;
    int ret = snprintf(fileBuf + RECORD_SIZE + fieldPos[field], FIELD_SIZES[field] + 1, "%-*.*s%c",
                       FIELD_SIZES[field] - 1, FIELD_SIZES[field] - 1,
                       currentWriteFile.substring(currentWriteFile.lastIndexOf('/') + 1).c_str(),
                       FIELD_DELIM);
    ESP_LOGV(TAG, "snprintf'ing '%s' at idx=%d with n=%d. Returns %d.",
             currentWriteFile.substring(currentWriteFile.lastIndexOf('/') + 1).c_str(),
             RECORD_SIZE + fieldPos[field], FIELD_SIZES[field], ret);
    ESP_LOGV(TAG, "file=%s", fileBuf);
    if (ret < 0) {
        // encoding error
        ESP_LOGE(TAG, "Encoding Error for snprintf on field %s. snprintf returns %d",
                 FIELD_KEYS[field], ret);
    } else if (ret >= FIELD_SIZES[field] + 1) {
        ESP_LOGW(TAG, "While building a record: Had to truncate field %s. snprintf returns %d",
                 FIELD_KEYS[field], ret);
    }

    field = (size_t)FileFields::NEW_DATA_START_FILE;
    ret = snprintf(
        fileBuf + RECORD_SIZE + fieldPos[field], FIELD_SIZES[field] + 1, "%-*.*s%c",
        FIELD_SIZES[field] - 1, FIELD_SIZES[field] - 1,
        newDataStart.filename.substring(newDataStart.filename.lastIndexOf('/') + 1).c_str(),
        FIELD_DELIM);
    ESP_LOGV(TAG, "snprintf'ing '%s' at idx=%d with n=%d. Returns %d.",
             currentWriteFile.substring(currentWriteFile.lastIndexOf('/') + 1).c_str(),
             RECORD_SIZE + fieldPos[field], FIELD_SIZES[field], ret);
    ESP_LOGV(TAG, "file=%s", fileBuf);
    if (ret < 0) {
        // encoding error
        ESP_LOGE(TAG, "Encoding Error for snprintf on field %s. snprintf returns %d",
                 FIELD_KEYS[field], ret);
    } else if (ret >= FIELD_SIZES[field] + 1) {
        ESP_LOGW(TAG, "While building a record: Had to truncate field %s. snprintf returns %d",
                 FIELD_KEYS[field], ret);
    }

    field = (size_t)FileFields::NEW_DATA_START_INDEX;
    ret = snprintf(fileBuf + RECORD_SIZE + fieldPos[field], FIELD_SIZES[field] + 1, "%-*zu%c",
                   FIELD_SIZES[field] - 1, newDataStart.index, RECORD_DELIM);
    ESP_LOGV(TAG, "snprintf'ing '%d' at idx=%d with n=%d. Returns %d.", newDataStart.index,
             RECORD_SIZE + fieldPos[field], FIELD_SIZES[field], ret);
    ESP_LOGV(TAG, "file=%s", fileBuf);
    if (ret < 0) {
        // encoding error
        ESP_LOGE(TAG, "Encoding Error for snprintf on field %s. snprintf returns %d",
                 FIELD_KEYS[field], ret);
    } else if (ret >= FIELD_SIZES[field] + 1) {
        ESP_LOGW(TAG, "While building a record: Had to truncate field %s. snprintf returns %d",
                 FIELD_KEYS[field], ret);
    }

    ESP_LOGD(TAG, "Overwriting File.");
    openFile(FileMode::WRITE);
    positionsFile.seek(0, SeekSet);
    positionsFile.write((uint8_t*)fileBuf, 2 * RECORD_SIZE);
    positionsFile.flush();
}