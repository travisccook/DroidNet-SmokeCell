# SmokeCell Firmware v1 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Firmware for C2-B5's smoke cell that fires smoke, fans and lights by timed `#SM` commands over the WCB mesh.

**Architecture:** `lib/SmokeCell` is plain C++ and decides everything: it reads a line, keeps the timers and says what each pin should be now. `src/` only moves that to pins, USB, the mesh and updates. Mesh and update code is adapted from `../DroidNet-FlthyHPs`.

**Tech Stack:** C++17, PlatformIO, Arduino-ESP32 3.x (pioarduino 55.03.313), WCB_Client, Python 3 for tools, clang++ for the Mac tests.

**Spec:** `docs/superpowers/specs/2026-12-30-smoke-cell-firmware-design.md`

## Global Constraints

- Never open, print, copy or commit any `mesh_config.h`, here or in another repo. Exclude it from every search.
- No maximum times, rest times or heat limits. Adding one needs the user's OK.
- Don't flash a board or run hardware until the user says they are at the droid and the tank is filled.
- Ask the user before creating the GitHub repo, pushing, merging to main or releasing. Work on branch `feat/v1`.
- Pins: A1 smoke, A2 fans, A3 light power, SCK middle, MISO left, MOSI right. HIGH = on. All LOW first in `setup()`.
- Defaults: smoke 3 s, fans 5 s, steady lights 3 s, strobe 1 s at 3 flashes a second. Speed 1 to 20.
- `platform`, `board = adafruit_qtpy_esp32s3_n4r2`, `board_build.partitions = min_spiffs.csv`, `-DARDUINO_USB_CDC_ON_BOOT=1` and WCBClient commit
  `499fe6a295e9c707fd6b60f4b977a02fa3c3ede0`: exactly as in env `FlthyHPs-qtpys3`.
- Name `SmokeCell`, mesh number 18, image marker `DROIDNET-IMAGE:SmokeCell:qtpys3`, version `1.0.0-<commit>` (27 characters at most).
- `lib/SmokeCell`: no Arduino, no heap, no floats. No `delay()` in `loop()` outside an update or a restart.
- New files: `Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only`. Files taken from FlthyHPs keep their MIT header.
- Commits end with `Co-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>`.

## Review Focus

1. `#SMX` arrives while the line queue is full: everything still goes off, and older lines don't run after it (Task 5).
2. A line longer than the queue's slot: refused whole, never cut into a shorter valid command (Task 5).
3. BOOT held while the board restarts or an update ends: no smoke until it is released and pressed again (Task 2).
4. A light command arrives in the 5 ms while the light relay is about to open: the light comes on, with no flare (Task 2).
5. A timer runs across the clock's wrap after 49 days: it still ends on time (Task 2).

---

### Task 1: Read a command

**Files:**
- Create: `lib/SmokeCell/src/command.h`, `lib/SmokeCell/src/command.cpp`, `test/check.h` (the `CHECK` macro and `done()` from `../DroidNet-WLEDController/test/check.h`, nothing else), `test/run.sh`, `.gitignore`
- Test: `test/test_command.cpp`

**Interfaces:**
- Produces:

```cpp
namespace smokecell {
enum : uint8_t { LEFT = 1, MIDDLE = 2, RIGHT = 4, ALL_LIGHTS = 7 };
enum class Verb : uint8_t { None, Smoke, Fans, Lights, Strobe, Off, Info, State };
constexpr uint8_t RANDOM = 0;                       // Command::speed
struct Command { Verb verb = Verb::None; uint8_t lights = 0; uint8_t speed = 0; uint32_t seconds = 0; };
bool isOurs(const char* line);                      // starts with #SM
bool parse(const char* line, Command& out, const char*& why);   // false: out.verb is None, why says what is wrong
bool isOff(const char* line);                       // parses as #SMX. Safe on the Wi-Fi task
}
```

