#pragma once
#include "../../config_structs.h"

extern const ConfigLayer LAYER_PURPLE;
const ConfigLayer LAYER_PURPLE = {
    .imcu_uart_rs485 = TinyOpt<bool>(false),
    .has_rgb_led_driver = true,
    .has_port_expander = true,
    .leds_active_low = true,
    .pin_status_led = TinyOpt<int>(1000),
    .pin_reset_imcu = TinyOpt<int>(1001),
    .pin_action_btn = TinyOpt<int>(1004),
    .has_rtc = true,
    .use_rv8263c7 = true,
    .has_poweroff_circuit = true,
    .pin_selfhold_gate = TinyOpt<int>(1002),
    .pin_selfhold_source = TinyOpt<int>(1003),
    .pin_rtc_clk = TinyOpt<int>(1007),
    .pin_nfc_gpo = TinyOpt<int>(1006),
    .pin_imcu_bus_rx = TinyOpt<int>(36),
    .pin_imcu_bus_tx = TinyOpt<int>(33),
    .has_sd_card = true,
    .sd_card_use_spi = true,
    .pin_sd_card_sclk = TinyOpt<int>(14),
    .pin_sd_card_cmd = TinyOpt<int>(15),
    .pin_sd_card_d0 = TinyOpt<int>(2),
};