// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Which BIOS the PS2 engine boots with: read and chosen in its global settings.
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include "jadyx/library/engine_settings.h"
#include "jadyx/library/ps2_graphics_settings.h"
#include "jadyx/storage/atomic_file.h"
namespace Jadyx {
inline std::size_t Ps2BiosSettingIndex() {
    for(std::size_t i=0;i<Ps2Rows.size();++i)
        if(std::string_view(Ps2Rows[i].section)=="System"&&std::string_view(Ps2Rows[i].key)=="BiosFile")
            return i;
    return Ps2Rows.size();
}
inline std::string ActivePs2Bios(const std::filesystem::path& root) {
    const auto bytes=ReadWholeFile(root/L"jadyx-ps2.ini");
    const auto index=Ps2BiosSettingIndex();
    if(!bytes||bytes->size()>2u*1024u*1024u||index>=Ps2Rows.size())return {};
    const auto name=ParsePs2Graphics(*bytes).files[index];
    if(!SafePs2Filename(name))return {};
    std::error_code ec;
    const auto file=root/L"bios"/std::filesystem::path(std::u8string(name.begin(),name.end()));
    return std::filesystem::is_regular_file(file,ec)&&!ec?name:std::string{};
}
inline bool ActivateImportedPs2Bios(const std::filesystem::path& root,std::string_view name) {
    const auto index=Ps2BiosSettingIndex();
    if(index>=Ps2Rows.size()||!SafePs2Filename(name))return false;
    const auto config=root/L"jadyx-ps2.ini";
    std::error_code ec;
    const bool exists=std::filesystem::exists(config,ec);
    if(ec)return false;
    const auto bytes=ReadWholeFile(config);
    if((exists&&!bytes)||(bytes&&bytes->size()>2u*1024u*1024u))return false;
    const auto updated=UpdateGlobalPs2File(bytes.value_or(""),index,name);
    return WriteFileAtomically(config,updated)&&ActivePs2Bios(root)==name;
}
} // namespace Jadyx