- [ ] **Step 1:** `git switch -c feat/v1`. `.gitignore`: `.pio/`, `.vscode/`, `include/mesh_config.h`, `release/esp32/`, `__pycache__/`, `.DS_Store`, `src/idf_component.yml*`. Check: `git check-ignore include/mesh_config.h release/esp32/x.bin` prints both.
- [ ] **Step 2:** `test/run.sh`: like WLEDController's, only its generic part: every `test/test_*.cpp` built with `lib/SmokeCell/src/*.cpp`, `-I src`, `-std=c++17 -Wall -Wextra -Werror` and ASan + UBSan; an optional name runs one test. Ends with `ALL PASSED` or exits 1.
- [ ] **Step 3: Write the failing test.** With `P(line)` returning the parsed `Command`:

| Line | verb, lights, speed, seconds |
|---|---|
| `#SMS`, `#SMS5`, `#SMS0`, `#sms 5`, `# S M S 5` | Smoke; seconds 3, 5, 0, 5, 5 |
| `#SMF`, `#SMF40` | Fans; 5, 40 |
| `#SML`, `#SML:LR\|10`, `#SML\|7`, `#SML:rl` | Lights; ALL 3, LEFT+RIGHT 10, ALL 7, LEFT+RIGHT 3 |
| `#SMT`, `#SMT:LMR,8\|10`, `#SMT:M,R\|10`, `#SMT:R`, `#SMT\|4` | Strobe; ALL/3/1, ALL/8/10, MIDDLE/RANDOM/10, RIGHT/3/1, ALL/3/4 |
| `#SMX`, `#SMI`, `#SMQ` | Off, Info, State |
| `#SMS99999` | Smoke 99999 |

Refused, with `verb == None` and a non-empty `why`: `#SM`, `#SMZ`, `#SMS100000`, `#SMS-5`, `#SMS5x`, `#SMS5.5`, `#SMX1`, `#SML:`, `#SML:LL`, `#SML:Q`, `#SML|`, `#SML10`, `#SMT:L,`, `#SMT:L,0`, `#SMT:L,21`, `#SMT:,5`, `#SMT:L,5|`, an empty line, `#HLS`. `isOff` is true for `#SMX` and `#smx`, false for `#SMX1` and `#SMS0`.
- [ ] **Step 4:** Run `test/run.sh command`. Expected: compile error, `command.h` missing.
- [ ] **Step 5:** Implement the three functions. Skip spaces and compare in upper case while reading; no copy of the line.
- [ ] **Step 6:** Run `test/run.sh command`. Expected: `0 failed`, `ALL PASSED`.
- [ ] **Step 7:** Commit `feat: read the #SM commands`.

### Task 2: Timers, lights and the button

**Files:**
- Create: `lib/SmokeCell/src/cell.h`, `lib/SmokeCell/src/cell.cpp`
- Test: `test/test_cell.cpp`

**Interfaces:**
- Consumes: `Command`, `Verb`, light bits from Task 1.
- Produces:

```cpp
struct Pins { bool smoke = false, fans = false, power = false, left = false, middle = false, right = false; };
struct Left { uint32_t smoke = 0, fans = 0, light[3] = {}; bool held = false; };   // whole seconds, rounded up; light: L, M, R
class Cell {
 public:
  explicit Cell(uint32_t seed);                     // 0 is allowed
  void run(const Command& c, uint32_t nowMs);       // Info, State and None do nothing
  void button(bool down, uint32_t nowMs);           // the raw pin, every pass. Debounced here, 30 ms
  void allOff(uint32_t nowMs);
  void lock(bool on, uint32_t nowMs);               // an update: all off, run() and button() ignored until lock(false)
  Pins step(uint32_t nowMs);                        // every pass
  bool idle() const;                                // nothing on, relay open
  Left left(uint32_t nowMs) const;
};
constexpr uint32_t POWER_ON_MS = 50, POWER_OFF_MS = 5, DEBOUNCE_MS = 30;
```

