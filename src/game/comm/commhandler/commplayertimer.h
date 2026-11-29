// commplayertimer.h: a stopwatch on the multimedia timer, which each comm
// player keeps (CommPlayer +0xc, game/comm/commhandler/commplayer.h): the
// time since it was started while it runs, the time it last measured when it
// does not. Partly reconstructed: commplayertimer.cpp says what is written.
//
// Original path: not known; the file names and every name here are ours.
// The class has no virtual table, so RTTI does not name it. 12 bytes.

#pragma once

#include <stddef.h>

#include "engine/core/timesystem.h"

class CommPlayer;

// What the game is told of a player who leaves (CommPlayerDroppedMessage,
// by RTTI of the callbacks' argument; 0x18 bytes): why, the player's Steam
// id, whether it was the host and this computer's, and the player. The
// member names are ours.
class CommPlayerDroppedMessage {
public:
    // From a player, whose connection gives the id (0x595fb0), and from an
    // id alone (0x595ff0; the rest left as it is).
    CommPlayerDroppedMessage(unsigned char reason, CommPlayer *player);
    CommPlayerDroppedMessage(unsigned char reason, unsigned long long steamId);

    unsigned char m_reason;             // +0x0
    unsigned long long m_steamId;       // +0x8
    bool m_wasHost;                     // +0x10
    bool m_wasLocal;                    // +0x11
    CommPlayer *m_player;               // +0x14
};

class CommPlayerTimer {
public:
    // Stopped, at nothing (0x596010).
    CommPlayerTimer();

    // Back to stopped at nothing (0x596020).
    void clear();
    // The time measured: since the start while it runs, else what it
    // measured when it stopped (0x596040).
    TimeSystem::TimeMs elapsed() const;
    // Started now unless it runs (0x596060).
    void start();
    // Stopped, having measured from a time given to now (0x596080: a ping's
    // answer carries the time it was sent).
    void stopAt(TimeSystem::TimeMs time);
    // When it last started (the comm handler's pings: 8 seconds since).
    // Not inline: its one copy is the linker's, folded with the other
    // getters of a member at +0x4 (0x4833c0).
    TimeSystem::TimeMs getStartTime() const;

    TimeSystem::TimeMs m_elapsed;       // +0x0, what it measured when it stopped
    TimeSystem::TimeMs m_start;         // +0x4, when it started, while it runs
    bool m_running;                     // +0x8
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(CommPlayerTimer, m_start) == 0x4, "");
static_assert(offsetof(CommPlayerTimer, m_running) == 0x8, "");
static_assert(sizeof(CommPlayerTimer) == 0xc, "");
#endif
