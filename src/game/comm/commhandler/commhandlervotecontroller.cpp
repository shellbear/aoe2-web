// commhandlervotecontroller.cpp: the votes of a multiplayer game
// (commhandlervotecontroller.h).
//
// Original path: game/comm/commhandler/commhandlervotecontroller.cpp, the
// path its checks pass (0x599330). The file starts with instances of
// templates (0x598e50, a send of a vote, and 0x598fe0, the vote packet's
// reflected writer), then the constructor (0x599080) and the methods (0x599110
// on, to about 0x599a80); its end is not settled.
//
// In front of it lie CommSavingNotice's constructor and destructor
// (0x598dd0, 0x598df0; a file of their own, whose name is not known: written here)
// and 0x598e30, a function of one more file.
//
// Also a vote packet's handling (0x599540) and a vote shown
// (0x599870); the sends of a vote (0x598e30, 0x598e50: CommHandler's
// templates, instantiated in commhandler.cpp, where they are defined).
// Also the methods from 0x599110 to 0x599a80: the vote on a
// save asked for, the dead connections dropped, the vote's time out, a
// vote started and its outcome carried out, and the vote packet's
// reflected writer (0x598fe0, a template's instance).

#include "game/comm/commhandler/commhandlervotecontroller.h"

#include "game/comm/commhandler/commhandler.h"

#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/callback.h"
#include "engine/core/timesystem.h"
#include "engine/reflect/reflect.h"
#include "game/comm/commhandler/commplayertimer.h"
#include "game/game.h"
#include "engine/ui/screenstack.h"
#include "game/ui/votedialog.h"

// 0x598dd0
CommSavingNotice::CommSavingNotice(CommHandler *commHandler) : m_commHandler(commHandler)
{
    m_commHandler->sendSavingBegin();
}

// 0x598df0
CommSavingNotice::~CommSavingNotice()
{
    m_commHandler->sendSavingEnd();
}

// 0x598fe0 (the reflection's writer of the vote packet, engine/reflect/
// reflect.h's template; the sends of a vote above need it)
template
Result ReflectRegistry::write<CommPacketVote>(Stream *pS, const CommPacketVote &value);

// 0x599080
CommHandlerVoteController::CommHandlerVoteController(CommHandler *commHandler)
    : m_playerWasDropped(false), m_commHandler(commHandler)
{
    reset();
}

// 0x599110
// The people still in the game are counted (with a place in the world,
// playing or watching, neither resigned nor dropped). With one only, the
// game is saved at once when that is this computer's player or this
// computer watches. Otherwise, under the same condition and in a program
// mode, the vote's dialog (kind 0) shows the asker's vote (2), the dialog
// made first when there is none; a new vote this computer asked for is
// told to everyone (text 13120).
void CommHandlerVoteController::requestRestoreSave(CommPlayerIndexIncludingGaia player)
{
    CommPlayer *local = g_commPlayers.getLocalPlayer();
    CommPlayerIndexExcludingGaia count = g_commPlayers.getPlayerCount();
    unsigned int people = 0;
    int localPlays = 0;
    for (unsigned int i = 0; i < count.m_value; i++) {
        CommPlayer *candidate = &g_commPlayers.m_players.m_items[i];
        WorldPlayer *worldPlayer = candidate->getWorldPlayer();
        if (candidate->hasWorldPlace() && candidate->isPeer() && !worldPlayer->isResigned()
            && !worldPlayer->isDropped()) {
            people++;
            if (candidate->isLocal())
                localPlays = 1;
        }
    }
    if (people == 1) {
        if (localPlays || local->isSpectator())
            m_commHandler->saveToRestoreAndExit();
        return;
    }
    if (!localPlays && !local->isSpectator())
        return;
    if (g_game->prog_mode.pointer->m_mode == 0)
        return;
    if (m_dialog.get() != NULL) {
        static_cast<VoteDialog *>(m_dialog.get())->setPlayerStatus(player, 2);
        return;
    }
    m_dialog = new VoteDialog(g_screenStack->getTop(), 0, this);
    static_cast<VoteDialog *>(m_dialog.get())->setPlayerStatus(player, 2);
    if (local->getIndexIncludingGaia().m_value == player.m_value)
        g_commPlayers.broadcastText(g_game->getStringText(0x3340));
}