- [ ] **Step 1: Write the failing tests.** Step the clock 1 ms at a time. After every `step()`, a shared check: a lit dim pin only with `power` true for at least 50 ms, and no dim pin lit in the last 5 ms before `power` goes false.
  - `starts_off`: all six pins false; `idle()`.
  - `smoke_time`: `#SMS5` at 1000: smoke true through 5999, false at 6000. Same for fans.
  - `again_restarts_timer`: `#SMS5` at 0 and at 3000: ends at 8000.
  - `zero_stops`: `#SMS0`, `#SMF0`, `#SML:L|0` each stop only what they name.
  - `overlap`: fans 40 at 0, smoke 6 at 5000, lights 3 at 6000: each ends on its own time.
  - `newest_wins_per_light`: `#SMT:LMR,3|10`, then `#SML:M|2`: middle steady for 2 s and then dark; left and right strobe on.
  - `strobe_rate`: for speeds 1, 3, 8 and 20 over 10 s: flashes counted on one light within 1 of speed x 10; lit share 30 to 36 %; named lights always equal.
  - `random`: for 20 seeds, 0 included: every full flash 30 to 120 ms, every gap 40 to 400 ms; the three lights differ.
  - `power_order`: `#SML|1` at 0: power at 0, dims from 50 to 999, power false at 1005.
  - `light_during_opening`: `#SML:L|1`, then `#SML:L|1` at 1002: power never drops, left lit again.
  - `button_smoke`: down at 1000: smoke within 1 ms; still on after 10 minutes; up: off within 30 ms. A 10 ms bounce changes nothing.
  - `button_release_stops_timer`: `#SMS60`, press, release: off.
  - `off_while_held`: held, `#SMX` or `#SMS0`: off, stays off until released and pressed again.
  - `held_at_start`: down from the first call: no smoke until released and pressed.
  - `lock`: everything on, `lock(true)`: smoke and fans off at once, dims off, power off after 5 ms; commands and button ignored; after `lock(false)` with BOOT still down: no smoke.
  - `clock_wrap`: `#SMS5` and `#SMT|5` at `0xFFFFFFFF - 2000`: both end after 5000 ms.
  - `longest_time`: `#SMT:L,20|99999`: still strobing at the right rate in the last second.
- [ ] **Step 2:** Run `test/run.sh cell`. Expected: compile error, `cell.h` missing.
- [ ] **Step 3:** Implement `Cell`. Strobe: lit when `(elapsedMs * speed) % 1000 < 333` in `uint32_t` (the longest time still fits). Random: one xorshift state per light, drawn at each change. Compare only time differences.
- [ ] **Step 4:** Run `test/run.sh`. Expected: `ALL PASSED`.
- [ ] **Step 5:** Commit `feat: timers, strobe and the BOOT button`.

### Task 3: Answers

**Files:**
- Create: `lib/SmokeCell/src/report.h`, `lib/SmokeCell/src/report.cpp`
- Test: `test/test_report.cpp`

**Interfaces:**
- Consumes: `Left` from Task 2.
- Produces: `enum class Start : uint8_t { PowerOn, Brownout, Crash, Hung, Restart, Other };`
  `int formatInfo(char* out, size_t cap, const char* version, const char* slot);`
  `int formatState(char* out, size_t cap, const Left& l, Start start, uint32_t upSeconds);` Both return the length, or 0 when it doesn't fit.
  `bool wasFault(Start);` true for Brownout, Crash, Hung.

- [ ] **Step 1: Write the failing test.** Exact text:
  - `#SM:INFO ver=1.0.0-abc1234 board=qtpys3 slot=app0`
  - `#SM:STATE smoke=3 fans=0 left=0 middle=2 right=0 start=power-on up=125`
  - With BOOT held: `smoke=held`. Starts: `power-on brownout crash hung restart other`.
  - The longest possible state line plus the `;S0` in front is at most 187 characters. A buffer one too small returns 0.
- [ ] **Step 2:** Run `test/run.sh report`. Expected: compile error.
- [ ] **Step 3:** Implement with `snprintf`.
- [ ] **Step 4:** Run `test/run.sh`. Expected: `ALL PASSED`. Commit `feat: answers for version and state`.

### Task 4: The board, without the mesh

