// basegame.h: the game (BaseGame, by RTTI; the old RGE_Base_Game), the
// program's description that it is created with, and the game's random
// numbers. One game exists for the life of the program: Game (game/game.h)
// derives from it, and Main creates it (game/game.cpp's InitGame) and runs
// it.
//
// Original path: game/basegame.cpp is the game's file; that the class is
// declared in this header is assumed. RGE_Prog_Info is the name the
// Definitive Edition's exported symbols give the description. The names of
// the virtual functions are those the game's log gives (GameSetupPreModManagerInit,
// GameSetupPostModManagerInit) or describe what they do, in the style of the
// old RGE code (snake_case); the window messages each handler takes are those
// wnd_proc hands it. Slots whose meaning is not settled keep vfunc_<slot>.
// Partly reconstructed: basegame.cpp says which functions are written.

#pragma once

#include <stddef.h>

#include <memory>
#include <vector>

#include <windows.h>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "ihookkeyandcommands.h"

class BaseWorld;
class CommandLine;
class CommHandler;
class WorldPlayerIndexPhantomType;
typedef TypedIndex<WorldPlayerIndexPhantomType, unsigned int, 9, 0xffffffff> WorldPlayerIndexIncludingGaia;
class GameOptions;
class Palette;
class PaletteResource;
class RGE_Static_Object;
class TDebuggingLog;
class TDrawArea;
class TDrawSystem;
class TShape;
class PauseRequest;
class TChat;
struct SyncChecksums;

// Adds the game's command-line category (0x541580, game/basegame.cpp).
void installBaseGameOptions(CommandLine *commandLine);

// The game's random numbers, the C runtime's rand and srand with the caller's
// file and line, which the sync log (SyncLogger) records with each use; the
// log refuses them while it holds them unsafe for a game in sync.
int debug_rand(const char *file, int line);                       // 0x5404f0
void debug_srand(const char *file, int line, unsigned int seed);  // 0x540680

// The program's description, filled in by Main (main.cpp) and passed to the
// game when it is created. Members nothing reads yet keep their names open.
struct RGE_Prog_Info {
    char name[101];                 // +0x0 "Age of Empires II: HD Edition", also the window class and the mutex
    char unk_0x65[50];
    char title[121];                // +0x97 a copy of the name, the window's title
    char unk_0x110[264];
    HINSTANCE instance;             // +0x218
    HINSTANCE previousInstance;     // +0x21c
    int show;                       // +0x220 how WinMain was asked to show the window
    char icon[41];                  // +0x224 the resource name of the window's icon, "AppIcon"
    char menu[41];                  // +0x24d the resource name of a menu, none
    char paletteFile[261];          // +0x276 "interface\palette.pal"
    bool unk_0x37b;                 // +0x37b
    DWORD unk_0x37c;                // +0x37c 0x1f0003
    short unk_0x380;                // +0x380 101
    int unk_0x384;                  // +0x384 1
    bool skipIntro;                 // +0x388 the option SKIPINTRO
    bool unk_0x389;                 // +0x389 true
    bool unk_0x38a;                 // +0x38a true
    bool useSystemMemory;           // +0x38b the option SYSTEMMEMORY: the draw system's surfaces in system memory
    int unk_0x38c;                  // +0x38c 1
    short unk_0x390;                // +0x390 0x101
    int scrollEdgeMargin;                  // +0x394 11
    double maxScrollStep;               // +0x398 10.0
    char unk_0x3a0[8];
    double objectMoveStep;               // +0x3a8 0.05
    int screenWidth;                // +0x3b0 1366
    int screenHeight;               // +0x3b4 768
    GUID gameGuid;                  // +0x3b8 {B3F2E132-FE6A-11D2-8DEE-00A0C90832B4}
    bool dpiScaling;                // +0x3c8 the option DPISCALING: the process is not made DPI aware
};

// A key pressed, as the program mode is told of it: the virtual key, the
// repeat count and the modifier keys held (the name is ours).
struct KeyPress {
    int key;                        // +0x0
    int repeat;                     // +0x4
    bool control;                   // +0x8
    bool alt;                       // +0x9
    bool shift;                     // +0xa
};

