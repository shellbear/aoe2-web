// game.h: the game of this edition (Game, by RTTI; it derives from BaseGame,
// game/basegame.h). Main creates the one game (InitGame), runs it (mainLoop)
// and destroys it (ShutdownGame). Partly reconstructed: game.cpp says what is
// written.
//
// Original path: not known; game/game.h is provisional.

#pragma once

#include <stddef.h>

#include <functional>

#include <windows.h>

#include "engine/core/callback.h"
#include "engine/result.h"
#include "engine/filesystem/filepath.h"
#include "engine/strings/strings.h"
#include "game/basegame.h"
#include "performancetracker.h"

class ChatMessage;
class CommandLine;
class CommPlayerDroppedMessage;
class HotKeyHandler;

// Adds the category of the game's options to the command line (0x6306a0).
void installGameOptions(CommandLine *commandLine);

// The formatting into a buffer (of 0x1000 characters whatever its size) of
// no argument and of two, which the executable keeps out of line here and
// other files call too (0x630580, 0x630650); the one of one argument is
// kept among the AI script reader's code (0x4d43b0, game/ai/aiexpert.cpp;
// TRIBE_Command::executeGame's desync calls it too).
struct FormatArgument;
unsigned int formatMessage(char *buffer, const char *format);
unsigned int formatMessage(char *buffer, const char *format, FormatArgument a0);
unsigned int formatMessage(char *buffer, const char *format, FormatArgument a0, FormatArgument a1);
// And of fifteen (0x6305a0, Game's statistics text).
unsigned int formatMessage(char *buffer, const char *format, FormatArgument a0, FormatArgument a1,
                           FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5,
                           FormatArgument a6, FormatArgument a7, FormatArgument a8, FormatArgument a9,
                           FormatArgument a10, FormatArgument a11, FormatArgument a12, FormatArgument a13,
                           FormatArgument a14);

// Creates the game from the program's description: a failure leaves no game
// (0x62d7c0). ShutdownGame deletes it (0x62d8f0).
Result InitGame(RGE_Prog_Info *info);
void ShutdownGame();

class GameFileInfo;
class ScenarioCreateOptions;
class SaveGameFileInfo;

class Game : public BaseGame {
public:
    // Creates the game and sets it up (GameSetupPreModManagerInit); `result`
    // says whether that worked.
    Game(Result &result, RGE_Prog_Info *info);                      // 0x62c4a0
    ~Game() override;                                               // 0x62c930; slot 0 (0x62ce30 deleting)

    void setProgramMode(int mode) override;                          // slot 2 (0x637450)
    void set_game_mode(int mode, int subMode) override;             // slot 3 (0x6375a0)
    char *getTypedStringWithValue(int type, int id, int id2, char *buffer, int size) override; // slot 10 (0x62f430)
    // 0x62f080: the text number of a civilization's name.
    int getCivilizationNameId(int civilization);
    void setViewedPlayer(WorldPlayerIndexIncludingGaia player) override;   // slot 11 (0x637270)
    int getMainView() override;                                        // slot 12 (0x630510)
    int getMapView() override;                                        // slot 13 (0x62f3e0)
    // The notifications of the game (numbers 1 to 0x9b) about a player
    // and up to three values: the sounds, the texts in the chat and the
    // statistics, the flares on the minimap and what the players are told.
    void notify(int notice, int player, int a, int b, int c) override; // slot 15 (0x631820)
    char *vfunc_17() override;                                      // slot 17 (0x62efd0)
    bool vfunc_19() override;                                       // slot 19 (0x639fd0)
    Result GameSetupPreModManagerInit() override;                   // slot 20 (0x62d4b0)
    Result GameSetupPostModManagerInit() override;                  // slot 21 (0x62ce60)
    void setup_cmd_options() override;                              // slot 22 (0x637630)
    int handle_activate(HWND window, UINT message, WPARAM wParam, LPARAM lParam) override; // slot 43 (0x630560)
    int action_user_command(WPARAM wParam, LPARAM lParam) override; // slot 50 (0x62ddf0)
    int action_close() override;                                    // slot 58 (0x62ddb0)
    void updateTimingsTitle() override;                                       // slot 60 (0x62e200)
    void show_window_title() override;                               // slot 61 (0x637890)
    void set_interface_messages() override;                                       // slot 64 (0x6375e0)
    bool update() override;                                         // slot 65 (0x63a040)
    virtual void showPlayerMessage(int id, WorldPlayerIndexIncludingGaia player); // slot 67 (0x62ea50)

    // Not virtual.

