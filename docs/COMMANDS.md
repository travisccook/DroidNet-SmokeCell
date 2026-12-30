# Commands

A line comes from the mesh, `;wSmokeCell,#SMS5`, or from USB at 115200, `#SMS5`. Capital or small letters and spaces make no
difference. Times are whole seconds.

| Line | What it does |
|---|---|
| `#SMS` `#SMS5` | smoke for 3 s, or for 5 s. `#SMS0` stops it |
| `#SMF` `#SMF40` | fans for 5 s, or for 40 s. `#SMF0` stops them |
| `#SML` `#SML:LR\|10` | lights on: all three for 3 s, or left and right for 10 s |
| `#SMT` `#SMT:LMR,8\|10` | strobe: all three, 3 flashes a second, for 1 s; or 8 a second for 10 s |
| `#SMT:M,R\|10` | the middle light flashes at random for 10 s |
| `#SMX` | everything off now |
| `#SMI` | answers with version, board and update slot |
| `#SMQ` | answers with what is on, the seconds left, and why the board last started |

The full forms are `#SML[:lights][|seconds]` and `#SMT[:lights[,speed]][|seconds]`.

- **Lights:** `L`, `M`, `R`, each at most once, in any order. `#SMT:R` is the right light at the usual speed.
- **Speed:** 1 to 20 flashes a second, or `R` for random.

**Flashing above 3 a second, and random, can trigger seizures in sensitive people.** These lights are very bright.

## How they work together

- Smoke, fans and lights each have their own timer on the cell. A lost "stop" or a lost mesh can't keep them on past their time.
- A command sent again starts its timer from new. It doesn't add time.
- Each light follows the newest command that names it. The others carry on. Seconds 0 turns the named lights off.
- Lights in one strobe command flash together, lit a third of the time. To flash them separately, send one command per light.
  With `R` every light flashes by itself: lit 30 to 120 ms, dark 40 to 400 ms.
- Light starts 50 ms after its command when the lights had no power yet. That is the pause for their relay.
- There is no maximum time and no rest time. `#SMS500` is 500 seconds of smoke.
- A line that isn't understood does nothing. On USB it prints why.
- `#SMX` also ends smoke from the BOOT button, until the button is pressed again.
- `#SMX` can be overtaken. If the mesh lost an earlier "start" and sends it again, it can arrive after the `#SMX`, up to about
  two seconds later. It then runs for its own time. Send `#SMX` once more if something comes back on.
- During an update everything is off, and commands and the button do nothing.

## A show from a WCB

A WCB's stored command can hold several lines. `^` separates them and `;t5000` waits 5 seconds. Fans first, 5 seconds later
smoke and flashing:

    ;wSmokeCell,#SMF40^;t5000^;wSmokeCell,#SMS6^;wSmokeCell,#SMT:LMR,R|8

## Answers

Only `#SMI` and `#SMQ` answer, and only to the WCB that asked. It prints the text on its USB port.

    #SM:INFO ver=1.0.0-abc1234 board=qtpys3 slot=app0
    #SM:STATE smoke=3 fans=0 left=0 middle=2 right=0 start=power-on up=125

`smoke` to `right` are the seconds left; `smoke=held` means the button. `up` is the seconds since the start. `start` is one of:

| Word | The board last started because |
|---|---|
| `power-on` | it got power |
| `brownout` | its voltage dipped too low |
| `crash` | the program failed |
| `hung` | the program stood still for 5 seconds |
| `restart` | it restarted itself: after an update, or to repair its radio |
| `other` | something else |

The reset button most likely shows as `power-on`.

## Only on USB

`state` prints both answers, the mesh and the memory. `help` prints the commands. Neither shows the mesh settings.
