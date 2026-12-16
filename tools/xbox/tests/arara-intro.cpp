// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
// The opening must start as the splash picture, end as the approved logo and never leave the screen.
// Usage: arara-intro <dist/uwp/Assets/AraraLockup.svg>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <regex>
#include <string>
#include <vector>
#include "jadyx/ui/arara_intro.h"
using namespace Jadyx::Intro;
static void Check(bool ok, const char* what) {
    if (!ok) { std::fprintf(stderr, "arara-intro: %s\n", what); std::exit(1); }
}
int main(int argc, char** argv) {
    Check(argc == 2, "needs the logo's SVG");
    std::ifstream file(argv[1]);
    const std::string svg{std::istreambuf_iterator<char>(file), {}};
    std::vector<Point> logo;
    const std::regex number{R"((-?[\d.]+),(-?[\d.]+))"};
    for (std::sregex_iterator i{svg.begin(), svg.end(), number}, end; i != end; ++i)
        logo.push_back({std::stof((*i)[1]), std::stof((*i)[2])});
    Check(logo.size() > 60, "the logo has its polygons");
    const auto whole = [&](float t, const char* what) {
        const auto frame = At(t);
        std::size_t points = 0;
        for (const auto& part : frame.parts) {
            Check(part.visible, what);
            for (const auto p : part.points) {
                const auto at = part.place(p);
                bool found = false;
                for (const auto q : logo) found |= std::hypot(at.x - q.x, at.y - q.y) < 0.03f;
                Check(found, what);
                ++points;
            }
        }
        Check(points >= 60, what);
    };
    whole(0, "starts as the splash picture");
    whole(LeaveAt, "settles as the logo");
    Check(At(LeaveAt).parts[0].color == 0x2386F5 && At(LeaveAt).parts[7].color == 0xFFFFFF, "in its colors");
    const auto tucked = At(TuckEnd);
    for (const auto& part : tucked.parts) Check(!part.visible, "tucks itself in completely");
    Check(At(0).opacity == 1 && At(LeaveAt).opacity == 1 && At(Length).opacity == 0, "covers, then leaves");
    for (float t = 0; t <= Length; t += 1.0f / 240) {
        const auto frame = At(t);
        for (const auto& part : frame.parts)
            for (const auto p : part.points) {
                const auto at = frame.stage(part.place(p));
                Check(std::isfinite(at.x) && at.x > 300 && at.x < 980 && at.y > 60 && at.y < 660, "stays on the screen");
            }
    }
    std::puts("PASS opening: starts as the splash picture, folds, settles as the logo, stays on screen and leaves");
}
