// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
// The smoke cell in C2-B5's dome: lines come in, lib/SmokeCell decides, the pins follow.
#include <Arduino.h>
#include <esp_ota_ops.h>
#include <esp_system.h>

#include "cell.h"
#include "command.h"
#include "line_reader.h"
#include "mesh/mesh.h"
#include "mesh/mesh_ota.h"
#include "outputs.h"
#include "report.h"
#include "settings.h"
#include "version.h"

using smokecell::Start;

static constexpr uint8_t FROM_USB = 0;                // otherwise the number of the board on the mesh
static smokecell::Cell* cell;
static LineReader usb;
static Start startedBy;

static Start whyStarted() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:  return Start::PowerOn;
    case ESP_RST_BROWNOUT: return Start::Brownout;
    case ESP_RST_PANIC:    return Start::Crash;
    case ESP_RST_INT_WDT: case ESP_RST_TASK_WDT: case ESP_RST_WDT: return Start::Hung;
    case ESP_RST_SW:       return Start::Restart;
    default:               return Start::Other;
  }
}

static void answer(uint8_t to, const char* text) {
  if (to == FROM_USB) Serial.println(text);
  else mesh::answer(to, text);
}

static void sendInfo(uint8_t to) {
  char text[96];
  const esp_partition_t* slot = esp_ota_get_running_partition();
  if (smokecell::formatInfo(text, sizeof text, SM_FW_VERSION, slot ? slot->label : "?")) answer(to, text);
}

static void sendState(uint8_t to) {
  char text[185];
  if (smokecell::formatState(text, sizeof text, cell->left(millis()), startedBy, (uint32_t)(esp_timer_get_time() / 1000000))) answer(to, text);
}

static void runLine(uint8_t from, const char* line) {
  smokecell::Command c;
  const char* why;
  if (!smokecell::parse(line, c, why)) {
    // Anything else may be a mistyped or pasted line with the mesh password in it: not repeated.
    if (smokecell::isOurs(line)) Serial.printf("ignored '%s': %s\n", line, why);
    else Serial.println("ignored: not a command. Try help");
    return;
  }
  if (c.verb == smokecell::Verb::Info) sendInfo(from);
  else if (c.verb == smokecell::Verb::State) sendState(from);
  else cell->run(c, millis());
}

static void help() {
  Serial.println("#SMS5 smoke 5 s   #SMF40 fans 40 s   #SMX everything off   #SMI version   #SMQ state   state   help\n"
                 "Lights, with |seconds at the end. 100 is the brightness, 1 to 100:\n"
                 "#SML:LMR,100|10 on   #SMT:LMR,8,100|10 strobe, 8 a second, R random   #SMG:LMR,100,2,3|10 glow, 2 s up, 3 s down\n"
                 "#SMP:LMR,100,3|10 pulse, 3 s a breath   #SMK:LMR,100|10 flicker   #SMZ:LMR,100|10 sparks\n"
                 "#SMU:LMR,100|3 surge   #SMD:LMR,100|6 dying lamp   #SMC:LMR,4,100|10 chase, 4 a second\n"
                 "Flicker, sparks, surge, dying lamp, random and more than 3 flashes a second can trigger seizures.\n"
                 "Hold BOOT for smoke. Never with a dry tank.\n"
                 "Mesh settings: mesh shows them. mesh oct D3 3B   mesh pw <password>   mesh q 8   mesh id 18   mesh ch 1   mesh off   mesh restart");
}

static void readUsb(bool updating) {
  // No more bytes than were there at the start, so a sender that never stops can't hold the loop.
  for (int n = Serial.available(); n > 0; n--) {
    if (!usb.add((char)Serial.read())) continue;
    if (smokecell::isMesh(usb.line())) mesh::settingsLine(usb.line(), updating);
    else if (strcmp(usb.line(), "help") == 0) help();
    else if (strcmp(usb.line(), "state") == 0) {
      sendState(FROM_USB);
      sendInfo(FROM_USB);
      mesh::printState();
      Serial.printf("memory free %lu, lines from USB that were too long %lu\n", (unsigned long)ESP.getFreeHeap(), (unsigned long)usb.dropped());
    } else runLine(FROM_USB, usb.line());
  }
}

static void readMesh() {
  char line[kLineMax + 1];
  uint8_t from;
  for (int n = 0; n < 4 && mesh::take(line, from); n++) runLine(from, line);
}

// The board's own light, for whoever has no computer there. The first that is true wins.
static void showState(const smokecell::Pins& p, bool alone, uint32_t now) {
  static uint32_t last = 0;
  if (now - last < 50) return;
  last = now;
  if (p.smoke) rgbLedWrite(PIN_NEOPIXEL, 0, 0, 40);                               // blue: smoke
  else if (smokecell::wasFault(startedBy)) rgbLedWrite(PIN_NEOPIXEL, 40, 0, 0);   // red: it restarted after a crash or a dip
  else if (alone) rgbLedWrite(PIN_NEOPIXEL, 30, 20, 0);                           // yellow: no WCB is heard
  else rgbLedWrite(PIN_NEOPIXEL, 0, 25, 0);                                       // green: ready
}

void setup() {
  outputs::begin();
  startedBy = whyStarted();
  pinMode(BOOT_PIN, INPUT_PULLUP);
  pinMode(NEOPIXEL_POWER, OUTPUT);
  digitalWrite(NEOPIXEL_POWER, NEOPIXEL_POWER_ON);
  static smokecell::Cell theCell(esp_random());
  cell = &theCell;
  mesh::begin();                                      // this early, mesh.h says why
  Serial.begin(115200);
  Serial.setTxTimeoutMs(5);                           // no computer there: don't wait for it
  mesh::otaBegin();                                   // a new image is on trial
  enableLoopWDT();                                    // loop() stuck for 5 s: the chip restarts, and everything is off
}

void loop() {
  static bool updating = false;
  const bool busy = mesh::otaService();               // the start of an update stands still here for seconds
  if (busy != updating) {
    updating = busy;
    if (!busy) mesh::queue.clear();                   // what came in meanwhile must not run now
    cell->lock(busy, millis());
  }
  readUsb(busy);
  mesh::service(!busy && cell->idle());
  readMesh();
  const uint32_t now = millis();
  cell->button(digitalRead(BOOT_PIN) == LOW, now);
  const smokecell::Pins p = cell->step(now);
  outputs::write(p);
  showState(p, !mesh::heard(), now);
  delay(1);
}
