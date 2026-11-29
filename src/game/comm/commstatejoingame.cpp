// commstatejoingame.cpp: the program mode of the main menu, which joins a
// multiplayer game's lobby (commstatejoingame.h), and the dialog that asks
// for a lobby's password (JoinGamePasswordDialog, by RTTI). Partly
// reconstructed: what the main menu runs without a lobby to join: the
// constructor, enter (which listens for requests to join a lobby), Escape,
// and the two answers of the password dialog, which cost little.
//
// Original path: not known (provisional). The file runs from 0x5c7020
// to 0x5c9330: the order of the decorated names starts over at CommStateJoinGame's
// constructor (`??0`, 0x5c7020) after CommStateCreateGame's file
// (from 0x5c6830), and at Civilization's constructor (0x5c9330, game/dlc/
// civilization.cpp) after it. In that order come the constructors
// (CommStateJoinGame's, JoinGamePasswordDialog's at 0x5c7210), the
// destructors (0x5c7340, 0x5c7570), CommLobby's assignment (`??4`, 0x5c7660),
// the body of a lambda (`??R`, 0x5c77a0), the deleting destructors
// (0x5c7930, 0x5c7960), the dialog's methods (0x5c79a0 to 0x5c7b10), the members of the
// file's std::function instances (`?_Copy` to `?_Target_type`, 0x5c8030
// to 0x5c8680), then CommStateJoinGame's methods: complete, enter, enterLobby,
// goToGameSetup, handle_key, lobbyEntered, onJoinRequested,
// onPasswordCancelled (slot 11), onPasswordEntered (slot 10, a jump to
// enterLobby), promptPassword and requestLobby (0x5c9110). Their names are
// ours, chosen to sort so. setState sorts last; the linker folded it with
// another setter.
//
// In it but not written here: CommStateJoinGame's destructor (0x5c7340),
// CommLobby's assignment (0x5c7660) and the deleting destructors
// (0x5c7930, 0x5c7960), which the compiler writes (this file's object has
// CommStateJoinGame's two, the same bytes as the executable's), and the
// members of the std::function instances (0x5c8030 to 0x5c8680), which come
// from the template.
// Not reconstructed yet (the main menu reaches them only with a lobby to
// join, a request to join one, or Escape while joining):
//   0x5c7210, 0x5c7570,    JoinGamePasswordDialog ("Match Visibility
//   0x5c79a0 to 0x5c7b10   Dialog", "dlg_main_popup"): its constructor,
//                          destructor, closing, password check (it calls
//                          slot 10 when the password is right) and controls
//   0x5c77a0               the body of lobbyEntered's lambda for the comm
//                          handler's players that drop out
//   0x5c8690               complete
//   0x5c88e0, 0x5c8a40     enterLobby, goToGameSetup
//   0x5c8c50, 0x5c8f30     lobbyEntered, onJoinRequested
//   0x5c9070, 0x5c9110     promptPassword, requestLobby
// and the bodies of their lambdas, inlined in the std::function members
// (0x5c8200 the lobby's data arrived; 0x5c8380 and 0x5c84a0 the lobby's
// players that drop out; 0x5c85b0 the lobby entered; 0x5c85d0 the game set
// up; 0x5c8370 calls 0x5c77a0).
//
// Known differences (tools/compare.py):
//   - the constructor (same 0.82): this compiler expands CommLobby's inline
//     constructor (icomm_matchmaking.h), where the executable calls the copy
//     kept out of line (0x5b1a00); the rest is the same.
//   - enter (same 0.86): Callback::connect (engine/core/callback.h) takes
//     its function by value, which adds an unwinding state for the argument
//     and moves the list's address; taken by const reference, enter scores
//     0.98 and Game::GameSetupPreModManagerInit 0.96 -> 0.99.

#include "game/comm/commstatejoingame.h"

#include <utility>

#include <windows.h>

#include "game/comm/commhandler/commhandler.h"
#include "game/comm/providers/icomm_matchmaking.h"
#include "game/comm/providers/icomm_provider.h"

// 0x5c7020
CommStateJoinGame::CommStateJoinGame(CommHandler *comm, unsigned long long lobbyId,
                                     std::function<void(const Result &)> done)
    : CommState(comm), m_state(0), m_done(std::move(done)), m_lobbyId(lobbyId)
{
}

// 0x5c87d0, 0x5c8480 (lambda)
// The lobby of the id is joined only on the first entry: a later one (back
// from a game) forgets it.
void CommStateJoinGame::enter()
{
    if (m_state != 0)
        m_lobbyId = 0;
    if (m_lobbyId == 0) {
        setState(1);
        CommHandler *comm = getCommHandler();
        if (m_joinRequested.m_list == NULL) {
            m_joinRequested.connect(&comm->m_provider->m_matchmaking->unk_0x30,
                                    [this](unsigned long long lobbyId) { onJoinRequested(lobbyId); });
        }
    } else {
        requestLobby();
    }
}

// 0x5c8ba0
bool CommStateJoinGame::handle_key(const KeyPress *key)
{
    if (key->key == VK_ESCAPE && m_state > 1) {
        complete(Result());
        return true;
    }
    return false;
}

// 0x5c8f90
void CommStateJoinGame::onPasswordCancelled()
{
    setState(1);
    complete(Result());
}

// 0x5c9060
void CommStateJoinGame::onPasswordEntered()
{
    enterLobby();
}

// 0x5aefd0 (the linker kept RGE_Communications_Synchronize's identical setter)
void CommStateJoinGame::setState(int state)
{
    m_state = state;
}
