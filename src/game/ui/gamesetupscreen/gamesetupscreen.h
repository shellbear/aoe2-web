// gamesetupscreen.h: the screen a game is set up on (GameSetupScreen, by
// RTTI). Partly reconstructed: the class, its layout, its constructor and
// destructor, its two virtual overrides (slots 17 and 24), the small functions
// the handlers use and the Game tab's check-box toggles. The screen's big
// factory (0x64f0e0) and its refresh (0x65a640) are declared but not written
// yet (gamesetupscreen.cpp says which addresses it leaves out).
//
// Original path: game/ui/gamesetupscreen/gamesetupscreen.cpp is the path the
// file's check passes; that it has this header is assumed.

#pragma once

#include <stddef.h>

#include <list>
#include <memory>
#include <utility>
#include <vector>

#include <windows.h>

#include "engine/core/callback.h"
#include "engine/core/handleobject.h"
#include "engine/core/refcounted.h"
#include "engine/core/stringmap.h"
#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"
#include "engine/ui/formfield.h"
#include "engine/ui/screenpanel.h"
#include "game/ui/gamesetupscreen/gamesetupplayerlist.h"
#include "game/comm/commpregameclientstate.h"

class ChatMessage;
class CommandLine;
class CommHandler;
class CommMessage;
class CommPlayerDroppedMessage;
class CommSendFile;
class Difficulty;
class GameDataSet;
class GameOptions;
class GameFileInfo;
class GameSetupScreen;
class Result;
class Panel;
class PlayerNameDropDownData;
class PlayerNameDropDownDataAi;
class Sound;
class ModPackage;
class UniqueFile;

// The screen's panels are held by handles that own them (OwnedHandle,
// engine/core/handleobject.h).

// Not reconstructed yet.

// One player's line in the lobby's list (0x2d0 to 0x650: eight of them): nine
// panels and the player's index. The constructor and the destructor are the
// compiler's, 0x648440 and 0x649e60 (they are the array's element's).
class GameSetupPlayerSlot {
public:
    GameSetupPlayerSlot();           // 0x648440
    ~GameSetupPlayerSlot();          // 0x649e60

    OwnedHandle<Panel> m_hourglassPicture;      // +0x0
    OwnedHandle<Panel> m_nameDropDown;      // +0xc
    OwnedHandle<Panel> m_civilizationDropDown;     // +0x18
    OwnedHandle<Panel> m_pingText;     // +0x24
    OwnedHandle<Panel> m_colorButton;     // +0x30
    OwnedHandle<Panel> m_colorText;     // +0x3c
    OwnedHandle<Panel> m_teamButton;     // +0x48
    OwnedHandle<Panel> m_teamText;     // +0x54
    OwnedHandle<Panel> m_fileProgressBar;     // +0x60
    bool m_warnedOfConnection;       // +0x6c, the chat said the player's connection is poor
};

// The screen's member at +0x2b8 (0x18 bytes): a list of the lobby's rows and
// the screen that owns it. Its constructor is 0x473860, its destructor
// 0x648cd0; what the two numbers are is not settled.
class GameSetupRowEntry {
public:
    int m_width;                                        // +0x0
    Handle<Panel> m_title;                              // +0x4
    // +0x10, the panels of each row in this column (0x473cf0 adds one).
    std::vector<std::vector<Handle<Panel> > > m_rows;
};

class GameSetupRows {
public:
    GameSetupRows(GameSetupScreen *screen);             // 0x473860
    ~GameSetupRows();                                   // 0x648cd0

    // Adds a panel to a row of a column (0x473cf0), making the column and
    // the row first.
    void addPanel(int row, int column, Panel *panel);
    // Makes the columns up to `column` and, in that column, the rows up to
    // `row` (0x473fa0).
    void ensureCell(int row, int column);
    // Places every column's title and panels: the columns side by side from
    // x, each as wide as its width; the titles at y, the rows below them,
    // each the row height plus the gap lower (0x473da0). Written in
    // gamesetuprows.cpp, as are the three below.
    void layout(int x, int y);
    // Shows or hides a column's title and panels (0x474040).
    void setColumnVisible(int column, bool visible);
    // A column's title, as a text of the font 11, and its width (0x474150).
    void setColumnTitle(int column, const LocalizedString &title, int width);
    // Puts a panel alone in a row of a column (0x4742a0).
    void setPanel(int row, int column, Panel *panel);

