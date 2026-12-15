#include "../../../src/jadyx/achievements/xenia_identity_review.h"
#include <cassert>
using namespace Jadyx::AchievementView;
int main(){
 XeniaIdentityOffers offers;
 auto g=offers.Reset();
 XeniaIdentityReview a{"a","0000000000000009",1,g,false};
 offers.Publish(a);
 assert(offers.Review("a",1)==a&&offers.Matches(a));
 assert(!offers.Review("b",1)&&!offers.Review("a",2));
 auto altered=a;altered.account="000000000000000a";assert(!offers.Matches(altered));
 altered=a;altered.detach=true;assert(!offers.Matches(altered));
 auto next=offers.Reset();offers.Publish(a);assert(!offers.Review("a",1));
 altered=a;altered.generation=next;altered.account="0000000000000000";
 offers.Publish(altered);assert(!offers.Review("a",1));
 altered.account="000000000000000G";offers.Publish(altered);assert(!offers.Review("a",1));
 altered.account="0000000000000009";offers.Publish(altered);
 assert(offers.Matches(altered)&&!offers.Matches(a));
}
