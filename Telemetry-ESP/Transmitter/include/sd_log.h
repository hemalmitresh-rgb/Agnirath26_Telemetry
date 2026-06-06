#pragma once
#include <stdint.h>

// SPI pins for SD card — default ESP32 SPI bus
#define SD_CS_PIN   5   // chip select; MOSI=23, MISO=19, SCK=18 (hardware defaults)

// Call once in setup() after Serial is ready.
// Opens /session_NNN.bin on the SD card (next unused number).
void sd_log_init();

// Append one raw packet (same bytes transmitted over LoRa) to the session file.
void sd_log_packet(const uint8_t* buf, uint16_t len);

// Close the log file before SD directory operations, reopen after.
void sd_log_pause();
void sd_log_resume();
