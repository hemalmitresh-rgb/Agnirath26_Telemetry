#pragma once
#include <Arduino.h>
#include <HardwareSerial.h>

// E32 UART (Serial2)
#define LORA_BAUD    9600
#define LORA_RX_PIN  16
#define LORA_TX_PIN  17
#define LORA_AUX_PIN 18
#define LORA_M0_PIN  4
#define LORA_M1_PIN  5

extern HardwareSerial LoraSerial;

void lora_init();
void lora_write(const uint8_t* buf, uint16_t len);
