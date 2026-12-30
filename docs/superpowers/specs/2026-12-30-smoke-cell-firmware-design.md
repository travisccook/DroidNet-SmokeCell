# SmokeCell firmware v1: design

**Status: approved by the user 2026-12-30.** Nothing is built yet.

## Why

C2-B5 has a dome cell that makes it look as if its "bad motivator" blew: smoke, fans that push it out, and three bright
lights. The hardware is built and runs a bench test program. This firmware replaces that program and joins the droid's
mesh, so the WCBs' stored commands can fire each function.

**The firmware runs no show.** The user decides the show in stored commands. The cell does one thing per command, for
the time given, and strobes the lights by itself.

## Goals

- Smoke, fans and lights on separate commands, each with its own timer. They may overlap.
- One command for a strobe: which lights, how fast or random, how long.
- Nothing stays on because of a lost message, a lost mesh or a restart.
- New versions can be installed over the mesh, with the dome closed.
- Commands appear in the command catalog that Signal Booster and Comlink use.

**Not in v1:** show sequences, the DroidNet light show contract, light brightness, maximum times, rest times, heat limits.
**Would be a failure:** smoke that keeps running past its time; lights that flare when the relay switches.

## Decided by the user

- No smoke time limit and no rest time. No heat limit for the lights: "heat is up to you". Any limit needs a new OK.
  (The cell's older design file, `bad-motivator-design.md`, still lists limits. This document wins.)
- Times when none is given: smoke 3 s, fans 5 s, strobe 1 s.
- Lost "stop": every command has a time, and the cell counts it down itself.
- Name `SmokeCell`, commands `#SM`.
- Mesh number 18, if the live mesh shows it is free. Not 17: the notes for the body lights and the rising core both suggest it.
- Hold BOOT for smoke, release and it stops.
- Public repo, GPL-3.0. Creating it on GitHub, pushing, merging to main and releasing each need the user's OK.
- Mesh settings in `include/mesh_config.h`, ignored by git and put in place by the user. Only an example is committed.
- Greg Hulette's `WCB_Client`.

## Approaches

1. **Small new program, plus the mesh and update code of DroidNet-FlthyHPs. Picked by the user.** Same QT Py, proven in
   the droid. More code than 2, but no cable for updates.
2. The same with USB updates only. Least code, but every update needs a cable in the dome.
3. The HoloLifter's own mesh code. Larger, and not `WCB_Client`.

## Commands

A line comes from the mesh (`;wSmokeCell,#SMS5`) or from USB. Capital or small letters and spaces make no difference.
Times are whole seconds.

| Line | What it does |
|---|---|
| `#SMS` `#SMS5` | smoke for 3 s, or for 5 s. `#SMS0` stops it |
| `#SMF` `#SMF40` | fans for 5 s, or for 40 s. `#SMF0` stops them |
| `#SML` `#SML:LR\|10` | lights on: all three for 3 s, or left and right for 10 s |
| `#SMT` `#SMT:LMR,8\|10` | strobe: all three, 3 flashes a second, 1 s; or 8 a second for 10 s |
| `#SMT:M,R\|10` | the middle light flashes at random for 10 s |
| `#SMX` | everything off now |
| `#SMI` | answers with version, board and update slot |
| `#SMQ` | answers with what is on, seconds left, and the last restart reason |

Grammar: `#SML[:lights][|seconds]` and `#SMT[:lights[,speed]][|seconds]`. Lights are any of `L`, `M`, `R`, each once, in any
order. Speed is 1 to 20 flashes a second, or `R` for random.

- A command sent again starts its timer from new. It doesn't add time.
- Each light follows the newest command that names it. The other lights carry on. Seconds 0 turns the named lights off.
- A line that isn't understood does nothing, so half a command never switches anything. From USB it prints why.
- There is no maximum time. A number longer than five digits counts as not understood.
- Actions send no answer. `#SMI` and `#SMQ` answer only the WCB that asked, as `;S0#SM:...`, as the PSI Pro does.

My calls, not the user's: 3 s for steady lights, 3 flashes a second when no speed is given, 20 as the fastest, the letters.

**Strobe.** All lights in one command flash together, lit a third of each cycle. To flash lights separately, send one
command per light. With `R`, every light has its own uneven flashes: lit 30 to 120 ms, dark 40 to 400 ms.
Flashing above 3 a second can trigger seizures in sensitive people, and random is often faster than that. The README says so.
It also gives the heat estimate from the cell's design file as a note.

## Rules that must hold

1. **Off at start.** The first thing `setup()` does is drive all six pins LOW. No output is remembered across a
   restart. BOOT held through a restart or an update counts only after it is released and pressed again.
2. **Lights' power.** On: dim pins LOW, relay closes, 50 ms wait, then the light pattern. Off: dim pins LOW, 5 ms wait, relay
   opens. The relay stays closed between flashes and opens when no light has time left. A light's time starts when its
   command arrives. An open dim pin means full light, so a dim pin is never left as an input.
3. **Timers live on the cell** and need no mesh.
4. **A stuck program restarts.** The loop watchdog (5 s) restarts the chip, which turns everything off. No `delay()` in the
   loop outside an update.
5. **`#SMX` can't get stuck in a queue.** The radio callback recognises it, drops the lines that arrived before it, and
   the loop acts on it first. It also ends smoke from BOOT, until BOOT is pressed again.
6. **BOOT.** Smoke while held (from 30 ms on, so that a spike is no press), without a time limit. Release stops all smoke, a running timer too.
7. **An update** turns everything off first and ignores commands and BOOT until it ends. The slot erase blocks for seconds,
   so the watchdog must not fire there. A new version stays only if it hears the mesh within 30 s, runs 2 minutes and
   is heard. Otherwise the old one comes back. It refuses an image without `DROIDNET-IMAGE:SmokeCell:qtpys3`.
8. **The radio's repair restart** (the library's transmit watchdog) waits until smoke, fans and lights are all off,
   however long that takes. Only its count of restarts is kept, so an unheard board doesn't restart over and over.

