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

  good("#SMX", Verb::Off, 0, 0, 0);
  good("#SMI", Verb::Info, 0, 0, 0);
  good("#SMQ", Verb::State, 0, 0, 0);

  for (const char* l : {"", "#", "#SM", "#SMZ", "#HLS", "SMS5", "#SMS100000", "#SMS-5", "#SMS5x", "#SMS5.5", "#SMS|5", "#SMX1", "#SMI2", "#SML:", "#SML:LL",
                        "#SML:Q", "#SML|", "#SML:L|", "#SML10", "#SML:L,3", "#SML:L|100000", "#SMT:L,", "#SMT:L,0", "#SMT:L,21", "#SMT:L,300", "#SMT:L,RR",
                        "#SMT:,5", "#SMT:L,5|", "#SMT,5", "#SMT:L,5|3|4"}) bad(l);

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
