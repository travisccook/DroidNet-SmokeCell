# Ready-made .bin: plan

**Spec:** `docs/superpowers/specs/2027-01-01-ready-made-bin-design.md`. Done in one session, test first, then one fresh review.

1. **`lib/SmokeCell/src/settings.{h,cpp}`, `test/test_settings.cpp`.** `Settings` (oct2, oct3, quantity, id 18, channel 1, password,
   octets typed in or not), `parseMesh(line, MeshLine&, why)`, `apply`, `missing`, `formatMesh` (never the password),
   `pack`/`unpack` (version byte, fields only ever added at the end, every value checked), `choose(stored, builtIn)`.
2. **`src/mesh/settings_store.h`:** one blob, `cfg`, in the NVS space `smokemesh`. The channel the mesh moved to keeps its own two
   keys there, as before; `mesh ch` removes them.
3. **`src/mesh/mesh.h`, `mesh_ota.h`, `main.cpp`:** the mesh client and the update session are made in `begin()` from the settings.
   Without them there is none, and everything else works. `mesh` lines only from USB. A USB line is repeated in an error only
   when it starts with `#SM`.
4. **`platformio.ini`:** target `smokecell-qtpys3-public` never looks at `mesh_config.h`; no home folder's name in any image.
5. **`tools/release_esp32.py --public`:** both files and the manifest into `release/candidate/`; refuses built-in settings and home paths.
6. Docs, CI, all builds, review.

**Review focus:** the password in any output; a cell without settings (null mesh client); a bad or older blob; a new image on trial
without settings; `mesh restart` while smoke runs or an update is under way.
