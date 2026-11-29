// pauserequest.h: a request that holds a multiplayer game paused while it
// lives (PauseRequest: class name not known; it has no virtual table). The
// window procedure makes one when the system resumes from a suspension
// (BaseGame +0x1c); the requests live in a list, and the first one counted
// pauses the game through the comm handler (0x57e070), the last one gone
// lets it go on. Partly reconstructed: pauserequest.cpp says what is
// written.
//
// Original path: not known; pauserequest.h is provisional, as are the
// names.

#pragma once

#include <stddef.h>

#include "engine/core/intrusivelist.h"

// A class with a pointer member: /sdl zeroes it before its constructor runs.
class PauseRequest {
public:
    PauseRequest(int unk1, int unk2);    // 0x75a230
    // A copy, linked in the list; it counts as the original does, and the
    // first that counts pauses the game. A lambda of the game screen keeps
    // one (the restart's question).
    PauseRequest(const PauseRequest &other); // 0x75a1d0
    ~PauseRequest();                     // 0x75a2b0

    // The request no longer counts.
    void stopCounting();                // 0x75a370
    // Forgets every request's count (the comm handler's reset).
    static void resetRequests();         // 0x75a380
    // Pauses the game, or ends the pause.
    static void togglePause();         // 0x75a3c0
    // Whether the comm handler holds the game (its +0xa64 is 1): the
    // program is then not suspended, the main view does not scroll at the
    // window's edge in a game of several players.
    static bool isGameHeld();           // 0x75a3e0
    // 0x75a400: in the comm handler's states 3, 6
    // and 8, the pause turned on or off (the game screen's pause button).
    void toggleRequest();

    int unk_0x0;                        // +0x0
    int m_commState;                    // +0x4, the comm handler's state when it was made
    bool m_counted;                     // +0x8, it counts in the requests holding the game
    IntrusiveListLink<PauseRequest> m_link;  // +0xc, in the list of requests
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(PauseRequest, m_counted) == 0x8, "");
static_assert(offsetof(PauseRequest, m_link) == 0xc, "");
static_assert(sizeof(PauseRequest) == 0x14, "");
#endif
