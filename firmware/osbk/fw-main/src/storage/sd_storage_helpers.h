#ifndef SD_STORAGE_HELPERS_H
#define SD_STORAGE_HELPERS_H

#include <Arduino.h>
#include <vector>
#include <SD.h>
#include <FS.h>

constexpr size_t MAX_NAME_LEN = 8;  // 8 characters name without extension
constexpr size_t MAX_FILES = 256;   // 1TiB of 4GiB files should be enough

struct NumberedFileNames {
    size_t num;
    char name[MAX_NAME_LEN];
};

std::vector<NumberedFileNames> listMeasurementFiles(const String& path, fs::FS* sdCard,
                                                    const String& skip);
#endif