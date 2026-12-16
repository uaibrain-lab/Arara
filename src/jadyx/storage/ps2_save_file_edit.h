// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/storage/ps2_card_export.h"
#include "jadyx/storage/atomic_file.h"
#include "jadyx/storage/ps2_save_delete.h"
#include "jadyx/storage/ps2_folder_snapshot.h"
#include "jadyx/storage/ps2_folder_tree.h"
#include "jadyx/storage/ps2_card_removal_policy.h"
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
inline bool ReadPs2CardImage(const std::shared_ptr<Ps2CardReader>& card,std::vector<std::uint8_t>& data,bool include_ps1=false){
    if(!card||(!include_ps1&&card->size<8388608)||!Ps2CardSize(card->size))return false;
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
// Whole-card removal is reversible: move the original, unmodified card to
// a unique off-list directory. No recursive deletion of user data.
inline bool Ps2CardCanArchive(const std::filesystem::path& local,std::string_view name){
    namespace fs=std::filesystem;
    if(Ps2CardRemovalReserved(name)||!Ps2ExportDirectory(local))return false;
    auto absent=[](const std::error_code& ec){return ec==std::errc::no_such_file_or_directory;};
    auto check=[&](const fs::path& path){
        std::error_code ec;const auto status=fs::symlink_status(path,ec);
        if(absent(ec)||(!ec&&status.type()==fs::file_type::not_found))return true;
        if(ec||!fs::is_regular_file(status))return false;
        const auto attr=Ps2FileAttributes(path);
        if(attr==INVALID_FILE_ATTRIBUTES||(attr&FILE_ATTRIBUTE_REPARSE_POINT))return false;
        if(fs::file_size(path,ec)>2*1024*1024||ec)return false;
        const auto config=ReadWholeFile(path);
        return config&&config->size()<=2*1024*1024&&!Ps2CardConfigMayReference(*config,name);
    };
    for(const auto* file:{L"jadyx-ps2.ini",L"jadyx-ps2-session.ini"})
        if(!check(local/file))return false;
    std::size_t visited=0;
    for(const auto* dir:{L"jadyx-ps2-profiles",L"inis",L"gamesettings",L"sstates"}){
        const auto folder=local/dir;std::error_code ec;
        const auto status=fs::symlink_status(folder,ec);
        if(absent(ec)||(!ec&&status.type()==fs::file_type::not_found))continue;
        if(ec||!Ps2ExportDirectory(folder))return false;
        const bool states=std::wstring_view(dir)==L"sstates";
        for(fs::recursive_directory_iterator it(folder,ec),end;!ec&&it!=end;it.increment(ec)){
            if(++visited>4096)return false;
            const auto attr=Ps2FileAttributes(it->path());
            if(attr==INVALID_FILE_ATTRIBUTES||(attr&FILE_ATTRIBUTE_REPARSE_POINT))return false;
            if(attr&FILE_ATTRIBUTE_DIRECTORY)continue;
            // Native states do not expose a reliable per-card association.
            // Refuse removal while such a state exists rather than orphan it.
            if(states)return false;
            if(Ps2CardLower(it->path().extension().string())==".ini"&&!check(it->path()))return false;
        }
        if(ec)return false;
    }
    return true;
}
inline Ps2CardEditResult ArchivePs2Card(const std::filesystem::path& root,
        std::string_view name,std::string_view revision){
    namespace fs=std::filesystem;
    if(!SafePs2CardName(name)||revision.size()!=64||!Ps2ExportDirectory(root))return {"file"};
    if(!Ps2CardCanArchive(root.parent_path(),name))return {"ps2_card_in_use"};
    const auto target=root/fs::path(std::u8string(name.begin(),name.end()));
    std::shared_ptr<Ps2CardReader> source;std::string zip;std::vector<std::uint8_t> bytes;
    const bool folder=Ps2FolderCard(target);
    if(folder){
        if(auto error=ExportPs2FolderBackup(target,zip);!error.empty())return {error};
        if(Ps2FolderRevision(zip)!=revision)return {"ps2_card_changed"};
    }else{
        source=OpenPs2ExportCard(root,name);
        if(!ReadPs2CardImage(source,bytes,true))return {"busy"};
        if(Ps2CardRevision(bytes)!=revision)return {"ps2_card_changed"};
    }
    std::error_code ec;const auto backups=root/L".arara-backups";
    fs::create_directories(backups,ec);
    if(ec||!Ps2ExportDirectory(backups))return {"disk"};
    const auto archive_name="removed-"+std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
    const auto archive=backups/fs::path(archive_name);
    if(!fs::create_directory(archive,ec)||ec)return {"disk"};
    if(folder){
        std::string latest;
        if(auto error=ExportPs2FolderBackup(target,latest);!error.empty()||latest!=zip){
            fs::remove(archive,ec);return {"ps2_card_changed"};
        }
    }
    source.reset();
    if(!MoveFileFromAppW(target.c_str(),(archive/target.filename()).c_str())){
        fs::remove(archive,ec);return {"disk"};
    }
    return {{},std::string(".arara-backups/")+archive_name+"/"+std::string(name),{},0};
}
// Import into the selected card, not a new library entry. Never overwrite a
// stale card; stage the verified image and keep the previous image off-list.
inline std::string ReplacePs2CardWithImportedSaves(const std::filesystem::path& root,
        const std::filesystem::path& upload,std::string name,std::string_view revision,std::stop_token stop){
    namespace fs=std::filesystem;
    const bool folder=name.ends_with(".zip");
    if(folder)name.resize(name.size()-4);
    if(!SafePs2CardName(name)||revision.size()!=64||!Ps2ExportDirectory(root))return "file";
    const auto target=root/fs::path(std::u8string(name.begin(),name.end()));
    if(stop.stop_requested())return "interrupted";
    std::error_code ec;
    const auto length=fs::file_size(upload,ec);
    if(ec||!length||length>72ull*1024*1024)return "file";
    const auto payload=ReadWholeFile(upload);
    if(!payload||payload->size()!=length)return "disk";
    const auto stamp=std::chrono::system_clock::now().time_since_epoch().count();
    const auto backups=root/L".arara-backups";
    fs::create_directories(backups,ec);
    if(ec||!Ps2ExportDirectory(backups))return "disk";
    const auto backup=backups/(std::to_wstring(stamp)+L"-"+target.filename().wstring());
    if(folder){
        if(!Ps2FolderCard(target))return "file";
        std::string original;
        if(auto error=ExportPs2FolderBackup(target,original);!error.empty())return error;
        if(Ps2FolderRevision(original)!=revision){
            // Retry after a lost acknowledgement only if the complete snapshots match.
            const auto a=Ps2FolderSnapshot::Parse(original),b=Ps2FolderSnapshot::Parse(*payload);
            if(a&&b&&a->entries.size()==b->entries.size()&&std::all_of(a->entries.begin(),a->entries.end(),[&](const auto& entry){
                const auto* other=b->Find(entry.path);
                return other&&entry.directory==other->directory&&std::equal(entry.data.begin(),entry.data.end(),other->data.begin(),other->data.end());
            }))return {};
            return "ps2_card_changed";
        }
        const auto before=Ps2FolderSnapshot::Parse(original),after=Ps2FolderSnapshot::Parse(*payload);
        if(!before||!after||after->Saves().size()<=before->Saves().size())return "ps2_save_format";
        for(const auto& entry:before->entries){
            const auto* other=after->Find(entry.path);
            if(!other||entry.directory!=other->directory)return "ps2_save_format";
            if(entry.path=="_pcsx2_superblock"&&entry.data.empty())continue;
            if(!std::equal(entry.data.begin(),entry.data.end(),other->data.begin(),other->data.end()))return "ps2_save_format";
        }
        const auto stage=backups/(L".stage-"+std::to_wstring(stamp));
        if(!fs::create_directory(stage,ec)||ec)return "disk";
        struct Cleanup{fs::path p;~Cleanup(){std::error_code e;fs::remove_all(p,e);}} cleanup{stage};
        if(auto error=ImportPs2FolderBackup(upload,stage,name+".zip",stop);!error.empty())return error;
        const auto candidate=stage/L"memcards"/target.filename();
        if(!Ps2FolderCard(candidate))return "disk";
        std::string latest;
        if(auto error=ExportPs2FolderBackup(target,latest);!error.empty())return error;
        if(latest!=original)return "ps2_card_changed";
        if(stop.stop_requested())return "interrupted";
        if(!MoveFileFromAppW(target.c_str(),backup.c_str()))return "disk";
        if(!MoveFileFromAppW(candidate.c_str(),target.c_str())){
            MoveFileFromAppW(backup.c_str(),target.c_str());return "disk";
        }
        return {};
    }
    auto source=OpenPs2ExportCard(root,name);
    std::vector<std::uint8_t> original;
    if(!ReadPs2CardImage(source,original))return "busy";
    if(original.size()!=payload->size())return "ps2_card_format";
    std::vector<std::uint8_t> edited(payload->begin(),payload->end());
    if(!Ps2SaveDelete::HasCleanJournal(edited))return "ps2_card_journal";
    if(original==edited)return {};
    if(Ps2CardRevision(original)!=revision)return "ps2_card_changed";
    if(auto error=Ps2SaveDelete::VerifyImportedSaves(original,edited);!error.empty())return error;
    const bool blank=std::all_of(original.begin(),original.end(),[](auto byte){return byte==255;});
    if(!blank){
        if(!Ps2SaveDelete::HasCleanJournal(original))return "ps2_card_journal";
        // Importing a save never needs to rewrite the original superblock or
        // recovery blocks. Check the geometry and both blocks byte-for-byte.
        const auto word=[&](std::size_t at){return std::uint32_t(original[at])|
            (std::uint32_t(original[at+1])<<8)|(std::uint32_t(original[at+2])<<16)|
            (std::uint32_t(original[at+3])<<24);};
        const auto clusters=word(48);
        const auto stride=original.size()==std::uint64_t(clusters)*1056?528u:512u;
        const auto erase=std::uint32_t(original[44])|(std::uint32_t(original[45])<<8);
        if(!std::equal(original.begin(),original.begin()+stride,edited.begin()))return "ps2_card_format";
        for(auto at:{64u,68u}){
            const auto first=std::uint64_t(word(at))*erase*stride;
            const auto last=first+std::uint64_t(erase)*stride;
            if(last>original.size()||!std::equal(original.begin()+first,original.begin()+last,edited.begin()+first))
                return "ps2_card_journal";
        }
    }
    if(stop.stop_requested())return "interrupted";
    const auto tmp=backups/(L".edit-"+std::to_wstring(stamp)+L".tmp");
    if(!WritePs2CardImageNew(backup,original))return "disk";
    if(!WritePs2CardImageNew(tmp,edited))return "disk";
    source.reset();
    if(stop.stop_requested()){DeleteFileFromAppW(tmp.c_str());return "interrupted";}
    if(!ReplaceFileFromAppW(target.c_str(),tmp.c_str(),nullptr,0,nullptr,nullptr)){
        if(!fs::exists(target,ec)&&!ec)CopyFileFromAppW(backup.c_str(),target.c_str(),TRUE);
        DeleteFileFromAppW(tmp.c_str());return "disk";
    }
    return {};
}
inline Ps2CardEditResult DeletePs2ManagedSave(const std::filesystem::path& root,
    std::string_view card_name,std::string_view save_id,std::string_view revision){
    if(!SafePs2CardName(card_name))return {"file"};
    const auto path=root/std::filesystem::path(std::u8string(card_name.begin(),card_name.end()));
    if(Ps2FolderCard(path))return DeletePs2SaveFromFolder(root,card_name,save_id,revision);
    return DeletePs2SaveFromFile(root,card_name,save_id,revision);
}
inline std::filesystem::path Ps2Utf8Path(std::string_view s){return std::filesystem::path(std::u8string(s.begin(),s.end()));}
inline std::vector<Ps2FolderTreeEntry> Ps2SnapshotEntries(const Ps2FolderSnapshot& snapshot){
    std::vector<Ps2FolderTreeEntry> out;out.reserve(snapshot.entries.size());
    for(const auto& e:snapshot.entries)out.push_back({e.path,{e.data.begin(),e.data.end()},e.directory});
    return out;
}
// All calls are made under the same exclusive portal/local-operation gate.
inline Ps2CardEditResult CopyPs2ManagedSave(const std::filesystem::path& root,
    const std::string& source_name,const std::string& destination_name,std::string_view id,std::string_view revision){
    namespace fs=std::filesystem;
    if(!SafePs2CardName(source_name)||!SafePs2CardName(destination_name)||revision.size()!=64||!Ps2ExportDirectory(root)||
       CompareStringOrdinal(Ps2Utf8Path(source_name).c_str(),-1,Ps2Utf8Path(destination_name).c_str(),-1,TRUE)==CSTR_EQUAL)return {"file"};
    const auto source_path=root/Ps2Utf8Path(source_name),target=root/Ps2Utf8Path(destination_name);
    const bool source_folder=Ps2FolderCard(source_path),destination_folder=Ps2FolderCard(target);
    if(!source_folder&&!destination_folder)return CopyPs2SaveBetweenFiles(root,source_name,destination_name,id,revision);
    Ps2SaveDelete::Tree tree;
    std::string source_zip;
    std::shared_ptr<Ps2CardReader> source;
    if(source_folder){
        if(auto e=ExportPs2FolderBackup(source_path,source_zip);!e.empty())return {e};
        if(Ps2FolderRevision(source_zip)!=revision)return {"ps2_card_changed"};
        if(!ValidatePs2FolderMetadata(source_path))return {"ps2_save_format"};
        auto snapshot=Ps2FolderSnapshot::Parse(source_zip);if(!snapshot)return {"ps2_card_format"};
        if(auto e=Ps2FolderToTree(Ps2SnapshotEntries(*snapshot),id,tree);!e.empty())return {e};
    }else{
        source=OpenPs2ExportCard(root,source_name);std::vector<std::uint8_t> image;
        if(!ReadPs2CardImage(source,image))return {"busy"};
        if(Ps2CardRevision(image)!=revision)return {"ps2_card_changed"};
        if(auto e=Ps2SaveDelete::ExportTree(image,id,tree);!e.empty())return {e};
    }
    const auto source_unchanged=[&]{
        if(!source_folder)return true; // deny-write handle remains open
        std::string latest;
        return ExportPs2FolderBackup(source_path,latest).empty()&&latest==source_zip;
    };
    const auto stamp=std::chrono::system_clock::now().time_since_epoch().count();
    const auto backup_name=std::string("Arara-Backup-")+std::to_string(stamp)+".ps2";
    const auto backup=root/Ps2Utf8Path(backup_name);
    if(!destination_folder){
        auto dest=OpenPs2ExportCard(root,destination_name);std::vector<std::uint8_t> original;
        if(!ReadPs2CardImage(dest,original))return {"busy"};
        auto edited=original;if(auto e=Ps2SaveDelete::ImportTree(edited,tree);!e.empty())return {e};
        const auto hash=Ps2CardRevision(edited);if(hash.empty())return {"disk"};
        if(!source_unchanged())return {"ps2_card_changed"};
        const auto temp=root/(L".arara-card-copy-"+std::to_wstring(stamp)+L".tmp");
        if(!WritePs2CardImageNew(backup,original))return {"disk"};
        if(!WritePs2CardImageNew(temp,edited))return {"disk",backup_name};
        dest.reset();
        if(!ReplaceFileFromAppW(target.c_str(),temp.c_str(),nullptr,0,nullptr,nullptr)){
            std::error_code ec;if(!fs::exists(target,ec)&&!ec)CopyFileFromAppW(backup.c_str(),target.c_str(),TRUE);
            DeleteFileFromAppW(temp.c_str());return {"disk",backup_name};
        }
        return {{},backup_name,hash,0};
    }
    std::string original;if(auto e=ExportPs2FolderBackup(target,original);!e.empty())return {e};
    if(!ValidatePs2FolderMetadata(target))return {"ps2_card_format"};
    const auto before=Ps2FolderSnapshot::Parse(original);if(!before)return {"ps2_card_format"};
    const auto marker=before->Find("_pcsx2_superblock");
    if(!marker||marker->data.size()!=8192)return {"ps2_card_format"}; // first format with the emulator
    const auto capacity=std::uint32_t(marker->data[56])|(std::uint32_t(marker->data[57])<<8)|(std::uint32_t(marker->data[58])<<16)|(std::uint32_t(marker->data[59])<<24);
    const auto destination_entries=Ps2SnapshotEntries(*before);
    const auto roots=before->Saves();
    const auto n=Ps2SaveDelete::TreeName(tree);
    const auto final_path=target/Ps2Utf8Path(n);
    std::vector<Ps2FolderTreeEntry> incoming;
    if(auto e=Ps2TreeToFolder(tree,incoming);!e.empty())return {e};
    std::size_t used=(roots.size()+3)/2;
    for(const auto& e:before->entries)if(!e.directory&&e.path.find('/')==std::string::npos&&!e.path.starts_with("_pcsx2_"))return {"ps2_card_format"};
    for(const auto& existing:roots){
        if(CompareStringOrdinal(Ps2Utf8Path(existing).c_str(),-1,Ps2Utf8Path(n).c_str(),-1,TRUE)==CSTR_EQUAL)return {"ps2_save_exists"};
        Ps2SaveDelete::Tree other;
        if(auto e=Ps2FolderToTree(destination_entries,existing,other);!e.empty())return {e};
        used+=Ps2SaveDelete::TreeClusters(other);
    }
    if(used+Ps2SaveDelete::TreeClusters(tree)+16>capacity)return {"ps2_card_full"};
    if(before->entries.size()+incoming.size()>4096)return {"ps2_card_full"};
    std::size_t bytes=0;for(const auto& e:before->entries)bytes+=e.data.size();
    for(const auto& e:incoming)bytes+=e.bytes.size();
    if(bytes>Ps2FolderBackupLimit)return {"ps2_card_full"};
    std::error_code ec;
    if(fs::exists(final_path,ec)||ec)return {"ps2_save_exists"};
    const auto stage=root/(L".arara-folder-copy-"+std::to_wstring(stamp));
    if(!fs::create_directory(stage,ec)||ec)return {"disk"};
    struct Cleanup{fs::path path;~Cleanup(){std::error_code ignored;fs::remove_all(path,ignored);}} cleanup{stage};
    // Every entry is generated from strict UTF-8 names; check host constraints
    // and reject Windows case aliases before publishing.
    std::vector<std::wstring> seen;
    for(const auto& entry:incoming){
        if(!Ps2FolderPath(entry.path))return {"ps2_filename_encoding"};
        const auto path=stage/Ps2Utf8Path(entry.path);
        const auto relative=Ps2Utf8Path(entry.path).generic_wstring();
        if(std::any_of(seen.begin(),seen.end(),[&](const auto& x){return CompareStringOrdinal(x.c_str(),-1,relative.c_str(),-1,TRUE)==CSTR_EQUAL;}))return {"ps2_filename_encoding"};
        seen.push_back(relative);
        if(entry.directory){if(!fs::create_directory(path,ec)||ec)return {"disk"};}
        else if(!WritePs2CardImageNew(path,entry.bytes))return {"disk"};
    }
    if(!source_unchanged())return {"ps2_card_changed"};
    const auto temp=root/(L".arara-folder-backup-"+std::to_wstring(stamp)+L".tmp");
    if(fs::exists(backup,ec)||ec)return {"disk"};
    if(!WritePs2CardImageNew(temp,{original.begin(),original.end()}))return {"disk"};
    struct Temp{fs::path path;~Temp(){DeleteFileFromAppW(path.c_str());}} tmp{temp};
    if(auto e=ImportPs2FolderBackup(temp,root.parent_path(),backup_name+".zip",{});!e.empty())return {e};
    std::string verified,latest;
    if(!Ps2FolderCard(backup)||!ExportPs2FolderBackup(backup,verified).empty()||verified!=original)return {"disk",backup_name};
    if(!ExportPs2FolderBackup(target,latest).empty()||latest!=original)return {"ps2_card_changed",backup_name};
    if(!source_unchanged())return {"ps2_card_changed",backup_name};
    const auto staged=stage/Ps2Utf8Path(n);
    if(!MoveFileFromAppW(staged.c_str(),final_path.c_str()))return {"disk",backup_name};
    std::string edited;auto error=ExportPs2FolderBackup(target,edited);
    auto after=error.empty()?Ps2FolderSnapshot::Parse(edited):std::optional<Ps2FolderSnapshot>{};
    bool valid=after&&ValidatePs2FolderMetadata(target)&&after->entries.size()==before->entries.size()+incoming.size();
    if(valid){
        for(const auto& e:before->entries){
            const auto* other=after->Find(e.path);
            if(!other||e.directory!=other->directory||e.data.size()!=other->data.size()||!std::equal(e.data.begin(),e.data.end(),other->data.begin())){valid=false;break;}
        }
        for(const auto& e:incoming){
            const auto* other=after->Find(e.path);
            if(!other||e.directory!=other->directory||e.bytes.size()!=other->data.size()||!std::equal(e.bytes.begin(),e.bytes.end(),other->data.begin())){valid=false;break;}
        }
    }
    if(!valid){MoveFileFromAppW(final_path.c_str(),staged.c_str());return {"disk",backup_name};}
    return {{},backup_name,Ps2FolderRevision(edited),0};
}
} // namespace Jadyx
