// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/library/xenia_display_settings.h"
#include <stdexcept>
using namespace Jadyx;
static void Check(bool ok){if(!ok)throw std::runtime_error("display preference");}
int main(){
    auto s=ParseXeniaDisplay("");
    Check(s.effect==0&&s.sharpness==50&&!s.overscan&&!s.dither);
    s=ParseXeniaDisplay("effect=2\r\nsharpness=91\noverscan=1\ndither=1\n");
    Check(s.effect==2&&s.sharpness==91&&XeniaDisplayFlags(s,false)==3);
    Check(XeniaDisplayFlags(s,true)==7);
    CycleXeniaDisplay(s,0,false);Check(s.effect==0);
    CycleXeniaDisplay(s,1,false);Check(s.sharpness==96);
    CycleXeniaDisplay(s,1,false);Check(s.sharpness==100);
    CycleXeniaDisplay(s,1,false);Check(s.sharpness==0);
    CycleXeniaDisplay(s,1,true);Check(s.sharpness==100);
    CycleXeniaDisplay(s,2,false);Check(!s.overscan);
    auto restored=ParseXeniaDisplay(SerializeXeniaDisplay(s));
    Check(restored.effect==s.effect&&restored.sharpness==s.sharpness&&
          restored.overscan==s.overscan&&restored.dither==s.dither);
    auto bad=ParseXeniaDisplay("effect=9\nsharpness=-1\noverscan=2\ndither=1junk\n");
    Check(bad.effect==0&&bad.sharpness==50&&!bad.overscan&&!bad.dither);
    // Next-launch values: defaults match the engine's, old four-key files stay valid.
    auto launch=ParseXeniaDisplay("effect=1\nsharpness=60\n");
    Check(!launch.has_launch_fields&&launch.fps==0&&launch.vsync&&launch.async_shaders&&
          launch.anisotropy==-1&&XeniaBootFlags(launch)==3);
    launch=ParseXeniaDisplay("fps=60\nvsync=0\nasync=1\naniso=4\n");
    Check(launch.has_launch_fields&&launch.fps==60&&!launch.vsync&&launch.async_shaders&&
          launch.anisotropy==4&&XeniaBootFlags(launch)==2);
    auto invalid=ParseXeniaDisplay("fps=45\nvsync=2\nasync=-1\naniso=6\n");
    Check(!invalid.has_launch_fields&&invalid.fps==0&&invalid.vsync&&invalid.async_shaders&&invalid.anisotropy==-1);
    CycleXeniaDisplay(launch,4,false);Check(launch.fps==0);
    CycleXeniaDisplay(launch,4,false);Check(launch.fps==30);
    CycleXeniaDisplay(launch,4,true);Check(launch.fps==0);
    CycleXeniaDisplay(launch,4,true);Check(launch.fps==60);
    CycleXeniaDisplay(launch,5,false);Check(launch.vsync);
    CycleXeniaDisplay(launch,6,false);Check(!launch.async_shaders);
    launch.anisotropy=5;CycleXeniaDisplay(launch,7,false);Check(launch.anisotropy==-1);
    CycleXeniaDisplay(launch,7,true);Check(launch.anisotropy==5);
    for(int a=-1;a<=5;++a){
        launch.anisotropy=a;launch.fps=a==2?30:0;
        const auto again=ParseXeniaDisplay(SerializeXeniaDisplay(launch));
        Check(again.anisotropy==a&&again.fps==launch.fps&&again.vsync==launch.vsync&&
              again.async_shaders==launch.async_shaders&&again.has_launch_fields);
    }
    auto untouched=ParseXeniaDisplay("");CycleXeniaDisplay(untouched,2,false);Check(!untouched.has_launch_fields);
}
