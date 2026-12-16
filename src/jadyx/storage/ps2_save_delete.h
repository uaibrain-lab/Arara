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
    struct Record {std::string id, title_sjis;std::size_t bytes{};std::vector<std::uint32_t> icon;std::vector<std::uint8_t> icon_model,delete_model,copy_model;};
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
                                    auto load_model=[&](unsigned field){
                                        if(read32(icon+4)<field+64)return std::vector<Byte>{};
                                        const auto* a=payload.data()+field;const auto* z=std::find(a,a+64,Byte(0));
                                        const std::string model(reinterpret_cast<const char*>(a),z-a);
                                        for(std::size_t k=2;k<child.size()/512;++k){
                                            const auto* e=child.data()+k*512;const auto length=read32(e+4);
                                            if(!file(e)||name(e)!=model||!length||length>2*1024*1024)continue;
                                            std::vector<Byte> raw;raw.reserve(length);auto cluster=read32(e+16);
                                            for(std::size_t left=length;left;){
                                                const auto block=read(offset+cluster);const auto take=std::min<std::size_t>(left,1024);
                                                raw.insert(raw.end(),block.begin(),block.begin()+take);left-=take;
                                                if(left)cluster=get(cluster)&Free;
                                            }
                                            return raw;
                                        }
                                        return std::vector<Byte>{};
                                    };
                                    auto raw=load_model(260);--icon_budget;rec.icon=RenderPs2SaveIcon(raw);
                                    if(!rec.icon.empty()&&raw.size()<=model_budget&&Ps2IconLoopSeconds(raw)>0){model_budget-=raw.size();rec.icon_model=std::move(raw);}
                                    auto operation_model=[&](unsigned field){
                                        if(model_budget==0)return std::vector<Byte>{};
                                        auto model=load_model(field);
                                        if(model.size()>model_budget||model.empty()||RenderPs2SaveIcon(model).empty())return std::vector<Byte>{};
                                        model_budget-=model.size();return model;
                                    };
                                    rec.delete_model=operation_model(388);rec.copy_model=operation_model(324);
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
    struct Tree {
        std::array<Byte,512> entry{};
        std::vector<Tree> children;
        std::vector<Byte> data;
    };
