// commstatejoingame.h: the program mode of the main menu, which joins a
// multiplayer game's lobby (CommStateJoinGame, by RTTI; 0x250 bytes). The
// main menu makes it with the id of a Steam lobby to join, which the
// command line's +connect_lobby gives (0 for none), and with what to do when
// the joining ends; it is the game's program mode while the menu has the
// focus. Entering it the first time joins that lobby; without one it listens
// for the requests to join a lobby that Steam passes on (a friend's
// invitation), and joins those. Joining asks the lobby's data, asks for its
// password when it has one (JoinGamePasswordDialog), enters the lobby and
// then opens the game's setup; Escape gives up. Partly reconstructed:
// commstatejoingame.cpp says what is written.
//
// Original path: not known; game/comm/commstatejoingame.h is provisional.
// The class name is from RTTI; the member names are ours, chosen for the
// methods to sort as their addresses do (commstatejoingame.cpp).

#pragma once

#include <stddef.h>

#include <functional>
#include <memory>

#include "engine/core/callback.h"
#include "engine/result.h"
#include "game/comm/commstate.h"
#include "game/comm/providers/icomm_matchmaking.h"
#include "game/ui/statusmessage.h"

class CommHandler;
class CommPlayerDroppedMessage;

// Not reconstructed yet.

// The class has no destructor of its own: the compiler's (0x5c7340, kept out
// of line; 0x5c7930 deleting) does not store the class's virtual table.
class CommStateJoinGame : public CommState {
public:
    // No lobby joined yet, nothing listened to.
    CommStateJoinGame(CommHandler *comm, unsigned long long lobbyId,
                      std::function<void(const Result &)> done);               // 0x5c7020

    // Slot 2: joins the lobby of the id it was made with, the first time;
    // afterwards (and without one) listens for requests to join a lobby.
    virtual void enter();                                                       // 0x5c87d0
    // Slot 6: Escape gives up the joining once it has started (the result
    // is a success).
    virtual bool handle_key(const KeyPress *key);                               // 0x5c8ba0
    // Slot 10: the password dialog took the lobby's password: enters it.
    virtual void onPasswordEntered();                                           // 0x5c9060
    // Slot 11: the password dialog was cancelled: back to listening, and the
    // joining ends (a success).
    virtual void onPasswordCancelled();                                         // 0x5c8f90

    // The joining ends: the comm handler is reset when it has a game, the
    // status message goes, the lobby is forgotten and `done` is told.
    void complete(const Result &result);                                        // 0x5c8690
    // Enters the lobby (state 3), listening for its players that drop out.
    void enterLobby();                                                          // 0x5c88e0
    // The lobby's game is set up: the game's setup screen opens.
    void goToGameSetup();                                                       // 0x5c8a40
    // The lobby was entered (its id), or not (0): a failure.
    void lobbyEntered(unsigned long long lobbyId);                              // 0x5c8c50
    // A request to join a lobby: joins it unless it is the one the player is
    // in.
    void onJoinRequested(unsigned long long lobbyId);                           // 0x5c8f30
    // Asks for the lobby's password when it has one, else enters it.
    void promptPassword();                                                      // 0x5c9070
    // Starts the joining of m_lobbyId (state 2): shows the text 1220 and asks
    // for the lobby's data, or takes it when the matchmaking has it.
    void requestLobby();                                                        // 0x5c9110
    // The linker kept the identical setter of
    // RGE_Communications_Synchronize (0x5aefd0) for it.
    void setState(int state);

    // 0 before the first enter, 1 listening, 2 asking the lobby's data,
    // 3 entering the lobby, 4 in it.
    int m_state;                                                                // +0x10
    std::unique_ptr<StatusMessage> m_status;                                    // +0x14, while joining
    std::function<void(const Result &)> m_done;                                 // +0x18
    unsigned long long m_lobbyId;                                               // +0x40, the lobby to join
    CommLobby m_lobby;                                                          // +0x48, its data
    // The lobby's players that drop out (the matchmaking's m_playerDropped).
    Callback<void, Tcomm_PlayerDroppedMessage> m_lobbyPlayerDropped;           // +0x138
    // The comm handler's m_width: the game is set up (goToGameSetup).
    Callback<void> m_gameJoined;                                                   // +0x170
    // The matchmaking's m_horizontalAlignment: the lobby's data arrived.
    Callback<void> m_lobbyDataReceived;                                         // +0x1a8
    // The comm handler's players that drop out.
    Callback<void, const CommPlayerDroppedMessage &> m_playerDropped;          // +0x1e0
    // The matchmaking's m_isCarrying: requests to join a lobby (onJoinRequested).
    Callback<void, unsigned long long> m_joinRequested;                         // +0x218
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(StatusMessage) == 0x1, "");
static_assert(offsetof(CommStateJoinGame, m_state) == 0x10, "");
static_assert(offsetof(CommStateJoinGame, m_status) == 0x14, "");
static_assert(offsetof(CommStateJoinGame, m_done) == 0x18, "");
static_assert(offsetof(CommStateJoinGame, m_lobbyId) == 0x40, "");
static_assert(offsetof(CommStateJoinGame, m_lobby) == 0x48, "");
static_assert(offsetof(CommStateJoinGame, m_lobbyPlayerDropped) == 0x138, "");
static_assert(offsetof(CommStateJoinGame, m_gameJoined) == 0x170, "");
static_assert(offsetof(CommStateJoinGame, m_lobbyDataReceived) == 0x1a8, "");
static_assert(offsetof(CommStateJoinGame, m_playerDropped) == 0x1e0, "");
static_assert(offsetof(CommStateJoinGame, m_joinRequested) == 0x218, "");
static_assert(sizeof(CommStateJoinGame) == 0x250, "");
#endif
