// turntimer.cpp: the lengths of a multiplayer game's turns (turntimer.h).
// Reconstructed but for the free function at 0x804c20.
//
// Original path: not known (provisional). The file runs from 0x804a10 to
// 0x804c40:
// - in front of it lies the chat's file, which ends with memcpy_s (0x804970,
//   a C function of the runtime's headers, `_memcpy_s`, which sorts last).
// - it starts with the constructor (0x804a10) and the destructor
//   (0x804a70); the methods follow (0x804ac0 to 0x804c20).
// - at 0x804c40 an instance of SyncLogger's log template starts the next
//   file.
//
// Not reconstructed yet: the free function at 0x804c20 (a call of 0x427af0
// on 0xdda010 with its argument), which nothing here reaches.

#include "turntimer.h"

#include <stdio.h>

#include "engine/core/timesystem.h"
#include "fpscontrol.h"
#include "game/basegame.h"
#include "game/comm/com_speed.h"
#include "game/comm/commhandler/commhandler.h"

// 0x804a10
TurnTimer::TurnTimer()
{
    m_shortestTurn = 99999;
    m_longestTurn = 0;
    m_lastTurnIndex = 0;
    unk_0x2a8 = TimeSystem::GetMilliseconds();
    unk_0x2ac = unk_0x2a8;
    m_lastTurnEndTime = unk_0x2a8;
    for (int i = 0; i < 101; i++)
        m_turnLengths[i] = 0;
    unk_0x2b4 = 0;
    m_averageTurnLength = 0;
    m_file = NULL;
}

// 0x804a70
TurnTimer::~TurnTimer()
{
    if (m_file != NULL)
        fclose(m_file);
}

// 0x804ac0
unsigned int TurnTimer::getTimeSinceLastTurn()
{
    return TimeSystem::GetMilliseconds() - m_lastTurnEndTime;
}

// 0x804ad0
unsigned int TurnTimer::getAverageTurnLength(unsigned int count)
{
    unsigned int sum = 0;
    if (count >= 1 && count <= 100) {
        int index = m_lastTurnIndex;
        for (unsigned int i = count; i != 0; i--) {
            index--;
            if (index <= 0)
                index = 100;
            sum += m_turnLengths[index];
        }
        m_averageTurnLength = sum / count;
        return sum / count;
    }
    return 0;
}

// 0x804b30
// TODO(decomp): the ring takes the frame rate control's last tick time in
// milliseconds, not the turn's length just measured; the shortest and the
// longest follow the ring. Kept as the executable has it.
int TurnTimer::endTurn()
{
    unsigned int now = TimeSystem::GetMilliseconds();
    unsigned int last = m_lastTurnEndTime;
    if (last == now)
        return 0;
    m_lastTurnIndex++;
    int index = m_lastTurnIndex;
    m_lastTurnLength = now - last;
    m_lastTurnEndTime = now;
    if (index > 100) {
        m_lastTurnIndex = 0;
        index = 0;
    }
    m_turnLengths[index] = (unsigned int)(g_fpsControl->m_lastTickTime * 1000.0);
    m_shortestTurn = (unsigned int)m_turnLengths[m_lastTurnIndex] < m_shortestTurn ? m_turnLengths[m_lastTurnIndex] : m_shortestTurn;
    m_longestTurn = (unsigned int)m_turnLengths[m_lastTurnIndex] > m_longestTurn ? m_turnLengths[m_lastTurnIndex] : m_longestTurn;
    if (m_file != NULL)
        fprintf(m_file, "%ld,%ld,%s\n", m_lastTurnLength, m_averageTurnLength, g_commHandler->m_speed->getSpeedText());
    return m_lastTurnLength;
}

// 0x804c10
void TurnTimer::restartTurnClock()
{
    m_lastTurnEndTime = TimeSystem::GetMilliseconds();
}
