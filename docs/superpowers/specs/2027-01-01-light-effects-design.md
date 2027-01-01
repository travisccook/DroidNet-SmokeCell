# Light effects: design

**Status: approved by the user 2027-01-01.** Built and tested on the Mac, not yet on the droid.

## Why

The user has ideas for a show in which the motivator blows. It will need more from the lights than on, off and strobe. This adds
the building blocks. The show itself comes later, and is designed with the user then.

## Goals

- Brightness for every light effect, and seven new effects, each one command that the cell times by itself.
- Any mix: each light follows the newest command that names it.
- The later show can start the same effects from inside the firmware.

**Not in this:** the show or any sequence, patterns made of steps, new smoke or fan functions, limits on time or heat.
**Would be a failure:** a light that flares when the relay moves or the board restarts; a present command that acts differently.

## Approaches

1. **Ready-made effects on the cell. Picked by the user.** Smooth whatever the mesh does, and the show can reuse them.
2. Only brightness and fades. Least code, but flicker and sparks would be many WCB commands, uneven over the mesh.
3. Patterns sent as lists of steps. Most freedom, but that is the show's tool, so not before the show is designed.

## Commands

Form: `#SM<letter>[:lights[,values]][|seconds]`. Values can be left out from the right. The letters, values and defaults are my
calls.

| Line | Effect | Values, in order (default) | Seconds (default) |
|---|---|---|---|
| `#SML:LR,40\|10` | steady | brightness (100) | 3 |
| `#SMT:LMR,8,40\|10` | strobe | speed 1 to 20 or `R` (3), brightness (100) | 1 |
| `#SMG:LMR,100,2,3\|10` | glow: fades up, holds, fades out | brightness (100), seconds up (1), seconds down (1) | 5 |
| `#SMP:M,60,3\|12` | pulse: breathes between a tenth of the brightness and all of it | brightness (100), seconds per breath 1 to 20 (3) | 6 |
| `#SMK:LMR,80\|10` | flicker: a failing lamp. Mostly lit, with uneven dips and short blackouts | brightness (100) | 5 |
| `#SMZ:LMR,100\|5` | sparks: dark, then bursts that start at once and die away | brightness (100) | 3 |
| `#SMU:LMR,100\|3` | surge: a stutter that grows, a moment of dark, one full flash, then out | brightness (100) | 3 |
| `#SMD:LMR,100\|6` | dying lamp: a flicker that gets weaker until it is out | brightness (100) | 6 |
| `#SMC:LMR,4,100\|5` | chase: one light at a time, left, middle, right | lights a second 1 to 20 (4), brightness (100) | 3 |

- Surge and dying lamp were added at the user's word on 2027-01-01, after the rest was built.
- Brightness is 1 to 100. Steps look even to the eye, so 50 looks about half as bright and takes about a quarter of the power.
  100 is the same full light as now.
- Glow: the fades are part of the time. If both don't fit, they are shortened in proportion. 0 is no fade.
- Flicker and sparks are random, and every light goes by itself.
- Chase needs two or three lights. Fewer: the line is refused.
- Seconds 0 turns the named lights off, as now. `#SMX` ends everything.
- All present lines keep their meaning. `#SMQ` and `#SMI` answer in the same form, because Signal Booster and the user's
  Preflight button use them.

**Seizure warning:** flicker, sparks, surge, dying lamp, random strobe and a strobe above 3 a second can set off seizures in sensitive people. A
chase makes each light flash at its speed divided by the number of lights. The docs say so at each effect.

## How it is built

- The light code moves out of `cell` into its own `light.{h,cpp}`. For a time it gives each light a level from 0 to 1000, so
  that slow fades don't step. Still plain C++: no floats, no Arduino. The square of the level becomes the duty.
- `Pins` carries three levels in place of on and off. `outputs` makes them 500 Hz pulses, the fastest the drivers' data sheet
  allows, with the chip's own pulse hardware.
- A later show starts effects with the same `Command` that a line is read into.

## Kept safe

- An open dim pin is full light. The pulse hardware is attached once, in `outputs::begin()`, while the lights' relay is open. No
  pin is ever let go while the relay is closed.
- A pulse that has begun runs to its end, up to 2 ms. The wait before the relay opens grows from 5 to 8 ms, so that the lights
  are still dark for at least 5 ms.
- All-off before an update or a restart must not rely on the pulse hardware: it puts the dim pins back on a plain LOW.
- Timers, relay order, BOOT, mesh and updates stay as they are.

## Tests

- On the Mac, written first: every new line and its wrong forms; each effect's levels over time, its end and its limits; the
  clock starting over; mixed effects; every present line gives the same as before; relay order and all-off with pulses running.
- On the droid, each on the user's word, no smoke needed: relays and lights while the board starts and restarts; each light by
  itself; each effect; the lowest brightness that looks even; whether a camera shows bands.
- The lowest usable brightness is not known. The data sheet doesn't say how the driver behaves on very short pulses. The smallest
  duty is set after that test.

## Afterwards

- `docs/COMMANDS.md`, the README and the USB `help` get the new lines, and the catalog entry too, before it is published.
- The Signal Booster session hears of the new lines before they go on the droid.
- This becomes part of v1.0.0, which is not released yet. Flashing, pushing, merging and releasing each need the user's OK.
