// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// The trophy set inside the player's own game files (sce_sys/trophy/trophy00.trp). Its pictures
// are plain PNG; the names are usually encrypted, and then they are reported as unknown, never
// guessed. No key is used or needed here.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
namespace Jadyx::Trophies {
struct Trophy {
    int id=-1;
    std::string title,detail,tier; ///< Empty when the package does not tell.
    bool hidden=false;
    int requires_platinum=-1;      ///< The platinum this one counts towards, or -1.
    std::string_view png;          ///< Into the package bytes; may be empty.
};
struct Set {
    std::vector<Trophy> trophies; ///< By id.
    bool named=false;             ///< Titles and tiers are known.
    int platinum=-1;
    std::array<std::uint32_t,4> valid{},required{}; ///< What the engine's bridge takes.
};
namespace Detail {
inline std::uint64_t Big(std::string_view bytes,std::size_t at,unsigned size){
    std::uint64_t value=0;
    for(unsigned i=0;i<size;++i)value=value<<8|static_cast<unsigned char>(bytes[at+i]);
    return value;
}
inline std::string Unescape(std::string_view text){
    constexpr std::pair<std::string_view,char> names[]{{"&amp;",'&'},{"&lt;",'<'},{"&gt;",'>'},{"&quot;",'"'},{"&apos;",'\''}};
    std::string out;
    while(!text.empty()){
        bool found=false;
        if(text.front()=='&')for(const auto& [name,c]:names)if(text.starts_with(name)){
            out+=c;text.remove_prefix(name.size());found=true;break;
        }
        if(!found){out+=text.front();text.remove_prefix(1);}
    }
    return out;
}
inline std::string_view Between(std::string_view text,std::string_view open,std::string_view close){
    const auto from=text.find(open);
    if(from==std::string_view::npos)return {};
    text.remove_prefix(from+open.size());
    const auto to=text.find(close);
    return to==std::string_view::npos?std::string_view{}:text.substr(0,to);
}
inline std::string_view Attribute(std::string_view tag,std::string_view name){
    const auto open=" "+std::string{name}+"=\"";
    return Between(tag,open,"\"");
}
inline int Id(std::string_view digits){
    if(digits.empty()||digits.size()>3||!std::all_of(digits.begin(),digits.end(),[](char c){return c>='0'&&c<='9';}))return -1;
    int id=0;for(char c:digits)id=id*10+(c-'0');
    return id<128?id:-1;
}
inline bool IsText(std::string_view bytes){
    if(bytes.starts_with("\xEF\xBB\xBF"))bytes.remove_prefix(3);
    const auto at=bytes.find_first_not_of(" \t\r\n");
    return at!=std::string_view::npos&&bytes[at]=='<'&&bytes.find("<trophyconf")!=std::string_view::npos;
}
}
// The readable form of the set, as the package holds it once decrypted by its owner.
inline std::vector<Trophy> ParseTrophyText(std::string_view xml){
    using namespace Detail;
    std::map<int,Trophy> rows;
    while(rows.size()<128){
        const auto at=xml.find("<trophy ");
        if(at==std::string_view::npos)break;
        xml.remove_prefix(at);
        const auto head=xml.find('>'),end=xml.find("</trophy>");
        if(head==std::string_view::npos||end==std::string_view::npos||head>end)break;
        const auto tag=xml.substr(0,head),body=xml.substr(head,end-head);
        Trophy row;
        row.id=Id(Attribute(tag,"id"));
        row.title=Unescape(Between(body,"<name>","</name>"));
        row.detail=Unescape(Between(body,"<detail>","</detail>"));
        row.hidden=Attribute(tag,"hidden")=="yes";
        row.requires_platinum=Id(Attribute(tag,"pid"));
        const auto type=Attribute(tag,"ttype");
        row.tier=type=="P"?"platinum":type=="G"?"gold":type=="S"?"silver":type=="B"?"bronze":"";
        if(row.id>=0)rows.emplace(row.id,std::move(row));
        xml.remove_prefix(end);
    }
    std::vector<Trophy> out;
    for(auto& [id,row]:rows)out.push_back(std::move(row));
    return out;
}
// `bytes` must outlive the result. `preferred` is the text file of the UI language (TROP_17 for
// Brazilian Portuguese); TROP is the game's default. Nothing when it is not a trophy package.
inline std::optional<Set> ReadTrophyPackage(std::string_view bytes,std::string_view preferred={}){
    using namespace Detail;
    constexpr std::size_t EntrySize=64;
    if(bytes.size()<96||Big(bytes,0,4)!=0xDCA24D00)return std::nullopt;
    const auto version=Big(bytes,4,4),count=Big(bytes,16,4);
    const std::size_t table=version>=3?96:64;
    if(Big(bytes,20,4)!=EntrySize||count==0||count>4096||bytes.size()<table+count*EntrySize)return std::nullopt;
    std::map<int,std::string_view> pictures;
    std::string_view text;int text_rank=0;
    for(std::size_t i=0;i<count;++i){
        const auto entry=table+i*EntrySize;
        auto name=bytes.substr(entry,32);name=name.substr(0,name.find('\0'));
        const auto at=Big(bytes,entry+32,8),size=Big(bytes,entry+40,8);
        if(at>bytes.size()||size>bytes.size()-at)return std::nullopt; // a cut file tells nothing safely
        const auto data=bytes.substr(static_cast<std::size_t>(at),static_cast<std::size_t>(size));
        if(name.size()==11&&name.starts_with("TROP")&&name.ends_with(".PNG")&&data.starts_with("\x89PNG\r\n\x1a\n")){
            if(const int id=Id(name.substr(4,3));id>=0)pictures[id]=data;
        }else if(name.ends_with(".SFM")||name.ends_with(".ESFM")){
            const auto stem=name.substr(0,name.find('.'));
            const int rank=!preferred.empty()&&stem==preferred?3:stem=="TROP"?2:stem=="TROP_01"?1:0;
            if(rank>text_rank&&IsText(data)){text=data;text_rank=rank;}
        }
    }
    Set set;
    if(!text.empty())set.trophies=ParseTrophyText(text);
    set.named=!set.trophies.empty();
    if(set.named){
        for(auto& row:set.trophies)if(const auto found=pictures.find(row.id);found!=pictures.end())row.png=found->second;
    }else for(const auto& [id,png]:pictures){Trophy row;row.id=id;row.png=png;set.trophies.push_back(std::move(row));}
    if(set.trophies.empty())return std::nullopt;
    const auto mark=[](auto& bits,int id){bits[static_cast<unsigned>(id)/32]|=std::uint32_t{1}<<(id%32);};
    for(const auto& row:set.trophies){
        mark(set.valid,row.id);
        if(row.tier=="platinum"&&set.platinum<0)set.platinum=row.id;
    }
    if(set.platinum>=0){
        bool any=false;
        for(const auto& row:set.trophies)if(row.id!=set.platinum&&row.requires_platinum==set.platinum){mark(set.required,row.id);any=true;}
        if(!any)set.platinum=-1; // Never hand out a platinum whose requirements are unknown.
    }
    return set;
}
}