    // Makes the hotkeys of the profile in use anew (0x637720).
    void setup_hotkeys();
    // Plays a movie, then calls the function (a MovieProgramMode).
    void enterMovieMode(String movie, std::function<void()> done);      // 0x62eeb0
    // Keeps the four interface tables of the screen's size (set_interface_messages).
    void SetInterfaceTables(const void *table1, int count1, const void *table2, int count2); // 0x62d8c0
    // Deletes the world, the three flags per player cleared first.
    void deleteWorld();                                            // 0x62e9f0
    // Hands the window's messages out and asks for the frames until the
    // player quits; the quit message's number.
    int mainLoop();                                                      // 0x6359b0
    // Moves the player's files from the old directories to the new ones,
    // once (Engine::createContent).
    void relocateOldFiles();                                        // 0x635e50
    // 0x62f020: the name of a master object of the viewed player (by its
    // index in the player's table), null without one.
    const char *getUnitName(int master);
    // 0x62f390: the name of a technology of the world's tree, null without
    // a tree.
    const char *getTechName(int tech);
    // The scenario editor's new map, from a parent (the creation dialog).
    void showScenarioCreateDialog(class Panel *parent);                               // 0x630910
    // 0x639e80: a scenario of a file played as a test (the scenario
    // editor's menu's Test): the file kept (+0x8a0, which sends the game's
    // end back to the editor), the program mode 0, then the game started at
    // the profile's difficulty; a failure shows the main menu and a message.
    // Whether it started.
    int testScenario(const class FilePath &file);
    // 0x639b90: a game of a scenario's file started: its options made at a
    // difficulty (the game's +0x798's when `ownDifficulty`, else the current
    // profile's campaign difficulty), made valid and given to the comm
    // handler, then startGame.
    Result startScenarioGame(const FilePath &file, bool ownDifficulty);
    // Sets the int at +0x9c0.
    void FUN_006374e0(int value);                                   // 0x6374e0
    // 0x6374f0: each player drawn in a colour of its own (on), or in the
    // colours that say friend or foe (option 8 set to !on); each player's
    // display colour made again and, while the world shows it (+0x224),
    // the game screen's 0x6c63e0 and 0x6be490.
    void setUniquePlayerColors(int on);
    // What the game does when a player drops out, at a chat message, and
    // when the comm handler says so (the three callbacks' work).
    void onChatMessage(const ChatMessage &message);                  // 0x634270
    void onSavedForRestore();                                            // 0x6342f0
    void onPlayerDropped(const CommPlayerDroppedMessage &message);     // 0x634380
    // Once (+0x9f4), when the comm handler's state is 3, 6 or 8: the end of
    // the age's span and of the game's given to slot 6, and the world's
    // 0x699210 (0x639de0); GameScreen's turn calls it at a game's end, the
    // restart before the world goes.
    void timeGameEnd();
    // What the game does with a quit while a game is on (0x639360).
    void startGameOverSequence();
    const char *getWorldPlayerTitle();                              // 0x62efe0
    // The restart of a game, the in-game menu's restart (GameScreen's
    // 0x6c6470; 0x6350c0): the game ended and its world deleted, the comm
    // handler reset, then the saved game of +0x794 started again, or the
    // options' game started anew with the game's random seed kept; a
    // failure goes back to the main menu with a message.
    void restartGame();
    // 0x634550: a line typed, or the text typed so far, tried as a command
    // of the hooks or a cheat for a player; whether it was one (the game
    // screen then clears it, the chat dialog does not say it).
    int tryCommandOrCheat(WorldPlayerIndexIncludingGaia player, const char *text);
    // 0x62f3d0: the hotkeys of the profile in use (+0x780).
    HotKeyHandler *getHotKeyHandler();
    // Back to the menus after any game (0x62eac0); 0x6344e0 is what the
    // update does five seconds after something the comm handler started.
    void returnToMenus();
    // The scenario editor opened on a scenario's file (0x630a90: the "Empty
    // scenario filename." check, the file's content options read, then
    // 0x6306c0: its screen made and shown, the menus' panels deleted). The
    // pending file of a game that ended and the editor's Open call it.
    Result openScenarioEditor(const FilePath &file, int unk1, int unk2);
    Result createScenarioEditor(const FilePath &file, const ref_ptr<ScenarioCreateOptions> &options, int unk1, int unk2);
    void announceOutOfSync();
    // What closing the window does in a game (0x6378d0).
    void resignIfMultiplayer();
    // Starts the game the options describe, as the game setup screen's start
    // does (0x637920): the players checked ("No players trying to start
    // game", "Not enough players"), the world made and its new game, the
    // recorded game, then the game's screen.
    Result startGame();
    // Makes the world (0x62e5d0, `new World`) and the game's screen once
    // the world is ready (0x62e790).
    Result createWorld(bool unk);
    void showGameScreen();
    // The recorded game's file of a new game when the options ask for one
    // (+0x40c; 0x6387d0: "SP_REPLAY", "MP_REPLAY", "World has no players"):
    // the world saved into a new .aoe2record and read back from it, the
    // command log recording on it.
    Result startRecordedGame();
    // Restores a saved game the players agreed on ("Logged in player was not
    // part of original game!") (0x635520).
    Result restoreGame(const ref_ptr<GameFileInfo> &file);
    // 0x631060: a saved game's file started (the load screens, the
    // restart of a saved game, and command 0x17a8 for the recorded game's
    // file): the game's globals cleared, a game that is on ended and its
    // world deleted, then the file's game read into a new world and its
    // screen made; `record` records the game. Any failure deletes the
    // world again.
    Result loadGame(const ref_ptr<SaveGameFileInfo> &file, bool record);
    // 0x636ed0: the game saved into a saved game's file (the in-game
    // menu's save), while a game is on: "Can't save game, game is over"
    // otherwise.
    Result saveGame(const ref_ptr<SaveGameFileInfo> &file);
    // 0x6370c0: the scenario (the editor's) written into a file
    // (ScenarioFileType's save), under a status message, while a game is
    // on: "Game is over, can't save" otherwise.
    Result saveScenario(const FilePath &path);
    // Hands the frame rate the frame rate control measured to the
    // performance tracker.
    void updateFrameRate(double framesPerSecond);                   // 0x63a470

