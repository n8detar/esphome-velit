"""Builds and runs the host-side protocol tests. Never touches a device."""
import pathlib
import shutil
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parent.parent
CXX = shutil.which("g++") or shutil.which("clang++")


class ProtocolTest(unittest.TestCase):
    @unittest.skipUnless(CXX, "no host C++ compiler")
    def test_protocol(self):
        with tempfile.TemporaryDirectory() as tmp:
            binary = str(pathlib.Path(tmp) / "protocol_test")
            subprocess.run(
                [CXX, "-std=gnu++20", "-Wall", "-Werror",
                 "-I", str(ROOT / "tests" / "stubs"),
                 "-I", str(ROOT / "components" / "velit"),
                 str(ROOT / "tests" / "protocol_test.cpp"),
                 str(ROOT / "components" / "velit" / "velit_protocol.cpp"),
                 "-o", binary],
                check=True,
            )
            result = subprocess.run([binary], capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stdout)