**Files:**
- Create: `platformio.ini`, `scripts/version.py` (from FlthyHPs `scripts/wdp_fw.py`; defines `SM_COMMIT`), `src/version.h`, `src/outputs.h`, `src/outputs.cpp`, `src/main.cpp`

**Interfaces:**
- Consumes: Tasks 1 to 3.
- Produces: `src/version.h`: `#define SM_FW_BASE "1.0.0"`, `SM_FW_VERSION` = base `-` commit, with a `static_assert` on 27 characters.
  `namespace outputs { void begin(); void write(const smokecell::Pins&); void allOffNow(); }`
  In `main.cpp`: `static smokecell::Cell* cell;` and `static void runLine(uint8_t from, const char* line)`, where `from` 0 is USB.

- [ ] **Step 1:** `platformio.ini` with env `smokecell-qtpys3` as in Global Constraints, `build_src_flags = -Wall -Wextra`, default env the same. No NeoPixel library: the core's `rgbLedWrite`.
- [ ] **Step 2:** `outputs::begin()`: for each pin LOW, output, LOW. `write()`: when `power` is false, dim pins first, then the relays; when true, relays first. `allOffNow()`: dims LOW, `delay(5)`, relays LOW; it is for the moment before an update or a restart, and doesn't use `Cell`.
- [ ] **Step 3:** `setup()` in this order: `outputs::begin()`; BOOT `INPUT_PULLUP`; NeoPixel power; `Cell` seeded with `esp_random()`; `Serial.begin(115200)`, `setTxTimeoutMs(5)`; `enableLoopWDT()` last.
- [ ] **Step 4:** `loop()`: USB lines (ended by CR or LF, longer than 63 characters refused whole), `button()`, `step()`, `write()`, NeoPixel every 50 ms, `delay(1)`. USB knows every `#SM` line, `state` and `help`. A bad line prints `why`. `state` prints `formatState`, `formatInfo` and the free memory.
- [ ] **Step 5:** NeoPixel, first match wins: blue `(0,0,40)` smoke; red `(40,0,0)` after a fault start; yellow `(30,20,0)` no WCB heard; green `(0,25,0)`. Without the mesh, yellow never shows. `Start` comes from `esp_reset_reason()` as in the bench program, with watchdogs as `Hung` and `ESP_RST_SW` as `Restart`.
- [ ] **Step 6:** Run `~/.platformio/penv/bin/pio run`. Expected: `SUCCESS`, no warning from `src/` or `lib/SmokeCell`. Don't upload. Commit `feat: the board, by USB and BOOT`.

### Task 5: The mesh

**Files:**
- Create: `src/mesh/line_queue.h`, `src/mesh/mesh_fingerprint.h` (from FlthyHPs), `src/mesh/restart_limit.h`, `src/mesh/mesh.h`, `include/mesh_config.example.h`
- Modify: `src/main.cpp`, `platformio.ini` (WCBClient)
- Test: `test/test_line_queue.cpp`, `test/test_restart_limit.cpp`

**Interfaces:**
- Consumes: `isOff`, `isOurs`, `Cell::idle()`, `runLine`.
- Produces: `LineQueue<Lock, SLOTS, LEN>` as in FlthyHPs, changed: `push()` refuses a line of `LEN` characters or more instead of cutting it; new `bool pushAlone(uint8_t sender, const char* line)` empties the queue and adds the line under one lock.
  `struct RestartCount` (magic, count, sum) with `seal`, `valid`; `mayRestart(count, uptimeMs)` and `cured(uptimeMs, level, sinceProofMs)`, with the numbers of `warm_state.h`.
  `namespace mesh { void begin(); void service(bool idle); bool take(char* line, uint8_t& sender); void answer(uint8_t to, const char* text); bool heard(); }`

- [ ] **Step 1: Write the failing tests.**
  - Queue: FlthyHPs' tests for order, full and `clear()`; a 63-character line passes and a 64-character line is refused and counted; full queue, then `pushAlone(2, "#SMX")`: the next `pop` gives it and then nothing; a line pushed after it comes after it.
  - Restart limit: two free restarts, a third only after an hour; `cured` only after 10 minutes, level 0, proof under 60 s old; random memory is not `valid`.
