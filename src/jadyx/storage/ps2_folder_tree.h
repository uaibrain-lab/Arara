// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/storage/ps2_save_delete.h"
#include <functional>
#include <map>
#include <optional>
namespace Jadyx {
// Portable conversion between native PS2 directory metadata and host folder
// entries. A host adapter must additionally validate each Windows path.
struct Ps2FolderTreeEntry {
    std::string path;
    std::vector<std::uint8_t> bytes;
    bool directory{};
};
inline bool Ps2TreeHostName(std::string_view n){
    if(n.empty()||n.size()>31||n=="."||n==".."||n.back()=='.'||n.back()==' ')return false;
    std::string lower(n);for(auto& c:lower)if(c>='A'&&c<='Z')c+=32;
    if(lower.starts_with("_pcsx2_")||lower.ends_with(".part"))return false;
    const auto stem=lower.substr(0,lower.find('.'));
    if(stem=="con"||stem=="prn"||stem=="aux"||stem=="nul"||(stem.size()==4&&(stem.starts_with("com")||stem.starts_with("lpt"))&&stem[3]>='0'&&stem[3]<='9'))return false;
    for(unsigned char c:n)if(c<32||c==127||std::string_view("/\\:%|?\"<>*").find(c)!=std::string_view::npos)return false;
    // Strict UTF-8; never reinterpret Shift-JIS names as Windows path text.
    for(std::size_t i=0;i<n.size();){
        const auto c=static_cast<unsigned char>(n[i++]);if(c<128)continue;
        unsigned k=0,cp=0,min=0;
        if(c>=0xc2&&c<=0xdf){k=1;cp=c&31;min=0x80;}
        else if(c>=0xe0&&c<=0xef){k=2;cp=c&15;min=0x800;}
        else if(c>=0xf0&&c<=0xf4){k=3;cp=c&7;min=0x10000;}
        else return false;
        if(k>n.size()-i)return false;
        while(k--){auto d=static_cast<unsigned char>(n[i++]);if((d&0xc0)!=0x80)return false;cp=(cp<<6)|(d&63);}
        if(cp<min||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff))return false;
    }
    return true;
}
inline std::string Ps2TreeToFolder(const Ps2SaveDelete::Tree& tree,std::vector<Ps2FolderTreeEntry>& output){
    if(auto error=Ps2SaveDelete::CheckTree(tree);!error.empty())return error;
    std::vector<Ps2FolderTreeEntry> staged;
    auto add=[&](std::string path,std::vector<std::uint8_t> bytes,bool dir){
        if(path.size()>512||staged.size()>=4096)return false;
        staged.push_back({std::move(path),std::move(bytes),dir});return true;
    };
    auto walk=[&](auto&& self,const Ps2SaveDelete::Tree& node,const std::string& parent,unsigned depth)->bool{
        const auto n=Ps2SaveDelete::TreeName(node);
        if(depth>10||!Ps2TreeHostName(n))return false;
        const auto path=parent.empty()?n:parent+"/"+n;
        std::vector<std::uint8_t> meta(node.entry.begin(),node.entry.end());
        if(Ps2SaveDelete::TreeDirectory(node)){
            if(!add(path,{},true)||!add(path+"/_pcsx2_meta_directory",std::move(meta),false))return false;
            if(std::any_of(node.children.begin(),node.children.end(),[](const auto& c){return !Ps2SaveDelete::TreeDirectory(c);})&&!add(path+"/_pcsx2_meta",{},true))return false;
            for(const auto& child:node.children)if(!self(self,child,path,depth+1))return false;
        }else if(!add(path,node.data,false)||!add(parent+"/_pcsx2_meta/"+n,std::move(meta),false))return false;
        return true;
    };
    if(!walk(walk,tree,"",0))return "ps2_filename_encoding";
    output=std::move(staged);return {};
}
inline std::string Ps2FolderToTree(const std::vector<Ps2FolderTreeEntry>& entries,std::string_view root,Ps2SaveDelete::Tree& output){
    using Tree=Ps2SaveDelete::Tree;using Byte=std::uint8_t;
    if(!Ps2TreeHostName(root)||entries.size()>4096)return "ps2_filename_encoding";
    std::map<std::string,const Ps2FolderTreeEntry*> index;
    for(const auto& e:entries)if(!index.emplace(e.path,&e).second)return "ps2_save_format";
    auto find=[&](const std::string& p)->const Ps2FolderTreeEntry*{auto it=index.find(p);return it==index.end()?nullptr:it->second;};
    auto put=[](auto& e,unsigned at,std::uint32_t n){for(unsigned i=0;i<4;++i)e[at+i]=Byte(n>>(i*8));};
    auto walk=[&](auto&& self,const std::string& path,Tree& tree,unsigned depth)->bool{
        if(depth>10)return false;
        const auto pos=path.rfind('/');const auto n=path.substr(pos==std::string::npos?0:pos+1);
        if(!Ps2TreeHostName(n))return false;
        const auto* item=find(path);if(!item)return false;
        const auto parent=pos==std::string::npos?std::string{}:path.substr(0,pos);
        const auto* meta=find(item->directory?path+"/_pcsx2_meta_directory":parent+"/_pcsx2_meta/"+n);
        if(meta){
            if(meta->directory||meta->bytes.size()<96||meta->bytes.size()>512)return false;
            std::copy(meta->bytes.begin(),meta->bytes.end(),tree.entry.begin());
            const auto mode=unsigned(tree.entry[0])|(unsigned(tree.entry[1])<<8);
            if((mode&0x8030)!=(item->directory?0x8020u:0x8010u)||Ps2SaveDelete::TreeName(tree)!=n)return false;
        }else{
            tree.entry[0]=item->directory?0x27:0x97;tree.entry[1]=0x84;
            std::copy(n.begin(),n.end(),tree.entry.begin()+64);
            constexpr Byte date[]={0,0,0,0,1,1,0xd0,7};
            std::copy_n(date,8,tree.entry.begin()+8);std::copy_n(date,8,tree.entry.begin()+24);
        }
        if(!item->directory){
            if(item->bytes.size()>64ull*1024*1024)return false;
            tree.data=item->bytes;put(tree.entry,4,static_cast<std::uint32_t>(tree.data.size()));return true;
        }
        const auto prefix=path+"/";
        for(const auto& [p,entry]:index){
            if(!p.starts_with(prefix))continue;
            const auto tail=std::string_view(p).substr(prefix.size());
            if(tail.find('/')!=std::string_view::npos||tail.starts_with("_pcsx2_"))continue;
            Tree child;if(!self(self,p,child,depth+1))return false;
            tree.children.push_back(std::move(child));
        }
        put(tree.entry,4,static_cast<std::uint32_t>(tree.children.size()+2));return true;
    };
    Tree staged;
    if(!walk(walk,std::string(root),staged,0)||!Ps2SaveDelete::TreeDirectory(staged))return "ps2_save_format";
    if(auto error=Ps2SaveDelete::CheckTree(staged);!error.empty())return error;
    output=std::move(staged);return {};
}
} // namespace Jadyx
