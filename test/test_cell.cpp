// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
#include <vector>

#include "cell.h"
#include "check.h"
using namespace smokecell;

// A cell with its clock. Every millisecond it checks the rule of the lights' power: a dim pin is lit only when the relay
// has been closed for 50 ms, and all of them have been off for 8 ms when it opens: a pulse that has begun takes up to 2 ms more.
struct Rig {
  Cell cell;
  uint32_t now;
  bool down = false;
  Pins p;
  uint32_t powerFor = 0, darkFor = 1000;
  explicit Rig(uint32_t start = 0, uint32_t seed = 1) : cell(seed), now(start) { step(); }

  void step() {
    cell.button(down, now);
    const Pins q = cell.step(now);
    const bool lit = q.left || q.middle || q.right;
    if (lit) CHECKF(q.power && powerFor >= 50, "at %u: lit %u ms after the relay", (unsigned)now, (unsigned)powerFor);
    if (p.power && !q.power) CHECKF(!lit && darkFor >= 8, "at %u: relay opens after %u ms dark", (unsigned)now, (unsigned)darkFor);
    powerFor = q.power ? powerFor + 1 : 0;
    darkFor = lit ? 0 : darkFor + 1;
    p = q;
  }
  void ms(uint32_t n) { while (n--) { now++; step(); } }
  void to(uint32_t t) { while (now != t) ms(1); }
  // Runs a line at this moment, and shows its effect at the same moment
  void line(const char* l) {
    Command c;
    const char* why;
    CHECKF(parse(l, c, why), "%s", l);
    cell.run(c, now);
    const uint32_t a = powerFor, b = darkFor;
    step();
    if (p.power && a) powerFor = a;                   // the same millisecond isn't counted twice
    if (darkFor && b) darkFor = b;
  }
  void cut() { p = Pins(); powerFor = 0; darkFor = 8; }       // outputs::allOffNow(): the pins go off past the cell
  bool dark() const { return !p.left && !p.middle && !p.right; }
  bool allOff() const { return !p.smoke && !p.fans && !p.power && dark(); }
};

static void starts_off() {
  Rig r;
  CHECK(r.allOff());
  CHECK(r.cell.idle());
  r.ms(100);
  CHECK(r.allOff() && r.cell.idle());
}

static void smoke_and_fans_time() {
  Rig r(1000);
  r.line("#SMS5");
  CHECK(r.p.smoke && !r.p.fans && !r.cell.idle());
  r.to(5999); CHECK(r.p.smoke);
  r.to(6000); CHECK(!r.p.smoke && r.cell.idle());
  r.line("#SMF5");
  CHECK(r.p.fans && !r.p.smoke);
  r.to(10999); CHECK(r.p.fans);
  r.to(11000); CHECK(!r.p.fans);
}

static void again_restarts_timer() {
  Rig r;
  r.line("#SMS5");
  r.to(3000); r.line("#SMS5");
  r.to(7999); CHECK(r.p.smoke);
  r.to(8000); CHECK(!r.p.smoke);
}

static void zero_stops_only_what_it_names() {
  Rig r;
  r.line("#SMS60"); r.line("#SMF60"); r.line("#SML|60");
  r.ms(100);
  r.line("#SMS0"); CHECK(!r.p.smoke && r.p.fans && r.p.left && r.p.middle && r.p.right);
  r.line("#SMF0"); CHECK(!r.p.fans && r.p.left);
  r.line("#SML:L|0"); CHECK(!r.p.left && r.p.middle && r.p.right && r.p.power);
  r.line("#SMX"); CHECK(r.dark());
  r.ms(8); CHECK(r.allOff() && r.cell.idle());
}

static void off_ends_everything() {
  Rig r;
  r.line("#SMS60"); r.line("#SMF60"); r.line("#SMT|60");
  r.ms(100);
  r.line("#SMX");
  CHECK(!r.p.smoke && !r.p.fans && r.dark());
  r.ms(8); CHECK(r.allOff() && r.cell.idle());
}

