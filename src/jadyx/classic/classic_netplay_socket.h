// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The UDP socket a network game's packets go through (classic_netplay.h): Winsock on the console,
// BSD sockets in the tests. The host listens on Netplay::Port and answers whoever reached it last;
// the guest sends to the host's address. Never blocks.

#include <array>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif
#include "jadyx/classic/classic_netplay.h"

namespace Jadyx::Classic::Netplay {

/// Where a network game's packets go: a socket on the console's network, or the online room the
/// console is in (classic_netplay_room.h).
class Transport {
public:
    virtual ~Transport() = default;
    virtual bool Send(const Bytes& packet) = 0;
    /// The next packet that has come, if any; an empty one is a packet that is not for the game.
    virtual std::optional<Bytes> Receive() = 0;
    /// The delay this link wants (Session's): more when its packets take long.
    [[nodiscard]] virtual unsigned SuggestedDelay() const { return Delay; }
    /// Through an online room (over the internet), not the console's own network.
    [[nodiscard]] virtual bool Online() const { return false; }
};

/// True when the packet starts with network play's magic word.
inline bool OurPacket(const Bytes& packet) {
    return packet.size() >= 4 && packet[0] == (Magic & 0xFF) && packet[1] == ((Magic >> 8) & 0xFF) &&
           packet[2] == ((Magic >> 16) & 0xFF) && packet[3] == (Magic >> 24);
}

class Socket final : public Transport {
public:
#ifdef _WIN32
    using Handle = SOCKET;
    static constexpr Handle None = INVALID_SOCKET;
#else
    using Handle = int;
    static constexpr Handle None = -1;
#endif
    /// Host: listening on `port` of every address of the console.
    static std::optional<Socket> Listen(std::uint16_t port = Port) {
        Socket s;
        if (!s.Open()) return std::nullopt;
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_port = htons(port);
        a.sin_addr.s_addr = htonl(INADDR_ANY);
        if (::bind(s.handle, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0) return std::nullopt;
        return s;
    }
    /// Guest, on the console's network: to every console of it, until the host answers; then to the host
    /// alone. `address` is the network's broadcast address, or one console's for the tests.
    static std::optional<Socket> Find(const std::string& address = "255.255.255.255", std::uint16_t port = Port) {
        auto s = Connect(address, port);
        if (s) s->finding = true;
        return s;
    }
    /// Guest: to the host at `address` ("192.168.0.12").
    static std::optional<Socket> Connect(const std::string& address, std::uint16_t port = Port) {
        Socket s;
        if (!s.Open()) return std::nullopt;
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_port = htons(port);
        if (::inet_pton(AF_INET, address.c_str(), &a.sin_addr) != 1) return std::nullopt;
        s.peer = a;
        s.has_peer = true;
        s.fixed_peer = true;
        return s;
    }

    Socket() = default;
    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;
    Socket(Socket&& o) noexcept { *this = std::move(o); }
    Socket& operator=(Socket&& o) noexcept {
        if (this != &o) {
            Close();
            handle = o.handle; peer = o.peer; has_peer = o.has_peer; fixed_peer = o.fixed_peer; finding = o.finding; started = o.started;
            o.handle = None; o.started = false;
        }
        return *this;
    }
    ~Socket() override { Close(); }

    bool Send(const Bytes& packet) override {
        if (!has_peer) return false;
        return ::sendto(handle, reinterpret_cast<const char*>(packet.data()), static_cast<int>(packet.size()), 0,
                        reinterpret_cast<const sockaddr*>(&peer), sizeof peer) == static_cast<int>(packet.size());
    }
    /// The next packet that has come, if any.
    std::optional<Bytes> Receive() override {
        std::array<std::uint8_t, 2048> buffer{};
        sockaddr_in from{};
#ifdef _WIN32
        int length = sizeof from;
#else
        socklen_t length = sizeof from;
#endif
        const auto n = ::recvfrom(handle, reinterpret_cast<char*>(buffer.data()), static_cast<int>(buffer.size()), 0,
                                  reinterpret_cast<sockaddr*>(&from), &length);
        if (n <= 0) return std::nullopt;
        Bytes packet(buffer.begin(), buffer.begin() + n);
        const bool ours = OurPacket(packet);
        // The first console that answers the search is the host; from then on, only it is heard.
        if (finding && ours && from.sin_port == peer.sin_port) { peer = from; finding = false; return packet; }
        if (fixed_peer && (finding || from.sin_addr.s_addr != peer.sin_addr.s_addr || from.sin_port != peer.sin_port)) return Bytes{};
        // Only packets of the game reach the session; the host answers the last console that sent one.
        if (!fixed_peer && ours) {
            peer = from;
            has_peer = true;
        }
        return packet;
    }

private:
    bool Open() {
#ifdef _WIN32
        WSADATA data{};
        if (::WSAStartup(MAKEWORD(2, 2), &data) != 0) return false;
        started = true;
#endif
        handle = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (handle == None) return false;
        // A save state comes in bursts of packets: room for them while the game draws a frame.
        int buffer = 4 << 20, yes = 1;
        ::setsockopt(handle, SOL_SOCKET, SO_RCVBUF, reinterpret_cast<const char*>(&buffer), sizeof buffer);
        ::setsockopt(handle, SOL_SOCKET, SO_SNDBUF, reinterpret_cast<const char*>(&buffer), sizeof buffer);
        ::setsockopt(handle, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<const char*>(&yes), sizeof yes);
#ifdef _WIN32
        u_long nonblocking = 1;
        return ::ioctlsocket(handle, FIONBIO, &nonblocking) == 0;
#else
        return ::fcntl(handle, F_SETFL, ::fcntl(handle, F_GETFL) | O_NONBLOCK) == 0;
#endif
    }
    void Close() {
        if (handle != None) {
#ifdef _WIN32
            ::closesocket(handle);
#else
            ::close(handle);
#endif
            handle = None;
        }
#ifdef _WIN32
        if (started) ::WSACleanup();
#endif
        started = false;
    }

    Handle handle{None};
    sockaddr_in peer{};
    bool has_peer{}, fixed_peer{}, finding{}, started{};
};

} // namespace Jadyx::Classic::Netplay
