# BT APP Binary Transport Protocol

This transport protocol is used by the Config and Collected-Data BLE services to transfer request/response messages in chunks.

## Packet Layout

```text
+-------------------+--------------------+
| metadata          | metadata           |
+-------------------+--------------------+
+-------------------+--------------------+
| total_num_packets | whole_pkt_checksum |
+-------------------+--------------------+
+-------------------+--------------------+
| offset: 0-1       | offset: 2-3        |
+-------------------+--------------------+
```

```text
+-------------+-------------+--------------+----------------------------------+
| chunk       | chunk       | chunk        | chunk                            |
+-------------+-------------+--------------+----------------------------------+
| index       | checksum    | payload_size | payload[CHARACTERISTIC_LENGTH-10]|
+-------------+-------------+--------------+----------------------------------+
| offset: 4-5 | offset: 6-7 | offset: 8-9  | offset: 10...                    |
+-------------+-------------+--------------+----------------------------------+
```

## Field Descriptions

### `total_num_packets` (offset: 0-1)
* Type: uint16_t
* Purpose: total number of packets for the complete message.
* Size: 2 bytes

### `whole_packet_checksum` (offset: 2-3)
* Type: uint16_t
* Purpose: checksum of the complete message payload.
* Size: 2 bytes
* Notes: currently returns `0xDEAD` (placeholder, could be CRC16. ESP32 has loouk-up-tables).

### `index` (offset: 4-5)
* Type: uint16_t
* Purpose: zero-based index of this chunk (`0 .. total_num_packets - 1`).
* Size: 2 bytes

### `checksum` (offset: 6-7)
* Type: uint16_t
* Purpose: checksum of this chunk payload only.
* Size: 2 bytes
* Notes: currently returns `0xDEAD` (placeholder, could be CRC16. ESP32 has loouk-up-tables).

### `payload_size` (offset: 8-9)
* Type: uint16_t
* Purpose: number of valid bytes in `payload`.
* Size: 2 bytes
* Notes:
  * Must be `<= packet_size - 10` for the packet currently sent.
  * Receiver validates this against actual incoming byte length (`10 + payload_size` minimum).

### `payload` (offset: 10...)
* Type: uint8_t[]
* Purpose: raw payload bytes for this chunk.
* Size: up to `CHARACTERISTIC_LENGTH - 10` in memory (`512 - 10 = 502`).
* Notes: only the first `payload_size` bytes are relevant.

## Dynamic Packet Size (MTU-based)

Incoming and outgoing packets can be shorter than the in-memory struct size.

### Incoming (app -> firmware)
* Firmware accepts variable-length packets:
  * minimum: `10` bytes header
  * required: at least `10 + payload_size` bytes
  * maximum: `CHARACTERISTIC_LENGTH` (`512`)

### Outgoing (firmware -> app)
* Firmware derives transmit packet size from negotiated MTU:
  * ATT payload max = `MTU - 3`
  * packet size = `min(MTU - 3, CHARACTERISTIC_LENGTH)`

## Constants in firmware
* `CHARACTERISTIC_LENGTH = 512`
* header size = `10` bytes (`5 * uint16_t`)
