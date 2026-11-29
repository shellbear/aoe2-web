// msgp2psendingticket.cpp: MsgP2PSendingTicket_t (msgp2psendingticket.h).
// Partly reconstructed: only the registration with the reflection, which
// game/comm/providers/steam/steam_com_provider.cpp calls, and the instances
// of the reflection's templates it makes.
//
// Original path: not known (provisional). The unit's bounds are not settled:
// it lies among the functions of TComm_Matchmaking_Steam and holds
// from 0x5b7900 the instances, the registration (0x5b7ef0) and, behind it, the
// member's write and the instances of
// engine/serialize/serializers/stdserializer.h (0x5b81b0, 0x5b8360), which
// are not reconstructed yet.

#include "game/comm/providers/steam/msgp2psendingticket.h"

#include "engine/reflect/reflect.h"

// 0x5b7900
template
void ReflectClass<MsgP2PSendingTicket_t>::addMember<std::vector<unsigned char> >(String name,
    void (MsgP2PSendingTicket_t::*set)(const std::vector<unsigned char> &),
    std::vector<unsigned char> &(MsgP2PSendingTicket_t::*get)(),
    const std::vector<unsigned char> &(MsgP2PSendingTicket_t::*getConst)() const);

// 0x5b7a50
template
void ReflectRegistry::addClass<MsgP2PSendingTicket_t>(String name, const char *parentName);

// 0x5b7ed0
template
const std::type_info &ClassMember<MsgP2PSendingTicket_t, std::vector<unsigned char> >::getTypeInfo() const;

// 0x5b7ee0
template
const std::type_info &ReflectClass<MsgP2PSendingTicket_t>::getTypeInfo() const;

// 0x5b7ef0
void registerMsgP2PSendingTicket()
{
    g_reflectRegistry->addClass<MsgP2PSendingTicket_t>("MsgP2PSendingTicket_t", "CommPacket");
    reflectMember("MsgP2PSendingTicket_t", "Ticket", &MsgP2PSendingTicket_t::setTicket,
                  &MsgP2PSendingTicket_t::getTicket, &MsgP2PSendingTicket_t::getTicket);
}
