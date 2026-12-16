// SPDX-License-Identifier: GPL-3.0-or-later
// XStation ABI v1 layout: source/uwp_host.h, GPL-2.0-or-later.
// Source reference: uaibrain-lab/XStation-UWPtest, main at 15a9b07c0ac02fa0451af4c69fdda216717898d6.
#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace Arara::PS4 {
struct Pad {
    std::uint32_t buttons;
    std::uint8_t left_x, left_y, right_x, right_y, l2, r2, connected, reserved;
};
struct Host {
    std::uint32_t size, version;
    void* context;
    void (*extent)(void*, std::uint32_t*, std::uint32_t*);
    std::int32_t (*attach_swapchain)(void*, void*);
    void (*read_input)(void*, Pad*);
    int (*closed)(void*);
};
static_assert(sizeof(Pad) == 12);
static_assert(sizeof(void*) != 8 || sizeof(Host) == 48);
static_assert(sizeof(void*) != 8 || offsetof(Host, closed) == 40);

struct Title {
    std::string_view id, name, dll;
    bool supported_abi;
};
inline constexpr Title Titles[] = {
    {"CUSA08344", "Detroit: Become Human", "tlou-uwp-runtime.dll", true},
    {"CUSA00552", "The Last of Us Remastered", "tlou-uwp-runtime.dll", false},
    {"CUSA07408", "God of War", "tlou-uwp-runtime.dll", false},
    {"CUSA02343", "Uncharted: The Nathan Drake Collection", "tlou-uwp-runtime.dll", false},
    {"CUSA00900", "Bloodborne", "bb-uwp-runtime.dll", false},
};
inline const Title* FindTitle(std::string_view id) {
    for (const auto& title : Titles) if (title.id == id) return &title;
    return nullptr;
}
enum class Error { Ok, UnknownTitle, NotEnabled, MissingRuntime, MissingDriver,
    MissingBoot, MissingContent, MissingGameData, MissingIcd, MissingExport,
    WrongAbi, BadHost, BadPaths, AlreadyStarted, BadInitialization };
inline Error Preflight(std::string_view id, const std::filesystem::path& stage,
                       const std::filesystem::path& game,
                       const std::filesystem::path& local, bool local_icd = false) {
    const auto* title = FindTitle(id);
    if (!title) return Error::UnknownTitle;
    if (!title->supported_abi) return Error::NotEnabled;
    if (stage.empty() || game.empty() || local.empty()) return Error::BadPaths;
    const auto engine = stage / "Engines" / std::string(title->id);
    std::error_code ec;
    auto file = [&](const auto& path) {
        ec.clear(); return std::filesystem::is_regular_file(path, ec) && !ec;
    };
    if (!file(engine / std::string(title->dll))) return Error::MissingRuntime;
    if (!file(engine / "vulkan_dzn.dll")) return Error::MissingDriver;
    if (!file(game / "GameBoot" / "boot-linked.bin")) return Error::MissingBoot;
    if (!file(game / "GameBoot" / "content.bin")) return Error::MissingContent;
    if (!std::filesystem::is_directory(game / "GameData", ec) || ec)
        return Error::MissingGameData;
    if (!file((local_icd ? local : game) / "dzn_icd.x86_64.json"))
        return Error::MissingIcd;
    return Error::Ok;
}
#if defined(_MSC_VER)
#define ARARA_PS4_CALL __cdecl
#else
#define ARARA_PS4_CALL
#endif
using Symbol = void (ARARA_PS4_CALL*)();
using Resolve = Symbol (*)(void*, const char*);
using Version = std::uint32_t (ARARA_PS4_CALL*)();
using Initialize = std::uint32_t (ARARA_PS4_CALL*)();
using Play = int (ARARA_PS4_CALL*)(const char*, const char*, const Host*, int);
#undef ARARA_PS4_CALL

struct Api {
    Initialize initialize{};
    Play play{};
};
inline Error BindDetroit(void* module, Resolve resolve, Api& api) {
    api = {};
    if (!module || !resolve) return Error::MissingExport;
    auto version = reinterpret_cast<Version>(resolve(module, "tlou_uwp_abi_version"));
    auto init = reinterpret_cast<Initialize>(resolve(module, "tlou_uwp_initialize"));
    auto play = reinterpret_cast<Play>(resolve(module, "tlou_uwp_run_game"));
    if (!version || !init || !play) return Error::MissingExport;
    if (version() != 1) return Error::WrongAbi;
    api = {init, play};
    return Error::Ok;
}
struct Result { Error error; int runtime_code; };

// ONLY in a dedicated, disposable worker process, never inside the hub.
// The current runtime modifies process-global state and starts persistent threads.
// Keep the loaded module and callbacks alive until process termination.
// Do not call FreeLibrary or restart the guest after return.
class WorkerRun {
public:
    Result Run(const Api& api, const std::string& local, const std::string& game,
               const Host& host) {
        if (!api.initialize || !api.play) return {Error::MissingExport, 0};
        if (host.size != sizeof(Host) || host.version != 1 || !host.context ||
            !host.extent || !host.attach_swapchain || !host.read_input || !host.closed)
            return {Error::BadHost, 0};
        auto valid = [](const std::string& p) {
            return !p.empty() && p.size() <= 30000 && p.find('\0') == std::string::npos;
        };
        if (!valid(local) || !valid(game)) return {Error::BadPaths, 0};
        if (started_.exchange(true)) return {Error::AlreadyStarted, 0};
        const auto offset = api.initialize();
        if (offset < 0x1480 || offset >= 0x1680 || offset % 8)
            return {Error::BadInitialization, 0};
        return {Error::Ok, api.play(local.c_str(), game.c_str(), &host, 0)};
    }
private:
    // One launch per disposable process, even across WorkerRun instances.
    inline static std::atomic<bool> started_{false};
};
} // namespace Arara::PS4
