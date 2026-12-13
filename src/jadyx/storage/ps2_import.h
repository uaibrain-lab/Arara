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
#include <fileapifromapp.h>

namespace Jadyx {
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
inline std::string ImportPs2File(const std::filesystem::path& source, const std::filesystem::path& local,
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
} // namespace Jadyx
