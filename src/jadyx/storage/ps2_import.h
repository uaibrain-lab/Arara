// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <stop_token>
#include <string>
#include <string_view>
#include <vector>
#include <windows.h>
#include <fileapifromapp.h>
#include <set>
#include <memory>
#include "jadyx/mods/mod_archive.h"
#include "jadyx/library/ps2_graphics_settings.h"

namespace Jadyx {
inline bool IsPs2CardEditTag(std::string_view tag) {
    return tag.starts_with("ps2edit:")&&tag.size()==72&&
        tag.substr(8).find_first_not_of("0123456789abcdef")==std::string_view::npos;
}
inline bool IsPs2ImportTag(std::string_view tag) {
    // "psxbios": the PlayStation's BIOS, for the classic consoles (native_classic.h). It travels the
    // same way and lands in their system folder (FinalizeContent).
    return tag == "ps2bios" || tag == "psxbios" || tag == "ps2card" || tag == "ps2hdd" || tag == "ps2usb" || IsPs2CardEditTag(tag);
}
inline constexpr std::uint64_t Ps2ImportLimit(std::string_view tag) {
    return tag == "ps2bios" ? 8ull*1024*1024 : tag == "psxbios" ? 512ull*1024 : tag == "ps2card" ? 72ull*1024*1024 :
        (tag == "ps2hdd" || tag == "ps2usb") ? (1ull << 40) : 0;
}
// Structural screening only. The XBSX2 BIOS loader still performs its own
// validation. No untrusted names can choose directories or overwrite files.
inline bool ScreenPs2Bios(const std::filesystem::path& path, std::uintmax_t size) {
    if (size < 4ull*1024*1024 || size > 8ull*1024*1024) return false;
    std::ifstream in(path, std::ios::binary);
    std::vector<unsigned char> data(static_cast<std::size_t>(size));
    if (!in.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(data.size()))) return false;
    const auto name = [&](std::size_t p, std::string_view expected) {
        return p+16 <= data.size() && expected.size() < 10 &&
            std::equal(expected.begin(), expected.end(), data.begin()+p) && data[p+expected.size()] == 0;
    };
    for (std::size_t p = 0; p+16 <= data.size(); p += 16) {
        if (!name(p, "RESET")) continue;
        std::uint64_t offset = 0;
        bool directory = false;
        for (std::size_t q = p; q+16 <= data.size() && data[q] != 0; q += 16) {
            if (name(q, "ROMDIR")) directory = true;
            const auto len = std::uint32_t(data[q+12]) | (std::uint32_t(data[q+13]) << 8) |
                (std::uint32_t(data[q+14]) << 16) | (std::uint32_t(data[q+15]) << 24);
            if (offset > size || len > size-offset) break;
            if (directory && name(q, "ROMVER") && len >= 14) {
                const auto b = static_cast<std::size_t>(offset);
                return std::all_of(data.begin()+b, data.begin()+b+4, [](unsigned char c){ return c >= '0' && c <= '9'; });
            }
            offset += (std::uint64_t(len)+15) & ~std::uint64_t(15);
        }
    }
    return false;
}
inline bool Ps2CardSize(std::uintmax_t size) {
    if(size==131072) return true;
    for(const auto mb:{8,16,32,64})
        if(size==std::uintmax_t(mb)*1024*1024 || size==std::uintmax_t(mb)*1024*528*2) return true;
    return false;
}
inline bool SafePs2CardName(std::string_view name) {
    if(name.size()<5||name.size()>200||name.find("..")!=std::string_view::npos||
       name.find_first_of("/\\:<>\"|?*")!=std::string_view::npos||
       std::any_of(name.begin(),name.end(),[](unsigned char c){return c<32||c==127;}))return false;
    std::string extension(name.substr(name.size()-4));
    for(char& ch:extension)if(ch>='A'&&ch<='Z')ch+=32;
    return extension==".ps2"||extension==".mcd"||extension==".mcr"||extension==".mc2"||extension==".bin";
}
inline bool ScreenPs2Card(const std::filesystem::path& path, std::uintmax_t size) {
    if(!Ps2CardSize(size))return false;
    std::ifstream in(path,std::ios::binary);
    constexpr std::string_view magic="Sony PS2 Memory Card Format";
    std::array<unsigned char,magic.size()> prefix{};
    if(!in.read(reinterpret_cast<char*>(prefix.data()),prefix.size()))return false;
    if(size==131072 && prefix[0]=='M' && prefix[1]=='C')return true;
    if(size!=131072 && std::equal(magic.begin(),magic.end(),prefix.begin()))return true;
    // Fresh native cards are erased (0xff), not formatted. Verify the ENTIRE image
    // before accepting a blank card, rather than treating a random prefix as valid.
    if(!std::all_of(prefix.begin(),prefix.end(),[](unsigned char c){return c==0xff;}))return false;
    std::array<unsigned char,65536> block{};
    for(auto left=size-prefix.size();left;){
        const auto take=static_cast<std::size_t>(std::min<std::uintmax_t>(left,block.size()));
        if(!in.read(reinterpret_cast<char*>(block.data()),take)||
           !std::all_of(block.begin(),block.begin()+take,[](unsigned char c){return c==0xff;}))return false;
        left-=take;
    }
    return true;
}
// A lost acknowledgement after publication must be safe to retry, without
// treating a different card with the same name as the same save.
inline bool SamePs2ImportFile(const std::filesystem::path& a,const std::filesystem::path& b,
        std::uintmax_t length,std::stop_token stop) {
    std::error_code ec;
    if(!std::filesystem::is_regular_file(b,ec)||ec||std::filesystem::file_size(b,ec)!=length||ec) return false;
    std::ifstream left(a,std::ios::binary),right(b,std::ios::binary);
    if(!left||!right) return false;
    std::array<char,16384> x{},y{};
    while(length) {
        if(stop.stop_requested()) return false;
        const auto take=static_cast<std::streamsize>(std::min<std::uintmax_t>(length,x.size()));
        if(!left.read(x.data(),take)||!right.read(y.data(),take)||
           !std::equal(x.begin(),x.begin()+take,y.begin())) return false;
        length-=static_cast<std::uintmax_t>(take);
    }
    return !stop.stop_requested();
}
// Folder-card backups use the existing archive engine. Limit the tree independently
// of the compressed upload and never merge into a live card.
inline constexpr std::uint64_t Ps2FolderBackupLimit=70ull*1024*1024;
inline bool Ps2FolderPath(std::string_view path) {
    if(path.size()>512||!Mods::SafeRelativePath(path))return false;
    unsigned depth=0;
    while(!path.empty()){
        const auto slash=path.find('/');
        const auto part=path.substr(0,slash);
        if(++depth>12||part.empty()||part.size()>200||part.back()=='.'||part.back()==' '||
           part.find_first_of("<>\"|?*")!=std::string_view::npos||
           std::any_of(part.begin(),part.end(),[](unsigned char c){return c<32||c==127;}))return false;
        std::string stem(part.substr(0,part.find('.')));
        for(char& c:stem)if(c>='a'&&c<='z')c-=32;
        if(stem=="CON"||stem=="PRN"||stem=="AUX"||stem=="NUL"||
           (stem.size()==4&&(stem.starts_with("COM")||stem.starts_with("LPT"))&&stem[3]>='0'&&stem[3]<='9'))return false;
        if(slash==std::string_view::npos)break;
        path.remove_prefix(slash+1);
    }
    return true;
}
inline DWORD Ps2FileAttributes(const std::filesystem::path& path){
    WIN32_FILE_ATTRIBUTE_DATA data{};
    return GetFileAttributesExFromAppW(path.c_str(),GetFileExInfoStandard,&data)?data.dwFileAttributes:INVALID_FILE_ATTRIBUTES;
}
inline bool IsPs2FolderMarker(const std::filesystem::path& root){
    std::error_code ec;
    const auto marker=root/L"_pcsx2_superblock";
    if(!std::filesystem::is_regular_file(marker,ec)||ec)return false;
    const auto size=std::filesystem::file_size(marker,ec);
    if(ec)return false;
    if(size==0)return true; // native newly-created folder card
    if(size!=8192)return false;
    std::ifstream in(marker,std::ios::binary);
    std::array<unsigned char,8192> data{};
    if(!in.read(reinterpret_cast<char*>(data.data()),data.size())||
       std::string_view(reinterpret_cast<const char*>(data.data()),28)!="Sony PS2 Memory Card Format ")return false;
    const auto word=[&](unsigned i){return std::uint32_t(data[i])|(std::uint32_t(data[i+1])<<8);};
    const auto dword=[&](unsigned i){return word(i)|(word(i+2)<<16);};
    const auto clusters=dword(48),offset=dword(52),end=dword(56);
    if(word(40)!=512||word(42)!=2||word(44)!=16||
       (clusters!=8192&&clusters!=16384&&clusters!=32768&&clusters!=65536)||
       offset!=clusters/256+9||end!=clusters-16-offset||dword(60)!=0||
       dword(64)!=clusters/8-1||dword(68)!=clusters/8-2||dword(80)!=8)return false;
    return data[336]==2;

}
// Native folder metadata contains an original on-card name. Verify it maps
// back to the exact extracted host entry before the emulator can consume it.
inline bool ValidatePs2FolderMetadata(const std::filesystem::path& root){
    namespace fs=std::filesystem;
    std::error_code ec;
    const auto utf8=[](const fs::path& p){const auto s=p.generic_u8string();return std::string(s.begin(),s.end());};
    const auto is_internal=[](std::string_view n){return n.starts_with("_pcsx2_");};
    const auto check=[&](const fs::path& meta,const fs::path& expected,bool directory){
        const auto size=fs::file_size(meta,ec);
        if(ec||size<96||size>512)return false;
        std::array<unsigned char,512> entry{};
        std::ifstream in(meta,std::ios::binary);
        if(!in.read(reinterpret_cast<char*>(entry.data()),static_cast<std::streamsize>(size)))return false;
        const auto mode=unsigned(entry[0])|(unsigned(entry[1])<<8);
        if((mode&0x8030u)!=(directory?0x8020u:0x8010u)||entry[2]||entry[3])return false;
        const auto begin=entry.begin()+64,end=begin+32,zero=std::find(begin,end,0);
        if(zero==begin||zero==end)return false; // native code uses strlen
        std::string raw(begin,zero);
        if(raw=="."||raw==".."||raw.find_first_of("/?*")!=std::string::npos||
           std::any_of(raw.begin(),raw.end(),[](unsigned char c){return c<32||c==127;}))return false;
        if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,raw.data(),static_cast<int>(raw.size()),nullptr,0))return false;
        for(char& ch:raw)if(std::string_view("\\%:|\"<>").find(ch)!=std::string_view::npos)ch='_';
        for(std::size_t i=raw.size();i>0&&(raw[i-1]=='.'||raw[i-1]==' ');--i)raw[i-1]='_';
        return raw==utf8(expected.filename())&&Ps2FolderPath(raw)&&!is_internal(raw)&&
               (directory?fs::is_directory(expected,ec):fs::is_regular_file(expected,ec))&&!ec;
    };
    const auto marker_size=fs::file_size(root/L"_pcsx2_superblock",ec);
    if(ec)return false;
    for(fs::recursive_directory_iterator it(root,ec),end;!ec&&it!=end;it.increment(ec)){
        const auto p=it->path();
        const auto n=utf8(p.filename());
        const auto attr=Ps2FileAttributes(p);
        if(attr==INVALID_FILE_ATTRIBUTES||(attr&FILE_ATTRIBUTE_REPARSE_POINT))return false;
        if(n=="_pcsx2_superblock"){if(p.parent_path()!=root)return false;continue;}
        if(marker_size==0)return false; // unformatted cards must not contain saves
        if(attr&FILE_ATTRIBUTE_DIRECTORY){
            if(!is_internal(n)&&n.size()>31)return false;
            continue;
        }
        if(n=="_pcsx2_meta_directory"){
            if(p.parent_path()==root||!check(p,p.parent_path(),true))return false;
        }else if(utf8(p.parent_path().filename())=="_pcsx2_meta"){
            if(!check(p,p.parent_path().parent_path()/p.filename(),false))return false;
        }else if(!is_internal(n)&&n.size()>31)return false;
    }
    return !ec;
}
inline std::string ImportPs2FolderBackup(const std::filesystem::path& source,const std::filesystem::path& local,
        std::string filename,std::stop_token stop){
    namespace fs=std::filesystem;
    if(stop.stop_requested())return "interrupted";
    if(filename.size()<5)return "file";
    std::string lower=filename;for(char& c:lower)if(c>='A'&&c<='Z')c+=32;
    if(!lower.ends_with(".zip"))return "file";
    filename.resize(filename.size()-4);
    if(!SafePs2CardName(filename))filename+=".ps2";
    if(!SafePs2CardName(filename)||!Ps2FolderPath(filename))return "file";
    std::vector<std::unique_ptr<Mods::ArchiveSource>> volumes;
    auto archive=Mods::OpenFileSource(source);if(!archive)return "disk";
    volumes.push_back(std::move(archive));
    const auto listing=Mods::ListArchive(volumes,stop);
    if(stop.stop_requested())return "interrupted";
    if(listing.error!=Mods::ArchiveError::None||!listing.format.starts_with("ZIP")||
       listing.items.empty()||listing.items.size()+listing.directories.size()>4096)return "file";
    std::vector<Mods::LayoutFile> files;
    // Windows name comparisons are case-insensitive even for non-ASCII names.
    const auto compare=[](const std::wstring& a,const std::wstring& b){
        return CompareStringOrdinal(a.data(),static_cast<int>(a.size()),b.data(),static_cast<int>(b.size()),TRUE)==CSTR_LESS_THAN;
    };
    std::set<std::wstring,decltype(compare)> seen(compare),directories(compare);
    bool marker=false;std::uint64_t total=0;
    for(const auto& item:listing.items){
        if(!Ps2FolderPath(item.path)||item.size>Ps2FolderBackupLimit-total)return "file";
        const auto p=fs::path(std::u8string(item.path.begin(),item.path.end()));
        auto key=p.generic_wstring();
        std::wstring folded=key;for(auto& ch:folded)if(ch>=L'A'&&ch<=L'Z')ch+=32;
        if(folded.ends_with(L".part")||!seen.insert(key).second||directories.contains(key))return "file";
        for(auto parent=p.parent_path();!parent.empty();parent=parent.parent_path()){
            auto dir=parent.generic_wstring();if(seen.contains(dir))return "file";directories.insert(std::move(dir));
        }
        if(item.path=="_pcsx2_superblock"){if(item.size!=0&&item.size!=8192)return "file";marker=true;}
        total+=item.size;files.push_back({item.path,item.path,item.size});
    }
    std::set<std::wstring,decltype(compare)> explicit_dirs(compare);
    for(const auto& item:listing.directories){
        if(!Ps2FolderPath(item))return "file";
        const auto p=fs::path(std::u8string(item.begin(),item.end()));
        const auto key=p.generic_wstring();
        if(seen.contains(key)||!explicit_dirs.insert(key).second)return "file";
        directories.insert(key);
        for(auto parent=p.parent_path();!parent.empty();parent=parent.parent_path()){
            auto dir=parent.generic_wstring();if(seen.contains(dir))return "file";directories.insert(std::move(dir));
        }
    }
    if(!marker)return "file";
    std::error_code ec;const auto root=local/L"memcards";
    fs::create_directories(root,ec);if(ec)return "disk";
    const auto requested=root/fs::path(std::u8string(filename.begin(),filename.end()));
    fs::path stage;
    for(unsigned n=0;n<256;++n){
        const auto candidate=root/(L".jadyx-folder-import-"+std::to_wstring(n));
        ec.clear();if(fs::create_directory(candidate,ec)){stage=candidate;break;}
        if(ec&&ec!=std::errc::file_exists)return "disk";
    }
    if(stage.empty())return "disk";
    struct Cleanup{fs::path path;~Cleanup(){if(path.empty())return;std::error_code ignored;fs::remove_all(path,ignored);}} cleanup{stage};
    const auto error=Mods::ExtractArchive(volumes,files,stage,Ps2FolderBackupLimit,stop);
    if(stop.stop_requested())return "interrupted";
    if(error!=Mods::ArchiveError::None)return "file";
    for(const auto& dir:directories){
        if(stop.stop_requested())return "interrupted";
        ec.clear();fs::create_directories(stage/fs::path(dir),ec);if(ec)return "disk";
    }
    if(!IsPs2FolderMarker(stage)||!ValidatePs2FolderMetadata(stage))return "file";
    for(const auto& file:files){
        const auto p=stage/fs::path(std::u8string(file.to.begin(),file.to.end()));
        if(!fs::is_regular_file(p,ec)||ec||fs::file_size(p,ec)!=file.size||ec)return "disk";
    }
    // Never overwrite a card, even on a repeated restore. Reuse a byte-identical
    // backup after an interrupted acknowledgement, otherwise select a fresh name.
    const auto identical=[&](const fs::path& target){
        if(!IsPs2FolderMarker(target))return false;
        std::error_code e;std::size_t count=0;
        std::set<std::wstring,decltype(compare)> actual_dirs(compare);
        for(fs::recursive_directory_iterator it(target,e),end;!e&&it!=end;it.increment(e)){
            const auto attr=Ps2FileAttributes(it->path());
            if(attr==INVALID_FILE_ATTRIBUTES||(attr&FILE_ATTRIBUTE_REPARSE_POINT))return false;
            if(!(attr&FILE_ATTRIBUTE_DIRECTORY))++count;
            else actual_dirs.insert(it->path().lexically_relative(target).generic_wstring());
        }
        if(e||count!=files.size()||actual_dirs!=directories)return false;
        for(const auto& file:files){
            const auto p=fs::path(std::u8string(file.to.begin(),file.to.end()));
            if(!SamePs2ImportFile(stage/p,target/p,file.size,stop))return false;
        }
        return !stop.stop_requested();
    };
    for(unsigned attempt=0;attempt<256;++attempt){
        if(stop.stop_requested())return "interrupted";
        const auto target=attempt==0?requested:root/(requested.stem().wstring()+L"-restored-"+std::to_wstring(attempt)+L".ps2");
        ec.clear();
        if(fs::exists(target,ec)){
            if(identical(target))return {};
            continue;
        }
        if(ec)return "disk";
        if(MoveFileFromAppW(stage.c_str(),target.c_str())){cleanup.path.clear();return {};}
        if(!fs::exists(target,ec)||ec)return "disk";
    }
    return "exists";
}

