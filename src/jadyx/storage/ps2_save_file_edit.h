// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/storage/ps2_card_export.h"
#include "jadyx/storage/ps2_save_delete.h"
#include <openssl/sha.h>
#include <chrono>

namespace Jadyx {
inline std::string Ps2CardRevision(const std::vector<std::uint8_t>& bytes){
    std::array<unsigned char,SHA256_DIGEST_LENGTH> hash{};
    if(!SHA256(bytes.data(),bytes.size(),hash.data()))return {};
    constexpr char digits[]="0123456789abcdef";
    std::string out;out.reserve(hash.size()*2);
    for(auto n:hash){out+=digits[n>>4];out+=digits[n&15];}
    return out;
}
inline bool ReadPs2CardImage(const std::shared_ptr<Ps2CardReader>& card,std::vector<std::uint8_t>& data){
    if(!card||card->size<8388608||!Ps2CardSize(card->size))return false;
    data.resize(card->size);
    LARGE_INTEGER zero{};
    if(!SetFilePointerEx(card->handle,zero,nullptr,FILE_BEGIN))return false;
    for(std::size_t at=0;at<data.size();){
        DWORD n{};const auto count=static_cast<DWORD>(std::min<std::size_t>(65536,data.size()-at));
        if(!ReadFile(card->handle,data.data()+at,count,&n,nullptr)||n!=count)return false;
        at+=n;
    }
    return true;
}
inline bool WritePs2CardImageNew(const std::filesystem::path& file,const std::vector<std::uint8_t>& data){
    HANDLE h=CreateFileFromAppW(file.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE)return false;
    bool ok=true;
    for(std::size_t at=0;ok&&at<data.size();){
        DWORD n{};const auto count=static_cast<DWORD>(std::min<std::size_t>(65536,data.size()-at));
        ok=WriteFile(h,data.data()+at,count,&n,nullptr)&&n==count;
        at+=n;
    }
    ok=ok&&FlushFileBuffers(h);CloseHandle(h);
    if(!ok)DeleteFileFromAppW(file.c_str());
    return ok;
}
struct Ps2CardEditResult{
    std::string error,backup,revision;
    std::size_t freed{};
};
// Caller holds the portal/local-operation admission lock for this entire call.
// Source card is locked against writes and deletion while inspecting and staging.
// The replacement uses the UWP-aware Windows API; an independently flushed
// original backup is retained even if Windows reports an interrupted replacement.
inline Ps2CardEditResult DeletePs2SaveFromFile(const std::filesystem::path& root,
    std::string_view card_name,std::string_view save_id,std::string_view revision){
    namespace fs=std::filesystem;
    if(!SafePs2CardName(card_name)||revision.size()!=64)return {"file"};
    auto source=OpenPs2ExportCard(root,card_name);
    std::vector<std::uint8_t> original;
    if(!ReadPs2CardImage(source,original))return {"busy"};
    if(Ps2CardRevision(original)!=revision)return {"ps2_card_changed"};
    auto edited=original;
    const auto changed=Ps2SaveDelete::Apply(edited,save_id);
    if(!changed.error.empty())return {changed.error};
    const auto after=Ps2SaveDelete::Inspect(edited);
    if(!after.error.empty()||after.saves!=changed.saves)return {"ps2_card_fat"};
    const auto new_revision=Ps2CardRevision(edited);
    if(new_revision.empty())return {"disk"};
    const auto stamp=std::chrono::system_clock::now().time_since_epoch().count();
    const auto name=std::string("Arara-Backup-")+std::to_string(stamp)+".ps2";
    const fs::path backup=root/fs::path{name},temporary=root/fs::path{L".arara-card-edit-"+std::to_wstring(stamp)+L".tmp"};
    const fs::path target=root/fs::path{std::u8string(card_name.begin(),card_name.end())};
    if(!WritePs2CardImageNew(backup,original))return {"disk"};
    if(!WritePs2CardImageNew(temporary,edited))return {"disk",name};
    // Release our own deny-delete handle only at publication. Admission still
    // prevents another emulator launch, upload, or local card operation.
    source.reset();
    if(!ReplaceFileFromAppW(target.c_str(),temporary.c_str(),nullptr,0,nullptr,nullptr)){
        std::error_code ec;
        if(!fs::exists(target,ec)&&!ec)CopyFileFromAppW(backup.c_str(),target.c_str(),TRUE);
        DeleteFileFromAppW(temporary.c_str());
        return {"disk",name};
    }
    // The original filename remains selected in every global/game profile.
    return {{},name,new_revision,changed.freed};
}
} // namespace Jadyx
