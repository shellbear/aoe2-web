// icomm_workshop.cpp: the interface to the shared mods (icomm_workshop.h).
//
// Original path: not known (provisional). The file runs from 0x5b0880 (the
// constructor) to 0x5b08d0, where game/comm/providers/steam/
// steam_com_common.cpp begins; between them lies the deleting destructor
// (0x5b08a0), which the compiler makes from the inline destructor with the
// virtual table.

#include "game/comm/providers/icomm_workshop.h"

// 0x5b0880
IComm_Workshop::IComm_Workshop()
{
}
