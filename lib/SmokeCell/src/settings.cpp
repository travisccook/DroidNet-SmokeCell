// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
#include "settings.h"

#include <stdio.h>
#include <string.h>

namespace smokecell {
namespace {

constexpr uint8_t kVersion = 1;
constexpr size_t kPasswordAt = 7;
static_assert(kPasswordAt + sizeof(Settings::password) == kPacked, "the bytes in flash");

char lower(char c) { return c >= 'A' && c <= 'Z' ? (char)(c + 32) : c; }

// Is the next word this one? Then `p` moves to right behind it.
bool word(const char*& p, const char* expected) {
  const char* q = p;
  while (*q == ' ') q++;
  for (; *expected; expected++, q++) if (lower(*q) != *expected) return false;
  if (*q && *q != ' ') return false;
  p = q;
  return true;
}

bool atEnd(const char* p) {
  while (*p == ' ') p++;
  return !*p;
}

bool number(const char*& p, int lo, int hi, uint8_t& out) {
  while (*p == ' ') p++;
  int v = 0, digits = 0;
  for (; *p >= '0' && *p <= '9'; p++) {
    if (++digits > 3) return false;
    v = v * 10 + (*p - '0');
  }
  if (!digits || (*p && *p != ' ') || v < lo || v > hi) return false;
  out = (uint8_t)v;
  return true;
}

bool hexByte(const char*& p, uint8_t& out) {
  while (*p == ' ') p++;
  int v = 0;
  for (int i = 0; i < 2; i++, p++) {
    const char c = lower(*p);
    if (c >= '0' && c <= '9') v = v * 16 + (c - '0');
    else if (c >= 'a' && c <= 'f') v = v * 16 + (c - 'a' + 10);
    else return false;
  }
  if (*p && *p != ' ') return false;
  out = (uint8_t)v;
  return true;
}

// The signs a WCB's password can have. One it can't have is a typing mistake.
bool passwordSign(char c) { return c >= 0x20 && c <= 0x7E && c != '^' && c != ',' && c != ';'; }

bool validNumbers(uint8_t quantity, uint8_t id, uint8_t channel) {
  return quantity <= 20 && id >= 1 && id <= 19 && channel >= 1 && channel <= 11;
}

}  // namespace

bool isMesh(const char* line) { return word(line, "mesh"); }

bool parseMesh(const char* line, MeshLine& out, const char*& why) {
  const char* p = line;
  MeshLine m;
  why = "not a mesh line";
  if (!word(p, "mesh")) return false;
  if (atEnd(p)) { out = m; return true; }

  if (word(p, "pw")) {
    m.verb = MeshVerb::Password;
    why = "mesh pw <password>: 1 to 39 characters, one space before it and none after, no ^ , ;";
    if (*p == ' ') p++;
    const size_t n = strlen(p);
    if (n < 1 || n >= sizeof m.password || p[0] == ' ' || p[n - 1] == ' ') return false;
    for (size_t i = 0; i < n; i++) if (!passwordSign(p[i])) return false;
    memcpy(m.password, p, n);
    out = m;
    return true;
  }

  bool good;
  if (word(p, "oct"))          { m.verb = MeshVerb::Octets;   why = "mesh oct <hh> <hh>, like mesh oct D3 3B"; good = hexByte(p, m.a) && hexByte(p, m.b); }
  else if (word(p, "q"))       { m.verb = MeshVerb::Quantity; why = "mesh q <1-20>: how many WCBs";   good = number(p, 1, 20, m.a); }
  else if (word(p, "id"))      { m.verb = MeshVerb::Id;       why = "mesh id <1-19>: the cell's number"; good = number(p, 1, 19, m.a); }
  else if (word(p, "ch"))      { m.verb = MeshVerb::Channel;  why = "mesh ch <1-11>: the mesh's channel"; good = number(p, 1, 11, m.a); }
  else if (word(p, "off"))     { m.verb = MeshVerb::Off;      why = "mesh off, nothing after it";     good = true; }
  else if (word(p, "restart")) { m.verb = MeshVerb::Restart;  why = "mesh restart, nothing after it"; good = true; }
  else { why = "mesh, or mesh with oct, pw, q, id, ch, off or restart"; return false; }
  if (!good || !atEnd(p)) return false;
  out = m;
  return true;
}

void apply(const MeshLine& m, Settings& s) {
  switch (m.verb) {
    case MeshVerb::Password: memcpy(s.password, m.password, sizeof s.password); break;
    case MeshVerb::Octets:   s.oct2 = m.a; s.oct3 = m.b; s.hasOct = true; break;
    case MeshVerb::Quantity: s.quantity = m.a; break;
    case MeshVerb::Id:       s.id = m.a; break;
    case MeshVerb::Channel:  s.channel = m.a; break;
    case MeshVerb::Off:      memset(s.password, 0, sizeof s.password); break;
    case MeshVerb::Show: case MeshVerb::Restart: break;
  }
}

bool complete(const Settings& s) { return s.hasOct && s.quantity && s.password[0]; }

bool formatMesh(char* out, size_t size, const Settings& s) {
  char oct[6] = "-", q[4] = "-";
  if (s.hasOct) snprintf(oct, sizeof oct, "%02X %02X", s.oct2, s.oct3);
  if (s.quantity) snprintf(q, sizeof q, "%u", (unsigned)s.quantity);
  const char* missing[3];
  int n = 0;
  if (!s.hasOct) missing[n++] = "mesh oct";
  if (!s.quantity) missing[n++] = "mesh q";
  if (!s.password[0]) missing[n++] = "mesh pw";
  const int len = snprintf(out, size, "mesh settings: oct %s, q %s, id %u, ch %u, password %s%s%s%s%s%s%s", oct, q, (unsigned)s.id, (unsigned)s.channel,
                           s.password[0] ? "set" : "not set", n ? ". Still needed: " : "", n ? missing[0] : "", n > 1 ? ", " : "", n > 1 ? missing[1] : "",
                           n > 2 ? ", " : "", n > 2 ? missing[2] : "");
  return len > 0 && (size_t)len < size;
}

void pack(const Settings& s, uint8_t (&out)[kPacked]) {
  const uint8_t head[kPasswordAt] = {kVersion, s.oct2, s.oct3, (uint8_t)(s.hasOct ? 1 : 0), s.quantity, s.id, s.channel};
  memcpy(out, head, sizeof head);
  memcpy(out + kPasswordAt, s.password, sizeof s.password);
}

bool unpack(const uint8_t* data, size_t n, Settings& out) {
  if (!data || n < kPacked || data[0] < 1 || data[3] > 1 || !validNumbers(data[4], data[5], data[6])) return false;
  const uint8_t* pw = data + kPasswordAt;
  bool ended = false;
  for (size_t i = 0; i < sizeof out.password; i++) {
    if (!pw[i]) ended = true;
    else if (ended || !passwordSign((char)pw[i])) return false;
  }
  if (!ended) return false;
  Settings s;
  s.oct2 = data[1];
  s.oct3 = data[2];
  s.hasOct = data[3] == 1;
  s.quantity = data[4];
  s.id = data[5];
  s.channel = data[6];
  memcpy(s.password, pw, sizeof s.password);
  out = s;
  return true;
}

From choose(const uint8_t* stored, size_t n, const Settings* builtIn, Settings& out) {
  out = Settings();
  if (unpack(stored, n, out)) return From::Stored;
  if (!builtIn) return From::Nothing;
  out = *builtIn;
  return From::BuiltIn;
}

}  // namespace smokecell
