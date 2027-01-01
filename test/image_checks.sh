#!/bin/sh
# Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
# What a successful build can't show. After test/host/esp32_build_checks.sh in DroidNet-FlthyHPs (same author).
#   test/image_checks.sh [env ...]       after `pio run`; without a name: smokecell-qtpys3
set -eu
cd "$(dirname "$0")/.."
NM=$(ls "$HOME"/.platformio/packages/toolchain-xtensa-esp*/bin/*-nm 2>/dev/null | head -1)
[ -n "$NM" ] || { echo "FAIL: no nm of the ESP32 toolchain"; exit 1; }
[ $# -gt 0 ] || set -- smokecell-qtpys3
fail=0
for env in "$@"; do
  dir=.pio/build/$env
  [ -f "$dir/src/main.cpp.o" ] && [ -f "$dir/firmware.bin" ] || { echo "FAIL: build $env first"; exit 1; }
  # In the object file: the linker is content with the core's own weak one, which would keep every new version at once.
  "$NM" --defined-only "$dir/src/main.cpp.o" | grep -q ' T verifyRollbackLater$' || { echo "FAIL $env: verifyRollbackLater() is missing, a bad update would never go back"; fail=1; }
  # The board refuses an update without it.
  grep -qa 'DROIDNET-IMAGE:SmokeCell:qtpys3' "$dir/firmware.bin" || { echo "FAIL $env: the image marker is missing (src/ota/ota_core.h)"; fail=1; }
  case "$env" in *-public)
    { grep -qa 'SMOKECELL-SETTINGS:none' "$dir/firmware.bin" && ! grep -qaE 'SMOKECELL-SETTINGS:built-in|/(Users|home)/' "$dir/firmware.bin"; } || { echo "FAIL $env: mesh settings or a home folder in it"; fail=1; } ;;
  esac
done
[ $fail = 0 ] && echo "image checks OK"
exit $fail
