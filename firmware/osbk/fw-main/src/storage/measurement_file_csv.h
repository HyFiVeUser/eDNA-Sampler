#ifndef MEASUREMENT_FILE
#define MEASUREMENT_FILE

/*
 * Includes
 */

#include <Arduino.h>
#include <ArduinoJson.h>
#include <SD.h>
#include <FS.h>
#include <vector>

#include "file_mode.h"
#include "utilities.h"
#include "config-model/sensor_parameter.h"

/*
 * Class definition
 */

/**
 * The class handling the csv format inside a file for storing measurements.
 */
class MeasurementFileCsv {
   private:
    static constexpr const char* TAG = "MeasurementFileCsv";

    // the fields that should be contained in a record
    enum class MeasurementFields {
        TIMESTAMP,
        PARAM_ID,
        LAT,
        LNG,
        NVALUE,
        SVALUE,
    };

    // how big a single file of  measurements can be on a FAT-filesystem
    static constexpr size_t MAX_FILE_SIZE = UINT_MAX;  // 4GiB - 1

    static constexpr int NUM_FIELDS = 6;
    static constexpr const char* FIELD_KEYS[NUM_FIELDS] = {
        "timestamp", "id", "lat", "lng", "nvalue", "svalue",
    };

    static constexpr const int FIELD_SIZES[NUM_FIELDS] = {
        // including field and record separator
        28, 6, 13, 14, 21, 129,
    };

    static constexpr size_t RECORD_SIZE = FIELD_SIZES[0] + FIELD_SIZES[1] + FIELD_SIZES[2] +
                                          FIELD_SIZES[3] + FIELD_SIZES[4] + FIELD_SIZES[5];

    static int fieldPos[NUM_FIELDS];
    static bool fieldPosInitialised;

    static constexpr char FIELD_DELIM = ',';
    static constexpr char RECORD_DELIM = '\n';

    File file;
    String path;
    FileMode mode;
    fs::FS* sdCard;

    char readBuf[60 * RECORD_SIZE];

    void startFile();
    static void initFieldPositions();

   public:
    static constexpr size_t MAX_MEASUREMENTS_PER_FILE = MAX_FILE_SIZE / RECORD_SIZE - 1;

    MeasurementFileCsv() : mode(FileMode::CLOSED) {
        initFieldPositions();
    };
    ~MeasurementFileCsv() {
        close();
    }
    void begin(const String& _path, fs::FS* _sd, bool create = false);
    void changeFile(const String& _path, bool create = false);
    String getPath();
    int writeMeasurement(JsonDocument& measurement, bool newFile = false);
    int countMeasurementsInFile();
    int retrieveMeasurementsFromFile(JsonDocument* measurementsDest, size_t idxFirstMeasurement,
                                     size_t numMeasurements, std::vector<SensorParameter> params);
    void close();
};
#endif