// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <algorithm>

namespace D3D12 {
class FrameTimeHistory {
public:
    static constexpr std::size_t Capacity = 90;
    static constexpr double ScaleMs = 120.0;
    enum class Severity : std::size_t { Normal, Slow, Hitch, ExtremePause };

    void Push(double ms) noexcept {
        if (!std::isfinite(ms) || ms <= 0.0) return;
        samples[next] = ms;
        next = (next + 1) % Capacity;
        count = std::min(count + 1, Capacity);
    }
    void Clear() noexcept { next = count = 0; }
    std::size_t Size() const noexcept { return count; }
    double At(std::size_t i) const noexcept {
        return i < count ? samples[(next + Capacity - count + i) % Capacity] : 0.0;
    }
    static constexpr Severity Classify(double ms) noexcept {
        return ms >= 1000.0 ? Severity::ExtremePause : ms >= 100.0 ? Severity::Hitch
             : ms >= 50.0 ? Severity::Slow : Severity::Normal;
    }
    static constexpr double Fraction(double ms) noexcept {
        return std::clamp(ms / ScaleMs, 0.0, 1.0);
    }

private:
    std::array<double, Capacity> samples{};
    std::size_t next{}, count{};
};
} // namespace D3D12
