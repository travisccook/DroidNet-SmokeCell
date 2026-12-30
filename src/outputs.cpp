// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
#include "outputs.h"

#include <Arduino.h>

namespace outputs {
namespace {

constexpr uint8_t SMOKE = A1, FANS = A2, POWER = A3;                 // power: the lights' 24 V
constexpr uint8_t LEFT_DIM = MISO, MIDDLE_DIM = SCK, RIGHT_DIM = MOSI;
constexpr uint8_t DIMS[] = {LEFT_DIM, MIDDLE_DIM, RIGHT_DIM};
constexpr uint8_t RELAYS[] = {SMOKE, FANS, POWER};

}  // namespace

void begin() {
  // The dim pins first: one that is left open means full light.
  for (uint8_t pin : DIMS) { digitalWrite(pin, LOW); pinMode(pin, OUTPUT); digitalWrite(pin, LOW); }
  for (uint8_t pin : RELAYS) { digitalWrite(pin, LOW); pinMode(pin, OUTPUT); digitalWrite(pin, LOW); }
}

void write(const smokecell::Pins& p) {
  if (!p.power) for (uint8_t pin : DIMS) digitalWrite(pin, LOW);     // dark before the relay moves
  digitalWrite(SMOKE, p.smoke);
  digitalWrite(FANS, p.fans);
  digitalWrite(POWER, p.power);
  digitalWrite(LEFT_DIM, p.left);
  digitalWrite(MIDDLE_DIM, p.middle);
  digitalWrite(RIGHT_DIM, p.right);
}

void allOffNow() {
  for (uint8_t pin : DIMS) digitalWrite(pin, LOW);
  digitalWrite(SMOKE, LOW);
  digitalWrite(FANS, LOW);
  delay(smokecell::POWER_OFF_MS);
  digitalWrite(POWER, LOW);
}

}  // namespace outputs
