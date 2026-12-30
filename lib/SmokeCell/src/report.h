// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
// The answers to #SMI and #SMQ.
#pragma once
#include <stddef.h>
#include <stdint.h>

#include "cell.h"

namespace smokecell {

enum class Start : uint8_t { PowerOn, Brownout, Crash, Hung, Restart, Other };      // why the board last started
bool wasFault(Start s);

// Both answer with the length, or 0 when the text doesn't fit.
int formatInfo(char* out, size_t cap, const char* version, const char* slot);
int formatState(char* out, size_t cap, const Left& l, Start start, uint32_t upSeconds);

}  // namespace smokecell
