#pragma once
#include "../../config_structs.h"

extern const ConfigLayer LAYER_M1;
const ConfigLayer LAYER_M1 = {
    .has_port_expander = false,
    .leds_active_low = true,
    .pin_status_led = TinyOpt<int>(19),
    .pin_reset_imcu = TinyOpt<int>(18),
    .pin_nfc_gpo = TinyOpt<int>(22),
    .pin_nfc_lpd = TinyOpt<int>(25),
    .pin_imcu_bus_rx = TinyOpt<int>(36),
    .pin_imcu_bus_tx = TinyOpt<int>(33),
    .pin_imcu_bus_de = TinyOpt<int>(26),
    .has_sd_card = false,
};