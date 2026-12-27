// SPDX-License-Identifier: GPL-3.0-or-later
// Going back in time: the newest moment whole and the older ones as what changed (classic_rewind.h).
#include "jadyx/classic/classic_rewind.h"
#include <cstdio>
#include <cstdlib>
#include <random>
using namespace Jadyx::Classic;
#define CHECK(x) do { if (!(x)) { std::printf("FAIL line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)
int main() {
    std::mt19937 rng{7};
    std::vector<std::uint8_t> s(6500000);
    for (auto& b : s) b = static_cast<std::uint8_t>(rng());
    std::vector<std::vector<std::uint8_t>> all;
    RewindHistory h{90, 48u << 20};
    for (int m = 0; m < 120; ++m) {
        for (int k = 0; k < 2000; ++k) s[rng() % s.size()] = static_cast<std::uint8_t>(rng());
        std::memset(s.data() + (rng() % 6000000), m, 300);
        all.push_back(s);
        h.Push(s);
    }
    CHECK(h.Moments() == 90 && h.Bytes() < (48u << 20));
    std::printf("90 moments of 6.5 MB in %zu bytes\n", h.Bytes());
    for (int m = 119; m >= 30; --m) { auto got = h.Pop(); CHECK(got && *got == all[m]); }
    CHECK(!h.Pop() && h.Moments() == 0 && h.Bytes() == 0);
    // Different sizes, edges.
    RewindHistory t{4, 1 << 20};
    t.Push({1, 2, 3}); t.Push({1, 2, 3, 4}); t.Push({}); t.Push({9, 2, 3, 4}); t.Push({9, 2, 3, 5});
    CHECK(t.Moments() == 4);
    CHECK((*t.Pop() == std::vector<std::uint8_t>{9, 2, 3, 5}) && (*t.Pop() == std::vector<std::uint8_t>{9, 2, 3, 4}));
    CHECK(t.Pop()->empty() && (*t.Pop() == std::vector<std::uint8_t>{1, 2, 3, 4}) && !t.Pop());
    std::vector<std::uint8_t> bad{1, 2, 3};
    CHECK(!ApplyRewindDelta(bad, {0, 5, 1, 7}) && !ApplyRewindDelta(bad, {2}) && !ApplyRewindDelta(bad, {}));
    std::puts("PASS: rewind history");
}
