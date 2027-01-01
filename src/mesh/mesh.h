// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
// The cell on the WCB mesh, through Greg Hulette's WCB_Client. After src/mesh/mesh_intake.h in DroidNet-FlthyHPs (same author).
// Only main.cpp includes this.
#pragma once

// The settings come from flash, typed in over USB. A build may carry a set of its own in include/mesh_config.h: it is stored when
// nothing is stored yet. The public build never looks at that file.
#if defined(SMOKE_PUBLIC_BUILD)
  #define SMOKE_BUILT_IN 0
#elif defined(MESH_USE_EXAMPLE_CONFIG)
  #include "mesh_config.example.h"
  #define SMOKE_BUILT_IN 1
#elif __has_include("mesh_config.h")
  #include "mesh_config.h"
  #define SMOKE_BUILT_IN 1
// A file that was copied but not filled in would build a board that can never join.
constexpr bool meshStrEq(const char* a, const char* b) { return *a == *b && (*a == '\0' || meshStrEq(a + 1, b + 1)); }
static_assert(!meshStrEq(MESH_PASSWORD, "change-me"), "include/mesh_config.h still has the example values: fill it in from a WCB's ?BACKUP, or delete it.");
#else
  #define SMOKE_BUILT_IN 0
#endif
#if SMOKE_BUILT_IN
static_assert(MESH_DEVICE_ID >= 1 && MESH_DEVICE_ID <= 19, "MESH_DEVICE_ID is 1 to 19");
static_assert(MESH_WCB_QUANTITY >= 1 && MESH_WCB_QUANTITY <= 20, "MESH_WCB_QUANTITY is 1 to 20");
static_assert(sizeof(MESH_PASSWORD) >= 2 && sizeof(MESH_PASSWORD) <= 40, "MESH_PASSWORD has 1 to 39 characters");
constexpr bool meshSigns(const char* p) { return !*p || (*p >= 0x20 && *p <= 0x7E && *p != '^' && *p != ',' && *p != ';' && meshSigns(p + 1)); }
static_assert(meshSigns(MESH_PASSWORD), "MESH_PASSWORD has a sign that no WCB's password can have");
#endif

#include <Arduino.h>
#include <WCB_Client.h>
#include <WiFi.h>
#include <esp_system.h>
#include <esp_wifi.h>

#include "../line_reader.h"
#include "../outputs.h"
#include "../version.h"
#include "command.h"
#include "line_queue.h"
#include "restart_limit.h"
#include "settings.h"
#include "settings_store.h"

