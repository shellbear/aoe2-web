// commplayer.h: the players of a game as the network code knows them: for
// each of the eight a connection, a stopwatch, its index, a state and the
// count of commands it added for each turn. The game keeps the eight in one
// global (g_commPlayers), which the comm handler's reset clears.
//
// Original path: not known; game/comm/commhandler/commplayer.h is
// provisional (commplayer.cpp's path is the one its checks pass). The class
// name CommPlayer is from RTTI (PAVCommPlayer in the arguments of the
// handlers' templates) and so are the names of its methods addTurnCmds and
// cleanTurnCmds (their log texts); CommPlayers, TypedIndexArray,
// CommPlayerIndexExcludingGaia's typedef, the other method names and every
// member name are ours. The
// phantom type is the Definitive Edition's (an exported
// TypedIndex<CommPlayerIndexExcludingGaiaPhantomType, ..., 8, -1>::Null).
// Partly reconstructed: commplayer.cpp says what is written.

#pragma once

#include <stddef.h>

#include <array>
#include <map>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "game/comm/commhandler/commplayertimer.h"
#include "game/settings/gameoptionsplayer.h"

class ColorPlayerSet;
class CommPacketPreGameClientState;
class WorldPlayer;

// The index of one of the eight players, without Gaia: 0 to 7, -1 for none.
// The comm handler's lists that include Gaia take it plus one.
class CommPlayerIndexExcludingGaiaPhantomType;
typedef TypedIndex<CommPlayerIndexExcludingGaiaPhantomType, unsigned int, 8, 0xffffffff>
    CommPlayerIndexExcludingGaia;
// Its invalid index (TypedIndex<...>::Null in the Definitive Edition), -1 in
// the executable's .data (0xaad534).
extern CommPlayerIndexExcludingGaia g_nullCommPlayerIndexExcludingGaia;
// The number of the one player of a game without a network, 1 (0xaad530).
extern CommPlayerIndexIncludingGaia g_offlineLocalPlayerNumber;

// What a player's slot of the game setup screen shows of it (class name not
// known; 0x28 bytes): the name, the civilization's (or "Spectator"), the
// computer's script, and whether the name is the script's. The constructor,
// the move constructor and the destructor are the compiler's or inline: the
// executable keeps copies of them out of line (0x57c710, 0x596b40,
// 0x57d210).
class CommPlayerName {
public:
    CommPlayerName(String name, String civilization, String script)
        : m_name(static_cast<String &&>(name)), m_civilization(static_cast<String &&>(civilization)),
          m_script(static_cast<String &&>(script)), m_isScriptName(false)
    {
    }

    // The name with the civilization's in brackets, and the script's in
    // parentheses before them when there is one that is not the name
    // itself: "%s [%s]" or "%s (%s) [%s]" (0x61e550; its code lies among
    // game/settings/multiplayerquickmatchoptions.cpp's, where it is written).
    String getText() const;

    String m_name;              // +0x0
    String m_civilization;      // +0xc
    String m_script;            // +0x18
    bool m_isScriptName;        // +0x24
};

// A connection to a player's computer (CommP2PChannel, by RTTI; slots 2 on
// are pure: the Steam provider's TP2PAuthPlayer implements them, which the
// browser replaces). Only the slots the comm code calls are named; the rest
// keep their numbers.
class CommP2PChannel : public RefCounted {
public:
    virtual ~CommP2PChannel() {}                    // slot 1
    virtual void vfunc_2() = 0;
    // Slot 3: its state; 1 while connected (the comm handler's 0x583c40).
    virtual int getState() = 0;
    // Slot 4: whether the connection goes through the relay network
    // (TP2PAuthPlayer's 0x5b99c0 returns the Steam session state's
    // m_bUsingRelay, -0x15(%ebp) at 0x5b99ea): the lobby's ping texts show
    // "[R]" before it and the setup screen warns of it.
    virtual bool isRelayed() = 0;
    // Slot 5: whether the connection is good (the vote dialog logs "Good"
    // or "Bad" by it, 0x6b18a0). The name is ours.
    virtual bool isConnectionGood() = 0;
    // Slot 6: whether the player is still expected (TP2PAuthPlayer's asks
    // the provider's callback, 0x5b9a00); a file on its way out fails
    // without it (game/comm/commfiletransfer.cpp's 0x573520).
    virtual bool isStillExpected() = 0;
    // Slot 7: the player's 64-bit (Steam) id.
    virtual unsigned long long getOnlineId() = 0;
    // Slot 8: when it last heard from the player (TimeSystem's
    // milliseconds).
    virtual unsigned int getLastHeardTime() = 0;
    // Slot 9: the player as text, for the log (TP2PAuthPlayer's asks the
    // provider's callback, 0x5b9720).
    virtual String getDescription() = 0;
    // Slot 10: bytes sent to the player (TP2PAuthPlayer's 0x5b9a80; the file
    // transfer's messages go this way).
    virtual void sendData(const char *data, unsigned int size) = 0;
    virtual void vfunc_11() = 0;
    virtual void vfunc_12() = 0;
};

