// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
// Each effect's level over time. test_cell.cpp has the timers, the relay and the mix of effects.
#include "cell.h"
#include "check.h"
#include "light.h"
using namespace smokecell;

static Command command(const char* line) {
  Command c;
  const char* why = "";
  CHECKF(parse(line, c, why), "'%s': %s", line, why);
  return c;
}
// One light, started at a time that isn't 0
struct One {
  static constexpr uint32_t T0 = 0xFFFFFFFFu - 1500;          // the clock starts over during every test
  Light light;
  One(const char* line, uint32_t seed = 1, uint8_t index = 0) { light.seed(seed); light.start(command(line), index, T0); }
  uint32_t at(uint32_t ms) { light.timer.update(T0 + ms); return light.level(T0 + ms); }
};

static void steady_has_its_brightness_and_ends() {
  One full("#SML"), dim("#SML:L,40|2"), least("#SML:L,1|2");
  for (uint32_t t = 0; t < 3000; t++) CHECK(full.at(t) == FULL);
  CHECK(full.at(3000) == 0);
  for (uint32_t t = 0; t < 2000; t++) { CHECK(dim.at(t) == 400); CHECK(least.at(t) == 10); }
  CHECK(dim.at(2000) == 0);
}

static void strobe_has_its_brightness() {
  One s("#SMT:L,2,40|2");
  CHECK(s.at(0) == 400 && s.at(166) == 400 && s.at(167) == 0 && s.at(499) == 0 && s.at(500) == 400);
  One r("#SMT:L,R,40|20");
  bool on = false, off = false;
  for (uint32_t t = 0; t < 20000; t++) { const uint32_t v = r.at(t); CHECK(v == 0 || v == 400); on |= v > 0; off |= v == 0; }
  CHECK(on && off);
}

static void glow_fades_up_holds_and_fades_out() {
  One g("#SMG:L,80,2,3|10");
  CHECK(g.at(0) == 0 && g.at(1000) == 400 && g.at(2000) == 800 && g.at(5000) == 800 && g.at(7000) == 800);
  CHECK(g.at(8500) == 400 && g.at(9999) <= 1 && g.at(10000) == 0);
  One smooth("#SMG:L,100,2,3|10");
  uint32_t was = 0;
  for (uint32_t t = 0; t < 10000; t++) {
    const uint32_t v = smooth.at(t);
    CHECKF(t <= 7000 ? v >= was && v - was <= 1 : v <= was && was - v <= 1, "at %u: %u after %u", (unsigned)t, (unsigned)v, (unsigned)was);
    was = v;
  }
}

static void glow_without_a_fade() {
  One g("#SMG:L,100,0,0|2");
  CHECK(g.at(0) == FULL && g.at(1999) == FULL && g.at(2000) == 0);
  One down("#SMG:L,100,0,2|2");
  CHECK(down.at(0) == FULL && down.at(1000) == 500);
}

static void glow_shortens_fades_that_do_not_fit() {
  One g("#SMG:L,100,2,6|4");                                  // 1 s up, 3 s down
  CHECK(g.at(500) == 500 && g.at(1000) == FULL && g.at(2500) == 500 && g.at(3999) <= 1 && g.at(4000) == 0);
  One big("#SMG:L,100,99999,99999|99999");
  CHECK(big.at(49999500u) >= 999 && big.at(25000000u) >= 499 && big.at(25000000u) <= 501 && big.at(99998999u) <= 1);
}

static void pulse_breathes() {
  One p("#SMP:L,60,2|8");
  for (uint32_t b = 0; b < 4; b++) CHECK(p.at(b * 2000) == 60 && p.at(b * 2000 + 1000) == 600 && p.at(b * 2000 + 500) == 330);
  One q("#SMP:L,100,20|60");
  uint32_t was = q.at(0);
  for (uint32_t t = 0; t < 60000; t++) {
    const uint32_t v = q.at(t);
    CHECK(v >= 100 && v <= FULL && v - was + 1 <= 2);
    was = v;
  }
  One least("#SMP:L,1|6");
  for (uint32_t t = 0; t < 6000; t++) { const uint32_t v = least.at(t); CHECK(v >= 1 && v <= 10); }
}

