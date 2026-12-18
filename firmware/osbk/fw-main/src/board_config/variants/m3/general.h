#pragma once
#include "../../config_structs.h"

extern const ConfigLayer LAYER_M3;
const ConfigLayer LAYER_M3 = {
    .has_port_expander = false,
    .leds_active_low = false,
    .pin_power_led = TinyOpt<int>(15),
    .pin_status_led = TinyOpt<int>(6),
    .pin_error_led = TinyOpt<int>(3),
    .pin_reset_imcu = TinyOpt<int>(40),
    .has_rtc = true,
    .use_rv3028c7 = true,
    .has_poweroff_circuit = true,
    .pin_selfhold_source = TinyOpt<int>(8),
    .pin_rtc_clk = TinyOpt<int>(7),
    .pin_nfc_gpo = TinyOpt<int>(1),
    .pin_nfc_lpd = TinyOpt<int>(2),
    .pin_imcu_bus_rx = TinyOpt<int>(44),
    .pin_imcu_bus_tx = TinyOpt<int>(43),
    .pin_imcu_bus_de = TinyOpt<int>(41),
    .has_sd_card = true,
    .sd_card_use_spi = false,
    .pin_sd_card_sclk = TinyOpt<int>(39),
    .pin_sd_card_cmd = TinyOpt<int>(42),
    .pin_sd_card_d0 = TinyOpt<int>(38),
    .pin_sd_card_d1 = TinyOpt<int>(45),
    .pin_sd_card_d2 = TinyOpt<int>(48),
    .pin_sd_card_d3 = TinyOpt<int>(47),
};