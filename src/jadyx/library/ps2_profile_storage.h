// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/library/ps2_performance_defaults.h"
#include "jadyx/settings/uwp_system_settings.h"
#include "jadyx/storage/atomic_file.h"
#include <openssl/sha.h>
#include <winrt/Windows.Storage.h>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <system_error>
#include <string_view>

namespace Jadyx {
inline std::filesystem::path Ps2LocalRoot() {
    const auto folder = winrt::Windows::Storage::ApplicationData::Current().LocalFolder();
    return std::filesystem::path{folder.Path().c_str()};
}
inline std::filesystem::path Ps2GlobalSettingsPath() { return Ps2LocalRoot() / L"jadyx-ps2.ini"; }
// Stable logical library path, including the storage authorization token when
// applicable. Hashing avoids using user-supplied names as directory paths.
inline std::filesystem::path Ps2GameSettingsPath(std::string_view launch_path) {
    unsigned char digest[SHA256_DIGEST_LENGTH]{};
    SHA256(reinterpret_cast<const unsigned char*>(launch_path.data()), launch_path.size(), digest);
    constexpr char hex[]="0123456789abcdef";
    std::string name;
    for (const auto b:digest) { name+=hex[b>>4]; name+=hex[b&15]; }
    return Ps2LocalRoot() / L"jadyx-ps2-profiles" / (name+".ini");
}
inline Ps2GraphicsSettings ReadPs2Settings(const std::filesystem::path& path) {
    // Missing profiles inherit defaults. An existing but unreadable profile
    // must never be treated as empty: editing it would overwrite user settings.
    std::error_code ec;
    const auto status = std::filesystem::status(path, ec);
    if (ec == std::errc::no_such_file_or_directory ||
        (!ec && status.type() == std::filesystem::file_type::not_found)) return {};
    if (ec || !std::filesystem::is_regular_file(status))
        throw std::runtime_error("PS2 profile status unavailable");
    std::ifstream in{path, std::ios::binary};
    if (!in) throw std::runtime_error("PS2 profile open failed");
    std::string bytes;
    char buffer[4096];
    constexpr std::size_t MaxProfileBytes=2u*1024u*1024u;
    while (in.read(buffer, sizeof(buffer)) || in.gcount() != 0) {
        const auto count=static_cast<std::size_t>(in.gcount());
        if(count>MaxProfileBytes-bytes.size()) throw std::runtime_error("PS2 profile exceeds size limit");
        bytes.append(buffer,count);
    }
    if (in.bad() || !in.eof()) throw std::runtime_error("PS2 profile read failed");
    return ParsePs2Graphics(bytes);
}
inline Ps2GraphicsSettings ReadGlobalPs2EffectiveSettings() {
    return ApplyPs2InitialChoices(ReadPs2Settings(Ps2GlobalSettingsPath()));
}
// Left by "save state and exit": the next launch of this game goes back to that state, once. A state
// that does not open must not keep the game from starting, so it is removed before it is used.
inline std::filesystem::path Ps2ResumeMarkPath(std::string_view path) {
    auto mark = Ps2GameSettingsPath(path);
    mark += L".resume";
    return mark;
}
// 0 starts the game normally, 1 goes back to the state saved on exit, 2 to the automatic one: the
// player left to the console's home and the app was closed there.
inline int TakePs2ResumeMark(std::string_view path) {
    const auto mark = Ps2ResumeMarkPath(path);
    const auto what = ReadWholeFile(mark);
    std::error_code ec;
    if (!std::filesystem::remove(mark, ec) || ec) return 0;
    return what && *what == "2" ? 2 : 1;
}
inline std::filesystem::path Ps2SessionSettingsPath() { return Ps2LocalRoot() / L"jadyx-ps2-session.ini"; }
inline bool PreparePs2SessionSettings(std::string_view path, bool& resume) {
    auto effective = MergePs2Settings(ReadGlobalPs2EffectiveSettings(),ReadPs2Settings(Ps2GameSettingsPath(path)));
    const auto preferences = LoadSystemSettings();
    ApplyPs2PerformanceDefaults(effective, preferences.show_performance_stats, OverlayMask(preferences.stats));
    resume = false;
    for (std::size_t k=0; k<Ps2Rows.size(); ++k)
        if (Ps2Rows[k].page == Ps2Page::Saves && std::string_view(Ps2Rows[k].key) == "ResumeOnBoot")
            resume = effective.values[k] == 1;
    return WriteFileAtomically(Ps2SessionSettingsPath(), SerializePs2Graphics(effective));
}
} // namespace Jadyx
