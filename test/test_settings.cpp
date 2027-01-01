// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
#include <string>

#include "check.h"
#include "settings.h"
using namespace smokecell;

static Settings typed(std::initializer_list<const char*> lines) {
  Settings s;
  for (const char* l : lines) {
    MeshLine m; const char* why = nullptr;
    CHECKF(parseMesh(l, m, why), "%s", l);
    apply(m, s);
  }
  return s;
}
static void refused(const char* line) {
  MeshLine m; const char* why = nullptr;
  CHECKF(!parseMesh(line, m, why), "%s", line);
  CHECKF(why && *why, "no reason for %s", line);
  CHECKF(!why || !strstr(why, "s3cret"), "the reason repeats %s", line);
}
static std::string text(const Settings& s) {
  char t[200];
  CHECK(formatMesh(t, sizeof t, s));
  return t;
}
static bool same(const Settings& a, const Settings& b) {
  return a.oct2 == b.oct2 && a.oct3 == b.oct3 && a.hasOct == b.hasOct && a.quantity == b.quantity && a.id == b.id && a.channel == b.channel &&
         !strcmp(a.password, b.password);
}

int main() {
  // Which lines are ours
  CHECK(isMesh("mesh")); CHECK(isMesh("mesh pw x")); CHECK(isMesh("  MESH q 8"));
  CHECK(!isMesh("meshpw x")); CHECK(!isMesh("#SMX")); CHECK(!isMesh("")); CHECK(!isMesh("mes"));

  // As in the README
  const Settings s = typed({"mesh oct D3 3b", "mesh pw s3cret Word", "mesh q 8"});
  CHECK(s.oct2 == 0xD3); CHECK(s.oct3 == 0x3B); CHECK(s.hasOct); CHECK(s.quantity == 8); CHECK(s.id == 18); CHECK(s.channel == 1);
  CHECK(!strcmp(s.password, "s3cret Word"));          // capitals and spaces inside are kept
  CHECK(complete(s));
  const Settings more = typed({"Mesh ID 7", "mesh  ch  11 ", "MESH Q 20"});
  CHECK(more.id == 7); CHECK(more.channel == 11); CHECK(more.quantity == 20);

  // Complete only with all three
  CHECK(!complete(Settings()));
  CHECK(!complete(typed({"mesh oct 00 00", "mesh pw x"})));
  CHECK(!complete(typed({"mesh oct 00 00", "mesh q 1"})));
  CHECK(!complete(typed({"mesh pw x", "mesh q 1"})));
  CHECK(complete(typed({"mesh oct 00 00", "mesh pw x", "mesh q 1"})));

  // Show, restart, off
  MeshLine m; const char* why = nullptr;
  CHECK(parseMesh("mesh", m, why) && m.verb == MeshVerb::Show);
  CHECK(parseMesh("mesh restart", m, why) && m.verb == MeshVerb::Restart);
  Settings off = s;
  apply(m, off); CHECK(same(off, s));
  CHECK(parseMesh("mesh off", m, why)); apply(m, off);
  CHECK(!complete(off)); CHECK(off.password[0] == 0); CHECK(off.quantity == 8);
  for (char c : off.password) CHECK(c == 0);          // nothing of it left behind

  // The longest password, and one more
  const std::string p39(39, 'a');
  CHECK(!strcmp(typed({("mesh pw " + p39).c_str()}).password, p39.c_str()));
  refused(("mesh pw s3cret" + p39).c_str());
  const Settings shorter = typed({("mesh pw " + p39).c_str(), "mesh pw b"});
  CHECK(!strcmp(shorter.password, "b")); CHECK(shorter.password[2] == 0 && shorter.password[38] == 0);

  for (const char* bad : {"mesh pw", "mesh pw ", "mesh pw s3cret^", "mesh pw s3cret,", "mesh pw s3cret;", "mesh pw s3cret\t", "mesh pw s3cret\xC3\xA9",
                          "mesh pw s3cret ", "mesh pw  s3cret", "mesh password s3cret", "mesh s3cret", "mesh oct", "mesh oct D3", "mesh oct D33B", "mesh oct D3 3B 00",
                          "mesh oct 0xD3 0x3B", "mesh oct G3 3B", "mesh q", "mesh q 0", "mesh q 21", "mesh q -1", "mesh q 8x", "mesh q 8 9", "mesh q 264", "mesh q 99999999999",
                          "mesh id 0", "mesh id 20", "mesh ch 0", "mesh ch 12", "mesh off now", "mesh restart s3cret"}) refused(bad);

  // What is shown
  CHECK(text(s) == "mesh settings: oct D3 3B, q 8, id 18, ch 1, password set");
  CHECK(text(Settings()) == "mesh settings: oct -, q -, id 18, ch 1, password not set. Still needed: mesh oct, mesh q, mesh pw");
  CHECK(text(off) == "mesh settings: oct D3 3B, q 8, id 18, ch 1, password not set. Still needed: mesh pw");
  char tiny[20]; CHECK(!formatMesh(tiny, sizeof tiny, s));

  // The bytes of version 1. Never change these: cells in droids have them.
  const Settings all = typed({"mesh oct D3 3B", "mesh pw Ab9", "mesh q 8", "mesh id 7", "mesh ch 6"});
  uint8_t v1[kPacked] = {1, 0xD3, 0x3B, 1, 8, 7, 6, 'A', 'b', '9'};
  uint8_t b[kPacked]; pack(all, b);
  CHECK(!memcmp(b, v1, sizeof b));
  Settings back; CHECK(unpack(v1, sizeof v1, back)); CHECK(same(back, all));
  pack(Settings(), b); CHECK(unpack(b, sizeof b, back)); CHECK(same(back, Settings()));
  uint8_t later[60] = {}; memcpy(later, v1, sizeof v1); later[0] = 2; later[55] = 9;   // written by a newer version
  CHECK(unpack(later, sizeof later, back)); CHECK(same(back, all));

  // Damaged: nothing is taken
  auto bad = [&](size_t at, uint8_t v) { uint8_t d[kPacked]; memcpy(d, v1, sizeof d); d[at] = v; Settings o = s; CHECKF(!unpack(d, sizeof d, o), "byte %d = %d", (int)at, v); CHECK(same(o, s)); };
  bad(0, 0); bad(3, 2); bad(4, 21); bad(5, 0); bad(5, 20); bad(6, 0); bad(6, 12); bad(8, ','); bad(8, 0x1F); bad(8, 0xFF); bad(46, 'x');
  for (size_t n = 0; n < kPacked; n++) { Settings o; CHECK(!unpack(v1, n, o)); }
  { Settings o; CHECK(!unpack(nullptr, 0, o)); }

  // What is stored wins, also "mesh off"
  Settings got;
  CHECK(choose(v1, sizeof v1, &s, got) == From::Stored); CHECK(same(got, all));
  CHECK(choose(nullptr, 0, &s, got) == From::BuiltIn); CHECK(same(got, s));
  uint8_t broken[3] = {1, 2, 3};
  CHECK(choose(broken, 3, &s, got) == From::BuiltIn); CHECK(same(got, s));
  CHECK(choose(nullptr, 0, nullptr, got) == From::Nothing); CHECK(same(got, Settings()));
  pack(off, b); CHECK(choose(b, sizeof b, &s, got) == From::Stored); CHECK(!complete(got));
  return done("settings");
}
