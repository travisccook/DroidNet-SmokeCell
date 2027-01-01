# Tests at the droid

**Begun on 2026-12-30.** A row without a result has not been done. Smoke only with a filled tank. Have a way to cut the cell's power within reach.
With this firmware BOOT makes smoke: don't press it with a dry tank, and see the README before using it for an upload.

| # | Test | Good when | Result, date |
|---|---|---|---|
| 1 | Dim wires still off the QT Py: measure a free dim pin of each driver | under 3.3 V. **3.3 V or more: stop, don't connect it** | |
| 2 | `?WDP,LIST` on a WCB: is number 18 free? | nothing has 18 | Free. Taken: 1 to 6, 15, 16 (list of WCB 2). 2026-12-30 |
| 3 | Flash over USB, then `state` | everything off at start; version and `start=` are right; mesh is heard | 1.0.0-f7ae19a: all off, hears the mesh, and answers a WCB in 28 ms. `start=other` after the upload, `power-on` later. 2026-12-30 |
| 3b | While flashing: watch the relays | none closes. The pins are open for some seconds then. **If one does, cut the power and tell the next session** | |
| 4a | Fans: `#SMF5` | they run 5 s. There is no result from the bench program | |
| 4b | Smoke: `#SMS2`, then hold BOOT | stops by itself; stops when BOOT is let go | |
| 4c | `#SML:L\|1`, `#SML:M\|1`, `#SML:R\|1` | the right light each time, no flash when the relay clicks | |
| 4d | `#SMT`, then `#SMT:LMR,R\|5` | flashes look right | |
| 5 | `;wSmokeCell,#SMS5`, then switch the WCBs off at once | smoke stops by itself after 5 s | |
| 6a | Smoke, fans and lights on, then `;wSmokeCell,#SMX` | all off at once | |
| 6b | The same, then the QT Py's reset button | all off, and off after the start | |
| 6c | `#SMF60`, then start a USB upload | the fans stop as the upload starts, not after it | |
| 7a | Heat sinks after `#SML\|30` | write down the temperature | |
| 7b | Heat sinks after `#SMT\|300` | write down the temperature | |
| 8a | One update over the mesh, started while fans and lights are on | they go off as it starts; the new version stays; `start=restart`, not `hung` | |
| 8b | One update with `smokecell-qtpys3-rollbacktest` | after about 30 s the old version is back | |

| 9a | After flashing the light effects: `#SML`, then the RESET button (not BOOT) while it is lit | no flash at the start, none at the restart | |
| 9b | `#SML:L,100\|2`, then 50, 25, 10, 5, 2, 1. The same with M and R | each looks dimmer and even. **Write down the lowest that looks good** | |
| 9c | `#SMG\|6`, `#SMP\|9`, `#SMC\|5` | fades are smooth, no step or flash at the ends; the chase goes left, middle, right | |
| 9d | `#SMK\|6`, `#SMZ\|6`, `#SMU\|4`, `#SMD\|8` | a failing lamp; sparks; a build-up to one flash; a lamp that dies | |
| 9e | `#SML:LMR,30\|5`, filmed with a phone | bands or none: write it down | |
| 9g | `#SML\|60`, start a USB upload while they are lit, then `#SML:L,10\|3` | dark through the upload; then only the left light, dim. After a crash the chip may remember the old brightness, and this comes closest to testing that | |
| 9f | `#SMG:M,40\|8`, then at once `#SMZ:LR\|6` | the middle glows while the others spark | |

The bench program allowed 30 s steady, or flashing a third of the time for
5 minutes. This firmware has no limit, so 7a and 7b don't go past those until the temperatures are known.

## 2026-12-30, version 1.0.0-f7ae19a, one light connected

Two runs over the mesh by name, `;wSmokeCell,...`:

1. Fans and smoke 3 s, then `#SML|1`.
2. Fans and smoke 5 s, `#SML|2` during the last 2 s. `#SMQ` in the middle showed smoke, fans and all three light outputs on together.

- The cell: everything off by itself both times, no restart and no voltage dip.
- The user on the light: "Hella bright. Great lights."
- Not noted: which light it was, whether fans and smoke were seen to run and stop, a flash when the relay clicks, the voltage on the
  dim pins, any temperature.

## Later on 2026-12-30, same version

Reported by the Signal Booster session, which sent the commands for the user:

- `#SMT|3` with one light connected: the cell showed it on, then all off.
- After a refill, no smoke: the pump ran and the pen stayed cold. The user found the pen's tank screwed on too tightly; backing it
  off a little helped.
- All three lights connected. Smoke, fans and `#SMT:LMR,R|3` together, 3 s, three times: no restart, no voltage dip.
- Smoke alone: 5 s; and 5 s on, 5 s off, 5 s on, twice.
- The user's Preflight button "9 Full smoke test" ran once: it opens the dome's four pies, sends smoke, fans and random strobe for
  3 s, and closes the pies. The cell showed all on during it and all off afterwards.
- Not noted: how the strobe looked, left, middle and right one at a time, any temperature, the voltage on the dim pins.
