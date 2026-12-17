// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace Jadyx::Ps2Pause {
inline constexpr int Categories[6][7]={{0,1,11,13,3,5},{1,2,10,9},{11,1,2,14,15,7,8},{13},{3,4,12},{5,6}};
inline constexpr int Lengths[6]={6,4,7,1,3,2};
constexpr int SettingsBank(int selected){
    return selected==11?1:selected==1?0:selected==2?2:-1;
}
constexpr int SettingsRow(unsigned bank){
    return bank==1?11:bank==2?2:1;
}
// "Map controller 1" and "2".
constexpr unsigned MappedPort(int selected){return selected==14?1u:selected==15?2u:0u;}
// The save-state lists: 0 load, 1 save, 2 load the previous version. -1: not one of them.
constexpr int StateList(int selected){return selected==2?0:selected==1?1:selected==10?2:-1;}
constexpr unsigned StateCount(unsigned list){return list==0?12u:10u;}
// The engine's number: 0 saved on exit, 1..10 the slots, 11..20 the previous version of each, 21 the
// automatic one. The list to load starts with the two nobody chose a slot for.
constexpr unsigned StateNumber(unsigned list,unsigned row){
    return list==0?(row==0?0u:row==1?21u:row-1):row+(list==1?1u:11u);
}
// What the save and load commands take.
constexpr int StateSlot(unsigned list,unsigned row){return static_cast<int>(list==0?(row==0?0u:row==1?11u:row-1):row+1);}
static_assert(StateNumber(0,11)==10&&StateNumber(0,1)==21&&StateSlot(0,1)==11&&StateSlot(0,11)==10&&StateNumber(1,9)==10&&StateNumber(2,9)==20&&StateSlot(0,0)==0&&StateSlot(2,9)==10);
constexpr int BankLength(unsigned bank){return bank==1?16:12;}
static_assert(SettingsBank(SettingsRow(0))==0&&SettingsBank(SettingsRow(1))==1&&SettingsBank(SettingsRow(2))==2);
}
