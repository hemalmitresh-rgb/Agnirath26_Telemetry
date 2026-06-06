#include <Arduino.h>
#include <string.h>
#include "lora.h"
#include "packet.h"
#include "downlink.h"

#define OUT_SERIAL        Serial
#define READ_TIMEOUT_MS   2000

// ---------------------------------------------------------------------------
// Transport helpers (LoRa input)
// ---------------------------------------------------------------------------

static uint16_t read_bytes(uint8_t* buf, uint16_t n) {
    uint32_t deadline = millis() + READ_TIMEOUT_MS;
    uint16_t got = 0;
    while (got < n && millis() < deadline)
        if (LoraSerial.available())
            buf[got++] = (uint8_t)LoraSerial.read();
    return got;
}

static bool sync_to_header() {
    uint8_t match = 0;
    uint32_t deadline = millis() + READ_TIMEOUT_MS;
    while (millis() < deadline) {
        if (!LoraSerial.available()) continue;
        uint8_t b = (uint8_t)LoraSerial.read();
        if (b == PKT_HEADER[match]) {
            if (++match == 4) return true;
        } else {
            match = (b == PKT_HEADER[0]) ? 1 : 0;
        }
    }
    return false;
}

// ---------------------------------------------------------------------------
// Packet reader
// ---------------------------------------------------------------------------

static uint8_t payload_buf[PKT_MAX_PAYLOAD];
static uint8_t crc_work[1 + PKT_MAX_PAYLOAD];

static void try_read_packet() {
    if (!sync_to_header()) return;
    OUT_SERIAL.println("[RX] header");

    uint8_t hdr[5];  // length(2 LE) + crc(2 LE) + type(1)
    if (read_bytes(hdr, 5) < 5) { OUT_SERIAL.println("[RX] hdr timeout"); return; }

    uint16_t length = (uint16_t)hdr[0] | ((uint16_t)hdr[1] << 8);
    uint16_t rx_crc = (uint16_t)hdr[2] | ((uint16_t)hdr[3] << 8);
    uint8_t  type   = hdr[4];

    if (length > PKT_MAX_PAYLOAD) { OUT_SERIAL.printf("[RX] bad len %u\n", length); return; }
    if (read_bytes(payload_buf, length) < length) { OUT_SERIAL.println("[RX] payload timeout"); return; }
    OUT_SERIAL.printf("[RX] Pkt%c  %u bytes  crc=0x%04X\n", type, length, rx_crc);

    crc_work[0] = type;
    memcpy(crc_work + 1, payload_buf, length);
    if (pkt_crc16(crc_work, 1 + length) != rx_crc) {
        OUT_SERIAL.println("{\"error\":\"crc_fail\"}");
        return;
    }

    if      (type == 'A') parse_packet_A(payload_buf);
    else if (type == 'B') parse_packet_B(payload_buf);
    else    OUT_SERIAL.printf("{\"error\":\"unknown_type_%c\"}\n", type);
}

// ---------------------------------------------------------------------------
// Arduino entry points
// ---------------------------------------------------------------------------

void setup() {
    OUT_SERIAL.begin(115200);
    lora_init();
    OUT_SERIAL.println("{\"info\":\"LoRa ready\"}");
}

void loop() {
    try_read_packet();
}