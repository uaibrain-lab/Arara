// SPDX-License-Identifier: GPL-3.0-or-later
// Network play between two consoles (classic_netplay.h): two sessions over a link that loses, repeats
// and reorders packets, each running a small "game" whose state is every button it was given.
#include <cstdio>
#include <cstdlib>
#include <random>
#include <thread>
#include "jadyx/classic/classic_netplay.h"
#include "jadyx/classic/classic_netplay_socket.h"

using namespace Jadyx::Classic;
using namespace Jadyx::Classic::Netplay;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); std::exit(1); } } while (0)

namespace {
struct Game {
    std::uint64_t state = 1469598103934665603ull;
    void Run(const std::array<PadState, 2>& pads) {
        for (const auto& p : pads) {
            state ^= p.buttons; state *= 1099511628211ull;
            state ^= static_cast<std::uint16_t>(p.analog[0]); state *= 1099511628211ull;
        }
    }
    Bytes Save() const { Bytes b(8); for (int i = 0; i < 8; ++i) b[i] = static_cast<std::uint8_t>(state >> (8 * i)); return b; }
    void Load(const Bytes& b) { state = 0; for (int i = 0; i < 8; ++i) state |= static_cast<std::uint64_t>(b[i]) << (8 * i); }
};
struct Link {
    std::mt19937 rng{7};
    double loss{};
    int latency{5}; ///< Milliseconds, before the 0 to 30 ms that reorder packets.
    std::vector<std::pair<Clock::time_point, Bytes>> to_host, to_guest;
    void Send(bool to_h, Bytes b, Clock::time_point now) {
        std::uniform_real_distribution<double> u{0, 1};
        if (u(rng) < loss) return;
        auto& q = to_h ? to_host : to_guest;
        const auto late = now + std::chrono::milliseconds(latency + static_cast<int>(u(rng) * 30)); // reordered
        if (u(rng) < 0.05) q.push_back({late + std::chrono::milliseconds(10), b});            // repeated
        q.push_back({late, std::move(b)});
    }
    std::vector<Bytes> Take(bool to_h, Clock::time_point now) {
        auto& q = to_h ? to_host : to_guest;
        std::vector<Bytes> out;
        for (auto it = q.begin(); it != q.end();) {
            if (it->first <= now) { out.push_back(std::move(it->second)); it = q.erase(it); } else ++it;
        }
        return out;
    }
};
struct Side {
    Session session;
    Game game;
    std::mt19937 rng;
    std::vector<std::array<PadState, 2>> played;
    std::vector<std::uint64_t> states; ///< The game after each frame it ran (the last run, after a resync).
    Side(Role role, Identity id, unsigned seed, unsigned delay = Delay) : session{role, std::move(id), seed * 7919 + 1, delay}, rng{seed} {}
    void Step(Link& link, Clock::time_point now, bool to_host) {
        for (auto& p : link.Take(!to_host, now)) session.Receive(p, now);
        if (session.NeedsState()) {
            const auto s = game.Save();
            session.ProvideState(s);
            game.Load(s);
        }
        if (auto s = session.TakeStateToLoad()) game.Load(*s);
        if (session.GetPhase() == Session::Phase::Playing) {
            PadState pad;
            pad.buttons = static_cast<std::uint16_t>(rng());
            pad.analog[0] = static_cast<std::int16_t>(rng());
            session.SetLocalInput(pad);
            if (auto inputs = session.Inputs()) {
                game.Run(*inputs);
                if (played.size() <= session.Frame()) played.resize(session.Frame() + 1);
                played[session.Frame()] = *inputs;
                if (states.size() <= session.Frame()) states.resize(session.Frame() + 1);
                states[session.Frame()] = game.state;
                session.FrameDone([&] { return Crc32(game.Save()); });
            }
        }
        for (auto& p : session.Poll(now)) link.Send(to_host, std::move(p), now);
    }
};
bool Same(const PadState& a, const PadState& b) { return a.buttons == b.buttons && a.analog == b.analog && a.triggers == b.triggers; }

int Play(double loss, std::uint32_t frames, bool desync, int latency = 5, unsigned host_delay = Delay, unsigned guest_delay = Delay) {
    const Identity id{"Fake 1", "4096 deadbeef", OptionsHash({{"fake_color", "red"}, {"arara_netplay", "host"}})};
    Side host{Role::Host, id, 1, host_delay}, guest{Role::Guest, id, 2, guest_delay};
    host.game.state = 42; // The guest starts from the host's moment, not its own.
    Link link;
    link.loss = loss;
    link.latency = latency;
    auto now = Clock::now();
    bool broke = false;
    int tick = 0;
    for (; tick < 200000 && (host.session.Frame() < frames || guest.session.Frame() < frames); ++tick) {
        now += std::chrono::milliseconds(16);
        host.Step(link, now, false);
        guest.Step(link, now, true);
        if (host.session.GetPhase() == Session::Phase::Failed || guest.session.GetPhase() == Session::Phase::Failed) { std::fprintf(stderr, "tick %d h %d/%u g %d/%u\n", tick, (int)host.session.GetFailure(), host.session.Frame(), (int)guest.session.GetFailure(), guest.session.Frame()); std::exit(1); }
        // The two go apart once: the host notices at the next checksum and sends its state again.
        if (desync && !broke && guest.session.Frame() == 400) { guest.game.state ^= 1; broke = true; }
    }
    CHECK(host.session.Frame() >= frames && guest.session.Frame() >= frames);
    // Every frame both ran had the same buttons for both players, and each side's own pad is its own.
    const auto n = std::min(host.played.size(), guest.played.size());
    for (std::size_t f = 0; f < n; ++f) CHECK(Same(host.played[f][0], guest.played[f][0]) && Same(host.played[f][1], guest.played[f][1]));
    if (desync) CHECK(host.session.Resyncs() == 1);
    else CHECK(host.session.Resyncs() == 0);
    // The games agree on every frame from the last checksum on (before it, the broken one differs).
    const auto from = desync ? 620u : 0u; // The host sends its state a few frames after the checksum at 600.
    for (std::size_t f = from; f < std::min(host.states.size(), guest.states.size()); ++f) if (host.states[f] != guest.states[f]) { std::fprintf(stderr, "loss %.2f desync %d frame %zu differs (of %zu)\n", loss, desync, f, host.states.size()); std::exit(1); }
    CHECK(host.states.size() > from + 200);
    CHECK(host.session.LocalPlayer() == 0 && guest.session.LocalPlayer() == 1);
    return tick;
}
} // namespace

