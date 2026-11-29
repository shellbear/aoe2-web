// votedialog.h: the vote dialog over the game's screen (VoteDialog, by
// RTTI; "Vote System Dialog"; 0x360 bytes): what the players vote when one
// drops (kind 1) or asks to save and leave (kind 0). Each person still in
// the game has a line: the name, the state of the connection, the vote; this
// computer's player votes with three radio buttons (wait, continue, save and
// exit), and the chat goes on below. The vote controller
// (game/comm/commhandler/commhandlervotecontroller.h) makes it and asks it.
//
// Original path: game/ui/votedialog.cpp, the path its checks pass
// (0x6aee80, 0x6b1020, 0x6b18a0). Its code lies from 0x6ae7c0 to 0x6b1ef0
// (votedialog.cpp's header comment).

#pragma once

#include <stddef.h>

#include <vector>

#include "engine/core/callback.h"
#include "engine/core/handleobject.h"
#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/ui/dialogpanel.h"

class ButtonPanel;
class CommHandlerVoteController;
class CommPlayer;
class CommPlayerDroppedMessage;
class EditPanel;
class ScreenPanel;
class ScrollBarPanel;
class TextPanel;
class TShape;

class VoteDialog : public DialogPanel {
public:
    // A person's line: its three texts, the player and its vote (a
    // CommPacketVote::Status). 0x2c bytes; the copy and the destructor are
    // the compiler's (0x6ae9f0, 0x6b08e0).
    struct Voter {
        Handle<TextPanel> m_name;       // +0x0
        Handle<TextPanel> m_info;       // +0xc, the state of the connection (CommPlayerInfo)
        Handle<TextPanel> m_vote;       // +0x18
        CommPlayer *m_player;           // +0x24
        unsigned char m_status;         // +0x28
    };

    // Over a screen, of a kind (0 a save asked for, 1 a player dropping),
    // for the controller (0x6aee80).
    VoteDialog(ScreenPanel *parent, int kind, CommHandlerVoteController *controller);

    // Each line's colour (the frame 0 of "dlg_plbn.shp" in the player's
    // colour) beside its name.
    void draw() override;                                               // slot 15, 0x6b1520

    // At 0x6b1020 (commUpdate, by its log texts): the votes counted after the
    // connections are checked (one silent for 15 seconds is voted a PROBLEM,
    // this computer's own one when its connection is not steady); the
    // outcome so far: 0 under way, 1 go on, 2 drop the players in *dropped
    // (those with a PROBLEM), 3 save and leave.
    int commUpdate(std::vector<CommPlayer *> *dropped);
    // Points past the "@#" and the colour of a recorded chat line; the
    // colour 0xff and the flag cleared (0x6b13d0).
    void stripChatPrefix(char **text, unsigned char *color, bool *flag);
    // Every 200 ms, the state of each person's connection (0x6b1400).
    void updateInfo();
    // At 0x6b1650: a new line of the chat (by its number) added, in a game
    // with a network; the oldest of 100 let go, and the list kept at its end.
    void onChatLineAdded(int line);
    // At 0x6b1820: this computer's player's vote, PROBLEM (3) without a line.
    unsigned char getLocalVote();
    // At 0x6b1850: the lowest turn among the voters' that are not PROBLEM
    // or DROPPED, from the comm handler's turn; the turn the dropped players
    // drop at.
    unsigned int getLowestVoterTurn();
    // At 0x6b18a0 (logStatus, by its log texts): the connections to the other
    // players and every vote logged in a category of the synchronisation
    // log (the controller passes 0xc).
    void logStatus(int category);
    // The players with a place in the world who play: a human playing, or
    // one neither a computer's, resigned nor with +0x0 set (0x6b1b40).
    int countPlayers();
    // The chat's field sent (unless it is a command) and emptied (0x6b1be0).
    void sendChat();
    // A player dropped out: its line DROPPED (0x6b1c70).
    void onPlayerDropped(CommPlayer *player);
    // This computer's player leaves (its final state 2) and the game quits
    // (0x6b1cd0).
    void quit();
    // This computer's player's vote sent (0x6b1cf0).
    void vote(unsigned char status);
    // A player's vote sent to everyone (0x6b1d20).
    void sendStatus(CommPlayerIndexIncludingGaia player, unsigned char status);
    // A line's vote shown, and this computer's own on its buttons (a vote to
    // go on against a save told in the chat) (0x6b1d70).
    void setStatus(Voter *voter, unsigned char status);
    // A player's vote of a status shown (0x6b1e90).
    void setPlayerStatus(CommPlayerIndexIncludingGaia player, int status);
    // The dialog closed (`delete this`; the code is folded with another
    // file's at 0x5c79a0, so it has no address of its own to compare).
    void close();

