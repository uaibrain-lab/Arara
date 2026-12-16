// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <string>
#include <string_view>

namespace Jadyx {
inline std::string Ps2CardLower(std::string_view v){
    std::string s(v);for(auto& c:s)if(c>='A'&&c<='Z')c+=32;return s;
}
inline bool Ps2CardRemovalReserved(std::string_view name){
    const auto n=Ps2CardLower(name);
    // Protect implicit native slot defaults even with no settings file.
    return n=="mcd001.ps2"||n=="mcd002.ps2"||n.starts_with("mcd-multitap")||
        std::any_of(n.begin(),n.end(),[](unsigned char c){return c>=127;});
}
inline bool Ps2CardConfigMayReference(std::string_view config,std::string_view name){
    const auto lower=Ps2CardLower(config);
    // Fail closed on encoded/binary configuration and any textual mention,
    // including a disabled slot, an absolute path, or a per-game override.
    if(lower.find('\0')!=std::string::npos||lower.find(Ps2CardLower(name))!=std::string::npos)return true;
    std::string_view lines(lower);
    while(!lines.empty()){
        const auto end=lines.find('\n');auto line=lines.substr(0,end);
        lines=end==std::string_view::npos?std::string_view{}:lines.substr(end+1);
        auto trim=[](std::string_view v){
            const auto first=v.find_first_not_of(" \t\r");
            if(first==std::string_view::npos)return std::string_view{};
            return v.substr(first,v.find_last_not_of(" \t\r")-first+1);
        };
        const auto eq=line.find('=');if(eq==std::string_view::npos)continue;
        const auto key=trim(line.substr(0,eq)),value=trim(line.substr(eq+1));
        // We only scan the actual local native default directories. Do not
        // claim a card is unused if a custom path may hide references/states.
        if((key=="gamesettings"&&value!=""&&value!="gamesettings")||
           (key=="savestates"&&value!=""&&value!="sstates")||
           (key=="memorycards"&&value!=""&&value!="memcards"))return true;
    }
    return false;
}
} // namespace Jadyx
