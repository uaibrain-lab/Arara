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
}
