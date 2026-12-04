"""Exercise the installed app from outside its bundle and source tree."""

import argparse
import ctypes
from pathlib import Path
import platform
import subprocess
import sys
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bundle", type=Path)
    args = parser.parse_args()
    executable = args.bundle.resolve() / "Contents/MacOS/DistrictZeroRain"
    if platform.system() != "Darwin" or not executable.is_file():
        parser.error("run on macOS with a built DistrictZeroRain.app")

    metal = ctypes.CDLL("/System/Library/Frameworks/Metal.framework/Metal")
    metal.MTLCreateSystemDefaultDevice.argtypes = []
    metal.MTLCreateSystemDefaultDevice.restype = ctypes.c_void_p
    if not metal.MTLCreateSystemDefaultDevice():
        print("This Mac exposes no Metal device; graphical launch was not tested.", flush=True)
        return 77

    with tempfile.TemporaryDirectory(prefix="district-zero-rain-launch-") as work:
        try:
            result = subprocess.run([str(executable), "--check-launch"], cwd=work, timeout=120)
        except subprocess.TimeoutExpired:
            print("The packaged game did not finish its launch check in 120 seconds.", file=sys.stderr)
            return 1
        if result.returncode:
            print(f"The packaged game exited with status {result.returncode}.", file=sys.stderr)
            return 1
        log = (Path(work) / "Logs/Tsukino.log").read_text(encoding="utf-8")
        expected = (
            "bgfx initialized (Metal)",
            "RainGlass: city rain and refraction GPU pipeline ready.",
            "District Zero Rain: flight deck ready.",
            "Music: celtic-danmaku.flac",
            "Music: stage-01.flac",
            "Launch check: rendered the title and the Old Quarter.",
        )
        missing = [message for message in expected if message not in log]
        if missing or "[Error]" in log:
            print(f"Launch check failed. Missing messages: {missing}\n{log}", file=sys.stderr)
            return 1

    print("The packaged Mac app submitted title and stage draws on Metal and played both scores.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