// 0x599330
// The players whose connection is not connected (state 1) are dropped
// (reason 0), each logged, unless the network is being watched: a peer was
// found disconnected (the comm handler's +0x101c) or this computer's
// connection has not been steady for 20 seconds. Then, when there was one,
// this computer's player is dropped instead, if it has a connection.
void CommHandlerVoteController::dropDeadConnections()
{
    CommPlayerIndexExcludingGaia count = g_commPlayers.getPlayerCount();
    bool waiting = m_commHandler->m_connectionStallTime != 0 || !isConnectionSteady();
    bool deadFound = false;
    for (unsigned int i = 0; i < count.m_value; i++) {
        CommPlayer *player = &g_commPlayers.m_players.m_items[i];
        if (!player->isPeer() || player->isLocal() || player->m_channel.pointer == NULL
            || player->getChannel()->getState() == 1)
            continue;
        if (waiting) {
            deadFound = true;
            continue;
        }
        CommPlayerDroppedMessage dropped(0, player);
        player->drop();
        CallbackInvoker<void, const CommPlayerDroppedMessage &>(&m_commHandler->m_playerDropped).Call(dropped);
        if (g_syncLogger->FUN_0076bc60(6))
            g_syncLogger->FUN_0056b100(__FILE__, 0xd3, 6, " dropDeadConnections: drop player %d",
                                       (unsigned long)(player->m_index.m_value + 1));
    }
    if (!deadFound)
        return;
    for (unsigned int i = 0; i < count.m_value; i++) {
        CommPlayer *player = &g_commPlayers.m_players.m_items[i];
        if (player->isLocal() && player->m_channel.pointer != NULL) {
            CommPlayerDroppedMessage dropped(0, player);
            player->drop();
            CallbackInvoker<void, const CommPlayerDroppedMessage &>(&m_commHandler->m_playerDropped).Call(dropped);
            if (g_syncLogger->FUN_0076bc60(6))
                g_syncLogger->FUN_0056b100(__FILE__, 0xe7, 6, " dropDeadConnections: drop player %d",
                                           (unsigned long)(player->m_index.m_value + 1));
            return;
        }
    }
}

// 0x599500
// Two minutes in the first six turns, 15 seconds after.
TimeSystem::TimeMs CommHandlerVoteController::getVoteTimeout()
{
    return m_commHandler->m_turn < 6 ? 120000 : 15000;
}

// 0x599520
bool CommHandlerVoteController::isConnectionSteady()
{
    return TimeSystem::GetMilliseconds() - m_commHandler->m_lastOfflineTime >= 20000;
}

// 0x599540
// Without a vote on a player dropping, the viewed player is asked for and
// not used.
void CommHandlerVoteController::onVotePacket(const CommReceivedMessage &message, const CommPacketVote &packet)
{
    if (packet.m_type == CommPacketVote::Dropping) {
        if (m_dialog.m_object == NULL)
            m_dialog = new VoteDialog(g_screenStack->getTop(), 1, this);
    } else {
        g_game->getViewedPlayer();
    }
    if (m_dialog.m_object == NULL)
        return;
    unsigned int local = g_commPlayers.getLocalPlayer()->m_index.m_value + 1;
    if (packet.m_commPlayerIndex.m_value == local && packet.m_status == CommPacketVote::PROBLEM) {
        if (message.m_steamId != m_commHandler->getLocalSteamId()) {
            CommPacketVote::Type type = packet.m_type;
            unsigned int number = g_commPlayers.getLocalPlayer()->m_index.m_value + 1;
            CommPacketVote::Status status = static_cast<CommPacketVote::Status>(
                static_cast<VoteDialog *>(m_dialog.get())->getLocalVote());
            m_commHandler->sendToEveryone(CommPacketVote(status, type, CommPlayerIndexIncludingGaia(number)), false);
        }
    } else {
        CommPlayer *player = &g_commPlayers.m_players.m_items[packet.m_commPlayerIndex.m_value - 1];
        if (packet.m_commPlayerIndex.m_value != local && packet.m_status == CommPacketVote::PROBLEM
            && message.m_steamId != player->getOnlineId() && player->getOnlineId() != 0)
            m_commHandler->sendToPlayer(player->getOnlineId(),
                                        CommPacketVote(CommPacketVote::PROBLEM, packet.m_type, packet.m_commPlayerIndex),
                                        false);
        static_cast<VoteDialog *>(m_dialog.get())->setPlayerStatus(packet.m_commPlayerIndex, packet.m_status);
    }
    static_cast<VoteDialog *>(m_dialog.get())->logStatus(0xc);
}