    int m_rowGap;                                        // +0x0, 1
    int m_rowHeight;                                        // +0x4, 0x18
    GameSetupScreen *m_screen;                           // +0x8
    std::vector<GameSetupRowEntry> m_columns;             // +0xc
};

// The rectangles of two of the lobby's buttons, in the file's data (left,
// top, width, height; no initialiser: the executable reads them where the
// screen is made, 0x64f0e0). The lobby's name button (0x29819) and the reset
// button (0x2660); the title between them spans the gap. The name is ours.
struct GameSetupButtonRect {
    int x;
    int y;
    int width;
    int height;
};
extern GameSetupButtonRect g_setupLobbyNameButtonRect;     // 0xaae048
extern GameSetupButtonRect g_setupResetButtonRect;         // 0xaae058

// The screen a game is set up on: the Game tab, the lobby and the player
// list, at 0xbe0 bytes. Its virtual table is 0x9d0d10 and only three of its
// slots are its own: 0 (the deleting destructor), 17 and 24.
class GameSetupScreen : public ScreenPanel {
public:
    GameSetupScreen(CommHandler *comm);                                 // 0x647430
    // Deletes what the screen made and takes it off the screen stack
    // (0x648de0; 0x64a540 deleting).
    ~GameSetupScreen() override;
    // Applies the game's state to the screen every frame (slot 17, 0x656c60).
    int handle_update() override;
    // The window messages a control sends up (slot 24, 0x656ba0).
    int handle_user_command(WPARAM wParam, LPARAM lParam) override;

    // The game's options (0x655d70), through the comm handler.
    const ref_ptr<GameOptions> &getGameOptions();

    // Whether a humanity is 2 or 4, a human or a computer (0x656de0), or
    // 2, 3 or 6, a human, a human who left or a spectator (0x656fd0).
    //
    static bool isHumanOrComputer(int value);
    static bool isHumanOrSpectator(int value);
    // TODO(decomp): the five predicates of the game's state that the handlers
    // use (0x656f10, 0x656f40, 0x656f70, 0x656fa0, 0x657010); only their
    // code, not their names, is known.
    bool isNewMultiplayerGame();
    bool isHostOfNewMultiplayerGame();
    bool isMultiplayerClient();
    bool isMultiplayerHost();
    bool isSinglePlayerOrHost();

    // Forwards to the player list (0x656db0, 0x660290).
    bool hasReceivedFiles();
    bool hasFileTransferFailed();

    // Fades the music out and, for the host, stops the countdown; then
    // refreshes (0x655200).
    void cancelCountdown(int mode);
    // Whether the game may start as far as the players' connections go
    // (0x655450).
    bool areConnectionsReady();
    // Tells the lobby's chat of the other players' poor connections: once
    // a player's connection says it is poor, and every time a player's
    // latency is 400 milliseconds or more (0x6548f0).
    void reportPoorConnections();
    // Adds a line to the lobby's chat (+0x668), dropping the first of a
    // hundred; a highlighted line takes the colours of a slot that is not a
    // real person's. The chat follows the new line when it showed the last
    // one (0x654ba0).
    void addChatLine(const char *text, int highlighted);
    // The computer players' choices of a player-name list (0x654d10): every
    // one the game offers, and when the player is a computer player whose
    // script none of them names, a choice of its own for it.
    void addAiNames(std::vector<ref_ptr<PlayerNameDropDownData> > &names, const GameOptionsPlayer *player);
    // Leaves the screen with the outcome of the game's setup or start: no
    // mod, the state sent when it succeeded, the music faded out, the lists
    // deleted, the comm handler reset and the screen deleted; a failure is
    // then shown over the screen below (0x655290).
    void close(const Result &result);
    // Starts the game the screen set up (0x6571f0): a saved game to restore
    // is loaded; otherwise the level is launched, the computer players get
    // names, a group of random maps resolves to one of its maps, the empty
    // places of a single player game are closed, and the game starts. A
    // single player game of a custom scenario (mode 3) first plays its
    // sequence: the music stopped, the scenario's movie when there is one,
    // and its mission screen. A failure leaves the screen (close).
    void launchGame();
    // 0x655570: the game's options to start with: a copy of the screen's,
    // each player following another given that one's civilization, a new
    // identifier unless a saved game is restored, and in a multiplayer game
    // the content of every package of the data set that is at least
    // subscribed... (GetPackages(1)).
    ref_ptr<GameOptions> makeStartOptions();
    // Asks whether a person is to be taken out of the game, the player of a
    // number (1 to 8) whose name list chose another kind of player: yes takes
    // the person out and chooses the line of `previous` again (0x657040).
    void confirmRemovePlayer(CommPlayerIndexIncludingGaia number, const ref_ptr<PlayerNameDropDownData> &previous);
    // Whether the game may start: when the start conditions give a reason
    // it may not, a message says it and false is returned (0x6554c0).
    bool checkCanStart();
    // The reasons the game may not start yet, one line each, empty when it
    // may (0x656040): a multiplayer game's players not all ready, no
    // players, a map that does not take computer players, a spectator host
    // with both kinds of players, files not yet sent, a player of another
    // version or data file; a scenario mode without a valid scenario, or one
    // whose players do not fit.
    String getReasonsNotToStart();
    // Whether the files a game needs have not reached every player yet
    // (0x655940): it compares each player's transfers with the host's, but
    // returns false either way (the executable's one exit clears al).
    bool filesNotYetSent();
    // The files of the game and how far each one got: the host's rows
    // (every file there) or the client's list (0x655cf0).
    std::vector<FileTransferStatus> getFileStatuses();
    // The local player's name: the Steam user's when asked for and logged
    // on, else the current player profile's (0x655d80).
    String getLocalPlayerName(bool fromSteam);
    // The number of the players: all eight (g_scenarioPlayerIndexCount) in the state
    // isNewMultiplayerGame tests, else the options' (0x655f20).
    ScenarioPlayerIndexNoGaia getPlayerCount();
    // The scenario of the options' scenario server, null without one
    // (0x655f60).
    ref_ptr<RefCounted> getScenario();

