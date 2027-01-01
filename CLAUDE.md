# CLAUDE.md

Guidance for Claude Code and other coding assistants working in this repository.

DroidNet-SmokeCell is the firmware of the smoke cell in C2-B5's dome: a QT Py ESP32-S3 that switches smoke, fans and three
lights, on Greg Hulette's WCB mesh as `SmokeCell`, number 18. The design, with the user's decisions, is in
`docs/superpowers/specs/2026-12-30-smoke-cell-firmware-design.md`. The cell itself is in C2Fusion,
`droids/C2B5/parts/mk4-dome/bad-motivator-design.md`.

## Layout

    lib/SmokeCell/    the logic: plain C++17, no Arduino, no heap, no floats. command, light (the effects), cell (timers, relay, BOOT), report,
                      settings (the mesh settings)
    src/              pins, USB, main loop; mesh/ the WCB mesh and its updates; ota/ the update rules, plain C++
    include/          mesh_config.example.h. The real mesh_config.h is ignored by git
    test/             tests that need no board; image_checks.sh for the built image
    tools/            private-data check, packing an update
    docs/             COMMANDS, wiring.svg
    notes/            only on the user's Mac, ignored by git: DROID_TESTS

## Build and test

```bash
test/run.sh                                                          # a few seconds
python3 -B -m unittest discover -s tools
~/.platformio/penv/bin/pio run -e smokecell-qtpys3-public            # the public image, without mesh settings
test/image_checks.sh smokecell-qtpys3-public
PLATFORMIO_BUILD_DIR=/tmp/smokecell-example PLATFORMIO_BUILD_FLAGS=-DMESH_USE_EXAMPLE_CONFIG ~/.platformio/penv/bin/pio run
python3 tools/check_private.py                                       # also the pre-commit hook: sh tools/install_hooks.sh
```

One `pio run` at a time, also with separate build folders: they share a file in `~/.platformio`.

## Rules that must hold

- **Off at start.** `outputs::begin()` is the first thing in `setup()`. Nothing about smoke, fans or lights survives a restart.
- **The dim pins are LOW whenever the lights' relay moves**, with 50 ms after it closes and 8 ms before it opens (a pulse
  takes up to 2 ms to end). An open dim pin is full light: never make one an input, and never attach or detach its pulses
  (`ledcAttach`, `ledcDetach`) after `outputs::begin()`. Whoever switches the pins past the cell (`outputs::allOffNow()`) must also stop the
  cell, or its next pass switches them on again.
- **Every restart goes through `outputs`' shutdown handler**, which switches all off: the chip keeps its pins through a restart,
  and a USB upload starts with one.
- **Timers live on the cell** and need no mesh.
- **`loop()` never stands still.** Its watchdog restarts the chip after 5 s. Only an update may block, and the slot erase pauses
  the watchdog.
- **`#SMX` gets through a full queue**, and nothing sent before it runs after it.
- **No limits.** The user decided against longest times, rest times and heat limits for smoke, fans and lights. Don't add one
  without asking.
- A line that is too long or not understood does nothing. Never cut one short: half of it could be a valid command.
- An update refuses an image without `DROIDNET-IMAGE:SmokeCell:qtpys3`, and `verifyRollbackLater()` must stay in `main.cpp.o`.

- **The mesh settings survive every update.** The stored bytes (`pack` in `settings.cpp`) only ever grow at the end, and a test holds
  those of version 1. Without settings there is no mesh client (`mesh::wcb` is `nullptr`), and everything else works.
- **"mesh" lines only from USB, and nothing typed is repeated** unless it starts with `#SM`: it may hold the password.

## Never in git, never shown

`include/mesh_config.h` holds the mesh password. Never open, print or copy it; the user puts it in place. Plain `pio run` builds it in,
so that image holds the password too, and `release/esp32/` is ignored. Only `tools/release_esp32.py --public` makes files for
everybody. They wait in `release/candidate/` (ignored) and move to `release/` with `--publish` once a board has run exactly them. Push a README that links to them only together with them.

## With the user

- Ask before: flashing the board, anything that runs smoke, fans or lights, pushing, merging to main, releasing. Smoke only when
  the user says they are at the droid and the tank is filled.
- Say what was measured, calculated or never tried. Results from the droid go into `notes/DROID_TESTS.md`, which stays out of git.
- Plain, short words.
- The README says what the cell is and does, for somebody building one. No project state, test results or stories in it: those go into
  `notes/DROID_TESTS.md`.
