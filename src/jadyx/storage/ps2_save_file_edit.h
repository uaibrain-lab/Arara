// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/storage/ps2_card_export.h"
#include "jadyx/storage/ps2_save_delete.h"
#include "jadyx/storage/ps2_folder_snapshot.h"
#include <openssl/sha.h>
#include <chrono>

namespace Jadyx {
inline std::string Ps2CardRevision(std::span<const std::uint8_t> bytes){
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
inline Ps2CardEditResult CopyPs2SaveBetweenFiles(const std::filesystem::path& root,
    const std::string& source_name,const std::string& destination_name,std::string_view id,std::string_view revision){
    namespace fs=std::filesystem;
    if(!SafePs2CardName(source_name)||!SafePs2CardName(destination_name)||revision.size()!=64||
       CompareStringOrdinal(fs::path(std::u8string(source_name.begin(),source_name.end())).c_str(),-1,fs::path(std::u8string(destination_name.begin(),destination_name.end())).c_str(),-1,TRUE)==CSTR_EQUAL)return {"file"};
    auto source=OpenPs2ExportCard(root,source_name),destination=OpenPs2ExportCard(root,destination_name);
    std::vector<std::uint8_t> from,original;
    if(!ReadPs2CardImage(source,from)||!ReadPs2CardImage(destination,original))return {"busy"};
    if(Ps2CardRevision(from)!=revision)return {"ps2_card_changed"};
    auto edited=original;
    if(auto error=Ps2SaveDelete::CopySave(from,edited,id);!error.empty())return {error};
    const auto new_revision=Ps2CardRevision(edited);
    if(new_revision.empty())return {"disk"};
    const auto stamp=std::chrono::system_clock::now().time_since_epoch().count();
    const auto backup_name=std::string("Arara-Backup-")+std::to_string(stamp)+".ps2";
    const auto backup=root/fs::path(backup_name),temporary=root/(L".arara-card-copy-"+std::to_wstring(stamp)+L".tmp");
    const auto target=root/fs::path(std::u8string(destination_name.begin(),destination_name.end()));
    if(!WritePs2CardImageNew(backup,original))return {"disk"};
    if(!WritePs2CardImageNew(temporary,edited))return {"disk",backup_name};
    destination.reset();
    if(!ReplaceFileFromAppW(target.c_str(),temporary.c_str(),nullptr,0,nullptr,nullptr)){
        std::error_code ec;if(!fs::exists(target,ec)&&!ec)CopyFileFromAppW(backup.c_str(),target.c_str(),TRUE);
        DeleteFileFromAppW(temporary.c_str());return {"disk",backup_name};
    }
    return {{},backup_name,new_revision,0};
}
inline std::string Ps2FolderRevision(std::string_view zip){
    return Ps2CardRevision({reinterpret_cast<const std::uint8_t*>(zip.data()),zip.size()});
}
inline bool Ps2FolderCard(const std::filesystem::path& path){
    const auto attr=Ps2FileAttributes(path);
    return attr!=INVALID_FILE_ATTRIBUTES&&(attr&FILE_ATTRIBUTE_DIRECTORY)&&!(attr&FILE_ATTRIBUTE_REPARSE_POINT)&&IsPs2FolderMarker(path);
}
// Preserve a full, verified backup card before moving a single save root
// out of the live card. Never rewrite the superblock or any other save.
inline Ps2CardEditResult DeletePs2SaveFromFolder(const std::filesystem::path& root,
    std::string_view card_name,std::string_view save_id,std::string_view revision){
    namespace fs=std::filesystem;
    if(!SafePs2CardName(card_name)||!Ps2FolderPath(save_id)||save_id.find('/')!=std::string_view::npos||
       save_id.starts_with("_pcsx2_")||revision.size()!=64||!Ps2ExportDirectory(root))return {"file"};
    const auto card=root/fs::path(std::u8string(card_name.begin(),card_name.end()));
    if(!Ps2FolderCard(card))return {"file"};
    std::string original;
    if(auto error=ExportPs2FolderBackup(card,original);!error.empty())return {error};
    if(Ps2FolderRevision(original)!=revision)return {"ps2_card_changed"};
    const auto snap=Ps2FolderSnapshot::Parse(original);
    if(!snap)return {"ps2_card_format"};
    const auto saves=snap->Saves();
    if(std::find(saves.begin(),saves.end(),save_id)==saves.end())return {"ps2_save_format"};
    const auto stamp=std::chrono::system_clock::now().time_since_epoch().count();
    const auto name=std::string("Arara-Backup-")+std::to_string(stamp)+".ps2";
    const auto backup=root/fs::path(name),tmp=root/(L".arara-folder-backup-"+std::to_wstring(stamp)+L".tmp");
    const auto quarantine=root/(L".arara-folder-delete-"+std::to_wstring(stamp));
    std::error_code ec;
    if(fs::exists(backup,ec)||ec)return {"disk"};
    // The existing restore path validates archive names, metadata and file
    // sizes. Its result is a selectable backup card, not an orphan ZIP.
    std::vector<std::uint8_t> zip(original.begin(),original.end());
    if(!WritePs2CardImageNew(tmp,zip))return {"disk"};
    struct Temp{fs::path path;~Temp(){DeleteFileFromAppW(path.c_str());}} temp{tmp};
    if(auto error=ImportPs2FolderBackup(tmp,root.parent_path(),name+".zip",{});!error.empty())return {error};
    std::string verified;
    if(!Ps2FolderCard(backup)||!ExportPs2FolderBackup(backup,verified).empty()||verified!=original)return {"disk",name};
    std::string latest;
    if(auto error=ExportPs2FolderBackup(card,latest);!error.empty())return {error,name};
    if(latest!=original)return {"ps2_card_changed",name};
    const auto selected=card/fs::path(std::u8string(save_id.begin(),save_id.end()));
    const auto attr=Ps2FileAttributes(selected);
    if(attr==INVALID_FILE_ATTRIBUTES||!(attr&FILE_ATTRIBUTE_DIRECTORY)||(attr&FILE_ATTRIBUTE_REPARSE_POINT))return {"ps2_card_changed",name};
    if(!fs::create_directory(quarantine,ec)||ec)return {"disk",name};
    const auto moved=quarantine/L"save";
    if(!MoveFileFromAppW(selected.c_str(),moved.c_str())){
        fs::remove(quarantine,ec);return {"disk",name};
    }
    // Verify the remaining tree byte-for-byte before discarding the moved
    // directory. The full backup remains available even if cleanup fails.
    std::string edited;
    auto error=ExportPs2FolderBackup(card,edited);
    auto after=error.empty()?Ps2FolderSnapshot::Parse(edited):std::optional<Ps2FolderSnapshot>{};
    std::size_t freed=0,remaining=0;
    const std::string prefix=std::string(save_id)+"/";
    bool valid=after.has_value();
    for(const auto& e:snap->entries){
        if(e.path==save_id||e.path.starts_with(prefix)){freed+=e.data.size();continue;}
        ++remaining;
        const auto* other=after?after->Find(e.path):nullptr;
        if(!other||other->directory!=e.directory||other->data.size()!=e.data.size()||
           !std::equal(e.data.begin(),e.data.end(),other->data.begin()))valid=false;
    }
    if(!valid||after->entries.size()!=remaining){
        if(MoveFileFromAppW(moved.c_str(),selected.c_str()))fs::remove(quarantine,ec);
        return {"disk",name};
    }
    fs::remove_all(quarantine,ec); // backup is already verified and retained
    return {{},name,Ps2FolderRevision(edited),freed};
}
inline Ps2CardEditResult DeletePs2ManagedSave(const std::filesystem::path& root,
    std::string_view card_name,std::string_view save_id,std::string_view revision){
    if(!SafePs2CardName(card_name))return {"file"};
    const auto path=root/std::filesystem::path(std::u8string(card_name.begin(),card_name.end()));
    if(Ps2FolderCard(path))return DeletePs2SaveFromFolder(root,card_name,save_id,revision);
    return DeletePs2SaveFromFile(root,card_name,save_id,revision);
}
} // namespace Jadyx
