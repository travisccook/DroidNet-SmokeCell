// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
// The hand-off from the Wi-Fi task to loop(). The first tests are after test_line_queue.cpp in DroidNet-FlthyHPs (same author).
#include <string>

#include "check.h"
#include "mesh/line_queue.h"

typedef LineQueue<NoLock, 4, 64> Q;

static bool next(Q& q, const char* want, uint8_t from) {
  char out[64];
  uint8_t s = 0;
  return q.pop(out, &s) && strcmp(out, want) == 0 && s == from;
}
static bool empty(Q& q) { char out[64]; uint8_t s; return !q.pop(out, &s); }

static void order() {
  Q q;
  CHECK(empty(q));
  CHECK(q.push(1, "#SMS5") && q.push(2, "#SMF") && q.push(3, "#SMQ\r\n"));
  CHECK(next(q, "#SMS5", 1) && next(q, "#SMF", 2) && next(q, "#SMQ", 3) && empty(q));
  for (int i = 0; i < 10; i++) CHECK(q.push((uint8_t)i, "#SMI") && next(q, "#SMI", (uint8_t)i));
  CHECK(!q.push(1, "") && !q.push(1, "\r") && empty(q) && q.dropped() == 0);
}

static void full_drops_the_newest() {
  Q q;
  for (const char* l : {"1", "2", "3", "4"}) CHECK(q.push(1, l));
  CHECK(!q.push(1, "5") && q.dropped() == 1);
  CHECK(next(q, "1", 1) && next(q, "2", 1) && next(q, "3", 1) && next(q, "4", 1) && empty(q));
}

static void too_long_is_refused_whole() {
  Q q;
  const std::string fits(63, 'a'), cut = "#SMS5" + std::string(59, ' ');
  CHECK(q.push(1, fits.c_str()) && next(q, fits.c_str(), 1));
  CHECK(cut.size() == 64);
  CHECK(!q.push(1, cut.c_str()) && empty(q) && q.dropped() == 1);
  CHECK(!q.push(1, std::string(200, 'x').c_str()) && empty(q));
}

static void clear() {
  Q q;
  q.push(1, "1"); q.push(1, "2");
  CHECK(q.clear() == 2 && empty(q));
}

static void off_gets_through_a_full_queue() {
  Q q;
  for (const char* l : {"#SMS60", "#SMF60", "#SML|60", "#SMT|60"}) q.push(1, l);
  CHECK(q.pushAlone(2, "#SMX\r"));
  CHECK(next(q, "#SMX", 2) && empty(q));               // what came before it never runs
  q.push(1, "#SMS60");
  CHECK(q.pushAlone(2, "#SMX") && q.push(3, "#SMF5"));
  CHECK(next(q, "#SMX", 2) && next(q, "#SMF5", 3) && empty(q));
}

int main() {
  order();
  full_drops_the_newest();
  too_long_is_refused_whole();
  clear();
  off_gets_through_a_full_queue();
  return done("line_queue");
}
