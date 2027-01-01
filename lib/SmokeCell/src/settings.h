// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
// The mesh settings a builder types in over USB: reading the "mesh" lines, checking them, and the bytes kept in flash.
// The lines are those of DroidNet-HoloLifter and DroidNet-HoloFan. Nothing in here ever puts the password into a text.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace smokecell {

struct Settings {
  uint8_t oct2 = 0, oct3 = 0;
  bool    hasOct = false;                             // 00 00 may be meant
  uint8_t quantity = 0;                               // WCBs in the droid. 0: not given yet
  uint8_t id = 18;
  uint8_t channel = 1;
  char    password[40] = {};                          // empty: not given, and the cell stays off the mesh
};

enum class MeshVerb : uint8_t { Show, Password, Octets, Quantity, Id, Channel, Off, Restart };
struct MeshLine {
  MeshVerb verb = MeshVerb::Show;
  uint8_t  a = 0, b = 0;
  char     password[40] = {};
};

bool isMesh(const char* line);                        // its first word is "mesh"
bool parseMesh(const char* line, MeshLine& out, const char*& why);   // why never holds anything that was typed
void apply(const MeshLine& m, Settings& s);           // Show and Restart change nothing

bool complete(const Settings& s);                     // enough to join a mesh
bool formatMesh(char* out, size_t size, const Settings& s);

// The bytes in flash. Byte 0 is the version. A later version only adds bytes at the end, so that old and new firmware can read
// each other's: an update must not lose the settings, and neither must going back.
constexpr size_t kPacked = 47;
void pack(const Settings& s, uint8_t (&out)[kPacked]);
bool unpack(const uint8_t* data, size_t n, Settings& out);   // false: not ours or damaged; out is as it was

enum class From : uint8_t { Stored, BuiltIn, Nothing };
// What is stored wins. builtIn: compiled in, or nullptr.
From choose(const uint8_t* stored, size_t n, const Settings* builtIn, Settings& out);

}  // namespace smokecell