namespace mesh {

struct SpinLock {                                     // push() runs on the Wi-Fi task, pop() in loop()
  portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
  void lock()   { portENTER_CRITICAL(&mux); }
  void unlock() { portEXIT_CRITICAL(&mux); }
};
static LineQueue<SpinLock, 16, kLineMax + 1> queue;

// On the Wi-Fi task: look and copy, nothing else.
static void onCommand(uint8_t sender, const char* line) {
  if (!smokecell::isOurs(line)) return;
  if (smokecell::isOff(line)) queue.pushAlone(sender, "#SMX");         // the short form always fits
  else queue.push(sender, line);
}

// tools/release_esp32.py looks for these words, and makes nothing public that has settings in it.
static const char* const BUILT_IN = SMOKE_BUILT_IN ? "SMOKECELL-SETTINGS:built-in" : "SMOKECELL-SETTINGS:none";

static smokecell::Settings running;                   // what this start uses
static smokecell::Settings typed;                     // what is stored, for the next one
static smokecell::From settingsFrom;
static bool notStored = false;                        // the built-in ones couldn't be written to flash
static WCB_Client* wcb = nullptr;                     // nullptr: not set up, no mesh. Everything else works

static bool     up = false;                           // the radio has started
static uint32_t triedMs = 0;
static uint8_t  stall = 0;                            // the library's transmit watchdog. 2: restarting its radio part didn't help
static uint32_t lastLineMs = 0;
RTC_NOINIT_ATTR static RestartCount restarts;

// The mesh moved to another channel: start there next time. False: the library moves the radio by itself. In loop(), so flash
// may be written.
static bool onChannelMove(uint8_t channel) { settings_store::saveMoved(running, channel); return false; }

static void loadSettings() {
  const smokecell::Settings* builtIn = nullptr;
#if SMOKE_BUILT_IN
  static smokecell::Settings own;
  own.oct2 = MESH_MAC_OCT2;
  own.oct3 = MESH_MAC_OCT3;
  own.hasOct = true;
  own.quantity = MESH_WCB_QUANTITY;
  own.id = MESH_DEVICE_ID;
  strncpy(own.password, MESH_PASSWORD, sizeof own.password - 1);
  builtIn = &own;
#endif
  uint8_t data[512];                                  // far more than now: a later version may have stored more
  settingsFrom = smokecell::choose(data, settings_store::read(data, sizeof data), builtIn, running);
  if (settingsFrom == smokecell::From::BuiltIn) notStored = !settings_store::write(running);
  typed = running;
}

static void onTxStall(uint8_t level, uint32_t) { stall = level; }

static void otaAttach();                              // mesh_ota.h

static void start() {
  triedMs = millis();
  otaAttach();                                        // before begin(): an update can arrive as soon as we join
#if defined(SMOKE_ROLLBACK_TEST)
  return;                                             // the bench image that never joins, to see the old one come back
#endif
  WiFi.setSleep(WIFI_PS_NONE);                        // a sleeping radio misses lines
  if (!wcb->begin()) return;
  up = true;
  esp_wifi_set_ps(WIFI_PS_NONE);
  // 15 dBm, not 20. Measured on this kind of QT Py for DroidNet-FlthyHPs (2026-12-18): at 20 the WCBs didn't hear it.
  esp_wifi_set_max_tx_power(60);                      // quarters of a dBm. Only counts once the radio runs
}

// First in setup() after the pins: the library prints two mesh settings (not the password) when it starts, and so early no
// terminal is connected yet.
static void begin() {
  const esp_reset_reason_t why = esp_reset_reason();
  const bool ours = why == ESP_RST_SW || why == ESP_RST_PANIC || why == ESP_RST_INT_WDT || why == ESP_RST_TASK_WDT || why == ESP_RST_WDT;
  if (!ours || !restarts.valid()) restarts.set(0);

  loadSettings();
  if (!smokecell::complete(running)) return;
  static WCB_Client client(running.oct2, running.oct3, running.password, running.quantity, running.id, onCommand);
  wcb = &client;
  const uint8_t moved = settings_store::movedChannel(running);
  wcb->setMeshChannel(moved ? moved : running.channel);
  wcb->onChannelMove(onChannelMove);
  wcb->setIdentity("SmokeCell", SM_FW_VERSION, "qtpys3", "smoke lights");
  wcb->setTxWatchdog(true);
  wcb->onTxStall(onTxStall);
  start();
}

// Every pass of loop(). idle: smoke, fans and lights are all off. Starting the radio again may take a while, and a restart
// ends everything, so both wait for that, however long it takes.
static void service(bool idle) {
  if (!wcb) return;
  if (!up && idle && millis() - triedMs >= 10000) start();
  if (!up) return;
  wcb->update();
  const WCBTxWatchStatus tx = wcb->getTxWatchStatus();
  if (restarts.count && cured(millis(), tx.level, tx.sinceProofMs)) restarts.set(0);
  if (stall >= 2 && idle && millis() - lastLineMs >= 5000 && mayRestart(restarts.count, millis())) {
    Serial.println("mesh: nobody hears this board, and restarting the radio didn't help. The board restarts");
    restarts.set(restarts.count + 1);
    outputs::allOffNow();
    Serial.flush();
    ESP.restart();
  }
}

static bool take(char* line, uint8_t& sender) {
  if (!queue.pop(line, &sender)) return false;
  lastLineMs = millis();
  return true;
}

// ";S0" in front: the WCB that asked prints the text on its USB port.
static void answer(uint8_t to, const char* text) {
  if (!wcb) return;
  char line[188];
  const int n = snprintf(line, sizeof line, ";S0%s", text);
  if (n > 0 && n < (int)sizeof line) wcb->send(to, line);
}

static bool heard() {                                 // any other board on the mesh
  if (!wcb) return false;
  for (uint8_t n = 1; n <= WCB_MAX_BOARDS; n++) if (n != running.id && wcb->isOnline(n)) return true;
  return false;
}

static void printSettings() {
  char text[200];
  if (smokecell::formatMesh(text, sizeof text, typed)) Serial.println(text);
  const uint8_t moved = settings_store::movedChannel(typed);
  if (moved && moved != typed.channel) Serial.printf("The mesh moved to channel %u, and the cell starts there\n", (unsigned)moved);
}

// A "mesh" line from USB, never from the mesh. The line may hold the password: it is never repeated.
// noRestart: why there can't be a restart now, or nullptr.
static void settingsLine(const char* line, const char* noRestart) {
  smokecell::MeshLine m;
  const char* why;
  if (!smokecell::parseMesh(line, m, why)) { Serial.printf("ignored. %s\n", why); return; }
  if (m.verb == smokecell::MeshVerb::Show) { printSettings(); return; }
  if (m.verb == smokecell::MeshVerb::Restart) {
    if (noRestart) { Serial.printf("not now: %s\n", noRestart); return; }
    outputs::allOffNow();
    Serial.println("restarting");
    Serial.flush();
    ESP.restart();
  }
  smokecell::Settings changed = typed;
  smokecell::apply(m, changed);
  if (!settings_store::write(changed)) { Serial.println("NOT SAVED: the board's memory refused it"); return; }
  if (m.verb == smokecell::MeshVerb::Channel) settings_store::forgetMoved();
  typed = changed;
  printSettings();
  Serial.println("Saved. 'mesh restart' uses it");
}

static void printState() {
  Serial.printf("%s, in use: %s%s\n", BUILT_IN, settingsFrom == smokecell::From::Stored ? "stored ones" : settingsFrom == smokecell::From::BuiltIn ? "built-in ones" : "none",
                notStored ? ", and they could NOT be stored" : "");
  if (!wcb) { Serial.println("mesh: not set up, type mesh"); return; }
  Serial.printf("mesh: radio %s, other boards heard: %s, they hear us: %s, lines dropped %u, restarts for the radio %lu\n", up ? "on" : "NOT STARTED",
                heard() ? "yes" : "NO", stall ? "NO" : "as far as we know", (unsigned)queue.dropped(), (unsigned long)restarts.count);
}

}  // namespace mesh
