#!/usr/bin/env python3
"""Package the ESP32 (QT Py ESP32-S3 #5700) build for a mesh OTA update through the SignalBooster.

After tools/release_esp32.py in DroidNet-FlthyHPs (same author).

Run after `pio run -e smokecell-qtpys3` (or `--env smokecell-qtpys3-rollbacktest` for the bench rollback
image). Writes release/esp32/<image>.bin and release/esp32/manifest.json (size, SHA-256, chip family, version) for the Booster's
"Update a mesh node" feature to check before it sends anything.

A build with include/mesh_config.h has that droid's mesh password inside. release/esp32/ is gitignored: never commit or
share it.

--public packs `pio run -e smokecell-qtpys3-public` in place of that: the files for everybody, without any settings, into
release/candidate/. Once a board has run exactly these, --publish copies them to release/ and says so in the manifest.
    smokecell.bin           the whole flash up to the end of the program, for address 0x0. Erases stored settings
    smokecell-update.bin    the program alone, for an update over the mesh. Keeps them
Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
"""
import argparse
import hashlib
import json
import os
import re
import subprocess
import sys

DEFAULT_ENV = "smokecell-qtpys3"
PUBLIC_ENV = "smokecell-qtpys3-public"
OTA_ENVS = ("smokecell-qtpys3", "smokecell-qtpys3-rollbacktest")
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


FW_FIELD_MAX = 27   # WCB_Client's WDP fw field: char fw[28]


def read_fw_base(version_text):
    m = re.search(r'#define\s+SM_FW_BASE\s+"([^"]+)"', version_text)
    if not m:
        raise ValueError("SM_FW_BASE not found in src/version.h")
    return m.group(1)


def full_version(base, commit):
    """What the board announces: SM_FW_BASE "-" SM_COMMIT (src/version.h)."""
    version = f"{base}-{commit}"
    if len(version) > FW_FIELD_MAX:
        raise ValueError(f"version {version} is {len(version)} characters; the mesh keeps "
                         f"{FW_FIELD_MAX}. Shorten SM_FW_BASE.")
    return version


IMAGE_MARKER = "DROIDNET-IMAGE:SmokeCell:qtpys3"   # IMAGE_MARKER in src/ota/ota_core.h


def check_marker_in_image(image):
    """The board refuses an image without its marker at END; refuse it here, before sending."""
    if IMAGE_MARKER.encode() not in image:
        raise ValueError(f"the image does not contain {IMAGE_MARKER}: it is not a SmokeCell "
                         "build. Rebuild it, then run this again.")


def check_version_in_image(image, version):
    """The image must carry the version the manifest will claim (it announces it on the mesh)."""
    if version.encode() not in image or (version + "-dirty").encode() in image:
        raise ValueError(f"the image does not contain version {version}: it is a stale build. "
                         "Rebuild it, then run this again.")


SETTINGS_NONE = b"SMOKECELL-SETTINGS:none"           # BUILT_IN in src/mesh/mesh.h
SETTINGS_BUILT_IN = b"SMOKECELL-SETTINGS:built-in"
HOME = re.compile(rb"/(?:Users|home)/[A-Za-z0-9._-]+|[A-Za-z]:[\\/]+Users[\\/]")


def check_public(image, home):
    """Nothing private in a file for everybody."""
    if SETTINGS_NONE not in image or SETTINGS_BUILT_IN in image:
        raise ValueError(f"the image may hold mesh settings. Build it with `pio run -e {PUBLIC_ENV}`.")
    if HOME.search(image) or home.encode() in image:
        raise ValueError("the image holds the path of a home folder (-fmacro-prefix-map in platformio.ini).")


def check_clean(commit, newer):
    if commit.endswith("-dirty") or newer:
        raise ValueError("a public image is made from a commit: commit everything, build again, then run this again.")


def full_image(bootloader, partitions, boot_app0, app):
    """One file for address 0x0. The layout is min_spiffs.csv's. Gaps are 0xFF, erased flash, also where settings are stored
    (0x9000 to 0xe000). PlatformIO's firmware.factory.bin also puts Adafruit's UF2 loader into the second program slot:
    three times the size, and the first update overwrites it."""
    out = bytearray()
    for start, end, part in ((0, 0x8000, bootloader), (0x8000, 0x9000, partitions), (0xe000, 0x10000, boot_app0), (0x10000, 0x1f0000, app)):
        if len(part) > end - start:
            raise ValueError(f"the part for 0x{start:x} is too long")
        out += b"\xff" * (start - len(out)) + part
    return bytes(out)


def newer_sources(bin_mtime, source_mtimes):
    """Source files changed after the image was built."""
    return sorted(p for p, m in source_mtimes.items() if m > bin_mtime)


def _source_mtimes():
    out = {}
    for top in ("src", "include", "lib"):
        for dirpath, _, files in os.walk(os.path.join(ROOT, top)):
            for fn in files:
                p = os.path.join(dirpath, fn)
                out[os.path.relpath(p, ROOT)] = os.path.getmtime(p)
    out["platformio.ini"] = os.path.getmtime(os.path.join(ROOT, "platformio.ini"))
    return out


def build_bin_path(env):
    if env not in OTA_ENVS + (PUBLIC_ENV,):
        raise ValueError(f"{env} is not an OTA env (one of: {', '.join(OTA_ENVS)})")
    return os.path.join(ROOT, ".pio", "build", env, "firmware.bin")


def bin_name(env):
    if env == PUBLIC_ENV:
        return "smokecell-update.bin"
    return "smokecell-qtpys3" + env[len(DEFAULT_ENV):].lower() + ".bin"


