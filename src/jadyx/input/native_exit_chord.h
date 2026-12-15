// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <vector>

namespace Jadyx {
enum class ExitChordState { Released, Partial, Pressed };

// One instance per engine session, on its owning UI thread. The controller
// identity must be stable while connected. Losing focus or a read failure
// clears the latch; two different controllers cannot complete a chord.
template <typename Pad> class NativeExitChord {
public:
    void Reset() { armed.clear(); }

    template <typename Range, typename Read>
    bool Poll(const Range& pads, Read read) {
        try {
            std::vector<Pad> next;
            bool triggered = false;
            for (const auto& pad : pads) {
                const auto state = read(pad);
                const bool was_armed = std::find(armed.begin(), armed.end(), pad) != armed.end();
                if (state == ExitChordState::Pressed) {
                    triggered |= was_armed;
                } else if (state == ExitChordState::Released || was_armed) {
                    next.push_back(pad);
                }
            }
            armed.swap(next);
            return triggered;
        } catch (...) {
            Reset();
            throw;
        }
    }
private:
    std::vector<Pad> armed;
};
} // namespace Jadyx
