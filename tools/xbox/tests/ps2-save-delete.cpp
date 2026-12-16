// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/storage/ps2_save_delete.h"
#include "jadyx/storage/ps2_folder_tree.h"
#include "jadyx/storage/ps2_card_removal_policy.h"
#include <cassert>
#include <iostream>

using Byte=std::uint8_t;
using U32=std::uint32_t;
static void put(std::vector<Byte>& b,std::size_t at,U32 value,unsigned width=4){
    for(unsigned i=0;i<width;++i)b.at(at+i)=Byte(value>>(i*8));
}
static U32 get(const std::vector<Byte>& b,std::size_t at){
    U32 result=0;for(unsigned i=0;i<4;++i)result|=U32(b.at(at+i))<<(i*8);return result;
}
static std::size_t at(unsigned stride,U32 cluster,U32 byte=0){
    return std::size_t(cluster)*stride*2+(byte/512)*stride+byte%512;
}
static void entry(std::vector<Byte>& b,std::size_t pos,std::string_view name,U32 mode,U32 length,U32 first){
    put(b,pos,mode,2);put(b,pos+4,length);put(b,pos+16,first);
    std::copy(name.begin(),name.end(),b.begin()+pos+64);
}
static void ecc(std::vector<Byte>& b,unsigned stride,U32 cluster){
    if(stride==512)return;
    const auto parity=[](unsigned x){unsigned p=0;while(x){p^=1;x&=x-1;}return p;};
    for(unsigned page=0;page<2;++page){
        const auto pos=at(stride,cluster,page*512);
        for(unsigned chunk=0;chunk<4;++chunk){
            unsigned c=119,l=127,r=127;
            for(unsigned i=0;i<128;++i){
                const unsigned n=b[pos+chunk*128+i];
                const unsigned masks[]={85,51,15,0,170,204,240};
                for(unsigned j=0;j<7;++j)c^=parity(n&masks[j])<<j;
                if(parity(n)){l^=~i;r^=i;}
            }
            b[pos+512+chunk*3]=Byte(c);b[pos+513+chunk*3]=Byte(l&127);b[pos+514+chunk*3]=Byte(r);
        }
    }
}
static std::vector<Byte> make(unsigned stride){
    std::vector<Byte> b(8192u*stride*2);
    const std::string magic="Sony PS2 Memory Card Format ";
    std::copy(magic.begin(),magic.end(),b.begin());
    put(b,40,512,2);put(b,42,2,2);put(b,44,16,2);put(b,48,8192);
    put(b,52,41);put(b,56,8135);put(b,64,1023);put(b,68,1022);put(b,80,8);
    for(unsigned i=0;i<32;++i)put(b,208+i*4,0xffffffff);
    for(unsigned i=0;i<32;++i){
        put(b,at(stride,8,i*4),9+i);
        for(unsigned j=0;j<256;++j)put(b,at(stride,9+i,j*4),0x7fffffff);
    }
    // Root spans two clusters, A contains a nested directory, AB must survive.
    const U32 chains[]={0x80000001,0xffffffff,0x80000003,0xffffffff,0x80000005,
        0xffffffff,0xffffffff,0x80000008,0xffffffff,0xffffffff};
    for(unsigned i=0;i<10;++i)put(b,at(stride,9,i*4),chains[i]);
    auto e=[&](U32 c,U32 p,std::string_view name,U32 mode,U32 len,U32 first){
        entry(b,at(stride,41+c,p*512),name,mode,len,first);
    };
    e(0,0,".",0x8427,4,0);e(0,1,"..",0x8427,0,0);
    e(1,0,"A",0x8427,3,2);e(1,1,"AB",0x8427,3,7);
    e(2,0,".",0x8427,0,0);e(2,1,"..",0x8427,0,0);e(3,0,"SUB",0x8427,3,4);
    e(4,0,".",0x8427,0,2);e(4,1,"..",0x8427,0,0);e(5,0,"DATA",0x8497,1,6);
    e(7,0,".",0x8427,0,0);e(7,1,"..",0x8427,0,0);e(8,0,"DATA",0x8497,1,9);
    b[at(stride,47)]=42;b[at(stride,50)]=99;
    ecc(b,stride,0);ecc(b,stride,8);
    for(unsigned i=9;i<=50;++i)ecc(b,stride,i);
    return b;
}
static void test_icon(){
    constexpr unsigned vertices=3,stride=24;
    std::vector<Byte> icon(20+vertices*stride+20+32768);
    put(icon,0,0x10000);put(icon,4,1);put(icon,8,7);put(icon,16,vertices);
    const std::array<std::array<int,2>,3> corners{{{-4096,-4096},{4096,-4096},{0,4096}}};
    for(unsigned i=0;i<vertices;++i){
        const auto p=20+i*stride;
        put(icon,p,U32(corners[i][0]),2);put(icon,p+2,U32(corners[i][1]),2);
        put(icon,p+12,4096,2);
    }
    const auto texture=20+vertices*stride+20;
    for(std::size_t i=texture;i<icon.size();i+=2)put(icon,i,31,2);
    auto pixels=Jadyx::RenderPs2SaveIcon(icon);
    assert(pixels.size()==Jadyx::Ps2SaveIconSide*Jadyx::Ps2SaveIconSide);
    assert(std::any_of(pixels.begin(),pixels.end(),[](auto c){return (c&0xff000000u)!=0&&(c&0xff0000u)>0;}));
    auto rle=icon;rle.resize(texture+8);put(rle,8,15);
    put(rle,texture,4);put(rle,texture+4,16384,2);put(rle,texture+6,31,2);
    assert(Jadyx::RenderPs2SaveIcon(rle)==pixels);
    auto literal=rle;literal.resize(texture+14);put(literal,texture,10);
    put(literal,texture+4,0xfffe,2);put(literal,texture+6,31,2);put(literal,texture+8,31,2);
    put(literal,texture+10,16382,2);put(literal,texture+12,31,2);
    assert(Jadyx::RenderPs2SaveIcon(literal)==pixels);
    rle.pop_back();assert(Jadyx::RenderPs2SaveIcon(rle).empty());
    icon.resize(texture+3);assert(Jadyx::RenderPs2SaveIcon(icon).empty());
}
static void test_icon_animation(){
    constexpr unsigned stride=32,verts=3,anim=20+stride*verts;
    std::vector<Byte> icon(anim+20+2*(8+2*8)+32768);
    put(icon,0,0x10000);put(icon,4,2);put(icon,8,7);put(icon,16,verts);
    const int corners[3][2]={{-4096,-4096},{4096,-4096},{0,4096}};
    for(unsigned i=0;i<verts;++i){
        const auto p=20+i*stride;
        put(icon,p,U32(corners[i][0]),2);put(icon,p+2,U32(corners[i][1]),2);
        put(icon,p+8,U32(corners[i][0]+2048),2);put(icon,p+10,U32(corners[i][1]),2);
        put(icon,p+20,4096,2);
    }
    auto flt=[&](std::size_t p,float value){put(icon,p,std::bit_cast<U32>(value));};
    put(icon,anim,1);put(icon,anim+4,60);flt(anim+8,1);put(icon,anim+16,2);
    for(unsigned shape=0;shape<2;++shape){
        const auto p=anim+20+shape*24;
        put(icon,p,shape);put(icon,p+4,2);
        flt(p+8,0);flt(p+12,shape?0.0f:1.0f);
        flt(p+16,60);flt(p+20,shape?1.0f:0.0f);
    }
    for(std::size_t p=anim+68;p<icon.size();p+=2)put(icon,p,31,2);
    assert(Jadyx::Ps2IconLoopSeconds(icon)==1.0f);
    const auto a=Jadyx::RenderPs2SaveIcon(icon,0),m=Jadyx::RenderPs2SaveIcon(icon,0.5f),z=Jadyx::RenderPs2SaveIcon(icon,1);
    assert(!a.empty()&&!m.empty()&&!z.empty()&&a!=m&&m!=z&&a!=z);
    const auto clip=Jadyx::BuildPs2IconAnimation(icon);
    assert(clip.seconds==1.0f&&clip.frames.size()==15&&clip.frames.front()==a);
    std::atomic<bool> cancel{true};assert(Jadyx::BuildPs2IconAnimation(icon,&cancel).frames.empty());
    auto bad=icon;put(bad,anim+20,2);assert(Jadyx::BuildPs2IconAnimation(bad).frames.empty());
    bad=icon;put(bad,anim+32,0x7fc00000);assert(Jadyx::BuildPs2IconAnimation(bad).frames.empty());
    bad=icon;put(bad,anim+8,0);assert(Jadyx::Ps2IconLoopSeconds(bad)==0);
}
int main(){
    assert(Jadyx::Ps2CardRemovalReserved("MCD001.PS2"));
    assert(Jadyx::Ps2CardRemovalReserved("Mcd-Multitap1-Slot02.ps2"));
    assert(!Jadyx::Ps2CardRemovalReserved("Unused.ps2"));
    assert(Jadyx::Ps2CardConfigMayReference("[Saves]\nCard2File=UNUSED.PS2\n","Unused.ps2"));
    assert(Jadyx::Ps2CardConfigMayReference("[MemoryCards]\nSlot1_Filename=Unused.ps2","unused.ps2"));
    assert(Jadyx::Ps2CardConfigMayReference("[Folders]\nGameSettings=D:/other","Unused.ps2"));
    assert(!Jadyx::Ps2CardConfigMayReference("[Folders]\nGameSettings=gamesettings\nSavestates=sstates","Unused.ps2"));
    test_icon();test_icon_animation();
    for(unsigned stride:{512u,528u}){
        auto b=make(stride);
        const auto journal=std::size_t(1022)*16*stride;
        assert(!Jadyx::Ps2SaveDelete::HasCleanJournal(b));
        std::fill_n(b.begin()+journal,16*stride,Byte(255));
        assert(Jadyx::Ps2SaveDelete::HasCleanJournal(b));
        auto interrupted=b;put(interrupted,journal+stride,0);
        assert(!Jadyx::Ps2SaveDelete::HasCleanJournal(interrupted));
        auto zero_erased=b;zero_erased[337]=0x10;
        put(zero_erased,journal,0);put(zero_erased,journal+stride,0);
        assert(Jadyx::Ps2SaveDelete::HasCleanJournal(zero_erased));
        auto original=b;
        // Extend the root and add a third save without changing any old save.
        auto imported=b;
        auto fat=[&](U32 n,U32 value){put(imported,at(stride,9,n*4),value);};
        fat(1,0x8000000a);fat(10,0xffffffff);fat(11,0x8000000c);fat(12,0xffffffff);fat(13,0xffffffff);
        put(imported,at(stride,41)+4,5);
        entry(imported,at(stride,51),"NEW",0x8427,3,11);
        entry(imported,at(stride,52),".",0x8427,0,0);
        entry(imported,at(stride,52,512),"..",0x8427,0,0);
        entry(imported,at(stride,53),"DATA",0x8497,1,13);
        imported[at(stride,54)]=71;
        for(auto c:{9u,41u,51u,52u,53u,54u})ecc(imported,stride,c);
        assert(Jadyx::Ps2SaveDelete::VerifyImportedSaves(original,imported).empty());
        auto changed=imported;changed[at(stride,47)]^=1;ecc(changed,stride,47);
        assert(Jadyx::Ps2SaveDelete::VerifyImportedSaves(original,changed)=="ps2_save_preservation");
        changed=imported;changed[at(stride,49)+32]^=1;ecc(changed,stride,49);
        assert(Jadyx::Ps2SaveDelete::VerifyImportedSaves(original,changed)=="ps2_save_preservation");
        changed=imported;changed[at(stride,42)+32]^=1;ecc(changed,stride,42);
        assert(Jadyx::Ps2SaveDelete::VerifyImportedSaves(original,changed)=="ps2_save_preservation");
        assert(Jadyx::Ps2SaveDelete::VerifyImportedSaves(original,original)=="ps2_save_format");
        if(stride==528){
            changed=imported;changed[at(stride,54)]^=1;
            assert(Jadyx::Ps2SaveDelete::VerifyImportedSaves(original,changed)=="ps2_card_ecc");
        }
    }
    {
        using FS=Jadyx::Ps2SaveDelete;
        auto source=make(528),destination=make(512);
        const auto untouched=source;
        FS::Tree original;
        assert(FS::ExportTree(source,"A",original).empty());
        std::vector<Jadyx::Ps2FolderTreeEntry> entries;
        assert(Jadyx::Ps2TreeToFolder(original,entries).empty());
        assert(std::any_of(entries.begin(),entries.end(),[](const auto& e){return e.path=="A/SUB/DATA"&&e.bytes==std::vector<Byte>{42};}));
        assert(std::any_of(entries.begin(),entries.end(),[](const auto& e){return e.path=="A/SUB/_pcsx2_meta/DATA"&&e.bytes.size()==512;}));
        FS::Tree restored;
        assert(Jadyx::Ps2FolderToTree(entries,"A",restored).empty()&&FS::SameTree(original,restored));
        assert(FS::Apply(destination,"A").error.empty());
        assert(FS::ImportTree(destination,restored).empty());
        FS::Tree verified;
        assert(FS::ExportTree(destination,"A",verified).empty()&&FS::SameTree(original,verified)&&source==untouched);
        const auto before=destination;
        assert(FS::ImportTree(destination,restored)=="ps2_save_exists"&&destination==before);
        auto damaged=entries;
        for(auto& e:damaged)if(e.path=="A/SUB/_pcsx2_meta/DATA")e.bytes[64]='X';
        assert(!Jadyx::Ps2FolderToTree(damaged,"A",restored).empty());
        assert(!Jadyx::Ps2TreeHostName("CON.txt")&&!Jadyx::Ps2TreeHostName("../x")&&!Jadyx::Ps2TreeHostName("_pcsx2_meta")&&!Jadyx::Ps2TreeHostName(std::string(1,char(0x81))));
        assert(Jadyx::Ps2TreeHostName("SAVÉ"));
        auto bad=original;bad.children.front().entry[64]='.';
        std::fill(bad.children.front().entry.begin()+65,bad.children.front().entry.begin()+96,0);
        assert(!Jadyx::Ps2TreeToFolder(bad,entries).empty());
    }
    for(unsigned src_stride:{512u,528u})for(unsigned dst_stride:{512u,528u}){
        auto src=make(src_stride),dst=make(dst_stride),original=src;
        assert(Jadyx::Ps2SaveDelete::Apply(dst,"A").error.empty());
        auto old=dst;
        assert(Jadyx::Ps2SaveDelete::CopySave(src,dst,"A").empty());
        assert(src==original);
        const auto state=Jadyx::Ps2SaveDelete::Inspect(dst);
        assert(state.error.empty()&&state.saves==std::vector<std::string>({"A","AB"}));
        assert(state.records[0].bytes==5*1024&&state.records[1].bytes==3*1024);
        assert(std::equal(dst.begin()+at(dst_stride,48),dst.end(),old.begin()+at(dst_stride,48)));
        auto copied=dst;
        assert(Jadyx::Ps2SaveDelete::CopySave(src,dst,"A")=="ps2_save_exists"&&dst==copied);
        assert(!Jadyx::Ps2SaveDelete::CopySave(src,dst,"missing").empty()&&dst==copied);
        assert(Jadyx::Ps2SaveDelete::Apply(dst,"A").error.empty());
        // No deleted root slot: copy forces root directory growth.
        dst=make(dst_stride);auto other=src;
        put(other,at(src_stride,42)+64,'C',1);ecc(other,src_stride,42);
        assert(Jadyx::Ps2SaveDelete::CopySave(other,dst,"C").empty());
        assert(Jadyx::Ps2SaveDelete::Inspect(dst).saves==std::vector<std::string>({"A","AB","C"}));
        auto full=make(dst_stride);assert(Jadyx::Ps2SaveDelete::Apply(full,"A").error.empty());
        for(unsigned n=1;n<8135;++n)if(get(full,at(dst_stride,9+n/256,(n%256)*4))==0x7fffffff)
            put(full,at(dst_stride,9+n/256,(n%256)*4),0x80000000);
        for(unsigned n=9;n<=40;++n)ecc(full,dst_stride,n);
        auto unchanged=full;
        assert(Jadyx::Ps2SaveDelete::CopySave(src,full,"A")=="ps2_card_full"&&full==unchanged);
    }
    for(unsigned stride:{512u,528u}){
        auto b=make(stride),original=b;
        auto before=Jadyx::Ps2SaveDelete::Inspect(b);
        assert(before.error.empty()&&before.saves==std::vector<std::string>({"A","AB"}));
        assert(before.records.size()==2);
        assert(before.records[0].id=="A"&&before.records[0].bytes==5*1024);
        assert(before.records[1].id=="AB"&&before.records[1].bytes==3*1024);
        // The game's display title must not replace the directory identity.
        auto titled=b;const auto icon_entry=at(stride,49);
        std::fill_n(titled.begin()+icon_entry+64,32,Byte(0));
        const std::string icon_name="icon.sys",title="Example Game";
        std::copy(icon_name.begin(),icon_name.end(),titled.begin()+icon_entry+64);
        put(titled,icon_entry+4,260);
        const auto icon_data=at(stride,50);
        std::copy_n("PS2D",4,titled.begin()+icon_data);
        std::copy(title.begin(),title.end(),titled.begin()+icon_data+192);
        ecc(titled,stride,49);ecc(titled,stride,50);
        auto metadata=Jadyx::Ps2SaveDelete::Inspect(titled);
        assert(metadata.error.empty()&&metadata.records[1].id=="AB"&&metadata.records[1].title_sjis==title);
        assert(Jadyx::Ps2SaveDelete::Apply(titled,"AB").error.empty());
        auto invalid=Jadyx::Ps2SaveDelete::Apply(b,"missing");
        assert(!invalid.error.empty()&&b==original);
        auto result=Jadyx::Ps2SaveDelete::Apply(b,"A");
        assert(result.error.empty()&&result.freed==5*1024&&result.saves==std::vector<std::string>({"AB"}));
        assert(Jadyx::Ps2SaveDelete::Inspect(b).saves==result.saves);
        for(unsigned i=2;i<=6;++i)assert(get(b,at(stride,9,i*4))==0x7fffffff);
        assert(std::equal(b.begin()+at(stride,48),b.end(),original.begin()+at(stride,48)));
        auto last=Jadyx::Ps2SaveDelete::Apply(b,"AB");
        assert(last.error.empty()&&last.freed==3*1024&&Jadyx::Ps2SaveDelete::Inspect(b).saves.empty());
        auto alias=original;put(alias,at(stride,49)+16,6);ecc(alias,stride,49);
        auto copy=alias;assert(!Jadyx::Ps2SaveDelete::Apply(alias,"A").error.empty()&&alias==copy);
        if(stride==528){auto corrupt=original;corrupt[at(stride,42)+512]^=1;auto saved=corrupt;
            assert(Jadyx::Ps2SaveDelete::Apply(corrupt,"A").error=="ps2_card_ecc"&&corrupt==saved);}
    }
    std::cout<<"PS2_NATIVE_SAVE_DELETE_OK\n";
}