- [ ] **Step 2:** Run `test/run.sh`. Expected: both fail to compile. Then write both headers and run again. Expected: `ALL PASSED`.
- [ ] **Step 3:** `mesh_config.example.h`: FlthyHPs' text and names, with `MESH_DEVICE_ID 18` and `MESH_PASSWORD "change-me"`. Keep the `#error` when the real file is missing, the check for `change-me`, and `MESH_USE_EXAMPLE_CONFIG`.
- [ ] **Step 4:** `mesh.h`, after `mesh_intake.h`: identity `setIdentity("SmokeCell", SM_FW_VERSION, "qtpys3", "smoke lights")`, saved channel in NVS `smokemesh` with the fingerprint, no modem sleep, 15 dBm after `begin()`, transmit watchdog. The callback, on the Wi-Fi task: not ours, ignore; `isOff`, `pushAlone`; else `push`. Queue 16 lines of 64. `answer` sends `;S0` plus the text to the asking WCB. Trying to join again, every 10 s, and the repair restart both wait for `idle`, without a time after which they interrupt. `heard()`: any WCB online.
- [ ] **Step 5:** `main.cpp`: `mesh::begin()` before `enableLoopWDT()`; in the loop `mesh::service(cell->idle())`, then up to 4 lines through `runLine`. A bad line from the mesh does nothing and is printed on USB.
- [ ] **Step 6:** Build with the example settings: `PLATFORMIO_BUILD_FLAGS=-DMESH_USE_EXAMPLE_CONFIG ~/.platformio/penv/bin/pio run`. Expected: `SUCCESS`. Without the flag and without the user's file, the build stops with the `#error`. Commit `feat: join the mesh as SmokeCell`.

### Task 6: Updates over the mesh

**Files:**
- Create: `src/ota/ota_core.h`, `src/ota/ota_validity.h`, `src/mesh/mesh_ota.h` (from FlthyHPs), `tools/release_esp32.py`, `test/image_checks.sh`
- Modify: `src/main.cpp`, `platformio.ini` (env `smokecell-qtpys3-rollbacktest`, `-DSMOKE_ROLLBACK_TEST`)
- Test: `test/test_ota_core.cpp`, `test/test_ota_validity.cpp`, `tools/test_release_esp32.py` (all from FlthyHPs)

**Interfaces:**
- Consumes: `outputs::allOffNow()`, `Cell::lock()`, `mesh` from Task 5.
- Produces: `bool otaService()`: true while an update runs. Namespace `smokeota`.

- [ ] **Step 1:** Copy the tests, change namespace and marker, run `test/run.sh`: they fail to compile. Copy the two `ota/` headers, change only namespace, marker and the header's repo name. Run again. Expected: `ALL PASSED`.
- [ ] **Step 2:** `mesh_ota.h`: replace `otaServosOff()` in `begin()` and before a rollback with `outputs::allOffNow()`; add it before the restart into a new image. In `EspOtaFlash::begin()` call `disableLoopWDT()` before `esp_ota_begin` and `enableLoopWDT()` after it, on every way out.
- [ ] **Step 3:** `main.cpp`: call `otaService()` first in every pass. When it turns true, `cell->lock(true)`; when it turns false, empty the queue and `cell->lock(false)`. BOOT and commands do nothing meanwhile; `step()` and `write()` keep running.
- [ ] **Step 4:** `release_esp32.py`: node `SmokeCell`, the two envs, image `smokecell-qtpys3.bin`, version read from `src/version.h`, and `"confirm": {"ask": ";w{target},#SMI", "expect": "ver={version}\\b", "after_s": 135, "tries": 4, "every_s": 10}`. Tests: FlthyHPs' tests adapted, plus one that checks this `confirm` entry. Run `python3 -B -m unittest discover -s tools`. Expected: `OK`.
- [ ] **Step 5:** `test/image_checks.sh`: `verifyRollbackLater` defined in `main.cpp.o`, and the marker in `firmware.bin`. Build both envs with the example settings and run it. Expected: `SUCCESS` twice, `image checks OK`. Commit `feat: updates over the mesh`.

