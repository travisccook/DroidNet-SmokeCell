// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
// The six wires: three relays (high = on) and the lights' three dim pins (high = lit).
#pragma once
#include "cell.h"

namespace outputs {

void begin();                                         // all off, also before any later restart. The first thing setup() does
void write(const smokecell::Pins& p);
void allOffNow();                                     // at once, whatever the cell says: before an update or a restart

}  // namespace outputs
