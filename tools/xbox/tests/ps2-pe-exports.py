#!/usr/bin/env python3
"""Synthetic PE fixtures exercise the package export gate without building a DLL."""
import importlib.util
import hashlib
import json
from unittest.mock import patch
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

# Both CI jobs read the same lock as the staging script. Exercise the full
# staging gate, including source mismatch, dirty checkout and digest mismatch.
root = Path(__file__).resolve().parents[3]
workflow = (root / ".github/workflows/ps2-integration.yml").read_text(encoding="utf-8")
assert workflow.count("Get-Content -LiteralPath tools/xbox/ps2-source-revision.txt -Raw") == 2
assert workflow.count("ref: ${{ steps.ps2-pin.outputs.revision }}") == 2
assert workflow.count("\n  package:\n") == 1
assert workflow.count("\n  ps2:\n") == 1
assert workflow.count("\n  host:\n") == 1
assert workflow.count("repository: uaibrain-lab/XBSX2test") == 2
assert workflow.count("if ($revision -cnotmatch '^[0-9a-f]{40}$') { throw 'Invalid PS2 source lock' }") == 2
for job in ("ps2", "package"):
    block = workflow.split("\n  " + job + ":\n", 1)[1].split("\n  package:\n", 1)[0]
    assert block.index("id: ps2-pin") < block.index("repository: uaibrain-lab/XBSX2test")
    assert block.count("ref: ${{ steps.ps2-pin.outputs.revision }}") == 1

with tempfile.TemporaryDirectory() as directory:
    base = Path(directory)
    source = base / "source"
    source.mkdir()
    (source / "COPYING.GPLv3").write_text("test license", encoding="utf-8")
    engine = base / "engine"
    engine.mkdir()
    (engine / "resources").mkdir()
    (engine / "resources" / "test.txt").write_text("test resource", encoding="utf-8")
    (engine / "resources" / "patches.zip").write_bytes(b"PK")
    dll = engine / stage.REQUIRED[0]
    dll.write_bytes(good)
    receipt = engine / "PS2-Build-Provenance.json"
    expected = stage.PS2_SOURCE_REVISION
    digest = hashlib.sha256(good).hexdigest()
    receipt.write_text(json.dumps({"schema": 1, "revision": expected, "sha256": digest}), encoding="utf-8")
    def attempt(revision, dirty, destination):
        with patch.object(stage.subprocess, "check_output", side_effect=[revision + "\n", dirty]):
            return stage.stage(engine, destination, source)
    assert stage.REQUIRED[0] in attempt(expected, "", base / "accepted")
    assert json.loads((base / "accepted" / receipt.name).read_text())["revision"] == expected
    def reject(revision, dirty, message, target):
        try:
            attempt(revision, dirty, base / target)
        except ValueError as exc:
            assert message in str(exc), str(exc)
        else:
            raise AssertionError("invalid staging input was accepted")
        assert not (base / target).exists()
    reject("0" * 40 if expected != "0" * 40 else "1" * 40, "", "Wrong PS2 source revision", "old")
    reject(expected, " M tracked.cpp", "checkout is dirty", "dirty")
    receipt.write_text(json.dumps({"schema": 1, "revision": expected, "sha256": "0" * 64}), encoding="utf-8")
    reject(expected, "", "runtime digest mismatch", "digest")
    invalid = base / "invalid-lock.txt"
    invalid.write_text("main\n", encoding="ascii")
    try:
        stage.read_source_revision(invalid)
    except ValueError:
        pass
    else:
        raise AssertionError("invalid source lock accepted")
print("PS2_SOURCE_LOCK_GATE_OK checkout/stage/package share one pin; invalid provenance rejected")
