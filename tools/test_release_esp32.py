"""Tests for tools/release_esp32.py (python3 -B -m unittest discover -s tools). After the same file in DroidNet-SmokeCell."""
import hashlib
import json
import os
import re
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import release_esp32  # noqa: E402


class ReleaseManifestTest(unittest.TestCase):
    def test_manifest_size_and_sha(self):
        m = release_esp32.build_manifest(b"abc", "1.0.0", "abc1234")
        ota = m["files"]["ota"]
        self.assertEqual(ota["size"], 3)
        self.assertEqual(ota["sha256"], hashlib.sha256(b"abc").hexdigest())
        self.assertEqual(ota["file"], "smokecell-qtpys3.bin")

    def test_manifest_fixed_fields(self):
        m = release_esp32.build_manifest(b"x", "1.0.0", "abc1234")
        self.assertEqual(m["node"], "SmokeCell")
        self.assertEqual(m["version"], "1.0.0")
        self.assertEqual(m["built_from_commit"], "abc1234")
        self.assertEqual(m["board"], "adafruit_qtpy_esp32s3_n4r2")
        self.assertEqual(m["chip_family"], 1)
        self.assertEqual(m["ota"]["method"], "wcb-relay")
        self.assertEqual(m["ota"]["packet_types"],
                         {"begin": 20, "data": 21, "ack": 22, "end": 23, "abort": 24})
        self.assertEqual(m["ota"]["data_payload"], 192)
        self.assertIs(m["tested_on_hardware"], False)
        self.assertIn("30 s", m["ota_requires"])

    def test_read_fw_base(self):
        self.assertEqual(
            release_esp32.read_fw_base('#define SM_FW_BASE "1.0.0"\n'), "1.0.0")
        with self.assertRaises(ValueError):
            release_esp32.read_fw_base("// nothing here\n")

    def test_full_version_carries_the_commit(self):
        # The board announces SM_FW_BASE "-" SM_COMMIT (scripts/version.py), so two builds
        # never share a version and a version check after an update means something.
        self.assertEqual(release_esp32.full_version("1.0.0", "c1d025e"), "1.0.0-c1d025e")
        self.assertEqual(release_esp32.full_version("1.0.0", "c1d025e-dirty"),
                         "1.0.0-c1d025e-dirty")

    def test_full_version_fits_the_wdp_fw_field(self):
        with self.assertRaises(ValueError):                 # WCB_Client keeps 27 characters
            release_esp32.full_version("1.0.0-long-base", "c1d025e-dirty")

    def test_source_defines_the_version_from_the_stamp(self):
        with open(os.path.join(release_esp32.ROOT, "src", "version.h")) as f:
            text = f.read()
        self.assertIn('#define SM_FW_VERSION SM_FW_BASE "-" SM_COMMIT', text)
        release_esp32.read_fw_base(text)

    def test_confirm_asks_after_the_trial(self):
        # The updater asks the board itself, and only once the board has kept the new version (2 minutes) or gone back.
        c = release_esp32.build_manifest(b"x", "1.0.0-abc1234", "abc1234")["confirm"]
        self.assertEqual(c, {"ask": ";w{target},#SMI", "expect": "ver={version} ", "after_s": 135, "tries": 4, "every_s": 10})
        expect = c["expect"].replace("{version}", re.escape("1.0.0-abc1234"))
        self.assertTrue(re.search(expect, "#SM:INFO ver=1.0.0-abc1234 board=qtpys3 slot=app1"))
        self.assertFalse(re.search(expect, "#SM:INFO ver=1.0.0-abc1234-dirty board=qtpys3 slot=app1"))

    def test_refuses_empty_bin(self):
        with self.assertRaises(ValueError):
            release_esp32.build_manifest(b"", "1.0.0", "abc1234")


    def test_env_in_manifest_and_rollbacktest_marked(self):
        m = release_esp32.build_manifest(b"x", "1.0.0", "abc1234")
        self.assertEqual(m["env"], "smokecell-qtpys3")
        r = release_esp32.build_manifest(b"x", "1.0.0", "abc1234",
                                         env="smokecell-qtpys3-rollbacktest")
        self.assertEqual(r["env"], "smokecell-qtpys3-rollbacktest")
        self.assertEqual(r["version"], "1.0.0-rollbacktest")
        self.assertEqual(r["files"]["ota"]["file"], "smokecell-qtpys3-rollbacktest.bin")

    def test_build_path_follows_env(self):
        self.assertTrue(release_esp32.build_bin_path("smokecell-qtpys3-rollbacktest").endswith(
            ".pio/build/smokecell-qtpys3-rollbacktest/firmware.bin"))
        with self.assertRaises(ValueError):
            release_esp32.build_bin_path("smokecell")


    def test_version_must_be_in_image(self):
        release_esp32.check_version_in_image(b"..SmokeCell\x001.0.0\x00..", "1.0.0")
        with self.assertRaises(ValueError):
            release_esp32.check_version_in_image(b"..0.9.0..", "1.0.0")

    def test_marker_in_manifest_matches_the_firmware(self):
        m = release_esp32.build_manifest(b"x", "1.0.0", "abc1234")
        self.assertEqual(m["image_marker"], "DROIDNET-IMAGE:SmokeCell:qtpys3")
        with open(os.path.join(release_esp32.ROOT, "src", "ota", "ota_core.h")) as f:
            self.assertIn('IMAGE_MARKER[] = "%s"' % m["image_marker"], f.read())

    def test_marker_must_be_in_image(self):
        release_esp32.check_marker_in_image(b"..DROIDNET-IMAGE:SmokeCell:qtpys3\x00..")
        with self.assertRaises(ValueError):
            release_esp32.check_marker_in_image(b"..DROIDNET-IMAGE:PSI:qtpys3..")

    def test_stale_build_detected(self):
        self.assertEqual(release_esp32.newer_sources(100.0, {"a.cpp": 90.0, "b.h": 99.9}), [])
        self.assertEqual(release_esp32.newer_sources(100.0, {"a.cpp": 90.0, "b.h": 101.0}), ["b.h"])