static void flicker_is_mostly_lit_and_uneven() {
  for (uint32_t seed = 1; seed <= 20; seed++) {
    One f("#SMK:L,80|60", seed);
    CHECK(f.at(0) > 0);
    uint32_t bright = 0, dips = 0, black = 0, run = 0, runs = 0;
    for (uint32_t t = 0; t < 60000; t++) {
      const uint32_t v = f.at(t);
      CHECK(v <= 800);
      if (v == 0) { black++; run++; runs += run == 1; CHECKF(run <= 120, "dark for %u ms", (unsigned)run); } else run = 0;
      if (v >= 680) bright++; else if (v > 0) dips++;
    }
    CHECKF(bright > 36000 && dips > 3000 && black > 600 && runs > 10, "seed %u: bright %u, dips %u, black %u ms", (unsigned)seed, (unsigned)bright, (unsigned)dips, (unsigned)black);
  }
}

static void sparks_start_at_once_and_die_away() {
  for (uint32_t seed = 1; seed <= 20; seed++) {
    One s("#SMZ:L,50|60", seed);
    uint32_t was = 0, bursts = 0, dark = 0;
    for (uint32_t t = 0; t < 60000; t++) {
      const uint32_t v = s.at(t);
      CHECK(v <= 500);
      if (t < 50) CHECK(v == 0);                              // the lights may have no power yet: the first burst must be seen
      if (t == 50) CHECK(v > 0);
      if (v > was) { bursts++; CHECKF(v >= 300 && was == 0, "a burst from %u to %u", (unsigned)was, (unsigned)v); }
      dark += v == 0;
      was = v;
    }
    CHECKF(bursts > 80 && bursts < 400 && dark > 25000, "seed %u: %u bursts, dark %u ms", (unsigned)seed, (unsigned)bursts, (unsigned)dark);
  }
}

// A stutter that grows to six tenths, a tenth of a second of dark, and the full flash: the last 300 ms
static void surge_builds_up_to_one_flash() {
  for (const char* line : {"#SMU:L,80|1", "#SMU:L,80|3", "#SMU:L,80|20"}) for (uint32_t seed = 1; seed <= 20; seed++) {
    One s(line, seed);
    const uint32_t end = s.light.timer.ms, build = end - 400;
    uint32_t early = 0, late = 0, changes = 0, was = 0;
    for (uint32_t t = 0; t < build; t++) {
      const uint32_t v = s.at(t);
      CHECKF(v <= 480, "at %u: %u", (unsigned)t, (unsigned)v);
      if (t < build / 3) early = v > early ? v : early;
      if (t >= build / 3 * 2) late = v > late ? v : late;
      changes += (v > 0) != (was > 0); was = v;
    }
    CHECKF(late > early && early > 0, "%s, seed %u: %u, then %u", line, (unsigned)seed, (unsigned)early, (unsigned)late);
    CHECKF(changes >= 3, "%s, seed %u: %u changes", line, (unsigned)seed, (unsigned)changes);
    for (uint32_t t = build; t < build + 100; t++) CHECK(s.at(t) == 0);
    for (uint32_t t = build + 100; t < end; t++) CHECK(s.at(t) == 800);
    CHECK(s.at(end) == 0);
  }
}

// Flickers like the failing lamp, weaker and with more and longer dark, until it is out
static void dying_lamp_goes_out() {
  for (uint32_t seed = 1; seed <= 20; seed++) {
    One d("#SMD:L,80|30", seed);
    CHECK(d.at(0) > 0);
    uint32_t dark[3] = {0, 0, 0}, top[3] = {0, 0, 0};
    for (uint32_t t = 0; t < 30000; t++) {
      const uint32_t v = d.at(t), third = t / 10000;
      CHECKF(v <= 800 * (30000 - t) / 30000 + 1, "at %u: %u", (unsigned)t, (unsigned)v);
      dark[third] += v == 0;
      if (v > top[third]) top[third] = v;
    }
    CHECKF(dark[2] > 2 * dark[0], "seed %u: dark %u, %u, %u ms", (unsigned)seed, (unsigned)dark[0], (unsigned)dark[1], (unsigned)dark[2]);
    CHECKF(top[0] > 600 && top[1] < 540 && top[2] > 100 && top[2] < 270, "seed %u: top %u, %u, %u", (unsigned)seed, (unsigned)top[0], (unsigned)top[1], (unsigned)top[2]);
    CHECK(d.at(30000) == 0);
  }
}

