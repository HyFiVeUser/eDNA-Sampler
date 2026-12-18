#pragma once
#include "config_structs.h"
#include <Arduino.h>

struct LayerMeta {
    const char* variant;
    uint32_t v_minor, v_fix;
    uint32_t batch;
    const ConfigLayer* ptr;
};

extern const LayerMeta LAYER_TABLE[];
extern const size_t LAYER_TABLE_LEN;