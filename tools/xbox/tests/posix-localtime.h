// SPDX-License-Identifier: GPL-3.0-or-later
// localtime_s for the tests that build the app's headers on Linux.
#pragma once
#include <ctime>
inline int localtime_s(std::tm* out, const std::time_t* t) { return localtime_r(t, out) ? 0 : 1; }
