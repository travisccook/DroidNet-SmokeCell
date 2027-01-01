// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>
typedef int gpio_num_t;
typedef enum { GPIO_MODE_OUTPUT = 2 } gpio_mode_t;
int gpio_set_level(gpio_num_t pin, uint32_t level);
int gpio_set_direction(gpio_num_t pin, gpio_mode_t mode);      // the real one also takes the pin from the pulses, without a gap
