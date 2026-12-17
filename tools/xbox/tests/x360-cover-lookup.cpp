// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
// g++ -std=c++20 -Isrc tools/xbox/tests/x360-cover-lookup.cpp
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include "jadyx/library/x360_cover_lookup.h"
using namespace Jadyx::X360Cover;
int main() {
    assert(BoxArtUrl("4D5307E6") == "https://raw.githubusercontent.com/xenia-manager/x360db/main/titles/4D5307E6/artwork/boxart.jpg");
    assert(InfoUrl("4D5307E6").ends_with("/titles/4D5307E6/info.json"));
    for (const char* bad : {"", "4d5307e6", "00000000", "4D5307E", "4D5307E60", "../../xx", "4D53 7E6"}) assert(BoxArtUrl(bad).empty() && InfoUrl(bad).empty());
    assert(CleanName("  Halo 3\n") == "Halo 3" && CleanName(" \t ").empty() && CleanName(std::string(161, 'a')).empty());
    std::puts("X360_COVER_LOOKUP_OK");
}
