// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/library/ps2_graphics_settings.h"
#include <cassert>
#include <iostream>
#include <set>
#include <utility>
using namespace Jadyx;
int main() {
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
    // All advertised upscales must survive the session overlay round trip.
    std::size_t resolution=Ps2Rows.size();
    for(std::size_t k=0;k<Ps2Rows.size();++k)
        if(Ps2Rows[k].type==Ps2Value::Resolution) resolution=k;
    assert(resolution<Ps2Rows.size());
    assert(Ps2Rows[resolution].min==1 && Ps2Rows[resolution].max==6);
    for(int scale=1;scale<=6;++scale) {
        Ps2GraphicsSettings image;
        image.values[resolution]=scale;
        assert(ParsePs2Graphics(SerializePs2Graphics(image)).values[resolution]==scale);
        assert(Ps2SettingLabel(resolution,scale,true).starts_with(std::to_wstring(scale)+L"x"));
    }
    assert(ParsePs2Graphics("[Graphics]\nResolution=7\n").values[resolution]==-1);
    assert(Ps2SettingLabel(resolution,3,true)==L"3x (~1080p)");
    assert(Ps2SettingLabel(resolution,6,true)==L"6x (~2160p)");
    assert(bindings==192);
    assert(Ps2SettingLabel(Ps2Rows.size(),0,true).empty());
    assert(!Ps2RowAvailable(Ps2Rows.size(),nullptr));
    auto parsed=ParsePs2Graphics(SerializePs2Graphics(settings));
    assert(parsed.values==settings.values);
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
