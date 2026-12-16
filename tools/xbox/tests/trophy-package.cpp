// SPDX-License-Identifier: GPL-3.0-or-later
// g++ -std=c++20 -fsanitize=address,undefined -Isrc tools/xbox/tests/trophy-package.cpp
#undef NDEBUG
#include "jadyx/achievements/trophy_package.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <memory>
using namespace Jadyx::Trophies;
static void Put(std::string& out,std::size_t at,std::uint64_t value,unsigned size){
    for(unsigned i=0;i<size;++i)out[at+i]=static_cast<char>(value>>(8*(size-1-i)));
}
static std::string Package(const std::vector<std::pair<std::string,std::string>>& files){
    std::string out(96+files.size()*64,'\0');
    Put(out,0,0xDCA24D00,4);Put(out,4,3,4);Put(out,16,files.size(),4);Put(out,20,64,4);
    for(std::size_t i=0;i<files.size();++i){
        std::memcpy(&out[96+i*64],files[i].first.data(),files[i].first.size());
        Put(out,96+i*64+32,out.size(),8);Put(out,96+i*64+40,files[i].second.size(),8);
        out+=files[i].second;
    }
    Put(out,8,out.size(),8);return out;
}
int main(){
    const std::string png="\x89PNG\r\n\x1a\nxx";
    const std::string xml="<?xml version=\"1.0\"?><trophyconf version=\"1.1\">"
        "<trophy id=\"000\" hidden=\"no\" ttype=\"P\" pid=\"-1\"><name>All</name><detail>d</detail></trophy>"
        "<trophy id=\"001\" hidden=\"yes\" ttype=\"B\" pid=\"000\"><name>Up &amp; &lt;down&gt; &amp;lt;</name><detail>e</detail></trophy>"
        "<trophy id=\"002\" hidden=\"no\" ttype=\"G\" pid=\"000\"><name>Two</name><detail>f</detail></trophy>"
        "<trophy id=\"003\" hidden=\"no\" ttype=\"S\" pid=\"-1\"><name>Extra</name><detail>g</detail></trophy></trophyconf>";
    {   // Encrypted names: real pictures and ids, and no claim beyond them.
        const auto bytes=Package({{"TROP.ESFM","\x13\x37garbage"},{"ICON0.PNG",png},{"TROP001.PNG",png},{"TROP000.PNG",png}});
        const auto set=ReadTrophyPackage(bytes);
        assert(set&&!set->named&&set->trophies.size()==2&&set->trophies[0].id==0&&set->trophies[1].png==png);
        assert(set->valid[0]==3&&set->required[0]==0&&set->platinum==-1&&set->trophies[0].title.empty());
    }
    {   // Readable names, in the player's language when the package has it.
        auto pt=xml;pt.replace(pt.find("All"),3,"Tudo");
        const auto bytes=Package({{"TROP.SFM",xml},{"TROP_17.SFM",pt},{"TROP002.PNG",png}});
        const auto set=ReadTrophyPackage(bytes,"TROP_17"),plain=ReadTrophyPackage(bytes,"TROP_02");
        assert(set&&set->named&&set->trophies.size()==4&&set->trophies[0].title=="Tudo");
        assert(plain->trophies[0].title=="All"&&plain->trophies[1].title=="Up & <down> &lt;");
        assert(set->platinum==0&&set->required[0]==6&&set->valid[0]==15&&set->trophies[1].hidden);
        assert(set->trophies[2].png==png&&set->trophies[2].tier=="gold"&&set->trophies[3].png.empty());
        // Every truncation and every damaged byte of the tables is refused or read in bounds.
        for(std::size_t n=0;n<bytes.size();++n){
            const std::unique_ptr<char[]> cut{new char[n+1]};std::memcpy(cut.get(),bytes.data(),n);
            (void)ReadTrophyPackage({cut.get(),n},"TROP_17");
        }
        for(std::size_t n=0;n<96+3*64;++n)for(int b:{0,255,64}){auto bad=bytes;bad[n]=char(b);(void)ReadTrophyPackage(bad);}
    }
    assert(!ReadTrophyPackage("")&&!ReadTrophyPackage(std::string(200,'\0')));
    std::puts("PASS trophy package");
}
