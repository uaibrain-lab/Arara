#!/usr/bin/env python3
"""Regression fixture for the production Xenia PE export validator."""
import runpy
import struct
import tempfile
import unittest
from pathlib import Path

verify = runpy.run_path(str(Path(__file__).resolve().parents[1] /
                            'stage-embedded-xenia.py'))['verify_core_exports']
NAMES = ('abi', 'create', 'boot', 'tick', 'release', 'set_frame_limit',
         'set_paused', 'set_menu_image', 'capture_menu_backdrop', 'set_controls',
         'set_display', 'set_boot_graphics')


def make_pe():
    data = bytearray(0x1200)
    def put(fmt, off, *values):
        struct.pack_into(fmt, data, off, *values)
    data[:2] = b'MZ'
    put('<I', 0x3c, 0x80)
    data[0x80:0x84] = b'PE\0\0'
    put('<HH', 0x84, 0x8664, 2)
    put('<HH', 0x94, 240, 0x2000)
    opt = 0x98
    put('<H', opt, 0x20b)
    put('<I', opt + 108, 16)
    put('<II', opt + 112, 0x2000, 0x800)
    sec = opt + 240
    data[sec:sec + 8] = b'.text\0\0\0'
    put('<IIII', sec + 8, 0x200, 0x1000, 0x200, 0x400)
    put('<I', sec + 36, 0x60000020)
    sec += 40
    data[sec:sec + 8] = b'.rdata\0\0'
    put('<IIII', sec + 8, 0xc00, 0x2000, 0xc00, 0x600)
    put('<I', sec + 36, 0x40000040)
    put('<IIIII', 0x600 + 20, len(NAMES), len(NAMES), 0x2040, 0x2080, 0x20c0)
    pos = 0x700
    for i, name in enumerate(NAMES):
        put('<I', 0x640 + i * 4, 0x1000 + i)
        put('<I', 0x680 + i * 4, 0x2000 + pos - 0x600)
        put('<H', 0x6c0 + i * 2, i)
        s = ('uaibrain_xenia_core_' + name + '_v1').encode() + b'\0'
        data[pos:pos + len(s)] = s
        data[0x400 + i] = 0xc3
        pos += len(s)
    return data


class XeniaExportTests(unittest.TestCase):
    def check(self, data, error=None):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'uaibrain_xenia_embedded.dll'
            path.write_bytes(data)
            if error:
                with self.assertRaisesRegex(ValueError, error):
                    verify(path)
            else:
                verify(path)

    def test_all_exports_point_to_code(self):
        self.check(make_pe())

    def test_data_export_is_rejected(self):
        data = make_pe()
        struct.pack_into('<I', data, 0x640, 0x2900)
        self.check(data, 'not executable')

    def test_forwarded_export_is_rejected(self):
        data = make_pe()
        struct.pack_into('<I', data, 0x640, 0x2100)
        self.check(data, 'forwarded')

    def test_unmapped_export_is_rejected(self):
        data = make_pe()
        struct.pack_into('<I', data, 0x640, 0x5000)
        self.check(data, 'Unmapped')

    def test_non_executable_code_section_is_rejected(self):
        data = make_pe()
        struct.pack_into('<I', data, 0x98 + 240 + 36, 0x40000020)
        self.check(data, 'not executable')


if __name__ == '__main__':
    unittest.main(verbosity=2)
