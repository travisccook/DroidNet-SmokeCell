// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
// The mesh settings in flash, in the NVS partition: an update over the mesh doesn't touch it, a USB flash of the full image
// erases it. What they mean and which are valid: lib/SmokeCell/src/settings.h. Not encrypted.
#pragma once
#include <Preferences.h>
#include <string.h>

#include "mesh_fingerprint.h"
#include "settings.h"

namespace settings_store {

constexpr const char* SPACE = "smokemesh";

inline size_t read(uint8_t* out, size_t size) {       // 0: nothing there
  Preferences prefs;
  if (!prefs.begin(SPACE, true)) return 0;
  const size_t have = prefs.isKey("cfg") ? prefs.getBytesLength("cfg") : 0;
  const size_t n = have && have <= size ? prefs.getBytes("cfg", out, size) : 0;
  prefs.end();
  return n;
}

// True only when flash gives back what was written.
inline bool write(const smokecell::Settings& s) {
  uint8_t data[smokecell::kPacked], check[smokecell::kPacked];
  smokecell::pack(s, data);
  Preferences prefs;
  if (!prefs.begin(SPACE, false)) return false;
  const bool good = prefs.putBytes("cfg", data, sizeof data) == sizeof data && prefs.getBytes("cfg", check, sizeof check) == sizeof check &&
                    memcmp(data, check, sizeof data) == 0;
  prefs.end();
  return good;
}

inline uint32_t fingerprint(const smokecell::Settings& s) { return meshFingerprint(s.oct2, s.oct3, s.password); }

// The channel the mesh moved to, kept apart from the one typed in. It belongs to one mesh, hence the fingerprint. 0: none.
inline uint8_t movedChannel(const smokecell::Settings& s) {
  Preferences prefs;
  if (!prefs.begin(SPACE, true)) return 0;
  const uint8_t ch = prefs.isKey("ch") && prefs.isKey("fp") && prefs.getULong("fp", 0) == fingerprint(s) ? prefs.getUChar("ch", 0) : 0;
  prefs.end();
  return ch;
}
inline void saveMoved(const smokecell::Settings& s, uint8_t channel) {
  Preferences prefs;
  if (!prefs.begin(SPACE, false)) return;
  prefs.putUChar("ch", channel);
  prefs.putULong("fp", fingerprint(s));
  prefs.end();
}
inline void forgetMoved() {
  Preferences prefs;
  if (!prefs.begin(SPACE, false)) return;
  if (prefs.isKey("ch")) prefs.remove("ch");
  prefs.end();
}

}  // namespace settings_store
