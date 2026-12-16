#!/usr/bin/env python3
"""Regression fixture for the production Xenia PE export validator."""
import json
import runpy
import shutil
import subprocess
import struct
import tempfile
import unittest
from pathlib import Path
from unittest import mock

module = runpy.run_path(str(Path(__file__).resolve().parents[1] /
                            'stage-embedded-xenia.py'))
verify = module['verify_core_exports']
stage = module['stage']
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

class XeniaPublicationTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        root = Path(self.temp.name)
        self.source, self.engine, self.layout = (root / name for name in ('source', 'engine', 'layout'))
        for directory in (self.source, self.engine, self.layout):
            directory.mkdir()
        (self.source / 'LICENSE').write_text('fixture license', encoding='utf-8')
        subprocess.run(['git', 'init', '-q', str(self.source)], check=True)
        subprocess.run(['git', '-C', str(self.source), 'add', 'LICENSE'], check=True)
        subprocess.run(['git', '-C', str(self.source), '-c', 'user.name=Fixture',
                        '-c', 'user.email=fixture@example.invalid', 'commit', '-qm', 'fixture'], check=True)
        revision = subprocess.check_output(['git', '-C', str(self.source), 'rev-parse', 'HEAD'], text=True)
        (self.engine / 'source-revision.txt').write_text(revision, encoding='utf-8')
        shutil.copyfile(self.source / 'LICENSE', self.engine / 'LICENSE')
        self.core = 'uaibrain_xenia_embedded.dll'
        (self.engine / self.core).write_bytes(make_pe())
        (self.engine / 'shared.dll').write_bytes(make_pe())
        (self.layout / 'shared.dll').write_bytes(make_pe())
        (self.layout / 'other-engine.dll').write_bytes(b'unrelated')
        self.marker = self.layout / 'Xenia-Native-Dependencies.json'
        self.license = self.layout / 'Licenses' / 'Xenia-BSD.txt'
        self.lock = self.layout / '.xenia-staging.lock'

    def run_stage(self, reuse=False):
        return stage(self.engine, self.layout, self.source, reuse)

    def assert_rolled_back(self):
        self.assertFalse(self.marker.exists())
        self.assertFalse(self.license.exists())
        self.assertFalse((self.layout / self.core).exists())
        self.assertFalse(self.lock.exists())
        self.assertEqual((self.layout / 'shared.dll').read_bytes(), make_pe())
        self.assertEqual((self.layout / 'other-engine.dll').read_bytes(), b'unrelated')

    def test_partial_license_write_rolls_back_and_retry_succeeds(self):
        copy = shutil.copyfileobj
        def fail_license(reader, writer, *args, **kwargs):
            if Path(writer.name) == self.license:
                writer.write(b'partial')
                raise OSError('simulated disk full')
            return copy(reader, writer, *args, **kwargs)
        with mock.patch.object(shutil, 'copyfileobj', side_effect=fail_license):
            with self.assertRaisesRegex(OSError, 'simulated disk full'):
                self.run_stage()
        self.assert_rolled_back()
        self.assertEqual(self.run_stage(), self.run_stage(reuse=True))
        self.assertTrue(self.marker.is_file())
        self.assertFalse(self.lock.exists())

    def test_copied_hash_mismatch_rolls_back(self):
        copy = shutil.copyfileobj
        def corrupt(reader, writer, *args, **kwargs):
            if Path(writer.name) == self.layout / self.core:
                writer.write(b'corrupt')
                return
            return copy(reader, writer, *args, **kwargs)
        with mock.patch.object(shutil, 'copyfileobj', side_effect=corrupt):
            with self.assertRaisesRegex(ValueError, 'hash mismatch'):
                self.run_stage()
        self.assert_rolled_back()

    def test_marker_failure_rolls_back(self):
        with mock.patch.object(json, 'dumps', side_effect=OSError('marker failure')):
            with self.assertRaisesRegex(OSError, 'marker failure'):
                self.run_stage()
        self.assert_rolled_back()

    def test_concurrent_publisher_lock_is_not_removed(self):
        self.lock.write_bytes(b'other publisher')
        with self.assertRaises(FileExistsError):
            self.run_stage()
        self.assertEqual(self.lock.read_bytes(), b'other publisher')
        self.assertFalse(self.marker.exists())
        self.assertFalse((self.layout / self.core).exists())


if __name__ == '__main__':
    unittest.main(verbosity=2)
