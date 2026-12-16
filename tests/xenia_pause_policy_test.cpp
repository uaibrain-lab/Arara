// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/jadyx/app/xenia_pause_policy.h"
#include <cassert>
#include <vector>
int main() {
    using namespace Jadyx;
    bool paused=false, gate=true;
    int response=1;
    std::vector<bool> calls;
    auto abi=[&](bool p){calls.push_back(p); return response;};
    auto tick=[&](bool focus,bool menu,bool neutral,bool running=true){
        return ApplyXeniaPause(running,focus,menu,neutral,paused,gate,abi);
    };
    assert(tick(true,false,true)==XeniaPauseResult::Unchanged);
    assert(!gate && calls.empty());
    gate=true;
    assert(tick(false,false,false)==XeniaPauseResult::Accepted);
    assert(paused && gate && calls.size()==1 && calls.back());
    assert(tick(true,true,true)==XeniaPauseResult::Unchanged);
    assert(tick(true,false,false)==XeniaPauseResult::Unchanged);
    response=0;
    assert(tick(true,false,true)==XeniaPauseResult::Rejected);
    assert(paused && gate && calls.size()==2 && !calls.back());
    response=1;
    assert(tick(true,false,true)==XeniaPauseResult::Accepted);
    assert(!paused && !gate && calls.size()==3 && !calls.back());
    assert(tick(true,true,true)==XeniaPauseResult::Accepted);
    assert(tick(false,false,true)==XeniaPauseResult::Unchanged);
    gate=true;
    assert(tick(true,false,true,false)==XeniaPauseResult::Unchanged);
    assert(paused && gate && calls.size()==4);
}