static void overlap() {
  Rig r;
  r.line("#SMF40");
  r.to(5000); r.line("#SMS6");
  r.to(6000); r.line("#SML|3");
  r.to(8999); CHECK(r.p.fans && r.p.smoke && r.p.left);
  r.to(9000); CHECK(r.p.fans && r.p.smoke && r.dark());
  r.to(10999); CHECK(r.p.smoke);
  r.to(11000); CHECK(!r.p.smoke && r.p.fans);
  r.to(39999); CHECK(r.p.fans);
  r.to(40000); CHECK(r.allOff());
}

static void newest_wins_per_light() {
  Rig r;
  r.line("#SMT:LMR,3|10");
  r.to(1000); r.line("#SML:M|2");
  uint32_t changes = 0;
  bool was = r.p.left;
  while (r.now < 2999) {
    r.ms(1);
    CHECK(r.p.middle);
    CHECK(r.p.left == r.p.right);
    changes += (r.p.left > 0) != was; was = r.p.left > 0;
  }
  CHECKF(changes >= 11 && changes <= 13, "%u changes in 2 s", (unsigned)changes);
  while (r.now < 9999) { r.ms(1); CHECK(!r.p.middle); }
  r.to(10008); CHECK(r.allOff());
}

static void strobe_rate() {
  for (uint32_t speed : {1u, 3u, 8u, 20u}) {
    Rig r;
    char l[32];
    snprintf(l, sizeof l, "#SMT:LR,%u|10", (unsigned)speed);
    r.line(l);
    uint32_t flashes = 0, lit = 0;
    bool was = false;
    while (r.now < 10000) {
      r.ms(1);
      CHECK(r.p.left == r.p.right && !r.p.middle);
      flashes += r.p.left && !was; lit += r.p.left > 0; was = r.p.left;
    }
    CHECKF(flashes + 1 >= speed * 10 && flashes <= speed * 10 + 1, "speed %u: %u flashes", (unsigned)speed, (unsigned)flashes);
    CHECKF(lit >= 3000 && lit <= 3600, "speed %u: lit %u ms of 10000", (unsigned)speed, (unsigned)lit);
  }
}

static void random_flashes() {
  for (uint32_t seed = 0; seed < 20; seed++) {
    Rig r(0, seed);
    r.line("#SMT:LMR,R|20");
    bool was[3] = {false, false, false};
    uint32_t since[3] = {0, 0, 0}, runs[3] = {0, 0, 0}, differ = 0;
    while (r.now < 19999) {
      r.ms(1);
      const bool is[3] = {r.p.left > 0, r.p.middle > 0, r.p.right > 0};
      differ += is[0] != is[1] || is[1] != is[2];
      for (int i = 0; i < 3; i++) {
        if (is[i] == was[i]) continue;
        const uint32_t t = r.now - since[i];
        if (runs[i]++ >= 2) {                         // the relay's 50 ms may have cut into the first ones
          if (was[i]) CHECKF(t >= 30 && t <= 120, "seed %u: lit %u ms", (unsigned)seed, (unsigned)t);
          else CHECKF(t >= 40 && t <= 400, "seed %u: dark %u ms", (unsigned)seed, (unsigned)t);
        }
        since[i] = r.now; was[i] = is[i];
      }
    }
    CHECKF(differ > 2000, "seed %u: the lights differ for %u ms", (unsigned)seed, (unsigned)differ);
    for (int i = 0; i < 3; i++) CHECKF(runs[i] > 60, "seed %u: light %d changed %u times", (unsigned)seed, i, (unsigned)runs[i]);
  }
}

static void power_order() {
  Rig r;
  r.line("#SML|1");
  CHECK(r.p.power && r.dark());
  r.to(49); CHECK(r.p.power && r.dark());
  r.to(50); CHECK(r.p.left && r.p.middle && r.p.right);
  r.to(999); CHECK(r.p.left);
  r.to(1000); CHECK(r.dark() && r.p.power);
  r.to(1007); CHECK(r.p.power);
  r.to(1008); CHECK(!r.p.power && r.cell.idle());
}

// The wait counts anew each time the relay closes
static void power_order_second_time() {
  Rig r;
  r.line("#SML|1");
  r.to(3000); CHECK(!r.p.power);
  r.line("#SML|1");
  r.to(3049); CHECK(r.p.power && r.dark());
  r.to(3050); CHECK(r.p.left);
}

