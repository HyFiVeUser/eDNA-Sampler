#ifndef BLE_TRANSPORT_H
#define BLE_TRANSPORT_H

#include <Arduino.h>
#include <NimBLEDevice.h>
#include <esp_rom_crc.h>
#include <algorithm>
#include <string>

uint16_t calc_checksum(const uint8_t* buf, uint32_t len);

// max values for dynamic packet size with mtu
constexpr uint16_t CHARACTERISTIC_LENGTH = 512;
constexpr uint16_t DEFAULT_ATT_MTU = 23;

// packet definition
constexpr size_t TRANSFER_PACKET_HEADER_SIZE = 5 * sizeof(uint16_t);
struct Transfer_Packet_t {
    struct metadata_t {
        uint16_t total_num_packets = {};
        uint16_t whole_packet_checksum = {};
    } __packed metadata = {};
    struct chunk_t {
        uint16_t index = {};
        uint16_t checksum = {};
        uint16_t payload_size = {};
        uint8_t payload[CHARACTERISTIC_LENGTH - TRANSFER_PACKET_HEADER_SIZE] = {};
    } __packed chunk = {};
} __packed;

struct Transfer_Packet_Receiver {
    // app client can send full packet or short packet (10-byte header + payload_size bytes).
    uint16_t chunks_received = 0;
    String whole_content;

    enum class Transfer_Status : uint8_t {
        Error_Detected = 0,
        Running,
        Finished
    };

    void Reset() {
        chunks_received = 0;
        whole_content.clear();
    }

    static bool Parse_Packet_Bytes(const uint8_t* data, size_t len, Transfer_Packet_t* out_packet) {
        constexpr size_t header_len = 5 * sizeof(uint16_t);
        if (data == nullptr || out_packet == nullptr || len < header_len ||
            len > CHARACTERISTIC_LENGTH) {
            return false;
        }

        Transfer_Packet_t parsed_packet = {};
        memcpy(&parsed_packet, data, std::min(len, sizeof(parsed_packet)));

        if (parsed_packet.metadata.total_num_packets == 0 ||
            parsed_packet.chunk.payload_size > sizeof(parsed_packet.chunk.payload)) {
            return false;
        }

        // The buffer may be smaller than CHARACTERISTIC_LENGTH, but must still contain
        // all payload bytes announced in payload_size.
        if (len < header_len + parsed_packet.chunk.payload_size) {
            return false;
        }

        *out_packet = parsed_packet;
        return true;
    }

    Transfer_Status Process_incoming_Bytes(const uint8_t* data, size_t len) {
        Transfer_Packet_t parsed_packet = {};
        if (!Parse_Packet_Bytes(data, len, &parsed_packet)) {
            Serial.println("Incoming Packet parse failed. Abort\n");
            Reset();
            return Transfer_Status::Error_Detected;
        }
        return Process_incoming_Packet(parsed_packet);
    }

    Transfer_Status Process_incoming_Packet(const Transfer_Packet_t& single_packet) {
        // check payload size is good
        if (single_packet.metadata.total_num_packets == 0 ||
            single_packet.chunk.payload_size > sizeof(single_packet.chunk.payload)) {
            Reset();
            return Transfer_Status::Error_Detected;
        }
        // check checksum
        const uint16_t chunk_check =
            calc_checksum((uint8_t*)single_packet.chunk.payload, single_packet.chunk.payload_size);
        uint8_t payload_copy[sizeof single_packet.chunk.payload];
        for (int i = 0; i < sizeof single_packet.chunk.payload; i++) {
            payload_copy[i] =
                single_packet.chunk.payload[i] != 0x00 ? single_packet.chunk.payload[i] : '.';
        }
        ESP_LOGI("Transfer_Packet_Receiver",
                 "Received packet n=%d:\n"
                 "total_num_packets=%d\n"
                 "whole_packet_checksum=%d\n"
                 "index=%d\n"
                 "checksum=%d\n"
                 "payload_size=%d\n"
                 "payload(0x00 replaced with .)=%.*s\n",
                 chunks_received, single_packet.metadata.total_num_packets,
                 single_packet.metadata.whole_packet_checksum, single_packet.chunk.index,
                 single_packet.chunk.checksum, single_packet.chunk.payload_size,
                 single_packet.chunk.payload_size, payload_copy);
        const bool chunk_valid =
            (single_packet.chunk.index < single_packet.metadata.total_num_packets) and
            (single_packet.chunk.checksum == chunk_check) and
            (single_packet.chunk.index == chunks_received);

        if (!chunk_valid) {
            Serial.println("Incoming Packet Chunk not valid. Abort\n");
            Reset();
            return Transfer_Status::Error_Detected;
        }

        chunks_received += 1;

        // use payload_size number of bytes but make sure its not more than the buffer has
        uint16_t len = std::min(single_packet.chunk.payload_size,
                                (uint16_t)sizeof(single_packet.chunk.payload));
        whole_content.concat(single_packet.chunk.payload, len);

        const bool all_packets = (chunks_received == single_packet.metadata.total_num_packets);
        const bool checksum_matches =
            (single_packet.metadata.whole_packet_checksum ==
             calc_checksum((uint8_t*)whole_content.c_str(), whole_content.length()));

        if (!all_packets) {
            // transfer still in progress
            return Transfer_Status::Running;
        } else if (checksum_matches) {
            // transfer finished and checksum matches
            return Transfer_Status::Finished;
        } else {
            // transfer finished but checksum mismatch
            Reset();
            return Transfer_Status::Error_Detected;
        }
    }
};

