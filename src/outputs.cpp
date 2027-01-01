// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
#include "outputs.h"

#include <Arduino.h>
#include <esp_system.h>

namespace outputs {
namespace {

constexpr uint8_t SMOKE = A1, FANS = A2, POWER = A3;                 // power: the lights' 24 V
constexpr uint8_t LEFT_DIM = MISO, MIDDLE_DIM = SCK, RIGHT_DIM = MOSI;
constexpr uint8_t DIMS[] = {LEFT_DIM, MIDDLE_DIM, RIGHT_DIM};
constexpr uint8_t RELAYS[] = {SMOKE, FANS, POWER};

volatile bool stopped = false;                        // the chip is about to restart: loop() may not switch anything on again

void set(uint8_t pin, bool on) { gpio_set_level((gpio_num_t)pin, on); }

// Lights dark first, their relay last.
void allLow() {
  for (uint8_t pin : DIMS) set(pin, false);
  set(SMOKE, false);
  set(FANS, false);
  delayMicroseconds(smokecell::POWER_OFF_MS * 1000);
  for (uint8_t pin : DIMS) set(pin, false);           // again: loop() may have been in the middle of write()
  set(SMOKE, false);
  set(FANS, false);
  set(POWER, false);
}

// Before every esp_restart(), also the one a computer asks for over USB to upload a program. The chip keeps its pins through
// such a restart, and while it waits for the upload nothing of this program runs.
void beforeRestart() {
  stopped = true;
  allLow();
}

}  // namespace

void begin() {
  // After a crash the pins may still be on. gpio_set_level(), because digitalWrite() does nothing before pinMode().
  allLow();
  for (uint8_t pin : DIMS) pinMode(pin, OUTPUT);
  for (uint8_t pin : RELAYS) pinMode(pin, OUTPUT);
  esp_register_shutdown_handler(beforeRestart);
}

void write(const smokecell::Pins& p) {
  if (stopped) return;
  if (!p.power) for (uint8_t pin : DIMS) set(pin, false);            // dark before the relay moves
  set(SMOKE, p.smoke);
  set(FANS, p.fans);
  set(POWER, p.power);
  set(LEFT_DIM, p.left > 0);
  set(MIDDLE_DIM, p.middle > 0);
  set(RIGHT_DIM, p.right > 0);
}

void allOffNow() { allLow(); }

}  // namespace outputs
