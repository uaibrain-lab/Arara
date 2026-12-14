// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/library/ps2_binding_wizard.h"
#include <cassert>
using namespace Jadyx;
int main(){
    using Phase=Ps2BindingWizard::Phase;
    using namespace std::chrono_literals;
    Ps2BindingWizard w;
    const auto t=Ps2BindingWizard::Clock::time_point{};
    std::array<double,24> v{};
    for(unsigned p=1;p<=8;++p){
        auto rows=Ps2BindingRows(p);
        assert(rows.size()==24);
        for(auto i:rows)assert(i<Ps2Rows.size()&&Ps2Rows[i].pad==p);
    }
    w.Start(1,L"pad",t);v[0]=1;w.Update(v,t);
    assert(w.phase==Phase::Neutral&&w.step==0);
    v={};w.Update(v,t);assert(w.phase==Phase::Capture);
    v[0]=v[1]=1;w.Update(v,t);assert(w.ambiguous&&w.phase==Phase::Release);
    v[1]=0;w.Update(v,t);assert(w.step==0&&w.phase==Phase::Release);
    v={};w.Update(v,t);assert(w.step==0&&w.phase==Phase::Capture);
    v[0]=1;w.Update(v,t);assert(w.phase==Phase::Release&&w.step==0);
    w.Update(v,t);assert(w.step==0);
    v={};w.Update(v,t);assert(w.step==1&&w.inputs[0]==0);
    v[0]=1;w.Update(v,t);assert(w.duplicate);
    v={};w.Update(v,t);assert(w.step==1);
    for(std::size_t i=1;i<24;++i){
        v[i]=1;w.Update(v,t);assert(w.step==i);
        v={};w.Update(v,t);assert(w.step==i+1);
    }
    assert(w.phase==Phase::Complete);
    for(int i=0;i<24;++i)assert(w.inputs[i]==i);
    w.Start(2,L"pad",t);w.Update(v,t);v[10]=v[11]=1;
    w.Update(v,t);assert(w.phase==Phase::CancelRelease);
    v={};w.Update(v,t);assert(w.phase==Phase::Cancelled);
    w.Start(1,L"pad",t);w.Update(v,t+31s);assert(w.phase==Phase::Cancelled);
}
