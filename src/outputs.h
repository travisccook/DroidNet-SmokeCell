// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
// The six wires: three relays (high = on) and the lights' three dim pins (pulses, high = lit).
// An open dim pin is full light. So no dim pin is let go while the lights' relay is closed, and setting up the pulses, which
// may do that for a moment, happens once, at the start, with the relay open.
#pragma once
#include "cell.h"

namespace outputs {

constexpr uint32_t PULSE_HZ = 500;                    // the most that the LED drivers' data sheet allows
constexpr uint8_t  DUTY_BITS = 14;
constexpr uint32_t ALWAYS = 1u << DUTY_BITS;          // the duty of a pin that is always high
constexpr uint32_t MIN_DUTY = 16;                     // 2 us of 2 ms. A guess: how the drivers take the shortest pulses is not tested yet

// A light's level as a duty: the square, because the eye sees a quarter of the light as about half as bright.
constexpr uint32_t duty(uint16_t level) {
  const uint32_t d = (uint32_t)((uint64_t)level * level * ALWAYS / ((uint32_t)smokecell::FULL * smokecell::FULL));
  return level && d < MIN_DUTY ? MIN_DUTY : d;
}

void begin();                                         // all off, also before any later restart. The first thing setup() does
void write(const smokecell::Pins& p);
void allOffNow();                                     // at once, whatever the cell says: before an update

}  // namespace outputs
