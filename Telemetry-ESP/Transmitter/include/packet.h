#pragma once
#include <stdint.h>

static const uint8_t  PKT_HEADER[4]   = {0xDE, 0xAD, 0xBE, 0xEF};
static const uint16_t PKT_MAX_PAYLOAD = 200;

// CRC-16-CCITT XModem (poly=0x1021, init=0x0000).
// Computed over: type_byte + payload.
inline uint16_t pkt_crc16(const uint8_t* data, uint16_t len) {
    uint16_t crc = 0x0000;
    while (len--) {
        crc ^= (uint16_t)(*data++) << 8;
        for (int i = 0; i < 8; i++)
            crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021) : (uint16_t)(crc << 1);
    }
    return crc;
}