// The connections of a computer that joins a host's game, as the provider
// makes them (CommClientConnect, by RTTI; 0x10 bytes, TComm_Provider_Steam's
// slot 14, 0x5bafe0): the host's and this computer's own. The comm handler
// keeps it (+0xfbc) until the host's state comes, then gives each to its
// player. The destructor is the compiler's (0x5ba180, deleting); the member
// names are ours.
class CommClientConnect : public RefCounted {
public:
    ref_ptr<CommP2PChannel> m_hostChannel;          // +0x8
    ref_ptr<CommP2PChannel> m_localChannel;         // +0xc
};

// A player of the network game (0x28 bytes, no virtual table). The
// destructor is the compiler's (0x596dc0): the map, then the connection.
class CommPlayer {
public:
    // A player of an index; the members the comm handler's reset sets
    // (clear) are left as they are. The default argument makes the compiler
    // give the class a default constructor's closure for arrays (0x597090,
    // `??_F`), which passes the invalid index.
    CommPlayer(CommPlayerIndexExcludingGaia index = g_nullCommPlayerIndexExcludingGaia);   // 0x596a20
    // Takes another player's slot (0x596e30): the host's record of its state
    // and its player in the game options (the options' movePlayer), its
    // connection, stopwatch and state; the other player is cleared. Its own
    // index and the commands of its turns stay. CommPlayers' packPlayers
    // moves the players up with it.
    CommPlayer &operator=(CommPlayer &&other);

