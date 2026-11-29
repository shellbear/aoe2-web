// commhandler.h: the handler of the network code (CommHandler, by RTTI): it
// makes the provider that carries the packets (through Steam), handles the
// packets of a game, keeps the players' commands in order, the pace of the
// turns, the synchronisation checks and the command log, and tells the game
// of what happens through its lists of callbacks. BaseGame makes the one
// there is (BaseGame::setup_comm) and updates it every frame. Partly
// reconstructed: its creation, destruction and reset, what the game's setup
// and its frames call, and the registration of the packets with the
// reflection (commhandler.cpp).
//
// Original path: game/comm/commhandler/commhandler.cpp is the path its checks
// pass; the header's is not known. The class name and its three bases are
// from RTTI; CommHandler::get is the Definitive Edition's name (in the text
// of its checks, `CommHandler::get()->getChatGroupGameOption()`); the other
// names are ours.

#pragma once

#include <stddef.h>

#include <memory>

#include <windows.h>

#include "engine/core/callback.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/strings/strings.h"
#include "game/comm/com_q.h"
#include "game/comm/commcommandlog.h"
#include "game/comm/commfiletransfer.h"
#include "game/comm/commhandler/commhandlervotecontroller.h"
#include "game/comm/commhandler/commplayer.h"
#include "game/comm/commpackets.h"
#include "game/comm/commpregameclientstate.h"
#include "game/comm/commpregamehoststate.h"
#include "game/comm/providers/icomm_matchmaking.h"
#include "game/comm/providers/icomm_provider.h"
#include "tchat.h"

class CommPlayerDroppedMessage;
class GameFileInfo;
class GameOptions;
class RGE_Communications_Synchronize;
class CommReceivedMessage;
class CommSpeedControl;
class SaveGameFileHeader;

// The times of the last 20 turns of a multiplayer game, a ring (class name
// not known; 0x54 bytes, the comm handler's +0xa6c). The constructor and
// clear are inline: the comm handler's constructor and reset expand them.
class CommTurnTimes {
public:
    CommTurnTimes() { clear(); }
    void clear()
    {
        for (int i = 0; i < 20; i++)
            m_times[i] = 0;
        m_next = 0;
    }
    // The longest of them, at most 200, in tens rounded (0x583570).
    unsigned int getLongestTimeCode();

    unsigned int m_times[20];           // +0x0
    unsigned int m_next;                // +0x50, the next to write
};

class WorldPlayerIndexPhantomType;
typedef TypedIndex<WorldPlayerIndexPhantomType, unsigned int, 9, 0xffffffff> WorldPlayerIndexIncludingGaia;

class CommHandler : public CommFileTransferCallback, public CommMatchmakingCallback, public CommProviderCallback {
public:
    // Its lists, its parts and its provider, which it starts; then the
    // handlers of the game's packets and its listener for the players that
    // leave a lobby, and the reset (0x57b980). The chat is the game's
    // (g_chat).
    CommHandler(HWND window, TChat *chat);
    // The reset, the provider's slot 5, then the parts go (0x57cb90). Not
    // virtual: the class has no virtual destructor.
    ~CommHandler();

    // The comm handler there is (0xaf1af4, set by the constructor and cleared
    // by the destructor).
    static CommHandler *get() { return s_instance; }

    // CommFileTransferCallback: whether it sends a file asked of it:
    // the list m_fileOffered called, the last listener's answer (0x584140).
    bool vfunc_1(const ref_ptr<CommSendFile> &file) override;

    // CommMatchmakingCallback (0x5843c0, 0x5843e0, 0x5843d0, 0x5843f0,
    // 0x584400; their code subtracts the base's offset, 4).
    GameOptions *vfunc_0() override;
    ref_ptr<GameFileInfo> *vfunc_1() override;
    String *vfunc_2() override;
    bool vfunc_3() override;
    bool vfunc_4() override;

