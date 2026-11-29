// commpacket.cpp: CommPacket (commpacket.h). Partly reconstructed: only the
// registration with the reflection, which Engine::createTypes calls
// twenty-sixth, and the instances of the reflection's templates it makes.
//
// Original path: not known (provisional). The unit follows the functions of
// game/comm/com_sync.cpp, which end at 0x5af820 (com_sync.cpp): the order
// starts over there, so this is a file of its own. It holds from 0x5af820
// the instances, the registration and, at 0x5afd90, the writer to JSON of
// the unsigned int members (the other slots of the members fold with
// earlier files' instances).

#include "game/comm/commpacket.h"

#include "engine/reflect/reflect.h"

// 0x5af820
template
void ReflectClass<CommPacket>::addMember<unsigned char>(String name, void (CommPacket::*set)(const unsigned char &),
    unsigned char &(CommPacket::*get)(), const unsigned char &(CommPacket::*getConst)() const);

// 0x5af970
template
void ReflectClass<CommPacket>::addMember<unsigned int>(String name, void (CommPacket::*set)(const unsigned int &),
    unsigned int &(CommPacket::*get)(), const unsigned int &(CommPacket::*getConst)() const);

// 0x5afac0
template
void *ReflectClass<CommPacket>::create();

// 0x5afb10
template
const std::type_info &ReflectClass<CommPacket>::getTypeInfo() const;

// 0x5afb20
void registerCommPacket()
{
    g_reflectRegistry->add(new ReflectClass<CommPacket>("CommPacket"));
    reflectMember("CommPacket", "Command", &CommPacket::setCommand, &CommPacket::getCommand, &CommPacket::getCommand);
    reflectMember("CommPacket", "SequenceNum", &CommPacket::setSequenceNum, &CommPacket::getSequenceNum,
                  &CommPacket::getSequenceNum);
}

// 0x5afd90 (the writer to JSON)
// 0.55: the executable expands Serializer<unsigned int>::write here and
// calls OmJson::makeInteger (0x58e4d0); this build calls the writer, as
// ResourceName's member (0x465680) does in the executable too. A
// __forceinline writer makes this one exact and ResourceName's 0.85: which
// construct gives both is not known (two attempts).
template
Result ClassMember<CommPacket, unsigned int>::write(OmJson &json, void *pObject) const;
