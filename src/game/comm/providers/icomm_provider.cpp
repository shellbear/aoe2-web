// icomm_provider.cpp: the interface to what carries the network code's
// packets (icomm_provider.h). Reconstructed but for the instances the
// compiler makes.
//
// Original path: not known (provisional). The file runs from 0x5b04a0 to
// 0x5b0820: in front of it lies IComm_Matchmaking's file
// (game/comm/providers/icomm_matchmaking.cpp, its slot 21 at 0x5b0490), and
// at 0x5b0820 IComm_Stats's constructor begins its own. In the order of
// their decorated names come the constructor (0x5b04a0), the destructor of
// the dictionary of handlers (0x5b0520, `??1?$IntrusiveTree`, which sorts in
// front of `??1IComm_Provider`), the destructor (0x5b0560), the deleting
// destructor (0x5b05c0), slot 18 (0x5b0640, so its name sorts in front of
// GetFirst), and the dictionary's GetFirst, GetNext, Remove and RemoveAll
// (0x5b0680 to 0x5b07d0), which this file is the first to need.
//
// Not written here, as it comes from the compiler:
//   0x5b05c0   the deleting destructor

#include "game/comm/providers/icomm_provider.h"

#include <stddef.h>

#include "engine/core/intrusivetree.h"
#include "game/comm/com_players.h"
#include "game/comm/commpackethandler.h"

// 0x5b04a0
IComm_Provider::IComm_Provider() : m_matchmaking(NULL), m_stats(NULL), m_workshop(NULL)
{
}

// 0x5b0520
// The dictionary's destructor: every handler leaves it.
template
IntrusiveTree<CommPacketHandlerBase, &CommPacketHandlerBase::m_link, CommPacketHandlerOrder, false, true>::~IntrusiveTree();

// 0x5b0560
IComm_Provider::~IComm_Provider()
{
}

// 0x5b0640
// The player takes the next row of the table.
void IComm_Provider::AddPlayer(const char *name, CommPlayerAddress *address)
{
    int index = m_players.count();
    m_players.setName(index, name);
    m_players.assignAddress(index, address);
    m_players.setActive(index, 1);
    m_players.increaseCount();
}

// 0x5b0680
template
CommPacketHandlerBase *IntrusiveTree<CommPacketHandlerBase, &CommPacketHandlerBase::m_link, CommPacketHandlerOrder, false, true>::GetFirst();

// 0x5b06c0
template
CommPacketHandlerBase *IntrusiveTree<CommPacketHandlerBase, &CommPacketHandlerBase::m_link, CommPacketHandlerOrder, false, true>::GetNext(CommPacketHandlerBase *element);

// 0x5b0700
template
void IntrusiveTree<CommPacketHandlerBase, &CommPacketHandlerBase::m_link, CommPacketHandlerOrder, false, true>::Remove(CommPacketHandlerBase *element);

// 0x5b07d0
template
void IntrusiveTree<CommPacketHandlerBase, &CommPacketHandlerBase::m_link, CommPacketHandlerOrder, false, true>::RemoveAll();
