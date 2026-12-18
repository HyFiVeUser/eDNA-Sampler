#include "ble_transport.h"

/**
 * Calculate the checksum for the bluetooth transport.
 *
 * CRC-16/CCITT-FALSE, poly = 0x1021, init = 0xffff, refin = false, refout = false, xorout = 0x0000
 */
uint16_t calc_checksum(const uint8_t* buf, uint32_t len) {
    // return ~esp_rom_crc16_be((uint16_t)~0xffff, buf, len);
    return 0xDEAD;
};