// What the program is doing: the program mode (ProgramMode, by RTTI), a shared
// object the game holds and asks first about each message and each frame.
// The game's own modes derive from it; this one does nothing. Its functions
// are inline: the compiler emitted its destructors and slot 9 here, and folded
// the others with code of the same bytes elsewhere.
class ProgramMode : public RefCounted {
public:
    ProgramMode(int mode) : m_mode(mode) {}
    virtual ~ProgramMode() {}                                       // slot 1 (0x53eac0 deleting)
    // When the mode starts and ends.
    virtual void enter() {}                                         // slot 2 (0x44a090, folded)
    virtual void exit() {}                                          // slot 3 (0x44a090, folded)
    // Each frame; false once the mode is over.
    virtual bool update() { return true; }                          // slot 4 (0x49b080, folded)
    // A message of the game's own (WM_USER); true when the mode took it.
    virtual bool handle_user_command(WPARAM wParam, LPARAM lParam) { return false; }   // slot 5 (0x4a4cc0)
    // A key pressed (the key, its repeat count and the modifier keys).
    virtual bool handle_key(const KeyPress *key) { return false; }  // slot 6 (0x453b60)
    // A click of the mouse.
    virtual bool handle_mouse() { return false; }                   // slot 7 (0x428c50)
    // The window to paint.
    virtual bool handle_paint(HWND window) { return false; }        // slot 8 (0x453b60)
    // Any message, before the game's own handling.
    virtual bool handle_message(HWND window, UINT message, WPARAM wParam, LPARAM lParam) { return false; } // slot 9 (0x541660)

    int m_mode;                                                     // +0x8
};

// Two lists of numbers, each without repeats (class name not known; its
// constructor 0x53dfa0 and destructor 0x53e920 lie in basegame.cpp).
class ObjectIdLists {
public:
    ObjectIdLists();                // 0x53dfa0
    ~ObjectIdLists();               // 0x53e920

    // Empties both lists.
    void clear();                   // 0x540460
    // 0x53fc70, 0x53fcd0: an id (above 0) put in the first or the second
    // list, unless it is there.
    void addFirst(int id);
    void addSecond(int id);
    // 0x542d00 (a gatherer dropping off resource 0x11 reaches it): a unit of class 0x15 of the viewed player's put
    // in the second list (0x53fcd0), +0x18 set from its player's
    // civilization (+0x8) while 0.
    void addFishingShip(RGE_Static_Object *unit);
    // 0x542c90 (RGE_Combat_Object's attack order calls it): with a condition of the game (0x74f390), an attacker and
    // a target of class 0x16 both put in the first list (0x53fc70), +0x18
    // set from the attacker's player's civilization while 0.
    void addWarshipFight(RGE_Static_Object *attacker, RGE_Static_Object *target);

    std::vector<int> m_first;       // +0x0, 0x53fc70 adds to it
    std::vector<int> m_second;      // +0xc, 0x53fcd0 adds to it
    int m_count;                    // +0x18
};

// One of the game's timers: the time it added up, the last and the largest
// time it was given (0x53fd30) and what the game set on each (setup_timings).
struct BaseGameTiming {
    unsigned int total;             // +0x0
    int last_second;                    // +0x4
    int second_start;                    // +0x8
    int is_summed;                    // +0xc
    int is_derived;                   // +0x10
    unsigned int last;              // +0x14
    unsigned int largest;           // +0x18
    int last_second_largest;                   // +0x1c
};

// An element of the vector at +0x5c8 (12 bytes): a start, an end and the time
// between them (slots 5 to 7).
struct BaseGameSpan {
    unsigned int start;             // +0x0
    unsigned int end;               // +0x4
    unsigned int length;            // +0x8
};

class BaseGame;
// The game, set by BaseGame's constructor and cleared by its destructor
// (0xaeef98); its window procedure hands every message to it.
extern BaseGame *g_baseGame;

