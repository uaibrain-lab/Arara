// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Network play between two consoles for a classic game, kept in step frame by frame (lockstep).
// The host is player 1 and the guest player 2. Both run the same game from the same moment: the host
// sends its save state when the guest joins. Each side sends the buttons it reads for the frame
// `Delay` frames ahead, and a frame runs once both sides' buttons for it are known; every
// `CheckEvery` frames each side sends a checksum of its state, and when they differ the host sends
// its state again (resync). Standard library only: the bytes come and go through a socket elsewhere
// (classic_netplay_socket.h), so this is tested anywhere.

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <deque>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
#include "jadyx/classic/classic_core.h"

namespace Jadyx::Classic::Netplay {

using Clock = std::chrono::steady_clock;
using Bytes = std::vector<std::uint8_t>;

inline constexpr std::uint16_t Port = 55435;
inline constexpr std::uint16_t Version = 1;
inline constexpr std::uint32_t Magic = 0x314E5241; // "ARN1"
inline constexpr unsigned Delay = 3;               ///< Frames between reading a button and its frame, on one network.
inline constexpr unsigned MaxDelay = 15;           ///< Through a far room: a quarter of a second at most.
inline constexpr std::uint32_t CheckEvery = 300;   ///< Frames between two checksums (5 s at 60 fps).
inline constexpr std::size_t Chunk = 1024;         ///< State bytes in one packet.
inline constexpr std::size_t Window = 64;          ///< State packets sent ahead of the guest's answer.
inline constexpr auto Lost = std::chrono::seconds(10);

enum class Role : std::uint8_t { Host, Guest };
/// Why a session ended before or while playing.
enum class Failure : std::uint8_t { None, OtherCore, OtherGame, OtherOptions, OtherVersion, Busy, Lost, Left };

/// What both sides must share: the emulator, the game and the emulator's options.
struct Identity {
    std::string core;    ///< Core name and version.
    std::string game;    ///< The game file's size and checksum, as text.
    std::uint64_t options{}; ///< OptionsHash of the core's options.
};

/// FNV-1a over "key=value;" of every option but Arara's own (arara_*), in key order.
inline std::uint64_t OptionsHash(const std::map<std::string, std::string>& options) {
    std::uint64_t hash = 1469598103934665603ull;
    const auto add = [&](std::string_view text) {
        for (const unsigned char c : text) { hash ^= c; hash *= 1099511628211ull; }
    };
    for (const auto& [key, value] : options) {
        if (key.starts_with("arara_")) continue;
        add(key); add("="); add(value); add(";");
    }
    return hash;
}

inline std::uint32_t Crc32(std::span<const std::uint8_t> bytes) {
    std::uint32_t crc = 0xFFFFFFFFu;
    for (const auto b : bytes) {
        crc ^= b;
        for (int k = 0; k < 8; ++k) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

namespace Wire {
enum class Kind : std::uint8_t { Hello = 1, Welcome, Refuse, State, StateAck, Input, Check, Bye };
struct Writer {
    Bytes out;
    void u8(std::uint8_t v) { out.push_back(v); }
    void u16(std::uint16_t v) { for (int i = 0; i < 2; ++i) out.push_back(static_cast<std::uint8_t>(v >> (8 * i))); }
    void u32(std::uint32_t v) { for (int i = 0; i < 4; ++i) out.push_back(static_cast<std::uint8_t>(v >> (8 * i))); }
    void u64(std::uint64_t v) { for (int i = 0; i < 8; ++i) out.push_back(static_cast<std::uint8_t>(v >> (8 * i))); }
    void s16(std::int16_t v) { u16(static_cast<std::uint16_t>(v)); }
    void text(std::string_view s) {
        const auto n = std::min<std::size_t>(s.size(), 255);
        u8(static_cast<std::uint8_t>(n));
        out.insert(out.end(), s.begin(), s.begin() + static_cast<std::ptrdiff_t>(n));
    }
    void bytes(std::span<const std::uint8_t> b) { out.insert(out.end(), b.begin(), b.end()); }
};
struct Reader {
    std::span<const std::uint8_t> in;
    std::size_t at{};
    bool ok{true};
    bool need(std::size_t n) { if (in.size() - at < n) ok = false; return ok; }
    std::uint64_t le(int n) {
        if (!need(static_cast<std::size_t>(n))) return 0;
        std::uint64_t v = 0;
        for (int i = 0; i < n; ++i) v |= static_cast<std::uint64_t>(in[at + static_cast<std::size_t>(i)]) << (8 * i);
        at += static_cast<std::size_t>(n);
        return v;
    }
    std::uint8_t u8() { return static_cast<std::uint8_t>(le(1)); }
    std::uint16_t u16() { return static_cast<std::uint16_t>(le(2)); }
    std::uint32_t u32() { return static_cast<std::uint32_t>(le(4)); }
    std::uint64_t u64() { return le(8); }
    std::int16_t s16() { return static_cast<std::int16_t>(u16()); }
    std::string text() {
        const auto n = u8();
        if (!need(n)) return {};
        std::string s{reinterpret_cast<const char*>(in.data() + at), n};
        at += n;
        return s;
    }
    std::span<const std::uint8_t> rest() { auto r = in.subspan(at); at = in.size(); return r; }
};
inline void Pad(Writer& w, const PadState& p) {
    w.u16(p.buttons);
    for (const auto a : p.analog) w.s16(a);
    for (const auto t : p.triggers) w.s16(t);
}
inline PadState Pad(Reader& r) {
    PadState p;
    p.buttons = r.u16();
    for (auto& a : p.analog) a = r.s16();
    for (auto& t : p.triggers) t = r.s16();
    return p;
}
} // namespace Wire

/// One side of a game played by two consoles.
class Session {
public:
    enum class Phase { Connecting, Transferring, Playing, Failed };

    /// `delay`: frames between reading this side's buttons and the frame they play in; more when the
    /// packets take longer to reach the other side (each side picks its own).
    Session(Role role, Identity identity, std::uint32_t nonce, unsigned delay = Delay)
        : role{role}, me{std::move(identity)}, nonce{nonce}, delay{std::clamp(delay, 1u, MaxDelay)} {}

    [[nodiscard]] Role GetRole() const { return role; }
    [[nodiscard]] Phase GetPhase() const { return phase; }
    [[nodiscard]] Failure GetFailure() const { return failure; }
    /// The player this console's pad plays: 0 for the host, 1 for the guest.
    [[nodiscard]] unsigned LocalPlayer() const { return role == Role::Host ? 0 : 1; }
    /// The frame the game runs next.
    [[nodiscard]] std::uint32_t Frame() const { return frame; }

    /// The host has to give its state now (the guest has joined, or the two went apart).
    [[nodiscard]] bool NeedsState() const { return role == Role::Host && state_wanted; }
    /// Host: the state at Frame(), to send.
    void ProvideState(Bytes state) {
        if (!NeedsState()) return;
        state_wanted = false;
        outgoing = std::move(state);
        outgoing_id = frame;
        outgoing_crc = Crc32(outgoing);
        acked = 0;
        sent = 0;
        phase = Phase::Transferring;
    }
    /// Guest: the state to load now, once it has all come, and the frame it was taken at.
    std::optional<Bytes> TakeStateToLoad() {
        if (!ready_state) return std::nullopt;
        auto s = std::move(*ready_state);
        ready_state.reset();
        return s;
    }

    /// The buttons this console reads now, for the frame Delay frames ahead. Call once per frame run.
    void SetLocalInput(const PadState& pad) {
        if (phase != Phase::Playing) return;
        const auto target = frame + delay;
        while (local_next <= target) {
            local[local_next] = local_next == target ? pad : PadState{};
            ++local_next;
        }
    }
    /// Both players' buttons for Frame(), when the other side's have come: then the frame can run.
    [[nodiscard]] std::optional<std::array<PadState, 2>> Inputs() const {
        if (phase != Phase::Playing) return std::nullopt;
        // Each side sends its first frames too (no buttons), however many its delay makes.
        const auto mine = local.find(frame);
        const auto theirs = remote.find(frame);
        if (mine == local.end() || theirs == remote.end()) return std::nullopt;
        std::array<PadState, 2> out{};
        out[LocalPlayer()] = mine->second;
        out[1 - LocalPlayer()] = theirs->second;
        return out;
    }
    /// The frame ran. When it is time, `checksum` gives the state's checksum to compare.
    template <typename Checksum> void FrameDone(const Checksum& checksum) {
        ++frame;
        if (frame % CheckEvery == 0) {
            const auto crc = checksum();
            mine_checks[frame] = crc;
            pending_check = frame;
            Compare(frame);
        }
        // Old buttons are not needed again.
        while (!local.empty() && local.begin()->first + 64 < frame && local.begin()->first <= remote_ack) local.erase(local.begin());
        while (!remote.empty() && remote.begin()->first + 64 < frame) remote.erase(remote.begin());
        while (mine_checks.size() > 8) mine_checks.erase(mine_checks.begin());
        while (their_checks.size() > 8) their_checks.erase(their_checks.begin());
    }
    /// How many frames of buttons the other side has read beyond this side: past a frame or two, this side
    /// is behind (it waited, or its screen is slower) and runs a frame more to catch up.
    [[nodiscard]] int RemoteLead() const { return static_cast<int>(remote_next) - static_cast<int>(local_next); }
    /// How many times the host sent its state again because the two went apart.
    [[nodiscard]] unsigned Resyncs() const { return resyncs; }
    /// Guest: the state has come in this many bytes of the whole, for a progress line.
    [[nodiscard]] std::pair<std::size_t, std::size_t> Progress() const {
        return role == Role::Host ? std::pair{acked, outgoing.size()} : std::pair{incoming_have, incoming.size()};
    }

    void Leave() {
        if (phase != Phase::Failed) leaving = true;
    }

    /// A packet from the other side.
    void Receive(std::span<const std::uint8_t> packet, Clock::time_point now) {
        Wire::Reader r{packet};
        if (r.u32() != Magic || !r.ok) return;
        const auto kind = static_cast<Wire::Kind>(r.u8());
        const auto session = r.u32();
        if (!r.ok || phase == Phase::Failed) return;
        // A guest learns the host's number from its first answer; strays from another session are left.
        if (role == Role::Guest) {
            if (kind == Wire::Kind::Welcome || kind == Wire::Kind::Refuse) peer_nonce = session;
            else if (session != peer_nonce) return;
        } else if (kind != Wire::Kind::Hello && (session != nonce || !peer_nonce)) return; // Every packet after Hello carries the host's number.
        last_heard = now;
        switch (kind) {
        case Wire::Kind::Hello: {
            if (role != Role::Host) return;
            const auto version = r.u16();
            Identity them{r.text(), r.text(), r.u64()};
            if (!r.ok) return;
            if (peer_nonce && session != peer_nonce) { refuse_to = session; refusal = Failure::Busy; return; }
            const auto reason = version != Version ? Failure::OtherVersion : them.core != me.core ? Failure::OtherCore
                              : them.game != me.game ? Failure::OtherGame : them.options != me.options ? Failure::OtherOptions : Failure::None;
            if (reason != Failure::None) { refuse_to = session; refusal = reason; return; }
            if (!peer_nonce) {
                peer_nonce = session;
                welcome = true;
                state_wanted = true; // The game starts for both from the host's moment.
            } else welcome = true;
            return;
        }
        case Wire::Kind::Welcome:
            if (role == Role::Guest && phase == Phase::Connecting) welcomed = true;
            return;
        case Wire::Kind::Refuse:
            if (role == Role::Guest) { failure = static_cast<Failure>(r.u8()); phase = Phase::Failed; }
            return;
        case Wire::Kind::State: {
            if (role != Role::Guest) return;
            const auto id = r.u32(), total = r.u32(), crc = r.u32(), offset = r.u32();
            const auto data = r.rest();
            if (!r.ok || total > (256u << 20) || offset > total || data.size() > total - offset) return;
            if (id != incoming_id || incoming.size() != total || incoming_crc != crc) {
                if (incoming_done && id == incoming_id) { ack_due = true; return; } // Already loaded: say so again.
                incoming_id = id; incoming.assign(total, 0); incoming_crc = crc; incoming_have = 0; incoming_done = false;
                phase = Phase::Transferring;
            }
            if (incoming_done) { ack_due = true; return; }
            if (offset == incoming_have) {
                std::copy(data.begin(), data.end(), incoming.begin() + static_cast<std::ptrdiff_t>(offset));
                incoming_have += data.size();
            }
            ack_due = true;
            if (incoming_have == incoming.size()) {
                if (Crc32(incoming) != incoming_crc) { incoming_have = 0; return; }
                incoming_done = true;
                ready_state = incoming;
                StartAt(incoming_id);
            }
            return;
        }
        case Wire::Kind::StateAck: {
            if (role != Role::Host || phase != Phase::Transferring) return;
            const auto id = r.u32(), have = r.u32();
            if (!r.ok || id != outgoing_id) return;
            acked = std::max<std::size_t>(acked, std::min<std::size_t>(have, outgoing.size()));
            if (sent < acked) sent = acked;
            if (acked == outgoing.size()) StartAt(outgoing_id);
            return;
        }
        case Wire::Kind::Input: {
            const auto ack = r.u32();
            const auto first = r.u32();
            const auto count = r.u8();
            if (!r.ok || count > 64) return;
            remote_ack = std::max(remote_ack, ack);
            for (unsigned i = 0; i < count; ++i) {
                const auto pad = Wire::Pad(r);
                if (!r.ok) return;
                const auto f = first + i;
                if (f + 64 >= frame) remote.emplace(f, pad);
            }
            while (remote.contains(remote_next)) ++remote_next;
            return;
        }
        case Wire::Kind::Check: {
            const auto f = r.u32(), crc = r.u32();
            if (!r.ok) return;
            their_checks[f] = crc;
            Compare(f);
            return;
        }
        case Wire::Kind::Bye:
            failure = Failure::Left;
            phase = Phase::Failed;
            return;
        }
    }

    /// The packets to send now. Call every frame, also while waiting.
    std::vector<Bytes> Poll(Clock::time_point now) {
        std::vector<Bytes> out;
        if (!started_clock) { started_clock = true; last_heard = now; last_sent = now - std::chrono::seconds(1); }
        if (leaving) {
            out.push_back(Header(Wire::Kind::Bye).out);
            leaving = false;
            failure = Failure::Left;
            phase = Phase::Failed;
            return out;
        }
        if (phase == Phase::Failed) return out;
        if (refuse_to) {
            auto w = Header(Wire::Kind::Refuse, nonce);
            w.u8(static_cast<std::uint8_t>(refusal));
            out.push_back(std::move(w.out));
            refuse_to = 0;
        }
        const bool tick = now - last_sent >= std::chrono::milliseconds(100);
        if (role == Role::Guest && phase == Phase::Connecting && !welcomed) {
            if (now - last_sent >= std::chrono::milliseconds(250)) {
                auto w = Header(Wire::Kind::Hello, nonce);
                w.u16(Version); w.text(me.core); w.text(me.game); w.u64(me.options);
                out.push_back(std::move(w.out));
                last_sent = now;
            }
            return out; // Nothing is heard until the host answers, however long that takes.
        }
        if (welcome) { out.push_back(Header(Wire::Kind::Welcome).out); welcome = false; }
        if (now - last_heard > Lost && peer_nonce) { failure = Failure::Lost; phase = Phase::Failed; return out; }
        if (role == Role::Host && phase == Phase::Transferring) {
            // Go back to what the guest has when it has said nothing for a while (a packet went missing).
            if (now - last_state > std::chrono::milliseconds(200)) sent = acked;
            while (sent < outgoing.size() && sent < acked + Window * Chunk) {
                const auto n = std::min(Chunk, outgoing.size() - sent);
                auto w = Header(Wire::Kind::State);
                w.u32(outgoing_id); w.u32(static_cast<std::uint32_t>(outgoing.size())); w.u32(outgoing_crc); w.u32(static_cast<std::uint32_t>(sent));
                w.bytes(std::span{outgoing}.subspan(sent, n));
                out.push_back(std::move(w.out));
                sent += n;
                last_state = now;
            }
            if (outgoing.empty()) StartAt(outgoing_id);
        }
        if (role == Role::Guest && ack_due) {
            auto w = Header(Wire::Kind::StateAck);
            w.u32(incoming_id); w.u32(static_cast<std::uint32_t>(incoming_have));
            out.push_back(std::move(w.out));
            ack_due = false;
            last_sent = now;
        }
        if (phase == Phase::Playing) {
            // Every button not yet known to have come, a few frames at a time, again until it has.
            const auto from = std::max<std::uint32_t>(remote_ack, local.empty() ? 0 : local.begin()->first);
            if (local_next > from || tick) {
                auto w = Header(Wire::Kind::Input);
                w.u32(remote_next);
                const auto count = static_cast<std::uint8_t>(std::min<std::uint32_t>(local_next - std::min(from, local_next), 64));
                w.u32(from); w.u8(count);
                for (std::uint32_t f = from; f < from + count; ++f) {
                    const auto it = local.find(f);
                    Wire::Pad(w, it != local.end() ? it->second : PadState{});
                }
                if (local_next > from || tick) { out.push_back(std::move(w.out)); last_sent = now; }
            }
            if (pending_check) {
                auto w = Header(Wire::Kind::Check);
                w.u32(pending_check); w.u32(mine_checks[pending_check]);
                out.push_back(std::move(w.out));
                pending_check = 0;
            }
        } else if (tick) {
            out.push_back(Header(Wire::Kind::Welcome).out); // Keeps the other side from giving up.
            last_sent = now;
        }
        return out;
    }

private:
    Wire::Writer Header(Wire::Kind kind, std::uint32_t id = 0) const {
        Wire::Writer w;
        w.u32(Magic);
        w.u8(static_cast<std::uint8_t>(kind));
        w.u32(id ? id : role == Role::Host ? nonce : peer_nonce);
        return w;
    }
    void StartAt(std::uint32_t at) {
        // Buttons already traded for the frames ahead stay: both sides go on from `at` with them.
        frame = at;
        if (local_next < at) local_next = at;
        phase = Phase::Playing;
        outgoing.clear();
        outgoing.shrink_to_fit();
    }
    void Compare(std::uint32_t f) {
        const auto a = mine_checks.find(f), b = their_checks.find(f);
        if (a == mine_checks.end() || b == their_checks.end()) return;
        if (a->second != b->second && role == Role::Host && phase == Phase::Playing) {
            ++resyncs;
            state_wanted = true;
        }
    }

    Role role;
    Identity me;
    std::uint32_t nonce{}, peer_nonce{};
    unsigned delay{Delay};
    Phase phase{Phase::Connecting};
    Failure failure{Failure::None};
    bool started_clock{}, welcome{}, welcomed{}, leaving{}, state_wanted{}, ack_due{};
    Clock::time_point last_heard{}, last_sent{}, last_state{};
    std::uint32_t refuse_to{};
    Failure refusal{Failure::None};

    std::uint32_t frame{};
    std::map<std::uint32_t, PadState> local, remote;
    std::uint32_t local_next{}, remote_next{}, remote_ack{};
    std::map<std::uint32_t, std::uint32_t> mine_checks, their_checks;
    std::uint32_t pending_check{};
    unsigned resyncs{};

    Bytes outgoing;
    std::uint32_t outgoing_id{}, outgoing_crc{};
    std::size_t acked{}, sent{};

    Bytes incoming;
    std::uint32_t incoming_id{~0u}, incoming_crc{};
    std::size_t incoming_have{};
    bool incoming_done{};
    std::optional<Bytes> ready_state;
};

} // namespace Jadyx::Classic::Netplay
