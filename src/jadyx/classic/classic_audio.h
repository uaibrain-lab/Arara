// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The core's sound brought to the console's rate. A core makes sound at its own rate (32 040 Hz for
// the SNES, 131 072 Hz for mGBA, 44 100 Hz for most others) and at the pace of its frames, which is
// never exactly the screen's: the rate is nudged by how much sound is waiting to be played, so the
// queue neither runs dry (clicks) nor grows (delay). Linear interpolation, stereo, 16 bits.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <span>
#include <vector>

namespace Jadyx::Classic {

class Resampler {
public:
    explicit Resampler(double rate = 48000.0) : output_rate{rate} {}

    void SetInputRate(double rate) {
        if (rate > 1000 && rate < 1'000'000) input_rate = rate;
    }

    /// `queued`: output frames waiting in the device; `target`: how many should be.
    /// Returns the stereo frames to play, appended to `out`.
    void Process(std::span<const std::int16_t> stereo, std::size_t queued, std::size_t target,
                 std::vector<std::int16_t>& out) {
        if (stereo.size() < 2) return;
        // At most half a percent either way: unheard as pitch, enough for 59.73 against 60 Hz.
        double adjust = 0;
        if (target) adjust = std::clamp((static_cast<double>(target) - static_cast<double>(queued)) /
                                            static_cast<double>(target), -1.0, 1.0) * 0.005;
        const double step = input_rate / (output_rate * (1.0 + adjust));
        const std::size_t frames = stereo.size() / 2;
        // Position runs over the previous call's last frame (index -1) and this call's frames.
        for (;;) {
            const auto base = static_cast<std::ptrdiff_t>(std::floor(position));
            if (base + 1 >= static_cast<std::ptrdiff_t>(frames)) break;
            const double t = position - static_cast<double>(base);
            for (int channel = 0; channel < 2; ++channel) {
                const double a = base < 0 ? last[channel] : stereo[static_cast<std::size_t>(base) * 2 + channel];
                const double b = stereo[static_cast<std::size_t>(base + 1) * 2 + channel];
                out.push_back(static_cast<std::int16_t>(std::lround(a + (b - a) * t)));
            }
            position += step;
        }
        last[0] = stereo[(frames - 1) * 2];
        last[1] = stereo[(frames - 1) * 2 + 1];
        position -= static_cast<double>(frames);
        if (position < -1.0) position = -1.0;
    }

    void Reset() { position = 0; last[0] = last[1] = 0; }

private:
    double output_rate;
    double input_rate{44100.0};
    double position{};
    double last[2]{};
};

} // namespace Jadyx::Classic
