// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
#include "command.h"

namespace smokecell {
namespace {

// Reads a line without its spaces, in capital letters.
class Reader {
 public:
  explicit Reader(const char* line) : _p(line) {}
  char peek() {
    while (*_p == ' ') _p++;
    if (*_p == '\r' || *_p == '\n') return '\0';     // the end of the line, as it comes off the mesh
    return *_p >= 'a' && *_p <= 'z' ? (char)(*_p - 'a' + 'A') : *_p;
  }
  bool take(char c) {
    if (c == '\0' || peek() != c) return false;
    _p++;
    return true;
  }
  bool atEnd() { return peek() == '\0'; }
  bool digit() { const char c = peek(); return c >= '0' && c <= '9'; }
  // One to maxDigits digits, and no digit after them.
  bool number(uint32_t& out, uint8_t maxDigits) {
    if (!digit()) return false;
    out = 0;
    for (uint8_t n = 0; digit(); n++) {
      if (n == maxDigits) return false;
      out = out * 10 + (uint32_t)(peek() - '0');
      _p++;
    }
    return true;
  }

 private:
  const char* _p;
};

constexpr uint8_t kSecondsDigits = 5;
constexpr char kBadTime[] = "the time is whole seconds, 0 to 99999";

bool takePrefix(Reader& r) { return r.take('#') && r.take('S') && r.take('M'); }

const char* readLights(Reader& r, uint8_t& lights) {
  if (!r.take(':')) return nullptr;                   // none named: the default stays
  lights = 0;
  for (;;) {
    const uint8_t bit = r.take('L') ? LEFT : r.take('M') ? MIDDLE : r.take('R') ? RIGHT : 0;
    if (!bit) break;
    if (lights & bit) return "each light once";
    lights |= bit;
  }
  return lights ? nullptr : "after : come the lights, L M R";
}

const char* readSpeed(Reader& r, uint8_t& speed) {
  if (!r.take(',')) return nullptr;
  if (r.take('R')) { speed = RANDOM; return nullptr; }
  uint32_t n = 0;
  if (!r.number(n, 2) || n < 1 || n > MAX_SPEED) return "the speed is 1 to 20 flashes a second, or R for random";
  speed = (uint8_t)n;
  return nullptr;
}

}  // namespace

bool isOurs(const char* line) {
  Reader r(line);
  return takePrefix(r);
}

bool parse(const char* line, Command& out, const char*& why) {
  Command c;
  Reader r(line);
  why = nullptr;
  if (!takePrefix(r)) why = "the line doesn't start with #SM";
  else if (r.take('X')) c.verb = Verb::Off;
  else if (r.take('I')) c.verb = Verb::Info;
  else if (r.take('Q')) c.verb = Verb::State;
  else if (r.take('S')) { c.verb = Verb::Smoke; c.seconds = 3; }
  else if (r.take('F')) { c.verb = Verb::Fans; c.seconds = 5; }
  else if (r.take('L')) { c.verb = Verb::Lights; c.lights = ALL_LIGHTS; c.seconds = 3; }
  else if (r.take('T')) { c.verb = Verb::Strobe; c.lights = ALL_LIGHTS; c.speed = 3; c.seconds = 1; }
  else why = "after #SM comes S F L T X I or Q";

  if (!why && (c.verb == Verb::Smoke || c.verb == Verb::Fans)) {
    if (r.digit() && !r.number(c.seconds, kSecondsDigits)) why = kBadTime;
  } else if (!why && (c.verb == Verb::Lights || c.verb == Verb::Strobe)) {
    const bool named = r.peek() == ':';
    why = readLights(r, c.lights);
    if (!why && named && c.verb == Verb::Strobe) why = readSpeed(r, c.speed);
    if (!why && r.take('|') && !r.number(c.seconds, kSecondsDigits)) why = kBadTime;
  }
  if (!why && !r.atEnd()) why = "something is left over at the end of the line";
  out = why ? Command{} : c;
  return !why;
}

bool isOff(const char* line) {
  Command c;
  const char* why;
  return parse(line, c, why) && c.verb == Verb::Off;
}

}  // namespace smokecell
