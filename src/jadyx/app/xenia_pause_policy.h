// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace Jadyx {
enum class XeniaPauseResult { Unchanged, Accepted, Rejected };
template<class SetPaused>
inline XeniaPauseResult ApplyXeniaPause(bool running, bool focused, bool menu,
    bool neutral, bool& guest_paused, bool& resume_gate, SetPaused set_paused) {
    const bool want_pause = !focused || menu || (resume_gate && !neutral);
    if (running && guest_paused != want_pause) {
        if (set_paused(want_pause) != 1) return XeniaPauseResult::Rejected;
        guest_paused = want_pause;
        if (!want_pause) resume_gate = false;
        return XeniaPauseResult::Accepted;
    }
    if (running && !guest_paused && resume_gate && focused && !menu && neutral)
        resume_gate = false;
    return XeniaPauseResult::Unchanged;
}
}
