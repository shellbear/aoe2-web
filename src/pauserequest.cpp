// pauserequest.cpp: the requests that hold a multiplayer game paused
// (pauserequest.h). Partly reconstructed: what the comm handler's reset
// reaches (0x75a380, and what it calls in this file), and the making and
// the end of a request (a message dialog holds one), with what they call.
//
// Original path: not known (provisional). The file follows
// networkspeeddata.cpp (which ends at 0x75a1c6) and starts with two
// constructors: a copy (0x75a1d0) and PauseRequest(int, int) (0x75a230);
// then the destructor (0x75a2b0), the list's GetNext (0x75a350, an instance
// of engine/core/intrusivelist.h), the methods 0x75a370 to 0x75a4e0, among
// them 0x75a3c0 (which calls the comm handler's 0x57e070) and 0x75a3e0
// (whether the program may be suspended: the comm handler's byte +0xa64 is
// 1). Its end is not settled. Its data: the count of the requests that hold
// the game (0xaf52ec), 0xaf52f0 and the list (0xaf52f4).
//
// Not reconstructed yet: 0x75a4e0 and what follows.

#include "pauserequest.h"

#include <array>

#include "game/comm/commhandler/commhandler.h"
#include "game/game.h"

// The requests that count (0xaf52ec), 0xaf52f0, and every request (0xaf52f4).
int g_pauseRequestCount;
int g_pausesLeft;
// 0x424c50 (static initialiser 479)
IntrusiveList<PauseRequest, &PauseRequest::m_link> g_pauseRequests;

// 0x75a1d0
PauseRequest::PauseRequest(const PauseRequest &other)
    : unk_0x0(other.unk_0x0), m_commState(other.m_commState), m_counted(other.m_counted)
{
    g_pauseRequests.InsertHead(this);
    if (m_counted && ++g_pauseRequestCount == 1)
        togglePause();
}

// 0x75a230
// A request made in a game (the comm handler's states 3 and 8) counts unless
// `unk2` says not to, and the first that counts pauses it; in state 6 one
// with both arguments 0 does too. The state is the comm handler there is
// (CommHandler::s_instance, 0xaf1af4, as the executable reads it; it was
// the game's comm_handler, the same object in a game, a null game's crash
// outside one; argsrcscan.py).
PauseRequest::PauseRequest(int unk1, int unk2) : unk_0x0(unk1), m_counted(false)
{
    g_pauseRequests.InsertHead(this);
    m_commState = CommHandler::get()->getState();
    if (m_commState == 3 || m_commState == 8) {
        if (unk2 != 0)
            return;
        m_counted = true;
        if (++g_pauseRequestCount != 1)
            return;
    }
    else if (m_commState != 6 || unk1 != 0 || unk2 != 0)
        return;
    togglePause();
}

// 0x75a2b0
// The last request that counted lets the game go on. Same 0.77: the
// executable has no stack cookie for the array of the states (as though
// the compiler had not seen its address taken; TODO(decomp): not
// understood), and returns from inside the loop.
PauseRequest::~PauseRequest()
{
    g_pauseRequests.Remove(this);
    std::array<int, 3> states = {3, 6, 8};
    for (std::array<int, 3>::iterator state = states.begin(); state != states.end(); state++) {
        if (m_commState == *state) {
            if ((m_commState == 3 || m_commState == 8) && m_counted) {
                if (--g_pauseRequestCount == 0)
                    togglePause();
                m_counted = false;
            }
            return;
        }
    }
}

// 0x75a350
template
PauseRequest *IntrusiveList<PauseRequest, &PauseRequest::m_link>::GetNext(PauseRequest *element);

// 0x75a370
void PauseRequest::stopCounting()
{
    m_counted = false;
}

// 0x75a380
void PauseRequest::resetRequests()
{
    g_pauseRequestCount = 0;
    g_pausesLeft = 3;
    for (PauseRequest *request = g_pauseRequests.GetFirst(); request != NULL; request = g_pauseRequests.GetNext(request))
        request->stopCounting();
}

// 0x75a3c0
// Pauses the game, or ends the pause, through the comm handler.
void PauseRequest::togglePause()
{
    if (g_game->comm_handler)
        g_game->comm_handler->TogglePause();
}

// 0x75a3e0
bool PauseRequest::isGameHeld()
{
    if (g_game->comm_handler)
        return g_game->comm_handler->isHoldingGame() == 1;
    return false;
}

// 0x75a400
// The pause button and key: in a game (states 3 and 8) the request starts
// or stops counting, the first counted pausing the game and the last gone
// letting it go on; in state 6 a held game is let go, else the pause turned
// on and 0xaf52f0 counted down when it is set, and the game told (its
// notice 0x96 with that count). 0.785: the tests, calls and stores match in
// order; this build guards the three states' array with a stack cookie,
// which the executable does not (a raw array and an initializer_list do
// the same), and merges the two tails that flip m_counted. The
// flip written in each arm stays one tail (0.785).
void PauseRequest::toggleRequest()
{
    const std::array<int, 3> states = {3, 6, 8};
    for (int state : states) {
        if (m_commState != state)
            continue;
        if (m_commState == 3 || m_commState == 8) {
            if (m_counted) {
                if (--g_pauseRequestCount == 0)
                    togglePause();
            } else if (++g_pauseRequestCount == 1) {
                togglePause();
            }
            m_counted = !m_counted;
        } else if (m_commState == 6) {
            if (isGameHeld()) {
                togglePause();
                return;
            }
            if (g_pausesLeft != 0) {
                togglePause();
                g_pausesLeft--;
            }
            g_game->notify(0x96, g_pausesLeft, 0, 0, 0);
        }
        return;
    }
}