class BaseGame {
public:
    // Describes the program to the game. The game is not set up yet: Game's
    // constructor does that.
    BaseGame(RGE_Prog_Info *info);                                  // 0x53d840
    virtual ~BaseGame();                                            // 0x53e490; slot 0 (0x53ea90 deleting)
    // The window's messages, handed on from WndProc (0x541830). A __stdcall
    // member: the game goes on the stack.
    virtual LRESULT CALLBACK wnd_proc(HWND window, UINT message, WPARAM wParam, LPARAM lParam); // slot 1 (0x542f40)
    // Starts a program mode of this number.
    virtual void setProgramMode(int mode) = 0;                        // slot 2
    virtual void set_game_mode(int mode, int subMode);               // slot 3 (0x541b50)
    virtual int vfunc_4() { return 5; }                             // slot 4 (0x43eb50, folded)
    // The spans at +0x5c8: their starts, ends, and what slot 7 compares.
    virtual void startSpan(unsigned int index, unsigned int start);   // slot 5 (0x53f730)
    virtual void endSpan(unsigned int index, unsigned int end);     // slot 6 (0x53f6e0)
    virtual void clipSpansToFirst(int index);                                // slot 7 (0x53fb90)
    // Texts of the string table by number.
    virtual char *getTypedString(int type, int id, char *buffer, int size);            // slot 8 (0x540e10)
    virtual const char *getStringTextByKey(const char *key);                               // slot 9 (0x540e30)
    virtual char *getTypedStringWithValue(int type, int id, int id2, char *buffer, int size);  // slot 10 (0x540d20)
    // The viewed player: the world's +0x174 set to the index given.
    virtual void setViewedPlayer(WorldPlayerIndexIncludingGaia player);    // slot 11 (0x541950)
    virtual int getMainView() { return 0; }                            // slot 12 (0x439d50, folded)
    virtual int getMapView() { return 0; }                            // slot 13 (0x439d50, folded)
    virtual void stopSounds();                                        // slot 14 (0x542d50)
    virtual void notify(int unk1, int unk2, int unk3, int unk4, int unk5) {}  // slot 15 (0x541650)
    virtual void vfunc_16(int unk1, int unk2) {}                    // slot 16 (0x43c7b0, folded)
    virtual char *vfunc_17();                                       // slot 17 (0x5408b0)
    virtual bool vfunc_18() { return false; }                       // slot 18 (0x428c50, folded)
    virtual bool vfunc_19() { return true; }                        // slot 19 (0x49b080, folded)
    // What the game sets up before the mods are known (Game's constructor),
    // and what it sets up once they are.
    virtual Result GameSetupPreModManagerInit();                    // slot 20 (0x53ecd0)
    virtual Result GameSetupPostModManagerInit();                   // slot 21 (0x53eb60)
    // The parts of the setup.
    virtual void setup_cmd_options();                               // slot 22 (0x541ff0)
    virtual Result setup_window_class();                                   // slot 23 (0x542ab0)
    virtual Result setup_main_window();                             // slot 24 (0x542590)
    virtual Result setup_graphics_system();                         // slot 25 (0x5422f0)
    virtual void setup_base_palette();                                   // slot 26 (0x541c20)
    virtual void setup_debugging_log();                             // slot 27 (0x542220)
    virtual void setup_chat();                                      // slot 28 (0x541f50)
    // Shuts Steam down; the destructor calls it.
    virtual int shutdown_steam();                                   // slot 29 (0x542d70)
    virtual Result setup_comm();                                    // slot 30 (0x542070)
    virtual void setup_sound_system();                              // slot 31 (0x5429b0)
    virtual void setup_shapes();                                    // slot 32 (0x542940)
    virtual void setup_blank_screen();                              // slot 33 (0x541ec0)
    virtual void setup_timings();                                   // slot 34 (0x542a60)
    virtual int vfunc_35(int unk) { return 1; }                     // slot 35 (0x4da6c0, folded)
    // The handlers of the window's messages, as wnd_proc calls them.
    virtual int handle_mouse_move(HWND window, UINT message, WPARAM wParam, LPARAM lParam);    // slot 36 (0x541110)
    virtual int handleMouseWheel(HWND window, UINT message, WPARAM wParam, LPARAM lParam);   // slot 37 (0x540e70)
    virtual int handle_key_down(HWND window, UINT message, WPARAM wParam, LPARAM lParam);      // slot 38 (0x541030)
    virtual int handleUserCommand(HWND window, WPARAM wParam, LPARAM lParam);                // slot 39 (0x540e80)
    virtual int handle_command(HWND window, UINT message, WPARAM wParam, LPARAM lParam);       // slot 40 (0x540f90)
    virtual int handle_music_done(HWND window, UINT message, WPARAM wParam, LPARAM lParam);    // slot 41 (0x541120)
    virtual int handle_paint(HWND window, UINT message, WPARAM wParam, LPARAM lParam);         // slot 42 (0x541140)
    virtual int handle_activate(HWND window, UINT message, WPARAM wParam, LPARAM lParam);      // slot 43 (0x540f10)
    virtual int handle_init_menu(HWND window, UINT message, WPARAM wParam, LPARAM lParam);     // slot 44 (0x541010)
    virtual int handle_exit_menu(HWND window, UINT message, WPARAM wParam, LPARAM lParam);     // slot 45 (0x540ff0)
    virtual int handle_size(HWND window, UINT message, WPARAM wParam, LPARAM lParam);          // slot 46 (0x5411a0)
    virtual int handle_close(HWND window, UINT message, WPARAM wParam, LPARAM lParam);         // slot 47 (0x540f70)
    virtual int handle_destroy(HWND window, UINT message, WPARAM wParam, LPARAM lParam);       // slot 48 (0x540fb0)
    // What the handlers hand on to.
    virtual int vfunc_49() { return 1; }                            // slot 49 (0x43eb40, folded)
    virtual int action_user_command(WPARAM wParam, LPARAM lParam) { return 1; } // slot 50 (0x53fc60)
    virtual int action_command(WPARAM wParam, LPARAM lParam) { return 1; }      // slot 51 (0x53fc60)
    virtual int action_music_done() { return 1; }                   // slot 52 (0x43eb40, folded)
    virtual int action_activate() { return 1; }                     // slot 53 (0x43eb40, folded)
    virtual int action_deactivate() { return 1; }                   // slot 54 (0x43eb40, folded)
    virtual int action_init_menu() { return 1; }                    // slot 55 (0x43eb40, folded)
    virtual int action_exit_menu() { return 1; }                    // slot 56 (0x43eb40, folded)
    virtual int action_size() { return 1; }                         // slot 57 (0x43eb40, folded)
    virtual int action_close() { return 1; }                        // slot 58 (0x43eb40, folded)
    virtual void updateTimingsPerSecond();                                        // slot 59 (0x53fee0)
    virtual void updateTimingsTitle();                                        // slot 60 (0x53fd60)
    // Shows the title kept at +0xd6 on the window.
    virtual void show_window_title();                                // slot 61 (0x542c70)
    virtual void vfunc_62() {}                                      // slot 62 (0x44a090, folded)
    virtual void setup_map_save_area();                             // slot 63 (0x5428a0)
    virtual void set_interface_messages() {}                                      // slot 64 (0x44a090, folded)
    // The work of a frame, which the main loop asks for when it is time
    // (Game::run), and the window's repaint.
    virtual bool update();                                          // slot 65 (0x542d80)
    virtual void repaint();                                         // slot 66 (0x541680)