// 0x599770
// The dead connections dropped first. Without a vote, one starts when the
// others have fallen behind for too long (startVoteIfLate); then a vote's
// outcome (checkVote). A vote that dropped players, the others not caught
// up, begins the turns again and the turn does not go on (false).
bool CommHandlerVoteController::canTurnProceed()
{
    dropDeadConnections();
    if (m_dialog.m_object == NULL) {
        if (!startVoteIfLate())
            return false;
        if (m_dialog.m_object == NULL)
            return true;
    }
    bool held = checkVote();
    if (held && m_playerWasDropped && !m_commHandler->AreOthersCaughtUp()) {
        m_commHandler->restartTurns();
        held = false;
    }
    m_playerWasDropped = false;
    return held;
}

// 0x5997d0
// Whether the others have caught up; when they have not for longer than
// the vote's time out since the turns began (the comm handler's +0xa68),
// this computer's player asks every player to vote on the dropping
// (WAIT_VOTE).
bool CommHandlerVoteController::startVoteIfLate()
{
    if (m_commHandler->AreOthersCaughtUp())
        return true;
    TimeSystem::TimeMs begun = m_commHandler->m_lastTurnTime;
    if (TimeSystem::GetMilliseconds() - begun > getVoteTimeout()) {
        CommPacketVote packet(CommPacketVote::WAIT_VOTE, CommPacketVote::Dropping,
                              g_commPlayers.getLocalPlayer()->getIndexIncludingGaia());
        m_commHandler->sendToEveryone(packet, false);
    }
    return false;
}

// 0x599870
void CommHandlerVoteController::showPlayerVote(CommPlayerIndexIncludingGaia player, int kind)
{
    if (m_dialog.get() != NULL)
        static_cast<VoteDialog *>(m_dialog.get())->setPlayerStatus(player, kind);
}

// 0x5998b0
// The dialog's outcome: under way (it closes once the others have caught up
// in a vote of kind 1... TODO(decomp): +0x314's meaning); the players voted
// out dropped at the lowest turn of the voters (the turn held: true); go on
// (true); otherwise this computer's player leaves (state 4), the game's
// end is told and the game saved.
bool CommHandlerVoteController::checkVote()
{
    std::vector<CommPlayer *> dropped;
    int outcome = static_cast<VoteDialog *>(m_dialog.get())->commUpdate(&dropped);
    if (outcome == 0) {
        if (m_commHandler->AreOthersCaughtUp() && static_cast<VoteDialog *>(m_dialog.get())->m_kind == 1)
            static_cast<VoteDialog *>(m_dialog.get())->close();
        return false;
    }
    if (outcome == 2) {
        unsigned int turn = static_cast<VoteDialog *>(m_dialog.get())->getLowestVoterTurn();
        static_cast<VoteDialog *>(m_dialog.get())->close();
        for (CommPlayer *player : dropped) {
            m_commHandler->sendDropPlayer(player, turn);
            m_playerWasDropped = true;
        }
        return true;
    }
    if (outcome == 1) {
        static_cast<VoteDialog *>(m_dialog.get())->close();
        return true;
    }
    static_cast<VoteDialog *>(m_dialog.get())->close();
    g_commPlayers.getLocalPlayer()->setFinalState(4);
    if (g_game != NULL)
        g_game->timeGameEnd();
    m_commHandler->saveToRestoreAndExit();
    return false;
}
