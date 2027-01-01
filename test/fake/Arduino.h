// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
// Just enough of the Arduino core to watch src/outputs.cpp. As in the real one, digitalWrite() does nothing before pinMode().
#pragma once
#include <stdint.h>

#include "driver/gpio.h"

#define LOW 0
#define HIGH 1
#define OUTPUT 3
typedef void (*shutdown_handler_t)(void);
constexpr uint8_t A1 = 17, A2 = 9, A3 = 8, MISO = 37, SCK = 36, MOSI = 35;

void pinMode(uint8_t pin, uint8_t mode);
void digitalWrite(uint8_t pin, uint8_t level);
bool ledcAttachChannel(uint8_t pin, uint32_t hz, uint8_t bits, uint8_t channel);
bool ledcWrite(uint8_t pin, uint32_t duty);
int esp_register_shutdown_handler(shutdown_handler_t handler);
void delay(uint32_t ms);
void delayMicroseconds(uint32_t us);
