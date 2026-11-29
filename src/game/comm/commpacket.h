// commpacket.h: what every packet of the network code starts with: its
// command and its number in the sequence.
//
// Original path: not known; game/comm/commpacket.h is provisional. The class
// name is from RTTI (ReflectClass<CommPacket>); the member names Command and
// SequenceNum are the ones the reflection registers (game/comm/commpacket.cpp).
// Every packet derives from it (game/comm/commpackets.h). Only what the
// registration uses is declared: the rest is not reconstructed yet.

#pragma once

#include <stddef.h>

// The number the next packet made takes (0xaf1ef0, the first of the .bss of
// game/comm/commpacket.cpp, which is not reconstructed yet).
extern unsigned int DAT_00af1ef0;

class CommPacket {
public:
    // Does nothing: `new CommPacket()` (0x5afac0) leaves the members as they
    // are, which a constructor of the compiler's would zero.
    CommPacket() {}
    // A packet of a command, numbered in the order packets are made. Inline:
    // the packets' constructors expand it (CommPacketPreGameClientState's,
    // 0x59c6e0).
    CommPacket(unsigned char command) : m_command(command), m_sequenceNum(DAT_00af1ef0++) {}

    void setCommand(const unsigned char &value) { m_command = value; }
    unsigned char &getCommand() { return m_command; }
    const unsigned char &getCommand() const { return m_command; }
    void setSequenceNum(const unsigned int &value) { m_sequenceNum = value; }
    unsigned int &getSequenceNum() { return m_sequenceNum; }
    const unsigned int &getSequenceNum() const { return m_sequenceNum; }

    unsigned char m_command;    // +0x0, "Command"
    unsigned int m_sequenceNum; // +0x4, "SequenceNum"
};

// Registers the class with the reflection (0x5afb20).
void registerCommPacket();

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(CommPacket, m_command) == 0x0, "");
static_assert(offsetof(CommPacket, m_sequenceNum) == 0x4, "");
static_assert(sizeof(CommPacket) == 0x8, "");
#endif
