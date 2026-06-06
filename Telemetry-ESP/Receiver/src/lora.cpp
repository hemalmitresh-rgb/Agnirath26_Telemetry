#include "lora.h"

HardwareSerial LoraSerial(2);

static void lora_sleep_mode() {
    digitalWrite(LORA_M0_PIN, HIGH);
    digitalWrite(LORA_M1_PIN, HIGH);
    delay(200);
}

static void lora_normal_mode() {
    digitalWrite(LORA_M0_PIN, LOW);
    digitalWrite(LORA_M1_PIN, LOW);
    delay(200);
}

void lora_init() {
    LoraSerial.begin(LORA_BAUD, SERIAL_8N1, LORA_RX_PIN, LORA_TX_PIN);
    pinMode(LORA_M0_PIN, OUTPUT);
    pinMode(LORA_M1_PIN, OUTPUT);
    pinMode(LORA_AUX_PIN, INPUT);
    lora_sleep_mode();
    lora_normal_mode();
}

void lora_write(const uint8_t* buf, uint16_t len) {
    LoraSerial.write(buf, len);
}