    // CommProviderCallback (0x5854a0, 0x585440, 0x585280, 0x5853d0, 0x5853f0,
    // 0x585400, 0x585420; their code subtracts the base's offset, 8).
    // A player who connects to the host takes the slot findJoiningPlayer
    // gives (as a spectator in a restored game's spectator slot), with its
    // name from the provider, then the host's state is sent; without a slot
    // the lobby kicks it. Others let every connection in.
    bool onPeerConnected(const ref_ptr<CommP2PChannel> &channel) override;
    // A player of the game, not the host, a person and in the lobby.
    bool isPeerExpected(unsigned long long steamId) override;
    // "name(id)[comm:index]", or "[not in game!]" for no player.
    String describePeer(unsigned long long steamId) override;
    CommPlayer *findPeer(unsigned long long steamId) override;
    unsigned long long hostSteamId() override;
    CommPlayerIndexIncludingGaia localPlayerNumber() override;
    int humanityOf(unsigned int number) override;

    // Puts a handler of the packets of type T, number `id`, in the
    // provider's dictionary: it hands each one that arrives to the method
    // (0x579570 to 0x57acd0, an instance for every T).
    template <class T>
    void registerHandler(unsigned char id, const char *name,
                         void (CommHandler::*method)(const CommReceivedMessage &message, const T &packet), int flag);

    // The handlers of the game's packets (0x5844a0 to 0x585270). None is
    // reached before a packet arrives. A chat (0x5844a0): unless it is for
    // the lobby only and the lobby is over, shown when this computer's
    // player is among its recipients; a text that reads as a taunt's number
    // is told to the AI of every other recipient that has a player, while a
    // world with the computer players' shared AI is there.
    void onPacketChat(const CommReceivedMessage &message, const CommPacketChat &packet);                       // 0x5844a0
    // 0x5880f0 (the AI's chat actions): a chat text sent from a comm player
    // to the comm players (1 to 8) marked in `recipients`
    // (game/ai/taiactns.h): a text that reads as a taunt's number is
    // remembered as that taunt sent to each recipient's world player (the
    // AI's taunt facts); a single-player game shows it in the chat when this
    // computer's player is a recipient, a multiplayer one sends the packet
    // to every player. `unk` is not used.
    void sendChat(CommPlayerIndexIncludingGaia from, const struct AIChatRecipients &recipients, const char *text,
                  int unk);
    void onPacketChatGroup(const CommReceivedMessage &message, const CommPacketChatGroup &packet);             // 0x584650
    void onPacketChecksum(const CommReceivedMessage &message, const CommPacketChecksum &packet);               // 0x584690
    void onPacketDropPlayer(const CommReceivedMessage &message, const CommPacketDropPlayer &packet);           // 0x5846d0
    void onPacketIResign(const CommReceivedMessage &message, const CommPacketResign &packet);                  // 0x5847c0
    void onPacketLaunchGame(const CommReceivedMessage &message, const CommPacket &packet);                     // 0x584800
    void onPacketNotifySaving(const CommReceivedMessage &message, const CommPacketNotifySaving &packet);       // 0x584820
    void onPacketPause(const CommReceivedMessage &message, const CommPacket &packet);                          // 0x584930
    void onPacketPing(const CommReceivedMessage &message, const CommPacketPing &packet);                       // 0x584950
    void onPacketPlayerCommand(const CommReceivedMessage &message, const CommPacketPlayerCommand &packet);     // 0x5849a0
    void onPacketPong(const CommReceivedMessage &message, const CommPacketPong &packet);                       // 0x5849e0
    void onPacketPreGameClientState(const CommReceivedMessage &message,
                                    const CommPacketPreGameClientState &packet);                       // 0x584a40
    void onPacketPreGameHostState(const CommReceivedMessage &message, const CommPacketPreGameHostState &packet); // 0x584c70
    void onPacketPreGameKickLocalPlayer(const CommReceivedMessage &message,
                                        const CommPacketPreGameKickLocalPlayer &packet);               // 0x5850b0
    void onPacketPreGameNotify(const CommReceivedMessage &message, const CommPacketPreGameNotify &packet);     // 0x585120
    void onPacketResume(const CommReceivedMessage &message, const CommPacket &packet);                         // 0x585150
    void onPacketSpeedChange(const CommReceivedMessage &message, const CommPacketSpeedChange &packet);         // 0x585170
    void onPacketSyncCmdCount(const CommReceivedMessage &message, const CommPacketSyncCmdCount &packet);       // 0x5851a0
    void onPacketSyncTurn(const CommReceivedMessage &message, const CommPacketSyncTurn &packet);               // 0x585210
    void onPacketVote(const CommReceivedMessage &message, const CommPacketVote &packet);                       // 0x585270
    // A player left the lobby (0x584410, which the listener the constructor
    // connects calls): in state 5, the player of the Steam id dropped (on
    // the host, what follows its leaving and the host's state sent), and
    // the game told with the lobby's reason.
    void onLobbyPlayerDropped(Tcomm_PlayerDroppedMessage message);
    // 0x584250: this computer hosts the game set up: state 5, its own
    // player's connection the provider's (slot 13).
    void hostGame();
    // 0x5842f0: this computer joins the game of a host of a Steam id: state
    // 4, and the provider's connections to the host kept (slot 14) until
    // the host's state comes (onPacketPreGameHostState).
    void joinGame(unsigned long long hostSteamId);

