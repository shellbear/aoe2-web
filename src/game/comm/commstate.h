// commstate.h: the program modes of the network code (CommState, by RTTI):
// a program mode (mode 5) that holds the comm handler. CommStateCreateGame
// and CommStateJoinGame (game/comm/commstatejoingame.h), which the main menu
// runs, and MultiPlayerWaitProgramMode derive from it.
//
// Original path: not known; game/comm/commstate.h is provisional. The class
// name is from RTTI; the member names are ours.

#pragma once

#include <stddef.h>

#include "game/basegame.h"

class CommHandler;

// The class has no destructor of its own: the compiler's (0x5c6770, kept out
// of line for the unwinding of the derived constructors; 0x5c67c0 deleting)
// does not store CommState's virtual table, as ProgramMode's `{}` does its.
class CommState : public ProgramMode {
public:
    CommState(CommHandler *comm);       // 0x5c66f0

    // The comm handler. The linker kept Panel's identical getter (0x477430)
    // for it; the derived modes call it (CommStateCreateGame's too).
    CommHandler *getCommHandler();

    CommHandler *m_comm;                // +0xc
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(CommState, m_comm) == 0xc, "");
static_assert(sizeof(CommState) == 0x10, "");
#endif
