#include <main.h>
#include "board_config.h"
#include "nvs_flash.h"
#include "esp_log.h"

static const char* ESP_LOG_TAG = "BoardConfig";
static const char* PARTITION = "board_id";  // label from partition table
static const char* NS = "board_id";         // namespace from CSV
static const char* KEY_VARIANT = "variant";
static const char* KEY_VERSION_MINOR = "version_minor";
static const char* KEY_VERSION_FIX = "version_fix";
static const char* KEY_BATCH = "batch";

BoardConfig& BoardConfig::instance() {
    static BoardConfig self;
    return self;
}

esp_err_t BoardConfig::init() {
    esp_err_t err = readFlash();
    parameters = buildConfig(variant, version_minor, version_fix, batch);
    return err;
}

esp_err_t BoardConfig::readFlash() {
    // Initialise default NVS (required by many IDF components)
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ESP_ERROR_CHECK(nvs_flash_init());
    }

    /* register the dedicated partition so NVS knows about it */
    err = nvs_flash_init_partition(PARTITION);
    ESP_ERROR_CHECK(err);

    // Open dedicated read-only partition
    nvs_handle_t partition;
    err = nvs_open_from_partition(PARTITION, NS, NVS_READONLY, &partition);
    if (err != ESP_OK) {
        ESP_LOGE(ESP_LOG_TAG, "Unable to open board_id partition (%s)", esp_err_to_name(err));
        return err;
    }

    size_t required_size = 0;  // Variable to hold the required size of the string
    err =
        nvs_get_str(partition, KEY_VARIANT, nullptr, &required_size);  // Get the size of the string
    if (err == ESP_OK) {
        char variant_buffer[required_size];
        err = nvs_get_str(partition, KEY_VARIANT, variant_buffer,
                          &required_size);  // Retrieve the string
        if (err == ESP_OK) {
            variant = String(variant_buffer);  // Store the string in the variant member
        } else {
            ESP_LOGE(ESP_LOG_TAG, "Unable to read variant from board_id partition (%s)",
                     esp_err_to_name(err));
        }
    } else {
        ESP_LOGE(ESP_LOG_TAG, "Failed to get size of variant string (%s)", esp_err_to_name(err));
    }

    err = nvs_get_u32(partition, KEY_VERSION_MINOR, &version_minor);
    if (err != ESP_OK) {
        ESP_LOGI(ESP_LOG_TAG, "Unable to read version_minor from board_id partition (%s)",
                 esp_err_to_name(err));
    }
    err = nvs_get_u32(partition, KEY_VERSION_FIX, &version_fix);
    if (err != ESP_OK) {
        ESP_LOGI(ESP_LOG_TAG, "Unable to read version_fix from board_id partition (%s)",
                 esp_err_to_name(err));
    }
    err = nvs_get_u32(partition, KEY_BATCH, &batch);
    if (err != ESP_OK) {
        ESP_LOGI(ESP_LOG_TAG, "Unable to read batch from board_id partition (%s)",
                 esp_err_to_name(err));
    }

    nvs_close(partition);
    return err;
}

/* call once at boot -------------------------------------------- */
Config BoardConfig::buildConfig(const String variant, uint32_t minor, uint32_t fix, uint32_t batch) {
    Config config = {};
    TinyOpt<LayerMeta> substitute_version_layer_opt;

    for (size_t i = 0; i < LAYER_TABLE_LEN; ++i) {
        LayerMeta meta;
        memcpy_P(&meta, &LAYER_TABLE[i], sizeof meta);
        if (strcmp(variant.c_str(), meta.variant) != 0)
            continue;
        if (((meta.v_minor != minor) || (meta.v_fix != fix)) &&
            (meta.v_minor != ANY32 || meta.v_fix != ANY32))
            continue;
        if (meta.batch != ANY32 && meta.batch != batch)
            continue;

        ConfigLayer lay;
        memcpy_P(&lay, meta.ptr, sizeof lay);
        applyLayer(config, lay);
    }
    return config;
}