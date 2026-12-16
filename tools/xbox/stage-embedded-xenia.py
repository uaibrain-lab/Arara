#!/usr/bin/env python3
"""Stage the experimental x64 Xenia engine in the existing Jadyx APPX only."""
import argparse
import hashlib
import json
import re
import runpy
import shutil
import struct
import subprocess
from pathlib import Path

_pe_helpers = runpy.run_path(str(Path(__file__).with_name("stage-embedded-ps2.py")))
validate = _pe_helpers["_validate_x64_dll"]
_verify_exports = _pe_helpers["verify_core_exports"]
CORE = "uaibrain_xenia_embedded.dll"
MARKER = "Xenia-Native-Dependencies.json"

def sha(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()

def verify_core_exports(path):
    """Validate the real PE export names and executable targets before loading."""
    required = {f"uaibrain_xenia_core_{name}_v1"
                for name in ("abi", "create", "boot", "tick", "release",
                             "set_frame_limit", "set_paused", "set_menu_image",
                             "capture_menu_backdrop", "set_controls", "set_display", "set_boot_graphics")}
    data = path.read_bytes()
    def read(fmt, offset):
        if offset < 0 or offset + struct.calcsize(fmt) > len(data):
            raise ValueError("Truncated Xenia PE export table")
        return struct.unpack_from(fmt, data, offset)
    pe, = read("<I", 0x3c)
    count, = read("<H", pe + 6)
    optional_size, = read("<H", pe + 20)
    optional = pe + 24
    if optional_size < 120 or read("<H", optional)[0] != 0x20b or read("<I", optional + 108)[0] < 1:
        raise ValueError("Missing Xenia PE32+ export directory")
    export_rva, export_size = read("<II", optional + 112)
    if not export_rva or export_size < 40 or not 0 < count <= 96:
        raise ValueError("Invalid Xenia export directory")
    sections = []
    for i in range(count):
        section = optional + optional_size + i * 40
        virtual_size, address, raw_size, raw = read("<IIII", section + 8)
        characteristics, = read("<I", section + 36)
        sections.append((address, raw_size, raw, characteristics))
    def locate(rva, size, executable=False):
        for address, raw_size, raw, characteristics in sections:
            delta = rva - address
            if 0 <= delta and delta + size <= raw_size and raw + delta + size <= len(data):
                if executable and not characteristics & 0x20000000:
                    raise ValueError("Xenia ABI export target is not executable")
                return raw + delta, min(raw + raw_size, len(data))
        raise ValueError("Unmapped Xenia PE export RVA")
    directory, _ = locate(export_rva, 40)
    functions, names, func_rva, name_rva, ordinal_rva = read("<IIIII", directory + 20)
    if not 0 < names <= 65536 or not 0 < functions <= 65536:
        raise ValueError("Invalid Xenia export counts")
    name_table, _ = locate(name_rva, names * 4)
    ord_table, _ = locate(ordinal_rva, names * 2)
    func_table, _ = locate(func_rva, functions * 4)
    found = set()
    for i in range(names):
        rva, = read("<I", name_table + i * 4)
        start, end = locate(rva, 1)
        stop = data.find(b"\x00", start, min(end, start + 512))
        if stop < 0:
            raise ValueError("Invalid Xenia export name")
        name = data[start:stop].decode("ascii", errors="replace")
        if name not in required:
            continue
        ordinal, = read("<H", ord_table + i * 2)
        if ordinal >= functions:
            raise ValueError("Invalid Xenia export ordinal: " + name)
        target, = read("<I", func_table + ordinal * 4)
        if not target or export_rva <= target < export_rva + export_size:
            raise ValueError("Missing or forwarded Xenia export: " + name)
        locate(target, 1, executable=True)
        found.add(name)
    if found != required:
        raise ValueError("Missing Xenia ABI exports: " + ", ".join(sorted(required - found)))


def publish_payload(layout, payload, marker, expected):
    """Copy a verified payload without replacing existing files; roll back on error."""
    lock = layout / ".xenia-staging.lock"
    created = []
    # Serialize publishers so a rollback never removes another staging operation's files.
    with lock.open("xb"):
        pass
    try:
        if marker.exists() or marker.is_symlink():
            raise ValueError("Xenia marker appeared during staging")
        for src, dest, digest in payload:
            if dest.is_symlink():
                raise ValueError("Unsafe Xenia destination: " + dest.name)
            if dest.exists():
                if not dest.is_file() or sha(dest) != digest:
                    raise ValueError("Conflicting Xenia destination: " + dest.name)
                continue
            with src.open("rb") as reader, dest.open("xb") as writer:
                created.append(dest)
                shutil.copyfileobj(reader, writer)
            if sha(dest) != digest:
                raise ValueError("Xenia staged file hash mismatch: " + dest.name)
        # The presence of this marker is the host's readiness gate. Publish last.
        with marker.open("x", encoding="utf-8") as stream:
            created.append(marker)
            stream.write(json.dumps(expected, indent=2) + "\n")
    except BaseException as error:
        failed = []
        for dest in reversed(created):
            try:
                dest.unlink(missing_ok=True)
            except OSError:
                failed.append(str(dest))
        if failed:
            raise RuntimeError("Xenia staging rollback failed: " + ", ".join(failed)) from error
        raise
    finally:
        lock.unlink()


def stage(engine, layout, source, reuse_identical=False):
    if not engine.is_dir() or engine.is_symlink():
        raise ValueError("Invalid Xenia build directory")
    license_file = source / "LICENSE"
    if not license_file.is_file() or license_file.is_symlink():
        raise ValueError("Missing Xenia license")
    revision = subprocess.check_output(["git", "-C", str(source), "rev-parse", "HEAD"], text=True).strip()
    if not re.fullmatch(r"[0-9a-f]{40}", revision):
        raise ValueError("Invalid Xenia source revision")
    if subprocess.check_output(["git", "-C", str(source), "status", "--porcelain", "--untracked-files=no"], text=True).strip():
        raise ValueError("Xenia source must have no tracked modifications")
    artifact_revision = engine / "source-revision.txt"
    artifact_license = engine / "LICENSE"
    for file in (artifact_revision, artifact_license):
        if not file.is_file() or file.is_symlink():
            raise ValueError("Missing or unsafe Xenia artifact metadata: " + file.name)
    if artifact_revision.read_text(encoding="utf-8-sig").strip() != revision:
        raise ValueError("Xenia artifact revision does not match source checkout")
    if sha(artifact_license) != sha(license_file):
        raise ValueError("Xenia artifact license does not match source checkout")
    files = sorted(p for p in engine.iterdir() if p.suffix.lower() == ".dll")
    if not any(p.name == CORE for p in files) or len(files) > 128:
        raise ValueError("Missing embedded Xenia DLL or unexpected dependency count")
    marker = layout / MARKER
    if layout.is_symlink() or (layout / "Licenses").is_symlink() or marker.is_symlink():
        raise ValueError("Unsafe staging layout")
    if marker.exists() and not reuse_identical:
        raise ValueError("Already staged layout")
    seen = set()
    checksums = {}
    for p in files:
        if not re.fullmatch(r"[a-zA-Z0-9_.+-]+[.]dll", p.name, re.I) or p.name.casefold() in seen:
            raise ValueError("Unsafe or colliding dependency name")
        seen.add(p.name.casefold())
        validate(p)
        dest = layout / p.name
        digest = sha(p)
        if dest.is_symlink() or (dest.exists() and (not dest.is_file() or sha(dest) != digest)):
            raise ValueError("Conflicting dependency: " + p.name)
        checksums[p.name] = digest
    verify_core_exports(engine / CORE)
    notices = layout / "Licenses"
    license_dest = notices / "Xenia-BSD.txt"
    expected = {"source_commit": revision, "source": "https://github.com/uaibrain-lab/xenia-canarytest", "dlls": checksums}
    if marker.exists():
        if not marker.is_file() or json.loads(marker.read_text(encoding="utf-8")) != expected:
            raise ValueError("Existing Xenia payload differs; use a fresh output layout")
        if license_dest.is_symlink() or not license_dest.is_file() or sha(license_dest) != sha(license_file):
            raise ValueError("Existing Xenia license differs")
        if any(not (layout / p.name).is_file() or sha(layout / p.name) != checksums[p.name] for p in files):
            raise ValueError("Existing Xenia payload is incomplete")
        return checksums
    if license_dest.is_symlink() or license_dest.exists():
        raise ValueError("Xenia license already present")
    layout.mkdir(parents=True, exist_ok=True)
    notices.mkdir(exist_ok=True)
    payload = [(p, layout / p.name, checksums[p.name]) for p in files]
    payload.append((license_file, license_dest, sha(artifact_license)))
    publish_payload(layout, payload, marker, expected)
    return checksums

if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("engine", type=Path)
    parser.add_argument("layout", type=Path)
    parser.add_argument("source", type=Path)
    parser.add_argument("--reuse-identical", action="store_true", help="Allow only an identical, complete staged revision")
    args = parser.parse_args()
    print("JADYX_XENIA_ONE_APPX_STAGED=" + ",".join(stage(args.engine, args.layout, args.source, args.reuse_identical)))
