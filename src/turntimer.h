// turntimer.h: a ring of a hundred tick times (the frame rate control's) of
// a multiplayer game, the shortest, the longest, their average, and a file
// the turns' lengths are written to. The speed control keeps two (game/comm/
// com_speed.h). Partly reconstructed: turntimer.cpp says what is written.
//
// Original path: not known; turntimer.cpp and .h are provisional (the file
// lies among the files directly in the source tree, after the chat's). No
// name of the class survives (it has no virtual table); the names are ours.

#pragma once

#include <stddef.h>
#include <stdio.h>

class TurnTimer {
public:
    // No turn yet: the clock starts now.
    TurnTimer();                      // 0x804a10
    // Closes the file.
    ~TurnTimer();                     // 0x804a70
    // The comm handler's speed control calls them: the milliseconds since
    // the last turn ended (0x804ac0), the average of the last `count` turns,
    // 1 to 100, 0 for another count (0x804ad0), a turn ended: its length
    // recorded and logged (0x804b30), and the clock started again (0x804c10).
    unsigned int getTimeSinceLastTurn();
    unsigned int getAverageTurnLength(unsigned int count);
    int endTurn();
    void restartTurnClock();

    char unk_0x0[0x100];
    unsigned int m_shortestTurn;             // +0x100, the shortest tick time in the ring (99999 at first)
    unsigned int m_longestTurn;             // +0x104, the longest tick time in the ring
    int m_lastTurnLength;                      // +0x108, the last turn's length
    int m_turnLengths[101];                 // +0x10c, a ring of the frame rate control's last tick times (ms), not the turns' lengths
    int m_lastTurnIndex;                      // +0x2a0, the ring's last index
    unsigned int m_lastTurnEndTime;             // +0x2a4, the time the last turn ended
    unsigned int unk_0x2a8;             // +0x2a8
    unsigned int unk_0x2ac;             // +0x2ac
    FILE *m_file;                       // +0x2b0, the file the turns are written to
    int unk_0x2b4;                      // +0x2b4
    unsigned int m_averageTurnLength;             // +0x2b8, the average
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TurnTimer, m_turnLengths) == 0x10c, "");
static_assert(offsetof(TurnTimer, m_file) == 0x2b0, "");
static_assert(sizeof(TurnTimer) == 0x2bc, "");
#endif
