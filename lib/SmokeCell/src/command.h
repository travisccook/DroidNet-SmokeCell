// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
// The #SM lines. What each one does: docs/COMMANDS.md.
#pragma once
#include <stdint.h>

namespace smokecell {

enum : uint8_t { LEFT = 1, MIDDLE = 2, RIGHT = 4, ALL_LIGHTS = 7 };
enum class Verb : uint8_t { None, Smoke, Fans, Lights, Strobe, Glow, Pulse, Flicker, Sparks, Surge, Dying, Chase, Off, Info, State };

constexpr uint8_t RANDOM = 0;                         // Command::speed of a random strobe
constexpr uint8_t MAX_SPEED = 20;

struct Command {
  Verb     verb = Verb::None;
  uint8_t  lights = 0;                                // which ones, for Lights to Chase
  uint8_t  speed = 0;                                 // Strobe: flashes a second, or RANDOM. Pulse: seconds per breath. Chase: lights a second
  uint8_t  brightness = 0;                            // 1 to 100, for Lights to Chase
  uint32_t up = 0, down = 0;                          // Glow: seconds of the two fades
  uint32_t seconds = 0;                               // 0: off
};

bool isOurs(const char* line);                        // it starts with #SM
// Capital or small letters and spaces make no difference. False: out.verb is None and why says what is wrong.
bool parse(const char* line, Command& out, const char*& why);
bool isOff(const char* line);                         // it is #SMX. Safe on the Wi-Fi task

}  // namespace smokecell
