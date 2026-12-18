#pragma once
#include "../../config_structs.h"

extern const ConfigLayer LAYER_M2;
const ConfigLayer LAYER_M2 = {
    .has_port_expander = false,
    .leds_active_low = true,
    .pin_status_led = TinyOpt<int>(19),
    .pin_reset_imcu = TinyOpt<int>(18),
    .pin_nfc_gpo = TinyOpt<int>(22),
    .pin_nfc_lpd = TinyOpt<int>(25),
    .pin_imcu_bus_rx = TinyOpt<int>(36),
    .pin_imcu_bus_tx = TinyOpt<int>(33),
    .pin_imcu_bus_de = TinyOpt<int>(26),
    .has_sd_card = true,
    .sd_card_use_spi = true,
    .pin_sd_card_sclk = TinyOpt<int>(14),
    .pin_sd_card_cmd = TinyOpt<int>(15),
    .pin_sd_card_d0 = TinyOpt<int>(2),
};