    // Not virtual.

    // Adds a hook to those that see the window's messages first, and takes
    // one out: IHookKeyAndCommands's constructor and destructor call them.
    // The names are ours: they lie first among the methods (0x53eb30) and
    // between GameSetupPreModManagerInit and the handlers of the spans
    // (0x53f5e0).
    void AddHookKeyAndCommands(IHookKeyAndCommands *hook);          // 0x53eb30
    void OnHookKeyAndCommandsDestroyed(IHookKeyAndCommands *hook);  // 0x53f5e0
    // Adds a time to timer `index`: its total, its last and its largest.
    void addTiming(int index, unsigned int time);                // 0x53fd30
    // The pointer's place in the window's drawing (GetCursorPos, made the
    // window's and the draw system's; a place past 60000 wraps to below 0).
    // 0x5404e0: WM_CLOSE sent to the program's window (the game screen's quit
    // question answered yes).
    void closeProgramWindow();
    void getCursorInWindow(POINT *point);                                // 0x540960
    // The pointer's place in the screen (a place past 60000 wraps to below 0).
    void getCursorInScreen(POINT *point);                           // 0x5409b0
    // The time timer `index` added up.
    unsigned int getTimingTotal(int index);                           // 0x540c00
    // The second word of timer `index` (+0x4; the tribe's inventory panel
    // divides timer 1's by the updates counted at +0x1dc).
    unsigned int getTimingLastSecond(int index);                           // 0x540c60
    // The last time timer `index` was given (0x540c40), and set
    // (0x541b70); the fifth count (+0x1e8, 0x540c80); one added to the
    // second (+0x1dc, 0x541570). GameScreen's turn (0x6c1cf0) uses them.
    unsigned int getTimingLast(int index);                           // 0x540c40
    void setTimingLast(int index, unsigned int time);                // 0x541b70
    unsigned int getLastSecondUpdateCount();                                    // 0x540c80
    void countUpdate();                                            // 0x541570
    // 0x5415a0 (TRIBE_Action_Convert's roll adds 8 when it is 1): whether a
    // master's number is one of a list, longer for the world's data set 1.
    char isConversionResistant(short masterId);
    // The second count (+0x1dc), which the tribe's inventory panel divides
    // timer 1's second word by.
    unsigned int getUpdateCount();                                    // 0x540e60
    // Adds one to the third count (+0x1e0; the main view's draw).
    void countViewDraw();                                            // 0x541560

