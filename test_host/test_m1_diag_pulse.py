#!/usr/bin/env python3
"""CPU host regression for Mega1 diagnostic relay pulse. Requires g++."""
from pathlib import Path
import subprocess, tempfile, shutil

root = Path(__file__).resolve().parents[1]
proto = (root / "include/I2CProtocol.h").read_text(encoding="utf-8")
i2c = (root / "src/I2CSlave.cpp").read_text(encoding="utf-8")
assert "CMD_DIAG_WEICHE_PULSE = 0x09" in proto
assert "CMD_DIAG_WEICHE_STOP  = 0x0A" in proto
assert "s_buf[1] < NUM_WEICHEN" in i2c and "s_buf[2] <= 1" in i2c
assert "if (modusController.isManual())" in i2c
assert "if (newMode == BetriebsModus::AUTOMATIK)" in i2c
print("PASS: I2C command and manual-mode guards")

if shutil.which("g++") is None:
    print("HINWEIS: g++ nicht verfuegbar – C++-Ablauftest uebersprungen; mit PlatformIO bauen.")
    raise SystemExit(0)

with tempfile.TemporaryDirectory() as td:
    binary = Path(td)/"test_m1_diag"
    subprocess.run(["g++", "-std=c++17", "-O2", "-Wall", "-Wextra",
                    "-DDEBUG_M1_RUECKMELDER_LOG=0", "-DDEBUG_M1_SELFTEST_LOG=0",
                    "-I", str(root/"test_host/arduino_stub"), "-I", str(root/"include"),
                    str(root/"src/WeichenHub.cpp"),
                    str(root/"test_host/test_diag_pulse.cpp"),
                    "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
