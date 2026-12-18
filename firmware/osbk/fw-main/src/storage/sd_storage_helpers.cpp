#include "sd_storage_helpers.h"

#include "sd_measurement_storage.h"

std::vector<NumberedFileNames> listMeasurementFiles(const String& path, fs::FS* sdCard,
                                                    const String& skip) {
    constexpr const char* TAG = "SdStorageHelpers";
    File dir = sdCard->open(path);
    bool isDir = false;
    // skip directories, we only want files
    String filename = dir.getNextFileName(&isDir);
    ESP_LOGD(TAG, "Searching %s:", path.c_str());
    std::vector<NumberedFileNames> files;
    // read every file
    while (filename != "") {
        // skip the positions file itself
        ESP_LOGV(TAG, "File '%s'", filename.c_str());
        if (filename.substring(filename.lastIndexOf('/')).equals(skip)) {
            ESP_LOGV(TAG, "skip.");
            filename = dir.getNextFileName(&isDir);
            continue;
        }
        // stop if size of fittingFiles array is reached
        if (files.size() >= MAX_FILES) {
            ESP_LOGE(TAG, "Too many Files in directory %s", path.c_str());
            break;
        }
        // put the filename and filetime in the array
        NumberedFileNames tmp;
        strncpy(
            tmp.name,
            filename.substring(filename.lastIndexOf('/') + 1, filename.lastIndexOf('.')).c_str(),
            MAX_NAME_LEN);
        int ret = sscanf(tmp.name, SdMeasurementStorage::FNAME_SCAN_FMT, &tmp.num);
        if (ret != 1) {
            // if we cant parse filenumber skip it
            ESP_LOGE(TAG, "Couldn't parse number from filename %s.", tmp.name);
            filename = dir.getNextFileName(&isDir);
            continue;
        }
        ESP_LOGV(TAG, "Has number %d.", tmp.num);
        files.push_back(std::move(tmp));
        filename = dir.getNextFileName(&isDir);
    }
    ESP_LOGD(TAG, "totalFileCount = %d", files.size());

    // sort the files by number
    auto compare = [](const NumberedFileNames& first, const NumberedFileNames& second) {
        return first.num <= second.num;
    };
    std::sort(files.begin(), files.end(), compare);

    // list the files for debugging
    for (NumberedFileNames f : files) {
        ESP_LOGD(TAG, "  %s", f.name);
    }
    dir.close();
    return files;
}