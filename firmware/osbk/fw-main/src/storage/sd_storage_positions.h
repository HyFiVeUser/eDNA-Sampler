#ifndef SD_STORAGE_POSITIONS_H
#define SD_STORAGE_POSITIONS_H

#include <Arduino.h>
#include <SD.h>
#include <FS.h>

#include "file_mode.h"

struct DataPosition {
    String filename;
    size_t index;
};

class StoragePositions {
   public:
    static constexpr const char* FILE_NAME = "/positions.csv";

    StoragePositions() {
        initFieldPositions();
    };

    ~StoragePositions() {
        positionsFile.close();
    };

    void begin(const String& measurementsDir, fs::FS* sd);

    String getCurrentWriteFile();
    void setCurrentWriteFile(const String& path);

    DataPosition getNewDataStart();
    void setNewDataStart(const DataPosition& pos);

    void close();

   private:
    enum class FileFields {
        CURRENT_FILE,
        NEW_DATA_START_FILE,
        NEW_DATA_START_INDEX
    };
    static constexpr size_t NUM_FIELDS = 3;
    static constexpr const char* FIELD_KEYS[NUM_FIELDS] = {"current_file", "new_data_start_file",
                                                           "new_data_start_index"};

    static constexpr const int FIELD_SIZES[NUM_FIELDS] = {
        // including field and record separator
        12,
        12,
        11,
    };

    static constexpr size_t RECORD_SIZE = FIELD_SIZES[0] + FIELD_SIZES[1] + FIELD_SIZES[2];

    static int fieldPos[NUM_FIELDS];
    static bool fieldPosInitialised;

    static constexpr char FIELD_DELIM = ',';
    static constexpr char RECORD_DELIM = '\n';

    static constexpr const char* TAG = "StoragePositions";

    char fileBuf[2 * RECORD_SIZE + 1];

    String path;
    String baseDir;
    fs::FS* sdCard;
    File positionsFile;
    FileMode fileMode = FileMode::CLOSED;

    String currentWriteFile = "";
    DataPosition newDataStart = {};

    static void initFieldPositions();

    bool openFile(FileMode mode, bool create = false);
    const char* getModeStr(FileMode mode);
    void createPositionsFromDir();
    void readFromFile();
    void writeToFile();
};

#endif