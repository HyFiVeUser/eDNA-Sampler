#ifndef PROFILE_DATA_UPLOAD_H
#define PROFILE_DATA_UPLOAD_H

/**
 * Usage:
 * - disable as many logs in the upload process as possible
 * - save the times at the steps listed in CountRequestTimes and MeasurementRequestTimes in
 * the *Temp variables like so:
 *
 *     duProfiler.measTemp.sdRespondingWithMeasurements = millis(); // for measurement chunks
 *
 * or
 *
 *     duProfiler.countTemp.sdRespondingCount = millis(); // for count requests
 *
 * - Then save the times after the request is completed with:
 *
 *     duProfiler.saveChunkResult(); // several chunk-times are saved in an array
 *
 * or
 *
 *     duProfiler.saveCountResult(); // only times for one count request can be saved
 *
 * - After the transmission is completed you can save the results to csv-files like so:
 *
 *     duProfiler.saveDetailedResults(&SD);
 *
 * - Make sure that you protect the sdcard access from colliding with other accesses.
 *
 */
#include <Arduino.h>
#include <math.h>
#include <SD.h>
#include <FS.h>

#define MEAS_RECORD_PARAM_LIST(idx, s)                                                            \
    (idx), (s).btReceiveCallback, (s).btTaskProcessStart, (s).btTaskParsingComplete,              \
        (s).btRequestingSdTask, (s).sdReceivedRequest, (s).sdFoundLocation, (s).sdOpenedFile,     \
        (s).sdSeekedInFile, (s).sdCheckedNewline, (s).sdStartingLastRead, (s).sdFinishedLastRead, \
        (s).sdFinishedJsonConversion, (s).sdParsedAllMeasurements,                                \
        (s).sdRespondingWithMeasurements, (s).btGotResponse, (s).btSendingResponseDone
#define COUNT_RECORD_PARAM_LIST(s)                                                               \
    (s).btReceiveCallback, (s).btTaskProcessStart, (s).btTaskParsingComplete,                    \
        (s).btRequestingSdTask, (s).sdReceivedRequest, (s).sdRespondingCount, (s).btGotResponse, \
        (s).btSendingResponseDone

struct ProfileDataUpload {
    static constexpr size_t MEAS_RECORD_MAX = 17 * 21;
    static constexpr const char* MEAS_HEADER =
        "CHUNK,btReceiveCallback,btTaskProcessStart,btTaskParsingComplete,btRequestingSdTask,"
        "sdReceivedRequest,sdFoundLocation,sdOpenedFile,sdSeekedInFile,sdCheckedNewline,"
        "sdStartingLastRead,sdFinishedLastRead,sdFinishedJsonConversion,sdParsedAllMeasuremen,"
        "sdRespondingWithMeasu,btGotResponse,"
        "btSendingResponseDone\n";
    static constexpr const char* MEAS_RECORD_FMT =
        "%zd,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu\n";

    static constexpr size_t COUNT_RECORD_MAX = 128;
    static constexpr const char* COUNT_HEADER =
        "btReceiveCallback,btTaskProcessStart,btTaskParsingComplete,btRequestingSdTask,"
        "sdReceivedRequest,sdRespondingCount,btGotResponse,btSendingResponseDone\n";
    static constexpr const char* COUNT_RECORD_FMT = "%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu\n";
    struct CountRequestTimes {
        unsigned long btReceiveCallback = 0;
        unsigned long btTaskProcessStart = 0;
        unsigned long btTaskParsingComplete = 0;
        unsigned long btRequestingSdTask = 0;
        unsigned long sdReceivedRequest = 0;
        unsigned long sdRespondingCount = 0;
        unsigned long btGotResponse = 0;
        unsigned long btSendingResponseDone = 0;
    };

    struct MeasurementRequestTimes {
        unsigned long btReceiveCallback = 0;
        unsigned long btTaskProcessStart = 0;
        unsigned long btTaskParsingComplete = 0;
        unsigned long btRequestingSdTask = 0;
        unsigned long sdReceivedRequest = 0;
        unsigned long sdFoundLocation = 0;
        unsigned long sdOpenedFile = 0;
        unsigned long sdSeekedInFile = 0;
        unsigned long sdCheckedNewline = 0;
        unsigned long sdStartingLastRead = 0;
        unsigned long sdFinishedLastRead = 0;
        unsigned long sdFinishedJsonConversion = 0;
        unsigned long sdParsedAllMeasurements = 0;
        unsigned long sdRespondingWithMeasurements = 0;
        unsigned long btGotResponse = 0;
        unsigned long btSendingResponseDone = 0;
    };

    CountRequestTimes countTemp;
    CountRequestTimes countTimes;

    MeasurementRequestTimes measTemp;
    static constexpr size_t MEAS_TIMES_SIZE = 128;
    MeasurementRequestTimes measTimes[MEAS_TIMES_SIZE];
    size_t measTimesIdx;

    size_t fileIdx;

    void saveCountResult() {
        countTimes = countTemp;
    }

    void saveChunkResult() {
        if (measTimesIdx < MEAS_TIMES_SIZE) {
            measTimes[measTimesIdx++] = measTemp;
            measTemp = {};
        }
    }

    void printCountResult() {
        ESP_LOGI("profile_data_upload", "Count-request took %lums.",
                 countTimes.btSendingResponseDone - countTimes.btReceiveCallback);
    }

    void printMeasurementsResult() {
        unsigned long min, max;
        max = measTimes[0].btSendingResponseDone - measTimes[0].btReceiveCallback;
        min = max;
        float avg = 0.0f;
        for (size_t i = 0; i < measTimesIdx; i++) {
            unsigned long chunkTime =
                measTimes[i].btSendingResponseDone - measTimes[i].btReceiveCallback;
            min = std::min(min, chunkTime);
            max = std::max(max, chunkTime);
            avg += (float)chunkTime / (float)measTimesIdx;
        }

        ESP_LOGI("profile_data_upload",
                 "Measurement chunks took %fms on avg (max=%lums, min=%lums).", avg, max, min);
    }

    void reset() {
        countTimes = {};
        measTemp = {};
        for (int i = 0; i < MEAS_TIMES_SIZE; i++) {
            measTimes[i] = {};
        }
        measTimesIdx = 0;
    }

    void saveDetailedResults(fs::FS* sdcard) {
        char fname[16];
        snprintf(fname, 16, "/chnks%03u.csv", fileIdx);
        File f = sdcard->open(fname, "w", true);

        f.print(MEAS_HEADER);
        for (int i = 0; i < measTimesIdx; i++) {
            char record[MEAS_RECORD_MAX];
            int len = snprintf(record, MEAS_RECORD_MAX, MEAS_RECORD_FMT,
                               MEAS_RECORD_PARAM_LIST(i, measTimes[i]));
            if (len > 0) {
                f.print(record);
            } else {
                ESP_LOGW("profile_data_upload", "snprintf returned %d", len);
            }
        }
        f.flush();
        f.close();

        snprintf(fname, 16, "/count%03u.csv", fileIdx++);
        f = sdcard->open(fname, "w", true);

        f.print(COUNT_HEADER);
        char record[COUNT_RECORD_MAX];
        int len = snprintf(record, COUNT_RECORD_MAX, COUNT_RECORD_FMT,
                           COUNT_RECORD_PARAM_LIST(countTimes));
        if (len > 0) {
            f.print(record);
        } else {
            ESP_LOGW("profile_data_upload", "snprintf returned %d", len);
        }
        f.flush();
        f.close();
    }
};

extern ProfileDataUpload duProfiler;
#endif