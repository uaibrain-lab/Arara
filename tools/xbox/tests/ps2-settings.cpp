// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/library/engine_settings.h"
#include "jadyx/library/ps2_cover_lookup.h"
#include "jadyx/library/cover_geometry.h"
#include "jadyx/app/ps2_pause_navigation.h"
#include "jadyx/library/ps2_live_graphics.h"
#include "jadyx/ui/arara_startup_chime.h"
#include <cassert>
#include <iostream>
#include <set>
#include <utility>
using namespace Jadyx;
int main() {
    constexpr auto near=[](float actual,float expected){return actual>=expected-0.001f&&actual<=expected+0.001f;};
    constexpr auto portrait=FitCover(300,450,240,240);
    static_assert(near(portrait.width,160)&&near(portrait.height,240));
    constexpr auto square=FitCover(256,256,240,240);
    static_assert(near(square.width,240)&&near(square.height,240));
    constexpr auto landscape=FitCover(400,200,240,240);
    static_assert(near(landscape.width,240)&&near(landscape.height,120));
    assert(FitCover(0,450,240,240).width==0);
    assert(Ps2Cover::SerialFromText("Game (SLUS_203.12).chd")=="SLUS-20312");
    assert(Ps2Cover::SerialFromText("Game [sles-12345].ps2.iso")=="SLES-12345");
    assert(Ps2Cover::SerialFromText("Game SLUS-123456.iso").empty());
    assert(Ps2Cover::SerialFromText("SLUS-12345 SLES-54321.iso").empty());
    assert(Ps2Cover::CoverUrl("SLUS-20312").ends_with("/SLUS-20312.jpg"));
    assert(Ps2Cover::CoverUrl("../other").empty());
    assert(!Ps2Cover::IsJpeg("<html>"));
    assert(Ps2Cover::IsJpeg(std::string("\xff\xd8\xff\xd9",4)));
    // Synthetic ISO9660 metadata: serial must come from BOOT2, not the filename.
    {
        const auto fixture=std::filesystem::temp_directory_path()/"arara-ps2-cover-fixture.iso";
        struct Cleanup {std::filesystem::path p;~Cleanup(){std::error_code ec;std::filesystem::remove(p,ec);}} cleanup{fixture};
        std::vector<unsigned char> image(24*2048);
        const auto put=[&](std::size_t off,std::uint32_t n){for(unsigned i=0;i<4;++i)image[off+i]=static_cast<unsigned char>(n>>(i*8));};
        const std::size_t pvd=16*2048,dir=20*2048,cnf=21*2048;
        image[pvd]=1;std::copy_n("CD001",5,image.begin()+pvd+1);
        image[pvd+156]=34;put(pvd+158,20);put(pvd+166,2048);
        constexpr std::string_view name="SYSTEM.CNF;1",boot="BOOT2 = cdrom0:\\SLUS_203.12;1\r\n";
        image[dir]=46;put(dir+2,21);put(dir+10,static_cast<std::uint32_t>(boot.size()));
        image[dir+32]=static_cast<unsigned char>(name.size());
        std::copy(name.begin(),name.end(),image.begin()+dir+33);
        std::copy(boot.begin(),boot.end(),image.begin()+cnf);
        const auto write=[&](){std::ofstream out(fixture,std::ios::binary|std::ios::trunc);out.write(reinterpret_cast<const char*>(image.data()),image.size());assert(out.good());};
        write();assert(Ps2Cover::IsoSerial(fixture)=="SLUS-20312");
        put(dir+2,999999);write();assert(Ps2Cover::IsoSerial(fixture).empty());
        put(dir+2,21);image[dir]=2;write();assert(Ps2Cover::IsoSerial(fixture).empty());
    }
    for(const auto& key:Ps2LiveGraphicsChanges::Keys)assert(Ps2LiveGraphicsChanges::Row(key)<Ps2Rows.size());
    Ps2LiveGraphicsChanges live;
    assert(live.Empty());
    live.Record(-1);live.Record(4*256+100);assert(live.Empty()); // Speeds are for the session.
    live.Record(1*256+80);live.Record(9*256+1);live.Record(33*256+1);
    {
        const auto kept=live.Update("[Audio]\nVolume=70\n");assert(kept);
        const auto parsed=ParsePs2Graphics(*kept);
        for(std::size_t k=0;k<Ps2Rows.size();++k){
            const std::string_view section=Ps2Rows[k].section,key=Ps2Rows[k].key;
            if(section=="Audio"&&key=="Volume")assert(parsed.values[k]==80);
            if(section=="Graphics"&&(key=="Widescreen"||key=="ShowFPS"))assert(parsed.values[k]==1);
        }
    }
    live.Clear();
    live.Record(17*256+6);live.Record(23*256+8);live.Record(18*256+3);
    const auto saved=live.Update("[Audio]\nVolume=70\n[System]\nBiosFile=my-bios.bin\n[Graphics]\nResolution=2\n[Unknown]\nKeep=yes\n");
    assert(saved&&saved->find("Keep=yes")!=std::string::npos);
    const auto parsed_live=ParsePs2Graphics(*saved);
    assert(parsed_live.values[Ps2ImageProfileIndex("Resolution")]==6);
    assert(parsed_live.values[Ps2ImageProfileIndex("Anisotropy")]==3);
    assert(parsed_live.values[Ps2ImageProfileIndex("Aspect")]==2);
    live.Record(17*256+9);assert(!live.Update(*saved));
    live.Record(17*256+8);assert(live.Update(*saved));
    constexpr int aspect_values[]{3,0,1,2,4,5};
    for(int native_aspect=0;native_aspect<6;++native_aspect){
        live.Record(18*256+native_aspect);
        const auto updated=live.Update(*saved);
        assert(updated);
        const auto profile=ParsePs2Graphics(*updated);
        const auto k=Ps2ImageProfileIndex("Aspect");
        assert(profile.values[k]==aspect_values[native_aspect]);
        assert(ParsePs2Graphics(SerializePs2Graphics(profile)).values[k]==aspect_values[native_aspect]);
        assert(!Ps2SettingLabel(k,aspect_values[native_aspect],true).empty());
    }
    live.Record(18*256+6);assert(!live.Update(*saved));
    live.Clear();assert(live.Empty());
    assert(Ps2Pause::Categories[0][2]==11);
    assert(Ps2Pause::Lengths[2]==7);
    for(unsigned bank=0;bank<3;++bank){
        const auto row=Ps2Pause::SettingsRow(bank);
        assert(Ps2Pause::SettingsBank(row)==static_cast<int>(bank));
        assert(std::find(std::begin(Ps2Pause::Categories[2]),std::begin(Ps2Pause::Categories[2])+Ps2Pause::Lengths[2],row)!=std::begin(Ps2Pause::Categories[2])+Ps2Pause::Lengths[2]);
        assert(bank*16+Ps2Pause::BankLength(bank)-1<48);
    }
    assert(Ps2Pause::SettingsBank(7)==-1&&Ps2Pause::SettingsBank(8)==-1);
    const auto chime=Startup::MakeChime();
    assert(chime.size()==std::size_t{Startup::SampleCount}*Startup::Channels);
    assert(chime.front()==0&&chime.back()==0);
    assert(std::any_of(chime.begin(),chime.end(),[](auto s){return s>1000;}));
    assert(std::all_of(chime.begin(),chime.end(),[](auto s){return s>-16000&&s<16000;}));
    assert(chime==Startup::MakeChime());
    std::set<std::pair<std::string_view,std::string_view>> keys;
    std::size_t bindings=0, tested=0;
    Ps2GraphicsSettings settings;
    for(std::size_t k=0;k<Ps2Rows.size();++k) {
        const auto& row=Ps2Rows[k];
        assert(row.section && row.key && row.en && row.pt);
        assert(row.min<=row.max && row.step>0);
        if(*row.key) assert(keys.emplace(row.section,row.key).second);
        if(row.type==Ps2Value::Binding) {++bindings;assert(row.min==0 && row.max==24);}
        for(int value:{row.min,row.max,-1}) {
            (void)Ps2SettingLabel(k,value,false);
            (void)Ps2SettingLabel(k,value,true);
            ++tested;
        }
        if(*row.key && row.type!=Ps2Value::File && row.type!=Ps2Value::AudioEndpoint &&
           row.type!=Ps2Value::UsbEndpoint && row.type!=Ps2Value::UsbBinding) settings.values[k]=row.max;
    }
    assert(bindings==192);
    const auto find=[](std::string_view section,std::string_view key){
        for(std::size_t k=0;k<Ps2Rows.size();++k)if(section==Ps2Rows[k].section&&key==Ps2Rows[k].key)return k;
        return Ps2Rows.size();
    };
    const auto resolution=find("Graphics","Resolution"),volume=find("Audio","Volume"),bios=find("System","BiosFile");
    Ps2GraphicsSettings raw;
    auto defaults=ApplyPs2InitialChoices(raw);
    assert(defaults.values[resolution]==3&&defaults.values[volume]==100);
    assert(defaults.values[find("Graphics","Aspect")]==2&&defaults.values[find("Graphics","Widescreen")]==1);
    assert(defaults.values[find("System","MTVU")]==1);
    // A second controller plays as soon as it connects, and mapping a port connects it.
    assert(defaults.values[find("Controls","P2_ControllerType")]==1);
    {
        std::array<int,Ps2BindingCount> inputs{};
        for(std::size_t i=0;i<inputs.size();++i)inputs[i]=static_cast<int>(i);
        std::swap(inputs[0],inputs[1]);
        const auto mapped=ParsePs2Graphics(UpdatePs2PadBindings("[Controls]\nP2_ControllerType=0\n[Audio]\nVolume=70\n",2,inputs));
        assert(mapped.values[find("Controls","P2_ControllerType")]==1&&mapped.values[volume]==70);
        assert(mapped.values[find("Controls","ControllerType")]==-1);
        for(std::size_t i=0;i<inputs.size();++i)assert(mapped.values[Ps2BindingRows(2)[i]]==inputs[i]);
    }
    assert(Ps2SettingLabel(find("Graphics","Aspect"),5,true)==L"Automático (tela)");
    assert(defaults.files[bios].empty());
    for(const auto& choice:Ps2InitialChoices)
        assert(defaults.values[find(choice.section,choice.key)]==choice.value);
    raw.values[resolution]=1;raw.files[bios]="my-bios.bin";
    auto effective=ApplyPs2InitialChoices(raw);
    assert(effective.values[resolution]==1&&effective.files[bios]=="my-bios.bin");
    Ps2GraphicsSettings per_game;per_game.values[resolution]=3;
    assert(MergePs2Settings(effective,per_game).values[resolution]==3);
    assert(MergePs2Settings(effective,Ps2GraphicsSettings{}).values[resolution]==1);
    raw.values[resolution]=-1;
    CyclePs2GlobalChoice(raw,resolution,false);assert(raw.values[resolution]==4);
    for(int expected=5;expected<=8;++expected){CyclePs2GlobalChoice(raw,resolution,false);assert(raw.values[resolution]==expected);}
    CyclePs2GlobalChoice(raw,resolution,false);assert(raw.values[resolution]==1);
    CyclePs2GlobalChoice(raw,resolution,true);assert(raw.values[resolution]==8);
    for(int scale=1;scale<=8;++scale){
        raw.values[resolution]=scale;
        assert(ParsePs2Graphics(SerializePs2Graphics(raw)).values[resolution]==scale);
    }
    assert(ParsePs2Graphics("[Graphics]\nResolution=9\n").values[resolution]==-1);
    assert(ParsePs2Graphics(SerializePs2Graphics(defaults)).values==defaults.values);
    assert(DetectPs2ImageProfile(Ps2GraphicsSettings{})==2);
    assert(NextPs2ImageProfile(Ps2GraphicsSettings{},false)==3);
    const std::string profile_ini="[System]\nBiosFile=my-bios.bin\n[Graphics]\nAspect=2\nResolution=1\n[Custom]\nKeep=yes\n";
    for(unsigned profile=0;profile<4;++profile){
        const auto updated=UpdatePs2ImageProfile(profile_ini,profile);
        const auto selected=ParsePs2Graphics(updated);
        assert(DetectPs2ImageProfile(selected)==static_cast<int>(profile));
        constexpr int scales[]{1,2,3,6};
        assert(selected.values[resolution]==scales[profile]);
        assert(selected.values[find("Graphics","Aspect")]==2);
        assert(selected.files[bios]=="my-bios.bin");
        assert(updated.find("Keep=yes")!=std::string::npos);
        assert(MergePs2Settings(ApplyPs2InitialChoices(selected),per_game).values[resolution]==3);
    }
    auto custom=defaults;custom.values[find("Graphics","FXAA")]=1;
    assert(DetectPs2ImageProfile(custom)==-1&&NextPs2ImageProfile(custom,false)==1);
    assert(EngineSettingsCount(EngineSettingsPane::Ps2Graphics)==EnginePs2Graphics.size()+1);
    assert(IsPs2ImageProfileRow(EngineSettingsPane::Ps2Graphics,0));
    assert(EnginePs2MenuIndex(EngineSettingsPane::Ps2Graphics,1)==resolution);
    assert(EnginePs2MenuIndex(EngineSettingsPane::Ps2Graphics,EnginePs2Graphics.size())==find("Graphics","CASSharpness"));
    assert(EnginePs2MenuIndex(EngineSettingsPane::Ps2Audio,0)==volume);
    assert(Ps2SettingLabel(Ps2Rows.size(),0,true).empty());
    assert(!Ps2RowAvailable(Ps2Rows.size(),nullptr));
    auto parsed=ParsePs2Graphics(SerializePs2Graphics(settings));
    assert(parsed.values==settings.values);
    assert(Ps2Rows[resolution].type==Ps2Value::Resolution);
    assert(resolution<Ps2Rows.size());
    assert(Ps2Rows[resolution].min==1 && Ps2Rows[resolution].max==8);
    for(int scale=1;scale<=8;++scale) {
        Ps2GraphicsSettings global,game;
        global.values[resolution]=1;
        game.values[resolution]=scale;
        const auto effective=MergePs2Settings(global,game);
        assert(ParsePs2Graphics(SerializePs2Graphics(effective)).values[resolution]==scale);
    }
    assert(ParsePs2Graphics("[Graphics]\nResolution=9\n").values[resolution]==-1);
    Ps2GraphicsSettings overrides;
    auto merged=MergePs2Settings(settings,overrides);
    assert(merged.values==settings.values);
    for(unsigned bank=0;bank<Ps2GraphicsBankCount;++bank) {
        auto count=Ps2RowCount(Ps2Page::Graphics,1,0,0,nullptr,bank);
        for(std::size_t j=0;j<count;++j) assert(Ps2RowIndex(Ps2Page::Graphics,j,1,0,0,nullptr,bank)<Ps2Rows.size());
        assert(Ps2RowIndex(Ps2Page::Graphics,count,1,0,0,nullptr,bank)==Ps2Rows.size());
    }
    for(unsigned pad=1;pad<=8;++pad) for(unsigned macro=0;macro<=16;++macro) {
        auto count=Ps2RowCount(Ps2Page::Controls,pad,macro);
        for(std::size_t j=0;j<count;++j) assert(Ps2RowIndex(Ps2Page::Controls,j,pad,macro)<Ps2Rows.size());
        assert(Ps2RowIndex(Ps2Page::Controls,count,pad,macro)==Ps2Rows.size());
    }
    std::cout<<"PS2_SETTINGS_REGRESSION_OK rows="<<Ps2Rows.size()<<" labels="<<tested<<" bindings="<<bindings<<"\n";
}
