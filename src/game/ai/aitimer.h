// aitimer.h: the AI scripts' timers (`(enable-timer 3 60)`,
// `(timer-triggered 3)`): fifty per computer player, each the world time at
// which it goes off, -1 when it is off.
//
// Original path: not known; game/ai/aitimer.h is provisional (the AI's files
// are linked in the order of their names, and this code lies between the
// tactical AI's, 0x4d7970, and the trade AI's, 0x4d7ee0). The class has no
// virtual function: its name and its members' are ours.

#pragma once

#include "engine/result.h"

class Stream;
class World;

// 0x644 bytes. One, made by AIScriptGlobals (g_aiTimers); the actions and
// facts reach a player's timers by the player's number (1 to 8) and the
// timer's (1 to 50).
class AITimers {
public:
    // Reads the timers from a saved game: what the save writes, each
    // player's in turn; a game older than 11.96 holds ten a player (the
    // others off).
    AITimers(Result *result, Stream *stream, World *world);    // 0x4d7a60
    AITimers(World *world);     // 0x4d7bf0
    ~AITimers();                // 0x452310 (folded)

    // disable-timer, and enable-timer (the world's time + seconds x 1000);
    // a timer past 50 is left alone (one below 1 is not checked).
    void disableTimer(int player, int timer);               // 0x4d7c10
    void enableTimer(int player, int timer, int seconds);   // 0x4d7c30
    // A timer's state (up-timer-status): 0 off (or past 50), 1 gone off,
    // 2 running.
    int getTimerState(int player, int timer);               // 0x4d7e60
    // timer-triggered: whether a timer (up to 50) runs and has gone off.
    int isTimerTriggered(int player, int timer);            // 0x4d7ea0
    // The timers into a saved game, each in turn (AIScriptGlobals' save).
    Result save(Stream *stream);                            // 0x4d7c60

    World *m_world;             // +0x0
    int m_timers[8][50];        // +0x4, -1: off
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(AITimers) == 0x644, "");
#endif
