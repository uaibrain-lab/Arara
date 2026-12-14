// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/storage/ps2_import.h"
#include <atomic>
#include <memory>
#include <mutex>

namespace Jadyx {
// Only direct, non-reparse regular files from the dedicated card directory.
// Do not expose BIOS, HDDs, folder cards, arbitrary paths, or unrelated data.
inline bool Ps2ExportName(std::string_view name){
    if(!SafePs2Filename(name))return false;
    const auto path=std::filesystem::path{std::u8string(name.begin(),name.end())};
    if(path!=path.filename())return false;
    auto ext=path.extension().wstring();
    std::transform(ext.begin(),ext.end(),ext.begin(),[](wchar_t c){return c>=L'A'&&c<=L'Z'?c+32:c;});
    return ext==L".ps2"||ext==L".mcr"||ext==L".mcd"||ext==L".mc2"||ext==L".bin";
}
inline bool Ps2ExportDirectory(const std::filesystem::path& root){
    if(root.empty())return false;
    WIN32_FILE_ATTRIBUTE_DATA info{};
    return GetFileAttributesExFromAppW(root.c_str(),GetFileExInfoStandard,&info) &&
        (info.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) &&
        !(info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT);
}
struct Ps2ExportCard{std::string name;std::uint64_t size;};
inline std::vector<Ps2ExportCard> ListPs2ExportCards(const std::filesystem::path& root){
    std::vector<Ps2ExportCard> result;
    if(!Ps2ExportDirectory(root))return result;
    std::error_code ec;
    for(std::filesystem::directory_iterator it(root,ec),end;!ec&&it!=end;it.increment(ec)){
        const auto attrs=it->symlink_status(ec);
        if(ec)break;
        if(!std::filesystem::is_regular_file(attrs))continue;
        WIN32_FILE_ATTRIBUTE_DATA info{};
        if(!GetFileAttributesExFromAppW(it->path().c_str(),GetFileExInfoStandard,&info)||
           (info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY)))continue;
        const auto encoded=it->path().filename().u8string();
        std::string name(encoded.begin(),encoded.end());
        const std::uint64_t size=(std::uint64_t(info.nFileSizeHigh)<<32)|info.nFileSizeLow;
        if(Ps2ExportName(name)&&size>0&&size<=Ps2ImportLimit("ps2card"))result.push_back({std::move(name),size});
    }
    std::sort(result.begin(),result.end(),[](const auto& a,const auto& b){return a.name<b.name;});
    return result;
}
// The response owns the lease. Keep the read handle open without sharing
// write/delete; releasing the response (even on disconnect) releases admission.
struct Ps2CardReader{
    HANDLE handle{INVALID_HANDLE_VALUE};
    std::size_t size{};
    std::mutex io;
    std::atomic<bool>* active{};
    ~Ps2CardReader(){
        if(handle!=INVALID_HANDLE_VALUE)CloseHandle(handle);
        if(active)active->store(false,std::memory_order_release);
    }
};
inline std::shared_ptr<Ps2CardReader> OpenPs2ExportCard(const std::filesystem::path& root,std::string_view name){
    if(!Ps2ExportName(name)||!Ps2ExportDirectory(root))return {};
    const auto path=root/std::filesystem::path{std::u8string(name.begin(),name.end())};
    auto reader=std::make_shared<Ps2CardReader>();
    CREATEFILE2_EXTENDED_PARAMETERS params{};params.dwSize=sizeof(params);
    params.dwFileFlags=FILE_FLAG_OPEN_REPARSE_POINT;
    reader->handle=CreateFile2FromAppW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,OPEN_EXISTING,&params);
    if(reader->handle==INVALID_HANDLE_VALUE)return {};
    FILE_ATTRIBUTE_TAG_INFO attrs{};
    LARGE_INTEGER size{};
    if(!GetFileInformationByHandleEx(reader->handle,FileAttributeTagInfo,&attrs,sizeof(attrs)) ||
       (attrs.FileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)) ||
       !GetFileSizeEx(reader->handle,&size)||size.QuadPart<=0||
       static_cast<std::uint64_t>(size.QuadPart)>Ps2ImportLimit("ps2card"))return {};
    reader->size=static_cast<std::size_t>(size.QuadPart);
    return reader;
}
} // namespace Jadyx
