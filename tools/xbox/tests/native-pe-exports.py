#!/usr/bin/env python3
"""Synthetic PE metadata tests; no executable code, engine build or APPX needed."""
import runpy
import struct
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parents[1]
PS2 = runpy.run_path(str(TOOLS / "stage-embedded-ps2.py"))
XENIA = runpy.run_path(str(TOOLS / "stage-embedded-xenia.py"))
PS2_NAMES = (
    "uaibrain_ps2_core_api_v2",
    "uaibrain_ps2_core_session_state_v2",
    "uaibrain_ps2_core_release_v2",
    "uaibrain_ps2_core_menu_submit_v2",
    "uaibrain_ps2_core_menu_result_v2",
    "uaibrain_ps2_core_menu_paused_v2",
    "uaibrain_ps2_core_menu_overlay_v2",
    "uaibrain_ps2_core_menu_disc_v2",
    "uaibrain_ps2_core_menu_exit_save_v2",
    "uaibrain_ps2_core_create_card_v2",
    "uaibrain_ps2_core_create_hdd_v2",
    "uaibrain_ps2_core_backup_card_v2",
)
XENIA_NAMES = tuple("uaibrain_xenia_core_" + name + "_v1"
                    for name in ("abi", "create", "boot", "tick", "release",
                                 "set_frame_limit", "set_paused", "set_menu_image",
                                 "capture_menu_backdrop", "set_controls", "set_display",
                                 "set_boot_graphics"))


def fixture(names):
    # One section, RVA 0x1000 maps to raw offset 0x200. Only metadata.
    data = bytearray(0x1000)
    data[:2] = b"MZ"
    struct.pack_into("<I", data, 0x3c, 0x80)
    data[0x80:0x84] = b"PE\0\0"
    struct.pack_into("<HH", data, 0x84, 0x8664, 1)
    struct.pack_into("<HH", data, 0x94, 0xf0, 0x2000)
    optional = 0x98
    struct.pack_into("<H", data, optional, 0x20b)
    struct.pack_into("<I", data, optional + 108, 16)
    struct.pack_into("<II", data, optional + 112, 0x1000, 0x400)
    struct.pack_into("<IIII", data, optional + 0xf0 + 8, 0xe00, 0x1000, 0xe00, 0x200)
    # Code section (executable): the Xenia stager also rejects non-executable export targets.
    struct.pack_into("<I", data, optional + 0xf0 + 36, 0x60000020)
    n = len(names)
    struct.pack_into("<IIIII", data, 0x200 + 20, n, n, 0x1040, 0x1080, 0x10c0)
    for i, name in enumerate(names):
        rva = 0x1100 + i * 64
        struct.pack_into("<I", data, 0x240 + i * 4, 0x1500 + i * 8)
        struct.pack_into("<I", data, 0x280 + i * 4, rva)
        struct.pack_into("<H", data, 0x2c0 + i * 2, i)
        raw = 0x200 + rva - 0x1000
        encoded = name.encode("ascii") + b"\0"
        data[raw:raw + len(encoded)] = encoded
    return data


class NativeExports(unittest.TestCase):
    def check_bytes(self, data, names, valid):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "synthetic.dll"
            path.write_bytes(data)
            def check():
                PS2["_validate_x64_dll"](path)
                if names == XENIA_NAMES:
                    XENIA["verify_core_exports"](path)
                else:
                    PS2["verify_core_exports"](path, set(names), "PS2")
            if valid:
                check()
            else:
                with self.assertRaises(ValueError):
                    check()

    def test_required_exports(self):
        for names in (PS2_NAMES, XENIA_NAMES):
            with self.subTest(names=names):
                self.check_bytes(fixture(names), names, True)
                self.check_bytes(fixture(names[:-1]), names, False)

    def test_malformed_metadata(self):
        for offset, fmt, value in (
            (0x84, "<H", 0x14c),    # x86
            (0x96, "<H", 0),        # not a DLL
            (0x94, "<H", 0),        # no optional header
            (0x240, "<I", 0),       # null export target
            (0x240, "<I", 0x1100),  # forwarded export
            (0x240, "<I", 0x9999),  # unmapped target
            (0x2c0, "<H", 99),      # invalid ordinal
        ):
            with self.subTest(offset=offset, value=value):
                data = fixture(PS2_NAMES)
                struct.pack_into(fmt, data, offset, value)
                self.check_bytes(data, PS2_NAMES, False)
        self.check_bytes(fixture(PS2_NAMES)[:0x280], PS2_NAMES, False)


if __name__ == "__main__":
    unittest.main()
