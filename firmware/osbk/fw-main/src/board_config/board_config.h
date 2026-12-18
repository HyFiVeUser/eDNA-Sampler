#pragma once
#include <Arduino.h>
#include "esp_err.h"

#include "merge_layer.h"
#include "config_structs.h"
#include "config_catalog.h"

/* ---------- 32-bit ANY sentinel -------------------------------- */
static constexpr uint32_t ANY32 = 0xFFFFFFFFUL;

class BoardConfig {
   public:
    static BoardConfig& instance();
    esp_err_t init();

    const String& getVariant() const {
        return variant;
    }
    const uint32_t& getVersionMinor() const {
        return version_minor;
    }
    const uint32_t& getVersionFix() const {
        return version_fix;
    }
    const uint32_t& getBatch() const {
        return batch;
    }
    Config getParameters() const {
        return parameters;
    }

   private:
    BoardConfig() = default;

    esp_err_t readFlash();
    static inline bool versionOK(uint32_t Lm, uint32_t Lf, uint32_t Dm, uint32_t Df);
    Config buildConfig(const String variant, uint32_t minor, uint32_t fix, uint32_t batch);

    String variant;
    uint32_t version_minor;
    uint32_t version_fix;
    uint32_t batch;
    Config parameters;
};
