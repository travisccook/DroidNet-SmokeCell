// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
// From DroidNet-WLEDController (same author).
// Turns bytes from a serial port into lines. CR or LF ends a line. One that is too long is dropped whole, never cut.
#pragma once
#include <stdint.h>

constexpr uint8_t kLineMax = 63;                      // characters

class LineReader {
 public:
  // True when `c` ended a line that has something in it: line() holds it until the next call.
  bool add(char c) {
    if (c == '\r' || c == '\n') {
      const bool good = _len > 0 && !_tooLong;
      if (_tooLong) _dropped++;
      _text[_len] = '\0';
      _len = 0;
      _tooLong = false;
      return good;
    }
    if (c == '\0') return false;
    if (_len < kLineMax) _text[_len++] = c;
    else _tooLong = true;
    return false;
  }
  const char* line() const { return _text; }
  uint32_t dropped() const { return _dropped; }

 private:
  char _text[kLineMax + 1] = {};
  uint8_t _len = 0;
  bool _tooLong = false;
  uint32_t _dropped = 0;
};
