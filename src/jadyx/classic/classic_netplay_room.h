// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Network play over the internet: through the online room the console is in (Online tab, Eden's
// multiplayer rooms, the same that take the Switch games online). The room passes the packets on
// from one member to another, so the two consoles need nothing but to be in the same room; neither
// opens a port. The guest asks every member of the room until the host answers, then the host alone.

#include <memory>
#include "jadyx/classic/classic_netplay_socket.h"

namespace Jadyx::Classic::Netplay {

/// The room's link, or null when the console is in no room.
std::unique_ptr<Transport> OpenRoomLink(bool hosting);

} // namespace Jadyx::Classic::Netplay
