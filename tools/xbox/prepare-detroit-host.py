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
        raise ValueError("PS4 host requires the exact clean XStation-UWPtest revision " + REVISION)
    return revision


# Other engines read the ICD from the prepared game dir; Detroit supports an
# isolated profile-local manifest. Backup pre-existing metadata once.
ICD_BLOCK = r"""        {
            namespace fs=std::filesystem;
            const bool detroit=titleId==L"CUSA08344";
            const auto path=fs::path(detroit?localPath:gameFolder)/L"dzn_icd.x86_64.json";
            std::string dll=to_string(installed+L"\\"+enginePath+L"\\vulkan_dzn.dll"),json;
            for(const char c:dll){ if(c=='\\') json+="\\\\"; else if(c=='"') json+="\\\""; else json+=c; }
            const std::string bytes="{\n  \"file_format_version\": \"1.0.0\",\n  \"ICD\": {\n    \"library_path\": \""+json+"\",\n    \"api_version\": \"1.1.354\"\n  }\n}\n";
            auto backup=path; backup+=L".arara-original";
            auto temp=path; temp+=L".tmp";
            bool safe=!fs::is_symlink(fs::symlink_status(path)) && !fs::is_symlink(fs::symlink_status(temp));
            bool needsWrite=true;
            if(safe && fs::exists(path)){
                safe=fs::is_regular_file(path);
                std::optional<std::string> existing;
                if(safe) existing=Jadyx::ReadWholeFile(path);
                safe=existing.has_value();
                if(safe) needsWrite=*existing!=bytes;
                if(safe && !detroit && *existing!=bytes){
                    if(fs::is_symlink(fs::symlink_status(backup))) safe=false;
                    else if(!fs::exists(backup)) safe=fs::copy_file(path,backup);
                    else safe=fs::is_regular_file(backup);
                }
            }
            if(!safe || (needsWrite && !Jadyx::WriteFileAtomically(path,bytes)) ||
                !SetEnvironmentVariableW(L"BB_DETROIT_LOCAL_ICD",detroit?L"1":nullptr)){
                Log("arara_ps4_icd_failed=true"); loadError=ERROR_WRITE_FAULT; phase=3;
            }
        }
"""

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
                Log("arara_ps4_exit_requested=true");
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
    # Generalize the existing standalone worker while retaining upstream XAML,
    # both runtime ABIs, and the title-specific driver/controls.
    replace("#include <windows.h>", '#include <windows.h>\n#include "jadyx/ps4/detroit_launch.h"')
    replace("AraraDetroitWorkerMain(const wchar_t* profile)", "AraraPs4WorkerMain(const wchar_t* profile, const wchar_t* title_id)")
    replace('        titleId=L"CUSA08344";',
            '        titleId=title_id;\n        const auto* araraTitle=Jadyx::PS4::FindTitle(to_string(titleId));\n        if(!araraTitle || !Jadyx::PS4::ValidProfile(to_string(std::wstring(profile)))) return 1;')
    replace('        CreateDirectoryW((root+L"\\\\Titles").c_str(),nullptr);\n', '')
    replace('localPath=root+L"\\\\ps4\\\\profiles\\\\"+std::wstring(profile)+L"\\\\CUSA08344";',
            'localPath=root+L"\\\\ps4\\\\profiles\\\\"+std::wstring(profile)+L"\\\\"+titleId;')
    replace('const std::wstring engineId=L"CUSA08344";','const std::wstring engineId=titleId;')
    replace('bbEngine=GetFileAttributesW((installed+L"\\\\"+enginePath+L"\\\\bb-uwp-runtime.dll").c_str())!=INVALID_FILE_ATTRIBUTES;',
            'bbEngine=araraTitle->abi==2;')
    replace('gameFolder=root+L"\\\\games\\\\CUSA08344";','gameFolder=root+L"\\\\games\\\\"+titleId;')
    a = source.index("        // Keep driver metadata in LocalState")
    b = source.index("#else", a)
    source = source[:a] + ICD_BLOCK + source[b:]
    replace('#ifndef XSTATION_DETROIT_STANDALONE\n        if(engineId==L"CUSA02343"){\n            const bool trimmed=UnchartedTrimmed(gameFolder);',
            '#ifdef XSTATION_DETROIT_STANDALONE\n        if(engineId==L"CUSA02343"){\n            std::ifstream mark(gameFolder+L"\\\\xstation-uncharted-assets.txt");\n            std::string marker; std::getline(mark,marker);\n            const bool trimmed=marker.starts_with("trimmed");')
    replace('        text(L"Detroit: Become Human",32);',
            '        const auto* selected=Jadyx::PS4::FindTitle(to_string(titleId));\n        text(selected?selected->name.data():L"PlayStation 4",32);')
    a = source.index('        if (!available) text(L"Place your compatible prepared game')
    b = source.index('\n', a)
    source = source[:a] + '        if (!available) text(L"Compatible prepared game not found in internal Arara storage.",16);' + source[b:]
    replace('        {\n            std::ifstream stats(localPath+L"\\\\stats.txt");',
            '        if(bbEngine){\n            std::ifstream layout(localPath+L"\\\\game-layout.txt");\n            std::string version; layout>>version;\n            if(version!="109"){ phase=3; loadError=ERROR_INVALID_DATA; Log("arara_bloodborne_layout_mismatch=true"); }\n        }\n        {\n            std::ifstream stats(localPath+L"\\\\stats.txt");')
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