    // Its work of a frame: the provider's, and in a game the time of the
    // frame (0x57d9f0). The names of this method and the next must start
    // with a capital, as the order of the decorated names shows.
    void ProcessFrame();
    // Whether this computer's player hosts the game set up: there are
    // options, and the host's number is this computer's player's (0x57d900).
    // The capital follows from where the code lies (among the methods that
    // start with one, in front of ProcessFrame).
    bool IsHost();
    // Posts the message WM_USER with two words to its window (0x57d990;
    // GameScreen's turn posts the command 0x17a8 when the game is watched).
    // The name is ours; it sorts between IsHost and ProcessFrame, as its
    // address lies.
    void PostWindowMessage(WPARAM wParam, LPARAM lParam);
    // 0x57d9d0: a game's end told to the provider's statistics.
    void reportGameEnd(const struct GameEndReport &report);
    // The game held by a player (0x57d950) or let go (0x57d970): the flag
    // +0xa64 set or cleared and the window told (0x17a2 or 0x17a3, with the
    // player's number). Names ours, sorting between IsHost and
    // PostWindowMessage as the code lies.
    void Pause(CommPlayerIndexIncludingGaia player);
    void PauseEnd(CommPlayerIndexIncludingGaia player);
    // This computer asks to hold the game (0x57db20) or to let it go
    // (0x57db70): in a single-player game it does so for its own player
    // (Pause, PauseEnd); in a multiplayer one it sends the packet PAUSE
    // (0x57) or RESUME (0x55) to everyone. Names ours, sorting between
    // RemoveAll and Reset as the code lies.
    void RequestPause();
    void RequestResume();
    // The provider's table of players, none without a provider (0x57d850).
    CommProviderPlayers *GetProviderPlayers();
    // The random seed of the game set up (0x57d860): outside a multiplayer
    // game (isMultiplayer) debug_rand is seeded from the time and draws a
    // new one into the host's state first. The world's new game takes it.
    int GetRandomSeed();
    // Back to no game: the chat's lines, the votes, the queue of commands,
    // a new pace and synchroniser, the players, both hosts' states, the
    // provider's and the lobbies' state (0x57dbc0).
    void Reset();
    // The value BaseGame::setup_comm hands the pace of the turns, and those
    // it hands the synchroniser (its +0x10 and +0xc; BaseGame's +0x9c)
    // (0x57dfe0, 0x57e040, 0x588a70). Their meaning is not settled.
    void logSpeedSet(int value);
    void FUN_0057e040(int value);
    void setSpeedAdjustEnabled(bool value);
    // 0x57e070: the game held, let go when it is (isHoldingGame); 1. The
    // requests that hold a game paused (pauserequest.cpp) call it. Name
    // ours, with a capital as the code lies among those.
    int TogglePause();
    // 0x57f070 ("doInGameCycle"): the game's turn of the network: the
    // milliseconds the world's turn takes, 0 for no turn yet, -1 for the
    // time that has passed (a game that is not a multiplayer one's, unless
    // the handler holds the game).
    unsigned int doInGameCycle();
    // What doInGameCycle calls in a multiplayer game: this computer's turn
    // done sent, SYNCTURN (0x5885f0), the network's state watched (0x57e5a0:
    // when the computer last had no connection, +0x1014; when a peer was last
    // found disconnected 45 s after the last check, +0x101c), the players'
    // messages (0x588540), whether the turn may end early (0x583d10) and the
    // turn's start (0x587b00).
    void sendSyncTurn(unsigned int turn);
    void checkConnection();
    // 0x57e550 (the world's load calls it after the chat groups' load):
    // with a chat (+0xa0), this computer's player's masks given back to the
    // chat (ChatGroups::applyToChat) when its number is valid.
    void applyChatGroups();
    void sendSyncCmdCount();
    // 0x583d10: whether every other player has told its commands of the
    // next turn (from turn 6 on; logged in category 15): each human peer with
    // a live connection must have a count for it, the same as the queue
    // holds; when one does not, a client also logs a missing SPEEDCHANGE.
    bool isNextTurnReady();
    // 0x57ebc0: each player with a connection lets go of its record of
    // the commands of a turn (logged in category 15). The name must sort
    // between addCommand and afterPlayerLeft, where the code lies.
    void advanceCleanTurnCmds(unsigned int turn);
    void resignPlayersAtTurn(unsigned int turn);
    // Not reconstructed yet (0x583760): the next command received for the
    // turn (its record), NULL when there is none left; while a recorded
    // game is replayed, from the command log.
    void *getNextCommand();
    // 0x588a40: the turn's random number told the synchroniser (its +0x28).
    void setTurnRandomNumber(int randomNumber);
    // 0x588840: whether the game's host state differs from the one the
    // handler keeps, and if so, the work that sends it (0x588790): the
    // options made valid, the state sent to every player (packet 0x5a, to
    // the Steam id 1), then kept as the one the players were told.
    void sendHostStateIfChanged();
    void sendHostState();
    // 0x588460: tells the other players this computer's chat masks (its
    // player's group and muted masks), unless it has no player.
    void sendChatGroups();
    // 0x588390: a chat text sent (sendChat) from this computer's player to
    // the chat's destinations (TChat's getDestination of the players 1 to
    // 8). The chat dialogs call it.
    void sendChatFromLocal(const char *text);
    // A multiplayer game's save asked by a player (the command 27) (0x584090;
    // the player's number is passed by value): while a recorded game is
    // replayed, or when the viewed player is out of the game (no save then,
    // but for a restore), only the random numbers' draw the save would make;
    // otherwise the save (0x587f90), or, for a restore, the vote
    // controller's (0x599110).
    void executeSaveCommand(bool restore, CommPlayerIndexIncludingGaia player);
    // Not reconstructed yet: sends a player's two chat masks (0x588090).
    void sendChatMasks(CommPlayerIndexIncludingGaia number, unsigned short groupMask, unsigned short mutedMask);
    // What follows a player's leaving the game set up: the player cleared,
    // its slot opened (but while a saved game is restored), and the host's
    // state applied (0x57ec30). The name must sort in front of
    // applyGameOptions, where the code lies.
    void afterPlayerLeft(CommPlayer *player);
    // The value of BaseGame's +0xa0, which nothing keeps (0x43a3d0, folded
    // with the game's other empty functions of one argument).
    void FUN_0043a3d0(bool value);
    // Sets the game up with its options (0x57ec60): the main menu's standard
    // game, the scenario and campaign screens, the saved games and the
    // lobby's call it. A multiplayer game's options make the host state with
    // this computer's player as the host, the saved game to restore and a new
    // seed, and become the first host state too. Otherwise the handler is in
    // state 2 (1 with a saved game to restore, 7 for a saved game whose
    // extension says so), and unless `keepPlayers`, this computer's player
    // gets the profile's name (the Steam user's when the profile has none or
    // is "default") and Steam id.
    void applyGameOptions(const ref_ptr<GameOptions> &options, const ref_ptr<GameFileInfo> &restoreFile,
                          bool keepPlayers);
    // The settings of the game for a saved game (0x57efb0).
    SaveGameFileHeader createSaveGameHeader();
    // 0x587a40: a multiplayer game's save asked of the players (the command
    // 27, for a restore when `restore`), at most once in ten seconds (the
    // game's message 0x9a otherwise), unless the viewed player is out of the
    // game; the game screen's save calls it in a multiplayer game.
    void requestSave(bool restore);
    // 0x587f90: the save with the other players told of it (packet
    // NOTIFY_SAVING, Begin then End, CommSavingNotice), and 0x588010: the
    // save, then the list +0x70 told.
    void saveNotifyingOthers();
    void saveToRestoreAndExit();
    // 0x587d40: the multiplayer game saved (under the options' save name,
    // a free one), a failure told in the chat. The name is ours.
    void saveMultiplayerGame();
    // 0x588030: a text sent from this computer's player to every player
    // (sendChat).
    void sayToAll(const char *text);
    // 0x588350: the others told a player drops at a turn (packet
    // DROPPLAYER, 0x4b).
    void sendDropPlayer(CommPlayer *player, unsigned int turn);
    // 0x5884c0, 0x5884f0: the others told this computer begins and ends a
    // save (packet NOTIFY_SAVING, 0x73).
    void sendSavingBegin();
    void sendSavingEnd();
    // 0x588a50: the text +0x1020 set, unless the new one is empty.
    void FUN_00588a50(const String &text);
    // 0x588a90: a multiplayer game's turns begun: the time kept (+0xa68),
    // the commands of the turn after next sent, then the players' messages
    // (0x588540).
    void restartTurns();
    // Reset, called (0x57f060: a jump to it): the game's restart and the
    // start of a saved game call this one. The name is ours.
    void resetForNewGame();
    // The game options (the second host state's, 0x583640).
    const ref_ptr<GameOptions> &getGameOptions();
    // The comm handler's state when a game starts (0x583fc0): 7 becomes 8;
    // otherwise the synchronisation log hears of it (0x76a4c0), states 1
    // and 2 become 3, and state 5 becomes 6, the time kept at +0xa68; the
    // host of a multiplayer game also readies the players and the lobby
    // (0x57d9b0), applies its state (0x588790) and sends packet 0x36.
    // Game::startGame calls it.
    void startGameState();
    // The host's players readied (CommPlayers' 0x598a70) and the provider's
    // matchmaking told (its slot 23) (0x57d9b0).
    void PrepareLaunch();
    // This computer's player among the eight, 0 to 7 (0x5836c0), and its
    // number, 1 to 8: the player of the host state's options with this
    // computer's Steam id in a multiplayer game (none when no player has
    // it), always 1 otherwise (0x5836e0).
    CommPlayerIndexExcludingGaia getLocalPlayerIndex();
    CommPlayerIndexIncludingGaia getLocalPlayerNumber();
    // The Steam id of this computer's user, the provider's (0x583750).
    unsigned long long getLocalSteamId();
    // The host's player among the eight, 0 to 7 (0x583650), its number, 1
    // to 8 (0x583670), and the host's Steam id, 0 without options
    // (0x583690).
    CommPlayerIndexExcludingGaia getHostPlayerIndex();
    CommPlayerIndexIncludingGaia getHostPlayerNumber();
    unsigned long long getHostSteamId();
    // Sends this computer's state to the host (0x57df50), or a notice to
    // every player (0x588520), as a reliable packet.
    void sendToHost(const CommPacketPreGameClientState &packet);
    void sendToAll(const CommPacketPreGameNotify &packet);
    // 0x57e300: a player's command (its record) given (RGE_Command::submit):
    // a spectator's are dropped but a chat ('g' 8) and command ' ' while the
    // handler's +0xd4 is 1 (unless the player is a computer's); a
    // single-player game queues it for two turns on; then the command goes to
    // every player (packet 0x3e) for that turn, with its count in the turn.
    // The name must sort in front of afterPlayerLeft, where the code lies.
    void addCommand(void *command, unsigned int size, int unk, WorldPlayerIndexIncludingGaia player, bool reliable);
    // 0x57d4c0: a command put in the queue for a turn, with its count in the
    // turn and the player who gave it (the queue's AddItem). The capital
    // follows from where the code lies.
    void AddToQueue(unsigned int turn, unsigned int count, const void *data, unsigned int size,
                    CommPlayerIndexIncludingGaia player, int unk);
    // 0x57d4f0: whether the other players have caught up (logged in
    // category 15): none in a single-player game; all while the game is
    // held; else none with a connection is behind the turn without having
    // resigned (state 2). The name is ours, with a capital as the code lies.
    bool AreOthersCaughtUp();
    // 0x57df70: the host of a multiplayer game sends the pace of the turns
    // (packet SPEEDCHANGE, 0x53) for two turns on, and keeps that turn
    // (+0xad8). The name is ours, with a capital as the code lies.
    void SendSpeedChange(unsigned int bufferFrames, unsigned int frameSizeMsec);
    // 0x57dff0: the statistics told a game starts (their slots 4, 8 and
    // 13; slot 8 only for a game that is not a restored one, neither while
    // a recorded game is replayed). The name is ours.
    void StartStats();
    // 0x57e650, 0x57e760: whether a state another computer sent differs
    // from ours in more than its players may change: our state with their
    // choices taken (readiness, files, civilization, place and team; the
    // whole state of a player whose lobby flag differs, and the options'
    // players and title for the host's) compared with theirs. A client's
    // state whose lobby flag differs does not (false). `this` is not read.
    // Names ours.
    bool adoptedClientStateDiffers(const CommPacketPreGameClientState &state,
                                   const CommPacketPreGameClientState &other);
    bool adoptedHostStateDiffers(const CommPacketPreGameHostState &state, const CommPacketPreGameHostState &other);
    // 0x57ea40: the host leaves: the next player after it (or else from the
    // first) who is a human becomes the host, and the computer players' AIs
    // are set up again (the world player's 0x743230). Name ours.
    void adoptNextHost(CommPlayer *host);
    // 0x57f570: in state 5, the slot a player who joins takes: the first
    // open one, or for a restored game the one held for its Steam id while
    // that player is not in the lobby; NULL for none. Name ours.
    CommPlayer *findJoiningPlayer(unsigned long long steamId);
    // 0x583c40: whether a human other than this computer's has a
    // connection that is not connected (its state is not 1). Name ours.
    bool hasPeerDisconnected();
    // Sends a packet of a type to every player (Steam id 2), reliably or not
    // (an instance for every type sent so: 0x5745e0 to 0x576000).
    template <class T>
    void sendToEveryone(const T &packet, bool reliable);
    // The game set up takes these options (0x5888b0). The host keeps a copy
    // of them as the state the players were last told, then sends what
    // changed (sendHostStateIfChanged).
    void setGameOptions(GameOptions *options);
    // One of the eight players by its index (0x583960), and what the game
    // setup screen shows of the player of a number: nothing for none,
    // "Gaia" for 0, else the player's own (0x5839a0).
    CommPlayer *getPlayer(CommPlayerIndexExcludingGaia index);
    // One of the eight players by its number, 1 to 8 (0x583980).
    CommPlayer *getPlayer(CommPlayerIndexIncludingGaia number);
    CommPlayerName getPlayerName(CommPlayerIndexIncludingGaia number);
    // Its state: 0 when there is no game (0x583c30).
    int getState();
    // A desync's handling (TRIBE_Command::executeGame): whether a player is
    // out of step at a turn (its synchronizer's 0x5ae6f0, through 0x57d930),
    // and 0x585630, the game saved for a restore (the save's temporary
    // name, a free one; the path kept, +0xfc0). The name is ours.
    int IsPlayerOutOfSync(CommPlayerIndexIncludingGaia player, int turn);
    void saveDesyncedGame();
    // Tells the others this player resigns from a multiplayer game, two
    // turns on (CommPacketResign, a message of kind 0x51, 0x588420).
    void sendResign();
    // Not reconstructed yet (network): sends the others this computer's
    // checksums of a checked turn (a message of kind 0x4d, 0x5882f0; the
    // synchronizer's 0x5af780): the world's time, the turn's random number
    // and the five checksums.
    void sendChecksums(unsigned int worldTime, int random, int worldChecksum, int playerChecksum,
                      int positionChecksum, int actionChecksum, int visibilityChecksum);
    // Whether the state is 4, 5 or 6 (0x583cd0), or 1, 2 or 3 (0x583f10).
    // TODO(decomp): the meaning of the states is not settled. The provider's
    // network work of a frame runs in 4 to 6 only; the program is held
    // paused while the computer sleeps in a game (program mode 1) in 1 to 3
    // only; 3, 6 and 8 are those in which Game::mainLoop saves the game on a
    // quit. Hence the names: a multiplayer game, a single-player one.
    bool isMultiplayer();
    // 0x5835e0: whether the game is under way: the state is 3, 6 or 8, and
    // in a multiplayer game (isMultiplayer) from the turn 6 on. Short of it, a
    // computer player's turn runs its information AI only.
    bool isGameUnderway();
    bool isSinglePlayer();
    // Whether it holds the game: its byte +0xa64 (0x583f00).
    bool isHoldingGame();
    // Takes a player out of the game set up: tells the player it is kicked,
    // has the lobby kick it, and what follows its leaving (0x583f50).
    void kickPlayer(CommPlayer *player, CommPlayerDroppedReason reason);
    // Before a multiplayer game starts (state 5) on the host: the players'
    // checks for a restored game, then the host's state applied (0x585870).
    // The name must sort behind the providers' events and in front of the
    // packet handlers' slots, where the code lies.
    void readyLaunch();
    // Sends a packet of a type to the player of a Steam id, reliably or not:
    // the packet written to memory through the reflection (a failure ends
    // the program), then the bytes handed to the provider. The Steam ids 1
    // and 2 stand for every player (a game's start and the host's state use
    // 1, the rest 2). An instance for every type sent (0x574600 to 0x576020;
    // CommPacketVote's is not among them).
    template <class T>
    void sendToPlayer(unsigned long long steamId, const T &packet, bool reliable);
    // The turn, logged to the synchronisation log with the caller's file
    // and line (0x588870).
    void setTurn(unsigned int turn, const char *file, int line);
    // The players' pings sent (0x5886d0); what state 5 does (0x57f4e0: the
    // file transfers' work, and on the host its state sent when it changed
    // and every player not heard from for 20 seconds kicked).
    void sendPings(bool force);
    void doLobbyCycle();

