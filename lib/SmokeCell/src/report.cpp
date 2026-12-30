// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
#include "report.h"

#include <stdio.h>

namespace smokecell {
namespace {

int fits(int n, size_t cap) { return n > 0 && (size_t)n < cap ? n : 0; }

const char* word(Start s) {
  switch (s) {
    case Start::PowerOn:  return "power-on";
    case Start::Brownout: return "brownout";
    case Start::Crash:    return "crash";
    case Start::Hung:     return "hung";
    case Start::Restart:  return "restart";
    case Start::Other:    break;
  }
  return "other";
}

}  // namespace

bool wasFault(Start s) { return s == Start::Brownout || s == Start::Crash || s == Start::Hung; }

int formatInfo(char* out, size_t cap, const char* version, const char* slot) {
  return fits(snprintf(out, cap, "#SM:INFO ver=%s board=qtpys3 slot=%s", version, slot), cap);
}

int formatState(char* out, size_t cap, const Left& l, Start start, uint32_t upSeconds) {
  char smoke[12] = "held";
  if (!l.held) snprintf(smoke, sizeof smoke, "%lu", (unsigned long)l.smoke);
  return fits(snprintf(out, cap, "#SM:STATE smoke=%s fans=%lu left=%lu middle=%lu right=%lu start=%s up=%lu", smoke, (unsigned long)l.fans,
                       (unsigned long)l.light[0], (unsigned long)l.light[1], (unsigned long)l.light[2], word(start), (unsigned long)upSeconds), cap);
}

}  // namespace smokecell
