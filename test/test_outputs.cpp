// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
// The order in which the pins move. A restart of the chip can leave them as they were, so begin() and the last thing before
// a restart count as much as the normal run.
#include "check.h"
#include "fake/Arduino.h"
#include "outputs.h"
#include "../src/outputs.cpp"

static bool level[64], output[64];
static uint32_t us = 0, darkSince = 0;
static bool wasLit = false;
static shutdown_handler_t onShutdown = nullptr;
static smokecell::Pins inTheMiddle;                   // what loop() writes while the chip is about to restart
static bool interrupt = false;

static bool lit() { return level[SCK] || level[MISO] || level[MOSI]; }
static void set(int pin, bool on) {
  if (pin == A3 && level[A3] && !on) CHECKF(!lit() && us - darkSince >= 5000, "relay opens %u us after the lights", (unsigned)(us - darkSince));
  if (pin == A3 && !level[A3] && on) CHECK(!lit());
  level[pin] = on;
  if (wasLit && !lit()) darkSince = us;
  wasLit = lit();
}
void pinMode(uint8_t pin, uint8_t mode) { output[pin] = mode == OUTPUT; }
void digitalWrite(uint8_t pin, uint8_t v) { if (output[pin]) set(pin, v); }
int gpio_set_level(gpio_num_t pin, uint32_t v) { set(pin, v); return 0; }
int esp_register_shutdown_handler(shutdown_handler_t h) { onShutdown = h; return 0; }
void delayMicroseconds(uint32_t n) { us += n; if (interrupt) outputs::write(inTheMiddle); }
void delay(uint32_t ms) { delayMicroseconds(ms * 1000); }

static bool allLow() { return !level[A1] && !level[A2] && !level[A3] && !lit(); }

int main() {
  // After a crash: everything as it was, still on
  for (int pin : {(int)A1, (int)A2, (int)A3, (int)SCK, (int)MISO, (int)MOSI}) level[pin] = true;
  wasLit = true;
  us = 100000;
  outputs::begin();
  CHECK(allLow());
  for (int pin : {(int)A1, (int)A2, (int)A3, (int)SCK, (int)MISO, (int)MOSI}) CHECK(output[pin]);

  smokecell::Pins on;
  on.smoke = on.fans = on.power = true;
  outputs::write(on);
  on.left = on.middle = on.right = true;
  outputs::write(on);
  CHECK(level[A1] && level[A2] && level[A3] && level[MISO] && level[SCK] && level[MOSI]);
  outputs::allOffNow();
  CHECK(allLow());

  // Any restart, also one that a computer asks for over USB while loop() carries on
  outputs::write(on);
  CHECK(onShutdown != nullptr);
  inTheMiddle = on;
  interrupt = true;
  if (onShutdown) onShutdown();
  CHECK(allLow());
  outputs::write(on);
  CHECK(allLow());
  return done("outputs");
}
