// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/library/ps2_profile_storage.h"

namespace Jadyx {
inline std::vector<std::string> Ps2LocalFiles(bool bios) {
    const auto dir = Ps2GlobalSettingsPath().parent_path() / (bios ? L"bios" : L"memcards");
    std::vector<std::string> result;
    std::error_code ec;
    for (std::filesystem::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code entry_ec;
        const bool regular = it->is_regular_file(entry_ec);
        if (entry_ec) continue;
        const bool folder_card = !bios && !regular && it->is_directory(entry_ec) && !entry_ec &&
            std::filesystem::is_regular_file(it->path() / L"_pcsx2_superblock", entry_ec) && !entry_ec;
        if (!regular && !folder_card) continue;
        const auto encoded = it->path().filename().u8string();
        const std::string filename(encoded.begin(),encoded.end());
        auto ext = it->path().extension().wstring();
        std::transform(ext.begin(),ext.end(),ext.begin(),[](wchar_t ch){return ch>=L'A'&&ch<=L'Z'?ch+32:ch;});
        const bool card_extension = ext==L".ps2" || ext==L".mcr" || ext==L".mcd" || ext==L".bin" || ext==L".mc2";
        bool valid_card = folder_card;
        if (!bios && regular && card_extension) {
            // The sizes a memory card has: anything else there is not one.
            const auto size = it->file_size(entry_ec);
            valid_card = !entry_ec && (size==131072 || size==8388608 || size==16777216 ||
                size==33554432 || size==67108864 || size==8650752 || size==17301504 ||
                size==34603008 || size==69206016);
        }
        if (SafePs2Filename(filename) && (bios ? ext==L".bin"||ext==L".rom" : valid_card))
            result.push_back(filename);
    }
    std::sort(result.begin(),result.end());
    return result;
}
} // namespace Jadyx
