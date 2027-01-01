# DroidNet-SmokeCell

Firmware for the "bad motivator" smoke cell in the dome of C2-B5: a smoke machine, fans and three bright lights that make it
look as if the motivator blew. An Adafruit QT Py ESP32-S3 in the cell joins Greg Hulette's
[WCB](https://github.com/greghulette/Wireless_Communication_Board-WCB) mesh as `SmokeCell`, so a droid controller can use it
like any other board. The cell runs no show of its own: commands stored on a WCB do that.

**State: first runs on the cell on 2026-12-30,** over the mesh, later that day with all three lights. Heat, BOOT and updates over the
mesh are not tested yet, nor are brightness and the effects glow, pulse, flicker, sparks, surge, dying lamp and chase: [docs/DROID_TESTS.md](docs/DROID_TESTS.md).

## Commands

| Line | What it does |
|---|---|
| `#SMS5` | smoke for 5 s |
| `#SMF40` | fans for 40 s |
| `#SML:LR\|10` | left and right light on for 10 s. `#SML:LR,40\|10`: at brightness 40 |
| `#SMT:LMR,8\|10` | strobe, 8 flashes a second, for 10 s. `R` in place of `8`: random |
| `#SMG` `#SMP` `#SMK` `#SMZ` `#SMU` `#SMD` `#SMC` | light effects: glow, pulse, flicker, sparks, surge, dying lamp, chase |
| `#SMX` | everything off now |
| `#SMI` `#SMQ` | version; what is on and why the board last started |

From a WCB: `;wSmokeCell,#SMS5`. Several at once: `;wSmokeCell,#SMF3^;wSmokeCell,#SMS3^;wSmokeCell,#SMT:LMR,R|3`. Everything
else is in [docs/COMMANDS.md](docs/COMMANDS.md).

**The BOOT button** on the QT Py makes smoke while you hold it. Letting go stops all smoke, also from a command.

**BOOT is no longer a safe button to press.** With this firmware on the board, the usual "hold BOOT, tap RESET" for an upload
can make smoke, also from a dry tank. If an upload ever needs it: hold RESET **first**, then hold BOOT too, let go of RESET, then
of BOOT. A normal upload needs no button. If BOOT is held while the board gets power, no firmware runs until you press RESET.

**The QT Py's own light:** blue is smoke, red says it last started after a crash or a voltage dip, yellow that it hears no WCB,
green that it is ready.

## Read this first

- **Flashing above 3 a second, and random flashing, flicker, sparks, surge and dying lamp, can trigger seizures** in people sensitive to it. Warn the people around the
  droid. The default is 3 a second.
- **Don't look into a lit light.** Each one runs at 1 A.
- **Never make smoke with a dry tank.**
- **There are no limits.** Smoke, fans and lights run as long as the command says. The lights sit on small heat sinks. By
  calculation, not measurement: steady light passes 85 °C, the limit used in the cell's design, after 2 to 5 minutes; lit a
  third of the time it settles near 60 °C.

What the firmware does take care of: everything is off at the start and after a crash; the timers run on the cell, so a lost
"stop" or a lost mesh can't keep smoke on past its time; the lights are held dark whenever their relay moves; a program that
hangs for 5 seconds restarts with everything off.

## No smoke?

If the pump runs but no smoke comes and the pen stays cold, the pen's tank may be screwed on too tightly. Back it off a little.
This happened on the droid after a refill.

## Wiring

| QT Py pin | Goes to | On |
|---|---|---|
| A1 | relay of the smoke kit | high |
| A2 | relay of the fans | high |
| A3 | relay of the lights' 24 V | high |
| SCK, MI, MO | dim input of the LED drivers: middle, left, right | high = lit |
| BAT, GND | 5 V | |

The relays are wired normally open. The drivers are Mean Well LDD-1000L, one per light. **An open dim input means full light**,
which is why the lights have a relay. Measure a free dim input before you connect it: it must be under 3.3 V.

## Build and install

You need [PlatformIO](https://platformio.org).

1. Copy `include/mesh_config.example.h` to `include/mesh_config.h` and fill in your mesh's settings. The example says where they
   are. Git ignores the file.
2. Check on a WCB with `?WDP,LIST` that no board has number 18, or choose another in that file.
3. Connect the QT Py by USB, and run `pio run -t upload`. This first time has to be by USB.
4. `pio device monitor`, then type `state`.

**The built firmware holds your mesh password. Never share a `.bin` made with your settings.** Releases here are source only.

## Updates over the mesh

1. Commit your change, then `pio run`.
2. `python3 tools/release_esp32.py` puts the image and its description in `release/esp32/`, which git ignores.
3. Send it with DroidNet Signal Booster's mesh updater.

Everything goes off when an update starts, and commands do nothing until it ends. The new version is on trial: it stays only if
it hears the mesh within 30 seconds, still runs after 2 minutes and is heard by a WCB. Otherwise the old version comes back.

## Tests

```bash
test/run.sh                                       # the logic, on a Mac or Linux
python3 -B -m unittest discover -s tools          # the tools
test/image_checks.sh                              # the built image, after pio run
```

## Thanks and license

Greg Hulette made the WCB, [WCB_Client](https://github.com/greghulette/WCBClient) and NaviCore, whose update code this uses.

GPL-3.0, see [LICENSE](LICENSE). Some files are MIT and say so; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