    // The Game tab's and the lobby's controls, one handle each (the panels
    // 0x64f0e0 and 0x64a670 make). Their names are not recovered yet.
    OwnedHandle<Panel> m_rolloverText;               // +0x27c
    OwnedHandle<Panel> m_gameTitleText;               // +0x288
    OwnedHandle<Panel> m_gameTitleEdit;               // +0x294
    OwnedHandle<Panel> m_changeLobbyNameButton;               // +0x2a0
    OwnedHandle<Panel> m_resetButton;               // +0x2ac
    // The lobby's rows and the screen that owns them (0x18 bytes).
    GameSetupRows m_playerRows;                    // +0x2b8
    // The eight player slots (0x2d0 to 0x650).
    GameSetupPlayerSlot m_slots[8];             // +0x2d0

    OwnedHandle<Panel> m_chatEdit;
    OwnedHandle<Panel> m_chatLabel;
    OwnedHandle<Panel> m_chatText;
    int m_chatScrollBar;                              // +0x674
    OwnedHandle<Panel> m_scenarioFileText;
    OwnedHandle<Panel> unk_0x684;
    OwnedHandle<Panel> m_playerCountLabel;
    OwnedHandle<Panel> m_playerCountDropDown;
    OwnedHandle<Panel> unk_0x6a8;
    OwnedHandle<Panel> m_startGameButton;
    OwnedHandle<Panel> m_cancelButton;
    OwnedHandle<Panel> m_readyCheckBox;
    OwnedHandle<Panel> m_readyLabel;
    ref_ptr<ui::FormFieldDropDown> m_dataSetField;   // +0x6e4, the Game tab's data set field
    OwnedHandle<Panel> m_gameTypeLabel;
    OwnedHandle<Panel> m_gameTypeDropDown;
    OwnedHandle<Panel> m_selectScenarioButton;
    OwnedHandle<Panel> m_mapStyleLabel;
    OwnedHandle<Panel> m_mapStyleDropDown;
    OwnedHandle<Panel> m_locationLabel;
    OwnedHandle<Panel> m_locationDropDown;
    OwnedHandle<Panel> m_mapSizeLabel;
    OwnedHandle<Panel> m_mapSizeDropDown;
    OwnedHandle<Panel> m_difficultyLabel;
    OwnedHandle<Panel> m_difficultyDropDown;
    OwnedHandle<Panel> m_resourcesLabel;
    OwnedHandle<Panel> m_resourcesDropDown;
    OwnedHandle<Panel> m_startingAgeLabel;
    OwnedHandle<Panel> m_startingAgeDropDown;
    OwnedHandle<Panel> m_endingAgeLabel;
    OwnedHandle<Panel> m_endingAgeDropDown;
    OwnedHandle<Panel> m_populationLabel;
    OwnedHandle<Panel> m_populationDropDown;
    OwnedHandle<Panel> m_victoryLabel;
    OwnedHandle<Panel> m_victoryDropDown;
    OwnedHandle<Panel> m_victoryAmountLabel;
    OwnedHandle<Panel> m_victoryAmountDropDown;
    // +0x800 to +0x818: the Game tab's check boxes' form fields (0x64a670
    // makes them); +0x7fc and +0x804 are not seen in use yet.
    ref_ptr<RefCounted> unk_0x7fc;
    ref_ptr<RefCounted> m_teamTogetherField;
    ref_ptr<RefCounted> unk_0x804;
    ref_ptr<RefCounted> m_allTechsField;
    ref_ptr<RefCounted> m_allowCheatsField;
    ref_ptr<RefCounted> m_lockSpeedField;
    ref_ptr<RefCounted> m_lockTeamsField;
    ref_ptr<RefCounted> m_recordGameField;
    OwnedHandle<Panel> m_gameSpeedLabel;
    OwnedHandle<Panel> m_gameSpeedDropDown;
    OwnedHandle<Panel> m_revealMapLabel;
    OwnedHandle<Panel> m_revealMapDropDown;
    OwnedHandle<Panel> m_treatyLengthLabel;
    OwnedHandle<Panel> m_treatyLengthDropDown;
    OwnedHandle<Panel> m_inviteButton;
    OwnedHandle<Panel> m_techTreeButton;
    OwnedHandle<Panel> m_rankedStatusText;
    ref_ptr<Sound> m_music;                        // +0x888, the music
    std::vector<ref_ptr<RefCounted> > m_customMaps;            // +0x88c
    std::vector<ref_ptr<PlayerNameDropDownDataAi> > m_aiNames; // +0x898, the computer players the game offers
    int m_countdownStartTime;                                          // +0x8a4, the countdown's start
    int m_countdownSecondShown;                                          // +0x8a8, the second it showed
    int unk_0x8ac;                                          // +0x8ac
    int m_startingAgeVisible;                                          // +0x8b0, 1
    int m_endingAgeVisible;                                          // +0x8b4, 1
    int m_resourcesVisible;                                          // +0x8b8, 1
    int m_mapSizeVisible;                                          // +0x8bc, 1
    int m_victoryListNeedsRebuild;                                          // +0x8c0
    int m_victoryAmountListNeedsRebuild;                                          // +0x8c4
    // What this player's computer tells the host, and the copy of it last
    // sent to the host (0x65efb0 sends when the two differ).
    CommPacketPreGameClientState m_clientState;                 // +0x8c8
    CommPacketPreGameClientState m_sentClientState;                 // +0x908
    // The host's texts of the lobby by key, as the lobby last took them
    // (updateLobbyTexts). A hash table (StringMap, 0x20 bytes): the executable
    // expands its constructor here and its destructor at 0x649173.
    StringMap m_lobbyTexts;                                    // +0x948
    // Owned (std::unique_ptr): the destructor's body is empty
    // and the two go in reverse order, the file slots first (0x648de0);
    // the constructor moves a new one in (the move's self test and the
    // temporary's flag, 0x647430).
    std::unique_ptr<GameSetupPlayerList> m_playerList;      // +0x968 (clients)
    std::unique_ptr<GameSetupPlayerFileSlots> m_fileSlots;  // +0x96c (the host)
    // +0x970, the subscription to the game's mod this computer reports to
    // the host (copied into m_clientState's own, 0x65f730): the mod's
    // Workshop id and how far its download got (-1 until known). 0x10
    // bytes, the last 4 the padding of its 8-byte alignment.
    WorkshopSubscribeStatus m_modSubscribeStatus;
    // What the screen listens to: the comm handler's game and file lists and
    // the players that drop out, the chat, the provider, and the list of
    // players (the type of each is not settled).
    Callback<void> unk_0x980;                               // +0x980
    Callback<void> unk_0x9b8;                               // +0x9b8
    Callback<bool, const ref_ptr<CommSendFile> &> m_fileOffered;        // +0x9f0
    Callback<void, const CommPlayerDroppedMessage &> m_playerDropped;     // +0xa28
    Callback<void> unk_0xa60;                               // +0xa60
    Callback<void> unk_0xa98;                               // +0xa98
    Callback<void, const ChatMessage &> m_chatMessage;          // +0xad0
    Callback<void, unsigned long long> m_joinRequested;           // +0xb08, a request to join a lobby (the lobbies' +0x30)
    Callback<void> m_lobbyStateChanged;                               // +0xb40
    Callback<void, const FilePath &> unk_0xb78;             // +0xb78, the client list's files
    String m_conflictingFileName;                                       // +0xbb0
    bool m_hasFileConflict;                                         // +0xbbc
    unsigned long long m_modWorkshopId;                     // +0xbc0, the Workshop id of the game's mod, 0 for none
    String m_modTitle;                                       // +0xbc8
    bool m_isDownloadingMod;                                         // +0xbd4
    bool m_isModUseRequested;                                         // +0xbd5
    bool m_isStarting;                                         // +0xbd6
    CommHandler *m_comm;                                    // +0xbd8
    int unk_0xbdc;                                          // +0xbdc

