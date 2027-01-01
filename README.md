# DroidNet-SmokeCell

Firmware for a "bad motivator" smoke cell in an astromech's dome: a smoke machine, fans and three bright lights that make it look
as if the motivator blew. An Adafruit QT Py ESP32-S3 in the cell joins Greg Hulette's
[WCB](https://github.com/greghulette/Wireless_Communication_Board-WCB) mesh as `SmokeCell`, so a droid controller can use it
like any other board.

- Smoke, fans and lights are switched separately, each for the time you give.
- The three lights can be dimmed and run effects, each light its own.
- Everything works over the mesh and over USB. New versions can be installed over the mesh.
- The cell runs no show of its own: commands stored on a WCB do that.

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

**Don't press BOOT with a dry tank.** The usual "hold BOOT, tap RESET" for an upload can make smoke too. If an upload ever needs it: hold RESET **first**, then hold BOOT too, let go of RESET, then
of BOOT. A normal upload needs no button. If BOOT is held while the board gets power, no firmware runs until you press RESET.

**The QT Py's own light:** blue is smoke, red says it last started after a crash or a voltage dip, yellow that it hears no WCB,
green that it is ready.

## Read this first

- **These can trigger seizures in sensitive people:** flashing above 3 a second, random flashing, flicker, sparks, surge and dying
  lamp. Warn the people around the droid. The strobe's default is 3 a second.
- **Don't look into a lit light.** Each one runs at 1 A.
- **Never make smoke with a dry tank.**
- **There are no limits.** Smoke, fans and lights run as long as the command says. On heat sinks of the size below, steady
  light at full brightness is estimated to get too hot (85 °C) after 2 to 5 minutes. Lit a third of the time, it should settle
  near 60 °C.

What the firmware does take care of: everything is off at the start and after a crash; the timers run on the cell, so a lost
"stop" or a lost mesh can't keep smoke on past its time; the lights are held dark whenever their relay moves; a program that
hangs for 5 seconds restarts with everything off.

## Parts

| Part | Count | Notes |
|---|---|---|
| [Adafruit QT Py ESP32-S3, 5700](https://www.adafruit.com/product/5700) | 1 | 4 MB flash, 2 MB PSRAM. The firmware is built for this one |
| Smoke kit from [Wasteland Industries](https://www.etsy.com/shop/WastelandIndustries) | 1 | pump, tank with heater, and its board. Runs on 5 V, never on 12 V. See below |
| Relay module, 5 V, one channel | 3 | smoke, fans, lights. Set to switch on a high signal, and it has to accept 3.3 V |
| Fan, 24 V, 30 x 30 x 10 mm | 2 | |
| Cree CXA1304 LED, the 9 V type | 3 | about 10.5 V at 1 A |
| Mean Well LDD-1000L LED driver | 3 | 1 A, one per LED |
| Heat sink, 40 x 40 x 11 mm, with thermal tape | 3 | one per LED |
| [Pololu D24V60F5, 2865](https://www.pololu.com/product/2865) | 1 | 24 V to 5 V, 6 A |
| Perfboard, 50 x 70 mm, and screw terminals | 1 | carries the three LED drivers |
| Wago 221-415 | 5 | +24 V, 24 V ground, +5 V, 5 V ground, switched fan + |
| Small LED voltmeter | 1 | optional, shows the 5 V |

**The smoke kit:** I sent Wasteland Industries a private message on Etsy, and they put a kit together for me. I am very happy with
their product.

The cell expects 24 V that is already fused before it gets there. By calculation it takes up to about 2.4 A with everything on. Its
5 V converter gives up to about 4 A, most of it for the tank's heater.

## Wiring

![Wiring of the smoke cell](docs/wiring.svg)

| QT Py pin | Goes to | On |
|---|---|---|
| A1 | relay of the smoke kit | high |
| A2 | relay of the fans | high |
| A3 | relay of the lights' 24 V | high |
| MI, SCK, MO | DIM of the LED drivers: left, middle, right | high = lit, pulses to dim |
| BAT, GND | 5 V | |

- **Use the relays' normally open side** (COM and NO), so that everything is off without a signal.
- **An open DIM input means full light.** That is why the lights have a relay.
- **Measure a free DIM input before you connect it:** it must be under 3.3 V.
- **An LED's minus goes back to its own driver,** never to ground.
- **Never connect an LED to a driver that has power.**
- Power the QT Py through BAT, not 5V. BAT has a diode, so USB can be plugged in while the cell has power.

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

Douglas Bickert, AKA WarpCell, made the original cell design, the Warp Core Short Circuit Cell, that this smoke cell is based on.

Greg Hulette made the WCB, [WCB_Client](https://github.com/greghulette/WCBClient) and NaviCore, whose update code this uses.

GPL-3.0, see [LICENSE](LICENSE). Some files are MIT and say so; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
