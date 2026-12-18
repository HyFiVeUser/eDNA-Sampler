#ifndef SD_MEASUREMENT_STORAGE
#define SD_MEASUREMENT_STORAGE
/*
 * Includes
 */

#include <Arduino.h>
#include <ArduinoJson.h>
#include <SD.h>
#include <FS.h>
#include <SPI.h>

#include "utilities.h"
#include "sd_measurement_types.h"
#include "timestamp_helper.h"
#include "sd_storage_positions.h"
#include "measurement_file_csv.h"
#include "config-model/sensor_parameter.h"

/*
 * Constants
 */

constexpr bool ARCHIVE_INSTEAD_OF_DELETE_FILES = true;

/*
 * Structs
 */

/** for listing filenames and their corresponding unixtime in order to sort them easily */
typedef struct fileTimeInfo_s {
    /** the name of the file */
    String filename;
    /** and the corresponding time */
    time_t time;
} fileTimeInfo_t;

/*
 * Class definition
 */

/**
 * The class handling the storing and retrieval of measurements in the file structure.
 */
class SdMeasurementStorage {
   public:
    static constexpr const char* FNAME_SCAN_FMT = "data%3u";
    static constexpr const char* FNAME_PRINT_FMT = "data%03u";
    bool begin(const char* dir, const std::vector<SensorParameter>& params, fs::FS* sd);
    void stop();
    void setParameters(const std::vector<SensorParameter> params);
    bool storeMeasurement(JsonDocument& measurement);
    measurement_count_response_t countMeasurements(const measurement_count_request_t& request);
    bool getMeasurements(measurements_response_t* response, char* buf, size_t buf_size,
                         const measurements_request_t& request);
    void markAsSent(mark_sent_request_t& request);
    void clear();

   private:
    static constexpr const char* TAG = "SdMeasurementStorage";

    static constexpr const char* ARCHIVE_DNAME_PRINT_FMT = "/arch%04hu";
    static constexpr const char* ARCHIVE_DNAME_SCAN_FMT = "/arch%4hu";
    static constexpr const uint16_t MAX_ARCH_NUM = 9999;

    struct TransmissionStatus {
        // from the last request wether all or only new
        bool includeOld;
        // the next index (over all the [or all the new] datapoints) that should be getting
        // requested next
        uint64_t startIndexTotal;
        // the file this next datapoint is in
        char filename[8];
        // the position in filename that the next datapoint to be requested is in
        size_t indexInFile;
    };
    String baseDir;
    fs::FS* sdCard;
    // current paramUuids from config
    std::vector<SensorParameter> parameters = std::vector<SensorParameter>();

    StoragePositions positions;
    MeasurementFileCsv file;
    MeasurementFileCsv readFile;
    TransmissionStatus transmitStatus;

    uint64_t newCount;
    uint64_t totalCount;

    String stripToFilename(const String& path);
    void stripToFilename(char* dest, size_t n, const String& path);
    String buildPath(const char* filename);
    int parseFileNum(const char* filename);
    int parseFileNum(const String& filename);
    int buildFileName(char* dest, size_t n, size_t filenum);
    bool createDirIfNotPresent(const char* dirname);
    void deleteAllFiles(const char* path);
    void copyFile(File& dst, File& src);
    void saveOldConfiguration();
    void archive();
    void initCount();
    void resetTransmitStatus();
};

#endif