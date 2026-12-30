// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "mesh/restart_limit.h"

int main() {
  RestartCount c;
  memset(&c, 0xA5, sizeof c);
  CHECK(!c.valid());                                  // after power-on the memory holds anything
  memset(&c, 0, sizeof c);
  CHECK(!c.valid());
  c.set(2);
  CHECK(c.valid() && c.count == 2);
  c.count = 3;
  CHECK(!c.valid());

  CHECK(mayRestart(0, 0) && mayRestart(1, 0));
  CHECK(!mayRestart(2, 0) && !mayRestart(2, 3599999));
  CHECK(mayRestart(2, 3600000) && mayRestart(200, 3600000));

  CHECK(cured(600000, 0, 59999));
  CHECK(!cured(599999, 0, 0));
  CHECK(!cured(600000, 1, 0));
  CHECK(!cured(600000, 0, 60000));
  return done("restart_limit");
}