static void light_during_opening() {
  Rig r;
  r.line("#SML:L|1");
  r.to(1002); CHECK(r.p.power && r.dark());
  r.line("#SML:L|1");
  CHECK(r.p.power && r.p.left);
  while (r.now < 2001) { r.ms(1); CHECK(r.p.power && r.p.left); }
}

static void button_smoke() {
  Rig r(1000);
  r.ms(50);
  r.down = true; r.ms(29); CHECK(!r.p.smoke);
  r.ms(2); CHECK(r.p.smoke && !r.cell.idle());
  r.down = false; r.ms(10); r.down = true; r.ms(50); CHECK(r.p.smoke);      // bouncing
  for (int i = 0; i < 600; i++) { r.ms(1000); CHECK(r.p.smoke); }
  r.down = false; r.ms(31); CHECK(!r.p.smoke && r.cell.idle());
  r.down = true; r.ms(31); CHECK(r.p.smoke);
}

// Relays and a pump switch right beside this pin
static void a_spike_is_no_press() {
  Rig r;
  r.ms(50);
  r.down = true; r.ms(1); r.down = false;
  for (int i = 0; i < 100; i++) { r.ms(1); CHECK(!r.p.smoke); }
  r.line("#SMS60");
  r.down = true; r.ms(1); r.down = false;
  for (int i = 0; i < 100; i++) { r.ms(1); CHECK(r.p.smoke); }
}

static void button_release_stops_timer() {
  Rig r;
  r.ms(50);
  r.line("#SMS60");
  r.down = true; r.ms(500); CHECK(r.p.smoke);
  r.down = false; r.ms(31); CHECK(!r.p.smoke && r.cell.idle());
}

static void timer_ends_while_held() {
  Rig r;
  r.ms(50);
  r.line("#SMS1");
  r.down = true; r.ms(3000); CHECK(r.p.smoke);
}

static void off_while_held() {
  for (const char* off : {"#SMX", "#SMS0"}) {
    Rig r;
    r.ms(50);
    r.down = true; r.ms(500); CHECK(r.p.smoke);
    r.line(off); CHECK(!r.p.smoke);
    r.ms(2000); CHECK(!r.p.smoke);
    r.line("#SMS60"); CHECK(r.p.smoke);                       // a new command still works
    r.down = false; r.ms(31); CHECK(!r.p.smoke);              // and letting go stops it too
    r.ms(50); r.down = true; r.ms(31); CHECK(r.p.smoke);
  }
}

static void held_at_start() {
  Cell c(1);
  uint32_t t = 0;
  for (; t < 2000; t++) { c.button(true, t); CHECK(!c.step(t).smoke); }
  for (; t < 2100; t++) { c.button(false, t); CHECK(!c.step(t).smoke); }
  for (; t < 2131; t++) c.button(true, t);
  CHECK(c.step(t).smoke);
}

static void lock_for_an_update() {
  Rig r;
  r.ms(50);
  r.line("#SMS60"); r.line("#SMF60"); r.line("#SML|60");
  r.down = true; r.ms(100);
  r.cut();
  r.cell.lock(true, r.now); r.step();
  CHECK(r.allOff() && r.cell.idle());                         // at once: the relay must not close again for a moment
  r.line("#SMS5"); r.line("#SMF5"); r.line("#SML");
  r.ms(100); CHECK(r.allOff());
  r.down = false; r.ms(100); r.down = true; r.ms(100); CHECK(r.allOff());
  r.cell.lock(false, r.now); r.ms(500); CHECK(r.allOff());    // BOOT is still down
  r.down = false; r.ms(100); r.down = true; r.ms(31); CHECK(r.p.smoke);
  r.line("#SMF5"); CHECK(r.p.fans);
  r.line("#SML|1"); r.ms(100); CHECK(r.p.left);               // after the whole 50 ms, the rig checks that
}

static void clock_wrap() {
  const uint32_t start = 0xFFFFFFFFu - 2000;
  Rig r(start);
  r.line("#SMS5"); r.line("#SMT|5");
  r.to(start + 4999); CHECK(r.p.smoke && r.p.power);
  r.to(start + 5000); CHECK(!r.p.smoke && r.dark());
  r.to(start + 5008); CHECK(r.allOff());
}

