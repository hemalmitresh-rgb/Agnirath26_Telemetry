#include "sd_log.h"
#include <Arduino.h>
#include <SD.h>
#include <SPI.h>

static File log_file;
static char log_path[28];

void sd_log_init() {
    if (!SD.begin(SD_CS_PIN)) {
        Serial.println("SD init failed");
        return;
    }
    uint16_t n = 0;
    do {
        snprintf(log_path, sizeof(log_path), "/session_%03u.bin", n++);
    } while (SD.exists(log_path) && n < 1000);

    log_file = SD.open(log_path, FILE_WRITE);
    if (log_file)
        Serial.printf("SD: logging to %s\n", log_path);
    else
        Serial.println("SD: file open failed");
}

void sd_log_packet(const uint8_t* buf, uint16_t len) {
    if (!log_file) return;
    log_file.write(buf, len);
    log_file.flush();
}

void sd_log_pause()  { if (log_file) { log_file.close(); } }
void sd_log_resume() { if (log_path[0]) log_file = SD.open(log_path, FILE_APPEND); }