    // +0xc, asked whether to send a file asked of this computer (the file
    // transfer's slot 1).
    CallbackList<bool, const ref_ptr<CommSendFile> &> m_fileOffered;
    // TODO(decomp): the types of the lists at +0x20, +0x34, +0x5c and +0x84
    // are not settled (all lists share the layout and the destructor).
    CallbackList<void> m_gameLaunched;                                        // +0x20
    CallbackList<void> m_replayEnded;                                        // +0x34
    // +0x48, the players that drop out (the game listens).
    CallbackList<void, const CommPlayerDroppedMessage &> m_playerDropped;
    CallbackList<void> m_gameJoined;                                        // +0x5c
    CallbackList<void> m_notice;                                        // +0x70, the game listens
    CallbackList<void> m_lobbyStateChanged;                                        // +0x84
    int unk_0x98;                                                       // +0x98
    HWND m_window;                                                      // +0x9c
    TChat *m_chat;                                                      // +0xa0
    ChatGroups m_chatGroups;                                            // +0xa4
    IComm_Provider *m_provider;                                         // +0xc8
    std::unique_ptr<CommFileTransfer> m_fileTransfer;                   // +0xcc
    int m_state;                                                        // +0xd0
    // +0xd4, 1 after the reset: a spectator's own commands are dropped
    // (addCommand, 0x57e300; chat lines excepted). CommSpectatorCommandsAllowed
    // holds it at 0 while the AI runs and the gathered orders are sent.
    int m_dropSpectatorCommands;
    CommHandlerVoteController m_voteController;                         // +0xd8
    CommQueue m_commandQueue;                                         // +0xf0, of 2000 commands
    std::unique_ptr<CommSpeedControl> m_speed;                               // +0x9ec, the pace of the turns
    std::unique_ptr<RGE_Communications_Synchronize> m_synchronize;      // +0x9f0
    // +0x9f4; its +0x1 is set while a recorded game is replayed
    // (Game::update reads it as the comm handler's +0x9f5).
    TCommCommandLog m_commandLog;
    // +0xa64, 1 while the program may not be suspended (isHoldingGame)
    bool m_gameHeld;
    int m_lastTurnTime;                                                      // +0xa68
    CommTurnTimes m_turnTimes;                                          // +0xa6c
    unsigned int m_turn;                                                // +0xac0
    int m_commandCount;                                                      // +0xac4
    int m_turnCommandCount;                                                      // +0xac8
    int m_sentCommandCount;                                                      // +0xacc
    int m_commandCountSent;                                                      // +0xad0
    int m_turnStartTime;                                                      // +0xad4
    int m_speedChangeTurn;                                                      // +0xad8
    bool unk_0xadc;                                                     // +0xadc
    int unk_0xae0;                                                      // +0xae0, 1
    CommPreGameHostState m_hostState1;                                  // +0xae8
    // +0xd50, the host's state of the game set up: its options and seed
    CommPreGameHostState m_hostState2;
    ref_ptr<GameFileInfo> m_restoreFile;                                // +0xfb8, the saved game to restore
    // +0xfbc, a joining computer's connections until the host's state comes
    ref_ptr<CommClientConnect> m_clientConnect;
    FilePath m_desyncSavePath;                                                 // +0xfc0
    // +0xfd0, hears of the players that leave the provider's lobby
    Callback<void, Tcomm_PlayerDroppedMessage> m_lobbyPlayerDropped;
    unsigned int m_frameTime;                                           // +0x1008, of the last frame in a game
    int m_frames;                                                       // +0x100c, -1 at first
    int unk_0x1010;                                                     // +0x1010
    int m_lastOfflineTime;                                                     // +0x1014
    int m_lastNetworkCheckTime;                                                     // +0x1018
    int m_connectionStallTime;                                                     // +0x101c
    String unk_0x1020;                                                  // +0x1020
    int m_lastSaveTime;                                                     // +0x102c

