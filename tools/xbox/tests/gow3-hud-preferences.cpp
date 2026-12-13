// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/settings/gow3_hud_preferences.h"
using Jadyx::Gow3HudDefaults;
namespace Item = VideoCore::OverlayItem;
static_assert(!Gow3HudDefaults(false, Item::All).shown);
static_assert(Gow3HudDefaults(true, Item::Fps).shown);
static_assert(Gow3HudDefaults(true, Item::Fps).items == 1u);
static_assert(Gow3HudDefaults(true, Item::Cpu | Item::Gpu | Item::Memory).items == 56u);
static_assert(Gow3HudDefaults(true, Item::All).items == 59u);
static_assert(!Gow3HudDefaults(true, Item::Network | Item::Hitch).shown);
int main() {}