    // Not reconstructed yet: the screen's factory (whole-screen and lobby
    // layout) and its refresh, other units' (0x64f0e0 and 0x65a640).
    void createGameTab();
    void createControls();
    void refreshControls();

    // The setting-change handlers, which the controls' functions (the
    // lambdas of the Game tab's and the lobby's lists) run. One address each;
    // gamesetupscreen.cpp says what each does. Which control each belongs to
    // is only partly known: the list a handler reads is named where the
    // binary shows it (the slot member it takes its value from), and
    // TODO(decomp) marks the rest. The Game tab's check boxes are the six
    // handlers that take a bool: the option becomes the box's state, except
    // the positions' randomization, which is kept inverted.
    void setCheatsEnabled(bool state);                          // the cheats (multiplayer only)
    // The game's data set and one of its mods chosen (0x658340).
    void setDataSet(GameDataSet *dataSet, ModPackage *mod);
    void setDifficulty(int value);                           // the difficulty
    void setEndingAge(int value);                           // the ending age, the starting age kept
    void setFullTechTreeEnabled(bool state);                          // the full tech tree
    void setGameType();                                    // the game type
    void setGameSpeed(int value);                           // the game speed
    void setSpeedLocked(bool state);                          // the speed's lock (multiplayer only)
    void setTeamsLocked(bool state);                          // the teams' lock
    void setMapLocation();                                    // the chosen kind of map applied
    void setMapSize(int value);                           // the map's size
    void setMapStyle(int value);                           // the kind of map
    // 0x656e20: whether files are being transferred. 0x65a560: which of the
    // Game tab's rows the game mode has (+0x8b0 to +0x8bc).
    bool isTransferringFiles();
    void updateRowVisibility();
    // 0x654f90: a player's line takes a line of its name's list.
    void setPlayerFromNameLine(ScenarioPlayerIndexNoGaia player, int line);
    void setPlayerCount(int value);                           // the number of players (0x6134b0)
    void setPlayerCivilization(ScenarioPlayerIndexNoGaia player, int previousLine = 0, int newLine = 0);   // a player's civilization
    void setPlayerColor(ScenarioPlayerIndexNoGaia player);                          // a player's place in the scenario
    void onPlayerNameChosen(ScenarioPlayerIndexNoGaia player, int previousLine = 0, int newLine = 0);   // a player's name list changed, from line unk1 to unk2
    void setPlayerTeam(ScenarioPlayerIndexNoGaia player, int buttonState = 0);            // a player's team
    void setPopulationLimit(int value);                           // the population limit
    // The I'm Ready! check box toggled on or off (0x659430).
    void setReady(bool start);
    void setRecordGameEnabled(bool state);                          // the recorded game
    void setResourceLevel(int value);                           // the resources' level
    void setStartingAge(int value);                           // the starting age, the ending age kept
    void setTeamTogether(bool state);                          // the positions' randomization, kept inverted
    void setTreatyLength(int value);                           // the treaty's length
    void setVictoryAmount(int value);                           // the victory's amount
    void setVictoryType(int value);                           // the victory's kind
    void setRevealMap(int value);                           // the game's visibility
    // Plays the lobby's music (0x6599c0).
    void playMusic();
    // Takes the scenario or campaign file the game is played on, and says
    // whether it is the one the options have already (0x659d30).
    bool loadScenarioFile(const UniqueFile &file);
    // Marks the local game's players (0x659cc0); rebuilds +0x88c (0x659ee0).
    void markLocalPlayers(int *inLocalGame, int count);
    void refreshCustomMaps();