private:
    std::vector<U32> chain(U32 first,U32 count) const {
        std::vector<U32> result;result.reserve(count);
        for(U32 i=0;i<count;++i){
            require(first<usable&&owners[first]);result.push_back(first);
            const auto next=get(first);
            if(i+1==count)require(next==End);
            else{require(next!=End&&(next&Used));first=next&Free;}
        }
        return result;
    }
    Tree export_tree(const Byte* e) const {
        Tree out;std::copy_n(e,512,out.entry.begin());
        const auto len=read32(e+4),first=read32(e+16);
        if(dir(e)){
            const auto data=directory(chain(first,(len+1)/2),len);
            for(std::size_t i=2;i<data.size()/512;++i)if(live(data.data()+i*512))out.children.push_back(export_tree(data.data()+i*512));
        }else{
            require(file(e));out.data.reserve(len);
            for(auto c:chain(first,U32((std::uint64_t(len)+1023)/1024))){
                auto bytes=read(offset+c);const auto take=std::min<std::size_t>(1024,len-out.data.size());
                out.data.insert(out.data.end(),bytes.begin(),bytes.begin()+take);
            }
        }
        return out;
    }
    static std::size_t measure(const Tree& node){
        if(file(node.entry.data()))return (node.data.size()+1023)/1024;
        std::size_t total=(node.children.size()+3)/2;
        for(const auto& child:node.children)total+=measure(child);
        return total;
    }
    void set(U32 n,U32 value){put32(fat[n/256].data()+4*(n%256),value);dirty[n/256]=true;}
    std::vector<U32> allocate(std::size_t count){
        std::vector<U32> result;result.reserve(count);
        for(U32 i=1;i<usable&&result.size()<count;++i)if(!owners[i]&&get(i)==Free)result.push_back(i);
        require(result.size()==count,"ps2_card_full");
        for(std::size_t i=0;i<count;++i){owners[result[i]]=true;set(result[i],i+1<count?Used|result[i+1]:End);}
        return result;
    }
    void write_data(const std::vector<U32>& list,std::span<const Byte> data){
        for(std::size_t i=0;i<list.size();++i){
            Cluster c{};const auto take=std::min<std::size_t>(1024,data.size()-i*1024);
            std::copy_n(data.data()+i*1024,take,c.data());write(offset+list[i],c);
        }
    }
    static std::array<Byte,512> dot(std::array<Byte,512> e,bool parent,U32 cluster,U32 index){
        e[0]=parent?0x26:0x27;e[1]=parent?0xa4:0x84;put32(e.data()+4,0);
        put32(e.data()+16,cluster);put32(e.data()+20,index);
        std::fill_n(e.data()+64,32,Byte(0));e[64]='.';if(parent)e[65]='.';
        return e;
    }
    std::array<Byte,512> store(const Tree& node,U32 parent,U32 position,U32 grandparent,U32 parent_position){
        auto e=node.entry;put32(e.data()+20,0);
        if(file(e.data())){
            auto list=allocate((node.data.size()+1023)/1024);
            put32(e.data()+4,U32(node.data.size()));put32(e.data()+16,list.empty()?End:list.front());
            write_data(list,node.data);return e;
        }
        const auto count=U32(node.children.size()+2);auto list=allocate((count+1)/2);
        put32(e.data()+4,count);put32(e.data()+16,list.front());
        std::vector<Byte> data(std::size_t(count)*512);
        const auto self=dot(e,false,parent,position),up=dot(e,true,grandparent,parent_position);
        std::copy(self.begin(),self.end(),data.begin());std::copy(up.begin(),up.end(),data.begin()+512);
        for(std::size_t i=0;i<node.children.size();++i){
            auto child=store(node.children[i],list.front(),U32(i+2),parent,position);
            std::copy(child.begin(),child.end(),data.begin()+(i+2)*512);
        }
        write_data(list,data);return e;
    }
    static std::string fold(std::string s){for(auto& c:s)if(c>='A'&&c<='Z')c+=32;return s;}
    void import_tree(const Tree& tree){
        const auto wanted=fold(name(tree.entry.data()));const auto count=root_data.size()/512;
        std::size_t slot=count;
        for(std::size_t i=2;i<count;++i){
            const auto* e=root_data.data()+i*512;
            if(live(e))require(fold(name(e))!=wanted,"ps2_save_exists");
            else if(slot==count)slot=i;
        }
        const auto next=slot==count?count+1:count;
        require(next<=4096,"ps2_card_full");
        const auto needed=measure(tree)+(next+1)/2-root_chain.size();
        std::size_t available=0;for(U32 i=1;i<usable;++i)if(!owners[i]&&get(i)==Free)++available;
        require(needed<=available,"ps2_card_full");
        if((next+1)/2>root_chain.size()){
            auto extra=allocate(1);set(root_chain.back(),Used|extra.front());root_chain.push_back(extra.front());
        }
        auto e=store(tree,0,U32(slot),0,0);
        root_data.resize(next*512);std::copy(e.begin(),e.end(),root_data.begin()+slot*512);
        put32(root_data.data()+4,U32(next));write_data(root_chain,root_data);
        for(std::size_t i=0;i<dirty.size();++i)if(dirty[i])write(fat_physical[i],fat[i]);
    }
    static bool same_tree(const Tree& a,const Tree& b){
        auto x=a.entry,y=b.entry;
        // Allocation addresses and compacted directory lengths differ.
        std::fill_n(x.begin()+16,8,Byte(0));std::fill_n(y.begin()+16,8,Byte(0));
        if(dir(x.data())){std::fill_n(x.begin()+4,4,Byte(0));std::fill_n(y.begin()+4,4,Byte(0));}
        if(x!=y||a.data!=b.data||a.children.size()!=b.children.size())return false;
        for(const auto& child:a.children){
            const auto it=std::find_if(b.children.begin(),b.children.end(),[&](const auto& other){return name(other.entry.data())==name(child.entry.data());});
            if(it==b.children.end()||!same_tree(child,*it))return false;
        }
        return true;
    }
    static void validate_tree(const Tree& t,unsigned depth,std::size_t& count,std::size_t& bytes){
        require(depth<=16&&++count<=4096&&safe(name(t.entry.data())),"ps2_save_format");
        if(file(t.entry.data())){
            require(t.children.empty()&&t.data.size()<=64ull*1024*1024-bytes&&read32(t.entry.data()+4)==t.data.size(),"ps2_save_format");
            bytes+=t.data.size();return;
        }
        require(dir(t.entry.data())&&t.data.empty()&&t.children.size()<=4094,"ps2_save_format");
        std::vector<std::string> seen;
        for(const auto& child:t.children){
            auto n=fold(name(child.entry.data()));
            require(std::find(seen.begin(),seen.end(),n)==seen.end(),"ps2_save_format");seen.push_back(std::move(n));
            validate_tree(child,depth+1,count,bytes);
        }
    }
