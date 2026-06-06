#include "lora.h"

HardwareSerial LoraSerial(2);

void lora_init() {
    LoraSerial.begin(LORA_BAUD, SERIAL_8N1, LORA_RX_PIN, LORA_TX_PIN);
}

void lora_write(const uint8_t* buf, uint16_t len) {
    LoraSerial.write(buf, len);
}
