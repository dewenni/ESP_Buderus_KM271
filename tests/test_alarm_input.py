"""Exercise both target pin maps and alarm transitions using simulated I/O."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class AlarmInputTests(unittest.TestCase):
    @unittest.skipUnless(shutil.which("c++"), "Requires a C++17 compiler")
    def test_alarm_input(self):
        with tempfile.TemporaryDirectory() as folder:
            temp = Path(folder)
            (temp / "driver").mkdir()
            for header in ("driver/gpio.h", "message.h", "mqtt.h"):
                (temp / header).touch()
            for s3 in (0, 1):
                binary = temp / "alarm"
                subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra",
                                f"-DCONFIG_IDF_TARGET_ESP32S3={s3}", "-I" + folder,
                                "-Iinclude", "-Isrc", "tests/alarm_input.cpp", "-o", str(binary)],
                               cwd=ROOT, check=True)
                subprocess.run([binary], cwd=temp, check=True)
