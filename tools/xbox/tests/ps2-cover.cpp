// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/library/ps2_cover_lookup.h"
#include <cassert>
#include <iostream>
using namespace Jadyx::Ps2Cover;
int main() {
    assert(SerialFromText("cdrom0:\\SLUS_209.98;1")=="SLUS-20998");
    assert(SerialFromText("game [sles-12345].ps2.iso")=="SLES-12345");
    assert(SerialFromText("SLUS-20998 SLES-12345").empty());
    assert(SerialFromText("XSLUS-20998").empty());
    assert(SerialFromText("SLUS-209980").empty());
    assert(CoverUrl("SLUS-20998")=="https://raw.githubusercontent.com/xlenore/ps2-covers/main/covers/default/SLUS-20998.jpg");
    assert(CoverUrl("../secret").empty());
    assert(IsJpeg(std::string("\xff\xd8\xff\xe0\xff\xd9",6)));
    assert(!IsJpeg("not a jpeg"));
    assert(!IsJpeg(std::string("\xff\xd8\xff\xe0",4)));
    std::cout<<"PS2_COVER_REGRESSION_OK\n";
}