namespace BleTransmit {
static uint16_t getTransmitPacketSizeFromMtu(uint16_t mtu) {
    // ATT header without long characteristics is 3 bytes
    const uint16_t att_payload_max = mtu > 3 ? (mtu - 3) : 0;

    // limit is either mtu - 3 or max characteristic length
    const uint16_t capped = std::min(att_payload_max, CHARACTERISTIC_LENGTH);

    // min size
    const uint16_t min_valid_packet_size = (uint16_t)TRANSFER_PACKET_HEADER_SIZE + 1;

    return std::max(min_valid_packet_size, capped);
}

template <typename PACKET_CONSUMER>
static void Send_Str_by_Chunks(const std::string& send_str, PACKET_CONSUMER single_packet_consumer,
                               uint16_t transmit_packet_size = CHARACTERISTIC_LENGTH) {
    Transfer_Packet_t packet = {};
    transmit_packet_size = std::min(transmit_packet_size, (uint16_t)sizeof(Transfer_Packet_t));
    if (transmit_packet_size <= TRANSFER_PACKET_HEADER_SIZE) {
        return;
    }

    // find how many chunks we need. we will need x full and 1 not full chunk
    const uint16_t max_chunk_payload_size = transmit_packet_size - TRANSFER_PACKET_HEADER_SIZE;
    const uint16_t num_full_packets = send_str.length() / max_chunk_payload_size;
    const uint16_t final_packet_sz = send_str.length() % max_chunk_payload_size;

    packet.metadata.total_num_packets = num_full_packets + (final_packet_sz ? 1 : 0);

    packet.metadata.whole_packet_checksum =
        calc_checksum((uint8_t*)send_str.c_str(), send_str.length());

    for (uint16_t i = 0; i < num_full_packets; ++i) {
        packet.chunk.index = i;
        memset(packet.chunk.payload, 0, max_chunk_payload_size);

        // use stack temp  with +1 size because Arduino getBytes writes always a null terminator,
        // and we get extra null on every chunk read from string
        uint8_t temp[sizeof(packet.chunk.payload)] = {};
        send_str.copy((char*)temp, max_chunk_payload_size, i * max_chunk_payload_size);
        memcpy(packet.chunk.payload, temp, max_chunk_payload_size);

        packet.chunk.payload_size = max_chunk_payload_size;
        packet.chunk.checksum =
            calc_checksum((uint8_t*)packet.chunk.payload, packet.chunk.payload_size);

        single_packet_consumer(packet);
    }

    if (final_packet_sz == 0)
        return;

    packet.chunk.index = num_full_packets;
    memset(packet.chunk.payload, 0, max_chunk_payload_size);

    // the same as before +1 for the null terminator from getBytes. Arduino String != std::string
    uint8_t temp[sizeof(packet.chunk.payload)] = {};
    send_str.copy((char*)temp, final_packet_sz, num_full_packets * max_chunk_payload_size);
    memcpy(packet.chunk.payload, temp, final_packet_sz);

    packet.chunk.payload_size = final_packet_sz;
    packet.chunk.checksum =
        calc_checksum((uint8_t*)packet.chunk.payload, packet.chunk.payload_size);

    single_packet_consumer(packet);
}

static void sendResponse(const std::string& resp, NimBLECharacteristic* chr,
                         uint16_t connection_mtu = DEFAULT_ATT_MTU) {
    // figure out the packet size based on mtu
    const uint16_t transmit_packet_size = getTransmitPacketSizeFromMtu(connection_mtu);

    // callback for sending each packet
    const auto Single_Packet_Transport_Callback =
        [chr, transmit_packet_size](const Transfer_Packet_t& single_packet) {
            // print packet
            uint8_t payload_copy[sizeof single_packet.chunk.payload];
            for (int i = 0; i < sizeof single_packet.chunk.payload; i++) {
                payload_copy[i] =
                    single_packet.chunk.payload[i] != 0x00 ? single_packet.chunk.payload[i] : '.';
            }
            ESP_LOGI("BleTransmit",
                     "Sending packet:\n"
                     "total_num_packets=%d\n"
                     "whole_packet_checksum=%d\n"
                     "index=%d\n"
                     "checksum=%d\n"
                     "payload_size=%d\n"
                     "payload(0x00 replaced with .)=%.*s\n",
                     single_packet.metadata.total_num_packets,
                     single_packet.metadata.whole_packet_checksum, single_packet.chunk.index,
                     single_packet.chunk.checksum, single_packet.chunk.payload_size,
                     single_packet.chunk.payload_size, payload_copy);
            // indicate fails if there is no memory in the bt-stack to queue the message,
            // so we retry for some time. If the loop times out the package is dropped.
            int retrys = 15;
            while (!chr->indicate((uint8_t*)&single_packet, transmit_packet_size)) {
                if (--retrys < 0) {
                    ESP_LOGE("BleTransmit", "Sending response packet timed out.");
                    break;
                }
                vTaskDelay(60 / portTICK_PERIOD_MS);
            }
        };

    if (!chr->getService()->getServer()->getConnectedCount()) {
        // if no connections return
        return;
    }

    if (!resp.empty()) {
        ESP_LOGI("BleTransmit", "Trying to send message %s", resp.c_str());
        Send_Str_by_Chunks(resp, Single_Packet_Transport_Callback, transmit_packet_size);
    }
}
}  // namespace BleTransmit

#endif
