// icomm_stats.cpp: the interface to the statistics (icomm_stats.h).
//
// Original path: not known (provisional). The file runs from 0x5b0820 (the
// constructor) to 0x5b0880, where IComm_Workshop's begins; between them lies
// the deleting destructor (0x5b0850), which the compiler makes from the
// inline destructor with the virtual table.

#include "game/comm/providers/icomm_stats.h"

// 0x5b0820
IComm_Stats::IComm_Stats() : unk_0x4(false), unk_0x8(28)
{
}
