// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <limits>

namespace FileSys::AraraSaveObserver {
// Serialized by the observer mutex. Each mount gets its own epoch, and
// clearing/rebinding invalidates all tickets from the previous lease.
class MountEpochs {
public:
    void Reset() noexcept { floor_ = last_; }
    std::uint64_t Issue() noexcept {
        if (last_ == std::numeric_limits<std::uint64_t>::max()) return 0;
        return ++last_;
    }
    bool Valid(std::uint64_t ticket) const noexcept {
        return ticket > floor_ && ticket <= last_;
    }
private:
    std::uint64_t floor_ = 0, last_ = 0;
};
}
