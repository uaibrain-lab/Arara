// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
#include "jadyx/storage/ps2_save_icon.h"

namespace Jadyx {
// Offline, strict PS2 filesystem deletion. Never edits the caller's image on error.
// No WinRT or emulator state: the console and portal can share this implementation.
class Ps2SaveDelete {
public:
    struct Record {std::string id, title_sjis;std::size_t bytes{};std::vector<std::uint32_t> icon;std::vector<std::uint8_t> icon_model;};
private:
    using Byte=std::uint8_t;
    using U32=std::uint32_t;
    using Cluster=std::array<Byte,1024>;
    static constexpr U32 End=0xffffffffu, Free=0x7fffffffu, Used=0x80000000u;
    std::vector<Byte>& image;
    U32 clusters{},offset{},usable{},stride{};
    std::vector<U32> fat_physical;
    std::vector<Cluster> fat;
    std::vector<bool> owners,selected,dirty;
    struct Failure { const char* reason; };
    static void require(bool ok,const char* reason="ps2_card_fat"){if(!ok)throw Failure{reason};}
    static U32 read16(const Byte* p){return U32(p[0])|(U32(p[1])<<8);}
    static U32 read32(const Byte* p){return read16(p)|(read16(p+2)<<16);}
    static void put32(Byte* p,U32 n){for(unsigned i=0;i<4;++i)p[i]=Byte(n>>(8*i));}
    static bool live(const Byte* p){return (read16(p)&0x8000)!=0;}
    static bool dir(const Byte* p){return (read16(p)&0x8030)==0x8020;}
    static bool file(const Byte* p){return (read16(p)&0x8030)==0x8010;}
    static std::string name(const Byte* p){
        const auto* a=p+64;const auto* e=std::find(a,a+32,Byte(0));
        return std::string(reinterpret_cast<const char*>(a),e-a);
    }
    static bool safe(std::string_view n){
        return !n.empty()&&n.size()<=32&&n!="."&&n!=".."&&std::none_of(n.begin(),n.end(),[](unsigned char c){return c<32||c==127||c=='/'||c==92;});
    }
    static std::array<Byte,3> ecc(const Byte* p){
        static const auto columns=[]{
            std::array<Byte,256> result{};
            for(unsigned n=0;n<256;++n)for(unsigned j=0;j<7;++j){
                constexpr unsigned m[]={0x55,0x33,0x0f,0,0xaa,0xcc,0xf0};
                result[n]|=Byte((std::popcount(n&m[j])&1)<<j);
            }
            return result;
        }();
        unsigned c=0x77,l=0x7f,r=0x7f;
        for(unsigned i=0;i<128;++i){c^=columns[p[i]];if(std::popcount(unsigned(p[i]))&1){l^=~i;r^=i;}}
        return {Byte(c),Byte(l&0x7f),Byte(r)};
    }
    Cluster read(U32 n) const {
        require(n<clusters);
        Cluster out{};
        for(unsigned i=0;i<2;++i){
            const auto* p=image.data()+(std::size_t(n)*2+i)*stride;
            if(stride==528)for(unsigned j=0;j<4;++j){auto e=ecc(p+128*j);require(std::equal(e.begin(),e.end(),p+512+j*3),"ps2_card_ecc");}
            std::copy_n(p,512,out.data()+512*i);
        }
        return out;
    }
    void write(U32 n,const Cluster& c){
        for(unsigned i=0;i<2;++i){
            auto* p=image.data()+(std::size_t(n)*2+i)*stride;
            std::copy_n(c.data()+512*i,512,p);
            if(stride==528)for(unsigned j=0;j<4;++j){auto e=ecc(p+128*j);std::copy(e.begin(),e.end(),p+512+j*3);}
        }
    }
    U32 get(U32 n) const {require(n<usable);return read32(fat[n/256].data()+(n%256)*4);}
    std::vector<U32> claim(U32 start,U32 count,bool remove){
        require(count<=usable);
        if(!count){require(start==End);return {};}
        std::vector<U32> result;result.reserve(count);
        U32 n=start;
        for(U32 i=0;i<count;++i){
            require(n<usable&&!owners[n]);owners[n]=true;selected[n]=remove;result.push_back(n);++claimed;
            const auto next=get(n);
            if(i+1==count)require(next==End);
            else{require(next!=End&&(next&Used));n=next&Free;}
        }
        return result;
    }
    std::vector<Byte> directory(const std::vector<U32>& chain,U32 count) const {
        std::vector<Byte> out(std::size_t(count)*512);
        for(std::size_t i=0;i<chain.size();++i){auto c=read(offset+chain[i]);std::copy_n(c.data(),std::min<std::size_t>(1024,out.size()-i*1024),out.data()+i*1024);}
        require(count>=2&&dir(out.data())&&name(out.data())=="."&&dir(out.data()+512)&&name(out.data()+512)=="..");
        return out;
    }
    std::vector<U32> root_chain;
    std::vector<Byte> root_data;
    std::vector<std::string> names;
    std::vector<Record> records;
    std::size_t claimed{};
    bool render_icons{};
    std::size_t icon_budget=128,model_budget=24*1024*1024;
    std::size_t target_index=0;
    void walk(const std::vector<Byte>& data,unsigned depth,bool remove,std::string_view target){
        require(depth<=16);
        std::vector<std::string> seen;
        for(std::size_t i=2;i<data.size()/512;++i){
            const Byte* e=data.data()+512*i;if(!live(e))continue;
            const auto n=name(e);require(safe(n)&&std::find(seen.begin(),seen.end(),n)==seen.end());seen.push_back(n);
            const auto len=read32(e+4),start=read32(e+16);
            const bool match=depth==0&&dir(e)&&n==target;
            if(depth==0&&dir(e))names.push_back(n);
            if(match)target_index=i;
            if(dir(e)){
                require(len>=2&&len<=4096);
                const auto before=claimed;
                const auto chain=claim(start,(len+1)/2,remove||match);
                const auto child=directory(chain,len);
                walk(child,depth+1,remove||match,target);
                if(depth==0){
                    Record rec{n,{},(claimed-before)*1024};
                    // Metadata is cosmetic. It must not make an otherwise valid
                    // save inaccessible if icon.sys has damaged data ECC.
                    for(std::size_t j=2;j<child.size()/512;++j){
                        const auto* icon=child.data()+j*512;
                        if(!file(icon)||name(icon)!="icon.sys"||read32(icon+4)<260)continue;
                        try{
                            const auto payload=read(offset+read32(icon+16));
                            if(std::memcmp(payload.data(),"PS2D",4)==0){
                                const auto* first=payload.data()+192;
                                const auto* last=std::find(first,first+68,Byte(0));
                                rec.title_sjis.assign(reinterpret_cast<const char*>(first),last-first);
                                if(render_icons&&icon_budget&&read32(icon+4)>=324){
                                    const auto* a=payload.data()+260;const auto* z=std::find(a,a+64,Byte(0));
                                    const std::string model(reinterpret_cast<const char*>(a),z-a);
                                    for(std::size_t k=2;k<child.size()/512;++k){
                                        const auto* model_entry=child.data()+k*512;const auto length=read32(model_entry+4);
                                        if(!file(model_entry)||name(model_entry)!=model||!length||length>2*1024*1024)continue;
                                        std::vector<Byte> raw;raw.reserve(length);auto cluster=read32(model_entry+16);
                                        for(std::size_t left=length;left;){
                                            const auto block=read(offset+cluster);const auto take=std::min<std::size_t>(left,1024);
                                            raw.insert(raw.end(),block.begin(),block.begin()+take);left-=take;
                                            if(left)cluster=get(cluster)&Free;
                                        }
                                        --icon_budget;rec.icon=RenderPs2SaveIcon(raw);
                                        if(!rec.icon.empty()&&raw.size()<=model_budget&&Ps2IconLoopSeconds(raw)>0){model_budget-=raw.size();rec.icon_model=std::move(raw);}break;
                                    }
                                }
                            }
                        }catch(const Failure&){}
                        break;
                    }
                    records.push_back(std::move(rec));
                }
            }else if(file(e)){
                claim(start,U32((std::uint64_t(len)+1023)/1024),remove);
            }else require(false);
        }
    }
    explicit Ps2SaveDelete(std::vector<Byte>& bytes,std::string_view target,bool icons=false):image(bytes),render_icons(icons){
        require(image.size()>=8388608&&std::memcmp(image.data(),"Sony PS2 Memory Card Format ",28)==0,"ps2_card_format");
        const auto* sb=image.data();clusters=read32(sb+48);offset=read32(sb+52);
        const auto limit=read32(sb+56),erase=read16(sb+44),good=std::min(read32(sb+64),read32(sb+68));
        require((clusters==8192||clusters==16384||clusters==32768||clusters==65536)&&read16(sb+40)==512&&read16(sb+42)==2&&read32(sb+60)==0&&offset>=2&&offset<clusters&&erase&&erase%2==0&&limit<=clusters-offset,"ps2_card_format");
        stride=image.size()==std::size_t(clusters)*1056?528:image.size()==std::size_t(clusters)*1024?512:0;
        const auto bound=std::uint64_t(good)*erase/2;
        require(stride&&bound>offset&&bound<=clusters,"ps2_card_format");usable=std::min<std::uint64_t>(limit,bound-offset);require(usable>0);
        for(unsigned i=0;i<32;++i)require(read32(sb+208+i*4)==End,"ps2_card_badblocks");
        std::vector<bool> metadata(offset);metadata[0]=true;
        Cluster indirect{};
        for(U32 i=0;i<(usable+255)/256;++i){
            if(i%256==0){const auto p=read32(sb+80+4*(i/256));require(p&&p<offset&&!metadata[p]);metadata[p]=true;indirect=read(p);}
            const auto p=read32(indirect.data()+4*(i%256));require(p&&p<offset&&!metadata[p]);metadata[p]=true;
            fat_physical.push_back(p);fat.push_back(read(p));
        }
        owners.resize(usable);selected.resize(usable);dirty.resize(fat.size());
        const auto root=read(offset);const auto count=read32(root.data()+4);require(count>=2&&count<=4096);
        root_chain=claim(0,(count+1)/2,false);root_data=directory(root_chain,count);
        walk(root_data,0,false,target);
    }
public:
    struct Result {std::string error;std::vector<std::string> saves;std::size_t freed{};std::vector<Record> records;};
    // Independent server-side gate for the MCMAN write-recovery markers.
    // An offline save import must never publish a card with an active journal.
    static bool HasCleanJournal(const std::vector<Byte>& bytes){
        if(bytes.size()<512)return false;
        const auto* sb=bytes.data();
        const auto clusters=read32(sb+48),erase=read16(sb+44),backup=read32(sb+68);
        const auto stride=bytes.size()==std::uint64_t(clusters)*1056?528u:
                          bytes.size()==std::uint64_t(clusters)*1024?512u:0u;
        if(!stride||erase<2||std::uint64_t(backup)*erase+erase>std::uint64_t(clusters)*2)return false;
        const auto page=std::uint64_t(backup)*erase*stride;
        const auto erased=[&](U32 value){return value==End||((sb[337]&0x10)&&value==0);};
        return erased(read32(sb+page))&&erased(read32(sb+page+stride));
    }
    static Result Inspect(std::vector<Byte>& image,bool icons=false){
        try{Ps2SaveDelete fs(image,{},icons);return {{},std::move(fs.names),0,std::move(fs.records)};}
        catch(const Failure& e){return {e.reason,{},0};}
    }
    static Result Apply(std::vector<Byte>& image,std::string_view target){
        try{
            require(safe(target),"ps2_save_format");Ps2SaveDelete fs(image,target);
            require(fs.target_index>=2,"ps2_save_format");
            // Preflight is complete. Keep unrelated root pages and all data
            // clusters unchanged; only the selected root entry and FAT change.
            const auto i=fs.target_index;const auto root=fs.root_chain[i/2];
            auto c=fs.read(fs.offset+root);c[(i%2)*512+1]&=0x7f;
            std::size_t freed=0;
            for(U32 n=0;n<fs.usable;++n)if(fs.selected[n]){
                put32(fs.fat[n/256].data()+(n%256)*4,Free);fs.dirty[n/256]=true;++freed;
            }
            fs.names.erase(std::find(fs.names.begin(),fs.names.end(),target));
            // All allocations and throwing checks are before the writes.
            fs.write(fs.offset+root,c);
            for(std::size_t j=0;j<fs.dirty.size();++j)if(fs.dirty[j])fs.write(fs.fat_physical[j],fs.fat[j]);
            return {{},std::move(fs.names),freed*1024};
        }catch(const Failure& e){return {e.reason,{},0};}
    }
};
} // namespace Jadyx