## Hardware

Adafruit QT Py ESP32-S3 (5700), PlatformIO board `adafruit_qtpy_esp32s3_n4r2`, platform, `min_spiffs.csv` and `WCB_Client`
commit as in `FlthyHPs-qtpys3`. Radio power 15 dBm, as there.

| Pin | Drives | On |
|---|---|---|
| A1, A2, A3 | relays: smoke, fans, 24 V of the light board | HIGH |
| SCK, MI, MO | dim: middle, left, right | HIGH = lit |
| BOOT | smoke button | LOW = pressed |
| NeoPixel | blue: smoke. Red: last start was a crash or voltage dip. Yellow: no WCB heard. Green: ready. First match wins | |

Dim pins are switched plainly, not with PWM: v1 has no brightness.

## Parts of the code

- `lib/SmokeCell/`: plain C++, no Arduino. Reads a line, keeps timers and light patterns, and says what each pin should
  be at a given time. Clock and random seed come in from outside, so the Mac tests run all of it.
- `src/`: pins, USB, BOOT, NeoPixel, mesh and updates. The line queue, update session, keep-or-roll-back rule and channel
  memory come from DroidNet-FlthyHPs (MIT, same author; `ota_core.h` after Greg Hulette's NaviCore, MIT) and keep their notices.
- `test/run.sh`, `tools/check_private.py` with the pre-commit hook, `tools/release_esp32.py`, `scripts/` for the version, `README.md`,
  `CLAUDE.md`, `docs/COMMANDS.md`, `THIRD_PARTY_NOTICES.md`, `LICENSE`: as in the sibling repos. CI runs the Mac tests and builds
  with the example mesh settings.

**USB, 115200:** all `#SM` lines, `state` (outputs, seconds left, last restart reason, uptime, version, mesh) and `help`. No mesh
setting is ever printed.

**Version:** `1.0.0-<commit>`, as in FlthyHPs. **Releases** are a tag with notes and source only: the built image holds the mesh
password, so it stays in the ignored `release/esp32/`.

## Other repositories

- **Droidnet-Command-Library:** a new board file `droidnet-smokecell.json`, on a branch, with a minor version bump.
  Smoke and fans are marked `power`, lights `cosmetic`. It goes out only after the commands have run on the cell.
- **DroidNetSignalBooster:** by reading its `release/4.0`, no change is needed. The Droid tab lists every mesh client by
  its own name, and `tools/mesh_ota_send.py` updates any board from its manifest. Not yet tried with this cell. Its bundled
  catalog is 4.6.0, so the new board arrives through Update Library or its next sync.
- Message the active Claude sessions before touching anything shared, and tell the body lights' session the cell's number.

## Tests

**On the Mac:** every command, default and bad line; timers, including the clock's wrap after 49 days; two functions
overlapping; newest command per light; strobe rate and random ranges; dim pins LOW whenever the relay changes; BOOT with
and without a timer; `#SMX` with a full queue; everything off when an update starts.

**At the droid, only after the user says they are there and the tank is filled:**

1. Dim wires still off the QT Py: measure a free dim pin. 3.3 V or more: stop, don't connect it.
2. Read the live mesh: is the cell's number free?
3. Flash over USB. All off at start; `state` is right.
4. Fans, then smoke by command and by BOOT, then each light, then strobe.
5. Start smoke for 5 s and switch the WCBs off: it stops by itself.
6. `#SMX` from a WCB. A restart while things run: all off.
7. Heat sinks after 30 s steady, and after 5 minutes at the default strobe. Write the results in the repo.
8. One update over the mesh, and one with the image that never joins, to see the old version come back. Outputs go off when
   it starts, and the watchdog stays quiet during the erase: FlthyHPs has no loop watchdog, so this part is new.

## Left to the builder

File names inside the folders, wording of printed lines, exact fields of the `#SMI` and `#SMQ` answers (at most 187 characters;
`#SMI` contains `ver=<version>`, which the updater looks for; the manifest has it ask after the 2-minute trial).
