// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
#include <string>

#include "check.h"
#include "line_reader.h"

static std::string feed(LineReader& r, const std::string& bytes) {      // the lines that came out, each with a /
  std::string out;
  for (char c : bytes) if (r.add(c)) out += std::string(r.line()) + "/";
  return out;
}

int main() {
  LineReader r;
  CHECK(feed(r, "#SMS5\r\n#SMX\n") == "#SMS5/#SMX/");
  CHECK(feed(r, "\r\n\n") == "");
  CHECK(feed(r, "#SM") == "");
  CHECK(feed(r, "X\r") == "#SMX/");
  const std::string fits(63, 'a'), tooLong = "#SMS5" + std::string(59, ' ');
  CHECK(feed(r, fits + "\n") == fits + "/");
  CHECK(tooLong.size() == 64);
  CHECK(feed(r, tooLong + "\n") == "");              // whole or not at all, never "#SMS5"
  CHECK(r.dropped() == 1);
  CHECK(feed(r, "#SMX\n") == "#SMX/");
  return done("line_reader");
}
