#include <Arduino.h>
#include "driver/twai.h"
#include "uplink.h"
#include "lora.h"
#include "sd_log.h"
#include "wifi_ap.h"
#include <SD.h>

// ---------------------------------------------------------------------------
// Pin / peripheral config
// ---------------------------------------------------------------------------
// CAN pins — must not overlap with LORA_M0_PIN/LORA_M1_PIN (32/33)
#define CAN_TX_PIN   GPIO_NUM_21
#define CAN_RX_PIN   GPIO_NUM_22

#define TRANSMIT_INTERVAL_MS  2000
#define SD_LOG_INTERVAL_MS    100  // New interval for SD Card (100ms)
// ---------------------------------------------------------------------------
// SD serial command interface (LIST / GET / DEL)
// ---------------------------------------------------------------------------

static void sd_cmd_list() {
    File root = SD.open("/");
    bool any = false;
    while (true) {
        File f = root.openNextFile();
        if (!f) break;
        if (!f.isDirectory()) {
            Serial.printf("%s %lu\n", f.name(), (unsigned long)f.size());
            any = true;
        }
        f.close();
    }
    root.close();
    if (!any) Serial.println("(empty)");
    Serial.println("END");
}

static void sd_cmd_get(const char* name) {
    char path[72];
    snprintf(path, sizeof(path), name[0] == '/' ? "%s" : "/%s", name);
    File f = SD.open(path);
    if (!f) { Serial.println("ERR file not found"); return; }
    Serial.printf("SIZE %lu\n", (unsigned long)f.size());
    uint8_t rbuf[512];
    while (f.available()) {
        int n = f.read(rbuf, sizeof(rbuf));
        if (n > 0) Serial.write(rbuf, n);
    }
    f.close();
}

static void sd_cmd_del(const char* name) {
    char path[72];
    snprintf(path, sizeof(path), name[0] == '/' ? "%s" : "/%s", name);
    Serial.println(SD.remove(path) ? "OK" : "ERR");
}

static char  serial_line[80];
static uint8_t serial_pos = 0;

static void handle_serial() {
    while (Serial.available()) {
        char c = (char)Serial.read();
        if (c == '\n' || c == '\r') {
            if (serial_pos == 0) return;
            serial_line[serial_pos] = '\0';
            serial_pos = 0;
            if (strcmp(serial_line, "LIST") == 0) {
                sd_log_pause(); sd_cmd_list(); sd_log_resume();
            } else if (strncmp(serial_line, "GET ", 4) == 0) {
                sd_log_pause(); sd_cmd_get(serial_line + 4); sd_log_resume();
            } else if (strncmp(serial_line, "DEL ", 4) == 0) {
                sd_log_pause(); sd_cmd_del(serial_line + 4); sd_log_resume();
            }
        } else if (serial_pos < (uint8_t)(sizeof(serial_line) - 1)) {
            serial_line[serial_pos++] = c;
        }
    }
}

// ---------------------------------------------------------------------------
// Packet buffers
// ---------------------------------------------------------------------------
static uint8_t pkt_buf[200];

// ---------------------------------------------------------------------------
// Packet transmission via LoRa
// ---------------------------------------------------------------------------
static void transmit_packet(const uint8_t* buf, uint16_t len) {
    lora_write(buf, len);
}

// ---------------------------------------------------------------------------
// setup / loop
// ---------------------------------------------------------------------------
void setup() {
    Serial.begin(115200);

    // TWAI (CAN) init — listen-only keeps the bus clean during development;
    // change to TWAI_MODE_NORMAL if you also need to ACK frames.
    twai_general_config_t gcfg = TWAI_GENERAL_CONFIG_DEFAULT(CAN_TX_PIN, CAN_RX_PIN,
                                                              TWAI_MODE_LISTEN_ONLY);
    twai_timing_config_t  tcfg = TWAI_TIMING_CONFIG_500KBITS();
    twai_filter_config_t  fcfg = TWAI_FILTER_CONFIG_ACCEPT_ALL();

    if (twai_driver_install(&gcfg, &tcfg, &fcfg) != ESP_OK ||
        twai_start() != ESP_OK) {
        Serial.println("CAN init failed");
        while (1) delay(1000);
    }
    Serial.println("CAN started");

    lora_init();
    Serial.println("LoRa ready");
    sd_log_init();
    wifi_ap_init();
}

static uint32_t tx_count = 0;

void loop() {
    handle_serial();

    // ---- Drain all available CAN frames ----
    twai_message_t msg;
    while (twai_receive(&msg, 0) == ESP_OK) {
        if (!msg.rtr && msg.data_length_code == 8)
            decode_can_frame(msg.identifier, msg.data);
    }

    // ---- Periodic SD Card Logging (100ms) ----
    static uint32_t last_sd = 0;
    static uint32_t sd_count = 0;
    uint32_t now = millis();

    if (now - last_sd >= SD_LOG_INTERVAL_MS) {
        last_sd = now;
        sd_count++;
        Serial.println("SD Write"); // Debug log to verify timing; remove in production
        uint16_t len;
        // Keep the same 9:1 ratio for Packet A and Packet B
        if (sd_count % 10 == 0)
            len = build_packet_B(pkt_buf);
        else
            len = build_packet_A(pkt_buf);

        sd_log_packet(pkt_buf, len);
    }

    // ---- Periodic LoRa & WiFi Transmission ----
    static uint32_t last_tx = 0;
    if (now - last_tx >= TRANSMIT_INTERVAL_MS) {
        last_tx = now;
        tx_count++;

        uint16_t len;
        if (tx_count % 10 == 0)
            len = build_packet_B(pkt_buf);
        else
            len = build_packet_A(pkt_buf);

        transmit_packet(pkt_buf, len);
        
        if (tx_count % 10 == 0) wifi_ap_send_B(); else wifi_ap_send_A();
        
        // Serial.printf("[TX] #%lu  Pkt%c  %u bytes\n", tx_count, (tx_count % 10 == 0) ? 'B' : 'A', len);
    }
}
