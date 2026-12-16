#!/usr/bin/env python3
"""Host-only staging regressions. Synthetic PE metadata; never game or DLL code."""
import runpy
import struct
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

tools = Path(__file__).resolve().parents[1]
mod = runpy.run_path(str(tools / "stage-detroit.py"))
stage = mod["stage"]
REVISION = "15a9b07c0ac02fa0451af4c69fdda216717898d6"


def fixture(names):
    data = bytearray(0x1000)
    data[:2] = b"MZ"
    struct.pack_into("<I", data, 0x3c, 0x80)
    data[0x80:0x84] = b"PE\0\0"
    struct.pack_into("<HH", data, 0x84, 0x8664, 1)
    struct.pack_into("<HH", data, 0x94, 0xf0, 0x2000)
    struct.pack_into("<H", data, 0x98, 0x20b)
    struct.pack_into("<I", data, 0x98 + 108, 16)
    struct.pack_into("<II", data, 0x98 + 112, 0x1000, 0x400)
    struct.pack_into("<IIII", data, 0x98 + 0xf0 + 8, 0xe00, 0x1000, 0xe00, 0x200)
    struct.pack_into("<I", data, 0x98 + 0xf0 + 36, 0x60000020)
    n = len(names)
    struct.pack_into("<IIIII", data, 0x200 + 20, n, n, 0x1040, 0x1080, 0x10c0)
    for i, name in enumerate(sorted(names)):
        rva = 0x1100 + i * 64
        struct.pack_into("<I", data, 0x240 + i * 4, 0x1500 + i * 8)
        struct.pack_into("<I", data, 0x280 + i * 4, rva)
        struct.pack_into("<H", data, 0x2c0 + i * 2, i)
        raw = 0x200 + rva - 0x1000
        encoded = name.encode("ascii") + b"\0"
        data[raw:raw + len(encoded)] = encoded
    return data


class DetroitStage(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        root = Path(self.temp.name)
        self.source = root / "source"
        self.runtime = root / "runtime"
        self.layout = root / "layout"
        self.engine = self.runtime / "Engines/CUSA08344"
        self.engine.mkdir(parents=True)
        self.layout.mkdir()
        defaults = self.source / "engines/CUSA08344/defaults"
        defaults.mkdir(parents=True)
        (defaults / "bb-env.txt").write_text("fixture")
        for f in ("LICENSE", "THIRD_PARTY_NOTICES.md"):
            (self.source / f).write_text("fixture")
        lic = self.runtime / "licenses/msys2-dependencies"
        lic.mkdir(parents=True)
        (lic / "COPYING").write_text("fixture")
        (self.engine / "tlou-uwp-runtime.dll").write_bytes(fixture(mod["RUNTIME_EXPORTS"]))
        (self.engine / "vulkan_dzn.dll").write_bytes(fixture(mod["DRIVER_EXPORTS"]))
        (self.runtime / "libc++.dll").write_bytes(fixture({"dummy"}))

    def stage(self):
        # Test only the staging boundary, not Git or the real compiled binaries.
        with patch.dict(stage.__globals__, source_revision=lambda _: REVISION):
            stage(self.runtime, self.layout, self.source)

    def test_stage(self):
        (self.runtime / "private-game.pkg").write_text("not copied")
        self.stage()
        self.assertTrue((self.layout / mod["MARKER"]).is_file())
        self.assertFalse((self.layout / "private-game.pkg").exists())
        self.assertTrue((self.layout / "Engines/CUSA08344/tlou-uwp-runtime.dll").is_file())
        self.assertTrue((self.layout / "licenses/detroit/msys2-dependencies/COPYING").is_file())

    def test_missing_export(self):
        (self.engine / "tlou-uwp-runtime.dll").write_bytes(fixture({"tlou_uwp_initialize"}))
        with self.assertRaises(ValueError):
            self.stage()
        self.assertFalse((self.layout / mod["MARKER"]).exists())

    def test_collision_rolls_back(self):
        old = self.layout / "libc++.dll"
        old.write_text("existing dependency")
        with self.assertRaisesRegex(ValueError, "collision"):
            self.stage()
        self.assertEqual(old.read_text(), "existing dependency")
        self.assertFalse((self.layout / "Engines/CUSA08344/tlou-uwp-runtime.dll").exists())
        self.assertFalse((self.layout / mod["MARKER"]).exists())

    def test_identical_dependency(self):
        (self.layout / "libc++.dll").write_bytes((self.runtime / "libc++.dll").read_bytes())
        self.stage()
        self.assertTrue((self.layout / mod["MARKER"]).is_file())

    def test_wrong_architecture(self):
        dll = self.engine / "vulkan_dzn.dll"
        data = bytearray(dll.read_bytes())
        struct.pack_into("<H", data, 0x84, 0x14c)
        dll.write_bytes(data)
        with self.assertRaises(ValueError):
            self.stage()
        self.assertFalse((self.layout / mod["MARKER"]).exists())


if __name__ == "__main__":
    unittest.main()
