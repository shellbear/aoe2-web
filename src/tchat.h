// tchat.h: the chat (TChat): the lines of chat the game shows, the players
// each message goes to, and the listeners of the messages; and the chat
// groups the comm handler keeps for each player (ChatGroups). Partly
// reconstructed: tchat.cpp says what is written.
//
// Original path: not known; tchat.h is provisional, after the class. TChat is
// the name the Definitive Edition's exported symbols give the class
// (CommHandler::CommHandler(TChat *)); it has no virtual table, so no RTTI.
// ChatGroups and every member name are ours.

#pragma once

#include <stddef.h>

#include <windows.h>

#include "engine/core/callback.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"

struct TauntPlayer;

class Stream;
class TChat;

// The chat groups of the players (and Gaia): for each, the players its chat
// goes to and the ones it has muted, one bit per player, as the packet
// CommPacketChatGroup carries them (ChatGroupMask, ChatGroupMaskMuted). The
// comm handler keeps one (+0xa4).
class ChatGroups {
public:
    ChatGroups();                               // 0x803630

    // Everyone's chat goes to players 1 to 8, and nobody is muted.
    void reset();                               // 0x8041e0
    // The mask of a destination map: bit i for the map's flag i (0x804200).
    unsigned short maskOf(const ChatDestinationMap &map);
    // A player's group mask and muted mask (0x8042a0, 0x8042b0).
    unsigned short getGroupMask(CommPlayerIndexIncludingGaia number);
    unsigned short getMutedMask(CommPlayerIndexIncludingGaia number);
    // A player's group mask and muted mask from a destination map; whether
    // it changed. Nothing for the invalid number (0x8047f0, 0x804860).
    int setGroupMask(CommPlayerIndexIncludingGaia number, const ChatDestinationMap &map);
    int setMutedMask(CommPlayerIndexIncludingGaia number, const ChatDestinationMap &map);
    // The same from a mask a player sent (CommPacketChatGroup; 0x804830,
    // 0x8048a0): no test of the number.
    int setGroupMask(CommPlayerIndexIncludingGaia number, unsigned short mask);
    int setMutedMask(CommPlayerIndexIncludingGaia number, unsigned short mask);
    // A player's two masks from the chat's destinations (its +0x18 and
    // +0x21); whether either changed (0x8048d0). Nothing without a chat.
    int setFromChat(CommPlayerIndexIncludingGaia number, TChat *chat);
    // A player's two masks given to the chat's two destination maps
    // (0x804120).
    void applyToChat(CommPlayerIndexIncludingGaia number, TChat *chat);
    // Not reconstructed yet (0x804580): the masks' part of a multiplayer
    // saved game (the Definitive Edition's saveChatGroup).
    Result saveChatGroup(Stream *outfile);
    // Not reconstructed yet (0x804300): what saveChatGroup wrote, read
    // back (the world's load of a multiplayer saved game, from 12.46).
    Result loadChatGroup(Stream *infile);

    unsigned short m_groupMasks[9];             // +0x0
    unsigned short m_mutedMasks[9];             // +0x12
};

// A line of the chat: its text (from malloc; null when the line is empty)
// and its kind.
struct ChatLine {
    char *text;                                 // +0x0
    int type;                                   // +0x4
};

// A line of the chat as its listeners are told of it (class name from the
// RTTI of the callbacks' argument; the members are ours): the line's number,
// whether it is a notice (kind 1), the chat and the line's text.
class ChatMessage {
public:
    int m_line;                                 // +0x0
    bool m_notice;                              // +0x4
    TChat *m_chat;                              // +0x8
    char *m_text;                               // +0xc
};

// The chat of the game, one for the program (BaseGame::setup_chat makes it
// for the game's window; g_chat).
class TChat {
public:
    TChat(HWND window);                         // 0x803640
    ~TChat();                                   // 0x803730

    // Empties every line (the comm handler's reset does).
    void ClearLines();                          // 0x804050
    // The text of a line by its number, NULL past the last (0x804090); the
    // number of the last line written (0x8040d0); the most lines, 50
    // (0x8040e0). A recording keeps the lines that start "@#".
    char *GetLine(unsigned int index);
    // 0x8040b0: the text of a line by its number, NULL past the last or for
    // a line of kind 2 (the game screen's chat panels show only these).
    char *GetShownLine(unsigned int index);
    int GetLineCount();
    int GetMaxLines();
    // Whether the lines went past the last and started again from the first
    // (+0x1c4; 0x4907a0, folded with StyledPanel::get_popup_info_name): the
    // game screen's scrolling of the chat reads it.
    int hasWrapped();

    // The flag of a player (1 to 8) in each of the two destination maps
    // (+0x18 and +0x21). The game's setup screen sets every player's first
    // flag and clears every second one; what the maps decide is not known
    // yet.
    // The player is passed by value as the index it is (every caller pushes
    // it so).
    void setDestination(CommPlayerIndexIncludingGaia player, bool value);      // 0x804930
    void setOtherDestination(CommPlayerIndexIncludingGaia player, bool value); // 0x804950
    // 0x8042d0: a player's flag in the first map (a flare is seen by the
    // world players of the comm players whose flag is set).
    int getDestination(CommPlayerIndexIncludingGaia player);
    // 0x804570: a player's flag in the second map (a flare from a player
    // whose flag is set is not shown).
    bool getOtherDestination(CommPlayerIndexIncludingGaia player);
    // 0x8037b0: a message put into the next line: its name (a player's,
    // or another sender's, as the terrain's debugging keys' "TerrainSystem";
    // null for a notice), its text, its sender (the invalid index for
    // none), its kind (1 a notice; 2 not told to the listeners), whether
    // its first character is kept as it is, and whether the taunts leave
    // it alone. 0 when no line was made.
    int addMessage(const char *name, const char *text, CommPlayerIndexIncludingGaia from, int kind, int plain,
                     int quiet);

    // The taunts (0x8042c0).
    TauntPlayer *getTaunts();

    // +0x0, told of each chat message (the game listens: Game's
    // GameSetupPreModManagerInit).
    CallbackList<void, const ChatMessage &> m_messageListeners;
    HWND m_window;                              // +0x14
    ChatDestinationMap m_chatGroup;                // +0x18
    ChatDestinationMap m_mutedPlayers;                // +0x21
    ChatLine m_lines[51];                       // +0x2c
    int m_wrapped;                              // +0x1c4, the lines went round once
    int m_lineCount;                            // +0x1c8
    TauntPlayer *m_taunts;                      // +0x1cc, the taunts
};

// 0x8041a0 (tchat.cpp, __cdecl): the chat's destinations of this computer's
// player taken into the comm handler's chat groups, and told the others when
// they changed.
class CommHandler;
void updateChatGroups(CommHandler *comm, TChat *chat);

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(ChatGroups) == 0x24, "");
static_assert(offsetof(TChat, m_window) == 0x14, "");
static_assert(offsetof(TChat, m_mutedPlayers) == 0x21, "");
static_assert(offsetof(TChat, m_lines) == 0x2c, "");
static_assert(offsetof(TChat, m_wrapped) == 0x1c4, "");
static_assert(offsetof(TChat, m_taunts) == 0x1cc, "");
static_assert(sizeof(TChat) == 0x1d0, "");
#endif
