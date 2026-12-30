// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
// What the cell is doing: the timers, the light patterns and the BOOT button. It knows no pins and no clock of its own.
// There is no longest time, no rest time and no heat limit in here. That is the user's decision, see the design.
#pragma once
#include <stdint.h>

#include "command.h"

namespace smokecell {

struct Pins { bool smoke = false, fans = false, power = false, left = false, middle = false, right = false; };   // power: the lights' 24 V
// Seconds left, rounded up. light: left, middle, right. held: BOOT is making smoke
struct Left { uint32_t smoke = 0, fans = 0, light[3] = {}; bool held = false; };

constexpr uint32_t POWER_ON_MS = 50;                  // from closing the lights' relay to the first light
constexpr uint32_t POWER_OFF_MS = 5;                  // from the last light to opening it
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
  // Only differences of times are used, so the clock may start over after 49 days.
  struct Timer {
    bool on = false;
    uint32_t start = 0, ms = 0;
    void set(uint32_t seconds, uint32_t nowMs) { on = seconds > 0; start = nowMs; ms = seconds * 1000; }
    void update(uint32_t nowMs) { if (on && nowMs - start >= ms) on = false; }
    uint32_t secondsLeft(uint32_t nowMs) const { return on && nowMs - start < ms ? (ms - (nowMs - start) + 999) / 1000 : 0; }
  };
  struct Light {
    Timer timer;
    bool strobe = false;
    uint8_t speed = 0;
    uint32_t rng = 1, changed = 0, lasts = 0;         // for the random strobe: its present flash or gap
    bool flash = false;
    void start(const Command& c, uint32_t nowMs);
    bool lit(uint32_t nowMs);
    uint32_t draw(uint32_t from, uint32_t to);
  };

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