NONE, BUILT_IN = b"SMOKECELL-SETTINGS:none", b"SMOKECELL-SETTINGS:built-in"


class PublicReleaseTest(unittest.TestCase):
    def test_only_an_image_without_settings_is_public(self):
        release_esp32.check_public(b"x" + NONE + b"x", "/opt/me")
        for image in (b"x", b"x" + BUILT_IN, NONE + b"x" + BUILT_IN):
            with self.assertRaises(ValueError):
                release_esp32.check_public(image, "/opt/me")

    def test_no_home_folder_in_it(self):
        for path in (b"/Us" b"ers/other/x.cpp", b"/ho" b"me/pi/x.cpp", b"/opt/me/x.cpp", b"C:\\Us" b"ers\\me\\x.cpp"):
            with self.assertRaises(ValueError):
                release_esp32.check_public(NONE + path, "/opt/me")

    def test_full_image_layout(self):
        full = release_esp32.full_image(b"B" * 100, b"P" * 3072, b"O" * 8192, b"A" * 50)
        self.assertEqual(len(full), 0x10000 + 50)
        self.assertEqual(full[:100], b"B" * 100)
        self.assertEqual(full[0x8000:0x8000 + 3072], b"P" * 3072)
        self.assertEqual(full[0x9000:0xe000], b"\xff" * 0x5000)        # the settings: erased
        self.assertEqual(full[0xe000:0x10000], b"O" * 8192)
        self.assertEqual(full[0x10000:], b"A" * 50)

    def test_full_image_refuses_parts_that_overlap(self):
        with self.assertRaises(ValueError):
            release_esp32.full_image(b"B" * 0x8001, b"P", b"O", b"A")
        with self.assertRaises(ValueError):
            release_esp32.full_image(b"B", b"P" * 0x1001, b"O", b"A")
        with self.assertRaises(ValueError):
            release_esp32.full_image(b"B", b"P", b"O" * 0x2001, b"A")

    def test_public_manifest(self):
        m = release_esp32.build_manifest(b"abc", "1.0.0-abc1234", "abc1234", release_esp32.PUBLIC_ENV, b"full")
        self.assertEqual(m["version"], "1.0.0-abc1234")                  # what the board announces, nothing added
        self.assertEqual(m["files"]["ota"]["file"], "smokecell-update.bin")
        self.assertEqual(m["files"]["ota"]["size"], 3)
        self.assertEqual(m["files"]["full"], {"file": "smokecell.bin", "size": 4, "flash_at": "0x0",
                                              "sha256": hashlib.sha256(b"full").hexdigest()})
        self.assertNotIn("full", release_esp32.build_manifest(b"abc", "1", "a")["files"])

    def test_public_image_is_not_made_from_changed_files(self):
        release_esp32.check_clean("abc1234", [])
        with self.assertRaises(ValueError):
            release_esp32.check_clean("abc1234-dirty", [])
        with self.assertRaises(ValueError):
            release_esp32.check_clean("abc1234", ["src/main.cpp"])

    def test_an_image_built_from_changed_files_is_not_the_clean_version(self):
        release_esp32.check_version_in_image(b"x1.0.0-abc1234\0", "1.0.0-abc1234")
        release_esp32.check_version_in_image(b"x1.0.0-abc1234-dirty\0", "1.0.0-abc1234-dirty")
        with self.assertRaises(ValueError):
            release_esp32.check_version_in_image(b"x1.0.0-abc1234-dirty\0", "1.0.0-abc1234")

    def test_publish_takes_only_the_files_that_were_tested(self):
        with tempfile.TemporaryDirectory() as d:
            candidate, release = os.path.join(d, "candidate"), os.path.join(d, "release")
            os.makedirs(candidate)
            m = release_esp32.build_manifest(NONE, "1.0.0-abc1234", "abc1234", release_esp32.PUBLIC_ENV, NONE + b"full")
            for name, data in (("smokecell-update.bin", NONE), ("smokecell.bin", NONE + b"full"), ("manifest.json", json.dumps(m).encode())):
                with open(os.path.join(candidate, name), "wb") as f:
                    f.write(data)
            release_esp32.publish(candidate, release)
            self.assertEqual(sorted(os.listdir(release)), ["manifest.json", "smokecell-update.bin", "smokecell.bin"])
            with open(os.path.join(release, "manifest.json")) as f:
                self.assertEqual(json.load(f), {**m, "tested_on_hardware": True})
            with open(os.path.join(candidate, "smokecell.bin"), "ab") as f:
                f.write(b"!")
            with self.assertRaises(ValueError):
                release_esp32.publish(candidate, release)

    def test_the_firmware_has_these_words(self):
        with open(os.path.join(release_esp32.ROOT, "src", "mesh", "mesh.h")) as f:
            text = f.read()
        self.assertIn(NONE.decode(), text)
        self.assertIn(BUILT_IN.decode(), text)


if __name__ == "__main__":
    unittest.main()
