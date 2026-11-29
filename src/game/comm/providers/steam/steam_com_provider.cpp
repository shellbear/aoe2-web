// steam_com_provider.cpp: the network provider that goes through Steam
// (steam_com_provider.h). Partly reconstructed: only the registration of its
// packet with the reflection, which Engine::createTypes calls
// twenty-seventh. The provider itself is replaced in the browser (offline).
//
// Original path: game/comm/providers/steam/steam_com_provider.cpp, the path
// its checks pass (0x5bc160 and others). The unit's bounds are not settled;
// the registration lies at 0x5bc150, in front of the first function that
// passes the path.

#include "game/comm/providers/steam/steam_com_provider.h"

#include "game/comm/providers/steam/msgp2psendingticket.h"

// 0x5bc150
// A jump to the packet's registration.
void registerSteamComProvider()
{
    registerMsgP2PSendingTicket();
}
