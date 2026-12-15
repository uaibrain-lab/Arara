#!/usr/bin/env python3
"""Stage only the native GoW III engine and its audited runtime dependencies."""
import argparse
import hashlib
import json
import re
import runpy
import shutil
import subprocess
from pathlib import Path

HERE = Path(__file__).parent
validate = runpy.run_path(str(HERE / "stage-embedded-ps2.py"))["_validate_x64_dll"]
_verify_exports = runpy.run_path(str(HERE / "stage-embedded-ps2.py"))["verify_core_exports"]
CORE = "uaibrain_gow3_embedded.dll"
DLLS = (CORE, "vulkan_dzn.dll", "dxil.dll", "libwinpthread-1.dll")
PATCH = "Patches/CUSA01623.xml"
MARKER = "GoW3-Native-Dependencies.json"
EXPORTS = {"gow3_uwp_" + name for name in (
    "embedded_abi_version", "prepare_boot_plan", "destroy_boot_plan",
    "bind_host_window", "run_prepared_plan", "request_guest_stop",
    "release_session_quiescent", "rearm_session_quiescent",
    "toggle_host_exit_menu", "host_exit_menu_state",
    "boot_plan_set_hud_defaults")}
REQUIRED_NOTICES = ("GoW3-LICENSE.txt", "GoW3-CREDITS.md",
                    "Mesa-MIT.txt", "DXC-LICENCE-MIT.txt", "winpthread-COPYING.txt",
                    "shadPS4-GPL-2.0.txt", "FFmpeg-LGPL-2.1.txt")

def sha(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()

def checked_file(path):
    if path.is_symlink() or not path.is_file():
        raise ValueError("Missing or unsafe GoW III file: " + str(path))
    return path

def stage(engine, layout, source):
    if not engine.is_dir() or engine.is_symlink() or layout.is_symlink():
        raise ValueError("Invalid GoW III staging directory")
    revision = subprocess.check_output(["git", "-C", str(source), "rev-parse", "HEAD"], text=True).strip()
    if not re.fullmatch(r"[0-9a-f]{40}", revision):
        raise ValueError("Invalid GoW III revision")
    if subprocess.check_output(["git", "-C", str(source), "status", "--porcelain",
                                "--untracked-files=no"], text=True).strip():
        raise ValueError("GoW III source has tracked modifications")
    if checked_file(engine / "source-revision.txt").read_text(encoding="utf-8-sig").strip() != revision:
        raise ValueError("GoW III runtime revision mismatch")
    for name in DLLS:
        validate(engine / name)
    _verify_exports(engine / CORE, EXPORTS, "GoW III")
    for directory in (engine / "Patches", engine / "ThirdParty",
                      layout / "Patches", layout / "ThirdParty", layout / "Licenses"):
        if directory.is_symlink():
            raise ValueError("Unsafe GoW III directory: " + str(directory))
    if sha(checked_file(engine / PATCH)) != sha(checked_file(source / "patches/CUSA01623.xml")):
        raise ValueError("GoW III patch does not match source")
    notices = engine / "ThirdParty"
    for name in REQUIRED_NOTICES:
        checked_file(notices / name)
    for staged, original in (("GoW3-LICENSE.txt", "LICENSE"), ("GoW3-CREDITS.md", "xbox/CREDITS.md")):
        if sha(checked_file(notices / staged)) != sha(checked_file(source / original)):
            raise ValueError("GoW III attribution differs from source: " + staged)
    files = {name: checked_file(engine / name) for name in (*DLLS, PATCH)}
    for notice in notices.iterdir():
        if not re.fullmatch(r"[a-zA-Z0-9_.+-]+[.](txt|md)", notice.name, re.I):
            raise ValueError("Unexpected GoW III attribution file: " + notice.name)
        files["Licenses/GoW3/" + notice.name] = checked_file(notice)
    if (layout / MARKER).exists() or (layout / MARKER).is_symlink() or (layout / "Licenses/GoW3").is_symlink():
        raise ValueError("GoW III layout already staged or unsafe")
    checksums = {}
    for name, src in files.items():
        dest = layout / name
        digest = sha(src)
        # Different DLLs of the same name cannot safely coexist in the package.
        if dest.is_symlink() or (dest.exists() and (not dest.is_file() or sha(dest) != digest)):
            raise ValueError("GoW III dependency collision: " + name)
        checksums[name] = digest
    for name, src in files.items():
        dest = layout / name
        dest.parent.mkdir(parents=True, exist_ok=True)
        if not dest.exists():
            shutil.copy2(src, dest)
    (layout / MARKER).write_text(json.dumps({
        "source_commit": revision,
        "source": "https://github.com/uaibrain-lab/gow3_xboxteste",
        "files": checksums}, indent=2) + "\n", encoding="utf-8")
    return checksums

if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("engine", type=Path)
    parser.add_argument("layout", type=Path)
    parser.add_argument("source", type=Path)
    args = parser.parse_args()
    print("JADYX_GOW3_STAGED=" + ",".join(stage(args.engine, args.layout, args.source)))
