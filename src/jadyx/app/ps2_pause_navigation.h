// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace Jadyx::Ps2Pause {
inline constexpr int Categories[6][6]={{0,1,11,13,3,5},{1,2,10,9},{11,1,2,7,8},{13},{3,4,12},{5,6}};
inline constexpr int Lengths[6]={6,4,5,1,3,2};
constexpr int SettingsBank(int selected){
    return selected==11?1:selected==1?0:selected==2?2:-1;
}
constexpr int SettingsRow(unsigned bank){
    return bank==1?11:bank==2?2:1;
}
constexpr int BankLength(unsigned bank){return bank==1?16:12;}
static_assert(SettingsBank(SettingsRow(0))==0&&SettingsBank(SettingsRow(1))==1&&SettingsBank(SettingsRow(2))==2);
}