static void longest_time() {
  Cell c(1);
  Command k;
  const char* why;
  CHECK(parse("#SMT:L,20|99999", k, why));
  c.run(k, 0);
  c.step(0);
  uint32_t flashes = 0;
  bool was = true;
  for (uint32_t t = 99998000u; t < 99999000u; t++) {
    const bool is = c.step(t).left;
    flashes += is && !was; was = is;
  }
  CHECKF(flashes >= 19 && flashes <= 20, "%u flashes in the last second", (unsigned)flashes);
  CHECK(!c.step(99999000u).left);
}

static void effects_mix() {
  Rig r;
  r.line("#SMC:LMR,4|10");
  r.line("#SMG:M,50,0,0|4");                                  // the middle leaves the chase, the other two go on
  while (r.now < 3999) {
    r.ms(1);
    if (r.now < 50) continue;
    CHECK(r.p.middle == 500);
    const uint32_t turn = r.now / 250 % 3;
    CHECK((r.p.left > 0) == (turn == 0) && (r.p.right > 0) == (turn == 2));
  }
  r.line("#SMZ:L|0"); CHECK(!r.p.left);
  r.line("#SMX"); CHECK(r.dark());
  r.ms(8); CHECK(r.allOff() && r.cell.idle());
}

// The turns go by the lights that were named, not by their place
static void chase_of_the_outer_two() {
  Rig r;
  r.line("#SMC:RL,2|4");
  while (r.now < 3999) {
    r.ms(1);
    CHECK(!r.p.middle);
    if (r.now >= 50) CHECK((r.p.left > 0) == (r.now / 500 % 2 == 0) && (r.p.left > 0) != (r.p.right > 0));
  }
}

// The relay stays closed through an effect's dark moments, and keeps its order at every start and end
static void power_through_effects() {
  for (const char* l : {"#SMG:LMR,100,1,1|3", "#SMP|3", "#SMK|3", "#SMZ|3", "#SMU|3", "#SMD|3", "#SMC|3"}) {
    Rig r;
    for (int n = 0; n < 2; n++) {
      const uint32_t t0 = r.now;
      r.line(l);
      while (r.now - t0 < 2999) { r.ms(1); CHECK(r.p.power); }
      r.ms(9); CHECKF(r.allOff() && r.cell.idle(), "%s", l);
    }
    r.line(l); r.ms(700);
    r.cut(); r.cell.lock(true, r.now); r.step(); CHECK(r.allOff() && r.cell.idle());
  }
}

static void time_left() {
  Rig r;
  Left l = r.cell.left(r.now);
  CHECK(l.smoke == 0 && l.fans == 0 && l.light[0] == 0 && l.light[1] == 0 && l.light[2] == 0 && !l.held);
  r.line("#SMS5"); r.line("#SMF40"); r.line("#SML:M|7");
  l = r.cell.left(r.now);
  CHECK(l.smoke == 5 && l.fans == 40 && l.light[0] == 0 && l.light[1] == 7 && l.light[2] == 0);
  r.ms(1); l = r.cell.left(r.now); CHECK(l.smoke == 5);       // rounded up
  r.to(4999); CHECK(r.cell.left(r.now).smoke == 1);
  r.to(5000); CHECK(r.cell.left(r.now).smoke == 0);
  r.down = true; r.ms(31); CHECK(r.cell.left(r.now).held);
}

int main() {
  starts_off();
  smoke_and_fans_time();
  again_restarts_timer();
  zero_stops_only_what_it_names();
  off_ends_everything();
  overlap();
  newest_wins_per_light();
  strobe_rate();
  random_flashes();
  power_order();
  power_order_second_time();
  light_during_opening();
  button_smoke();
  a_spike_is_no_press();
  button_release_stops_timer();
  timer_ends_while_held();
  off_while_held();
  held_at_start();
  lock_for_an_update();
  clock_wrap();
  longest_time();
  effects_mix();
  chase_of_the_outer_two();
  power_through_effects();
  time_left();
  return done("cell");
}
