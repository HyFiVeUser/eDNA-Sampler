#pragma once
#include "../../../config_structs.h"

extern const ConfigLayer LAYER_EXAMPLE_V1_3_BATCH1;
const ConfigLayer LAYER_EXAMPLE_V1_3_BATCH1 = {
    .imcu_uart_rs485 = TinyOpt<bool>(false),
};