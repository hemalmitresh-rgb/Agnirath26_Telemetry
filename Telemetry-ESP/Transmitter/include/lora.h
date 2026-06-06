#pragma once
#include <Arduino.h>
#include <HardwareSerial.h>

// E32 UART (Serial2) — M0/M1 hardwired to GND, AUX unconnected
#define LORA_BAUD    9600
#define LORA_RX_PIN  16
#define LORA_TX_PIN  17

extern HardwareSerial LoraSerial;

void lora_init();
void lora_write(const uint8_t* buf, uint16_t len);