    // Back to a player who is not there: stopwatch stopped, no connection
    // (state 5), the host's record of its state cleared and its commands
    // taken out of the comm handler's queue.
    void clear();                                                   // 0x597760
    // The host's record of this player's state before the game: the comm
    // handler's second CommPreGameHostState holds one per player with Gaia
    // (+0xd50, the player's index plus one).
    CommPacketPreGameClientState *getPreGameClientState();          // 0x598580
    // The Steam id its player in the game options holds the slot for
    // (0x5985a0). The name is ours, chosen to sort where the code lies.
    unsigned long long getReservedSteamId();
    // What its slot shows (0x5979f0): "Closed" or "Open" for those slots, a
    // spectator's name with "Spectator", else the name and the
    // civilization's name: a human's name, or a computer's (its own, or one
    // of the civilization's), with its script's name. `form` 2 leaves out
    // what the world's player says of the name; `form` 1 does not add the
    // script's name in brackets to a scenario's name of a computer.
    CommPlayerName getDisplayName(int form);
    // The colours of its place (0x597930): the players' colours of its
    // colour's index (0x597940: 6 for a spectator, else the game options'
    // colour of its index, 0x60e530).
    const ColorPlayerSet *getColors();
    int getColorIndex();
    // The script its player in the game options names (0x5978b0; the world
    // player's 0x742b50 takes it for a computer).
    const String &getAiScript();
    // Its player's civilization in the game options (0x5978c0).
    ref_ptr<Civilization> getCivilization();
    // A player who is still in the game (state 5) takes a final state
    // (0x598bd0).
    void setFinalState(int state);
    // Its player in the game options, at its index (0x598310).
    GameOptionsPlayer *getGameOptionsPlayer();
    // Its place in the scenario, its game options player's (0x598610).
    ScenarioPlayerIndexNoGaia getScenarioPlayerIndex();
    // Its humanity in the game options (0x598380).
    int getHumanity();
    // The latency to the player in milliseconds, through the pace of the
    // turns; 0 without a connection (0x598390).
    unsigned int getLatency();
    // The player's 64-bit (Steam) id, its connection's slot 7, 0 without a
    // connection (0x598430).
    unsigned long long getOnlineId();
    // The milliseconds since its connection last heard from the player, 0
    // without a connection (0x598690), and whether they are more than
    // `limit` (0x5987e0). The names are ours, chosen to sort where the code
    // lies.
    unsigned int getTimeSinceHeard();
    bool hasTimedOut(unsigned int limit);
    // The time its stopwatch measured: the last ping (0x598450).
    TimeSystem::TimeMs getPingTime();
    // Its player in the world, for a player with a place in it, while there
    // is a world (0x598700), and the index of that place (0x598750).
    WorldPlayer *getWorldPlayer();
    WorldPlayerIndexIncludingGaia getWorldPlayerIndex();
    // The place in the world the player sees the game from: the first
    // player's (1) for a spectator, else its own (0x598630; Game::startGame
    // passes it to the world's new game).
    WorldPlayerIndexIncludingGaia getViewWorldPlayerIndex();
    // Its team in the game options: the resolved one, or the chosen one
    // (0x598670; 1 for none).
    int getTeam();
    // Whether a human, a computer or a spectator takes the slot (humanity
    // 2, 4 or 6) (0x598840).
    bool hasPlayer();
    // Whether the player has a place in the world (humanity 2, 3 or 4)
    // (0x598880).
    bool hasWorldPlace();
    // Whether the player is the host's (its index is the comm handler's
    // host index) (0x5988c0).
    bool isHost();
    // Whether its humanity is 3 (a human who left; the vote dialog asks it)
    // (0x5988f0). The name is ours.
    bool isHumanLeft();
    // Whether a humanity is a human's (2 or 3) (0x598910), and whether the
    // player's is (0x598950).
    static bool isHuman(int humanity);
    bool isHuman();
    // Whether its humanity is 2 (a human's, playing) (0x598900).
    bool isHumanPlaying();
    // Whether the host's record says the player is in the lobby (0x598990).
    bool isInLobby();
    // Whether the player is this computer's (0x5989a0).
    bool isLocal();
    // Whether the slot is open (humanity 0) (0x5989d0), and whether a
    // human takes it, playing or watching (humanity 2 or 6) (0x5989e0).
    // The names are ours, chosen to sort where the code lies.
    bool isOpen();
    bool isPeer();
    // Whether a human or a computer plays the slot (humanity 2 or 4)
    // (0x598800).
    bool isPlaying();
    // Its player's team in the game options (GameOptionsPlayer::setTeam:
    // the resolved one once there is one, else the chosen one); Wonder Race
    // puts every player in team 1 (0x598d70).
    void setTeam(int team);
    // Whether a person takes the slot: a human or a spectator (humanity 2,
    // 3 or 6) (0x598a20).
    bool isPerson();
    // Whether a spectator takes the slot (humanity 6) (0x598a60).
    bool isSpectator();
    // 0x5976b0 (cleanTurnCmds): the record of the commands of a turn let
    // go (a multiplayer game's turn).
    void cleanTurnCmds(unsigned int turn);
    // 0x5975c0: the count of the commands the player gave for a turn kept
    // (the packet ALL_DONE_CMD_CNT), unless a larger one is (logged in
    // category 15).
    void addTurnCmds(unsigned int turn, unsigned int count);
    // 0x5986b0: the count kept for a turn into *count (0 when there is
    // none); whether there is one. The name is ours, chosen to sort where
    // the code lies.
    bool getTurnCmds(unsigned int turn, unsigned int *count);
    // 0x598b70: the player resigned at the turn it named: a human playing
    // left (GameOptionsPlayer's 0x615940), a spectator's slot closed; the
    // final state 2, the turn and the connection let go. The name is ours.
    void resign();
    // 0x598da0: what the player reports of its speed and latency handed to
    // the pace of the turns (the packet ALL_DONE). The name is ours.
    void setTurnSpeed(unsigned char speed, unsigned char latency);
    // 0x598b20: a ping sent: the stopwatch started unless it runs. The name
    // is ours, chosen to sort in front of answerPing.
    void addPing();
    // 0x598b30: a ping's answer, sent at `time`: the stopwatch stopped at
    // it and the latency it measured handed to the pace of the turns. The
    // name is ours.
    void answerPing(TimeSystem::TimeMs time);
    // 0x597800: the player gone: its slot closed (or, for a human
    // playing, left: GameOptionsPlayer's 0x615940), its connection let go
    // and its final state 3.
    void drop();
    // Whether the player resigned (the game's +0x750, by its index with
    // Gaia) (0x5987a0).
    char hasResigned();
    // Its slot in the game options made an open one (0x598c90).
    void openSlot();
    // Its game options player made a human (0x598bf0) or a spectator
    // (0x598ca0) of a Steam id and a name.
    void setHuman(unsigned long long steamId, String name);
    void setSpectator(unsigned long long steamId, String name);
    void setIndex(CommPlayerIndexExcludingGaia index);              // 0x598d40
    // 0x598d50: the place in the scenario of its game options' player.
    void setScenarioPlayerIndex(ScenarioPlayerIndexNoGaia index);

