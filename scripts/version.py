# Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
# After scripts/wdp_fw.py in DroidNet-FlthyHPs (MIT, same author).
#
# PlatformIO runs this before a build. It sets SM_COMMIT, the end of the version the board announces (src/version.h):
# the git commit, 7 signs, plus "-dirty" when files differ from it, or "unknown" when git gives no answer.
import subprocess

Import("env")  # noqa: F821 -- PlatformIO provides it

root = env.subst("$PROJECT_DIR")  # noqa: F821


def git(*args):
    return subprocess.check_output(["git", *args], cwd=root, stderr=subprocess.DEVNULL).decode().strip()


try:
    commit = git("rev-parse", "--short=7", "HEAD") + ("-dirty" if git("status", "--porcelain") else "")
except (OSError, subprocess.CalledProcessError):
    commit = "unknown"

env.Append(CPPDEFINES=[("SM_COMMIT", env.StringifyMacro(commit))])  # noqa: F821
print("SM_COMMIT = " + commit)
