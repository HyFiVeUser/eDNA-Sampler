#pragma once
#include "../../config_structs.h"

extern const ConfigLayer LAYER_EXAMPLE;
const ConfigLayer LAYER_EXAMPLE = {
    .imcu_uart_rs485 = TinyOpt<bool>(false),
};