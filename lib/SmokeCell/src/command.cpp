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

// The values after the lights, each with its comma. One that isn't there keeps its default, and then none may follow.
const char* readSpeed(Reader& r, uint8_t& speed, bool random, const char* wrong) {
  if (!r.take(',')) return nullptr;
  if (random && r.take('R')) { speed = RANDOM; return nullptr; }
  uint32_t n = 0;
  if (!r.number(n, 2) || n < 1 || n > MAX_SPEED) return wrong;
  speed = (uint8_t)n;
  return nullptr;
}

const char* readBrightness(Reader& r, uint8_t& brightness) {
  if (!r.take(',')) return nullptr;
  uint32_t n = 0;
  if (!r.number(n, 3) || n < 1 || n > 100) return "the brightness is 1 to 100";
  brightness = (uint8_t)n;
  return nullptr;
}

const char* readFade(Reader& r, uint32_t& seconds) {
  return r.take(',') && !r.number(seconds, kSecondsDigits) ? "a fade is whole seconds, 0 to 99999" : nullptr;
}

const char* readValues(Reader& r, Command& c) {
  const char* why = nullptr;
  switch (c.verb) {
    case Verb::Strobe:
      why = readSpeed(r, c.speed, true, "the speed is 1 to 20 flashes a second, or R for random");
      return why ? why : readBrightness(r, c.brightness);
    case Verb::Chase:
      why = readSpeed(r, c.speed, false, "the speed is 1 to 20 lights a second");
      return why ? why : readBrightness(r, c.brightness);
    case Verb::Pulse:
      why = readBrightness(r, c.brightness);
      return why ? why : readSpeed(r, c.speed, false, "a breath is 1 to 20 seconds");
    case Verb::Glow:
      why = readBrightness(r, c.brightness);
      if (!why) why = readFade(r, c.up);
      return why ? why : readFade(r, c.down);
    default: return readBrightness(r, c.brightness);
  }
}

// A light line before its values are read: all three lights, full brightness.
void lightLine(Command& c, Verb verb, uint32_t seconds, uint8_t speed = 0) {
  c.verb = verb;
  c.lights = ALL_LIGHTS;
  c.brightness = 100;
  c.speed = speed;
  c.seconds = seconds;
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
  else if (r.take('L')) lightLine(c, Verb::Lights, 3);
  else if (r.take('T')) lightLine(c, Verb::Strobe, 1, 3);
  else if (r.take('G')) { lightLine(c, Verb::Glow, 5); c.up = c.down = 1; }
  else if (r.take('P')) lightLine(c, Verb::Pulse, 6, 3);
  else if (r.take('K')) lightLine(c, Verb::Flicker, 5);
  else if (r.take('Z')) lightLine(c, Verb::Sparks, 3);
  else if (r.take('U')) lightLine(c, Verb::Surge, 3);
  else if (r.take('D')) lightLine(c, Verb::Dying, 6);
  else if (r.take('C')) lightLine(c, Verb::Chase, 3, 4);
  else why = "after #SM comes S F L T G P K Z U D C X I or Q";

  if (!why && (c.verb == Verb::Smoke || c.verb == Verb::Fans)) {
    if (r.digit() && !r.number(c.seconds, kSecondsDigits)) why = kBadTime;
  } else if (!why && c.lights) {
    const bool named = r.peek() == ':';
    why = readLights(r, c.lights);
    if (!why && named) why = readValues(r, c);
    if (!why && c.verb == Verb::Chase && !(c.lights & (c.lights - 1))) why = "a chase needs two or three lights";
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