def build_manifest(bin_bytes, version, commit, env=DEFAULT_ENV, full=None):
    if not bin_bytes:
        raise ValueError("firmware image is empty")
    if env not in (DEFAULT_ENV, PUBLIC_ENV):
        version += env[len(DEFAULT_ENV):].lower()      # e.g. 1.0.0-abc1234-rollbacktest: never mistaken for a release
    manifest = {
        "node": "SmokeCell",
        "version": version,
        "built_from_commit": commit,
        "env": env,
        "board": "adafruit_qtpy_esp32s3_n4r2",
        "chip_family": 1,
        "image_marker": IMAGE_MARKER,
        "tested_on_hardware": False,
        "ota_requires": "a WCB switched on and in range (the new image must hear the mesh within "
                        "30 s of booting and be heard by it after 2 minutes, or it rolls back)"
                        + (", and mesh settings stored on the board (`state` over USB says so)" if env == PUBLIC_ENV else ""),
        "ota": {
            "method": "wcb-relay",
            "packet_types": {"begin": 20, "data": 21, "ack": 22, "end": 23, "abort": 24},
            "data_payload": 192,
        },
        # How the updater checks the result: past the 2-minute trial, so an image that went back can't pass.
        "confirm": {"ask": ";w{target},#SMI", "expect": "ver={version} ", "after_s": 135, "tries": 4, "every_s": 10},
        "files": {
            "ota": {
                "file": bin_name(env),
                "size": len(bin_bytes),
                "sha256": hashlib.sha256(bin_bytes).hexdigest(),
            }
        },
    }
    if full:
        manifest["files"]["full"] = {"file": "smokecell.bin", "size": len(full), "flash_at": "0x0",
                                     "sha256": hashlib.sha256(full).hexdigest()}
    return manifest


def _git(*args):
    return subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True,
                          check=True).stdout.strip()


def _read(path):
    with open(path, "rb") as f:
        return f.read()


def full_parts(app_path):
    """Bootloader, partition table, and the note that says "start the first program"."""
    build = os.path.dirname(app_path)
    core = os.environ.get("PLATFORMIO_CORE_DIR") or os.path.join(os.path.expanduser("~"), ".platformio")
    return (os.path.join(build, "bootloader.bin"), os.path.join(build, "partitions.bin"),
            os.path.join(core, "packages", "framework-arduinoespressif32", "tools", "partitions", "boot_app0.bin"))


def publish(candidate, release):
    with open(os.path.join(candidate, "manifest.json")) as f:
        manifest = json.load(f)
    files = {}
    for entry in manifest["files"].values():
        data = files[entry["file"]] = _read(os.path.join(candidate, entry["file"]))
        if hashlib.sha256(data).hexdigest() != entry["sha256"]:
            raise ValueError(f"{entry['file']} is not the file the manifest describes")
        check_public(data, os.path.expanduser("~"))
    manifest["tested_on_hardware"] = True
    files["manifest.json"] = (json.dumps(manifest, indent=2) + "\n").encode()
    os.makedirs(release, exist_ok=True)
    for name, data in files.items():
        with open(os.path.join(release, name), "wb") as f:
            f.write(data)
        print(os.path.join(release, name))


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--env", default=DEFAULT_ENV, choices=OTA_ENVS,
                    help="PlatformIO env whose image to package (default %(default)s)")
    ap.add_argument("--public", action="store_true", help="the files for everybody, without mesh settings")
    ap.add_argument("--publish", action="store_true", help="a board has run the files in release/candidate/: copy them to release/")
    args = ap.parse_args()
    if args.publish:
        try:
            publish(os.path.join(ROOT, "release", "candidate"), os.path.join(ROOT, "release"))
        except (OSError, ValueError) as e:
            sys.exit(str(e))
        return
    env = PUBLIC_ENV if args.public else args.env
    src = build_bin_path(env)
    if not os.path.isfile(src):
        sys.exit(f"no build at {src}: run `pio run -e {env}` first")
    with open(src, "rb") as f:
        image = f.read()
    with open(os.path.join(ROOT, "src", "version.h")) as f:
        base = read_fw_base(f.read())
    commit = _git("rev-parse", "--short=7", "HEAD")   # as scripts/version.py stamps the build
    if _git("status", "--porcelain"):
        commit += "-dirty"
    try:
        version = full_version(base, commit)
        check_version_in_image(image, version)
        check_marker_in_image(image)
    except ValueError as e:
        sys.exit(str(e))
    newer = newer_sources(os.path.getmtime(src), _source_mtimes())
    full = None
    if args.public:
        try:
            check_clean(commit, newer)
            check_public(image, os.path.expanduser("~"))
            full = full_image(*(_read(p) for p in full_parts(src)), image)
            check_public(full, os.path.expanduser("~"))
        except ValueError as e:
            sys.exit(str(e))
    elif newer:
        print(f"WARNING: {len(newer)} source file(s) changed after this image was built "
              f"(e.g. {newer[0]}). Rebuild with `pio run -e {env}` unless that is intended.")
    out = os.path.join(ROOT, "release", "candidate" if args.public else "esp32")
    os.makedirs(out, exist_ok=True)
    files = {bin_name(env): image,
             "manifest.json": (json.dumps(build_manifest(image, version, commit, env, full), indent=2) + "\n").encode()}
    if full:
        files["smokecell.bin"] = full
    for name, data in files.items():
        with open(os.path.join(out, name), "wb") as f:
            f.write(data)
        print(os.path.join(out, name))
    if SETTINGS_BUILT_IN in image:
        print("WARNING: the .bin holds this droid's mesh password. Never commit or share it.")


if __name__ == "__main__":
    main()
