// commstate.cpp: the program modes of the network code (commstate.h).
//
// Original path: not known (provisional). The file runs from 0x5c66f0
// to 0x5c6830. The compiler emits a file's functions in the order of their
// decorated names: the constructor (`??0`, 0x5c66f0), the destructor
// (`??1`, 0x5c6770) and the deleting one (`??_G`, 0x5c67c0) of CommState.
// The order starts over at both ends: in front lies another file's method
// (0x5c64c0, which shows MODMGR_ENUMERATE_MODS), and at 0x5c6830
// CommStateCreateGame's constructor (`??0`) begins its own file, which runs
// to 0x5c7020, where CommStateJoinGame's begins
// (game/comm/commstatejoingame.cpp). The getter of the comm handler sorts
// behind them (`?get...`); the linker folded it with Panel's.
//
// Not written here, as they come from the compiler (this file's object has
// both, the same bytes as the executable's):
//   0x5c6770, 0x5c67c0     the destructor and the deleting destructor

#include "game/comm/commstate.h"

// 0x5c66f0
CommState::CommState(CommHandler *comm) : ProgramMode(5), m_comm(comm)
{
}

// 0x477430 (the linker kept Panel's identical get_render_area)
CommHandler *CommState::getCommHandler()
{
    return m_comm;
}
