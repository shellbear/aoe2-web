// aitimer.cpp: the AI scripts' timers (aitimer.h).
//
// Original path: not known (provisional). The file runs from 0x4d7a60
// to 0x4d7ee0. Written: the new game's constructor, the destructor,
// disable-timer's and enable-timer's setters (0x4d7c10, 0x4d7c30) and the
// timer's state and whether it has gone off (0x4d7e60, 0x4d7ea0), the save
// (0x4d7c60), the saved game's constructor (0x4d7a60); the rest
// (up to 0x4d7e30) is not reached by the run yet.

// game/world.h first, as game/world.cpp does.
#include "game/world.h"
#include "game/ai/aitimer.h"

#include <stddef.h>

#include "Decomp/Placeholders.h"
#include "engine/serialize/stream.h"
#include "game/baseworld.h"

// 0x4d7a60
AITimers::AITimers(Result *result, Stream *stream, World *world)
{
    m_world = world;
    int count = 50;
    if (g_readVersion < 11.96f)
        count = 10;
    for (int player = 0; player < 8; player++) {
        for (int timer = 0; timer < count; timer++) {
            *result = stream->Read(&m_timers[player][timer], 4);
            if (result->failure)
                return;
        }
    }
    if (count != 50) {
        for (int player = 0; player < 8; player++) {
            for (int timer = count; timer < 50; timer++)
                m_timers[player][timer] = -1;
        }
    }
}

// 0x4d7bf0
AITimers::AITimers(World *world)
{
    m_world = world;
    int *timer = &m_timers[0][0];
    for (int i = 0; i < 8 * 50; i++)
        timer[i] = -1;
}

// 0x4d7c10
void AITimers::disableTimer(int player, int timer)
{
    if (timer <= 50)
        m_timers[player - 1][timer - 1] = -1;
}

// 0x4d7c30
void AITimers::enableTimer(int player, int timer, int seconds)
{
    if (timer <= 50)
        m_timers[player - 1][timer - 1] = m_world->m_worldTime + seconds * 1000;
}

// 0x4d7c60
// Each player's fifty timers in turn; a failure is returned as it is (the
// result's copy, expanded).
Result AITimers::save(Stream *stream)
{
    for (int player = 0; player < 8; player++) {
        for (int timer = 0; timer < 50; timer++) {
            Result checked = stream->Write(&m_timers[player][timer], 4);
            if (checked.failure)
                return checked;
            checked.inspected = true;
        }
    }
    return Result();
}

// 0x4d7e60
int AITimers::getTimerState(int player, int timer)
{
    if (timer > 50)
        return 0;
    int time = m_timers[player - 1][timer - 1];
    if (time == -1)
        return 0;
    // The world's time is unsigned.
    return (unsigned int)m_world->m_worldTime >= (unsigned int)time ? 1 : 2;
}

// 0x4d7ea0
int AITimers::isTimerTriggered(int player, int timer)
{
    if (timer > 50)
        return 0;
    int time = m_timers[player - 1][timer - 1];
    if (time == -1)
        return 0;
    return (unsigned int)m_world->m_worldTime >= (unsigned int)time;
}

// 0x452310 (folded with other classes' identical destructors)
AITimers::~AITimers()
{
    m_world = NULL;
}
