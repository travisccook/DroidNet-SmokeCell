// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
// How often the board may restart itself because the mesh can't hear it. After warm_state.h in DroidNet-FlthyHPs (same
// author), without the settings that one keeps: nothing about smoke, fans or lights survives a restart here.
#pragma once
#include <stdint.h>

// In memory that a restart leaves alone and a power-off doesn't. The sum tells the two apart.
struct RestartCount {
  uint32_t magic;
  uint32_t count;                                     // restarts in a row that didn't help
  uint32_t sum;
  void set(uint32_t n) { magic = kMagic; count = n; sum = kMagic ^ (n * 31u + 7u); }
  bool valid() const { return magic == kMagic && sum == (kMagic ^ (count * 31u + 7u)); }
  static constexpr uint32_t kMagic = 0x534D4331;      // "SMC1"
};

// Two restarts in a row, then one an hour.
inline bool mayRestart(uint32_t count, uint32_t uptimeMs) { return count < 2 || uptimeMs >= 3600000UL; }

// The count starts over only when the mesh still hears the board ten minutes on: a bad link can work for the first
// seconds after a start and then go, which must not look like a cure.
inline bool cured(uint32_t uptimeMs, uint8_t level, uint32_t sinceProofMs) { return uptimeMs >= 600000UL && level == 0 && sinceProofMs < 60000UL; }
