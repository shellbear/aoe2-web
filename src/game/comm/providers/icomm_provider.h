// icomm_provider.h: the interface of the network code to what carries its
// packets (IComm_Provider, by RTTI), and the interface its owner implements
// to hear from it (CommProviderCallback, by RTTI: the comm handler, at its
// +0x8). The comm handler makes the one provider there is (CommHandler's
// constructor, game/comm/commhandler/commhandler.cpp) and starts it (slot
// 1); through Steam it is TComm_Provider_Steam
// (game/comm/providers/steam/steam_com_provider.cpp, 0x25f8 bytes), which the
// browser replaces (offline). Partly reconstructed: icomm_provider.cpp says
// what is written; the slots keep their numbers but those whose use is known.
//
// The provider holds the table of the players it knows, the three parts it
// makes when it starts (the lobbies, the statistics, the workshop) and the
// dictionary of the handlers of the packets it can carry, which the comm
// handler and its file transfer fill.
//
// Original path: not known; game/comm/providers/icomm_provider.h is
// provisional. Every member name is ours.

#pragma once

#include <stddef.h>

#include "engine/reflect/pending.h"
#include "game/comm/com_players.h"
#include "game/comm/commpackethandler.h"

class CommMatchmakingCallback;
class IComm_Matchmaking;
class IComm_Stats;
class IComm_Workshop;

class CommClientConnect;
class CommP2PChannel;
class CommPlayer;

// What the provider asks its owner (CommProviderCallback, by RTTI; all
// slots pure). The comm handler answers (its slots at 0x5854a0, 0x585440,
// 0x585280, 0x5853d0, 0x5853f0, 0x585400 and 0x585420, in slot order). The
// names are ours; they differ from the comm handler's own methods of the
// same meaning (getHostSteamId, getLocalPlayerNumber).
class CommProviderCallback {
public:
    // Slot 0: a player's computer connects: whether it is let in.
    virtual bool onPeerConnected(const ref_ptr<CommP2PChannel> &channel) = 0;
    // Slot 1: whether the player of a Steam id is expected (in the lobby).
    virtual bool isPeerExpected(unsigned long long steamId) = 0;
    // Slot 2: a player of a Steam id as text, for the provider's log.
    virtual String describePeer(unsigned long long steamId) = 0;
    // Slot 3: the player of a Steam id, NULL for none.
    virtual CommPlayer *findPeer(unsigned long long steamId) = 0;
    // Slots 4 and 5: the host's Steam id and this computer's player's
    // number.
    virtual unsigned long long hostSteamId() = 0;
    virtual CommPlayerIndexIncludingGaia localPlayerNumber() = 0;
    // Slot 6: the humanity of the player of a number (1 to 8).
    virtual int humanityOf(unsigned int number) = 0;
};

class IComm_Provider {
public:
    // No parts yet, an empty table of players and no handlers (0x5b04a0).
    IComm_Provider();
    // The handlers leave the dictionary (0x5b0560; slot 0 is the deleting
    // destructor, 0x5b05c0).
    virtual ~IComm_Provider();

    // Slot 1: starts the provider for its owner, who hears from the parts
    // through the two interfaces. TComm_Provider_Steam's (0x5ba470) keeps the
    // second, makes the lobbies (m_matchmaking) and starts them with the
    // first, makes the statistics (m_stats), makes the workshop
    // (m_workshop) and starts it, adds four players and its own packet's
    // handler.
    virtual void start(CommMatchmakingCallback *matchmakingCallback, CommProviderCallback *providerCallback) = 0;
    // Slot 2: the Steam id of this computer's user (TComm_Provider_Steam's,
    // 0x5ba400: SteamUser's GetSteamID).
    virtual unsigned long long getLocalSteamId() = 0;
    // Slot 3: the name of a user: this computer's for the id 0, a friend's
    // otherwise (TComm_Provider_Steam's, 0x5ba430: SteamFriends'
    // GetPersonaName and GetFriendPersonaName).
    virtual const char *getPersonaName(unsigned long long steamId) = 0;
    // Slot 4: whether the user is logged on to Steam (TComm_Provider_Steam's,
    // 0x5ba6d0: SteamUser's BLoggedOn).
    virtual bool isLoggedOn() = 0;
    // Slot 5: the comm handler's destructor calls it; nothing deletes the
    // provider.
    virtual void vfunc_5() = 0;
    // Slot 6: sends a packet's bytes to the user of a Steam id, reliably or
    // not (TComm_Provider_Steam's, 0x5ba840).
    virtual void sendPacket(unsigned long long steamId, const void *data, unsigned int size, bool reliable) = 0;
    virtual void vfunc_7() = 0;
    // Slots 8 to 10: the comm handler's work of a frame calls 10 every
    // frame, and in a multiplayer game first 9 when 8 says so.
    virtual bool vfunc_8() = 0;
    virtual void vfunc_9() = 0;
    virtual void vfunc_10() = 0;
    // Slot 11: the comm handler's reset calls it, then slot 16.
    virtual void vfunc_11() = 0;
    // Opens a page of the web in Steam's overlay (the main menu's Workshop
    // dialog, MainMenuScreen::action).
    virtual void vfunc_12(const char *url) = 0;
    // Slot 13: the connection of this computer's own player when it hosts
    // a game (TComm_Provider_Steam's, 0x5bbc50; the comm handler's
    // 0x584250 gives it to the player).
    virtual ref_ptr<CommP2PChannel> FUN_005bbc50() = 0;
    // Slot 14: the connections of a computer joining the game of a host of
    // a Steam id, the host's and its own (TComm_Provider_Steam's,
    // 0x5bafe0; the comm handler's 0x5842f0 keeps them).
    virtual ref_ptr<CommClientConnect> FUN_005bafe0(unsigned long long hostSteamId) = 0;
    // Slot 15: the connection to the peer of a Steam id, made when there is
    // none (TComm_Provider_Steam's, 0x5bb6b0; a client takes the other
    // players' when the host's state comes).
    virtual ref_ptr<CommP2PChannel> FUN_005bb6b0(unsigned long long steamId) = 0;
    virtual void vfunc_16() = 0;
    virtual void vfunc_17() = 0;
    // Slot 18: adds a player of a name and an address to the table
    // (0x5b0640).
    virtual void AddPlayer(const char *name, CommPlayerAddress *address);

    CommProviderPlayers m_players;                  // +0x4, the players it knows
    IComm_Matchmaking *m_matchmaking;       // +0x2588, the lobbies
    IComm_Stats *m_stats;                   // +0x258c, the statistics and achievements
    IComm_Workshop *m_workshop;             // +0x2590, the shared mods
    CommPacketHandlers m_handlers;          // +0x2594, by packet number
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(IComm_Provider, m_players) == 0x4, "");
static_assert(offsetof(IComm_Provider, m_matchmaking) == 0x2588, "");
static_assert(offsetof(IComm_Provider, m_stats) == 0x258c, "");
static_assert(offsetof(IComm_Provider, m_workshop) == 0x2590, "");
static_assert(offsetof(IComm_Provider, m_handlers) == 0x2594, "");
static_assert(sizeof(IComm_Provider) == 0x25b4, "");
#endif
