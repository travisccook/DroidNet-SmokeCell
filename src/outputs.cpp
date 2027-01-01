// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
#include "outputs.h"

#include <Arduino.h>
#include <driver/gpio.h>
#include <driver/ledc.h>
#include <esp_system.h>

namespace outputs {
namespace {

constexpr uint8_t SMOKE = A1, FANS = A2, POWER = A3;                 // power: the lights' 24 V
constexpr uint8_t DIMS[] = {MISO, SCK, MOSI};                        // left, middle, right. Their pulse channels are 0, 1, 2
constexpr uint8_t RELAYS[] = {SMOKE, FANS, POWER};

volatile bool stopped = false;                        // the chip is about to restart: loop() may not switch anything on again
bool pulses = false;                                  // the pulse channels are there. Without them the lights get no power
bool plain = false;                                   // allLow() took the dim pins from their channels
uint32_t last[3];                                     // the duty each channel has

void set(uint8_t pin, bool on) { gpio_set_level((gpio_num_t)pin, on); }

// A plain low, whatever the pulse channel does. gpio_set_direction() takes the pin over without letting go of it.
void dimsLow() {
  for (uint8_t pin : DIMS) {
    set(pin, false);
    gpio_set_direction((gpio_num_t)pin, GPIO_MODE_OUTPUT);
  }
}

// Lights dark first, their relay last.
void allLow() {
  plain = true;
  dimsLow();
  set(SMOKE, false);
  set(FANS, false);
  delayMicroseconds(smokecell::POWER_OFF_MS * 1000);
  dimsLow();                                          // again: loop() may have been in the middle of write()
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

void dim(uint8_t i, uint16_t level) {
  const uint32_t d = duty(level);
  if (d == last[i]) return;
  last[i] = d;
  ledcWrite(DIMS[i], d);
}

void allDark() { for (uint8_t i = 0; i < 3; i++) dim(i, 0); }

}  // namespace

void begin() {
  // After a crash the pins may still be on. gpio_set_level(), because digitalWrite() does nothing before pinMode().
  allLow();
  for (uint8_t pin : RELAYS) pinMode(pin, OUTPUT);
  pulses = true;
  for (uint8_t i = 0; i < 3; i++) {
    pulses &= ledcAttachChannel(DIMS[i], PULSE_HZ, DUTY_BITS, i);
    ledcWrite(DIMS[i], 0);                            // not by dim(): after a crash the channel still has its old duty
    last[i] = 0;
  }
  if (pulses) plain = false;
  else dimsLow();
  esp_register_shutdown_handler(beforeRestart);
}

void write(const smokecell::Pins& p) {
  if (stopped) return;
  set(SMOKE, p.smoke);
  set(FANS, p.fans);
  if (!pulses) return;
  if (plain) {                                        // after allOffNow(): the relay is open and the channels are dark
    for (uint8_t i = 0; i < 3; i++) ledc_set_pin(DIMS[i], LEDC_LOW_SPEED_MODE, (ledc_channel_t)i);
    plain = false;
  }
  if (!p.power) allDark();                            // before the relay moves. The cell has had them dark for a while
  set(POWER, p.power);
  dim(0, p.left);
  dim(1, p.middle);
  dim(2, p.right);
}

void allOffNow() {
  if (pulses) allDark();                              // first: a pulse that has begun ends while allLow() waits, so that the
  allLow();                                           // channels are dark when the pins come back to them
}

}  // namespace outputs
