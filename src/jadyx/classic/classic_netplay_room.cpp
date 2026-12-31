// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/classic/classic_netplay_room.h"

#include <algorithm>
#include <deque>
#include <mutex>

#include "common/socket_types.h"
#include "network/network.h"
#include "network/room_member.h"

namespace Jadyx::Classic::Netplay {
namespace {

using Network::ProxyPacket;
using Network::RoomMember;

bool InRoom(const RoomMember& member) {
    const auto state = member.GetState();
    return state == RoomMember::State::Joined || state == RoomMember::State::Moderator;
}

class RoomLink final : public Transport {
public:
    RoomLink(std::shared_ptr<RoomMember> member, bool hosting) : room{member}, hosting{hosting} {
        // The room's thread hands the packets over; the game takes them on its own turn.
        handle = member->BindOnProxyPacketReceived([this](const ProxyPacket& packet) {
            if (packet.protocol != Network::Protocol::UDP || packet.remote_endpoint.portno != Port) return;
            std::lock_guard lock{mutex};
            if (queue.size() < 8192) queue.push_back({packet.local_endpoint.ip, packet.data});
        });
    }
    ~RoomLink() override {
        if (const auto member = room.lock(); member && handle) member->Unbind(handle);
    }

    bool Send(const Bytes& packet) override {
        const auto member = room.lock();
        if (!member || !InRoom(*member)) return false;
        // The host only answers: it learns the guest from the guest's first packet.
        if (hosting && !has_peer) return false;
        ProxyPacket out;
        out.local_endpoint = {Network::Domain::INET, member->GetFakeIpAddress(), Port};
        out.remote_endpoint = {Network::Domain::INET, peer, Port};
        out.protocol = Network::Protocol::UDP;
        // Until the other console is known, to every member: the host answers a guest that asks.
        out.broadcast = !has_peer;
        out.data = packet;
        member->SendProxyPacket(out);
        return true;
    }
    [[nodiscard]] bool Online() const override { return true; }
    /// About the time a packet takes to the other console through the room (there and on: about one
    /// round trip to the room), in frames, and two more for the time it varies.
    [[nodiscard]] unsigned SuggestedDelay() const override {
        const auto member = room.lock();
        if (!member) return Delay;
        const auto stats = member->GetConnectionStats();
        const auto ms = stats.round_trip_ms + stats.round_trip_variance_ms;
        return std::clamp(static_cast<unsigned>((ms * 60 + 999) / 1000) + 2, Delay, MaxDelay);
    }
    std::optional<Bytes> Receive() override {
        std::pair<Network::IPv4Address, Bytes> next;
        {
            std::lock_guard lock{mutex};
            if (queue.empty()) return std::nullopt;
            next = std::move(queue.front());
            queue.pop_front();
        }
        if (!OurPacket(next.second)) return Bytes{};
        // The first member whose packet of the game comes is the other console; then only it is heard.
        if (!has_peer) { peer = next.first; has_peer = true; }
        else if (next.first != peer) return Bytes{};
        return std::move(next.second);
    }

private:
    std::weak_ptr<RoomMember> room;
    RoomMember::CallbackHandle<ProxyPacket> handle;
    std::mutex mutex;
    std::deque<std::pair<Network::IPv4Address, Bytes>> queue;
    bool hosting{};
    Network::IPv4Address peer{255, 255, 255, 255};
    bool has_peer{};
};

} // namespace

std::unique_ptr<Transport> OpenRoomLink(bool hosting) {
    const auto member = Network::GetRoomMember().lock();
    if (!member || !InRoom(*member)) return nullptr;
    return std::make_unique<RoomLink>(member, hosting);
}

} // namespace Jadyx::Classic::Netplay
