// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
// The order in which the pins move, and who drives the dim pins. An open dim pin is full light, a restart of the chip can leave
// the pins as they were, and a pulse that has begun runs to its end: the relay may move only when none of that can show.
#include "check.h"
#include "fake/Arduino.h"
#include "outputs.h"
#include "../src/outputs.cpp"

enum Driver { OPEN, PLAIN, PULSES };
struct Pin { Driver driver = OPEN; bool level = false; uint32_t duty = 0, pulseEnds = 0; int channel = -1; };
static Pin pins[64];
static uint32_t us = 0, darkSince = 0;
static bool attachWorks = true;
static shutdown_handler_t onShutdown = nullptr;
static smokecell::Pins inTheMiddle;                   // what loop() writes while the chip is about to restart
static bool interrupt = false;
static constexpr uint8_t DIM[] = {MISO, SCK, MOSI};

static bool lit(uint8_t pin) {
  const Pin& p = pins[pin];
  return p.driver == OPEN || (p.driver == PLAIN ? p.level : p.duty > 0 || us < p.pulseEnds);
}
static bool anyLit() { return lit(SCK) || lit(MISO) || lit(MOSI); }
static bool relay(uint8_t pin) { return pins[pin].driver == PLAIN && pins[pin].level; }

// After every change of a pin: no dim pin may be open while the relay is closed
template <class F> static void change(F f) {
  const bool was = anyLit(), power = relay(A3);
  f();
  if (was && !anyLit()) darkSince = us;
  for (uint8_t d : DIM) CHECK(!(relay(A3) && pins[d].driver == OPEN));
  if (!power && relay(A3)) CHECKF(!anyLit(), "the relay closes on a light");
  if (power && !relay(A3)) CHECKF(!anyLit() && us - darkSince >= 5000, "the relay opens %u us after the lights", (unsigned)(us - darkSince));
}
static void pass(uint32_t n) { while (n--) { const bool was = anyLit(); us++; if (was && !anyLit()) darkSince = us; } }

void pinMode(uint8_t pin, uint8_t mode) { change([&] { pins[pin].driver = mode == OUTPUT ? PLAIN : OPEN; }); }
void digitalWrite(uint8_t pin, uint8_t v) { if (pins[pin].driver == PLAIN) change([&] { pins[pin].level = v; }); }
int gpio_set_level(gpio_num_t pin, uint32_t v) { change([&] { pins[pin].level = v; }); return 0; }
int gpio_set_direction(gpio_num_t pin, gpio_mode_t) { change([&] { pins[pin].driver = PLAIN; }); return 0; }
// Attaching lets go of the pin for a moment, and again if it fails. The channel starts with the duty that the chip still has: a
// crash restarts only the processor, so that is the one from before.
bool ledcAttachChannel(uint8_t pin, uint32_t hz, uint8_t bits, uint8_t channel) {
  CHECK(hz == 500 && bits == 14);
  for (uint8_t d : DIM) CHECK(d == pin || pins[d].channel != channel);
  change([&] { pins[pin].driver = OPEN; });
  if (!attachWorks) return false;
  change([&] { pins[pin].driver = PULSES; pins[pin].channel = channel; });
  return true;
}
bool ledcWrite(uint8_t pin, uint32_t duty) {
  if (pins[pin].channel < 0) return false;
  change([&] { Pin& p = pins[pin]; if (p.duty && !duty) p.pulseEnds = us + 2000; p.duty = duty; });
  return true;
}
int ledc_set_pin(int pin, ledc_mode_t, ledc_channel_t channel) {
  CHECK(pins[pin].channel == channel);
  change([&] { pins[pin].driver = PULSES; });
  return 0;
}
int esp_register_shutdown_handler(shutdown_handler_t h) { onShutdown = h; return 0; }
void delayMicroseconds(uint32_t n) { pass(n); if (interrupt) outputs::write(inTheMiddle); }
void delay(uint32_t ms) { delayMicroseconds(ms * 1000); }

static bool allLow() { return !relay(A1) && !relay(A2) && !relay(A3) && !anyLit(); }
static bool plainLow() { bool all = allLow(); for (uint8_t d : DIM) all &= pins[d].driver == PLAIN; return all; }
// As the cell does it: the relay, 50 ms, the lights
static void lightUp(const smokecell::Pins& on) {
  smokecell::Pins dark = on;
  dark.left = dark.middle = dark.right = 0;
  outputs::write(dark);
  pass(50000);
  outputs::write(on);
}

static void duties() {
  CHECK(outputs::duty(0) == 0);
  CHECK(outputs::duty(smokecell::FULL) == 16384);             // always high: no pulses at full light
  CHECK(outputs::duty(500) == 4096);                          // half as bright to the eye is a quarter of the power
  CHECK(outputs::duty(1) == outputs::MIN_DUTY);
  for (uint16_t l = 1; l <= smokecell::FULL; l++) CHECK(outputs::duty(l) >= outputs::duty(l - 1) && outputs::duty(l) >= outputs::MIN_DUTY);
  CHECK(outputs::duty(999) < 16384);
}

int main() {
  duties();

  // After a crash: everything as it was, still on
  for (uint8_t pin : {A1, A2, A3, SCK, MISO, MOSI}) { pins[pin].driver = PLAIN; pins[pin].level = true; }
  for (uint8_t pin : DIM) pins[pin].duty = 16384;
  us = 100000;
  outputs::begin();
  CHECK(!relay(A1) && !relay(A2) && !relay(A3));
  pass(2000);                                                 // the last old pulse
  CHECK(allLow());
  for (uint8_t pin : {A1, A2, A3}) CHECK(pins[pin].driver == PLAIN);
  for (uint8_t pin : DIM) CHECK(pins[pin].driver == PULSES);

  smokecell::Pins on;
  on.smoke = on.fans = on.power = true;
  on.left = smokecell::FULL; on.middle = 500; on.right = 1;
  lightUp(on);
  CHECK(relay(A1) && relay(A2) && relay(A3));
  CHECK(pins[MISO].duty == 16384 && pins[SCK].duty == 4096 && pins[MOSI].duty == outputs::MIN_DUTY);

  // The normal end, with the cell's pause
  smokecell::Pins off = on;
  off.left = off.middle = off.right = 0;
  outputs::write(off);
  pass(smokecell::POWER_OFF_MS * 1000);
  outputs::write(smokecell::Pins());
  CHECK(allLow());

  // For an update, and the lights work again after one that failed
  lightUp(on);
  outputs::allOffNow();
  CHECK(plainLow());
  outputs::write(smokecell::Pins());
  CHECK(allLow());
  lightUp(on);
  CHECK(relay(A3) && pins[SCK].driver == PULSES && pins[SCK].duty == 4096 && pins[MISO].duty == 16384);

  // Any restart, also one that a computer asks for over USB while loop() carries on
  CHECK(onShutdown != nullptr);
  inTheMiddle = on;
  interrupt = true;
  if (onShutdown) onShutdown();
  CHECK(plainLow());
  outputs::write(on);
  CHECK(plainLow());

  // No pulses to be had: no light either, and no open pin. Smoke and fans still work.
  interrupt = false;
  outputs::stopped = false;
  attachWorks = false;
  for (Pin& p : pins) p = Pin();
  outputs::begin();
  CHECK(plainLow());
  lightUp(on);
  CHECK(relay(A1) && relay(A2) && !relay(A3) && !anyLit());
  return done("outputs");
}
