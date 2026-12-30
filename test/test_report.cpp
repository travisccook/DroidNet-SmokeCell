// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "report.h"
using namespace smokecell;

static void same(const char* got, int n, const char* want) { CHECKF(strcmp(got, want) == 0 && n == (int)strlen(want), "%s", got); }

int main() {
  char t[200];
  same(t, formatInfo(t, sizeof t, "1.0.0-abc1234", "app0"), "#SM:INFO ver=1.0.0-abc1234 board=qtpys3 slot=app0");
  const char want[] = "#SM:INFO ver=1.0.0-abc1234 board=qtpys3 slot=app0";
  CHECK(formatInfo(t, sizeof want, "1.0.0-abc1234", "app0") == (int)strlen(want));
  CHECK(formatInfo(t, sizeof want - 1, "1.0.0-abc1234", "app0") == 0);

  Left l;
  l.smoke = 3; l.light[1] = 2;
  same(t, formatState(t, sizeof t, l, Start::PowerOn, 125), "#SM:STATE smoke=3 fans=0 left=0 middle=2 right=0 start=power-on up=125");
  l.held = true;
  same(t, formatState(t, sizeof t, l, Start::Brownout, 1), "#SM:STATE smoke=held fans=0 left=0 middle=2 right=0 start=brownout up=1");
  l = Left();
  same(t, formatState(t, sizeof t, l, Start::Crash, 0), "#SM:STATE smoke=0 fans=0 left=0 middle=0 right=0 start=crash up=0");
  same(t, formatState(t, sizeof t, l, Start::Hung, 0), "#SM:STATE smoke=0 fans=0 left=0 middle=0 right=0 start=hung up=0");
  same(t, formatState(t, sizeof t, l, Start::Restart, 0), "#SM:STATE smoke=0 fans=0 left=0 middle=0 right=0 start=restart up=0");
  same(t, formatState(t, sizeof t, l, Start::Other, 0), "#SM:STATE smoke=0 fans=0 left=0 middle=0 right=0 start=other up=0");

  l.smoke = l.fans = l.light[0] = l.light[1] = l.light[2] = 99999;
  const int longest = formatState(t, sizeof t, l, Start::Brownout, 0xFFFFFFFFu);
  CHECKF(longest > 0 && longest + 3 <= 187, "%d", longest);     // ";S0" goes in front on the mesh
  CHECK(formatState(t, (size_t)longest, l, Start::Brownout, 0xFFFFFFFFu) == 0);

  CHECK(wasFault(Start::Brownout) && wasFault(Start::Crash) && wasFault(Start::Hung));
  CHECK(!wasFault(Start::PowerOn) && !wasFault(Start::Restart) && !wasFault(Start::Other));
  return done("report");
}
