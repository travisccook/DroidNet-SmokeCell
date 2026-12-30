// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
// The cell on the WCB mesh, through Greg Hulette's WCB_Client. After src/mesh/mesh_intake.h in DroidNet-FlthyHPs (same author).
// Only main.cpp includes this.
#pragma once

#if __has_include("mesh_config.h")
  #include "mesh_config.h"
#elif defined(MESH_USE_EXAMPLE_CONFIG)
  #include "mesh_config.example.h"
#else
  #error "Copy include/mesh_config.example.h to include/mesh_config.h and fill it in from a WCB's ?BACKUP (the example says how)."
#endif

#if !defined(MESH_USE_EXAMPLE_CONFIG)
// A file that was copied but not filled in would build a board that can never join.
constexpr bool meshStrEq(const char* a, const char* b) { return *a == *b && (*a == '\0' || meshStrEq(a + 1, b + 1)); }
static_assert(!meshStrEq(MESH_PASSWORD, "change-me"), "include/mesh_config.h still has the example values: fill it in from a WCB's ?BACKUP.");
#endif
static_assert(MESH_DEVICE_ID >= 1 && MESH_DEVICE_ID <= 20, "MESH_DEVICE_ID is 1 to 20");

#include <Arduino.h>
#include <Preferences.h>
#include <WCB_Client.h>
#include <WiFi.h>
#include <esp_system.h>
#include <esp_wifi.h>

#include "../line_reader.h"
#include "../outputs.h"
#include "../version.h"
#include "command.h"
#include "line_queue.h"
#include "mesh_fingerprint.h"
#include "restart_limit.h"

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

static WCB_Client wcb(MESH_MAC_OCT2, MESH_MAC_OCT3, MESH_PASSWORD, MESH_WCB_QUANTITY, MESH_DEVICE_ID, onCommand);

static bool     up = false;                           // the radio has started
static uint32_t triedMs = 0;
static uint8_t  stall = 0;                            // the library's transmit watchdog. 2: restarting its radio part didn't help
static uint32_t lastLineMs = 0;
RTC_NOINIT_ATTR static RestartCount restarts;

// The mesh moved to another channel: start there next time. The number belongs to these settings, hence the fingerprint.
// False: the library moves the radio by itself. In loop(), so flash may be written.
static const uint32_t fingerprint = meshFingerprint(MESH_MAC_OCT2, MESH_MAC_OCT3, MESH_PASSWORD);
static bool onChannelMove(uint8_t channel) {
  Preferences prefs;
  prefs.begin("smokemesh", false);
  prefs.putUChar("ch", channel);
  prefs.putULong("fp", fingerprint);
  prefs.end();
  return false;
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
  if (!wcb.begin()) return;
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

  Preferences prefs;
  prefs.begin("smokemesh", false);
  const uint8_t channel = prefs.getUChar("ch", 0);    // 0: it never moved
  if (channel && prefs.getULong("fp", 0) == fingerprint) wcb.setMeshChannel(channel);
  prefs.end();

  wcb.onChannelMove(onChannelMove);
  wcb.setIdentity("SmokeCell", SM_FW_VERSION, "qtpys3", "smoke lights");
  wcb.setTxWatchdog(true);
  wcb.onTxStall(onTxStall);
  start();
}

// Every pass of loop(). idle: smoke, fans and lights are all off. Starting the radio again may take a while, and a restart
// ends everything, so both wait for that, however long it takes.
static void service(bool idle) {
  if (!up && idle && millis() - triedMs >= 10000) start();
  if (!up) return;
  wcb.update();
  const WCBTxWatchStatus tx = wcb.getTxWatchStatus();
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
  char line[188];
  const int n = snprintf(line, sizeof line, ";S0%s", text);
  if (n > 0 && n < (int)sizeof line) wcb.send(to, line);
}

static bool heard() {                                 // any other board on the mesh
  for (uint8_t n = 1; n <= WCB_MAX_BOARDS; n++) if (n != MESH_DEVICE_ID && wcb.isOnline(n)) return true;
  return false;
}

static void printState() {
  Serial.printf("mesh: radio %s, other boards heard: %s, they hear us: %s, lines dropped %u, restarts for the radio %lu\n", up ? "on" : "NOT STARTED",
                heard() ? "yes" : "NO", stall ? "NO" : "as far as we know", (unsigned)queue.dropped(), (unsigned long)restarts.count);
}

}  // namespace mesh
