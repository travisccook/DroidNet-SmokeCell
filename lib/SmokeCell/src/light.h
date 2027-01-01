// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
// One light: which effect it runs, and how bright it is at any moment. What the effects look like: docs/COMMANDS.md.
#pragma once
#include <stdint.h>

#include "command.h"

namespace smokecell {

constexpr uint16_t FULL = 1000;                       // the highest level. Finer than a line's 1 to 100, so that slow fades don't step

// Only differences of times are used, so the clock may start over after 49 days.
struct Timer {
  bool on = false;
  uint32_t start = 0, ms = 0;
  void set(uint32_t seconds, uint32_t nowMs) { on = seconds > 0; start = nowMs; ms = seconds * 1000; }
  void update(uint32_t nowMs) { if (on && nowMs - start >= ms) on = false; }
  uint32_t secondsLeft(uint32_t nowMs) const { return on && nowMs - start < ms ? (ms - (nowMs - start) + 999) / 1000 : 0; }
};

class Light {
 public:
  Timer timer;                                        // update() it before level()
  void seed(uint32_t s) { _rng = s ? s : 1; }         // for the random effects. 0 would stay 0
  // index: its place among the lights that the line names, from 0. A chase goes by it.
  void start(const Command& c, uint8_t index, uint32_t nowMs);
  uint16_t level(uint32_t nowMs);                     // 0 to FULL

 private:
  uint32_t draw(uint32_t from, uint32_t to);
  uint16_t part(uint32_t percent) const { return (uint16_t)(_full * percent / 100); }
  uint16_t glow(uint32_t t) const;
  uint16_t pulse(uint32_t t) const;
  void nextPiece(uint32_t t);

  Verb _effect = Verb::None;
  uint8_t _speed = 0, _index = 0, _count = 1;
  uint16_t _full = 0;                                 // the brightness of the line, as a level
  uint32_t _upMs = 0, _downMs = 0;
  // The random effects are made of pieces: each has a level and a length, drawn when the one before it ends.
  uint32_t _rng = 1, _changed = 0, _lasts = 0;
  uint16_t _piece = 0;
};

}  // namespace smokecell
