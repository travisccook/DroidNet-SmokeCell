// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
// What the cell is doing: the timers, the lights' relay and the BOOT button. The light effects are in light.h. It knows no pins and no clock of its own.
// There is no longest time, no rest time and no heat limit in here. That is the user's decision, see the design.
#pragma once
#include <stdint.h>

#include "command.h"
#include "light.h"

namespace smokecell {

// power: the lights' 24 V. left, middle, right: 0 to FULL
struct Pins { bool smoke = false, fans = false, power = false; uint16_t left = 0, middle = 0, right = 0; };
// Seconds left, rounded up. light: left, middle, right. held: BOOT is making smoke
struct Left { uint32_t smoke = 0, fans = 0, light[3] = {}; bool held = false; };

constexpr uint32_t POWER_ON_MS = 50;                  // from closing the lights' relay to the first light
constexpr uint32_t POWER_OFF_MS = 8;                  // from the last light to opening it: a pulse's last 2 ms, and 5 ms dark
constexpr uint32_t DEBOUNCE_MS = 30;

class Cell {
 public:
  explicit Cell(uint32_t seed);                       // seed: for the random strobe
  void run(const Command& c, uint32_t nowMs);
  void button(bool down, uint32_t nowMs);             // the raw pin, every pass
  void allOff(uint32_t nowMs);
  // For an update, once the pins have been switched off past the cell (outputs::allOffNow()): everything counts as off, and
  // commands and the button do nothing until lock(false).
  void lock(bool on, uint32_t nowMs);
  Pins step(uint32_t nowMs);                          // every pass: what each pin should be now
  bool idle() const;                                  // nothing is on, and the lights' relay is open
  Left left(uint32_t nowMs) const;

 private:
  void stopSmoke();

  Timer _smoke, _fans;
  Light _light[3];                                    // left, middle, right
  bool _power = false, _ready = false, _dark = true;
  uint32_t _powerAt = 0, _darkAt = 0;
  bool _raw = true, _down = false;                    // the button: the pin, and what it has been for 30 ms
  uint32_t _rawAt = 0;
  bool _held = false;                                 // the button is making smoke
  bool _blocked = true;                               // the button has to be let go first
  bool _locked = false;
};

}  // namespace smokecell
