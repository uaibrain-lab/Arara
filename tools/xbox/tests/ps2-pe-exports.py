#!/usr/bin/env python3
"""Synthetic PE fixtures exercise the package export gate without building a DLL."""
import importlib.util
import struct
import tempfile
from pathlib import Path
spec = importlib.util.spec_from_file_location("stage_ps2", Path(__file__).resolve().parents[1] / "stage-embedded-ps2.py")
stage = importlib.util.module_from_spec(spec)
spec.loader.exec_module(stage)

def fixture(names):
    b = bytearray(0x2000)
    def write(fmt, at, *values):
        struct.pack_into(fmt, b, at, *values)
    b[:2] = b"MZ"
    write("<I", 0x3c, 0x80)
    b[0x80:0x84] = b"PE\0\0"
    write("<HH", 0x84, 0x8664, 1)
    write("<HH", 0x94, 240, 0x2000)
    opt = 0x98
    write("<H", opt, 0x20b)
    write("<III", opt + 108, 16, 0x1000, 0x800)
    write("<IIII", opt + 240 + 8, 0x1c00, 0x1000, 0x1c00, 0x400)
    write("<IIIII", 0x400 + 20, len(names), len(names), 0x1040, 0x1100, 0x1200)
    cursor = 0x700
    for i, name in enumerate(names):
        write("<I", 0x440 + i*4, 0x1900)
        write("<I", 0x500 + i*4, cursor - 0x400 + 0x1000)
        write("<H", 0x600 + i*2, i)
        encoded = name.encode("ascii") + b"\0"
        b[cursor:cursor+len(encoded)] = encoded
        cursor += len(encoded)
    return b

with tempfile.TemporaryDirectory() as directory:
    p = Path(directory) / "uaibrain_ps2_embedded.dll"
    names = sorted(stage._REQUIRED_EXPORTS)
    good = fixture(names)
    p.write_bytes(good)
    stage._validate_x64_dll(p)
    stage._validate_core_exports(p)
    bad = [fixture(names[:-1]), good[:0x500]]
    forwarded = bytearray(good)
    struct.pack_into("<I", forwarded, 0x440, 0x1700)
    bad.append(forwarded)
    invalid_ordinal = bytearray(good)
    struct.pack_into("<H", invalid_ordinal, 0x600, len(names))
    bad.append(invalid_ordinal)
    for sample in bad:
        p.write_bytes(sample)
        try:
            stage._validate_core_exports(p)
        except ValueError:
            pass
        else:
            raise AssertionError("invalid PE was accepted")
print("PS2_PE_EXPORT_GATE_OK valid=1 rejected=4")
