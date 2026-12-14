// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
namespace Jadyx {
struct CoverExtent { float width, height; };
constexpr CoverExtent FitCover(float width,float height,float box_width,float box_height) {
    if(width<=0||height<=0||box_width<=0||box_height<=0)return {0,0};
    const float scale=std::min(box_width/width,box_height/height);
    return {width*scale,height*scale};
}
}