inline std::string ImportPs2CardOrBios(const std::filesystem::path& source, const std::filesystem::path& local,
        const std::string& filename, std::string_view kind, std::stop_token stop) {
    namespace fs = std::filesystem;
    if (stop.stop_requested()) return "interrupted";
    if (filename.empty() || filename.size()>200 || filename.find("..")!=std::string::npos ||
        filename.find_first_of("/\\:<>\"|?*")!=std::string::npos ||
        std::any_of(filename.begin(),filename.end(),[](unsigned char c){return c<32;})) return "file";
    const auto path = fs::path{std::u8string(filename.begin(),filename.end())};
    if (path != path.filename()) return "file";
    std::error_code ec;
    const auto size=fs::file_size(source,ec);
    if (ec) return "disk";
    const bool bios=kind=="ps2bios";
    if(kind=="ps2card"){
        auto lower=filename;for(char& ch:lower)if(ch>='A'&&ch<='Z')ch+=32;
        if(lower.ends_with(".zip"))return ImportPs2FolderBackup(source,local,filename,stop);
    }
    if(!bios && !SafePs2CardName(filename))return "file";
    if ((!bios && kind!="ps2card") || !(bios ? ScreenPs2Bios(source,size) : ScreenPs2Card(source,size))) return "file";
    if (stop.stop_requested()) return "interrupted";
    const auto folder=local/(bios ? L"bios" : L"memcards");
    fs::create_directories(folder,ec);
    if (ec) return "disk";
    const auto target=folder/path;
    if (fs::exists(target,ec)) {
        if(SamePs2ImportFile(source,target,size,stop)) return {};
        return stop.stop_requested()?"interrupted":"exists";
    }
    if (ec) return "disk";
    // Reserve a private staging directory atomically. A crash may leave an old
    // directory behind, but it cannot block a later retry or replace another card.
    fs::path stage;
    for(unsigned attempt=0;attempt<256;++attempt) {
        if(stop.stop_requested()) return "interrupted";
        const auto candidate=folder/(L".jadyx-import-"+std::to_wstring(attempt));
        ec.clear();
        if(fs::create_directory(candidate,ec)) {stage=candidate;break;}
        if(ec && ec!=std::errc::file_exists) return "disk";
    }
    if(stage.empty()) return "disk";
    const auto temporary=stage/path;
    struct StageCleanup {
        fs::path file, directory;
        ~StageCleanup() {
            std::error_code ignored;
            fs::remove(file,ignored);
            fs::remove(directory,ignored);
        }
    } cleanup{temporary,stage};
    if (!fs::copy_file(source,temporary,fs::copy_options::none,ec)) return "disk";
    if(!SamePs2ImportFile(source,temporary,size,stop))return stop.stop_requested()?"interrupted":"disk";
    if (stop.stop_requested() || !MoveFileFromAppW(temporary.c_str(),target.c_str())) {
        std::error_code ignored;
        if(stop.stop_requested()) return "interrupted";
        if(fs::exists(target,ignored)) return SamePs2ImportFile(source,target,size,stop)?std::string{}:stop.stop_requested()?"interrupted":"exists";
        return "disk";
    }
    return {};
}
inline std::string ImportPs2File(const std::filesystem::path& source, const std::filesystem::path& local,
        const std::string& filename, std::string_view kind, std::stop_token stop) {
    namespace fs = std::filesystem;
    if (stop.stop_requested()) return "interrupted";
    if (!SafePs2Filename(filename) || !IsPs2ImportTag(kind)) return "file";
    const auto path = fs::path{std::u8string(filename.begin(),filename.end())};
    if (path != path.filename()) return "file";
    std::error_code ec;
    const auto size=fs::file_size(source,ec);
    if (ec) return "disk";
    const bool bios=kind=="ps2bios", card=kind=="ps2card", hdd=kind=="ps2hdd";
    if(bios||card) {
        auto ext=path.extension().wstring();
        std::transform(ext.begin(),ext.end(),ext.begin(),[](wchar_t c){return c>=L'A'&&c<=L'Z'?c+32:c;});
        if(bios&&ext!=L".bin"&&ext!=L".rom")return "file";
        return ImportPs2CardOrBios(source,local,filename,kind,stop);
    }
    if (size == 0 || size > Ps2ImportLimit(kind)) return "file";
    auto ext=path.extension().wstring();
    std::transform(ext.begin(),ext.end(),ext.begin(),[](wchar_t c){return c>=L'A'&&c<=L'Z'?c+32:c;});
    if (bios ? !((ext==L".bin"||ext==L".rom") && ScreenPs2Bios(source,size)) :
        card ? !((ext==L".ps2"||ext==L".mcr"||ext==L".mcd"||ext==L".mc2"||ext==L".bin") && ScreenPs2Card(source,size)) :
        hdd ? !(ext==L".raw" && size>=512 && size%512==0) :
        !(ext==L".raw"||ext==L".img"||ext==L".bin")) return "file";
    if (stop.stop_requested()) return "interrupted";
    const auto folder=bios ? local/L"bios" : card ? local/L"memcards" : hdd ? local : local/L"usb-images";
    fs::create_directories(folder,ec);
    if (ec) return "disk";
    const auto target=folder/path;
    if (fs::exists(target,ec)) return "exists";
    if (ec) return "disk";
    auto temporary=target; temporary+=L".jadyx-import";
    // The resumable upload remains intact until publishing succeeds. Copying
    // needs a second allocation; check the destination before starting.
    const auto space=fs::space(folder,ec);
    if (ec || space.available < size) return "disk";
    // A leftover temporary or existing file is never overwritten.
    if (!fs::copy_file(source,temporary,fs::copy_options::none,ec)) return "disk";
    if (stop.stop_requested() || !MoveFileFromAppW(temporary.c_str(),target.c_str())) {
        std::error_code ignored; fs::remove(temporary,ignored);
        return stop.stop_requested()?"interrupted":"disk";
    }
    return {};
}
} // namespace Jadyx