    // The program is the only copy running; a failure otherwise, after
    // bringing the other copy's window forward (or, with the option LOBBY,
    // closing it).
    Result check_multi_copies();                                    // 0x540270
    // Whether the window can be painted: the program is ready and the
    // window not minimised; otherwise it is marked painted.
    int canPaint();                                             // 0x540420
    // Fills the window's client area with black.
    void fillWindowBlack();                                            // 0x540480
    // The game's shape of a number (+0x70; the selection's digits are the
    // first), NULL before there are any.
    TShape *get_shape(int index);                                   // 0x540d00
    // The text of a string by number ("" for -2), and copied into a buffer.
    const char *getStringText(int id);                               // 0x540d50
    // Toggles the window between maximised and restored (-1), restores it
    // (0) or maximises it (others), and records which in option 1 of the
    // registry.
    void setMaximized(int mode);                                    // 0x542e70
    // Set m_developerMode (+0xc0), and the byte at +0x724 (0x541970).
    void setDeveloperMode(bool value);                                  // 0x541940
    void setPathSearchLevel(char value);                                  // 0x541970
    // The byte at +0x724 (0x541670): the game's start takes the interval
    // 0xaad420 from it (5000 for 1, 7500 for 2, else 2500).
    char getPathSearchLevel();
    // 0x540c20: a world player's countdown (+0x5e4, by its index) into
    // `countdown` (the clock's panel and up-get-victory-data read it).
    void getCountdown(WorldPlayerIndexIncludingGaia player, int *countdown);
    // 0x5416c0: a world player's countdown (+0x5e4) back to -1 (World's
    // load calls it for each place).
    void resetCountdown(WorldPlayerIndexIncludingGaia player);
    // 0x541b20: a world player's countdown (+0x5e4) set to `countdown`
    // when that is sooner or none is set (below 0); a wonder's loaded at
    // work (TRIBE_Action_Wonder, tact_wndr.cpp).
    void setCountdown(WorldPlayerIndexIncludingGaia player, int countdown);
    // Every entry of +0x5e4 back to -1 (0x5416e0), before a world is made.
    void resetCountdowns();
    // The comm handler's game options while it has a game (its state not
    // 0), else none (0x5414e0).
    ref_ptr<GameOptions> getGameOptionsIfAny();
    // BaseGame's counts and timings cleared once a world is made (0x541700).
    void resetTimings();
    // The world's fog of war on or off (0x541b90), and its other map flag
    // (0x541bc0), when there is a world.
    void setFogOfWar(bool on);
    void setMapVisible(bool value);
    // Ends the program mode and starts another; the game keeps a reference.
    void setProgramMode(ProgramMode *mode);                         // 0x541a10
    char *get_string(int id, char *buffer, int size);             // 0x540db0
    // 0x540de0: the text of a key of the string tables (slot 9) copied into
    // a buffer, which is left empty when there is none.
    char *getKeyText(const char *key, char *buffer, int size);
    // 0x53f630: whether one of the hooks takes a command typed in the chat.
    bool askHooksAboutCommand(const String &command);
    // 0x540810: a panel the caller keeps a pointer to deleted (its slot
    // 0) and the pointer cleared; nothing for none.
    void deletePanel(class Panel **panel);
    // The game options.
    ref_ptr<GameOptions> getGameOptions();                            // 0x5408c0
    // 0x5409f0: the checksums of the world player a comm player (by its
    // number, 1 to 8) plays, zeros for none (the synchroniser's 0x5af5e0).
    SyncChecksums getCommPlayerChecksums(CommPlayerIndexIncludingGaia player);
    // Whether the developer mode is on (+0xc0; the synchroniser's log
    // calls it so), which allows cheats besides the game options' own flag
    // (0x5408a0).
    int isDeveloperMode();                                          // 0x5408a0
    // A span of the spans at +0x5c8, or null past their end.
    BaseGameSpan *getSpan(unsigned int index);                      // 0x53f450
    // The span of the spans at +0x5c8 an age is timed in (0 and 2 the Dark
    // Age's, 1; 3, 4: 2, 3; 5 and 6: 4; else 5, none).
    int ageSpan(int age);                                           // 0x53f490
    // The sums of the world's players' (Gaia's too) three checksums of the
    // turn (WorldPlayerBase::getChecksums), for the command log's sync
    // checks; zeros without a world.
    void getChecksums(int *first, int *second, int *third);         // 0x53f4f0
    // The time the viewed player went from an age to the next
    // (PlayerTechTree::research; 0 the Dark Age, 2 to 5 the Feudal to the
    // Imperial age's end): the end of the one's span, the start of the
    // other's, which is kept (+0x5d4) unless it is none.
    void timeAgeChange(int from, int to, unsigned int time);         // 0x53f690
    // The random seed of the game (+0x38), logged to the synchronisation
    // log; the name is from the log's text.
    int getRandomSeedGame();                                        // 0x540a80
    // The random seed of the map (+0x3c), and the host's kept (+0x40), each
    // logged to the synchronisation log (the names are their log texts').
    int getRandomSeedMap();                                         // 0x540ac0
    // The game's random seed kept (+0x44), logged to the synchronisation
    // log (0x540b00; the name is the log text's).
    int getSavedRandomSeedGame();
    // The place in the world of a comm player of an index with Gaia, none
    // for a player without one (0x540bc0).
    WorldPlayerIndexIncludingGaia getWorldPlayerIndex(CommPlayerIndexIncludingGaia index);
    // 0x540c90: the player the world is seen from (the world's +0x174),
    // none when it has no place.
    class WorldPlayer *getViewedPlayer();
    // 0x541bf0: the master placed (+0xcc, -1 for none) and what goes with
    // it (+0xd0 a byte, +0xce).
    void setPlacedMaster(short masterId, char ignoreSelected, short frame);
    // 0x540cc0: the world's player of an index, NULL for none (or no
    // world).
    class WorldPlayer *getPlayer(int index);
    // The random seed of the game kept (+0x44), logged (0x541850; the
    // world's new game keeps the seed it uses).
    void saveRandomSeedGame(int seed);
    // 0x5418f0: the random seed of the map kept (+0x48), logged (the map's
    // generator keeps the seed it uses).
    void saveRandomSeedMap(int seed);
    void saveRandomSeedHost(int seed);                              // 0x5418a0
    // The game's random seed (+0x38) set, logged (0x541a80; the name is the
    // log text's): the game's restart gives back the one kept.
    void setRandomSeedGame(int seed);
    // The scenario editor's Generate Map calls them:
    // the map's random seed (+0x3c) set, logged (0x541ad0), and the one the
    // map's generator kept (+0x48), logged (0x540b80); the names are their
    // log texts'.
    void setRandomSeedMap(int seed);
    int getSavedRandomSeedMap();

