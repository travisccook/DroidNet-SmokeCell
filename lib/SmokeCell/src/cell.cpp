// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
#include "cell.h"

namespace smokecell {

uint32_t Cell::Light::draw(uint32_t from, uint32_t to) {
  rng ^= rng << 13;
  rng ^= rng >> 17;
  rng ^= rng << 5;
  return from + rng % (to - from + 1);
}

void Cell::Light::start(const Command& c, uint32_t nowMs) {
  timer.set(c.seconds, nowMs);
  strobe = c.verb == Verb::Strobe;
  speed = c.speed;
  flash = false;
  changed = nowMs;
  lasts = 0;                                          // a random strobe starts with a flash
}

bool Cell::Light::lit(uint32_t nowMs) {
  if (!timer.on) return false;
  if (!strobe) return true;
  // The longest time, 99999 s, times 20 still fits in 32 bits.
  if (speed != RANDOM) return (nowMs - timer.start) * speed % 1000 < 333;
  if (nowMs - changed >= lasts) {
    changed = nowMs;
    flash = !flash;
    lasts = flash ? draw(30, 120) : draw(40, 400);
  }
  return flash;
}

Cell::Cell(uint32_t seed) {
  for (uint32_t i = 0; i < 3; i++) {
    const uint32_t s = (seed + i + 1) * 0x9E3779B9u;  // spread out, so that the three differ
    _light[i].rng = s ? s : 1;                        // 0 would stay 0
  }
}

void Cell::stopSmoke() {
  _smoke.on = false;
  if (_held) _blocked = true;
  _held = false;
}

void Cell::allOff(uint32_t) {
  stopSmoke();
  _fans.on = false;
  for (Light& l : _light) l.timer.on = false;
}

void Cell::lock(bool on, uint32_t nowMs) {
  if (on) {
    allOff(nowMs);
    _blocked = true;
    _power = _ready = false;                          // the relay is open already. Closing it for the usual 5 ms would click
    _dark = true;
  }
  _locked = on;
}

void Cell::run(const Command& c, uint32_t nowMs) {
  if (_locked) return;
  switch (c.verb) {
    case Verb::Smoke:
      if (c.seconds) _smoke.set(c.seconds, nowMs);
      else stopSmoke();
      break;
    case Verb::Fans: _fans.set(c.seconds, nowMs); break;
    case Verb::Lights:
    case Verb::Strobe:
      for (uint8_t i = 0; i < 3; i++) if (c.lights & (1 << i)) _light[i].start(c, nowMs);
      break;
    case Verb::Off: allOff(nowMs); break;
    case Verb::Info: case Verb::State: case Verb::None: break;
  }
}

void Cell::button(bool raw, uint32_t nowMs) {
  // Only what stays for 30 ms counts, in both directions: the relays beside this pin make spikes.
  if (raw != _raw) { _raw = raw; _rawAt = nowMs; }
  if (nowMs - _rawAt < DEBOUNCE_MS) return;
  const bool was = _down;
  _down = raw;
  if (_locked) return;
  if (_down) {
    if (!_blocked) _held = true;
  } else {
    if (was) { _held = false; _smoke.on = false; }    // letting go stops all smoke, a timer's too
    _blocked = false;
  }
}

Pins Cell::step(uint32_t nowMs) {
  _smoke.update(nowMs);
  _fans.update(nowMs);
  bool wanted = false;
  for (Light& l : _light) { l.timer.update(nowMs); wanted |= l.timer.on; }

  // The lights' relay. An open dim pin means full light, so it only moves while all three are held dark.
  if (wanted) {
    if (!_power) { _power = true; _ready = false; _powerAt = nowMs; }
    _dark = false;
  } else {
    if (!_dark) { _dark = true; _darkAt = nowMs; }
    if (_power && nowMs - _darkAt >= POWER_OFF_MS) _power = false;
  }
  if (_power && nowMs - _powerAt >= POWER_ON_MS) _ready = true;

  Pins p;
  p.smoke = _smoke.on || _held;
  p.fans = _fans.on;
  p.power = _power;
  bool lit[3];
  for (uint8_t i = 0; i < 3; i++) lit[i] = _light[i].lit(nowMs) && _power && _ready;
  p.left = lit[0];
  p.middle = lit[1];
  p.right = lit[2];
  return p;
}

bool Cell::idle() const {
  bool any = _smoke.on || _fans.on || _held || _power;
  for (const Light& l : _light) any |= l.timer.on;
  return !any;
}

Left Cell::left(uint32_t nowMs) const {
  Left l;
  l.smoke = _smoke.secondsLeft(nowMs);
  l.fans = _fans.secondsLeft(nowMs);
  for (uint8_t i = 0; i < 3; i++) l.light[i] = _light[i].timer.secondsLeft(nowMs);
  l.held = _held;
  return l;
}

}  // namespace smokecell
