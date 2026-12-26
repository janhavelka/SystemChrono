#!/usr/bin/env python3
"""Compile and run the real timer implementation against deterministic host clocks."""

import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
ARDUINO = ["-DARDUINO", "-Itest/host/arduino"]
ESP = ["-DESP_PLATFORM", "-Itest/host/esp"]
PLATFORMS = {
    "generic-arduino": ARDUINO,
    "avr-arduino": [*ARDUINO, "-DARDUINO_ARCH_AVR", "-Itest/host/avr"],
    "esp32-arduino": [*ARDUINO, "-DARDUINO_ARCH_ESP32", *ESP],
    "native-idf": ESP,
}


def main() -> None:
    compiler = os.environ.get("CXX", "g++")
    flags = ["-Wall", "-Wextra", "-Werror", "-UNDEBUG", "-Iinclude"]
    sources = ["test/host/test_timers.cpp", "src/SystemChrono.cpp"]
    with tempfile.TemporaryDirectory(prefix="systemchrono-") as tmp:
        for dialect in (["-std=c++17", "-pedantic-errors"], ["-std=gnu++11"]):
            for name, platform in PLATFORMS.items():
                print(compiler, *dialect, name, flush=True)
                exe = Path(tmp) / (name + (".exe" if os.name == "nt" else ""))
                cmd = [compiler, *dialect, *flags, *platform, *sources, "-o", exe]
                subprocess.run(cmd, check=True, cwd=ROOT, timeout=60)
                subprocess.run([exe], check=True, cwd=tmp, timeout=10)
    print("Host timer tests passed")


if __name__ == "__main__":
    main()