    std::shared_ptr<void> unk_0x4;                                  // +0x4
    RGE_Prog_Info *prog_info;                                       // +0xc
    HWND prog_window;                                               // +0x10
    int prog_ready;                                                 // +0x14, set once the window is shown
    int prog_active;                                                // +0x18, the application is active
    std::unique_ptr<PauseRequest> unk_0x1c;                          // +0x1c
    ref_ptr<PaletteResource> palette_resource;                      // +0x20, the palette file
    ref_ptr<Palette> palette;                                       // +0x24, its colours
    HANDLE prog_mutex;                                              // +0x28
    int unk_0x2c;                                                   // +0x2c
    int unk_0x30;                                                   // +0x30
    int unk_0x34 = -1;                                              // +0x34
    int random_seed_game = -1;                                              // +0x38, the game's random seed
    int random_seed_map = -1;                                              // +0x3c
    int saved_random_seed_host = -1;                                              // +0x40
    int saved_random_seed_game = -1;                                              // +0x44
    int saved_random_seed_map = -1;                                              // +0x48
    BOOL screen_saver_active;                                       // +0x4c, given back when the game ends
    BOOL low_power_active = FALSE;                                  // +0x50
    int suspended = 0;                                              // +0x54, between PBT_APMSUSPEND and the resume
    UINT_PTR timer;                                                 // +0x58
    TDrawSystem *draw_system;                                       // +0x5c
    TDrawArea *draw_area;                                           // +0x60, the draw system's primary area
    char frame_draw_mode;                                                  // +0x64
    int dx9_error = 0;                                              // +0x68, update shows DX9_ERROR_DIALOG once
    short shape_num;                                                // +0x6c
    TShape **shapes;                                                // +0x70
    char unk_0x74;                                                  // +0x74
    int unk_0x78;                                                   // +0x78
    int unk_0x7c;                                                   // +0x7c
    int unk_0x80;                                                   // +0x80
    String unk_0x84;                                                // +0x84
    int unk_0x90;                                                   // +0x90
    int unk_0x94;                                                   // +0x94
    std::unique_ptr<CommHandler> comm_handler;                      // +0x98
    int unk_0x9c;                                                   // +0x9c, handed to the comm handler
    int unk_0xa0;                                                   // +0xa0
    int unk_0xa4;                                                   // +0xa4
    TDebuggingLog *debug_log;                                       // +0xa8
    TDebuggingLog *unk_0xac;                                        // +0xac
    int unk_0xb0;                                                   // +0xb0, handed to the debugging log
    ref_ptr<ProgramMode> prog_mode;                                 // +0xb4
    int game_mode;                                                  // +0xb8
    int sub_game_mode;                                              // +0xbc
    bool m_developerMode;                                           // +0xc0, isDeveloperMode
    HWND input_disabled_window;                                                  // +0xc4, a window Game makes
    std::unique_ptr<BaseWorld> world;                               // +0xc8
    short placed_master_id;                                                 // +0xcc
    short placed_facing;                                                 // +0xce
    // +0xd0, setPlacedMaster's byte: set, the placement check (view.cpp)
    // ignores the viewed player's selected object. The constructor sets it
    // and the next byte at once (0xff00 as a word).
    char placed_ignore_selected;                                    // +0xd0
    unsigned char painted_terrain;                                  // +0xd1, the terrain painted (mode 9); 0xff
    short painted_height;                                                 // +0xd2, the height painted (-1 none)
    short brush_size;                                                 // +0xd4
    char window_title[0x102];                                       // +0xd6
    int frame_counts[9];                                               // +0x1d8, counts (handle_paint counts paints in the first)
    BaseGameTiming timings[30];                                     // +0x1fc
    int frame_rate_shown;                                                  // +0x5bc
    int unk_0x5c0;                                                  // +0x5c0, update calls slot 62 while set
    int unk_0x5c4;                                                  // +0x5c4
    std::vector<BaseGameSpan> spans;                                // +0x5c8
    int timed_age;                                                  // +0x5d4
    int instant_work = 0;                                              // +0x5d8
    int unk_0x5dc;                                                  // +0x5dc
    int unit_group_numbers_shown;                                                  // +0x5e0
    int countdowns[9];                                               // +0x5e4
    char unk_0x608[0x108];
    int unk_0x710[5];                                               // +0x710
    char path_search_level;                                                 // +0x724
    TDrawArea *map_save_area;                                       // +0x728
    int min_width;                                                  // +0x72c, the window's smallest size
    int min_height;                                                 // +0x730
    ObjectIdLists naval_unit_ids;                                        // +0x734
    char player_resigned[9];                                              // +0x750
    char player_dropped[9];                                              // +0x759
    bool repainting = false;                                        // +0x762, while repaint() forces a paint
    // 0x540a70: what the game left to tell the screen (a lost game's reason).
    // 0x541980: sets it.
    const String &getLeftMessage();
    void setLeftMessage(String message);
    String left_message;                                               // +0x764
    int editor_placement_mode;                                                  // +0x770
    // The hooks that see the window's messages before the game:
    // wnd_proc's caller asks each one in turn (0x53f630).
    std::vector<IHookKeyAndCommands *> m_messageHandlers;           // +0x774
};

