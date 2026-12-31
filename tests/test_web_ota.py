"""Run the real browser OTA callbacks against simulated device interfaces."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class WebOtaTests(unittest.TestCase):
    @unittest.skipUnless(shutil.which("c++"), "Requires a C++17 compiler")
    def test_browser_upload(self):
        with tempfile.TemporaryDirectory() as directory:
            for header in ("LittleFS", "crashDiagnostics", "dashboardHistory", "Update",
                           "esp_ota_ops", "basics", "favicon", "km271", "language", "message",
                           "oilmeter", "sensor", "simulation", "webUI", "webUIhelper", "webUIupdates"):
                (Path(directory) / (header + ".h")).touch()
            binary = Path(directory) / "web_ota"
            subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-I" + directory,
                            "-Isrc", "tests/web_ota.cpp", "-o", str(binary)], cwd=ROOT, check=True)
            subprocess.run([str(binary)], cwd=directory, check=True)
