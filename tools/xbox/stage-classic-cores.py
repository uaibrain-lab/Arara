#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Stages the classic consoles' cores into an app layout: <layout>/classic/<core>.dll with its licence,
and Classic-Cores.json at the layout's root. Refuses a core that is not pinned in
tools/xbox/classic-cores.txt at that revision, or whose file is not the one that was built.

    stage-classic-cores.py <runtime dir from build-classic-cores.ps1> <layout>
"""
import hashlib
import json
import pathlib
import shutil
import sys


def pins(repo: pathlib.Path):
    out = {}
    for line in (repo / "tools" / "xbox" / "classic-cores.txt").read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        name, url, revision, method, licence = line.split()
        out[name] = {"repository": url, "revision": revision, "licence": licence}
    return out


def main() -> int:
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    runtime, layout = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
    repo = pathlib.Path(__file__).resolve().parents[2]
    pinned = pins(repo)
    manifest = json.loads((runtime / "Classic-Cores.json").read_text(encoding="utf-8-sig"))
    cores = manifest.get("cores")
    if isinstance(cores, dict):  # ConvertTo-Json writes a single core as an object
        cores = [cores]
    if not cores:
        print("no core in Classic-Cores.json")
        return 1
    target = layout / "classic"
    target.mkdir(parents=True, exist_ok=True)
    for core in cores:
        name = core["name"]
        pin = pinned.get(name)
        if not pin or pin["revision"] != core["revision"] or pin["repository"] != core["repository"]:
            print(f"{name}: not the pinned revision")
            return 1
        file = runtime / core["file"]
        digest = hashlib.sha256(file.read_bytes()).hexdigest()
        if digest != core["sha256"].lower():
            print(f"{name}: {core['file']} is not the file that was built")
            return 1
        licence = runtime / (pathlib.Path(core["file"]).stem + ".LICENSE.txt")
        if not licence.is_file():
            print(f"{name}: no licence")
            return 1
        shutil.copy2(file, target / file.name)
        shutil.copy2(licence, target / licence.name)
        assets = core.get("assets")
        if assets:
            # The files the core reads from its system folder, which is this folder for such a core.
            source = runtime / assets
            if not source.is_dir() or ".." in pathlib.PurePosixPath(assets).parts:
                print(f"{name}: no assets at {assets}")
                return 1
            shutil.copytree(source, target / assets, dirs_exist_ok=True)
        print(f"staged {name} {core['revision'][:12]} {file.name} {file.stat().st_size} bytes")
    shutil.copy2(runtime / "Classic-Cores.json", layout / "Classic-Cores.json")
    return 0


if __name__ == "__main__":
    sys.exit(main())
