# Commands

A line comes from the mesh, `;wSmokeCell,#SMS5`, or from USB at 115200, `#SMS5`. Capital or small letters and spaces make no
difference. Times are whole seconds.

| Line | What it does |
|---|---|
| `#SMS` `#SMS5` | smoke for 3 s, or for 5 s. `#SMS0` stops it |
| `#SMF` `#SMF40` | fans for 5 s, or for 40 s. `#SMF0` stops them |
| `#SMX` | everything off now |
| `#SMI` | answers with version, board and update slot |
| `#SMQ` | answers with what is on, the seconds left, and why the board last started |

### Lights

Every light line has the same form: `#SM<letter>[:lights[,values]][|seconds]`. By itself, like `#SMG`, it takes all three lights
and the values in brackets. Values can be left out from the right.

| Line | Effect | Values, in this order | Seconds |
|---|---|---|---|
| `#SML:LR,40\|10` | steady light | brightness (100) | (3) |
| `#SMT:LMR,8,40\|10` | strobe | flashes a second, 1 to 20, or `R` for random (3); brightness (100) | (1) |
| `#SMG:LMR,100,2,3\|10` | glow: fades up, holds, fades out | brightness (100); seconds up (1); seconds down (1) | (5) |
| `#SMP:M,60,3\|12` | pulse: slow breathing, down to a tenth of the brightness | brightness (100); seconds a breath, 1 to 20 (3) | (6) |
| `#SMK:LMR,80\|10` | flicker: a failing lamp, mostly lit, with uneven dips and short blackouts | brightness (100) | (5) |
| `#SMZ:LMR,100\|5` | sparks: dark, then sudden bursts that die away | brightness (100) | (3) |
| `#SMU:LMR,100\|3` | surge: a stutter that grows, a moment of dark, one full flash, then out | brightness (100) | (3) |
| `#SMD:LMR,100\|6` | dying lamp: a flicker that gets weaker, with longer blackouts, until it is out | brightness (100) | (6) |
| `#SMC:LMR,4,100\|5` | chase: one light at a time, left, middle, right | lights a second, 1 to 20 (4); brightness (100) | (3) |

- **Lights:** `L`, `M`, `R`, each at most once, in any order. `#SMT:R` is the right light at the usual speed. A chase needs two or
  three.
- **Brightness:** 1 to 100, in steps that look even. 50 looks about half as bright as 100 and takes about a quarter of the power.
  The lowest few may look the same.
- **Glow:** the fades are part of the time. If they don't fit, both get shorter. 0 is no fade: `#SMG:M,100,0,5|5` starts bright and
  dies away.

**These can trigger seizures in sensitive people:** flicker, sparks, surge, dying lamp, random strobe and a strobe above 3 a
second. In a chase each
light flashes at the speed divided by the number of lights. These lights are very bright.

## How they work together

- Smoke, fans and lights each have their own timer on the cell. A lost "stop" or a lost mesh can't keep them on past their time.
- A command sent again starts its timer from new. It doesn't add time.
- Each light follows the newest command that names it. The others carry on. Seconds 0 turns the named lights off.
- Effects can be mixed, one per light: `#SMG:M,40|10` and then `#SMZ:LR|10` is a glowing middle with sparks on both sides.
- A chase on fewer lights leaves the others as they were: after `#SMC:LMR`, a `#SMC:LM` lets the right light finish the old chase.
  Turn it off first with `#SML:R|0`.
- Lights in one strobe command flash together, lit a third of the time. To flash them separately, send one command per light.
  With `R` every light flashes by itself: lit 30 to 120 ms, dark 40 to 400 ms. In flicker, sparks, surge and dying lamp
  every light goes by itself too. Only the flash at the end of a surge comes from all its lights at once, in its last 0.3 s.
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

`state` prints both answers, the mesh and the memory. `help` prints the commands.

The mesh settings. They are stored at once and used from the next start:

| Line | What it does |
|---|---|
| `mesh` | shows the settings. The password shows only as set or not set |
| `mesh oct D3 3B` | the two address bytes, from a WCB's `?MAC,2` and `?MAC,3` |
| `mesh pw <password>` | the password, from `?EPASS`: 1 to 39 characters, no `^` `,` `;`. Everything after the one space counts |
| `mesh q 8` | how many WCBs there are, from `?WCBQ`, 1 to 20 |
| `mesh id 18` | the cell's number on the mesh, 1 to 19. 18 if none is given |
| `mesh ch 1` | the mesh's channel, 1 to 11. 1 if none is given. When the mesh moves, the cell follows and remembers it |
| `mesh off` | the cell stays off the mesh until it gets a password again. Traces of the old one stay in the chip until `smokecell.bin` is flashed again |
| `mesh restart` | everything off, then a restart with the new settings. Not during an update, nor in the 2 minutes a new version is on trial |

An update restarts the cell too, and so uses what was typed before it. Make sure it is right: a cell with a wrong password is off the
mesh until you correct it over USB.

The cell joins once it has `oct`, `pw` and `q`. Without them it works over USB and with the button. These lines do nothing when they
come from the mesh. A line that isn't understood is never repeated, because the password may be in it.