// 0x540830: a text with each upper case letter as a pair of characters.
void encodeCheatText(const char *text, char *encoded, int size);

// What the game's setup makes, for the others to use: the program's instance
// (0xaeefac), the main window (0xaeefb0), the chat (0xaeefb4) and the comm
// handler (0xaeefb8).
extern HINSTANCE g_instance;
extern HWND g_mainWindow;
extern TChat *g_chat;
extern CommHandler *g_commHandler;

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RGE_Prog_Info, instance) == 0x218, "");
static_assert(offsetof(RGE_Prog_Info, paletteFile) == 0x276, "");
static_assert(offsetof(RGE_Prog_Info, unk_0x37c) == 0x37c, "");
static_assert(offsetof(RGE_Prog_Info, skipIntro) == 0x388, "");
static_assert(offsetof(RGE_Prog_Info, useSystemMemory) == 0x38b, "");
static_assert(offsetof(RGE_Prog_Info, unk_0x390) == 0x390, "");
static_assert(offsetof(RGE_Prog_Info, maxScrollStep) == 0x398, "");
static_assert(offsetof(RGE_Prog_Info, screenWidth) == 0x3b0, "");
static_assert(offsetof(RGE_Prog_Info, gameGuid) == 0x3b8, "");
static_assert(offsetof(RGE_Prog_Info, dpiScaling) == 0x3c8, "");
static_assert(sizeof(ProgramMode) == 0xc, "");
static_assert(offsetof(ObjectIdLists, m_second) == 0xc, "");
static_assert(sizeof(ObjectIdLists) == 0x1c, "");
static_assert(sizeof(BaseGameTiming) == 0x20, "");
static_assert(sizeof(BaseGameSpan) == 0xc, "");
static_assert(offsetof(BaseGame, unk_0x4) == 0x4, "");
static_assert(offsetof(BaseGame, prog_info) == 0xc, "");
static_assert(offsetof(BaseGame, unk_0x1c) == 0x1c, "");
static_assert(offsetof(BaseGame, prog_mutex) == 0x28, "");
static_assert(offsetof(BaseGame, unk_0x34) == 0x34, "");
static_assert(offsetof(BaseGame, placed_ignore_selected) == 0xd0, "");
static_assert(offsetof(BaseGame, painted_terrain) == 0xd1, "");
static_assert(offsetof(BaseGame, painted_height) == 0xd2, "");
static_assert(offsetof(BaseGame, screen_saver_active) == 0x4c, "");
static_assert(offsetof(BaseGame, timer) == 0x58, "");
static_assert(offsetof(BaseGame, frame_draw_mode) == 0x64, "");
static_assert(offsetof(BaseGame, shape_num) == 0x6c, "");
static_assert(offsetof(BaseGame, unk_0x84) == 0x84, "");
static_assert(offsetof(BaseGame, comm_handler) == 0x98, "");
static_assert(offsetof(BaseGame, debug_log) == 0xa8, "");
static_assert(offsetof(BaseGame, prog_mode) == 0xb4, "");
static_assert(offsetof(BaseGame, m_developerMode) == 0xc0, "");
static_assert(offsetof(BaseGame, world) == 0xc8, "");
static_assert(offsetof(BaseGame, window_title) == 0xd6, "");
static_assert(offsetof(BaseGame, frame_counts) == 0x1d8, "");
static_assert(offsetof(BaseGame, timings) == 0x1fc, "");
static_assert(offsetof(BaseGame, frame_rate_shown) == 0x5bc, "");
static_assert(offsetof(BaseGame, spans) == 0x5c8, "");
static_assert(offsetof(BaseGame, timed_age) == 0x5d4, "");
static_assert(offsetof(BaseGame, countdowns) == 0x5e4, "");
static_assert(offsetof(BaseGame, unk_0x710) == 0x710, "");
static_assert(offsetof(BaseGame, path_search_level) == 0x724, "");
static_assert(offsetof(BaseGame, map_save_area) == 0x728, "");
static_assert(offsetof(BaseGame, naval_unit_ids) == 0x734, "");
static_assert(offsetof(BaseGame, player_resigned) == 0x750, "");
static_assert(offsetof(BaseGame, repainting) == 0x762, "");
static_assert(offsetof(BaseGame, left_message) == 0x764, "");
static_assert(offsetof(BaseGame, m_messageHandlers) == 0x774, "");
static_assert(sizeof(BaseGame) == 0x780, "");
#endif
