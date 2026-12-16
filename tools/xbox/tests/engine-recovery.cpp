// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
// Windows (also Wine). Each failure runs in a child process; the parent plays the system and the next opening.
// cl /std:c++20 /EHsc /I src tools/xbox/tests/engine-recovery.cpp src/jadyx/app/engine_recovery.cpp
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>
#include <thread>
#include <windows.h>
#include "jadyx/app/engine_recovery.h"
using namespace Jadyx;
namespace fs = std::filesystem;
static void Check(bool ok, int line) {
    if (ok) return;
    std::fprintf(stderr, "engine-recovery: check failed at line %d\n", line);
    std::fflush(stderr);
    TerminateProcess(GetCurrentProcess(), 99);
}
#define CHECK(x) Check((x), __LINE__)
static const std::string Game = "jadyx-usb:/jadyx-games-00/God of War III/eboot.bin";

// The app's own handlers do this around their logging (boot_crash.cpp).
static LONG WINAPI Unhandled(EXCEPTION_POINTERS* info) {
    if (EngineRecovery::Fail(info->ExceptionRecord->ExceptionCode)) EngineRecovery::Hold();
    return EXCEPTION_CONTINUE_SEARCH;
}
static void Abort(int) {
    if (EngineRecovery::Fail(1)) EngineRecovery::Hold();
}
static void Granted() { TerminateProcess(GetCurrentProcess(), 200); } // The system ends the process.
static void Refused() {}

static int Child(const std::string& mode, const fs::path& folder) {
    EngineRecovery::Install(folder, mode == "refused" ? Refused : Granted);
    SetUnhandledExceptionFilter(Unhandled);
    std::signal(SIGABRT, Abort);
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    if (mode == "next") {
        const auto stopped = EngineRecovery::TakeStopped();
        CHECK(!EngineRecovery::TakeStopped()); // Said once.
        return stopped == Game ? 10 : stopped ? 99 : 11;
    }
    if (mode == "idle") { // No engine: the app's crashes are nobody's to restart.
        CHECK(!EngineRecovery::Fail(1));
        return 12;
    }
    auto session = std::make_unique<EngineRecovery::Session>(Game);
    if (mode == "normal") {
        session.reset();
        CHECK(!EngineRecovery::Fail(1));
        return 12;
    }
    if (mode == "dashboard") TerminateProcess(GetCurrentProcess(), 13);
    if (mode == "fault") std::thread([] { *static_cast<volatile int*>(nullptr) = 1; }).join();
    if (mode == "abort") std::thread([] { std::abort(); }).join();
    if (mode == "exit") std::thread([] { std::exit(1); }).join(); // Xenia's FatalError.
    if (mode == "ui") *static_cast<volatile int*>(nullptr) = 1; // The window's own thread.
    if (mode == "heap") {
        // The failing thread keeps the heap's lock, so whatever allocates would wait for it forever: what the
        // next opening needs is written without allocating.
        std::thread([] {
            HeapLock(GetProcessHeap());
            (void)EngineRecovery::Fail(1);
            EngineRecovery::Hold();
            TerminateProcess(GetCurrentProcess(), 98);
        }).join();
    }
    if (mode == "teardown" || mode == "refused") {
        CHECK(EngineRecovery::Fail(2) && EngineRecovery::Fail(3));
        session.reset(); // Ending it now does not take the failure back.
        Sleep(20'000);
    }
    return 98;
}
static DWORD Spawn(const std::wstring& self, const char* mode, const fs::path& folder) {
    std::wstring line = L"\"" + self + L"\" " + std::wstring(mode, mode + std::strlen(mode)) + L" \"" + folder.wstring() + L"\"";
    STARTUPINFOW start{.cb = sizeof(start)};
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(nullptr, line.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &start, &process)) return 96;
    DWORD code = 95;
    if (WaitForSingleObject(process.hProcess, 30'000) == WAIT_OBJECT_0) GetExitCodeProcess(process.hProcess, &code);
    else TerminateProcess(process.hProcess, 95);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return code;
}
int wmain(int argc, wchar_t** argv) {
    if (argc == 3) {
        const std::wstring mode = argv[1];
        return Child(std::string(mode.begin(), mode.end()), argv[2]);
    }
    const std::wstring self = argv[0];
    const auto folder = fs::temp_directory_path() / L"arara-engine-recovery";
    fs::remove_all(folder);
    fs::create_directories(folder);
    const struct { const char* mode; DWORD exit, next; } cases[]{
        {"idle", 12, 11},     {"normal", 12, 11}, {"dashboard", 13, 11}, {"fault", 200, 10}, {"abort", 200, 10},
        {"ui", 200, 10},      {"heap", 200, 10},  {"teardown", 200, 10}, {"refused", 73, 10}, {"exit", 200, 10},
    };
    for (const auto& c : cases) {
        const DWORD exit = Spawn(self, c.mode, folder), next = Spawn(self, "next", folder), after = Spawn(self, "next", folder);
        std::printf("%-9s ended %lu, next opening %lu, then %lu\n", c.mode, exit, next, after);
        std::fflush(stdout);
        CHECK(exit == c.exit && next == c.next && after == 11);
    }
    fs::remove_all(folder);
    std::puts("PASS engine recovery: every failure restarts the app and is told once; normal exits are not failures");
    return 0;
}
