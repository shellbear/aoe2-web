// icomm_matchmaking.h: the interface of the network code to the lobbies of
// multiplayer games (IComm_Matchmaking, by RTTI), the lobby it describes
// (CommLobby) and the interface its owner implements to answer it
// (CommMatchmakingCallback, by RTTI: the comm handler, at its +0x4). The
// provider makes one (IComm_Provider +0x2588) and starts it (slot 1);
// through Steam it is TComm_Matchmaking_Steam
// (game/comm/providers/steam/steam_com_matchmaking.cpp, 0x328 bytes), which
// the browser replaces (offline). Partly reconstructed: icomm_matchmaking.cpp
// says what is written; the slots keep their numbers but those whose use is
// known.
//
// Original path: not known; game/comm/providers/icomm_matchmaking.h is
// provisional. CommLobby, Tcomm_PlayerDroppedMessage's members and every
// member name are ours (Tcomm_PlayerDroppedMessage is the RTTI's name, as
// the argument of the callbacks).

#pragma once

#include <stddef.h>

#include <array>
#include <vector>

#include "engine/core/callback.h"
#include "engine/core/refcounted.h"
#include "engine/core/stringmap.h"
#include "engine/strings/strings.h"

class CommPreGameHostState;
class DlcPackage;
class GameFileInfo;
class GameOptions;
class IComm_Provider;

// A player who left a lobby, as the lobby tells of it: 16 bytes, passed by
// value (the comm handler's listener copies it whole): why, as a
// CommPlayerDroppedMessage's reason, and the player's Steam id (the comm
// handler's onLobbyPlayerDropped reads both).
class Tcomm_PlayerDroppedMessage {
public:
    unsigned char m_reason;                         // +0x0
    unsigned long long m_steamId;                   // +0x8
};

// What the matchmaking asks of its owner (CommMatchmakingCallback, by RTTI;
// all slots pure): the comm handler answers.
class CommMatchmakingCallback {
public:
    // The game options of the game being set up (the comm handler's).
    virtual GameOptions *vfunc_0() = 0;
    // The saved game to restore (the comm handler's +0xfb8) and a text the
    // comm handler keeps (+0x1020; TODO(decomp): its meaning).
    virtual ref_ptr<GameFileInfo> *vfunc_1() = 0;
    virtual String *vfunc_2() = 0;
    // Whether this computer hosts the game (the comm handler's IsHost).
    virtual bool vfunc_3() = 0;
    // Whether the comm handler is in its state 5.
    virtual bool vfunc_4() = 0;
};

// A lobby (0xf0 bytes): its Steam id, texts, the names of its eight
// players, numbers, and a list of Steam ids. The constructor is inline
// (IComm_Matchmaking's expands it); the destructor is the compiler's
// (0x5b0250, kept out of line).
class CommLobby {
public:
    CommLobby() : m_id(0), unk_0x9c(0), unk_0xa0(0), unk_0xa4(false), unk_0xa8(0), unk_0xac(0) {}

    unsigned long long m_id;                        // +0x0
    String unk_0x8;                                 // +0x8
    String unk_0x14;                                // +0x14
    String unk_0x20;                                // +0x20
    std::array<String, 8> m_playerNames;            // +0x2c
    int unk_0x8c;                                   // +0x8c
    String unk_0x90;                                // +0x90
    int unk_0x9c;                                   // +0x9c
    int unk_0xa0;                                   // +0xa0
    bool unk_0xa4;                                  // +0xa4
    int unk_0xa8;                                   // +0xa8
    int unk_0xac;                                   // +0xac
    String unk_0xb0;                                // +0xb0
    String unk_0xbc;                                // +0xbc
    String unk_0xc8;                                // +0xc8
    std::vector<unsigned long long> unk_0xd4;       // +0xd4, Steam ids
    String unk_0xe0;                                // +0xe0
};

