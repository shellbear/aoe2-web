// icomm_matchmaking.cpp: the interface to the lobbies (icomm_matchmaking.h).
//
// Original path: not known (provisional). The file runs from 0x5afed0 (the
// constructor; the instances in front of it belong to the file before) to
// 0x5b04a0, where IComm_Provider's begins: the constructor, the destructors
// of the lobby's members and of the list of lobbies (0x5b0140, the
// std::array of names; 0x5b0190, the std::vector), the lobby's destructor
// (0x5b0250), the destructor (0x5b0330), the deleting destructor (0x5b03c0,
// slot 0) and slots 17 and 21.
//
// Not written here, as they come from the compiler or from templates:
// 0x5b0140, 0x5b0190, 0x5b0250 and 0x5b03c0.

#include "game/comm/providers/icomm_matchmaking.h"

// 0x5afed0
IComm_Matchmaking::IComm_Matchmaking() : unk_0x138(false)
{
}

// 0x5b0330
IComm_Matchmaking::~IComm_Matchmaking()
{
}

// 0x5b0460
int IComm_Matchmaking::vfunc_17()
{
    return m_lobbies.size();
}

// 0x5b0490
bool IComm_Matchmaking::vfunc_21()
{
    return unk_0x138;
}
