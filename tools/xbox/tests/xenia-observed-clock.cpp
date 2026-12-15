#include "../../../src/jadyx/app/xenia_observed_clock.h"
#include <cassert>
using namespace std::chrono;
int main(){
 Jadyx::XeniaObservedClock c;
 Jadyx::XeniaObservedClock::Clock::time_point t{};
 c.Observe(t,false);
 t+=seconds(20);c.Observe(t,true);assert(c.Elapsed()==milliseconds(0));
 t+=milliseconds(600);c.Observe(t,true);assert(c.Elapsed()==milliseconds(600));
 t+=milliseconds(400);c.Observe(t,false);assert(c.Elapsed()==milliseconds(600));
 t+=seconds(90);c.Observe(t,true);assert(c.Elapsed()==milliseconds(600));
 t+=milliseconds(500);c.Observe(t,true);assert(c.Elapsed()==milliseconds(1100));
 t+=seconds(12);c.Observe(t,true);assert(c.Elapsed()==milliseconds(1100));
 t+=milliseconds(250);c.Observe(t,true);assert(c.Elapsed()==milliseconds(1350));
 t-=seconds(1);c.Observe(t,true);assert(c.Elapsed()==milliseconds(1350));
}