    HotKeyHandler *m_hotKeyHandler;                                 // +0x780, the hotkeys of the profile in use
    const void *m_actionMessages;                                          // +0x784, SetInterfaceTables's tables
    int m_actionMessageCount;                                                  // +0x788
    const void *m_selectMessages;                                          // +0x78c
    int m_selectMessageCount;                                                  // +0x790
    ref_ptr<SaveGameFileInfo> m_currentSavedGame;                            // +0x794, the saved game a restart starts again
    int m_testDifficulty;                                                  // +0x798
    bool unk_0x79c;                                                 // +0x79c
    char unk_0x79d[0xff];
    int m_showObjectIds = 0;                                              // +0x89c
    FilePath m_testScenarioFile;                                          // +0x8a0
    String unk_0x8b0;                                               // +0x8b0
    int unk_0x8bc;                                                  // +0x8bc
    char m_timingsText[0x100];                                          // +0x8c0, a text the game screen takes with the title
    int unk_0x9c0;                                                  // +0x9c0
    char unk_0x9c4[0x8];
    // +0x9cc: for each resource (0 to 6, slot 15's numbering) how many of
    // the warnings that it runs short are on, and +0x9d4 when one last came
    // or went (timeGetTime). Both cleared by the setup.
    unsigned char m_resourceWarningCounts[7];                                     // +0x9cc
    int m_resourceWarningTimes[7];                                               // +0x9d4
    int unk_0x9f0;                                                  // +0x9f0
    int m_gameEndTimed;                                                  // +0x9f4, cleared when a game starts
    Callback<void, const CommPlayerDroppedMessage &> m_playerDropped;  // +0x9f8, the comm handler's
    Callback<void, const ChatMessage &> m_chatMessage;              // +0xa30, the chat's
    Callback<void> m_commNotice;                                    // +0xa68, the comm handler's
    PerformanceTracker m_performanceTracker;                        // +0xaa0
};

// The game (0xaf2c58): InitGame sets it, and so does Game's constructor.
extern Game *g_game;
// The option NOTERRAINSOUND (0xaf2c5c): the game screen plays no
// terrain's sound.
extern int g_noTerrainSound;

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(Game, m_hotKeyHandler) == 0x780, "");
static_assert(offsetof(Game, m_currentSavedGame) == 0x794, "");
static_assert(offsetof(Game, unk_0x79c) == 0x79c, "");
static_assert(offsetof(Game, m_showObjectIds) == 0x89c, "");
static_assert(offsetof(Game, m_testScenarioFile) == 0x8a0, "");
static_assert(offsetof(Game, unk_0x8b0) == 0x8b0, "");
static_assert(offsetof(Game, unk_0x8bc) == 0x8bc, "");
static_assert(offsetof(Game, m_timingsText) == 0x8c0, "");
static_assert(offsetof(Game, unk_0x9c0) == 0x9c0, "");
static_assert(offsetof(Game, m_resourceWarningCounts) == 0x9cc, "");
static_assert(offsetof(Game, m_resourceWarningTimes) == 0x9d4, "");
static_assert(offsetof(Game, m_playerDropped) == 0x9f8, "");
static_assert(offsetof(Game, m_chatMessage) == 0xa30, "");
static_assert(offsetof(Game, m_commNotice) == 0xa68, "");
static_assert(offsetof(Game, m_performanceTracker) == 0xaa0, "");
static_assert(sizeof(Game) == 0xb90, "");
#endif
