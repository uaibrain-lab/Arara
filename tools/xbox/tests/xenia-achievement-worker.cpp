#include "../../../src/jadyx/app/xenia_achievement_runtime.h"
#include <cassert>
using W=Jadyx::XeniaAchievementWorker;
struct State {int begin=0,finish=0,sink=0;};
std::shared_ptr<W> make(std::shared_ptr<State> s){
 W::Operations o;
 o.context=s;
 o.begin=[s](uint64_t x,uint32_t t){++s->begin;return x==9&&t==10;};
 o.finish=[s]{++s->finish;};
 o.sink=[](void* p,uint32_t,uint64_t,uint32_t,uint32_t,uint32_t,uint32_t,const char*,const char*,const char*,const uint8_t*,uint32_t){++static_cast<State*>(p)->sink;return 1;};
 return std::make_shared<W>(std::move(o));
}
int event(W* w){return W::Receive(w,2,9,10,1,5,0,"g","a","d",nullptr,0);}
int main(){
 {auto s=std::make_shared<State>();auto w=make(s);assert(event(w.get())==0);assert(W::Admit(w.get(),9,10)==1);assert(event(w.get())==1);assert(W::Admit(w.get(),9,10)==0);w->Released();w->Join();assert(w->Finished()&&s->begin==1&&s->finish==1&&s->sink==1);assert(event(w.get())==0);}
 {auto s=std::make_shared<State>();auto w=make(s);assert(W::Admit(w.get(),8,10)==0);assert(event(w.get())==0);w->Released();w->Join();assert(w->Finished()&&s->finish==0);}
 {auto s=std::make_shared<State>();auto w=make(s);assert(W::Admit(w.get(),9,10)==1);w->Fault();w->Join();assert(!w->Finished()&&s->finish==0&&event(w.get())==0);}
 {auto s=std::make_shared<State>();auto w=make(s);assert(W::Admit(w.get(),0,10)==0);w->Released();assert(w->Finished()&&s->begin==0);}
}