static void chase_goes_round() {
  for (const char* line : {"#SMC:LMR,4,70|30", "#SMC:LR,4,70|30"}) {
    const uint32_t n = line[6] == 'M' ? 3 : 2;
    One a(line, 1, 0), b(line, 1, 1), c(line, 1, 2);
    for (uint32_t t = 0; t < 30000; t++) {
      const uint32_t turn = t / 250 % n;
      CHECK(a.at(t) == (turn == 0 ? 700u : 0u));
      CHECK(b.at(t) == (turn == 1 ? 700u : 0u));
      if (n == 3) CHECK(c.at(t) == (turn == 2 ? 700u : 0u));
    }
  }
}

static void every_effect_ends_on_time_also_after_the_longest() {
  for (const char* l : {"#SML", "#SMT:L,20", "#SMT:L,R", "#SMG", "#SMP:L,100,20", "#SMK", "#SMZ", "#SMU", "#SMD", "#SMC:LMR,20"}) {
    char line[40];
    snprintf(line, sizeof line, "%s|99999", l);
    One o(line);
    bool lit = false;
    for (uint32_t t = 99990000u; t < 99999000u; t++) { const uint32_t v = o.at(t); CHECK(v <= FULL); lit |= v > 0; }
    CHECKF(lit == (l[3] != 'D'), "%s", line);                 // a dying lamp is out by then
    CHECKF(o.at(99999000u) == 0, "%s", line);
  }
}

// What these lines did in the version that was on the droid before there were levels: a hash of which light is lit in each of
// 21000 ms, recorded from commit ff9d662.
static void lines_of_before_do_the_same() {
  static const struct { const char* line; uint32_t seed, hash; } before[] = {
    {"#SML|2", 1, 0x321D9813u},
    {"#SML|2", 77, 0x321D9813u},
    {"#SML:LR|1", 1, 0x08441DB7u},
    {"#SML:LR|1", 77, 0x08441DB7u},
    {"#SMT", 1, 0xC46335EAu},
    {"#SMT", 77, 0xC46335EAu},
    {"#SMT|4", 1, 0xC6411A23u},
    {"#SMT|4", 77, 0xC6411A23u},
    {"#SMT:LMR,1|3", 1, 0xA9A8673Eu},
    {"#SMT:LMR,1|3", 77, 0xA9A8673Eu},
    {"#SMT:LMR,8|10", 1, 0xA14E153Bu},
    {"#SMT:LMR,8|10", 77, 0xA14E153Bu},
    {"#SMT:L,20|5", 1, 0xDB58F07Au},
    {"#SMT:L,20|5", 77, 0xDB58F07Au},
    {"#SMT:R", 1, 0xB2753C41u},
    {"#SMT:R", 77, 0xB2753C41u},
    {"#SMT:M,R|10", 1, 0x598DB92Fu},
    {"#SMT:M,R|10", 77, 0xBE49ABD7u},
    {"#SMT:LMR,R|20", 1, 0x922C33D9u},
    {"#SMT:LMR,R|20", 77, 0xAB0BA024u},
  };
  for (const auto& b : before) {
    Cell cell(b.seed);
    uint32_t h = 2166136261u;
    for (uint32_t t = 0; t < 21000; t++) {
      if (t == 5) cell.run(command(b.line), t);
      const Pins p = cell.step(t);
      for (uint32_t v : {p.left, p.middle, p.right}) CHECK(v == 0 || v == FULL);
      h = (h ^ ((p.left ? 1u : 0u) | (p.middle ? 2u : 0u) | (p.right ? 4u : 0u))) * 16777619u;
    }
    CHECKF(h == b.hash, "'%s', seed %u", b.line, (unsigned)b.seed);
  }
}

int main() {
  steady_has_its_brightness_and_ends();
  strobe_has_its_brightness();
  glow_fades_up_holds_and_fades_out();
  glow_without_a_fade();
  glow_shortens_fades_that_do_not_fit();
  pulse_breathes();
  flicker_is_mostly_lit_and_uneven();
  sparks_start_at_once_and_die_away();
  surge_builds_up_to_one_flash();
  dying_lamp_goes_out();
  chase_goes_round();
  every_effect_ends_on_time_also_after_the_longest();
  lines_of_before_do_the_same();
  return done("light");
}
