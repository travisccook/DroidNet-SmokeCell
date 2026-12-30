// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
// The version the board announces: the base, then the commit it was built from. Two builds never share one, so it says
// whether an update took. tools/release_esp32.py reads the base from here.
#pragma once

#define SM_FW_BASE "1.0.0"
#ifndef SM_COMMIT
#define SM_COMMIT "unknown"
#endif
#define SM_FW_VERSION SM_FW_BASE "-" SM_COMMIT

static_assert(sizeof(SM_FW_VERSION) <= 28, "the mesh keeps 27 characters of the version");
