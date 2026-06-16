#ifndef LORA_H
#define LORA_H

#include <Arduino.h>

bool initLoRa();
bool sendPacket(const uint8_t *data, size_t len);

#endif
