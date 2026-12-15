#include "core/hle/service/acc/presentation_name.h"
#include <cassert>
#include <string>
using Service::Account::PresentationName;
int main(){
    auto name=PresentationName("Arara");assert(name[0]=='A'&&name[5]==0);
    auto longname=PresentationName(std::string(30,'a')+"\xc3\xa9");assert(longname[30]==0);
    auto exact=PresentationName(std::string(29,'a')+"\xc3\xa9");assert(exact[29]==0xc3&&exact[30]==0xa9&&exact[31]==0);
    auto emoji=PresentationName("\xf0\x9f\xa6\x9c");assert(emoji[3]==0x9c&&emoji[4]==0);
    auto invalid=PresentationName("A\xc0\x80");assert(invalid[0]=='A'&&invalid[1]==0);
    auto control=PresentationName("A\nB");assert(control[0]=='A'&&control[1]=='B'&&control[2]==0);
    auto surrogate=PresentationName("\xed\xa0\x80");assert(surrogate[0]==0);
}