    // The player's index among the comm handler's players with Gaia (one
    // more). Inline: clear and the methods that talk to the comm handler's
    // parts expand it.
    CommPlayerIndexIncludingGaia getIndexIncludingGaia() const
    {
        return CommPlayerIndexIncludingGaia(m_index.m_value + 1);
    }

    int unk_0x0;                                    // +0x0, 0 after clear
    int unk_0x4;                                    // +0x4, 0 after clear
    // The player's connection, as its class (inline: no code of its own).
    CommP2PChannel *getChannel() { return static_cast<CommP2PChannel *>(m_channel.pointer); }

    // +0x8, the player's connection, a CommP2PChannel (getChannel).
    // TODO(decomp): the member's own type is not settled.
    ref_ptr<RefCounted> m_channel;
    CommPlayerTimer m_timer;                        // +0xc
    CommPlayerIndexExcludingGaia m_index;           // +0x18
    int m_state;                                    // +0x1c, 5 after clear
    // +0x20, the commands added for each turn (addTurnCmds, 0x5975c0, and
    // cleanTurnCmds, 0x5976b0): a turn and a count.
    std::map<unsigned int, unsigned int> m_turnCmds;
};

// An array of a fixed count, which the players are kept in. A class
// template of its own: its destructor, which the executable keeps out of
// line for the unwinding of CommPlayers' constructor (0x596c10), sorts in
// front of std::_Tree's (0x596c70), and std::array's (0x596d20) and
// std::map's (0x596d70) behind that. Its name and arguments are ours.
template <class T, unsigned int Count>
class TypedIndexArray {
public:
    std::array<T, Count> m_items;                   // +0x0
};

// The eight players, each told its index. The array is a member, not a
// base: the constructor keeps the addresses of the players, of the array and
// of the member apart for its unwinding (0x596ab0), as a member makes it do.
class CommPlayers {
public:
    CommPlayers();                                  // 0x596ab0
    // 0x5976a0: a text sent from this computer's player to every player
    // (the comm handler's 0x588030; the vote controller's restore tells it
    // so). The name is ours, chosen to sort where the code lies.
    void broadcastText(const char *text);
    // Clears every player (the comm handler's reset).
    void clear();                                   // 0x5977d0
    // The players moved up to the front, in order, past the slots no one
    // takes (a player with a place, or a person, hasPlayer or isPerson),
    // and the game options' number of players set to how many there are
    // (0x598a70; the comm handler's calls when a game's players are
    // settled). The name is ours.
    void packPlayers();
    // The host's player (0x598330), and its index, from the comm handler's
    // host number (0x598350).
    CommPlayer *getHost();
    CommPlayerIndexExcludingGaia getHostIndex();
    // This computer's player (0x5983c0), by its index: the comm handler's
    // local number less one (0x5983e0).
    CommPlayer *getLocalPlayer();
    // 0x598770: this computer's player, NULL when its index is not valid.
    // The name is ours.
    CommPlayer *getLocalPlayerIfAny();
    CommPlayerIndexExcludingGaia getLocalIndex();
    // The number of players of the game options (0x598410: their
    // mNumPlayersExcludingGaia, as an index of a player).
    CommPlayerIndexExcludingGaia getPlayerCount();
    // 0x598460: the player whose connection has a Steam id, NULL for none.
    // The name is ours, chosen to sort where the code lies.
    CommPlayer *getPlayerOfSteamId(unsigned long long steamId);
    // 0x5984b0: the players that play the world player of an index, in
    // their order (WorldPlayerBase::getCommPlayers).
    std::vector<CommPlayer *> getPlayersOf(WorldPlayerIndexIncludingGaia index);

    TypedIndexArray<CommPlayer, 8> m_players;       // +0x0
};

// The players of the game (0xaf1af8).
extern CommPlayers g_commPlayers;

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(CommPlayer, m_channel) == 0x8, "");
static_assert(offsetof(CommPlayer, m_timer) == 0xc, "");
static_assert(offsetof(CommPlayer, m_index) == 0x18, "");
static_assert(offsetof(CommPlayer, m_state) == 0x1c, "");
static_assert(offsetof(CommPlayer, m_turnCmds) == 0x20, "");
static_assert(sizeof(CommPlayer) == 0x28, "");
static_assert(sizeof(CommPlayers) == 0x140, "");
#endif
