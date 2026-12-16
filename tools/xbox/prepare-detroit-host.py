#!/usr/bin/env python3
"""Generate a small Arara-specific adapter of the pinned GPL-2.0-or-later XStation host.
No original game binaries/keys are fetched or copied. Never patch the source checkout.
"""
import argparse
import subprocess
from pathlib import Path

REVISION = "15a9b07c0ac02fa0451af4c69fdda216717898d6"


def source_revision(source):
    revision = subprocess.check_output(["git", "-C", str(source), "rev-parse", "HEAD"], text=True).strip()
    dirty = subprocess.check_output(["git", "-C", str(source), "status", "--porcelain", "--untracked-files=no"], text=True)
    if revision != REVISION or dirty.strip():
        raise ValueError("Detroit host requires the exact clean XStation-UWPtest revision " + REVISION)
    return revision


def adapt(source):
    def replace(old, new):
        nonlocal source
        if source.count(old) != 1:
            raise ValueError("Pinned host layout mismatch: " + old[:72])
        source = source.replace(old, new)

    replace("int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR,int) {",
            "int AraraDetroitWorkerMain(const wchar_t* profile) {")
    replace('        localPath=root+L"\\\\Titles\\\\"+titleId;',
            '        localPath=root+L"\\\\ps4\\\\profiles\\\\"+std::wstring(profile)+L"\\\\CUSA08344";')
    # The hub creates the nested profile root before entering XAML. No shared save or process killing.
    replace('        { std::wofstream last(root+L"\\\\last-game.txt",std::ios::trunc); last<<titleId; }',
            '        { std::wofstream last(localPath+L"\\\\last-game.txt",std::ios::trunc); last<<titleId; }')
    replace("        CloseEarlierProcesses(root);\n        // 2026-11-17",
            "        // Fresh process selected by the one-shot Arara dispatch. Never kill other apps.\n        // 2026-11-17")
    # Standalone worker always uses the fixed internal game folder. Ignore XStation's mount file.
    a = source.index("        bool mountedGame=false;")
    b = source.index("#ifdef XSTATION_DETROIT_STANDALONE", a)
    source = source[:a] + "        bool mountedGame=false;\n" + source[b:]
    replace('if(!mountedGame) gameFolder=root+L"\\\\Games\\\\CUSA08344";',
            'gameFolder=root+L"\\\\games\\\\CUSA08344";')
    # Save-safe return: request guest close, then wait for the real entrypoint to return.
    # No forced process termination by the chord. Existing memory/fatal protection remains.
    replace("    bool started{};", "    bool started{};\n    bool araraReturnRequested{}, araraRestarting{};")
    replace('#ifndef XSTATION_DETROIT_STANDALONE\n            else if(tick-heldSince>=3000){ Log("xstation_return_to_dashboard=true"); heldSince=0; ReturnToDashboard(); return; }\n#endif',
            '''            else if(tick-heldSince>=3000 && !araraReturnRequested) {
                araraReturnRequested=true;
                closed=true;
                StopRumble();
                Log("arara_detroit_exit_requested=true");
            }
            if (!araraRestarting && (araraReturnRequested || phase.load()==2) &&
                (!started || phase.load()==2 || phase.load()==3)) {
                araraRestarting=true;
                StopRumble();
                Log("arara_return_to_library=true");
                ReturnToDashboard();
                return;
            }''')
    replace('        text(L"A / Space confirms · Menu / Enter opens the game menu · Left stick / WASD moves · Right stick / arrows controls the camera",16);',
            '''        text(L"A confirms · Menu opens the game menu · Left stick moves · Right stick controls the camera",16);
        text(L"Hold Menu + View for 3 seconds to stop and return to Arara. Wait for game saves to finish first.",16);''')
    # Remove developer-input injection, including the public build's file-driven controls.
    a = source.index("        const auto now=GetTickCount64();\n        if (now>=nextTestInputPoll)")
    b = source.index("        std::scoped_lock lock(inputMutex); pad=next;", a)
    source = source[:a] + source[b:]
    return source


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    source_revision(args.source)
    result = adapt((args.source / "source" / "game_app.cpp").read_text(encoding="utf-8"))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(result, encoding="utf-8")


if __name__ == "__main__":
    main()
