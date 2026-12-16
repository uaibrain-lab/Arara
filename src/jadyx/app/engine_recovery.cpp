// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/app/engine_recovery.h"

#include <atomic>
#include <cstdlib>
#include <thread>
#include <windows.h>
#include "jadyx/storage/atomic_file.h"

namespace Jadyx::EngineRecovery {
namespace {
/// For the failing threads' last lines to reach the disk.
constexpr DWORD SettleMs = 900;
/// Longer than everything the recovery waits for; then the failure takes its usual course.
constexpr DWORD HoldMs = 15'000;

// Made by Install and only read afterwards, so a failure needs no allocation and no lock.
HANDLE failed{};
Restart restart_app{};
std::filesystem::path marker; ///< "r<game>" while an engine runs; a failure turns the first letter into 'x'.
std::atomic<HANDLE> open_marker{INVALID_HANDLE_VALUE};

std::atomic<bool> active{}, failing{};

void Recover() {
    WaitForSingleObject(failed, INFINITE);
    // First, so the next opening knows whatever happens here. The file is already open: the failed
    // thread may own the heap's lock, and nothing that allocates would come back.
    if (const HANDLE file = open_marker.load(std::memory_order_acquire); file != INVALID_HANDLE_VALUE) {
        OVERLAPPED at{};
        DWORD written = 0;
        WriteFile(file, "x", 1, &written, &at);
        FlushFileBuffers(file);
    }
    Sleep(SettleMs);
    restart_app();
    TerminateProcess(GetCurrentProcess(), 73);
}
} // namespace

void Install(const std::filesystem::path& folder, Restart restart) {
    if (failed) return;
    marker = folder / L"engine-session";
    restart_app = restart;
    failed = CreateEventExW(nullptr, nullptr, CREATE_EVENT_MANUAL_RESET, EVENT_ALL_ACCESS);
    if (!failed) return;
    std::thread(Recover).detach();
    // An engine that gives up with exit() would take the app along without a word.
    std::atexit([] { if (Fail(0)) Hold(); });
}

Session::Session(const std::string& path) {
    if (!failed) return;
    // Without the marker the restart still works; only its reason is lost.
    if (WriteFileAtomically(marker, "r" + path))
        open_marker.store(CreateFile2(marker.c_str(), GENERIC_WRITE, FILE_SHARE_READ, OPEN_EXISTING, nullptr),
                          std::memory_order_release);
    active.store(true, std::memory_order_release);
}
Session::~Session() {
    active.store(false, std::memory_order_release);
    if (failing.load(std::memory_order_acquire)) return;
    if (const HANDLE file = open_marker.exchange(INVALID_HANDLE_VALUE); file != INVALID_HANDLE_VALUE) CloseHandle(file);
    std::error_code ec;
    if (failed) std::filesystem::remove(marker, ec);
}

bool Fail(unsigned) noexcept {
    // Reported by one thread while another still finds the session open: both are held.
    if (failing.load(std::memory_order_acquire)) return true;
    if (!active.load(std::memory_order_acquire)) return false;
    if (!failing.exchange(true, std::memory_order_acq_rel)) SetEvent(failed);
    return true;
}
void Hold() noexcept { Sleep(HoldMs); }

std::optional<std::string> TakeStopped() {
    if (!failed) return std::nullopt;
    std::error_code ec;
    const auto bytes = ReadWholeFile(marker);
    std::filesystem::remove(marker, ec);
    // 'r' was left by a process closed from the dashboard while playing: not a failure.
    if (!bytes || bytes->size() < 2 || bytes->size() > 4096 || bytes->front() != 'x') return std::nullopt;
    return bytes->substr(1);
}

} // namespace Jadyx::EngineRecovery
