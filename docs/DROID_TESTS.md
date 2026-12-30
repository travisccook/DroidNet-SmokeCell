# Tests at the droid

**None of these has been done.** Smoke only with a filled tank. Have a way to cut the cell's power within reach.
With this firmware BOOT makes smoke: don't press it with a dry tank, and see the README before using it for an upload.

| # | Test | Good when | Result, date |
|---|---|---|---|
| 1 | Dim wires still off the QT Py: measure a free dim pin of each driver | under 3.3 V. **3.3 V or more: stop, don't connect it** | |
| 2 | `?WDP,LIST` on a WCB: is number 18 free? | nothing has 18 | |
| 3 | Flash over USB, then `state` | everything off at start; version and `start=` are right; mesh is heard | |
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

Brightness (4c, 7a): bright enough in daylight? The bench program allowed 30 s steady, or flashing a third of the time for
5 minutes. This firmware has no limit, so 7a and 7b don't go past those until the temperatures are known.
