// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#include "video_core/renderer_d3d12/d3d12_frame_time_history.h"
#include <limits>
#include <stdexcept>
using D3D12::FrameTimeHistory;
void Check(bool b) { if (!b) throw std::runtime_error("frame-time history"); }
int main() {
    FrameTimeHistory h;
    Check(h.Size() == 0);
    h.Push(-1); h.Push(0); h.Push(std::numeric_limits<double>::infinity());
    h.Push(std::numeric_limits<double>::quiet_NaN());
    Check(h.Size() == 0);
    for (std::size_t i = 1; i <= 100; ++i) h.Push(static_cast<double>(i));
    Check(h.Size() == 90 && h.At(0) == 11 && h.At(89) == 100);
    h.Push(2500);
    Check(h.At(89) == 2500 && h.At(90) == 0);
    Check(FrameTimeHistory::Classify(49.9) == FrameTimeHistory::Severity::Normal);
    Check(FrameTimeHistory::Classify(50) == FrameTimeHistory::Severity::Slow);
    Check(FrameTimeHistory::Classify(100) == FrameTimeHistory::Severity::Hitch);
    Check(FrameTimeHistory::Classify(1000) == FrameTimeHistory::Severity::ExtremePause);
    Check(FrameTimeHistory::Fraction(2500) == 1.0);
    h.Clear(); h.Push(33); Check(h.Size() == 1 && h.At(0) == 33);
}
