// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
#include "light.h"

namespace smokecell {

// The end of a surge: dark for a moment, then the full flash. The shortest line, 1 s, leaves 600 ms to build up.
static constexpr uint32_t SURGE_DARK_MS = 100, SURGE_FLASH_MS = 300;

uint32_t Light::draw(uint32_t from, uint32_t to) {
  _rng ^= _rng << 13;
  _rng ^= _rng >> 17;
  _rng ^= _rng << 5;
  return from + _rng % (to - from + 1);
}

void Light::start(const Command& c, uint8_t index, uint32_t nowMs) {
  timer.set(c.seconds, nowMs);
  _effect = c.verb;
  _speed = c.speed;
  _index = index;
  _count = (uint8_t)((c.lights & 1) + (c.lights >> 1 & 1) + (c.lights >> 2 & 1));
  _full = (uint16_t)(c.brightness * (FULL / 100));
  _upMs = c.up * 1000;
  _downMs = c.down * 1000;
  if (_upMs + _downMs > timer.ms) {                   // they don't fit: both shorter, in proportion
    _upMs = (uint32_t)((uint64_t)timer.ms * _upMs / (_upMs + _downMs));
    _downMs = timer.ms - _upMs;
  }
  _piece = 0;
  _changed = nowMs;
  // The first piece is drawn at once. Only sparks wait for the lights' power, or their first burst might not be seen.
  _lasts = c.verb == Verb::Sparks ? 50 : 0;
}

uint16_t Light::glow(uint32_t t) const {
  const uint32_t left = timer.ms - t;
  if (t < _upMs) return (uint16_t)((uint64_t)_full * t / _upMs);
  if (left < _downMs) return (uint16_t)((uint64_t)_full * left / _downMs);
  return _full;
}

uint16_t Light::pulse(uint32_t t) const {
  const uint32_t half = _speed * 500u, in = t % (2 * half), least = _full / 10;
  return (uint16_t)(least + (_full - least) * (in < half ? in : 2 * half - in) / half);
}

void Light::nextPiece(uint32_t t) {
  const bool wasDark = _piece == 0;
  switch (_effect) {
    case Verb::Flicker: {                             // mostly lit, some dips, now and then black, but never twice in a row
      const uint32_t kind = draw(1, 10);
      if (kind == 1 && !wasDark) { _piece = 0; _lasts = draw(30, 120); }
      else if (kind <= 3) { _piece = part(draw(20, 60)); _lasts = draw(30, 150); }
      else { _piece = part(draw(85, 100)); _lasts = draw(40, 250); }
      break;
    }
    case Verb::Sparks:                                // a burst, then a gap: as often a short one as a long one
      if (wasDark) { _piece = part(draw(60, 100)); _lasts = draw(60, 250); }
      else { _piece = 0; _lasts = draw(0, 1) ? draw(20, 80) : draw(150, 900); }
      break;
    case Verb::Surge:                                 // a stutter. level() makes it grow
      _piece = wasDark ? part(draw(70, 100)) : 0;
      _lasts = wasDark ? draw(30, 120) : draw(20, 80);
      break;
    case Verb::Dying: {                               // a flicker with more and longer dark. level() makes it fade
      const uint32_t gone = (uint32_t)((uint64_t)t * 100 / timer.ms);              // percent of its time
      if (!wasDark && draw(1, 100) <= 15 + gone * 7 / 10) { _piece = 0; _lasts = draw(30, 100 + gone * 4); }
      else { _piece = part(draw(50, 100)); _lasts = draw(40, 200); }
      break;
    }
    default:                                          // the random strobe
      _piece = wasDark ? _full : 0;
      _lasts = wasDark ? draw(30, 120) : draw(40, 400);
  }
}

uint16_t Light::level(uint32_t nowMs) {
  if (!timer.on) return 0;
  const uint32_t t = nowMs - timer.start;
  // The longest time, 99999 s, times the highest speed, 20, still fits in 32 bits.
  switch (_effect) {
    case Verb::Lights: return _full;
    case Verb::Glow:   return glow(t);
    case Verb::Pulse:  return pulse(t);
    case Verb::Chase:  return t * _speed / 1000 % _count == _index ? _full : 0;
    case Verb::Strobe:
      if (_speed != RANDOM) return t * _speed % 1000 < 333 ? _full : 0;
      break;
    default: break;
  }
  if (nowMs - _changed >= _lasts) {
    _changed = nowMs;
    nextPiece(t);
  }
  if (_effect == Verb::Sparks) return (uint16_t)(_piece * (_lasts - (nowMs - _changed)) / _lasts);    // dies away
  if (_effect == Verb::Dying) return (uint16_t)((uint64_t)_piece * (timer.ms - t) / timer.ms);
  if (_effect == Verb::Surge) {
    const uint32_t left = timer.ms - t, build = timer.ms - SURGE_DARK_MS - SURGE_FLASH_MS;
    if (left <= SURGE_FLASH_MS) return _full;
    if (t >= build) return 0;
    return (uint16_t)(_piece * (10 + (uint32_t)((uint64_t)50 * t / build)) / 100);      // from a tenth to six tenths
  }
  return _piece;
}

}  // namespace smokecell
