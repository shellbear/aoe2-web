// commhandlervotecontroller.h: the votes of a multiplayer game
// (CommHandlerVoteController: the class name is ours, after its file; it has
// no virtual table). The comm handler holds one (+0xd8). Reconstructed
// (commhandlervotecontroller.cpp); its dialog is game/ui/votedialog.h's.
//
// Original path: game/comm/commhandler/commhandlervotecontroller.cpp is the
// path its checks pass (0x599330); the header's is provisional.

#pragma once

#include <stddef.h>

#include "engine/core/handleobject.h"
#include "engine/core/timesystem.h"
#include "engine/reflect/pending.h"

class CommHandler;
class CommHandlerVoteController;
class CommPacketVote;
class ScreenPanel;
class CommReceivedMessage;
class VoteDialog;

// While it lives, the other players are told this computer saves (the comm
// handler's 0x5884c0 when it is made, 0x5884f0 when it goes; its
// multiplayer save, 0x587f90, holds one). Class name not known (ours); its
// code (0x598dd0, 0x598df0) lies in front of the vote controller's file, in a
// file of its own whose name is not known either.
class CommSavingNotice {
public:
    CommSavingNotice(CommHandler *commHandler);     // 0x598dd0
    ~CommSavingNotice();                            // 0x598df0

    CommHandler *m_commHandler;                     // +0x0
};

class CommHandlerVoteController {
public:
    CommHandlerVoteController(CommHandler *commHandler);   // 0x599080
    // 0x599330: the players whose connection is dead dropped (the log
    // names it).
    void dropDeadConnections();
    // 0x599500: how long the others may fall behind before a vote on the
    // dropping (in milliseconds). The name is ours.
    TimeSystem::TimeMs getVoteTimeout();
    // 0x599520: whether this computer has had its connection for 20
    // seconds (since the comm handler's +0x1014). The name is ours.
    bool isConnectionSteady();
    // 0x599770: whether the turn may go on (the comm handler's
    // doInGameCycle), the dead connections dropped and a vote started or
    // checked.
    bool canTurnProceed();
    // 0x5997d0, 0x5998b0: a vote started when the others are late, and the
    // vote's outcome carried out. The names are ours, chosen to sort where
    // the code lies.
    bool startVoteIfLate();
    bool checkVote();
    // 0x599540: a vote packet received (the comm handler's onPacketVote
    // hands it on): a vote on a player dropping opens the dialog when none
    // is open. With a dialog: a PROBLEM about this computer's player from
    // another computer is answered to everyone with this computer's vote;
    // otherwise a PROBLEM about another player is passed on to that player
    // (when it is not the sender and has an id), and the vote shown; then
    // the dialog's 0x6b18a0.
    void onVotePacket(const CommReceivedMessage &message, const CommPacketVote &packet);
    // 0x599870: a player's vote of a kind shown in the dialog, when there
    // is one (the comm handler's onPacketIResign passes 4).
    void showPlayerVote(CommPlayerIndexIncludingGaia player, int kind);
    // 0x599110: a save for a restore asked by a player (the comm
    // handler's 0x584090): at once when one person is left, else voted on.
    void requestRestoreSave(CommPlayerIndexIncludingGaia player);

    // Ends the vote under way: its dialog goes (the dialog clears the handle
    // as it is deleted). The object is read without handleCast, which the
    // executable would call. Inline: the constructor and CommHandler's reset
    // expand it.
    void reset()
    {
        if (m_dialog.m_object != NULL)
            delete m_dialog.m_object;
        unk_0xc = 0;
        m_playerWasDropped = false;
    }

    Handle<HandleObject> m_dialog;      // +0x0, the dialog of the vote under way
    int unk_0xc;                        // +0xc
    bool m_playerWasDropped;                      // +0x10
    CommHandler *m_commHandler;         // +0x14
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(CommHandlerVoteController, unk_0xc) == 0xc, "");
static_assert(offsetof(CommHandlerVoteController, m_commHandler) == 0x14, "");
static_assert(sizeof(CommHandlerVoteController) == 0x18, "");
#endif