    // A line of the chat put at the end of the list. Inline: the
    // constructor expands it.
    void appendChatLine(int line);

    Handle<TextPanel> m_title;                  // +0x248
    Handle<TextPanel> m_timeLeft;               // +0x254, the seconds left (kind 1)
    Handle<TextPanel> m_nameTitle;              // +0x260, 0x333d
    Handle<TextPanel> m_infoTitle;              // +0x26c, 0x333e
    Handle<TextPanel> m_voteTitle;              // +0x278, 0x333f
    Handle<ButtonPanel> m_waitButton;           // +0x284, 0x23bf, WAIT_VOTE
    Handle<ButtonPanel> m_continueButton;       // +0x290, 0x3331, CONTINUE_VOTE
    Handle<ButtonPanel> m_saveButton;           // +0x29c, 0x23c1, SAVE_AND_EXIT_VOTE
    Handle<ButtonPanel> m_quitButton;           // +0x2a8, 0x333c (kind 1)
    Handle<ScrollBarPanel> m_chatScrollBar;     // +0x2b4
    Handle<EditPanel> m_chatInput;              // +0x2c0, not for a spectator
    Handle<TextPanel> m_chatTitle;              // +0x2cc, 0x2668
    Handle<TextPanel> m_yourVoteTitle;          // +0x2d8, 0x333b
    Handle<TextPanel> m_chat;                   // +0x2e4
    ref_ptr<TShape> m_playerButtonShape;        // +0x2f0, "dlg_plbn.shp"
    std::vector<Voter> m_voters;                // +0x2f4
    unsigned int m_shownTime;                   // +0x300, when the constructor ended
    int unk_0x304;                              // +0x304
    unsigned int m_startTime;                   // +0x308
    int unk_0x30c;                              // +0x30c
    int m_playerCount;                          // +0x310, countPlayers at the start
    unsigned char m_kind;                       // +0x314, 0 a save, 1 a drop
    unsigned int m_infoTime;                    // +0x318, updateInfo's last
    CommHandlerVoteController *m_controller;    // +0x31c
    bool m_connected;                           // +0x320, while this computer's connection is steady
    // +0x328, on the comm handler's players dropping (onPlayerDropped).
    Callback<void, const CommPlayerDroppedMessage &> m_playerDropped;
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(VoteDialog::Voter) == 0x2c, "");
static_assert(offsetof(VoteDialog::Voter, m_player) == 0x24, "");
static_assert(offsetof(VoteDialog, m_title) == 0x248, "");
static_assert(offsetof(VoteDialog, m_chat) == 0x2e4, "");
static_assert(offsetof(VoteDialog, m_playerButtonShape) == 0x2f0, "");
static_assert(offsetof(VoteDialog, m_voters) == 0x2f4, "");
static_assert(offsetof(VoteDialog, m_startTime) == 0x308, "");
static_assert(offsetof(VoteDialog, m_kind) == 0x314, "");
static_assert(offsetof(VoteDialog, m_controller) == 0x31c, "");
static_assert(offsetof(VoteDialog, m_connected) == 0x320, "");
static_assert(offsetof(VoteDialog, m_playerDropped) == 0x328, "");
static_assert(sizeof(VoteDialog) == 0x360, "");
#endif
