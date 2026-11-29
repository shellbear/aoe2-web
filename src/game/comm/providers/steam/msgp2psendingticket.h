// msgp2psendingticket.h: the packet that carries a player's Steam
// authentication ticket to the others.
//
// Original path: not known; game/comm/providers/steam/msgp2psendingticket.h
// is provisional. The class name is from RTTI (MsgP2PSendingTicket_t, a
// packet: derived from CommPacket); the member name Ticket is the one the
// reflection registers (game/comm/providers/steam/msgp2psendingticket.cpp).
// Only what the registration uses is declared: the rest is not reconstructed
// yet.

#pragma once

#include <vector>

#include "game/comm/commpacket.h"

class MsgP2PSendingTicket_t : public CommPacket {
public:
    // Not reconstructed yet (0x5b7bc0 inlines or calls it).
    MsgP2PSendingTicket_t();

    void setTicket(const std::vector<unsigned char> &value) { m_ticket = value; }
    std::vector<unsigned char> &getTicket() { return m_ticket; }
    const std::vector<unsigned char> &getTicket() const { return m_ticket; }

    std::vector<unsigned char> m_ticket; // +0x8, "Ticket"
};

// Registers the class with the reflection (0x5b7ef0).
void registerMsgP2PSendingTicket();

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(MsgP2PSendingTicket_t, m_ticket) == 0x8, "");
static_assert(sizeof(MsgP2PSendingTicket_t) == 0x14, "");
#endif
