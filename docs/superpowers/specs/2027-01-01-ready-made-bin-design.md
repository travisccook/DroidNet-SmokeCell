# A ready-made .bin, set up over USB: design

**Status: approved by the user 2027-01-01**, with the two added checks marked below.

## Why

The mesh settings are compiled in, so every builder needs PlatformIO and a settings file, and no `.bin` can be shared: it would
hold the builder's mesh password. The user wants a `.bin` in the repo that anyone can flash and then set up over USB.

## Goals

- One public `.bin` for everybody, with no mesh settings in it.
- The settings are typed in once over USB. They stay on the board through restarts and updates.
- The user's own cell can move to the public version over the mesh, without a cable.

**Not in this:** a settings web page, settings over the mesh, other boards than the QT Py 5700.
**Would be a failure:** a password in a public file, on a screen or on the mesh; an update that loses the settings.

## Approaches

1. **Settings stored on the board, typed in over USB with the HoloLifter's and HoloFan's `mesh` commands. Asked for by the user.**
2. A Wi-Fi setup page on the board. Friendlier, but much more code, and the radio is busy with the mesh.
3. A tool that writes the settings into the `.bin` before flashing. Needs a script on every builder's computer.

## For a builder

1. Flash the `.bin` with Espressif's flasher in Chrome or Edge, https://espressif.github.io/esptool-js/, at address 0x0.
2. Open a serial terminal at 115200 and type the values from any WCB's `?BACKUP`:

       mesh oct D3 3B
       mesh pw <password>
       mesh q 8
       mesh restart

| Command, only over USB | What it does |
|---|---|
| `mesh` | shows the settings. The password shows only as set or not set |
| `mesh pw <password>` | 1 to 39 characters, not `^` `,` `;`. Capital and small letters count |
| `mesh oct <hh> <hh>` | the two address bytes, from `?MAC,2` and `?MAC,3` |
| `mesh q <1-20>` | how many WCBs there are, from `?WCBQ` |
| `mesh id <1-19>` | the cell's number. 18 if none is given |
| `mesh ch <1-11>` | the mesh's channel. 1 if none is given; the cell follows later moves by itself |
| `mesh off` | forgets the password: the cell stays off the mesh |
| `mesh restart` | restarts, with everything off first, to use new settings |

Without settings the cell works over USB and with BOOT, and its own light is yellow.

## How it is built

- A small settings part in `lib/SmokeCell`, plain C++ with tests: reading the commands, checking the values. Storing them is a
  thin layer in `src/mesh/`, in the same storage that holds the channel today.
- The mesh library and the update code get their settings at the start from storage, in place of from `mesh_config.h`.
- `mesh_config.h` becomes optional. A build that has one copies it into storage once, if nothing is stored. Stored settings win.
- The public build is its own build target that never looks at `mesh_config.h`.

## The files

- `release/smokecell.bin`: everything for an empty board, for address 0x0. Flashing it again over USB erases the settings.
- `release/smokecell-update.bin` and `release/manifest.json`: for updates over the mesh. These keep the settings.
- In the repo, like the lifter and the fan. Until a board has run them they stay in `release/candidate/`, which git ignores. The release tool refuses a file that was built with settings, or that has a home
  folder's name in it.

## The user's cell

It has compiled-in settings and nothing stored. Its next update over the mesh is a private build: it joins as before and stores
the settings. From then on it can take the public updates. If a public update came first, it would hear no mesh and the old
version would come back by itself after 30 s.

## Kept safe

- `mesh` lines are only read from USB, never from the mesh.
- The password is never printed, also not in the message about a mistyped line.
- It is stored unencrypted on the chip: whoever holds the board can read it out, as with a WCB.
- Smoke, fans, lights, timers and BOOT don't change.

## Tests

- On the Mac, written first: every `mesh` line and its wrong forms, stored settings damaged or missing, no password in any output.
- Added with the approval: the settings are still there after a real update over the mesh, and newer versions read settings that
  older ones stored (a test holds the stored bytes of version 1).
- On the board: an empty QT Py with the public file, set up by hand as the README says; then the user's cell over the mesh.
- The public `.bin` goes into the repo only after it has run on a real board.