public:
    static std::string TreeName(const Tree& t){return name(t.entry.data());}
    static bool TreeDirectory(const Tree& t){return dir(t.entry.data());}
    static std::size_t TreeClusters(const Tree& t){return measure(t);}
    static bool SameTree(const Tree& a,const Tree& b){return same_tree(a,b);}
    static std::string CheckTree(const Tree& tree){
        try{std::size_t count=0,bytes=0;require(dir(tree.entry.data()),"ps2_save_format");validate_tree(tree,0,count,bytes);return {};}
        catch(const Failure& e){return e.reason;}
    }
    static std::string ExportTree(std::vector<Byte>& source,std::string_view id,Tree& out){
        try{
            require(safe(id),"ps2_save_format");Ps2SaveDelete fs(source,id);
            require(fs.target_index>=2,"ps2_save_format");
            auto tree=fs.export_tree(fs.root_data.data()+fs.target_index*512);
            if(auto error=CheckTree(tree);!error.empty())return error;
            out=std::move(tree);return {};
        }catch(const Failure& e){return e.reason;}
    }
    static std::string ImportTree(std::vector<Byte>& destination,const Tree& tree){
        if(auto error=CheckTree(tree);!error.empty())return error;
        try{
            auto staged=destination;Ps2SaveDelete to(staged,{});to.import_tree(tree);
            Ps2SaveDelete verify(staged,name(tree.entry.data()));require(verify.target_index>=2);
            require(same_tree(tree,verify.export_tree(verify.root_data.data()+verify.target_index*512)));
            destination.swap(staged);return {};
        }catch(const Failure& e){return e.reason;}
    }
    // Transactional raw-to-raw copy, including 512/528 byte page conversion.
    // The original source and destination buffers are untouched on failure.
    static std::string CopySave(std::vector<Byte>& source,std::vector<Byte>& destination,std::string_view id){
        try{
            require(&source!=&destination&&safe(id),"ps2_save_format");
            Ps2SaveDelete from(source,id);require(from.target_index>=2,"ps2_save_format");
            auto tree=from.export_tree(from.root_data.data()+from.target_index*512);
            auto staged=destination;Ps2SaveDelete to(staged,{});
            to.import_tree(tree);
            Ps2SaveDelete verify(staged,id);require(verify.target_index>=2);
            require(same_tree(tree,verify.export_tree(verify.root_data.data()+verify.target_index*512)));
            destination.swap(staged);return {};
        }catch(const Failure& e){return e.reason;}
    }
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
    // Import only adds save directories. Existing root entries, allocation
    // chains and their actual bytes must remain unchanged, not just names/sizes.
    // Read every claimed cluster in the candidate to validate payload ECC too.
    static std::string VerifyImportedSaves(std::vector<Byte>& original,std::vector<Byte>& edited){
        try{
            require(original.size()==edited.size(),"ps2_card_format");
            require(HasCleanJournal(edited),"ps2_card_journal");
            Ps2SaveDelete after(edited,{});
            for(U32 n=0;n<after.usable;++n)if(after.owners[n])after.read(after.offset+n);
            require(!after.names.empty(),"ps2_save_format");
            if(std::all_of(original.begin(),original.end(),[](Byte n){return n==255;}))return {};
            require(HasCleanJournal(original),"ps2_card_journal");
            Ps2SaveDelete before(original,{});
            require(before.offset==after.offset&&before.usable==after.usable&&before.stride==after.stride&&
                    before.clusters==after.clusters,"ps2_card_format");
            require(after.names.size()>before.names.size(),"ps2_save_format");
            require(after.root_chain.size()>=before.root_chain.size()&&
                    std::equal(before.root_chain.begin(),before.root_chain.end(),after.root_chain.begin()),"ps2_card_fat");
            require(after.root_data.size()>=before.root_data.size(),"ps2_card_fat");
            // The root dot length alone can change when new slots are appended.
            require(std::equal(before.root_data.begin(),before.root_data.begin()+4,after.root_data.begin())&&
                    std::equal(before.root_data.begin()+8,before.root_data.begin()+1024,after.root_data.begin()+8),"ps2_card_fat");
            for(std::size_t at=1024;at<before.root_data.size();at+=512){
                const auto* old=before.root_data.data()+at;
                if(live(old))require(std::equal(old,old+512,after.root_data.data()+at),"ps2_save_preservation");
            }
            for(std::size_t at=1024;at<after.root_data.size();at+=512){
                const auto* now=after.root_data.data()+at;
                if(live(now)&&(at>=before.root_data.size()||!live(before.root_data.data()+at)))
                    require(dir(now),"ps2_save_format");
            }
            std::vector<bool> root(before.usable);
            for(auto n:before.root_chain)root[n]=true;
            for(U32 n=0;n<before.usable;++n){
                if(!before.owners[n]||root[n])continue;
                require(after.owners[n]&&before.get(n)==after.get(n),"ps2_save_preservation");
                require(before.read(before.offset+n)==after.read(after.offset+n),"ps2_save_preservation");
            }
            return {};
        }catch(const Failure& e){return e.reason;}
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