    static CommHandler *s_instance;                                     // 0xaf1af4
};

// The comm handler's +0xd4 held at 0 for the object's life and set back
// after, however the scope ends: a computer player's AI update
// (WorldPlayer::update) and the sending of the gathered orders
// (command.cpp) are not dropped as a spectator's commands. Inline: the
// executable expands it, with an exception state for its destructor. The
// name is ours.
class CommSpectatorCommandsAllowed {
public:
    CommSpectatorCommandsAllowed() : m_saved(CommHandler::s_instance->m_dropSpectatorCommands) { CommHandler::s_instance->m_dropSpectatorCommands = 0; }
    ~CommSpectatorCommandsAllowed() { CommHandler::s_instance->m_dropSpectatorCommands = m_saved; }

private:
    int m_saved;
};

// Registers the network code's packets and their parts with the reflection
// (0x587980).
void registerCommPackets();

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(CommTurnTimes) == 0x54, "");
static_assert(offsetof(CommHandler, m_fileOffered) == 0xc, "");
static_assert(offsetof(CommHandler, m_playerDropped) == 0x48, "");
static_assert(offsetof(CommHandler, m_notice) == 0x70, "");
static_assert(offsetof(CommHandler, unk_0x98) == 0x98, "");
static_assert(offsetof(CommHandler, m_chatGroups) == 0xa4, "");
static_assert(offsetof(CommHandler, m_provider) == 0xc8, "");
static_assert(offsetof(CommHandler, m_state) == 0xd0, "");
static_assert(offsetof(CommHandler, m_voteController) == 0xd8, "");
static_assert(offsetof(CommHandler, m_commandQueue) == 0xf0, "");
static_assert(offsetof(CommHandler, m_speed) == 0x9ec, "");
static_assert(offsetof(CommHandler, m_commandLog) == 0x9f4, "");
static_assert(offsetof(CommHandler, m_gameHeld) == 0xa64, "");
static_assert(offsetof(CommHandler, m_turnTimes) == 0xa6c, "");
static_assert(offsetof(CommHandler, m_turn) == 0xac0, "");
static_assert(offsetof(CommHandler, unk_0xae0) == 0xae0, "");
static_assert(offsetof(CommHandler, m_hostState1) == 0xae8, "");
static_assert(offsetof(CommHandler, m_hostState2) == 0xd50, "");
static_assert(offsetof(CommHandler, m_restoreFile) == 0xfb8, "");
static_assert(offsetof(CommHandler, m_desyncSavePath) == 0xfc0, "");
static_assert(offsetof(CommHandler, m_lobbyPlayerDropped) == 0xfd0, "");
static_assert(offsetof(CommHandler, m_frameTime) == 0x1008, "");
static_assert(offsetof(CommHandler, unk_0x1020) == 0x1020, "");
static_assert(offsetof(CommHandler, m_lastSaveTime) == 0x102c, "");
static_assert(sizeof(CommHandler) == 0x1030, "");
#endif
