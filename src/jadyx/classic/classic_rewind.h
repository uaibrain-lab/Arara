// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Going back in time: the last seconds of a game as its save states, the newest one whole and each
// older one as what differs from the one after it. A Nintendo DS state is 6.5 MB, of which a few
// frames change little, so the same memory holds seconds of it instead of a few moments.
// Standard library only, so it is tested on any system.

#include <cstdint>
#include <cstring>
#include <deque>
#include <optional>
#include <vector>

namespace Jadyx::Classic {

namespace RewindDetail {
inline void PutVarint(std::vector<std::uint8_t>& out, std::size_t value) {
    while (value >= 0x80) { out.push_back(static_cast<std::uint8_t>(value | 0x80)); value >>= 7; }
    out.push_back(static_cast<std::uint8_t>(value));
}
inline bool GetVarint(const std::vector<std::uint8_t>& in, std::size_t& at, std::size_t& value) {
    value = 0;
    for (unsigned shift = 0; shift < 64; shift += 7) {
        if (at >= in.size()) return false;
        const auto byte = in[at++];
        value |= static_cast<std::size_t>(byte & 0x7f) << shift;
        if (!(byte & 0x80)) return true;
    }
    return false;
}
} // namespace RewindDetail

/// What turns `newer` back into `older`: a byte that says how, then (for two states of one size) runs
/// of "bytes to keep, bytes to put back" with the older bytes; otherwise the whole older state.
inline std::vector<std::uint8_t> EncodeRewindDelta(const std::vector<std::uint8_t>& older,
                                                   const std::vector<std::uint8_t>& newer) {
    using namespace RewindDetail;
    std::vector<std::uint8_t> out;
    if (older.size() != newer.size()) {
        out.reserve(older.size() + 1);
        out.push_back(1);
        out.insert(out.end(), older.begin(), older.end());
        return out;
    }
    out.push_back(0);
    const std::size_t size = older.size();
    const auto* a = older.data();
    const auto* b = newer.data();
    std::size_t at = 0;
    while (at < size) {
        // The same: eight bytes at a time while they match.
        std::size_t same = at;
        while (same + 8 <= size && std::memcmp(a + same, b + same, 8) == 0) same += 8;
        while (same < size && a[same] == b[same]) ++same;
        if (same == size) break;
        // Different, until eight bytes in a row match again (a short match costs more than it saves).
        std::size_t differ = same;
        while (differ < size) {
            if (differ + 8 <= size && std::memcmp(a + differ, b + differ, 8) == 0) break;
            ++differ;
        }
        PutVarint(out, same - at);
        PutVarint(out, differ - same);
        out.insert(out.end(), a + same, a + differ);
        at = differ;
    }
    return out;
}

/// Turns `state` into the older one `delta` was made against; false when it does not fit.
inline bool ApplyRewindDelta(std::vector<std::uint8_t>& state, const std::vector<std::uint8_t>& delta) {
    using namespace RewindDetail;
    if (delta.empty()) return false;
    if (delta[0] == 1) {
        state.assign(delta.begin() + 1, delta.end());
        return true;
    }
    if (delta[0] != 0) return false;
    std::size_t at = 1, place = 0;
    while (at < delta.size()) {
        std::size_t keep{}, put{};
        if (!GetVarint(delta, at, keep) || !GetVarint(delta, at, put)) return false;
        if (keep > state.size() - place || put > state.size() - place - keep || put > delta.size() - at) return false;
        place += keep;
        std::memcpy(state.data() + place, delta.data() + at, put);
        place += put;
        at += put;
    }
    return true;
}

/// The moments, newest first when taken back. The oldest go past `max_moments` or `max_bytes`.
class RewindHistory {
public:
    RewindHistory(std::size_t max_moments, std::size_t max_bytes) : max_moments{max_moments}, max_bytes{max_bytes} {}
    void Clear() { newest.clear(); has_newest = false; deltas.clear(); bytes = 0; }
    [[nodiscard]] std::size_t Moments() const { return has_newest ? deltas.size() + 1 : 0; }
    [[nodiscard]] std::size_t Bytes() const { return bytes; }
    void Push(std::vector<std::uint8_t> state) {
        if (has_newest) {
            auto delta = EncodeRewindDelta(newest, state);
            bytes += delta.size();
            deltas.push_back(std::move(delta));
            bytes -= newest.size();
        }
        bytes += state.size();
        newest = std::move(state);
        has_newest = true;
        while (!deltas.empty() && (deltas.size() + 1 > max_moments || bytes > max_bytes)) {
            bytes -= deltas.front().size();
            deltas.pop_front();
        }
    }
    /// The newest moment, taken out; the one before becomes the newest.
    std::optional<std::vector<std::uint8_t>> Pop() {
        if (!has_newest) return std::nullopt;
        std::vector<std::uint8_t> out = newest;
        if (deltas.empty()) {
            Clear();
            return out;
        }
        bytes -= newest.size() + deltas.back().size();
        if (!ApplyRewindDelta(newest, deltas.back())) {
            Clear(); // Cannot happen with deltas made here; nothing older is trusted then.
            return out;
        }
        deltas.pop_back();
        bytes += newest.size();
        return out;
    }

private:
    std::size_t max_moments, max_bytes;
    std::vector<std::uint8_t> newest;
    bool has_newest{};
    std::deque<std::vector<std::uint8_t>> deltas; ///< deltas.back() turns the newest into the one before.
    std::size_t bytes{};
};

} // namespace Jadyx::Classic
