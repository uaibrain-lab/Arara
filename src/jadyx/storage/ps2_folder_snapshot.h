// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/storage/ps2_import.h"
#include "jadyx/library/save_transfer.h"
#include <map>
#include <span>
#include <optional>
namespace Jadyx {
// Lock every source file against writes/deletion throughout ZIP creation, and
// reject reparse points and any change to the directory tree during the export.
inline std::string ExportPs2FolderBackup(const std::filesystem::path& root,std::string& zip){
    namespace fs=std::filesystem;
    struct Handles{
        std::vector<HANDLE> items;
        ~Handles(){for(auto h:items)CloseHandle(h);}
        bool Lock(const fs::path& path,bool directory,std::uint64_t& bytes){
            HANDLE h=CreateFileFromAppW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
                FILE_FLAG_OPEN_REPARSE_POINT|(directory?FILE_FLAG_BACKUP_SEMANTICS:0),nullptr);
            if(h==INVALID_HANDLE_VALUE)return false;
            FILE_STANDARD_INFO info{};FILE_BASIC_INFO basic{};
            if(!GetFileInformationByHandleEx(h,FileStandardInfo,&info,sizeof(info))||
               !GetFileInformationByHandleEx(h,FileBasicInfo,&basic,sizeof(basic))||
               bool(info.Directory)!=directory||(basic.FileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)||
               info.EndOfFile.QuadPart<0){CloseHandle(h);return false;}
            try{items.push_back(h);}catch(...){CloseHandle(h);throw;}
            bytes=directory?0:static_cast<std::uint64_t>(info.EndOfFile.QuadPart);return true;
        }
    } locks;
    std::uint64_t unused=0;
    if(!locks.Lock(root,true,unused))return "busy";
    using Tree=std::map<std::wstring,std::pair<bool,std::uint64_t>>;
    const auto scan=[&](Tree& tree,bool lock)->std::string{
        std::error_code ec;std::uint64_t total=0;
        fs::recursive_directory_iterator it(root,ec),end;
        if(ec)return "disk";
        for(;it!=end;it.increment(ec)){
            if(ec)return "disk";
            const auto relative=it->path().lexically_relative(root);
            const auto encoded=relative.generic_u8string();
            const std::string name(encoded.begin(),encoded.end());
            if(tree.size()>=4096||!Ps2FolderPath(name))return "save_limit";
            const auto attr=Ps2FileAttributes(it->path());
            if(attr==INVALID_FILE_ATTRIBUTES||(attr&FILE_ATTRIBUTE_REPARSE_POINT))return "file";
            const bool directory=(attr&FILE_ATTRIBUTE_DIRECTORY)!=0;
            std::uint64_t bytes=0;
            if(lock){if(!locks.Lock(it->path(),directory,bytes))return "busy";}
            else if(!directory){bytes=it->file_size(ec);if(ec)return "disk";}
            if(bytes>Ps2FolderBackupLimit-total)return "save_limit";
            total+=bytes;tree.emplace(relative.generic_wstring(),std::pair{directory,bytes});
        }
        return ec?"disk":std::string{};
    };
    Tree before,after;
    if(auto error=scan(before,true);!error.empty())return error;
    if(!IsPs2FolderMarker(root))return "file";
    if(auto error=ExportSaveFolder(root,zip,true);!error.empty())return error;
    if(auto error=scan(after,false);!error.empty())return error;
    if(before!=after){zip.clear();return "busy";}
    if(zip.size()>72ull*1024*1024){zip.clear();return "save_limit";}
    return {};
}

// Parse only our own stored, deterministic export. No archive path is ever
// constructed from an unchecked entry; metadata and icons stay in memory.
struct Ps2FolderSnapshot {
    struct Entry{std::string path;std::span<const std::uint8_t> data;bool directory{};};
    std::vector<Entry> entries;
    static std::optional<Ps2FolderSnapshot> Parse(std::string_view zip){
        Ps2FolderSnapshot out;
        auto u16=[&](std::size_t p){return unsigned(static_cast<unsigned char>(zip[p]))|(unsigned(static_cast<unsigned char>(zip[p+1]))<<8);};
        auto u32=[&](std::size_t p){return std::uint32_t(u16(p))|(std::uint32_t(u16(p+2))<<16);};
        std::size_t at=0;
        while(at+4<=zip.size()&&u32(at)==0x04034b50){
            if(at+30>zip.size()||u16(at+6)!=0x800||u16(at+8)!=0||out.entries.size()>=4096)return {};
            const auto size=u32(at+18);const auto name_len=u16(at+26),extra=u16(at+28);
            const std::size_t begin=at+30+name_len+extra;
            if(begin>zip.size()||size>zip.size()-begin||size!=u32(at+22)||!name_len)return {};
            auto name=std::string(zip.substr(at+30,name_len));const bool dir=name.ends_with('/');
            if(dir)name.pop_back();
            if(!Ps2FolderPath(name)||(dir&&size))return {};
            if(std::any_of(out.entries.begin(),out.entries.end(),[&](const auto& e){return e.path==name;}))return {};
            out.entries.push_back({std::move(name),{reinterpret_cast<const std::uint8_t*>(zip.data()+begin),size},dir});
            at=begin+size;
        }
        if(at+4>zip.size()||u32(at)!=0x02014b50)return {};
        return out;
    }
    const Entry* Find(std::string_view path) const {
        auto it=std::find_if(entries.begin(),entries.end(),[&](const auto& e){return e.path==path;});
        return it==entries.end()?nullptr:&*it;
    }
    std::vector<std::string> Saves() const {
        std::vector<std::string> result;
        for(const auto& e:entries)if(e.directory&&e.path.find('/')==std::string::npos&&!e.path.starts_with("_pcsx2_"))
            result.push_back(e.path);
        return result;
    }
};
} // namespace Jadyx