int main() {
    Play(0.0, 900, false);
    Play(0.15, 900, false);
    Play(0.05, 1500, true);
    // Over the internet through a room: 100 ms each way, and each side with a delay of its own.
    // The game keeps its speed: about one frame each screen, after the start.
    const auto ticks = Play(0.0, 900, false, 100, 9, 12);
    std::printf("900 frames over a 100 ms link in %d screens\n", ticks);
    CHECK(ticks < 900 * 13 / 10);
    {
        // Another game, or other options: the host says no, and the guest knows why.
        Session host{Role::Host, {"Fake 1", "4096 deadbeef", 1}, 11}, guest{Role::Guest, {"Fake 1", "4096 cafe", 1}, 22};
        auto now = Clock::now();
        for (int i = 0; i < 20 && guest.GetPhase() != Session::Phase::Failed; ++i) {
            now += std::chrono::milliseconds(300);
            for (auto& p : guest.Poll(now)) host.Receive(p, now);
            for (auto& p : host.Poll(now)) guest.Receive(p, now);
        }
        CHECK(guest.GetPhase() == Session::Phase::Failed && guest.GetFailure() == Failure::OtherGame);
        CHECK(host.GetPhase() == Session::Phase::Connecting); // Still waiting for the right player.
    }
    {
        // Leaving: the other side is told at once.
        const Identity id{"Fake 1", "g", 1};
        Session host{Role::Host, id, 1}, guest{Role::Guest, id, 2};
        auto now = Clock::now();
        for (int i = 0; i < 40; ++i) {
            now += std::chrono::milliseconds(16);
            for (auto& p : guest.Poll(now)) host.Receive(p, now);
            if (host.NeedsState()) host.ProvideState(Bytes(5000, 3));
            for (auto& p : host.Poll(now)) guest.Receive(p, now);
            (void)guest.TakeStateToLoad();
        }
        CHECK(host.GetPhase() == Session::Phase::Playing && guest.GetPhase() == Session::Phase::Playing);
        guest.Leave();
        for (auto& p : guest.Poll(now)) host.Receive(p, now);
        CHECK(host.GetFailure() == Failure::Left && guest.GetPhase() == Session::Phase::Failed);
        // Silence for longer than Lost ends the game too.
        Session h2{Role::Host, id, 3}, g2{Role::Guest, id, 4};
        now = Clock::now();
        for (int i = 0; i < 40; ++i) {
            now += std::chrono::milliseconds(16);
            for (auto& p : g2.Poll(now)) h2.Receive(p, now);
            if (h2.NeedsState()) h2.ProvideState(Bytes(10, 1));
            for (auto& p : h2.Poll(now)) g2.Receive(p, now);
        }
        now += Lost + std::chrono::seconds(1);
        (void)h2.Poll(now);
        CHECK(h2.GetFailure() == Failure::Lost);
    }
    {
        // The same game through real sockets on this computer (port 55436, the console's own is 55435).
        const Identity id{"Fake 1", "g", 9};
        auto listen = Socket::Listen(55436);
        auto join = Socket::Find("127.0.0.1", 55436); // The network's broadcast address on the console.
        CHECK(listen && join && !Socket::Connect("not an address", 1));
        Session host{Role::Host, id, 5}, guest{Role::Guest, id, 6};
        Game hg, gg;
        hg.state = 99;
        const auto step = [&](Session& s, Socket& sock, Game& g, std::uint16_t seed) {
            const auto now = Clock::now();
            while (auto p = sock.Receive()) if (!p->empty()) s.Receive(*p, now);
            if (s.NeedsState()) { const auto b = Bytes(200000, 7); s.ProvideState(b); }
            if (auto b = s.TakeStateToLoad()) CHECK(b->size() == 200000);
            if (s.GetPhase() == Session::Phase::Playing) {
                PadState pad; pad.buttons = static_cast<std::uint16_t>(seed + s.Frame());
                s.SetLocalInput(pad);
                if (auto in = s.Inputs()) { g.Run(*in); s.FrameDone([&] { return 0u; }); }
            }
            for (auto& p : s.Poll(now)) sock.Send(p);
        };
        const auto until = Clock::now() + std::chrono::seconds(20);
        while ((host.Frame() < 300 || guest.Frame() < 300) && Clock::now() < until) {
            step(host, *listen, hg, 1);
            step(guest, *join, gg, 2);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        CHECK(host.Frame() >= 300 && guest.Frame() >= 300);
    }
    std::puts("PASS: classic network play (lockstep with delay, delays of each side over a slow link, lost and repeated packets, resync, refusals, leaving, sockets)");
}
