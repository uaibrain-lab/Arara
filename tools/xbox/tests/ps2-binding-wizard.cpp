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
    assert(w.phase==Phase::Review);
    for(int i=0;i<24;++i)assert(w.inputs[i]==i);
    // A second input after the confirm press invalidates confirmation.
    v[0]=1;w.Update(v,t);assert(w.phase==Phase::ReviewRelease);
    v[1]=1;w.Update(v,t);v={};w.Update(v,t);assert(w.phase==Phase::Review);
    v[2]=1;w.Update(v,t);v={};w.Update(v,t);assert(w.step==23&&w.phase==Phase::Capture&&w.inputs[23]==-1);
    v[23]=1;w.Update(v,t);v={};w.Update(v,t);assert(w.phase==Phase::Review);
    v[0]=1;w.Update(v,t);assert(w.phase==Phase::ReviewRelease);
    v={};w.Update(v,t);assert(w.phase==Phase::Complete);
    w.Start(1,L"pad",t);w.Update(v,t);v[0]=1;w.Update(v,t);
    v[1]=1;w.Update(v,t);v={};w.Update(v,t);
    assert(w.phase==Phase::Capture&&w.step==0&&w.ambiguous);
    for(int i=0;i<24;++i){v[i]=1;w.Update(v,t);v={};w.Update(v,t);}
    assert(w.phase==Phase::Review);v[1]=1;w.Update(v,t);v={};w.Update(v,t);assert(w.phase==Phase::Cancelled);
    w.Start(2,L"pad",t);w.Update(v,t);v[10]=v[11]=1;
    w.Update(v,t);assert(w.phase==Phase::CancelRelease);
    v={};w.Update(v,t);assert(w.phase==Phase::Cancelled);
    w.Start(1,L"pad",t);w.Update(v,t+31s);assert(w.phase==Phase::Cancelled);

    // Started without a controller: whoever presses first is mapped, the others are ignored from then on.
    using Pads=std::vector<Ps2BindingWizard::PadInputs>;
    Pads pads{{L"one",{}},{L"two",{}}};
    w.Start(2,{},t);
    pads[0].values[0]=1;w.UpdateAny(pads,t);assert(w.phase==Phase::Neutral&&w.device_id.empty());
    pads[0].values[0]=.3;w.UpdateAny(pads,t);assert(w.phase==Phase::Capture&&w.device_id.empty()); // Drift.
    pads[1].values[0]=1;w.UpdateAny(pads,t);assert(w.device_id==L"two"&&w.candidate==0);
    pads[1].values[0]=0;pads[0].values[5]=1;w.UpdateAny(pads,t);assert(w.step==1&&w.phase==Phase::Capture);
    w.UpdateAny(pads,t);assert(w.step==1&&w.phase==Phase::Capture); // Controller 1 no longer counts.
    for(std::size_t i=1;i<24;++i){pads[1].values[i]=1;w.UpdateAny(pads,t);pads[1].values[i]=0;w.UpdateAny(pads,t);}
    assert(w.phase==Phase::Review&&w.port==2);
    pads.pop_back();w.UpdateAny(pads,t);assert(w.phase==Phase::Cancelled);
    w.Start(2,{},t);w.UpdateAny({},t);assert(w.phase==Phase::Cancelled);
}