class IComm_Matchmaking {
public:
    IComm_Matchmaking();                            // 0x5afed0
    virtual ~IComm_Matchmaking();                   // 0x5b0330; slot 0 (0x5b03c0 deleting)
    // Slot 1: starts the matchmaking for the provider, answering to the
    // owner (TComm_Provider_Steam's start calls it).
    virtual void start(IComm_Provider *provider, CommMatchmakingCallback *callback) = 0;
    virtual void vfunc_2() = 0;
    virtual void vfunc_3() = 0;
    virtual void vfunc_4() = 0;
    virtual void vfunc_5() = 0;
    // Slot 6: the comm handler's reset calls it.
    virtual void vfunc_6() = 0;
    virtual void vfunc_7() = 0;
    // Slot 8: kicks a member of the lobby, for a reason
    // (CommPlayerDroppedReason): the lobby's message "KICK" with the id and
    // the reason (TComm_Matchmaking_Steam's, 0x5b3790).
    virtual void kickMember(unsigned long long steamId, unsigned char reason) = 0;
    virtual void vfunc_9() = 0;
    virtual void vfunc_10() = 0;
    virtual void vfunc_11() = 0;
    // Slots 12 and 13: the lobby's texts, the host's state of the game set
    // up made into a map of texts, and that map's changed texts given to
    // the lobby, true when the lobby takes them (the game setup screen's
    // 0x65fe40).
    virtual StringMap getSetupTexts(CommPreGameHostState *hostState) = 0;
    virtual bool setSetupTexts(const StringMap &texts) = 0;
    virtual void vfunc_14() = 0;
    virtual void vfunc_15() = 0;
    // Slot 16: the id of the lobby (the game's id the synchroniser's log of
    // a desync names; TComm_Matchmaking_Steam's, 0x5b36a0).
    virtual unsigned long long getLobbyId() = 0;
    // The count of the lobbies found.
    virtual int vfunc_17();                         // 0x5b0460
    virtual void vfunc_18() = 0;
    virtual void vfunc_19() = 0;
    // Slot 20: the packages a member of the lobby has, as the lobby's data
    // names them; false when the lobby has no such data
    // (TComm_Matchmaking_Steam's, 0x5b5820).
    virtual bool getMemberPackages(unsigned long long steamId, std::vector<ref_ptr<DlcPackage>> *packages) = 0;
    virtual bool vfunc_21();                        // 0x5b0490
    virtual void vfunc_22() = 0;
    virtual void vfunc_23() = 0;
    virtual void vfunc_24() = 0;
    virtual void vfunc_25() = 0;
    virtual void vfunc_26() = 0;
    virtual void vfunc_27() = 0;
    // Slot 28: a user's value of a statistic of Steam ("STAT_ELO_DM",
    // "STAT_ELO_RM"): this computer's user's own when `fromLobby` is 0, the
    // one the lobby's data holds for the user otherwise
    // (TComm_Matchmaking_Steam's, 0x5b35a0).
    virtual int getUserStat(unsigned long long steamId, const char *name, int fromLobby) = 0;

    // The virtual table's pointer takes 8 bytes: the class is aligned to 8.
    // The kinds of the lists at +0x8 and +0x30 are those of the lambdas
    // CommStateJoinGame connects to them (game/comm/commstatejoingame.cpp).
    // +0x8: the data of the lobby asked for arrived (requestLobby, 0x5c9110).
    CallbackList<void> unk_0x8;                                     // +0x8
    // +0x1c, players that drop out of the lobby (the comm handler listens).
    CallbackList<void, Tcomm_PlayerDroppedMessage> m_playerDropped;
    // +0x30: a request to join the lobby of an id (a friend's invitation
    // through Steam; CommStateJoinGame::enter listens).
    CallbackList<void, unsigned long long> unk_0x30;                // +0x30
    CommLobby m_lobby;                              // +0x48, the lobby the player is in
    bool unk_0x138;                                 // +0x138
    std::vector<CommLobby> m_lobbies;               // +0x13c, the lobbies found
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(Tcomm_PlayerDroppedMessage) == 0x10, "");
static_assert(offsetof(CommLobby, m_playerNames) == 0x2c, "");
static_assert(offsetof(CommLobby, unk_0x90) == 0x90, "");
static_assert(offsetof(CommLobby, unk_0xb0) == 0xb0, "");
static_assert(offsetof(CommLobby, unk_0xd4) == 0xd4, "");
static_assert(offsetof(CommLobby, unk_0xe0) == 0xe0, "");
static_assert(sizeof(CommLobby) == 0xf0, "");
static_assert(offsetof(IComm_Matchmaking, m_playerDropped) == 0x1c, "");
static_assert(offsetof(IComm_Matchmaking, m_lobby) == 0x48, "");
static_assert(offsetof(IComm_Matchmaking, unk_0x138) == 0x138, "");
static_assert(offsetof(IComm_Matchmaking, m_lobbies) == 0x13c, "");
static_assert(sizeof(IComm_Matchmaking) == 0x148, "");
#endif
