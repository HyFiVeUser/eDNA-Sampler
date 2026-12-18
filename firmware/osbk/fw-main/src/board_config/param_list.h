/*   ONE-LINE-PER-PARAM   (add more lines here, nowhere else)  */
#define PARAM_LIST                                       \
    X(bool, imcu_uart_rs485, true)                       \
    X(bool, has_rgb_led_driver, false)                   \
    X(bool, has_port_expander, false)                    \
                                                         \
    X(bool, leds_active_low, false)                      \
    X(TinyOpt<int>, pin_power_led, TinyOpt<int>())       \
    X(TinyOpt<int>, pin_status_led, TinyOpt<int>())      \
    X(TinyOpt<int>, pin_error_led, TinyOpt<int>())       \
    X(TinyOpt<int>, pin_reset_imcu, TinyOpt<int>())      \
    X(TinyOpt<int>, pin_action_btn, TinyOpt<int>())      \
                                                         \
    X(bool, has_rtc, false)                              \
    X(bool, use_rv8263c7, false)                         \
    X(bool, use_rv3028c7, false)                         \
    X(bool, has_poweroff_circuit, false)                 \
    X(TinyOpt<int>, pin_selfhold_gate, TinyOpt<int>())   \
    X(TinyOpt<int>, pin_selfhold_source, TinyOpt<int>()) \
    X(TinyOpt<int>, pin_rtc_clk, TinyOpt<int>())         \
    X(TinyOpt<int>, pin_rtc_interrupt, TinyOpt<int>())   \
                                                         \
    X(TinyOpt<int>, pin_nfc_gpo, TinyOpt<int>())         \
    X(TinyOpt<int>, pin_nfc_lpd, TinyOpt<int>())         \
                                                         \
    X(TinyOpt<int>, pin_imcu_bus_rx, TinyOpt<int>())     \
    X(TinyOpt<int>, pin_imcu_bus_tx, TinyOpt<int>())     \
    X(TinyOpt<int>, pin_imcu_bus_de, TinyOpt<int>())     \
                                                         \
    X(bool, has_sd_card, false)                          \
    X(bool, sd_card_use_spi, false)                      \
    X(TinyOpt<int>, pin_sd_card_sclk, TinyOpt<int>())    \
    X(TinyOpt<int>, pin_sd_card_cmd, TinyOpt<int>())     \
    X(TinyOpt<int>, pin_sd_card_d0, TinyOpt<int>())      \
    X(TinyOpt<int>, pin_sd_card_d1, TinyOpt<int>())      \
    X(TinyOpt<int>, pin_sd_card_d2, TinyOpt<int>())      \
    X(TinyOpt<int>, pin_sd_card_d3, TinyOpt<int>())