    // The player list and the lobby's status: the list's rows filled
    // (0x65e700), the game's options saved for the next game (0x65edb0),
    // a command to the comm handler's host (0x65ee90), the chat's note of the
    // civilization pool (0x65eed0), the state of the game copied into the
    // one the host is sent (0x65efb0), a client's civilization (0x65f050),
    // the tab order and the focus (0x65f240), the countdown's text (0x65f340),
    // the screen of a scenario's setup pushed (0x65f590), the lobby's state
    // and its players' (0x65f730), the players' names (0x65fe40), and the
    // countdown's tick (0x6600d0).
    void refreshCivilizationLists();
    void saveGameOptions();
    void sendCountdownNotice(int command);
    void announceCivilizationPool();
    void sendClientState();
    void updateClientCivilization();
    void setupTabOrder();
    void showCountdown(int seconds);
    void showScenarioFileScreen();
    void updateLobbyFiles();
    void updateLobbyTexts();
    bool tickCountdown();

    // The refresh/apply hub (0x657af0).
    void onSettingsChanged();

    // What the screen's buttons do (the setup's lambdas forward to these).
    // The countdown to the game's start begins, when the game may start:
    // the chat goes to everyone, the lobby's music, the countdown's start
    // time (a lobby's countdown is shown from 0) (0x655180).
    bool startCountdown();
    // Leaves the screen, with no failure (Cancel, Escape; 0x657ce0).
    void leave();
    // Start Game in a single player game, or the host's: the countdown, or
    // the refresh when the game may not start (0x6596c0).
    void onStartClicked();
    // The lobby's own state changed: a ready player is no longer ready
    // (0x659910).
    void onLobbyStateChanged();
    // The tech tree (0x659750), the chat's line sent (0x657da0), the game's
    // title edited (0x6587e0) and the lobby's invitation (0x6587c0).
    void showTechTree();
    void sendChatLine();
    void editGameTitle();
    void inviteFriend();
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(GameSetupPlayerSlot) == 0x70, "");
static_assert(offsetof(GameSetupPlayerSlot, m_warnedOfConnection) == 0x6c, "");
static_assert(sizeof(GameSetupRowEntry) == 0x1c, "");
static_assert(sizeof(GameSetupRows) == 0x18, "");
static_assert(offsetof(GameSetupRows, m_columns) == 0xc, "");
static_assert(offsetof(GameSetupScreen, m_rolloverText) == 0x27c, "");
static_assert(offsetof(GameSetupScreen, m_slots) == 0x2d0, "");
static_assert(offsetof(GameSetupScreen, m_chatEdit) == 0x650, "");
static_assert(offsetof(GameSetupScreen, unk_0x7fc) == 0x7fc, "");
static_assert(offsetof(GameSetupScreen, m_music) == 0x888, "");
static_assert(offsetof(GameSetupScreen, m_clientState) == 0x8c8, "");
static_assert(offsetof(GameSetupScreen, m_sentClientState) == 0x908, "");
static_assert(offsetof(GameSetupScreen, m_lobbyTexts) == 0x948, "");
static_assert(offsetof(GameSetupScreen, m_playerList) == 0x968, "");
static_assert(offsetof(GameSetupScreen, m_fileSlots) == 0x96c, "");
static_assert(offsetof(GameSetupScreen, m_modSubscribeStatus) == 0x970, "");
static_assert(offsetof(GameSetupScreen, unk_0x980) == 0x980, "");
static_assert(offsetof(GameSetupScreen, m_conflictingFileName) == 0xbb0, "");
static_assert(offsetof(GameSetupScreen, m_modTitle) == 0xbc8, "");
static_assert(offsetof(GameSetupScreen, m_comm) == 0xbd8, "");
static_assert(sizeof(GameSetupScreen) == 0xbe0, "");
#endif

// The levels of difficulty, Easiest first: the game's table copied and
// reversed (0x655a50). The Game tab's difficulty list shows them so.
std::vector<ref_ptr<const Difficulty> > getDifficultiesEasiestFirst();

// Adds the category "GameSetupScreen", which has no options, to the command
// line (0x656dc0). The name is ours (game/ui/gamesetupscreen/gamesetupscreen.cpp
// says what it must sort between).
void installGameSetupScreenOptions(CommandLine *commandLine);
