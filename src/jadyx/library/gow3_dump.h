// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string_view>
#include <vector>

namespace Jadyx {
// Only known GoW III Remastered title IDs from the motor's prepare_game.cpp.
// A title match is catalog identification, not a guarantee of a valid dump.
inline bool IsGow3TitleSfo(const std::vector<unsigned char>& bytes) {
    const auto n = bytes.size();
    if (n < 20 || n > 65536 || bytes[0] != 0 || bytes[1] != 'P' ||
        bytes[2] != 'S' || bytes[3] != 'F') return false;
    const auto le16 = [&](std::size_t i) {
        return std::uint32_t(bytes[i]) | (std::uint32_t(bytes[i+1]) << 8);
    };
    const auto le32 = [&](std::size_t i) {
        return le16(i) | (le16(i+2) << 16);
    };
    const std::size_t keys = le32(8), data = le32(12), count = le32(16);
    if (keys < 20 || keys > data || data > n || count > (keys-20)/16) return false;
    for (std::size_t i = 0; i < count; ++i) {
        const auto e = 20 + i*16;
        const std::size_t ko = le16(e), length = le32(e+4), capacity = le32(e+8);
        const std::size_t offset = le32(e+12);
        if (ko >= data-keys || offset > n-data || capacity > n-data-offset ||
            length > capacity) return false;
        const std::string_view key(reinterpret_cast<const char*>(bytes.data()+keys+ko),
                                   data-keys-ko);
        const auto zero = key.find('\0');
        if (zero == std::string_view::npos) return false;
        if (key.substr(0,zero) != "TITLE_ID") continue;
        if (le16(e+2) != 0x0204 || length != 10 || bytes[data+offset+9] != 0)
            return false;
        const std::string_view id(reinterpret_cast<const char*>(bytes.data()+data+offset),9);
        return id == "CUSA01623" || id == "CUSA01715" || id == "CUSA01720";
    }
    return false;
}

inline bool IsGow3Dump(const std::filesystem::path& eboot) {
    const auto root = eboot.parent_path();
    std::error_code ec;
    for (const auto* folder : {L"sce_sys", L"sce_module"}) {
        const auto status = std::filesystem::symlink_status(root / folder, ec);
        if (ec || !std::filesystem::is_directory(status) ||
            std::filesystem::is_symlink(status)) return false;
    }
    const auto sfo = root / L"sce_sys" / L"param.sfo";
    const std::array files{eboot, sfo, root / L"sce_module" / L"libc.prx",
                           root / L"sce_module" / L"libSceFios2.prx"};
    for (const auto& file : files) {
        const auto status = std::filesystem::symlink_status(file, ec);
        if (ec || !std::filesystem::is_regular_file(status) ||
            std::filesystem::is_symlink(status)) return false;
        const auto size = std::filesystem::file_size(file, ec);
        if (ec || !size) return false;
    }
    const auto size = std::filesystem::file_size(sfo, ec);
    if (ec || size < 20 || size > 65536) return false;
    std::vector<unsigned char> bytes(static_cast<std::size_t>(size));
    std::ifstream in{sfo, std::ios::binary};
    if (!in.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(size)))
        return false;
    return IsGow3TitleSfo(bytes);
}
} // namespace Jadyx