### Task 7: Documents, private-data check and CI

**Files:**
- Create: `LICENSE` (GPL-3.0, from DroidNet-HoloFan), `THIRD_PARTY_NOTICES.md` (WCB_Client MIT, NaviCore MIT, DroidNet-FlthyHPs MIT, Arduino-ESP32), `README.md`, `CLAUDE.md`, `docs/COMMANDS.md`, `docs/DROID_TESTS.md`, `tools/check_private.py`, `tools/test_check_private.py`, `tools/install_hooks.sh`, `tools/githooks/pre-commit` (these four from DroidNet-WLEDController), `.github/workflows/ci.yml`

- [ ] **Step 1:** `docs/COMMANDS.md`: the spec's command table and rules, the answers, `state` and `help`, and one stored-command example: `;wSmokeCell,#SMF40^;t5000^;wSmokeCell,#SMS6^;wSmokeCell,#SMT:LMR,R|8`.
- [ ] **Step 2:** `README.md`: what it is, wiring, first install, commands, updates. It says: flashing above 3 a second, and random, can trigger seizures; don't look into a lit light; no limits, with the heat estimate (steady: past 85 °C in 2 to 5 minutes; lit a third: about 60 °C; calculated, not measured); never run smoke with a dry tank; the built image holds the mesh password. Say plainly that nothing has run on the cell yet.
- [ ] **Step 3:** `docs/DROID_TESTS.md`: the spec's eight droid tests as a table with empty result columns.
- [ ] **Step 4:** `CLAUDE.md`: layout, build and test commands, the spec's "Rules that must hold", and Global Constraints on `mesh_config.h`, limits, flashing and asking first.
- [ ] **Step 5:** CI on push and pull request: `test/run.sh`, the Python tests, `check_private.py`, both builds with the example settings, `image_checks.sh`.
- [ ] **Step 6:** Run every CI command here, then `sh tools/install_hooks.sh`. Expected: all pass. Commit `docs: README, commands, droid tests; CI`.

### Task 8: The command catalog

**Files (in a new worktree of `../Droidnet-Command-Library`, branch `feat/smokecell`):**
- Create: `libraries/boards/droidnet-smokecell.json`
- Modify: `libraries/manifest.json`

- [ ] **Step 1:** Check for active sessions in that repo and message them. Read `docs/BOARD_AUTHORING_GUIDE.md`.
- [ ] **Step 2:** Board `droidnet-smokecell`, name `SmokeCell · DroidNet`, confidence `community`, `device-native`. Commands with ids `smokecell.smoke`, `.fans` (safety `power`), `.lights`, `.strobe`, `.strobe.random`, `.off`, `.info`, `.state` (`cosmetic`), templates `#SMS{seconds}`, `#SMF{seconds}`, `#SML:{lights}|{seconds}`, `#SMT:{lights},{speed}|{seconds}`, `#SMT:{lights},R|{seconds}`, `#SMX`, `#SMI`, `#SMQ`. `lights` is an enum of the seven combinations `LMR LM LR MR L M R`; `speed` 1 to 20, default 3; seconds default as in the spec, 0 to 99999. One example each, and a routing note: send to `;wSmokeCell,`.
- [ ] **Step 3:** Next free minor `libraryVersion` (4.9.0 today). Leave `releases.json` alone: that is the release.
- [ ] **Step 4:** `npm run validate && npm test`. Expected: both pass. Commit there. **Stop:** no push and no pull request until Task 9 has passed and the user agrees.

### Task 9: At the droid (with the user)

- [ ] **Step 1:** Wait until the user says they are at the droid and the tank is filled. Ask them to put `include/mesh_config.h` in place, with number 18.
- [ ] **Step 2:** Go through `docs/DROID_TESTS.md` in order and write down each result. 3.3 V or more on a free dim pin: stop.
- [ ] **Step 3:** Set `tested_on_hardware` and the README to what was really tested. Then ask, one at a time: create the GitHub repo, push, merge to main, release `v1.0.0`, and the catalog's pull request.
