// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>
typedef enum { LEDC_LOW_SPEED_MODE = 0 } ledc_mode_t;
typedef int ledc_channel_t;
int ledc_set_pin(int pin, ledc_mode_t mode, ledc_channel_t channel);      // gives a pin back to the pulses of its channel
