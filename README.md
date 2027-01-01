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

## Install

You need the QT Py, a USB cable and Chrome or Edge on a computer.

1. Download [release/smokecell.bin](release/smokecell.bin).
2. Put the QT Py into upload mode: hold RESET, hold BOOT too, let go of RESET, then of BOOT. In this order an installed cell makes no
   smoke.
3. Open [Espressif's web flasher](https://espressif.github.io/esptool-js/), press Connect, choose the QT Py, set the flash address to
   `0x0`, choose the file and press Program. Then press RESET.
4. Open a serial terminal at 115200, for example [this one in the browser](https://googlechromelabs.github.io/serial-terminal/) or
   the Arduino IDE's Serial Monitor, set to send a new line after each line. Type `state`.

Smoke, fans and lights now work over USB. The QT Py's light is yellow until it hears a WCB.

## Join your droid's mesh

Send `?BACKUP` to any WCB. It lists its settings. Type four of them into the cell's serial terminal:

| The WCB lists | Type into the cell |
|---|---|
| `?MAC,2,D3` and `?MAC,3,3B` | `mesh oct D3 3B` |
| `?EPASS,...` | `mesh pw ...`, capital and small letters as they are |
| `?WCBQ,8` | `mesh q 8` |
| `?WCBCH,6`, if it is there | `mesh ch 6` |

Then type `mesh restart`. The light turns green when the cell hears a WCB, and `state` tells more.

- Don't send `?WCBQ` by itself to a WCB: it is a setting, not a question, and can store 0 boards.
- The cell is number 18. Check on a WCB with `?WDP,LIST` that no other board has that number, or choose another: `mesh id 17`.
- `mesh` shows the settings, but never the password.
- The settings stay through restarts and updates over the mesh. Flashing `smokecell.bin` again erases them.
- The password is stored unencrypted. Before you give the board away, flash `smokecell.bin` again: that erases it. `mesh off` only
  keeps the cell off the mesh.

## Updates over the mesh

Send `release/smokecell-update.bin`, which [release/manifest.json](release/manifest.json) describes, with DroidNet Signal Booster's mesh
updater. The settings stay.

Everything goes off when an update starts, and commands do nothing until it ends. The new version is on trial: it stays only if
it hears the mesh within 30 seconds, still runs after 2 minutes and is heard by a WCB. Otherwise the old version comes back.

## Build it yourself

You need [PlatformIO](https://platformio.org).

```bash
pio run -e smokecell-qtpys3-public -t upload      # by USB. Keeps the settings
pio device monitor
```

`python3 tools/release_esp32.py --public` packs the two files above from a build of a commit.

You can also build your settings in: copy `include/mesh_config.example.h` to `include/mesh_config.h`, fill it in, and use plain
`pio run`. A cell that has nothing stored yet stores them. **Never share a `.bin` built that way: it holds your mesh password.**
`python3 tools/release_esp32.py` packs it for the mesh updater, in `release/esp32/`, which git ignores.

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
