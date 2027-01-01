// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "command.h"
using namespace smokecell;

static void good(const char* line, Verb verb, uint8_t lights, uint8_t speed, uint32_t seconds) {
  Command c;
  const char* why = "";
  const bool ok = parse(line, c, why);
  CHECKF(ok, "'%s': %s", line, why);
  CHECKF(c.verb == verb && c.lights == lights && c.speed == speed && c.seconds == seconds, "'%s': verb %d lights %d speed %d seconds %u",
         line, (int)c.verb, c.lights, c.speed, (unsigned)c.seconds);
}
// The values of a light line
static void values(const char* line, Verb verb, uint8_t lights, uint8_t speed, uint8_t brightness, uint32_t up, uint32_t down, uint32_t seconds) {
  good(line, verb, lights, speed, seconds);
  Command c;
  const char* why;
  parse(line, c, why);
  CHECKF(c.brightness == brightness && c.up == up && c.down == down, "'%s': brightness %d up %u down %u", line, c.brightness, (unsigned)c.up, (unsigned)c.down);
}
static void bad(const char* line) {
  Command c;
  c.verb = Verb::Smoke;
  const char* why = "";
  const bool ok = parse(line, c, why);
  CHECKF(!ok && c.verb == Verb::None && why && why[0], "'%s'", line);
}

int main() {
  for (const char* l : {"#SMS5", "#sms 5", "# S M S 5", "#SMS5 "}) good(l, Verb::Smoke, 0, 0, 5);
  good("#SMS", Verb::Smoke, 0, 0, 3);
  good("#SMS0", Verb::Smoke, 0, 0, 0);
  good("#SMS99999", Verb::Smoke, 0, 0, 99999);
  good("#SMF", Verb::Fans, 0, 0, 5);
  good("#SMF40", Verb::Fans, 0, 0, 40);

  good("#SML", Verb::Lights, ALL_LIGHTS, 0, 3);
  good("#SML:LR|10", Verb::Lights, LEFT | RIGHT, 0, 10);
  good("#SML|7", Verb::Lights, ALL_LIGHTS, 0, 7);
  good("#SML:rl", Verb::Lights, LEFT | RIGHT, 0, 3);
  good("#SML:M|0", Verb::Lights, MIDDLE, 0, 0);

  good("#SMT", Verb::Strobe, ALL_LIGHTS, 3, 1);
  good("#SMT:LMR,8|10", Verb::Strobe, ALL_LIGHTS, 8, 10);
  good("#SMT:L,1", Verb::Strobe, LEFT, 1, 1);
  good("#SMT:L,20", Verb::Strobe, LEFT, 20, 1);
  good("#SMT:M,R|10", Verb::Strobe, MIDDLE, RANDOM, 10);
  good("#SMT:R", Verb::Strobe, RIGHT, 3, 1);
  good("#SMT|4", Verb::Strobe, ALL_LIGHTS, 3, 4);

  const uint8_t ALL = ALL_LIGHTS, LR = LEFT | RIGHT;
  values("#SML", Verb::Lights, ALL, 0, 100, 0, 0, 3);
  values("#SML:LR,40|10", Verb::Lights, LR, 0, 40, 0, 0, 10);
  values("#SML:M,1", Verb::Lights, MIDDLE, 0, 1, 0, 0, 3);
  values("#SMT", Verb::Strobe, ALL, 3, 100, 0, 0, 1);
  values("#SMT:LMR,8,40|10", Verb::Strobe, ALL, 8, 40, 0, 0, 10);
  values("#SMT:R,R,40", Verb::Strobe, RIGHT, RANDOM, 40, 0, 0, 1);
  values("#SMG", Verb::Glow, ALL, 0, 100, 1, 1, 5);
  values("#SMG:LMR,80", Verb::Glow, ALL, 0, 80, 1, 1, 5);
  values("#SMG:LMR,80,0", Verb::Glow, ALL, 0, 80, 0, 1, 5);
  values("#SMG:M,100,2,3|10", Verb::Glow, MIDDLE, 0, 100, 2, 3, 10);
  values("#SMG:M,100,99999,99999|99999", Verb::Glow, MIDDLE, 0, 100, 99999, 99999, 99999);
  values("#SMP", Verb::Pulse, ALL, 3, 100, 0, 0, 6);
  values("#SMP:M,60,20|12", Verb::Pulse, MIDDLE, 20, 60, 0, 0, 12);
  values("#SMK", Verb::Flicker, ALL, 0, 100, 0, 0, 5);
  values("#SMK:LR,80|10", Verb::Flicker, LR, 0, 80, 0, 0, 10);
  values("#smz", Verb::Sparks, ALL, 0, 100, 0, 0, 3);
  values("#SMZ:R,50|0", Verb::Sparks, RIGHT, 0, 50, 0, 0, 0);
  values("#SMU", Verb::Surge, ALL, 0, 100, 0, 0, 3);
  values("#SMU:M,70|4", Verb::Surge, MIDDLE, 0, 70, 0, 0, 4);
  values("#SMD", Verb::Dying, ALL, 0, 100, 0, 0, 6);
  values("#SMD:LR,70|10", Verb::Dying, LR, 0, 70, 0, 0, 10);
  values("#SMC", Verb::Chase, ALL, 4, 100, 0, 0, 3);
  values("#SMC:LR,20,30|5", Verb::Chase, LR, 20, 30, 0, 0, 5);

  good("#SMX", Verb::Off, 0, 0, 0);
  good("#SMI", Verb::Info, 0, 0, 0);
  good("#SMQ", Verb::State, 0, 0, 0);

  for (const char* l : {"", "#", "#SM", "#SMA", "#HLS", "SMS5", "#SMS100000", "#SMS-5", "#SMS5x", "#SMS5.5", "#SMS|5", "#SMX1", "#SMI2", "#SML:", "#SML:LL",
                        "#SML:Q", "#SML|", "#SML:L|", "#SML10", "#SML:L,0", "#SML:L,101", "#SML:L,", "#SML:L,5,5", "#SML,5", "#SML:L|100000", "#SMT:L,", "#SMT:L,0", "#SMT:L,21", "#SMT:L,300", "#SMT:L,RR",
                        "#SMT:,5", "#SMT:L,5|", "#SMT,5", "#SMT:L,5|3|4", "#SMT:L,5,0", "#SMT:L,5,101", "#SMT:L,5,5,5",
                        "#SMG:L,0", "#SMG:L,50,R", "#SMG:L,50,1,", "#SMG:L,50,1,1,1", "#SMG:L,50,100000", "#SMP:L,50,0", "#SMP:L,50,21", "#SMP:L,50,R",
                        "#SMK:L,50,1", "#SMK5", "#SMZ:L,R", "#SMU:L,0", "#SMU:L,50,1", "#SMU5", "#SMD:L,101", "#SMD:L,50,1", "#SMC:L", "#SMC:M|0", "#SMC:LR,0", "#SMC:LR,21", "#SMC:LR,R"}) bad(l);

  CHECK(isOff("#SMX"));
  CHECK(isOff("#smx"));
  CHECK(isOff("#SMX\r") && isOff("#SMX\r\n") && isOff("#SMX\n"));   // as a line comes off the mesh
  CHECK(!isOff("#SMX1"));
  CHECK(!isOff("#SMS0"));
  CHECK(!isOff(""));
  CHECK(isOurs("#SMZ"));
  CHECK(isOurs(" #sm"));
  CHECK(!isOurs("#HLS"));
  CHECK(!isOurs("#S"));
  return done("command");
}
