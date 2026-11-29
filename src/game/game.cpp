// game.cpp: the game of this edition (game.h). Partly reconstructed: its
// creation and destruction, its constructor and destructor, both setups (the
// one before the mods are known, and the one after, which shows the intro
// movie and then the main menu) and what they set up (the options, the
// modes, the interface's tables, the hotkeys), the main loop and the update,
// the start of a game (startGame, the world's creation and the game's
// screen; not all that lies behind them),
// the relocation of the player's old files, the notifications (slot 15,
// with the names it asks for and the two formattings kept out of line
// here), its command-line options
// (the category "Game", its nineteen options and the function that adds the
// category, which Engine::create calls seventh), and the world's dump to a
// text file for debugging (0x63a490, the last function of the unit).
//
// Original path: game/game.cpp, the path its log calls pass (0x62c4a0). The
// file runs from about 0x62be30 to 0x63bac0:
// - in front of it lie the functions of the game's sound effects
//   (GameSoundEffectsManager, 0x62b600 to 0x62bd60). 0x62be30 is the
//   deleting destructor of SteamLobbyConnectCommandLineHandler, which only
//   this file's static handler needs; from 0x62be90 come the instances of
//   templates (the std::function wrappers of the file's lambdas, and
//   std::vector<MSG>'s growth for the main loop, 0x62bfc0 and 0x62dc80),
//   then the constructor of Game (0x62c4a0, which stores its virtual table,
//   as does 0x62c930), its deleting destructor (0x62ce30) and its methods.
//   Why the handler's destructor sorts in front of the templates is not
//   understood.
// - from 0x63bac0 on lie the instances of templates that
//   game/ui/campaignmenuscreen.cpp's functions call.
// Its static initialisers are 387 to 406 (0x421690 to 0x4220b0); its data
// holds the game (0xaf2c58), the category (0xaf2eb4) and the options (0xaf2ef0
// to 0xaf36c8).
//
// The adder lies between 0x630650 (which formats two arguments into a buffer
// of 0x1000 characters) and 0x6306c0, among Game's methods (slot 43
// at 0x630560 before it, slot 15 at 0x631820 after it). Their names are not
// known. The adder's name is ours, of the form all the adders take: in
// BaseWorld's and World's files the adder sorts between the methods
// init_sprites and loadDatFile (game/baseworld.cpp), where no name starting
// "add" can. Here 26 functions sort in front of it after the std::function
// members (`?_Copy` to `?_Target_type`, 0x62d9a0 to 0x62dda0), among them
// Game's slots 58, 50, 60, 67, 17, 13, 10, 12 and 43, whose names must
// therefore start with a small letter. InitGame (0x62d7c0) and ShutdownGame
// (0x62d8f0) are free functions among the methods; the names are ours.
// set_interface_messages (slot 64) is the name the log passes around its
// call; SetInterfaceTables, enterMovieMode, mainLoop, relocateOldFiles,
// setup_hotkeys and show_window_title are ours, chosen to sort where the
// functions lie.
//
// Not written here, as they come from the compiler or from templates:
//   0x62be30               SteamLobbyConnectCommandLineHandler's deleting
//                          destructor (claimed below)
//   0x62be90 to 0x62c4a0   instances of templates: the std::function wrappers
//                          of the lambdas and std::vector<MSG>'s
//                          _Emplace_reallocate (0x62bfc0); Max<double>
//                          (0x62bf90, engine/strings/strings.h) and
//                          ScreenStack::show<MainMenuScreen> (0x62c3b0) are
//                          explicit instantiations here
//   0x62ce30               Game's deleting destructor (claimed on the
//                          destructor's address comment)
//   0x62cb70, 0x62cbc0     the two start guards' destructors, kept out of
//                          line for the unwinding (claimed below ~Game)
//   0x62d9a0 to 0x62dda0   the std::function members of the lambdas
//                          (_Copy, _Move, _Do_call, _Target_type), and
//                          std::vector<MSG>'s reserve (0x62dc80)
// Not reconstructed yet: everything else from 0x62be90 to 0x63bac0, about 45
// functions. The functions written here call these of them: the deletion of
// the world (0x62e9f0, from the destructor), what closing the window does in
// a game (0x6378d0), the save of a game on a quit (0x639360, from the main
// loop), the end of a game the connection lost (0x62eac0) and 0x6344e0 (from
// the update, while a game is on), and the work of the three callbacks
// (0x634270, 0x6342f0, 0x634380). Game's slots 11 (0x637270)
// and 60 (0x62e200) are declared and not written. None of these is on the way
// from the game's creation to the main menu. Also the test of
// a scenario from the editor (0x639e80) and the start of a scenario's game
// it calls (0x639b90).

#define _CRT_SECURE_NO_WARNINGS

#include "game/game.h"
#include "engine/render/mousepointer.h"

#include <mbstring.h>
#include <string.h>

#include <algorithm>
#include <array>
#include <functional>
#include <unordered_map>
#include <vector>

#include <windows.h>

#include "Decomp/Placeholders.h"
#include "engine/core/commandline.h"
#include "keptoutofline.h"
#include "engine/core/errors.h"
#include "engine/core/mainthread.h"
#include "engine/core/strformat.h"
#include "engine/core/log.h"
#include "engine/core/timesystem.h"
#include "engine/engine.h"
#include "engine/filesystem.h"
#include "engine/resource/resourcemanager.h"
#include "engine/strings/stringlist.h"
#include "engine/localization/localizationmanager.h"
#include "engine/render/drawarea.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/panelsystem.h"
#include "engine/ui/screenstack.h"
#include "fpscontrol.h"
#include "game/campaign/achievementssequenceitem.h"
#include "game/campaign/aftermathsequenceitem.h"
#include "game/campaign/campaign.h"
#include "game/campaign/campaignscenario.h"
#include "game/campaign/moviesequenceitem.h"
#include "game/dlc/dlccampaign.h"
#include "game/programmode/movieprogrammode.h"
#include "game/campaign/scenarioserver.h"
#include "game/campaign/sequencer.h"
#include "game/campaign/tribescenario.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/comm/commhandler/commplayer.h"
#include "game/dlc/civilization.h"
#include "game/dlc/gamedataset.h"
#include "game/comm/providers/icomm_stats.h"
#include "game/comm/providers/steam/steam_com_common.h"
#include "game/dlc/gameversionmanager.h"
#include "game/filetypes/savegame/savegamefileextension.h"
#include "game/filetypes/savegame/recordedgamefileextensions.h"
#include "game/filetypes/savegame/singleplayersavegamefiletype.h"
#include "engine/filesystem/rgefile.h"
#include "game/filetypes/gamefiletype.h"
#include "game/filetypes/scenario/scenariofiletype.h"
#include "game/programmode/movieprogrammode.h"
#include "game/programmode/multiplayerwaitprogrammode.h"
#include "game/settings/gameoptions.h"
#include "game/settings/hotkeyhandler.h"
#include "game/settings/playerprofile.h"
#include "game/settings/playerprofilemanager.h"
#include "game/settings/playerprofiles.h"
#include "game/sound/gamesoundeffectsmanager.h"
#include "game/ui/gamescreen.h"
#include "game/ui/scenariocreatedialog.h"
#include "game/ui/scenarioeditorscreen.h"
#include "game/ui/tribesendmessagedialog.h"
#include "game/ui/votedialog.h"
#include "game/ui/mainmenuscreen.h"
#include "game/ui/statusmessage.h"
#include "game/ui/tribepanelinven.h"
#include "game/ui/tribeobjectivesdialog.h"
#include "game/world.h"
#include "game/world/worldplayer.h"
#include "interfacemessages.h"
#include "m_s_obj.h"
#include "obj_list.h"
#include "stat_obj.h"
#include "t_b_obj.h"
#include "tchat.h"
#include "techtree.h"
#include "tvw_dmap.h"
#include "ucs2utf8.h"
#include "actn_obj.h"
#include "dopl_obj.h"
#include "game/ai/actions/act_list.h"
#include "game/ai/actions/action.h"
#include "motion.h"
#include "move_obj.h"
#include "victoryconditions.h"

// The civilizations' Find by a number is not instantiated here: the
// executable's callers in this file give the key's copy a stack cookie, as
// when the compiler does not see its body (game/dlc/civilization.h; its
// instance is 0x59c990, game/comm/commpregameclientstate.cpp).
extern template Civilization *CivilizationTree::Find<int>(const int &key);

// Whether a value is one of a list of values (as the comm handler's).
// Inline: the list is a temporary array the loop runs through, which leaves
// the function without a stack cookie.
template <class T, size_t N>
inline bool isOneOf(const T &value, const T (&values)[N])
{
    for (const T &candidate : values) {
        if (value == candidate)
            return true;
    }
    return false;
}

// A call that must succeed: its failure is the function's.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// Not reconstructed yet.

// The draw system (engine/render/drawsystem.cpp); game/basegame.cpp declares
// what the setup uses.
class TDrawSystem;


// The colour the game screen's messages are shown in (0xab4cc3, the palette's
// entry 0x24; src/Decomp/Data.cpp) and their second colour (0xde042a).
extern unsigned char g_paletteRed;
extern unsigned char g_shadowColor;

// The two factors of the game's speed (0xaadfd8, 0xaadfdc; in .data, 1 and
// 1): 2.5 and 2 in a game of mode 9.
extern float g_turboSpeedFactor;
extern float g_turboTradeFactor;
// An interval in milliseconds the game's start sets from BaseGame's +0x724
// (0xaad420).
extern int g_pathSearchLimit;
// Whether the status message of a game's start is left out (0xaeefbc, set
// unless 0xaf2c74 is too).
extern bool g_isGeneratingMap;

// Globals of game/basegame.cpp (its data, 0xaef010 to 0xaef018) that the game
// clears.
extern int g_outOfSync;
extern int g_endedByDesync;
extern int g_recordingFailed;

// Defined here.

int g_autoSaveInterval = 60000;               // 0xaadfd4, the autosave's interval in milliseconds
Game *g_game;                           // 0xaf2c58
int g_noTerrainSound;                       // 0xaf2c5c, the option NOTERRAINSOUND
int g_outOfSyncAnnounced;                       // 0xaf2c60
int g_outOfSyncTime;                       // 0xaf2c64
int g_outOfSyncTurn;                       // 0xaf2c68
int DAT_00af2d6c;                       // 0xaf2d6c
int DAT_00af2d70;                       // 0xaf2d70
int DAT_00af2d74;                       // 0xaf2d74
HWND DAT_00af2d78;                      // 0xaf2d78, a window the game makes
int g_frameRateToggledTwice;                       // 0xaf2d7c, the frame rate's second ask (game/ui/gamescreen.cpp)
int g_autoSaveOn;                       // 0xaf2d80, the option AUTOSAVE
int g_autoSaveCount;                       // 0xaf2d84, the autosaves made
int g_lastAutoSaveTime;                       // 0xaf2d88, the world's time of the last
int DAT_00af2d8c;                       // 0xaf2d8c, cleared when a game starts
char g_pendingGameScreenMessage[0x100];               // 0xaf2d90, a message the game's screen shows once it is made
bool g_alwaysShowStartStatus;                      // 0xaf2c74, shows the start's status message anyway
// Three sets of a flag per player (0xaf2e90, 0xaf2e9c, 0xaf2ea8), cleared
// when the setup worked and with the world.
bool g_playerLeftNoticeShown[9];                   // 0xaf2e90
bool g_commPlayerLeftNoticeShown[9];                   // 0xaf2e9c
bool g_playerDefeatedNoticeShown[9];                   // 0xaf2ea8
// The empty text of slot 17 (0xaf36d0).
static char s_noText;
// The time the main loop last loaded the fonts (0xaf36d8, set after LoadFonts).
double g_lastFontLoadTime;

// 0x421780 (static initialiser 387)
// The options. The game reads each handler's m_set (+0x40) and value where
// it needs them: NORELOCATE and RELOCATE at 0x635e50; +connect_lobby's lobby
// at 0x62ce60 (GameSetupPostModManagerInit); NOTERRAINSOUND, LIMIT and both
// AUTOSAVE in setup_cmd_options; nothing reads the others. The names sort as
// the addresses of their static initialisers do: the compiler emits a file's
// initialisers (??__E<name>) in the order of their decorated names, which puts
// LIMIT's after NOWOLF's.
static CommandLineCategory s_commandLineOptions("Game");   // 0xaf2eb4
// 0x421cb0 (static initialiser 388)
static FlagCommandLineHandler s_noRelocate(&s_commandLineOptions, "NORELOCATE",
                                           "Don't migrate into new directory structure");   // 0xaf2ef0
// 0x421fb0 (static initialiser 389)
static FlagCommandLineHandler s_relocate(&s_commandLineOptions, "RELOCATE",
                                         "Force data migration into new directory structure");   // 0xaf2f60
// 0x4220b0 (static initialiser 390)
static SteamLobbyConnectCommandLineHandler s_steamLobbyConnect(&s_commandLineOptions, "+connect_lobby",
    "Passed by the steam system to launch the app when invited");   // 0xaf2fd0
// 0x421b30 (static initialiser 391)
static FlagCommandLineHandler s_logConvert(&s_commandLineOptions, "LOGCONVERT", "???");   // 0xaf3020
// 0x421d30 (static initialiser 392)
static FlagCommandLineHandler s_noTerrainSound(&s_commandLineOptions, "NOTERRAINSOUND", "???");   // 0xaf3090
// 0x421e30 (static initialiser 393)
static NumberCommandLineHandler s_populationLimit(&s_commandLineOptions, "LIMIT", " Limit population (25 - 200)");   // 0xaf3100
// 0x421690 (static initialiser 394)
static FlagCommandLineHandler s_autoSave(&s_commandLineOptions, "AUTOSAVE", "???");   // 0xaf3150
// 0x421710 (static initialiser 395)
static NumberCommandLineHandler s_autoSaveInterval(&s_commandLineOptions, "AUTOSAVE",
                                                   "Auto save time interval (seconds)");   // 0xaf31c0
// 0x421db0 (static initialiser 396)
static FlagCommandLineHandler s_noWolf(&s_commandLineOptions, "NOWOLF", "???");   // 0xaf3210
// 0x4219b0 (static initialiser 397)
static FlagCommandLineHandler s_forceWolf(&s_commandLineOptions, "FORCEWOLF", "???");   // 0xaf3280
// 0x421bb0 (static initialiser 398)
static FlagCommandLineHandler s_logObjectTime(&s_commandLineOptions, "LOGOBJECTTIME", "???");   // 0xaf32f0
// 0x421840 (static initialiser 399)
static FlagCommandLineHandler s_credit(&s_commandLineOptions, "CREDIT", "???");   // 0xaf3360
// 0x421930 (static initialiser 400)
static FlagCommandLineHandler s_followCP(&s_commandLineOptions, "FOLLOWCP", "???");   // 0xaf33d0
// 0x4218c0 (static initialiser 401)
static NumberCommandLineHandler s_exitTime(&s_commandLineOptions, "EXIT",
                                           "Automatically exit after specified game time");   // 0xaf3440
// 0x421a30 (static initialiser 402)
static StringCommandLineHandler s_gameFile(&s_commandLineOptions, "GAM", " Startup save game file");   // 0xaf3490
// 0x421c30 (static initialiser 403)
static FlagCommandLineHandler s_logStats(&s_commandLineOptions, "LOGSTATS", "???");   // 0xaf3508
// 0x421f20 (static initialiser 404)
static FlagCommandLineHandler s_recordGame(&s_commandLineOptions, "RECORDGAME", "Force record game on");   // 0xaf3578
// 0x421ea0 (static initialiser 405)
static FlagCommandLineHandler s_quickBuild(&s_commandLineOptions, "QUICKBUILD", "???");   // 0xaf35e8
// 0x422030 (static initialiser 406)
static FlagCommandLineHandler s_skipSyncSave(&s_commandLineOptions, "SKIPSYNCSAVE", "???");   // 0xaf3658

// 0x421650 (static initialiser 386)
// The kind of world player for each humanity of a game options' player: a
// person (2) plays a player of the kind 1, a computer (4) one of the kind 3
// (0xaf2c40; the static initialiser 386, 0x421650, in front of this file's).
std::vector<std::pair<int, int>> g_worldPlayerKinds = {{1, 2}, {3, 4}};

// 0x628c10
WorldPlayerSettings::WorldPlayerSettings() : m_type(-1), m_color(-1), m_index(-1)
{
}

// 0x629140
// 0.813 (the count and the civilization one-element
// arrays, levers ag, cs): the lookups, the stores and their order match; the executable
// builds the result twice over (two zeroings of it) and numbers its
// exception states from 2, and keeps its locals in other slots. It stores
// the kind (read before the civilization) after the color's call; written
// so (the kind and the color in locals first) the order matches
// and the frame drifts further (0.761). The result declared first
// (constructed in place at the start) 0.785, not kept.
std::vector<WorldPlayerSettings> makeWorldPlayerSettings(CommHandler *comm)
{
    GameOptions *options = comm->getGameOptions().pointer;
    WorldPlayerSettings settings[8];
    unsigned int count[1] = {static_cast<unsigned int>(options->mNumPlayersExcludingGaia)};
    for (unsigned int i = 0; i < count[0]; i++) {
        GameOptionsPlayer &player = options->mPlayerInfo[i];
        std::vector<std::pair<int, int>>::iterator kind =
            std::find_if(g_worldPlayerKinds.begin(), g_worldPlayerKinds.end(),
                         [&](const std::pair<int, int> &entry) { return entry.second == player.mHumanity; });
        if (kind != g_worldPlayerKinds.end()) {
            WorldPlayerSettings &entry = settings[player.mWorldPlayerArrayIndexIncludingGaia.m_value - 1];
            ref_ptr<RefCounted> civilization[1] = {const_cast<Civilization *>(player.mCivilizationChoice.getCivilization())};
            entry.m_type = kind->first;
            entry.m_color = options->getPlayerColor(CommPlayerIndexExcludingGaia(i));
            entry.m_commPlayers.push_back(&g_commPlayers.m_players.m_items[i]);
            entry.m_civilization = civilization[0];
        }
    }
    std::vector<WorldPlayerSettings> result;
    result.push_back(WorldPlayerSettings(2, 6, g_civilizations.Find(0), 0));
    for (int i = 0; i < 8; i++) {
        if (settings[i].m_type != -1) {
            settings[i].m_index = result.size();
            result.push_back(settings[i]);
        }
    }
    return result;
}

// 0x6294a0
// Same 0.881 (the kind and the color passed as
// temporaries, +x; its scenario a class by value): the calls, their arguments and the stores match in order; as
// in makeWorldPlayerSettings, the executable zeroes the result twice,
// numbers its exception states from 2 and keeps its locals in other slots.
// TODO(decomp): the options' own scenario is held while the places are
// made, and not used (the places are the argument's), as the executable has
// it.
std::vector<WorldPlayerSettings> makeScenarioEditorPlayerSettings(CommHandler *comm, ScenarioEditorScenario scenario)
{
    GameOptions *options = comm->getGameOptions().pointer;
    std::vector<WorldPlayerSettings> result;
    result.push_back(WorldPlayerSettings(2, g_civilizations.Find(0), 6, 0));
    ref_ptr<TribeScenario> held = options->getScenario();
    int kind = 0;
    for (unsigned int i = 0; i < 8;) {
        int color = scenario.pointer->getPlayerColor(i);
        ref_ptr<RefCounted> civilization =
            g_civilizations.Find(scenario.pointer->getPlayerCivilization(ScenarioPlayerIndexNoGaia(i)));
        unsigned int index = ++i;
        result.emplace_back(+kind, civilization, +color, index);
    }
    return result;
}

// 0x6296b0
// A phantom of the scenario editor and Gaia have no comm player: their names
// are their own; one comm player gives its name, several their names joined
// by commas.
String WorldPlayerSettings::getName() const
{
    int count = m_commPlayers.size();
    if (count == 0) {
        if (m_type == 0)
            return String("Scenario Editor Phantom");
        if (m_type == 2)
            return String("Gaia");
    } else if (count == 1) {
        return static_cast<const String &>(m_commPlayers[0]->getDisplayName(0).m_name);
    }
    String name;
    bool first = true;
    for (std::vector<CommPlayer *>::const_iterator it = m_commPlayers.begin(); it != m_commPlayers.end(); ++it) {
        CommPlayer *player = *it;
        if (!first)
            name += ", ";
        first = false;
        name += player->getDisplayName(0).m_name;
    }
    return name;
}

// 0x6298d0
bool __fastcall hasComputerPlayer(const std::vector<WorldPlayerSettings> &settings)
{
    return std::find_if(settings.begin(), settings.end(),
                        [](const WorldPlayerSettings &player) { return player.m_type == 3; }) !=
           settings.end();
}

// 0x62be30 (deleting)
// The lobby handler's deleting destructor (the compiler's; the static
// handler above makes its virtual table here).
KEPT_OUT_OF_LINE_CALLED(SteamLobbyConnectCommandLineHandler::~SteamLobbyConnectCommandLineHandler);

// 0x62bf70
template
void CopyText<50>(char (&buffer)[50], const char *text);

// 0x62bf90
// The larger of two reals (engine/strings/strings.h's template).
template
double Max<double>(const double &first, const double &second);

// 0x62c3b0
// The main menu shown (engine/ui/screenstack.h's template; this file is the
// first that calls it).
template
void ScreenStack::show<MainMenuScreen>();

// 0x62c4a0
// The game itself (g_game), then its setup; when that worked the game starts
// in mode 3.
Game::Game(Result &result, RGE_Prog_Info *info) : BaseGame(info)
{
    g_game = this;
    g_log->log(__FILEW__, __LINE__, "Main", true, "Game constructor 1"); // :801
    input_disabled_window = NULL;
    m_hotKeyHandler = NULL;
    unk_0x8bc = 0;
    m_timingsText[0] = '\0';
    unk_0x79c = false;
    g_noTerrainSound = 0;
    g_outOfSync = 0;
    g_endedByDesync = 0;
    g_outOfSyncAnnounced = 0;
    g_outOfSyncTime = 0;
    g_outOfSyncTurn = 0;
    g_recordingFailed = 0;
    g_lastAutoSaveTime = 0;
    g_autoSaveCount = 0;
    DAT_00af2d6c = 0;
    DAT_00af2d70 = 0;
    DAT_00af2d74 = 0;
    DAT_00af2d78 = NULL;
    g_log->log(__FILEW__, __LINE__, "Main", true, "Game constructor 2"); // :836
    m_actionMessages = NULL;
    m_actionMessageCount = 0;
    m_selectMessages = NULL;
    m_selectMessageCount = 0;
    FUN_006374e0(-1);
    g_pendingGameScreenMessage[0] = '\0';
    g_log->log(__FILEW__, __LINE__, "Main", true, "Game constructor - Init Game"); // :846
    result = GameSetupPreModManagerInit();
    if (!result.failure) {
        g_log->log(__FILEW__, __LINE__, "Main", true, "Game constructor 7"); // :850
        memset(g_playerLeftNoticeShown, 0, sizeof(g_playerLeftNoticeShown));
        memset(g_playerDefeatedNoticeShown, 0, sizeof(g_playerDefeatedNoticeShown));
        memset(g_commPlayerLeftNoticeShown, 0, sizeof(g_commPlayerLeftNoticeShown));
        m_testDifficulty = 3;
    }
}

// 0x62c930, 0x62ce30 (deleting)
// Exact (0.924 when its range runs on into the
// guards' destructors below, 0x62cb70).
// Ends the program mode, closes the windows the game made and the packages of
// resources, and deletes the world.
Game::~Game()
{
    g_screenStack->clear(NULL);
    Game::setProgramMode(0);
    if (input_disabled_window != NULL) {
        if (IsWindow(input_disabled_window))
            DestroyWindow(input_disabled_window);
        input_disabled_window = NULL;
    }
    if (DAT_00af2d78 != NULL) {
        DestroyWindow(DAT_00af2d78);
        DAT_00af2d78 = NULL;
    }
    if (m_hotKeyHandler != NULL)
        delete m_hotKeyHandler;
    gResourceManager.ClosePackage("sounds");
    gResourceManager.ClosePackage("graphics");
    gResourceManager.ClosePackage("terrain");
    gResourceManager.ClosePackage("interface");
    if (world)
        deleteWorld();
}

// 0x62cb70
// The guard's destructor of a saved game's start (loadGame, below), which
// the executable keeps out of line for its unwinding (0x947e1b).
KEPT_OUT_OF_LINE_CALLED(LoadGameGuard::~LoadGameGuard);

// 0x62cbc0
// The guard's destructor of a game's start (startGame, below), kept out of
// line the same way (0x948853).
KEPT_OUT_OF_LINE_CALLED(StartGameWorldGuard::~StartGameWorldGuard);

// 0x62ce60, 0x62db40 (lambda)
// The setup once the mods are known: the resource packages again with the
// mods' files, the base game's part, the engine's content; then the intro
// movie, after which the main menu comes (or, invited to a lobby by Steam,
// the main menu at once, joining it), the interface's tables and the
// hotkeys.
Result Game::GameSetupPostModManagerInit()
{
    g_panelSystem->deletePanel("WorkshopTransferDialog");
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Game::GameSetupPostModManagerInit() enter"); // :1178
    g_log->log(__FILEW__, __LINE__, "Main", true, "    Game::close temp resource packages"); // :1180
    gResourceManager.ClosePackage("interface");
    g_log->log(__FILEW__, __LINE__, "Main", true, "    Game::make mod manager ready"); // :1185
    g_modManager->m_modsReady = true;
    g_log->log(__FILEW__, __LINE__, "Main", true, "    Game::install modded languages"); // :1189
    g_localization->InitModStrings();
    g_log->log(__FILEW__, __LINE__, "Main", true, "    Game::open resource packages"); // :1193
    gResourceManager.OpenPackage("sounds", 0);
    gResourceManager.OpenPackage("interface", 0);
    gResourceManager.OpenPackage("graphics", 0);
    g_log->log(__FILEW__, __LINE__, "Main", true, "    Game::setup() 5"); // :1200

    Result result = BaseGame::GameSetupPostModManagerInit();
    if (!result) {
        g_log->log(__FILEW__, __LINE__, "Main", true, "GameSetupPostModManagerInit() failed: %s", // :1206
                   result.description().c_str());
        return result;
    }
    result = Engine::createContent();
    if (!result) {
        g_log->log(__FILEW__, __LINE__, "Main", true, "onFileSystemReady() failed: %s", // :1213
                   result.description().c_str());
        return result;
    }
    g_log->log(__FILEW__, __LINE__, "Main", true, "    Game::setup() 6"); // :1218
    for (int i = 0; i < 7; i++) {
        m_resourceWarningCounts[i] = false;
        m_resourceWarningTimes[i] = 0;
    }
    input_disabled_window = CreateWindowExA(0, "STATIC", "InputDisabledWindow", WS_CHILD, 0, 0, 1, 1, prog_window, NULL,
                               prog_info->instance, NULL);
    g_log->log(__FILEW__, __LINE__, "Main", true, "    Game::setup() 7"); // :1232
    m_performanceTracker.FUN_00761a10();
    if (!m_performanceTracker.isRunning()) {
        if (s_steamLobbyConnect.m_set)
            g_screenStack->clear(new MainMenuScreen(s_steamLobbyConnect.m_lobbyId));
        else {
            String movie(g_gameVersionManager->GetCurrentDataSet()->unk_0x60);
            g_log->log(__FILEW__, __LINE__, "Main", true, "\nPlay intro video %s...", movie); // :1248
            enterMovieMode(std::move(movie), [] { g_screenStack->show<MainMenuScreen>(); });
        }
    }
    g_log->log(__FILEW__, __LINE__, "Main", true, "set_interface_messages..."); // :1261
    set_interface_messages();
    g_log->log(__FILEW__, __LINE__, "Main", true, "... done set_interface_messages"); // :1263
    g_log->log(__FILEW__, __LINE__, "Main", true, "    Game::setup() before hotkeys"); // :1286
    setup_hotkeys();
    g_log->log(__FILEW__, __LINE__, "Main", true, "    Game::setup() after hotkeys"); // :1288
    return Result();
}

// 0x62d4b0, 0x62db50 (lambda), 0x62db30 (lambda), 0x62db60 (lambda)
// The interface's package of resources, the base game's setup, and the
// game's callbacks: players that drop out, the comm handler's notice and the
// chat's messages.
Result Game::GameSetupPreModManagerInit()
{
    gResourceManager.OpenPackage("interface", 1);
    {
        Result checked = BaseGame::GameSetupPreModManagerInit();
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    m_playerDropped.connect(&comm_handler->m_playerDropped,
                            [this](const CommPlayerDroppedMessage &message) { onPlayerDropped(message); });
    m_commNotice.connect(&comm_handler->m_notice, [this] { onSavedForRestore(); });
    m_chatMessage.connect(&g_chat->m_messageListeners, [this](const ChatMessage &message) { onChatMessage(message); });
    return Result();
}

// 0x62d7c0
Result InitGame(RGE_Prog_Info *info)
{
    Result result;
    Game *game = new Game(result, info);
    g_game = game;
    if (result.failure) {
        g_game = NULL;
        delete game;
    }
    return result;
}

// 0x62d8c0
void Game::SetInterfaceTables(const void *table1, int count1, const void *table2, int count2)
{
    m_actionMessages = table1;
    m_actionMessageCount = count1;
    m_selectMessages = table2;
    m_selectMessageCount = count2;
}

// 0x62d8f0
void ShutdownGame()
{
    if (g_game != NULL)
        delete g_game;
    g_game = NULL;
}

// 0x62ddb0
// Closing the window ends a game that is on, and the program mode.
int Game::action_close()
{
    if (comm_handler) {
        resignIfMultiplayer();
        setProgramMode(0);
    }
    return 1;
}

// A failure shown in a "Warning" box; whether there was one. The body of
// Result::warnIfFailed (game/world.cpp), which the restart below expands in
// place where the executable calls it elsewhere.
static inline bool warnIfFailed(const Result &result)
{
    if (!result) {
        Warning(result.description().c_str());
        return true;
    }
    return false;
}

// 0x62ddf0
// The commands the game itself handles while a game is on (program modes 1
// to 3): a player held the game (0x17a2, with the player's number: the
// game screen's "paused" shown, and in a network game the chat told who)
// or let it go (0x17a3); the timer of 0x17a7 started once (the update
// calls 0x6344e0 five seconds later); and the restart (0x17a8): the
// screens cleared and the comm handler's recorded game started again, or
// the main menu after a warning when its file cannot be read. Both the
// hold and the let-go tell the chat the text 0xbf4, as the executable does.
// 0.985: the calls, tests and stores match; the restart's path is not
// zeroed before its getter fills it here, and lParam is read once early.
int Game::action_user_command(WPARAM wParam, LPARAM lParam)
{
    int mode = prog_mode.pointer->m_mode;
    if (mode != 1 && mode != 3 && mode != 2)
        return 1;
    switch (wParam) {
    case 0x17a8: {
        g_screenStack->clear(NULL);
        FilePath path = comm_handler->m_commandLog.getPath();
        ref_ptr<SaveGameFileInfo> file;
        bool failed = warnIfFailed(g_singlePlayerSaveGameFileType.pointer->getFileInfo(path, &file));
        if (failed)
            g_screenStack->clear(new MainMenuScreen());
        else
            static_cast<void>(static_cast<bool>(loadGame(file, false)));
        break;
    }
    case 0x17a7:
        if (g_outOfSync == 0) {
            g_outOfSync = 1;
            g_outOfSyncTurn = lParam;
            g_outOfSyncAnnounced = 0;
            g_outOfSyncTime = TimeSystem::GetMilliseconds();
        }
        break;
    case 0x17a2:
        if (g_gameScreen != NULL)
            g_gameScreen->showPauseText();
        if (getGameOptions().pointer->mMultiPlayerKind == 1) {
            char text[0x100];
            formatMessage(text, getStringText(0xbf4),
                          g_commPlayers.m_players.m_items[lParam - 1].getDisplayName(0).getText().cString());
            g_chat->addMessage(NULL, text, g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
        }
        break;
    case 0x17a3:
        if (g_gameScreen != NULL)
            g_gameScreen->hidePauseText();
        if (getGameOptions().pointer->mMultiPlayerKind == 1) {
            char text[0x100];
            formatMessage(text, getStringText(0xbf4),
                          g_commPlayers.m_players.m_items[lParam - 1].getDisplayName(0).getText().cString());
            g_chat->addMessage(NULL, text, g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
        }
        break;
    }
    return 1;
}

// 0x62e200
// The statistics' text (+0x8c0) of the last second's frames: the time and
// the frames (counts 7 and 8), then each timing's time per frame (count 1
// frames, at least 1), or with the frame rate asked twice (Alt+F5, 0xaf2d7c)
// each timing's largest of the second; then the title (+0xd6, with 0x1000
// for its size) the view's average time over count 2's views. The time of
// the first call and of each one after kept (0xaf36c8), read by nothing
// here.
void Game::updateTimingsTitle()
{
    static unsigned int s_lastTime = TimeSystem::GetMilliseconds();
    s_lastTime = TimeSystem::GetMilliseconds();
    unsigned int frames = frame_counts[1];
    if (frames == 0)
        frames = 1;
    if (g_frameRateToggledTwice == 0) {
        formatMessage(m_timingsText, "t%lu,f%lu,avg,r(v%lu,m%lu,o%lu),s%lu,u%lu,c%lu,lg%lu,sp%lu,ss%lu,sm%lu,m%lu,o%lu,p%lu",
                      (unsigned long)frame_counts[7], (unsigned long)frame_counts[8],
                      (unsigned long)((unsigned int)timings[6].last_second / frames),
                      (unsigned long)((unsigned int)timings[7].last_second / frames),
                      (unsigned long)((unsigned int)timings[21].last_second / frames),
                      (unsigned long)((unsigned int)timings[3].last_second / frames),
                      (unsigned long)((unsigned int)timings[1].last_second / frames),
                      (unsigned long)((unsigned int)timings[14].last_second / frames),
                      (unsigned long)((unsigned int)timings[12].last_second / frames),
                      (unsigned long)((unsigned int)timings[10].last_second / frames),
                      (unsigned long)((unsigned int)timings[15].last_second / frames),
                      (unsigned long)((unsigned int)timings[16].last_second / frames),
                      (unsigned long)((unsigned int)timings[13].last_second / frames),
                      (unsigned long)((unsigned int)timings[4].last_second / frames),
                      (unsigned long)((unsigned int)timings[17].last_second / frames));
    } else {
        formatMessage(m_timingsText, "t%lu,f%lu,max,r(v%lu,m%lu,o%lu),s%lu,u%lu,c%lu,lg%lu,sp%lu,ss%lu,sm%lu,m%lu,o%lu,p%lu",
                      (unsigned long)frame_counts[7], (unsigned long)frame_counts[8],
                      (unsigned long)timings[6].last_second_largest, (unsigned long)timings[7].last_second_largest,
                      (unsigned long)timings[21].last_second_largest, (unsigned long)timings[3].last_second_largest,
                      (unsigned long)timings[1].last_second_largest, (unsigned long)timings[14].last_second_largest,
                      (unsigned long)timings[12].last_second_largest, (unsigned long)timings[10].last_second_largest,
                      (unsigned long)timings[15].last_second_largest, (unsigned long)timings[16].last_second_largest,
                      (unsigned long)timings[13].last_second_largest, (unsigned long)timings[4].last_second_largest,
                      (unsigned long)timings[17].last_second_largest);
    }
    unsigned int views = frame_counts[2];
    FormatArgument count = (unsigned long)views;
    if (views == 0)
        views = 1;
    FormatArgument average = (unsigned long)((unsigned int)timings[6].last_second / views);
    FormatArgument *arguments[] = {&average, &count};
    FormatToBuffer(window_title, 0x1000, "avg view time=%lu, count=%lu", 2, arguments);
}

// The options' content, a counted copy (inline: its flag word is the
// caller's, lever ii).
static __forceinline ref_ptr<const DlcOptions> dlcOptionsOf(const ref_ptr<const DlcOptions> &options)
{
    return options;
}

// A new world in its holder (inline: the returned holder's flag word is the
// caller's, lever ii).
static __forceinline std::unique_ptr<BaseWorld> newWorldHolder()
{
    return std::unique_ptr<BaseWorld>(new World());
}

// 0x62e5d0
// A new world, set up for the game options' content and the comm handler; a
// world whose setup failed is deleted again. 0.937 with the
// two temporaries (the new world's holder, the content's counted pointer)
// returned copies of __forceinline helpers, which give the executable's word
// of flags (lever ii); the rest is the frame's
// slots. The flag is passed as a temporary, +x.
Result Game::createWorld(bool unk)
{
    ref_ptr<GameOptions> options = getGameOptionsIfAny();
    world = newWorldHolder();
    Result result = world->init(dlcOptionsOf(options.pointer->mrefDlcOptions), comm_handler.get(), +unk);
    if (!result)
        world.reset();
    resetTimings();
    return result;
}

// 0x62e790
// The game's screen once the world is ready: the game's mode 0, the
// per-player flags cleared, the screens replaced by a new GameScreen; a
// multiplayer game waits for the others (MultiPlayerWaitProgramMode), a
// single player game enters program mode 1. A game with scenario rules, not
// restored (+0x8a0's text empty, +0x794 none), shows its objectives when the
// world's +0x1e4 has some. A message kept for the game's start is shown
// over the screen once.
void Game::showGameScreen()
{
    set_game_mode(0, 0);
    for (int i = 0; i < 7; i++) {
        m_resourceWarningCounts[i] = false;
        m_resourceWarningTimes[i] = 0;
    }
    g_sendMessageLinesHidden = false;
    g_screenStack->clear(new GameScreen());
    GameOptions *options = getGameOptions().pointer;
    int kind = options->mMultiPlayerKind;
    if (kind == 1) {
        ref_ptr<ProgramMode> mode = new MultiPlayerWaitProgramMode(this);
        BaseGame::setProgramMode(mode.pointer);
    } else {
        setProgramMode(1);
    }
    ref_ptr<DlcCampaignScenario> rules = world->getScenarioRules();
    if (kind != 1 && m_testScenarioFile.m_fileName.Length() == 0 && m_currentSavedGame.pointer == NULL && rules.pointer != NULL &&
        (world->m_scenario.pointer->m_description.m_textId != -2 || world->m_scenario.pointer->m_description.m_text.m_Length > 0))
        new TRIBE_Objectives_Dialog(g_gameScreen);
    if (g_pendingGameScreenMessage[0] != '\0') {
        if (g_gameScreen != NULL)
            g_gameScreen->popupOKDialog(g_pendingGameScreenMessage, "OKDialog", std::function<void()>());
        g_pendingGameScreenMessage[0] = '\0';
    }
}

// 0x62e9f0
void Game::deleteWorld()
{
    memset(g_playerLeftNoticeShown, 0, sizeof(g_playerLeftNoticeShown));
    memset(g_playerDefeatedNoticeShown, 0, sizeof(g_playerDefeatedNoticeShown));
    memset(g_commPlayerLeftNoticeShown, 0, sizeof(g_commPlayerLeftNoticeShown));
    resetCountdowns();
    delete world.get();
    world.release();
}

// 0x62ea50
// The gameScreen hear of a text of the string table for the world's player
// (with a sound), when they are on.
// 0.925: the calls, arguments and tests are the executable's in order; it
// keeps the text's id in ebx from the start (a register; a local
// copy, the name taken first, the screen read first all drop it).
void Game::showPlayerMessage(int id, WorldPlayerIndexIncludingGaia player)
{
    if (world.get()->m_localPlayerIndex == player.m_value && g_gameScreen != NULL) {
        g_gameSoundEffectsManager->cueSound(3, 0, 0);
        GameScreen *gameScreen = g_gameScreen;
        gameScreen->showColoredMessage(1, getStringText(id), g_paletteRed, g_shadowColor);
    }
}

// 0x62eac0
// 0.834 (the options a one-element array,
// lever cs; the scenario server's pointer in a block of
// its own, as the executable lets it go before the load's test): the calls
// and their arguments match in order; the executable puts the campaign's
// return path last and lays the frame out otherwise (0x48 bytes against
// 0x4c), and clears the pending load's 16 bytes before setting them (its
// value-initialisation, `= FilePath()`, 0.828, not kept). Layout only.
// Back to the menus after a game: the program mode 0, the game's end told, the
// screens let go, the world deleted, the comm handler reset and the message
// left for the next screen dropped. A campaign's mission goes on to the
// campaign's screens (written by the campaigns' file), a load asked
// for while a game was on to that load, and any other to the main menu.
void Game::returnToMenus()
{
    setProgramMode(0);
    ref_ptr<GameOptions> options[1] = {comm_handler->getGameOptions()};
    timeGameEnd();
    g_screenStack->clear(NULL);
    if (world.get() != NULL)
        deleteWorld();
    comm_handler->resetForNewGame();
    static String s_none;
    setLeftMessage(s_none);
    {
        ref_ptr<RefCounted> server = options[0].pointer->mrefScenarioServer;
        if (server.pointer != NULL) {
            ref_ptr<RefCounted> entry = static_cast<ScenarioServer *>(server.pointer)->getCampaignScenario();
            if (entry.pointer != NULL) {
                ref_ptr<Campaign> campaign(static_cast<CampaignScenario *>(entry.pointer)->m_campaign);
                bool finished = g_playerProfileManager->m_profiles.pointer
                                    ->m_profiles[g_playerProfileManager->m_profiles.pointer->m_current]
                                    .pointer->m_campaignProgressList.getProgress(campaign.pointer)
                                    ->isCompleted();
                g_screenStack->clear(new MainMenuScreen());
                ScreenPanel *screen = campaign.pointer->createMenuScreen(this);
                if (screen != NULL)
                    g_screenStack->push(screen);
                if (!finished) {
                    screen = campaign.pointer->createCampaignScreen(this);
                    if (screen != NULL)
                        g_screenStack->push(screen);
                }
                return;
            }
        }
    }
    if (m_testScenarioFile.m_fileName.m_Length != 0) {
        FilePath pending;
        pending.m_storagePoint = m_testScenarioFile.m_storagePoint;
        pending.m_fileName = m_testScenarioFile.m_fileName;
        m_testScenarioFile.m_fileName.Clear(false);
        m_testScenarioFile.m_storagePoint = StoragePoint::NONE;
        Result result = openScenarioEditor(pending, 0, 1);
        if (!result.failure)
            return;
    }
    g_screenStack->clear(new MainMenuScreen());
}

// 0x62eeb0
// The movie plays as a program mode of its own (MovieProgramMode, number 5).
void Game::enterMovieMode(String movie, std::function<void()> done)
{
    BaseGame::setProgramMode(new MovieProgramMode(draw_system, prog_window, std::move(movie), done));
}

// 0x62efd0
char *Game::vfunc_17()
{
    s_noText = '\0';
    return &s_noText;
}

// 0x62f020
const char *Game::getUnitName(int master)
{
    BaseWorld *gameWorld = world.get();
    if (gameWorld != NULL && g_nullWorldPlayerIndex.m_value != gameWorld->m_localPlayerIndex) {
        WorldPlayer *player = gameWorld->m_players[gameWorld->m_localPlayerIndex].get();
        if (player != NULL && master < player->m_masterObjectCount && master > -1 && player->m_masterObjects != NULL)
            return getStringText(player->m_masterObjects[master]->m_nameStringId);
    }
    return NULL;
}

// 0x62f080
// The number is looked up through a copy of its own (its address goes to
// the tree's Find, 0x59c990, which this file does not see:
// the copy gets the executable's stack cookie).
// A civilization's name: Gaia's for 0, each of the 31 civilizations' own,
// and three more for 32 to 34; -2 (no text) otherwise.
int Game::getCivilizationNameId(int civilization)
{
    if (civilization == 0)
        return 0x2776;
    if (civilization >= 1 && civilization <= 31) {
        int id = civilization;
        return g_civilizations.Find(id)->m_nameId;
    }
    if (civilization == 32)
        return 0x281e;
    if (civilization == 33)
        return 0x281d;
    return civilization == 34 ? 0x281c : -2;
}

// 0x62f130
// A saved game's info read from its file (game/filetypes/gamefiletype.h's
// template; this file is the first that needs it). Same 0.885: the same
// call, tests and stores; only the frame's slots of the two locals differ
// (the found info and the checked result). The call's "differ"
// is 0x5e1390, which this build does not know by its address.
template
Result GameFileType::getFileInfo<SaveGameFileInfo>(const FilePath &path, ref_ptr<SaveGameFileInfo> *info);

// 0x62f2f0
// NumberCommandLineHandler::getNumber (engine/core/commandline.h), kept out
// of line here. 0.923: the executable clears the value text's flag word
// once after the conversion where this build sets and masks it (the
// header's form of the getter, not changed here).
KEPT_OUT_OF_LINE(NumberCommandLineHandler::getNumber);

// 0x62f390
const char *Game::getTechName(int tech)
{
    if (world.get() != NULL && static_cast<World *>(world.get())->m_techTree != NULL)
        return getStringText(static_cast<World *>(world.get())->m_techTree->getNameId(tech));
    return NULL;
}

// 0x62f3d0
HotKeyHandler *Game::getHotKeyHandler()
{
    return m_hotKeyHandler;
}

// 0x62f3e0
// In a game (program modes 1 to 3), the game screen's map view (+0xb08);
// in the scenario editor (4), its screen's map view (+0x348).
int Game::getMapView()
{
    int mode = prog_mode.pointer->m_mode;
    if ((mode == 1 || mode == 3 || mode == 2) && g_gameScreen != NULL)
        return reinterpret_cast<int>(g_gameScreen->m_mapView);
    if (mode == 4) {
        Panel *editor = g_panelSystem->findPanel("Scenario Editor Screen");
        if (editor != NULL)
            return reinterpret_cast<int>(static_cast<TRIBE_Screen_Sed *>(editor)->m_diamondMap);
    }
    return 0;
}

// 0x62f430
// The game's texts by kind (100 to 0x69: the player's resources, ...)
// and number, else the engine's; the texts of kind 0x66 from 0x7f
// to 0x86 are formats of `id2`.
char *Game::getTypedStringWithValue(int type, int id, int id2, char *buffer, int size)
{
    int text;
    *buffer = '\0';
    switch (type) {
    case 100:
        switch (id) {
        case 0:
        case 0xf:
        case 0x10:
        case 0x11:
            return get_string(0x10cd, buffer, size);
        case 1:
            return get_string(0x10ce, buffer, size);
        case 2:
            return get_string(0x10cf, buffer, size);
        case 3:
            return get_string(0x10d0, buffer, size);
        case 4:
            return get_string(0x10de, buffer, size);
        case 9:
            return get_string(0x10db, buffer, size);
        case 0x38:
            return get_string(0x10dd, buffer, size);
        }
        break;
    case 0x65:
        switch (id) {
        case 1:
            return get_string(0x1069, buffer, size);
        case 2:
            return get_string(0x106a, buffer, size);
        case 3:
            return get_string(0x106b, buffer, size);
        case 4:
            return get_string(0x106c, buffer, size);
        }
        break;
    case 0x66:
        switch (id) {
        case 1:
            return get_string(0x1005, buffer, size);
        case 2:
            return get_string(0x1006, buffer, size);
        case 3:
            return get_string(0x1007, buffer, size);
        case 4:
            return get_string(0x1008, buffer, size);
        case 5:
            return get_string(0x1009, buffer, size);
        case 6:
            return get_string(0x100a, buffer, size);
        case 7:
        case 0xb7:
            return get_string(0x100b, buffer, size);
        case 8:
            return get_string(0x100c, buffer, size);
        case 9:
            return get_string(0x100d, buffer, size);
        case 10:
            return get_string(0x100e, buffer, size);
        case 0xb:
        case 0x89:
            return get_string(0x100f, buffer, size);
        case 0xc:
            return get_string(0x1010, buffer, size);
        case 0xd:
            return get_string(0x1011, buffer, size);
        case 0xe:
            return get_string(0x1012, buffer, size);
        case 0xf:
            return get_string(0x1013, buffer, size);
        case 0x10:
            return get_string(0x1014, buffer, size);
        case 0x11:
            return get_string(0x1015, buffer, size);
        case 0x12:
        case 0xaa:
            return get_string(0x1016, buffer, size);
        case 0x13:
            return get_string(0x1017, buffer, size);
        case 0x14:
            return get_string(0x1018, buffer, size);
        case 0x15:
            return get_string(0x9cad, buffer, size);
        case 0x16:
            return get_string(0x101a, buffer, size);
        case 0x17:
            return get_string(0x101b, buffer, size);
        case 0x18:
            return get_string(0x1024, buffer, size);
        default:
            goto done;
        case 0x1c:
            return get_string(0x101c, buffer, size);
        case 0x1d:
            return get_string(0x101d, buffer, size);
        case 0x1e:
            return get_string(0x101e, buffer, size);
        case 0x1f:
            return get_string(0x101f, buffer, size);
        case 0x21:
            return get_string(0x1025, buffer, size);
        case 0x22:
            return get_string(0x1026, buffer, size);
        case 0x23:
            return get_string(0x1027, buffer, size);
        case 0x24:
            return get_string(0x1028, buffer, size);
        case 0x25:
            return get_string(0x1029, buffer, size);
        case 0x26:
            return get_string(0x102a, buffer, size);
        case 0x27:
            return get_string(0x102b, buffer, size);
        case 0x28:
            return get_string(0x9c72, buffer, size);
        case 0x29:
            return get_string(0x9c73, buffer, size);
        case 0x2a:
            return get_string(0x9c74, buffer, size);
        case 0x2b:
            return get_string(0x9c75, buffer, size);
        case 0x2f:
        case 0xa8:
            return get_string(0x1031, buffer, size);
        case 0x30:
            return get_string(0x1033, buffer, size);
        case 0x31:
            return get_string(0x102d, buffer, size);
        case 0x32:
            return get_string(0x102c, buffer, size);
        case 0x33:
            return get_string(0x1030, buffer, size);
        case 0x34:
        case 0xad:
            return get_string(0x1032, buffer, size);
        case 0x35:
            return get_string(40000, buffer, size);
        case 0x36:
            return get_string(0x9c41, buffer, size);
        case 0x37:
            return get_string(0x9c42, buffer, size);
        case 0x38:
            return get_string(0x9c43, buffer, size);
        case 0x39:
            return get_string(0x9c44, buffer, size);
        case 0x3a:
            return get_string(0x9c45, buffer, size);
        case 0x3b:
            return get_string(0x9c46, buffer, size);
        case 0x3c:
            return get_string(0x9c47, buffer, size);
        case 0x47:
            return get_string(0x9c48, buffer, size);
        case 0x48:
            return get_string(0x9c49, buffer, size);
        case 0x49:
            return get_string(0x9c4a, buffer, size);
        case 0x4a:
            return get_string(0x9c4b, buffer, size);
        case 0x4b:
            return get_string(0x9c4c, buffer, size);
        case 0x4c:
            return get_string(0x9c4d, buffer, size);
        case 0x4d:
        case 0x4e:
            return get_string(0x9c4e, buffer, size);
        case 0x4f:
            return get_string(0x102f, buffer, size);
        case 0x50:
            return get_string(0x9c50, buffer, size);
        case 0x51:
            return get_string(0x9c51, buffer, size);
        case 0x52:
            return get_string(0x9c52, buffer, size);
        case 0x53:
            return get_string(0x9c53, buffer, size);
        case 0x54:
            return get_string(0x9c54, buffer, size);
        case 0x55:
            return get_string(0x9c55, buffer, size);
        case 0x56:
            return get_string(0x9c56, buffer, size);
        case 0x57:
            return get_string(0x9c57, buffer, size);
        case 0x58:
            return get_string(0x9c58, buffer, size);
        case 0x5a:
            return get_string(0x30d48, buffer, size);
        case 0x6e:
            return get_string(0x9c77, buffer, size);
        case 0x6f:
            return get_string(0x9c78, buffer, size);
        case 0x70:
            return get_string(0x9c79, buffer, size);
        case 0x72:
            return get_string(0x9c7c, buffer, size);
        case 0x73:
            return get_string(0x9c7d, buffer, size);
        case 0x74:
            return get_string(0x9c7e, buffer, size);
        case 0x75:
            return get_string(0x9c7f, buffer, size);
        case 0x77:
            return get_string(0x9c81, buffer, size);
        case 0x79:
            return get_string(0x9c82, buffer, size);
        case 0x7a:
            return get_string(0x9c83, buffer, size);
        case 0x7b:
            return get_string(0x9c84, buffer, size);
        case 0x7c:
            return get_string(0x9c85, buffer, size);
        case 0x7d:
            return get_string(0x9c86, buffer, size);
        case 0x7e:
            return get_string(0x9c87, buffer, size);
        case 0x7f:
            text = 0x9c88;
            break;
        case 0x80:
            text = 0x9c89;
            break;
        case 0x81:
            text = 0x9c8a;
            break;
        case 0x82:
            text = 0x9c8b;
            break;
        case 0x83:
            text = 0x9c8c;
            break;
        case 0x84:
            text = 0x9c8d;
            break;
        case 0x85:
            text = 0x9c8e;
            break;
        case 0x86:
            text = 0x9c8f;
            break;
        case 0x95:
            return get_string(0x9ca5, buffer, size);
        case 0x96:
            return get_string(0x1034, buffer, size);
        case 0x98:
            return get_string(0x1035, buffer, size);
        case 0x99:
        case 0xac:
            return get_string(0x1036, buffer, size);
        case 0x9b:
            return get_string(0x9ca6, buffer, size);
        case 0x9c:
            return get_string(0x9ca7, buffer, size);
        case 0x9d:
            return get_string(0x9ca8, buffer, size);
        case 0x9e:
            return get_string(0x9ca9, buffer, size);
        case 0x9f:
            return get_string(0x9caa, buffer, size);
        case 0xa0:
            return get_string(0x9cab, buffer, size);
        case 0xa1:
            return get_string(0x9cac, buffer, size);
        case 0xa2:
            return get_string(0x9cae, buffer, size);
        case 0xa3:
            return get_string(0x9caf, buffer, size);
        case 0xa4:
            return get_string(0x9cb0, buffer, size);
        case 0xa6:
            return get_string(0x1020, buffer, size);
        case 0xa7:
            return get_string(0x1022, buffer, size);
        case 0xa9:
            return get_string(0x1021, buffer, size);
        case 0xab:
            return get_string(0x9c4f, buffer, size);
        }
        formatMessage(buffer, getStringText(text), id2);
        buffer[size - 1] = '\0';
        return buffer;
    case 0x67:
        switch (id) {
        case 1:
            switch (id2) {
            case 0:
                return get_string(0xbb9, buffer, size);
            case 1:
                return get_string(0xbba, buffer, size);
            case 2:
                return get_string(0xbbb, buffer, size);
            case 3:
                return get_string(0xbbc, buffer, size);
            case 4:
                return get_string(0xbbd, buffer, size);
            case 0x20:
                return get_string(0xbe6, buffer, size);
            case 0x38:
                return get_string(0xc0b, buffer, size);
            }
            break;
        case 0x65:
            return get_string(0xbbe, buffer, size);
        case 0x66:
            return get_string(0xbbf, buffer, size);
        case 0x67:
            return get_string(0xbc0, buffer, size);
        case 0x68:
            return get_string(0xbc1, buffer, size);
        case 0x69:
            return get_string(0xbc3, buffer, size);
        case 0x6a:
            return get_string(0xbca, buffer, size);
        case 0x6e:
            return get_string(0xc16, buffer, size);
        case 0x6f:
            return get_string(0xc34, buffer, size);
        case 1000:
            return get_string(0xbc2, buffer, size);
        }
        break;
    case 0x68:
        switch (id) {
        case 1:
            return get_string(0x10d4, buffer, size);
        case 2:
            return get_string(0x10d1, buffer, size);
        case 3:
            return get_string(0x10d2, buffer, size);
        case 4:
            return get_string(0x10d3, buffer, size);
        case 5:
            return get_string(0x10d5, buffer, size);
        case 6:
            return get_string(0x10d6, buffer, size);
        case 7:
            return get_string(0x10d7, buffer, size);
        case 8:
            return get_string(0x10d8, buffer, size);
        case 9:
            return get_string(0x10d9, buffer, size);
        case 10:
            return get_string(0x10da, buffer, size);
        case 0xb:
            return get_string(0x10dc, buffer, size);
        }
        break;
    case 0x69:
        get_string(getCivilizationNameId(id), buffer, size);
        break;
    default:
        return BaseGame::getTypedStringWithValue(type, id, id2, buffer, size);
    }
done:
    buffer[size - 1] = '\0';
    return buffer;
}

// 0x630510
// The same for the main views, +0xb04 and +0x344.
int Game::getMainView()
{
    int mode = prog_mode.pointer->m_mode;
    if ((mode == 1 || mode == 3 || mode == 2) && g_gameScreen != NULL)
        return reinterpret_cast<int>(g_gameScreen->m_mainView);
    if (mode == 4) {
        Panel *editor = g_panelSystem->findPanel("Scenario Editor Screen");
        if (editor != NULL)
            return reinterpret_cast<int>(static_cast<TRIBE_Screen_Sed *>(editor)->m_mainView);
    }
    return 0;
}

// 0x630560
int Game::handle_activate(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    BaseGame::handle_activate(window, message, wParam, lParam);
    return 1;
}

// 0x630580
unsigned int formatMessage(char *buffer, const char *format)
{
    return FormatToBuffer(buffer, 0x1000, format, 0, NULL);
}

// 0x6305a0
unsigned int formatMessage(char *buffer, const char *format, FormatArgument a0, FormatArgument a1,
                           FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5,
                           FormatArgument a6, FormatArgument a7, FormatArgument a8, FormatArgument a9,
                           FormatArgument a10, FormatArgument a11, FormatArgument a12, FormatArgument a13,
                           FormatArgument a14)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5, &a6, &a7, &a8, &a9, &a10, &a11, &a12, &a13, &a14};
    return FormatToBuffer(buffer, 0x1000, format, 15, arguments);
}

// 0x630650
unsigned int formatMessage(char *buffer, const char *format, FormatArgument a0, FormatArgument a1)
{
    FormatArgument *arguments[] = {&a0, &a1};
    return FormatToBuffer(buffer, 0x1000, format, 2, arguments);
}

// 0x6306a0
void installGameOptions(CommandLine *commandLine)
{
    commandLine->addCategory(&s_commandLineOptions);
}

// 0x6306c0
Result Game::createScenarioEditor(const FilePath &file, const ref_ptr<ScenarioCreateOptions> &options, int unk1, int unk2)
{
    Result result;
    TRIBE_Screen_Sed *screen = new TRIBE_Screen_Sed(&result, file.m_fileName.Length() != 0 ? file.m_fileName.cString() : NULL, options,
                                          unk1 == 1, unk2 == 1, 0);
    if (result.failure) {
        if (screen != NULL)
            delete screen;
        g_panelSystem->deletePanel("Status Screen");
        return result;
    }
    g_screenStack->push("Scenario Editor Screen");
    g_panelSystem->deletePanel("Scenario Editor Open");
    g_panelSystem->deletePanel("Scenario Editor Menu");
    g_panelSystem->deletePanel("Status Screen");
    if (g_mousePointer != NULL && prog_active != 0 && !IsIconic(prog_window))
        g_mousePointer->centerCursor();
    return result;
}

// 0x630910, 0x62ccc0 (lambda)
// The scenario creation dialog in a parent, on the player's profile's
// options of a new scenario; its OK goes back to the main menu and opens
// the editor on an empty map with the options, a failure shown in a
// message on the screen on top.
void Game::showScenarioCreateDialog(Panel *parent)
{
    PlayerProfiles *profiles = g_playerProfileManager->m_profiles.pointer;
    ref_ptr<ScenarioCreateOptions> options = profiles->m_profiles[profiles->m_current].pointer->m_scenarioCreateOptions;
    new ScenarioCreateDialog(parent, options, [this, parent, options] {
        g_screenStack->show<MainMenuScreen>();
        Result result = createScenarioEditor(FilePath(), ref_ptr<ScenarioCreateOptions>(options), 0, 0);
        if (!result)
            g_screenStack->getTop()->popupOKDialog(result.description().c_str(), NULL, std::function<void()>());
    });
}

// 0x630a90
// Compares at 0.929 (the file's information given
// as a one-element array, lever ag, initialised
// `= {NULL}`, sparing the array's constructor iterator call): the calls, tests and stores are the executable's in
// order; the difference is the frame's slots of the locals. The options
// are passed as a temporary copy, as the executable does (its 0x6306c0
// takes them by reference). Lever dx: the information cleared
// twice as the executable does, 0.929; the content's pointer the
// same way drops it (0.914).
Result Game::openScenarioEditor(const FilePath &file, int unk1, int unk2)
{
    if (file.m_fileName.Length() == 0)
        return Result("", 0, "Empty scenario filename.");
    ref_ptr<GameFileInfo> info[1] = {NULL};
    info[0] = NULL;
    RESULT_CHECK(g_scenarioFileType.pointer->getFileInfo(file, info));
    ref_ptr<ScenarioCreateOptions> options(new ScenarioCreateOptions(NULL));
    ref_ptr<DlcOptions> dlcOptions;
    RESULT_CHECK(info[0].pointer->createDlcOptions(&dlcOptions));
    options.pointer->m_dlcOptions = dlcOptions;
    return createScenarioEditor(file, ref_ptr<ScenarioCreateOptions>(options), unk1, unk2);
}

// What a saved game's start undoes when it fails: the comm handler reset and
// the world deleted, unless dismissed. Class name not known.
class LoadGameGuard {
public:
    LoadGameGuard(Game *game) : m_game(game) {}
    ~LoadGameGuard()
    {
        if (m_game != NULL) {
            m_game->comm_handler->resetForNewGame();
            m_game->deleteWorld();
        }
    }
    void dismiss() { m_game = NULL; }

    Game *m_game;
};

// 0x631060
// A status message (text 1101) shows meanwhile. The game's globals are
// cleared; a game that is on ends (program mode 0) and its world goes. The
// file's packages must make one content (TODO(decomp): that content is
// let go unused). The game options are the header's, or, for a header
// that has none of its own (+0x20), new ones of the content its options
// use, of the kind the extension says; a single player save's options
// become kind 0. They record the game when asked, the comm handler is set
// up with them and the file (keeping its players) and the command log
// starts again. Then a new world loads the file (a recording's kind 2
// says so) and the files are compressed again; cheats are on, the
// statistics' interval follows the game's speed. A plain saved game (kind
// 0) starts its recorded game; a recording explores again what each
// player had seen. The chat goes to everyone, the comm handler's state is
// a started game's, the game's screen is made, and the file is the one a
// restart starts. Any failure resets the comm handler and deletes the
// world.
// 0.940 (ifflip: the header's own options
// first, and the speed's switch read unsigned, as the executable's movzx;
// the options a one-element
// array, lever cs): the calls, their arguments, the tests and the stores match in
// order; the frame differs (its slots lie 4 bytes apart, and the
// executable shares the failures' clean-up where this build repeats it).
Result Game::loadGame(const ref_ptr<SaveGameFileInfo> &file, bool record)
{
    // localizedText(1101), spelled out (startGame says why).
    _itoa_s(0x44d, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    StatusMessage status(text != NULL ? text : "", NULL);
    LoadGameGuard guard(this);
    g_outOfSync = 0;
    g_endedByDesync = 0;
    g_outOfSyncAnnounced = 0;
    g_outOfSyncTime = 0;
    g_outOfSyncTurn = 0;
    g_recordingFailed = 0;
    g_lastAutoSaveTime = 0;
    g_autoSaveCount = 0;
    m_gameEndTimed = 0;
    int mode = prog_mode.pointer->m_mode;
    if (mode == 1 || mode == 3 || mode == 2) {
        setProgramMode(0);
        deleteWorld();
        comm_handler->resetForNewGame();
    }
    ref_ptr<DlcOptions> content;
    RESULT_CHECK(file.pointer->createDlcOptions(&content));
    // Cleared twice, as the executable stores null twice (lever dx,
    // 0.948; the content's pointer the same way drops it).
    ref_ptr<GameOptions> options[1] = {NULL};
    options[0] = NULL;
    SaveGameFileInfo *info = file.pointer;
    if (!info->m_header.m_optionsNotSaved) {
        options[0] = info->m_header.m_gameOptions;
        if (file.pointer->getSaveGameExtension()->isSinglePlayer())
            options[0].pointer->mMultiPlayerKind = 0;
    } else {
        options[0] = new GameOptions(!file.pointer->getSaveGameExtension()->isSinglePlayer(),
                                  info->m_header.m_gameOptions.pointer->getDlcOptions(), NULL);
    }
    options[0].pointer->mRecordGameEnabled = record;
    comm_handler->applyGameOptions(options[0], reinterpret_cast<const ref_ptr<GameFileInfo> &>(file), true);
    comm_handler->m_commandLog.init();
    RESULT_CHECK(createWorld(true));
    Result loaded = world->loadGame(file, file.pointer->getSaveGameExtension()->getSaveFileType() == 2);
    g_rgeFileCompression = true;
    if (loaded.failure)
        return loaded;
    loaded.inspected = true;
    getGameOptions().pointer->mCheatsEnabled = true;
    switch ((unsigned char)getPathSearchLevel()) {
    case 1:
        g_pathSearchLimit = 5000;
        break;
    case 2:
        g_pathSearchLimit = 7500;
        break;
    default:
        g_pathSearchLimit = 2500;
        break;
    }
    if (file.pointer->getSaveGameExtension()->getSaveFileType() == 0) {
        RESULT_CHECK(startRecordedGame());
    } else if (file.pointer->getSaveGameExtension()->getSaveFileType() == 2) {
        for (int i = 1; i < world->m_players.end() - world->m_players.begin(); i++)
            world->m_players[i]->m_visibleMap->markExploredChanged();
    }
    for (unsigned int i = 1; i < 9; i++) {
        g_chat->setDestination(CommPlayerIndexIncludingGaia(i), true);
        g_chat->setOtherDestination(CommPlayerIndexIncludingGaia(i), false);
    }
    comm_handler->startGameState();
    showGameScreen();
    m_currentSavedGame = file;
    guard.dismiss();
    naval_unit_ids.clear();
    return Result();
}

// Whether two players are allies both ways (each holds the other as its
// ally, 0, and each has its flag at +0xf8). Slot 15 expands it each time; a
// function here is not inlined into one so large, so it is a macro.
#define ARE_ALLIED(one, other)                                                                             \
    ((one)->m_alliedVictory && (one)->getRelationWith(other) == 0 && (other)->m_alliedVictory &&                       \
     (other)->getRelationWith(one) == 0)

// 0x631820
// 0.960: the calls, their arguments, the tests and the stores match in
// order. What differs is layout: the executable keeps one stack slot less
// (its copies of the arguments share theirs with the pointers the cases
// keep), walks the objects of 0x72 by pointer, and tests the replay's flag
// through a register; and its ref_ptr<GameOptions> of 0x98 and 0x99 is let
// go out of line (0x430cb0), where this build expands it.
// The number of a notice says what the others are: `player` is the player
// it is about (a world player's index) unless said otherwise; the texts are
// the string table's. Most show nothing without the game's screen. "Viewed"
// is the player the world is seen from (+0x174); a viewed player of the kind
// 2 (+0x35) gets no flares.
void Game::notify(int notice, int player, int a, int b, int c)
{
    char text[0x100];
    char message[0x100];
    if (world == nullptr)
        return;
    switch (notice) {
    case 0x95:
        if (g_gameScreen != NULL)
            g_gameScreen->addChatNotice(getStringText(0xc2f), 1);
        g_gameSoundEffectsManager->cueSound(3, 0, 0);
        break;
    case 0x9a:
        if (g_gameScreen != NULL)
            g_gameScreen->addChatNotice(GetString("IDS_MULTI_SAVE_FAIL"), 1);
        g_gameSoundEffectsManager->cueSound(3, 0, 0);
        break;
    case 0x96:
        // `player` is a number here, none below 0.
        if (player > -1)
            formatMessage(message, getStringText(0xc30), (long)player);
        else {
            formatMessage(message, getStringText(0xc31));
            g_gameSoundEffectsManager->cueSound(3, 0, 0);
        }
        if (g_gameScreen != NULL)
            g_gameScreen->addChatNotice(message, 1);
        break;
    case 0x97:
        if (g_gameScreen != NULL)
            g_gameScreen->addChatNotice(getStringText(0xc32), 1);
        g_gameSoundEffectsManager->cueSound(3, 0, 0);
        break;
    case 0x64:
        // A technology (a) researched; b the object that did.
        if ((a == 0x65 || a == 0x66 || a == 0x67) && g_gameScreen != NULL) {
            if (world->m_localPlayerIndex != player)
                g_gameSoundEffectsManager->cueSound(2, 0, 0);
            formatMessage(message, getStringText(a + 0xb77), world->m_players[player]->getName(0).cString());
            g_gameScreen->addChatNotice(message, 0);
        }
        if (world->m_localPlayerIndex == player && g_gameScreen != NULL) {
            if (a == 0x65 || a == 0x66 || a == 0x67)
                g_gameSoundEffectsManager->cueSound(5, 0, 0);
            else
                g_gameSoundEffectsManager->cueSound(0x1b, 0, 0);
            if (world->m_players[world->m_localPlayerIndex]->m_gameStatus != 2) {
                if (g_registryOptions->getNumberOption(0xb) != 0) {
                    formatMessage(text, "%s", getStringText(0x9125));
                    formatMessage(message, text, getTechName(a));
                    g_chat->addMessage(NULL, message, g_nullCommPlayerIndexIncludingGaia, 1, 0, 0);
                }
                RGE_Static_Object *object = world->getObject(b);
                if (object != NULL && g_gameScreen->m_mapView != NULL)
                    g_gameScreen->m_mapView->markFlare(object, 1);
            }
            g_gameScreen->updateSelection();
        }
        break;
    case 0x66:
    case 0x69:
        // An object (b) of master `a` made (0x66) or trained (0x69).
        if (world->m_localPlayerIndex == player && g_gameScreen != NULL) {
            RGE_Static_Object *object = world->getObject(b);
            if (object != NULL && object->m_master->m_objectClass != 0x32 && object->m_master->m_objectClass != 0x4a3 &&
                object->m_master->m_objectClass != 0x1b && world->m_players[world->m_localPlayerIndex]->m_gameStatus != 2) {
                if (notice == 0x69) {
                    if (g_registryOptions->getNumberOption(0xb) != 0) {
                        short id = object->m_master->m_id;
                        if (id == 0x165 || id == 0x4a4) {
                            formatMessage(text, "%s", getStringText(0x912a));
                            g_chat->addMessage(NULL, text, g_nullCommPlayerIndexIncludingGaia, 1, 0, 0);
                        }
                        else if (id == 0x116) {
                            g_gameSoundEffectsManager->cueSound(0x19, 0, 0);
                            formatMessage(text, "%s", getStringText(0x912b));
                            g_chat->addMessage(NULL, text, g_nullCommPlayerIndexIncludingGaia, 1, 0, 0);
                        }
                        else {
                            formatMessage(text, "%s", getStringText(0x9126));
                            formatMessage(message, text, getUnitName(a));
                            g_chat->addMessage(NULL, message, g_nullCommPlayerIndexIncludingGaia, 1, 0, 0);
                        }
                    }
                }
                else if (notice == 0x66 && g_registryOptions->getNumberOption(0xb) != 0) {
                    formatMessage(text, "%s", getStringText(0x9127));
                    formatMessage(message, text, getUnitName(a));
                    g_chat->addMessage(NULL, message, g_nullCommPlayerIndexIncludingGaia, 1, 0, 0);
                }
                if (g_gameScreen->m_mapView != NULL)
                    g_gameScreen->m_mapView->markFlare(object, 0);
            }
            g_gameScreen->updateSelection();
        }
        break;
    case 0x8a:
        if (g_gameScreen != NULL) {
            g_gameSoundEffectsManager->cueSound(0x2d, 0, 0);
            g_gameScreen->updateSelection();
        }
        break;
    case 0x88:
    case 0x9b: {
        // An object (b) told to its owner, with a text of number `a`.
        RGE_Static_Object *object = world->getObject(b);
        if (world->m_localPlayerIndex == player && g_gameScreen != NULL) {
            g_gameSoundEffectsManager->cueSound(3, 0, 0);
            if (notice == 0x88)
                getTypedStringWithValue(0x67, 0x6e, a, message, 0x100);
            else if (notice == 0x9b)
                getTypedStringWithValue(0x67, 0x6f, a, message, 0x100);
            g_gameScreen->showColoredMessage(1, message, g_paletteRed, g_shadowColor);
            if (object != NULL && g_gameScreen->m_mapView != NULL)
                g_gameScreen->m_mapView->markFlare(object, 1);
        }
        int owner = object->m_owner->m_index;
        world->m_players[owner]->notify(owner, owner, notice, object->m_id, 0, 0);
        break;
    }
    case 0x68: {
        RGE_Static_Object *object = world->getObject(b);
        if (world->m_localPlayerIndex == player && g_gameScreen != NULL) {
            g_gameSoundEffectsManager->cueSound(3, 0, 0);
            getTypedStringWithValue(0x67, 1000, a, message, 0x100);
            g_gameScreen->showColoredMessage(1, message, g_paletteRed, g_shadowColor);
            if (object != NULL && g_gameScreen->m_mapView != NULL)
                g_gameScreen->m_mapView->markFlare(object, 1);
        }
        int owner = object->m_owner->m_index;
        world->m_players[owner]->notify(owner, owner, notice, object->m_id, 0, 0);
        break;
    }
    case 0x6b:
        showPlayerMessage(0xbca, WorldPlayerIndexIncludingGaia(player));
        break;
    case 1:
        showPlayerMessage(0xbbf, WorldPlayerIndexIncludingGaia(player));
        break;
    case 3:
        showPlayerMessage(0xbc3, WorldPlayerIndexIncludingGaia(player));
        break;
    case 2:
        showPlayerMessage(0xbc0, WorldPlayerIndexIncludingGaia(player));
        break;
    case 5:
        // A player resigned (a 0) or disconnected, told once.
        if ((world->m_localPlayerIndex != player || comm_handler->m_commandLog.m_replaying) && g_gameScreen != NULL &&
            player != 0 && !g_playerLeftNoticeShown[player]) {
            g_playerLeftNoticeShown[player] = true;
            g_gameSoundEffectsManager->cueSound(6, 0, 0);
            if (a == 0)
                get_string(0xbc5, text, 0x100);
            else
                get_string(0xbc4, text, 0x100);
            message[0] = '\0';
            formatMessage(message, text, world->m_players[player]->getName(0).cString());
            g_gameScreen->addChatNotice(message, 1);
        }
        break;
    case 9:
        // A player dropped (b, the comm player's index): "resigned", once.
        if (g_gameScreen == NULL)
            break;
        {
            WorldPlayer *dropped = world->m_players[player].get();
            CommPlayer *local = g_commPlayers.getLocalPlayer();
            if (dropped->isViewedPlayer() || local->isLocal())
                break;
            if (b != 0 && !g_commPlayerLeftNoticeShown[b]) {
                g_commPlayerLeftNoticeShown[b] = true;
                g_gameSoundEffectsManager->cueSound(6, 0, 0);
                get_string(0xbc5, text, 0x100);
                formatMessage(message, text, local->getDisplayName(0).getText().cString());
                g_gameScreen->addChatNotice(message, 1);
            }
        }
        // Then as 6.
    case 6:
        // A player defeated, told once.
        if ((world->m_localPlayerIndex != player || comm_handler->m_commandLog.m_replaying) && g_gameScreen != NULL) {
            g_gameSoundEffectsManager->cueSound(6, 0, 0);
            if (player != 0 && !g_playerDefeatedNoticeShown[player]) {
                g_playerDefeatedNoticeShown[player] = true;
                get_string(0xbc6, text, 0x100);
                formatMessage(message, text, world->m_players[player]->getName(0).cString());
                g_gameScreen->addChatNotice(message, 1);
            }
        }
        break;
    case 7:
        // A tribute from `player` to `a` of resource b, c of it.
        if (world->m_localPlayerIndex == a && g_gameScreen != NULL) {
            g_gameSoundEffectsManager->cueSound(4, 0, 0);
            switch (b) {
            case 0:
                get_string(0xbc8, text, 0x100);
                break;
            case 1:
                get_string(0xbc7, text, 0x100);
                break;
            case 3:
                get_string(0xbc1, text, 0x100);
                break;
            default:
                get_string(0xbc9, text, 0x100);
                break;
            }
            formatMessage(message, text, world->m_players[player]->getName(0).cString(), (long)c);
            g_gameScreen->addChatNotice(message, 0);
        }
        else if (world->m_localPlayerIndex == player && g_gameScreen != NULL && comm_handler->m_commandLog.m_replaying) {
            g_gameSoundEffectsManager->cueSound(4, 0, 0);
            switch (b) {
            case 0:
                get_string(0xc2b, text, 0x100);
                break;
            case 1:
                get_string(0xc2a, text, 0x100);
                break;
            case 3:
                get_string(0xc29, text, 0x100);
                break;
            default:
                get_string(0xc2c, text, 0x100);
                break;
            }
            // The amount first, then the name: the executable passes them so
            // (kindscan), the reverse of the live tribute's above.
            formatMessage(message, text, (long)c, world->m_players[a]->getName(0).cString());
            g_gameScreen->addChatNotice(message, 1);
        }
        break;
    case 8:
        // `player`'s market trade with `a` of resource b. A resource other
        // than 0, 1 and 3 leaves the text as it was.
        if (g_gameScreen != NULL)
            g_gameScreen->refreshCountdownClocks();
        if (world->m_localPlayerIndex == a && g_gameScreen != NULL) {
            switch (b) {
            case 0:
                get_string(0xbd2, text, 0x100);
                break;
            case 1:
                get_string(0xbd1, text, 0x100);
                break;
            case 3:
                get_string(0xbd3, text, 0x100);
                break;
            }
            formatMessage(message, text, world->m_players[player]->getName(0).cString());
            g_gameScreen->addChatNotice(message, 0);
        }
        else if (world->m_localPlayerIndex == player && g_gameScreen != NULL && comm_handler->m_commandLog.m_replaying) {
            switch (b) {
            case 0:
                get_string(0xc27, text, 0x100);
                break;
            case 1:
                get_string(0xc26, text, 0x100);
                break;
            case 3:
                get_string(0xc28, text, 0x100);
                break;
            }
            formatMessage(message, text, world->m_players[a]->getName(0).cString());
            g_gameScreen->addChatNotice(message, 0);
        }
        break;
    case 0x94:
        if (g_gameScreen != NULL && world->m_localPlayerIndex != player) {
            g_gameSoundEffectsManager->cueSound(0x32, 0, 0);
            get_string(0xc2e, text, 0x100);
            formatMessage(message, text, world->m_players[player]->getName(0).cString());
            g_gameScreen->addChatNotice(message, 1);
        }
        break;
    case 0x6c:
        // A relic or a ruin (b) taken.
        if (g_gameScreen != NULL) {
            g_gameSoundEffectsManager->cueSound(8, 0, 0);
            if (world->m_localPlayerIndex == player)
                get_string(0xbf2, message, 0x100);
            else {
                get_string(0xbcb, text, 0x100);
                formatMessage(message, text, world->m_players[player]->getName(0).cString());
            }
            g_gameScreen->addChatNotice(message, 1);
            RGE_Static_Object *object = world->getObject(b);
            if (object != NULL) {
                if (world->m_players[world->m_localPlayerIndex]->m_gameStatus != 2 && g_gameScreen->m_mapView != NULL)
                    g_gameScreen->m_mapView->markFlare(object, 1);
                if (static_cast<World *>(world.get())->m_victoryType == 0) {
                    for (int i = 1; i < (int)world->m_players.size(); i++)
                        world->m_players[i]->notify(object->m_owner->m_index, i, 0x6c, object->m_id, 0, 0);
                }
            }
        }
        break;
    case 0x6d: {
        // A wonder (b) built by `player`, a the seconds to victory in tenths.
        if (g_gameScreen == NULL)
            break;
        WorldPlayer *builder = world->m_players[player].get();
        WorldPlayer *viewed = world->m_players[world->m_localPlayerIndex].get();
        g_gameSoundEffectsManager->cueSound(9, 0, 0);
        if (builder == viewed) {
            if (static_cast<World *>(world.get())->m_victoryType == 0) {
                get_string(0xbcc, text, 0x100);
                formatMessage(message, text, (long)(a / 10));
            }
            else
                get_string(0xbee, message, 0x100);
        }
        else if (ARE_ALLIED(builder, viewed)) {
            if (static_cast<World *>(world.get())->m_victoryType == 0) {
                get_string(0xbcd, text, 0x100);
                formatMessage(message, text, builder->getName(0).cString(), (long)(a / 10));
            }
            else {
                get_string(0xbef, text, 0x100);
                formatMessage(message, text, builder->getName(0).cString());
            }
        }
        else if (static_cast<World *>(world.get())->m_victoryType == 0) {
            get_string(0xbce, text, 0x100);
            formatMessage(message, text, builder->getName(0).cString(), (long)(a / 10));
            g_gameScreen->FUN_006c9650(builder->m_index, 1);
        }
        else {
            get_string(0xbef, text, 0x100);
            formatMessage(message, text, builder->getName(0).cString());
        }
        if (static_cast<World *>(world.get())->m_victoryType == 0) {
            for (int i = 1; i < (int)world->m_players.size(); i++)
                world->m_players[i]->notify(builder->m_index, i, 0x6d, 0, 0, 0);
        }
        g_gameScreen->addChatNotice(message, 1);
        g_gameScreen->refreshCountdownClocks();
        if (world->m_players[world->m_localPlayerIndex]->m_gameStatus != 2) {
            RGE_Static_Object *object = world->getObject(b);
            if (object != NULL && g_gameScreen->m_mapView != NULL)
                g_gameScreen->m_mapView->markFlare(object, 1);
        }
        break;
    }
    case 0x6e: {
        // A wonder (b) destroyed.
        if (g_gameScreen == NULL || static_cast<World *>(world.get())->m_victoryType != 0)
            break;
        g_gameSoundEffectsManager->cueSound(10, 0, 0);
        WorldPlayer *builder = world->m_players[player].get();
        WorldPlayer *viewed = world->m_players[world->m_localPlayerIndex].get();
        if (builder == viewed)
            get_string(0xbcf, message, 0x100);
        else if (ARE_ALLIED(builder, viewed)) {
            get_string(0xbd0, text, 0x100);
            formatMessage(message, text, builder->getName(0).cString());
        }
        else {
            get_string(0xbd0, text, 0x100);
            formatMessage(message, text, builder->getName(0).cString());
        }
        for (int i = 1; i < (int)world->m_players.size(); i++)
            world->m_players[i]->notify(builder->m_index, i, 0x6e, 0, 0, 0);
        g_gameScreen->addChatNotice(message, 1);
        g_gameScreen->refreshCountdownClocks();
        if (world->m_players[world->m_localPlayerIndex]->m_gameStatus != 2) {
            RGE_Static_Object *object = world->getObject(b);
            if (object != NULL && g_gameScreen->m_mapView != NULL)
                g_gameScreen->m_mapView->markFlare(object, 1);
        }
        break;
    }
    case 0x8d:
    case 0x8e: {
        if (g_gameScreen == NULL)
            break;
        WorldPlayer *other = world->m_players[player].get();
        WorldPlayer *viewed = world->m_players[world->m_localPlayerIndex].get();
        if (other == viewed || ARE_ALLIED(other, viewed))
            break;
        g_gameSoundEffectsManager->cueSound(0xb, 0, 0);
        formatMessage(message, get_string(0xc20, text, 0x100), (long)(a / 10));
        g_gameScreen->addChatNotice(message, 1);
        break;
    }
    case 0x8f:
    case 0x90:
        if (g_gameScreen == NULL)
            break;
        g_gameSoundEffectsManager->cueSound(0xb, 0, 0);
        formatMessage(message, get_string(0xc24, text, 0x100), (long)(a / 10));
        g_gameScreen->addChatNotice(message, 1);
        break;
    case 0x72:
        // All the relics held by `player`, a the seconds to victory in
        // tenths.
        if (g_gameScreen != NULL) {
            g_gameSoundEffectsManager->cueSound(0xb, 0, 0);
            WorldPlayer *holder = world->m_players[player].get();
            WorldPlayer *viewed = world->m_players[world->m_localPlayerIndex].get();
            if (static_cast<World *>(world.get())->m_victoryType == 0) {
                if (holder == viewed)
                    formatMessage(message, get_string(0xbd4, text, 0x100), (long)(a / 10));
                else if (ARE_ALLIED(holder, viewed))
                    formatMessage(message, get_string(0xbd4, text, 0x100), (long)(a / 10));
                else
                    formatMessage(message, get_string(0xbd5, text, 0x100), (long)(a / 10));
            }
            else
                formatMessage(message, get_string(0xbf0, text, 0x100));
            g_gameScreen->addChatNotice(message, 1);
            g_gameScreen->refreshCountdownClocks();
            for (int i = 1; i < (int)world->m_players.size(); i++)
                world->m_players[i]->notify(holder->m_index, i, 0x72, 0, 0, 0);
            if (static_cast<World *>(world.get())->m_victoryType == 0) {
                for (int i = 1; i < (int)world->m_players.size(); i++) {
                    RGE_Player_Object_List *list = world->m_players[i]->m_objects;
                    RGE_Static_Object **objects = list->m_list;
                    int count = list->m_count;
                    for (int j = 0; j < count; j++) {
                        RGE_Static_Object *object = objects[j];
                        if (object->m_master->m_id == 0x68 &&
                            static_cast<TRIBE_Building_Object *>(object)->m_relicCount > 0) {
                            for (int k = 1; k < (int)world->m_players.size(); k++)
                                world->m_players[k]->createObject(0xc9, object->m_x, object->m_y, object->m_z, 0);
                        }
                    }
                }
            }
        }
        break;
    case 0x73:
        // The relics no longer all held: the objects of master 0xc9 go.
        if (g_gameScreen != NULL && static_cast<World *>(world.get())->m_victoryType == 0) {
            g_gameSoundEffectsManager->cueSound(0xc, 0, 0);
            WorldPlayer *holder = world->m_players[player].get();
            get_string(0xbd6, message, 0x100);
            g_gameScreen->addChatNotice(message, 1);
            g_gameScreen->refreshCountdownClocks();
            for (int i = 1; i < (int)world->m_players.size(); i++)
                world->m_players[i]->notify(holder->m_index, i, 0x73, 0, 0, 0);
            for (int i = 1; i < (int)world->m_players.size(); i++) {
                RGE_Player_Object_List *list = world->m_players[i]->m_objects;
                RGE_Static_Object **objects = list->m_list;
                int count = list->m_count;
                for (int j = 0; j < count; j++) {
                    if (objects[j]->m_master->m_id == 0xc9)
                        objects[j]->kill();
                }
                list = world->m_players[i]->m_sleepingObjects;
                objects = list->m_list;
                for (int j = list->m_count - 1; j >= 0; j--) {
                    RGE_Static_Object *object = objects[j];
                    if (object->m_master->m_id == 0xc9)
                        object->kill();
                }
            }
        }
        break;
    case 0x92:
    case 0x93: {
        if (g_gameScreen == NULL)
            break;
        WorldPlayer *other = world->m_players[player].get();
        WorldPlayer *viewed = world->m_players[world->m_localPlayerIndex].get();
        if (other == viewed || ARE_ALLIED(other, viewed))
            break;
        g_gameSoundEffectsManager->cueSound(0xb, 0, 0);
        formatMessage(message, get_string(0xc25, text, 0x100), (long)(a / 10));
        g_gameScreen->addChatNotice(message, 1);
        break;
    }
    case 0x74:
        // The ruins all held by `player`, a the seconds to victory in tenths.
        if (g_gameScreen != NULL) {
            g_gameSoundEffectsManager->cueSound(0xb, 0, 0);
            WorldPlayer *holder = world->m_players[player].get();
            WorldPlayer *viewed = world->m_players[world->m_localPlayerIndex].get();
            if (static_cast<World *>(world.get())->m_victoryType == 0) {
                if (holder == viewed || ARE_ALLIED(holder, viewed))
                    formatMessage(message, get_string(0xbd9, text, 0x100), (long)(a / 10));
                else
                    formatMessage(message, get_string(0xbda, text, 0x100), (long)(a / 10));
            }
            else
                formatMessage(message, get_string(0xbf1, text, 0x100), (long)(a / 10));
            g_gameScreen->addChatNotice(message, 1);
            g_gameScreen->refreshCountdownClocks();
            for (int i = 1; i < (int)world->m_players.size(); i++)
                world->m_players[i]->notify(holder->m_index, i, 0x74, 0, 0, 0);
        }
        break;
    case 0x75:
        if (g_gameScreen != NULL && static_cast<World *>(world.get())->m_victoryType == 0) {
            g_gameSoundEffectsManager->cueSound(0xc, 0, 0);
            get_string(0xbdb, message, 0x100);
            g_gameScreen->addChatNotice(message, 1);
            g_gameScreen->refreshCountdownClocks();
        }
        break;
    case 0x76:
        showPlayerMessage(0xbe7, WorldPlayerIndexIncludingGaia(player));
        break;
    case 0x77:
        if (world->m_localPlayerIndex == player && g_gameScreen != NULL) {
            g_gameSoundEffectsManager->cueSound(3, 0, 0);
            if (a == 1)
                get_string(0xc0f, message, 0x100);
            else if (a == 2)
                get_string(0xc0e, message, 0x100);
            else
                get_string(0xbe8, message, 0x100);
            g_gameScreen->showColoredMessage(1, message, g_paletteRed, g_shadowColor);
        }
        break;
    case 0x78:
        showPlayerMessage(0xbe9, WorldPlayerIndexIncludingGaia(player));
        break;
    case 0x79:
        showPlayerMessage(0xbea, WorldPlayerIndexIncludingGaia(player));
        break;
    case 0x7a:
        showPlayerMessage(0xbeb, WorldPlayerIndexIncludingGaia(player));
        break;
    case 0x7b:
        // An object (b) of the viewed player (a) under attack.
        if (g_gameScreen != NULL && world->m_localPlayerIndex == a) {
            g_gameSoundEffectsManager->cueSound(0xe, 0, 0);
            if (world->m_players[world->m_localPlayerIndex]->m_gameStatus != 2) {
                RGE_Static_Object *object = world->getObject(b);
                if (object != NULL) {
                    TRIBE_Diamond_Map_View *mapView = reinterpret_cast<TRIBE_Diamond_Map_View *>(getMapView());
                    if (mapView != NULL)
                        mapView->markFlare(object, 1);
                }
            }
        }
        break;
    case 0x89:
        if (g_gameScreen != NULL && world->m_localPlayerIndex == a) {
            g_gameSoundEffectsManager->cueSound(0xd, 0, 0);
            if (world->m_players[world->m_localPlayerIndex]->m_gameStatus != 2) {
                TRIBE_Diamond_Map_View *mapView = reinterpret_cast<TRIBE_Diamond_Map_View *>(getMapView());
                if (mapView != NULL) {
                    RGE_Static_Object *object = world->getObject(b);
                    if (object != NULL)
                        mapView->markFlare(object, 1);
                }
            }
        }
        break;
    case 0x8b:
        if (g_gameScreen != NULL && !g_isGeneratingMap &&
            world->m_players[player]->isEnemy(WorldPlayerIndexIncludingGaia(world->m_localPlayerIndex))) {
            g_gameSoundEffectsManager->cueSound(0x30, 0, 0);
            g_gameScreen->addChatNotice(getStringText(0xc1b), 1);
        }
        break;
    case 0x91:
        if (g_gameScreen != NULL && world->m_players[player]->isEnemy(WorldPlayerIndexIncludingGaia(world->m_localPlayerIndex))) {
            g_gameSoundEffectsManager->cueSound(0x30, 0, 0);
            g_gameScreen->addChatNotice(getStringText(0x912e), 1);
        }
        break;
    case 0x82:
    case 0x83: {
        if (g_gameScreen == NULL)
            break;
        WorldPlayer *other = world->m_players[player].get();
        WorldPlayer *viewed = world->m_players[world->m_localPlayerIndex].get();
        if (other == viewed || ARE_ALLIED(other, viewed))
            break;
        g_gameSoundEffectsManager->cueSound(0xb, 0, 0);
        formatMessage(message, getStringText(0xc21), other->getName(0).cString(), (long)(a / 10));
        g_gameScreen->addChatNotice(message, 1);
        break;
    }
    case 0x85:
        if (b == 2)
            showPlayerMessage(0xc0b, WorldPlayerIndexIncludingGaia(player));
        else
            showPlayerMessage(0xc11, WorldPlayerIndexIncludingGaia(player));
        break;
    case 0x86:
        showPlayerMessage(0xc12, WorldPlayerIndexIncludingGaia(player));
        break;
    case 0x84:
        showPlayerMessage(0xc10, WorldPlayerIndexIncludingGaia(player));
        break;
    case 0x7c:
    case 0x7d:
        // A resource (a, an attribute) running short of the viewed player:
        // its warning on (0x7c) or off (0x7d).
        if (world->m_localPlayerIndex == player) {
            int resource;
            int id;
            switch (a) {
            case 4:
                resource = 0;
                id = 0xc03;
                break;
            case 0x20:
                resource = 1;
                id = 0xc04;
                break;
            case 0:
                resource = 2;
                id = 0xc05;
                break;
            case 1:
                resource = 3;
                id = 0xc06;
                break;
            case 2:
                resource = 4;
                id = 0xc07;
                break;
            case 3:
                resource = 5;
                id = 0xc08;
                break;
            case 0x38:
                resource = 6;
                id = 0xc09;
                break;
            default:
                return;
            }
            if (notice == 0x7c) {
                if (m_resourceWarningCounts[resource] == 0) {
                    if (resource == 0 || resource == 1)
                        g_gameSoundEffectsManager->cueSound(0x24, 0, 0);
                    else
                        g_gameSoundEffectsManager->cueSound(0x12, 0, 0);
                    if (g_gameScreen != NULL) {
                        get_string(id, message, 0x100);
                        g_gameScreen->showColoredMessage(1, message, g_paletteRed, g_shadowColor);
                        if (g_inventoryPanel != NULL)
                            g_inventoryPanel->setResourceBlink(resource, 1);
                    }
                }
                m_resourceWarningCounts[resource]++;
                m_resourceWarningTimes[resource] = TimeSystem::GetMilliseconds();
            }
            else {
                if (m_resourceWarningCounts[resource] != 0 && --m_resourceWarningCounts[resource] == 0 && g_inventoryPanel != NULL)
                    g_inventoryPanel->setResourceBlink(resource, 0);
                m_resourceWarningTimes[resource] = TimeSystem::GetMilliseconds();
            }
        }
        break;
    case 0x7e:
        if (world->m_localPlayerIndex == player && g_gameScreen != NULL) {
            g_gameSoundEffectsManager->cueSound(3, 0, 0);
            getTypedStringWithValue(0x67, 1, 1, message, 0x100);
            g_gameScreen->showColoredMessage(1, message, g_paletteRed, g_shadowColor);
        }
        break;
    case 0x8c:
        if (world->m_localPlayerIndex == player && g_gameScreen != NULL) {
            g_gameSoundEffectsManager->cueSound(0x2e, 0, 0);
            if (g_registryOptions->getNumberOption(0xb) != 0)
                g_chat->addMessage(NULL, getStringText(0x912c), g_nullCommPlayerIndexIncludingGaia, 1, 0, 0);
            RGE_Static_Object *object = world->getObject(a);
            if (object != NULL && g_gameScreen->m_mapView != NULL)
                g_gameScreen->m_mapView->markFlare(object, 1);
        }
        break;
    case 0x98: {
        // A relic (a) picked up by `player`, in the game mode 10.
        int mode = getGameOptions().pointer->mGameMode;
        if (mode == 10) {
            g_gameSoundEffectsManager->cueSound(0x2e, 0, 0);
            if (world->m_localPlayerIndex == player)
                getKeyText("RELIC_CAPTURED_YOU", message, 0x100);
            else {
                getKeyText("RELIC_CAPTURED_OTHER", text, 0x100);
                formatMessage(message, text, world->m_players[player]->getName(0).cString());
            }
            g_gameScreen->addChatNotice(message, 1);
            RGE_Static_Object *object = world->getObject(a);
            if (object != NULL) {
                if (world->m_players[world->m_localPlayerIndex]->m_gameStatus != 2 && g_gameScreen->m_mapView != NULL)
                    g_gameScreen->m_mapView->markFlare(object, 1);
                for (int i = 1; i < (int)world->m_players.size(); i++)
                    object->exploreTerrain(world->m_players[i].get(), 0, -1, 0);
            }
        }
        break;
    }
    case 0x99: {
        // A relic (a) dropped by `player`, in the game mode 10.
        bool shown = getGameOptions().pointer->mGameMode == 10 && g_gameScreen != NULL;
        if (shown) {
            g_gameSoundEffectsManager->cueSound(0x2e, 0, 0);
            if (world->m_localPlayerIndex == player)
                getKeyText("RELIC_DROPPED_YOU", message, 0x100);
            else {
                getKeyText("RELIC_DROPPED_OTHER", text, 0x100);
                formatMessage(message, text, world->m_players[player]->getName(0).cString());
            }
            g_gameScreen->addChatNotice(message, 1);
            RGE_Static_Object *object = world->getObject(a);
            if (object != NULL) {
                if (world->m_players[world->m_localPlayerIndex]->m_gameStatus != 2 && g_gameScreen->m_mapView != NULL)
                    g_gameScreen->m_mapView->markFlare(object, 1);
                for (int i = 1; i < (int)world->m_players.size(); i++)
                    object->exploreTerrain(world->m_players[i].get(), 0, -1, 0);
            }
        }
        break;
    }
    case 0x7f:
        if (world->m_localPlayerIndex == player && g_gameScreen != NULL) {
            g_gameSoundEffectsManager->cueSound(0x19, 0, 0);
            if (world->m_players[world->m_localPlayerIndex]->m_gameStatus != 2) {
                if (g_registryOptions->getNumberOption(0xb) != 0)
                    g_chat->addMessage(NULL, getStringText(0x912a), g_nullCommPlayerIndexIncludingGaia, 1, 0, 0);
                RGE_Static_Object *object = world->getObject(a);
                if (object != NULL && g_gameScreen->m_mapView != NULL)
                    g_gameScreen->m_mapView->markFlare(object, 1);
            }
        }
        break;
    case 0x80:
        // An attribute (`player`) changed; 3 shows four of them.
        if (g_gameScreen != NULL) {
            if (player == 3) {
                g_gameScreen->refreshMarketButtons(1);
                g_gameScreen->refreshMarketButtons(0);
                g_gameScreen->refreshMarketButtons(2);
                g_gameScreen->refreshMarketButtons(0x38);
            }
            else
                g_gameScreen->refreshMarketButtons(player);
        }
        break;
    case 0x81:
        showPlayerMessage(0xbf7, WorldPlayerIndexIncludingGaia(player));
        break;
    case 0x87:
        showPlayerMessage(0xc15, WorldPlayerIndexIncludingGaia(player));
        break;
    }
}

// 0x634270
// A line of chat: the open chat dialog ("Send Message Dialog") and vote
// dialog ("Vote System Dialog") told of it; on the game's screen, the
// chat's sound (2) for a line that is not a notice, and the line shown.
void Game::onChatMessage(const ChatMessage &message)
{
    Panel *dialog = g_panelSystem->findPanel("Send Message Dialog");
    if (dialog != NULL)
        static_cast<TribeSendMessageDialog *>(dialog)->addChatLine(message.m_line);
    dialog = g_panelSystem->findPanel("Vote System Dialog");
    if (dialog != NULL)
        static_cast<VoteDialog *>(dialog)->onChatLineAdded(message.m_line);
    if (g_gameScreen != NULL) {
        if (!message.m_notice)
            g_gameSoundEffectsManager->cueSound(2, 0, 0);
        g_gameScreen->showChatLine(message.m_line);
    }
}

// 0x6342f0, 0x62cc10 (lambda)
// What the comm handler's notice does: on the main thread, a game that is
// still there ends as one the connection lost (0x62eac0), and a message
// (text 0x25f6) shows on the top screen.
void Game::onSavedForRestore()
{
    QueueMainThreadCall([] {
        if (g_game != NULL) {
            g_game->returnToMenus();
            _itoa_s(0x25f6, DAT_00ada368, 100, 10);
            const char *text = g_localization->GetString(DAT_00ada368);
            g_screenStack->getTop()->popupOKDialog(text != NULL ? text : "", NULL, std::function<void()>());
        }
    });
}

// 0x6344e0
// 0.966 (the screen read into a local before the
// flag's store, as the executable does, lever l): the same calls and tests;
// the executable passes the player to sendOutOfSync as a one-int class built
// on the stack (lever w, tcommand.cpp's signature: not changed here).
// Five seconds after the comm handler's message 0x17a7: done once (0xaf2c60);
// the game's screen shows the notice 0x96b, and the host sends the
// command 0x867 of its viewed player with the message's value.
void Game::announceOutOfSync()
{
    GameScreen *screen = g_gameScreen;
    g_outOfSyncAnnounced = 1;
    if (screen != NULL)
        screen->addChatNotice(getStringText(0x96b), 0);
    if (comm_handler->IsHost())
        world->m_commands->sendOutOfSync(WorldPlayerIndexIncludingGaia(getViewedPlayer()->m_index), g_outOfSyncTurn);
}

// The text of a key of the string tables, "" when there is none. Inline: the
// executable expands it where it is used.
inline const char *localizedText(const char *key)
{
    const char *text = g_localization->GetString(key);
    return text != NULL ? text : "";
}

// The text of a string by number, "" when there is none. Inline: the
// executable expands it where it is used (the number is written as text into
// the shared buffer first).
inline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    return localizedText(DAT_00ada368);
}

// localizedText(int) once more, for the restart's message: a second use
// of that inline function makes this compiler stop expanding it in
// Game::update, where the executable expands it (TODO(decomp): the
// original is perhaps a macro, expanded at each use).
inline const char *localizedTextOfRestart(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    return localizedText(DAT_00ada368);
}

// 0x634380
// A player who dropped out, while there is a world: when it was this
// computer's player and it was dropped or left (reasons 0 and 1), the
// viewed player loses and the top screen says so (text 0x25c9); else, in
// a game being played (the comm handler's state 6) not yet ended
// (0xaef010), the dropped player's place in the world resigns (slot 51),
// whether it was dropped or left passed on.
void Game::onPlayerDropped(const CommPlayerDroppedMessage &message)
{
    if (world.get() != NULL) {
        bool droppedOrLeft = message.m_reason == 0 || message.m_reason == 1;
        if (message.m_wasLocal && droppedOrLeft && world->m_localPlayerIndex != g_nullWorldPlayerIndex.m_value
            && (unsigned int)world->m_localPlayerIndex < 9) {
            world->m_players[world->m_localPlayerIndex].get()->lose();
            // The number written as text where the argument is made, after
            // the empty function: localizedText(int) expanded by hand (one
            // more use of it stops its expansion in Game::update).
            g_screenStack->getTop()->popupOKDialog(
                (_itoa_s(0x25c9, DAT_00ada368, 100, 10), localizedText(DAT_00ada368)), NULL, std::function<void()>());
        } else if (comm_handler->getState() == 6 && g_outOfSync == 0) {
            WorldPlayerIndexIncludingGaia index = message.m_player->getWorldPlayerIndex();
            if (g_nullWorldPlayerIndex.m_value != index.m_value)
                world->m_players[index.m_value].get()->sendResign(message.m_player->getIndexIncludingGaia(),
                                                                    droppedOrLeft);
        }
    }
}

// 0x634550
// A line typed in a game, for a player who must exist: what it does as a
// command the hooks take, or as a cheat; 1 if it was one of them (it is then
// not said as chat). Each cheat is compared in the encoding of 0x540830, so
// that the executable's strings don't show them, except for the three names
// at the end and "I DON'T EXIST". A cheat is sent as a command, so that all
// the players' games do it (World::sendCheat; the player who typed it is not
// passed on: it is the world's own). Each is in plain above its string.
// 0.973: the tests and calls match in order; the executable joins the returns
// of 1 into one place, and keeps flag words for the options' temporaries in
// the last two tests (layout only).
int Game::tryCommandOrCheat(WorldPlayerIndexIncludingGaia player, const char *text)
{
    if (text == NULL || player.m_value >= world->m_players.size())
        return 0;
    String command(text);
    if (command.Length() != 0 && askHooksAboutCommand(command))
        return 1;
    char upper[256];
    char encoded[512];
    CopyText(upper, text);
    _mbsupr((unsigned char *)upper);
    encodeCheatText(upper, encoded, 0x200);
    bool cheats = getGameOptions().pointer->mCheatsEnabled;
    if (cheats) {
        // I R WINNER
        if (strcmp(encoded, "#L %% 43#LdWdWAm%%") == 0 && getGameOptions().pointer->mMultiPlayerKind == 0) {
            static_cast<World *>(world.get())->sendCheat(0x72);
            return 1;
        }
        if (getGameOptions().pointer->mMultiPlayerKind == 0) {
            // BLACK DEATH
            if (strcmp(encoded, "*_+!hx3CcW ?>Amhx ^@)") == 0) {
                static_cast<World *>(world.get())->sendCheat(0x69);
                return 1;
            }
            // TORPEDO1 to TORPEDO8
            if (strcmp(encoded, " ^%^%%w>Am?>%^1") == 0) {
                static_cast<World *>(world.get())->sendCheat(0x6a);
                return 1;
            }
            if (strcmp(encoded, " ^%^%%w>Am?>%^2") == 0) {
                static_cast<World *>(world.get())->sendCheat(0x6b);
                return 1;
            }
            if (strcmp(encoded, " ^%^%%w>Am?>%^3") == 0) {
                static_cast<World *>(world.get())->sendCheat(0x6c);
                return 1;
            }
            if (strcmp(encoded, " ^%^%%w>Am?>%^4") == 0) {
                static_cast<World *>(world.get())->sendCheat(0x6d);
                return 1;
            }
            if (strcmp(encoded, " ^%^%%w>Am?>%^5") == 0) {
                static_cast<World *>(world.get())->sendCheat(0x6e);
                return 1;
            }
            if (strcmp(encoded, " ^%^%%w>Am?>%^6") == 0) {
                static_cast<World *>(world.get())->sendCheat(0x6f);
                return 1;
            }
            if (strcmp(encoded, " ^%^%%w>Am?>%^7") == 0) {
                static_cast<World *>(world.get())->sendCheat(0x70);
                return 1;
            }
            if (strcmp(encoded, " ^%^%%w>Am?>%^8") == 0) {
                static_cast<World *>(world.get())->sendCheat(0x71);
                return 1;
            }
        }
        // TO SMITHEREENS
        if (strcmp(encoded, " ^%^ 1$%c#L ^@)Am%%AmAmdW1$") == 0) {
            static_cast<World *>(world.get())->sendCheat(0x7c);
            return 1;
        }
        // HOW DO YOU TURN THIS ON
        if (strcmp(encoded, "@)%^43 ?>%^ ::%^_j  ^_j%%dW  ^@)#L1$ %^dW") == 0) {
            static_cast<World *>(world.get())->sendCheat(0x7a);
            return 1;
        }
        // I LOVE THE MONKEY HEAD
        if (strcmp(encoded, "#L +!%^&TAm  ^@)Am %c%^dWcWAm:: @)Amhx?>") == 0) {
            static_cast<World *>(world.get())->sendCheat(0x7b);
            return 1;
        }
        // WIMPYWIMPYWIMPY
        if (strcmp(encoded, "43#L%cw>::43#L%cw>::43#L%cw>::") == 0) {
            static_cast<World *>(world.get())->sendCheat(0x73);
            return 1;
        }
        // RESIGN
        if (strcmp(encoded, "%%Am1$#L1ZdW") == 0) {
            static_cast<World *>(world.get())->sendCheat(0x74);
            return 1;
        }
        // NATURAL WONDERS
        if (strcmp(encoded, "dWhx ^_j%%hx+! 43%^dW?>Am%%1$") == 0) {
            static_cast<World *>(world.get())->sendCheat(100);
            return 1;
        }
        // CHEESE STEAK JIMMY'S
        if (strcmp(encoded, "3C@)AmAm1$Am 1$ ^AmhxcW }{#L%c%c::'1$") == 0) {
            static_cast<World *>(world.get())->sendCheat(0x66);
            return 1;
        }
        // ROBIN HOOD
        if (strcmp(encoded, "%%%^*_#LdW @)%^%^?>") == 0) {
            static_cast<World *>(world.get())->sendCheat(0x67);
            return 1;
        }
        // LUMBERJACK
        if (strcmp(encoded, "+!_j%c*_Am%%}{hx3CcW") == 0) {
            static_cast<World *>(world.get())->sendCheat(0x65);
            return 1;
        }
        // ROCK ON
        if (strcmp(encoded, "%%%^3CcW %^dW") == 0) {
            static_cast<World *>(world.get())->sendCheat(0x68);
            return 1;
        }
        // AEGIS
        if (strcmp(encoded, "hxAm1Z#L1$") == 0) {
            static_cast<World *>(world.get())->sendCheat(0x77);
            return 1;
        }
        // MARCO
        if (strcmp(encoded, "%chx%%3C%^") == 0) {
            static_cast<World *>(world.get())->sendCheat(0x75);
            return 1;
        }
        // POLO
        if (strcmp(encoded, "w>%^+!%^") == 0) {
            static_cast<World *>(world.get())->sendCheat(0x76);
            return 1;
        }
        // FURIOUS THE MONKEY BOY
        if (strcmp(encoded, "Jm_j%%#L%^_j1$  ^@)Am %c%^dWcWAm:: *_%^::") == 0) {
            static_cast<World *>(world.get())->sendCheat(0x7d);
            return 1;
        }
        // WOOF WOOF
        if (strcmp(encoded, "43%^%^Jm 43%^%^Jm") == 0) {
            static_cast<World *>(world.get())->sendCheat(0x7e);
            return 1;
        }
        if (getGameOptions().pointer->mrefDlcOptions.pointer->m_dataSet.pointer->hasCompatiblePackage(6)
            && strcmp(upper, "I DON'T EXIST") == 0) {
            static_cast<World *>(world.get())->sendCheat(0x7f);
            return 1;
        }
        // ALPACA SIMULATOR
        if (getGameOptions().pointer->mrefDlcOptions.pointer->m_dataSet.pointer->hasCompatiblePackage(5)
            && strcmp(encoded, "hx+!w>hx3Chx 1$#L%c_j+!hx ^%^%%") == 0) {
            static_cast<World *>(world.get())->sendCheat(0x80);
            return 1;
        }
        if (strcmp(upper, "NINJACONNOR") == 0 || strcmp(upper, "NINJALUI") == 0 || strcmp(upper, "ROWSHEP") == 0) {
            for (int i = 10; i != 0; i--) {
                static_cast<World *>(world.get())->sendCheat(0x66);
                static_cast<World *>(world.get())->sendCheat(0x65);
                static_cast<World *>(world.get())->sendCheat(0x67);
                static_cast<World *>(world.get())->sendCheat(0x68);
            }
            return 1;
        }
    }
    return 0;
}

// 0x6350c0
// TODO(decomp): the game options' data set's extensions are copied and the
// copy let go unused. 0.912 (the options
// a one-element array, lever cs): the calls, tests and stores match in order;
// the frame's slots differ (the options, the seed and the temporaries lie
// elsewhere).
void Game::restartGame()
{
    timeGameEnd();
    m_gameEndTimed = 0;
    deleteWorld();
    ref_ptr<GameOptions> options[1] = {comm_handler->getGameOptions()};
    comm_handler->resetForNewGame();
    setProgramMode(0);
    DataSetFileExtensions extensions = options[0].pointer->mrefDlcOptions.pointer->m_dataSet.pointer->m_extensions;
    Result result;
    if (m_currentSavedGame.pointer != NULL) {
        result = loadGame(m_currentSavedGame, false);
    } else {
        int seed = 0;
        if (options[0].pointer->isRandomMapMode() && options[0].pointer->mGameMode != 5) {
            seed = getRandomSeedGame();
            setRandomSeedGame(getSavedRandomSeedGame());
        }
        comm_handler->applyGameOptions(options[0], ref_ptr<GameFileInfo>(), true);
        result = startGame();
        if (options[0].pointer->isRandomMapMode() && options[0].pointer->mGameMode != 5)
            setRandomSeedGame(seed);
    }
    if (!result) {
        MainMenuScreen *menu = new MainMenuScreen();
        g_screenStack->clear(menu);
        String text("%s\n%s", localizedTextOfRestart(0x961), result.description().c_str());
        menu->popupOKDialog(text.cString(), NULL, std::function<void()>());
    }
}

// 0x635520
// A saved game the players agreed on, restored (the game setup screen's
// start of a restored game): the comm handler's state that of a started
// game, the game's globals cleared, a game that is on ended (program mode
// 0), its world's game let go and the game's screen deleted. A status
// message (text 1101) shows meanwhile. A new world loads the file (not as
// a recording) and the files are compressed again; the statistics'
// interval follows the game's speed, the game's two sets of flags per
// player (+0x750, +0x759) and the three of the globals are cleared. This
// computer's player must be one of the file's options' players ("Logged in
// player was not part of original game!"); the game is then seen from its
// place in the world (the first without one), its recorded game started
// and its screen made.
// 0.951 (the local player a one-element
// array, lever ag): the calls, their arguments, the tests and the stores match in
// order (the frame aside). The executable clears the two sets of flags as
// a word, a word and a byte each, interleaved: a loop over both, which
// this build keeps a loop (two memsets join the 18 bytes into
// one store and a half, 0.832, a std::array assignment makes a movq); it
// releases the failures' and the successes' results apart where this
// build shares the release, and makes the last Result() in place (layout
// only).
Result Game::restoreGame(const ref_ptr<GameFileInfo> &file)
{
    comm_handler->startGameState();
    g_outOfSync = 0;
    g_endedByDesync = 0;
    g_outOfSyncAnnounced = 0;
    g_outOfSyncTime = 0;
    g_outOfSyncTurn = 0;
    g_recordingFailed = 0;
    g_lastAutoSaveTime = 0;
    g_autoSaveCount = 0;
    int mode = prog_mode.pointer->m_mode;
    if (mode == 1 || mode == 3 || mode == 2) {
        setProgramMode(0);
        world->resetGame();
        if (g_gameScreen != NULL)
            delete g_gameScreen;
    }
    // localizedText(1101), spelled out (startGame says why).
    _itoa_s(0x44d, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    StatusMessage status(text != NULL ? text : "", NULL);
    RESULT_CHECK(createWorld(true));
    RESULT_CHECK(world->loadGame(reinterpret_cast<const ref_ptr<SaveGameFileInfo> &>(file), false));
    g_rgeFileCompression = true;
    switch ((unsigned char)getPathSearchLevel()) {
    case 1:
        g_pathSearchLimit = 5000;
        break;
    case 2:
        g_pathSearchLimit = 7500;
        break;
    default:
        g_pathSearchLimit = 2500;
        break;
    }
    for (int i = 0; i < 9; i++) {
        player_resigned[i] = 0;
        player_dropped[i] = 0;
    }
    memset(g_playerLeftNoticeShown, 0, sizeof(g_playerLeftNoticeShown));
    memset(g_playerDefeatedNoticeShown, 0, sizeof(g_playerDefeatedNoticeShown));
    memset(g_commPlayerLeftNoticeShown, 0, sizeof(g_commPlayerLeftNoticeShown));
    unsigned int index = 0;
    if (!static_cast<SaveGameFileInfo *>(file.pointer)->m_header.m_gameOptions.pointer->findPlayerBySteamId(
            comm_handler->m_provider->getLocalSteamId(), &index))
        return Result(0, "", 0, "Logged in player was not part of original game!");
    CommPlayer *player[1] = {g_commPlayers.getLocalPlayer()};
    setViewedPlayer(player[0]->hasWorldPlace() ? player[0]->getWorldPlayerIndex() : WorldPlayerIndexIncludingGaia(1));
    RESULT_CHECK(startRecordedGame());
    showGameScreen();
    naval_unit_ids.clear();
    return Result();
}

// 0x6359b0
// The main loop. It takes the window's messages waiting (at most twenty a
// frame), hands each on, and asks for the game's update and the window's
// repaint when their time has come; between frames it sleeps, and every 0.8
// seconds or so (sooner when it would sleep long) it has the font manager
// remake the fonts for the window. A quit ends it (saving the game first
// while one is on); so does the performance tracker when its script is done.
int Game::mainLoop()
{
    std::vector<MSG> messages;
    messages.reserve(20);
    for (;;) {
        messages.clear();
        MSG message;
        while (PeekMessageW(&message, NULL, 0, 0, PM_REMOVE) && messages.size() < messages.capacity())
            messages.push_back(message);
        for (MSG &waiting : messages) {
            if (waiting.message == WM_QUIT) {
                int state = comm_handler->getState();
                std::array<int, 3> playing = {3, 6, 8};
                for (std::array<int, 3>::iterator i = playing.begin(); i != playing.end(); i++) {
                    if (state == *i) {
                        startGameOverSequence();
                        break;
                    }
                }
                return waiting.wParam;
            }
            if (waiting.hwnd == prog_window && waiting.message == WM_PAINT)
                ValidateRect(prog_window, NULL);
            else {
                TranslateMessage(&waiting);
                DispatchMessageW(&waiting);
            }
        }

        bool notUpdated = true;
        double sinceUpdate = g_fpsControl->getSecondsSinceFrame();
        if (sinceUpdate >= g_fpsControl->m_updateInterval) {
            m_performanceTracker.beginUpdate();
            update();
            m_performanceTracker.endUpdate();
            notUpdated = false;
        }
        double sinceDraw = g_fpsControl->getSecondsSinceDraw();
        double frameTime = g_fpsControl->m_gameScreenShown ? g_fpsControl->m_frameTime : 0.0333333333;
        if (sinceDraw >= frameTime - g_fpsControl->m_averageDrawTime * 1.5) {
            g_fpsControl->startDraw();
            m_performanceTracker.beginDraw();
            repaint();
            m_performanceTracker.endDraw();
            g_fpsControl->markDrawn();
        }
        else if (notUpdated) {
            double wait = (g_fpsControl->m_gameScreenShown ? g_fpsControl->m_frameTime : 0.0333333333)
                          - g_fpsControl->m_averageDrawTime * 1.5 - sinceDraw;
            double untilUpdate = g_fpsControl->m_updateInterval - sinceUpdate;
            // The executable's minsd(wait, untilUpdate): a wait that is not
            // a number takes the time until the update.
            if (!(wait < untilUpdate))
                wait = untilUpdate;
            int milliseconds = (int)(wait * 1000.0);
            if (milliseconds <= 1)
                goto frameDone;
            if (milliseconds > 3
                && (double)g_fpsControl->m_now.QuadPart * g_fpsControl->m_secondsPerTick - g_lastFontLoadTime > 0.5)
                goto loadFonts;
            if ((double)g_fpsControl->m_now.QuadPart * g_fpsControl->m_secondsPerTick - g_lastFontLoadTime > 0.75)
                goto loadFonts;
            Sleep(milliseconds - 1);
            goto frameDone;
        }
        if ((double)g_fpsControl->m_now.QuadPart * g_fpsControl->m_secondsPerTick - g_lastFontLoadTime > 0.05 + 0.75) {
loadFonts:
            g_fontManager->LoadFonts(prog_window);
            g_lastFontLoadTime = (double)g_fpsControl->m_now.QuadPart * g_fpsControl->m_secondsPerTick;
        }
frameDone:
        m_performanceTracker.endFrame();
        if (m_performanceTracker.isDone())
            return 0;
    }
}

// The AI files the game itself brings, which the relocation leaves where
// they are (0x9cf450).
static const char *s_shippedAiFiles[] = {
    "scenario resign.per",
    "Military\\Cavalry Upgrades.per",
    "AoF scenario difficulty.per",
    "scenario difficulty.per",
    "Economy\\Imperial Age.per",
    "Economy\\Dark Age.per",
    "Constants\\Military Constants.per",
    "Constants\\Economy Constants.per",
    "Generics\\dodging.per",
    "Debug\\Debug Print Timer.per",
    "Debug\\Print Townsize.per",
    "Economy\\Economy.per",
    "Constants\\Constants.per",
    "builder upgrades.per",
    "Economy\\Balance.per",
    "AoF scenario upgrades.per",
    "scenario upgrades.per",
    "Dr3\\shared.per",
    "mil scenario upgrades.per",
    "Constants\\Constants for AoFE.per",
    "Economy\\General Rules.per",
    "Dr3\\personality p4 and 5.per",
    "Economy\\Low-pop Villager Distribution.per",
    "Economy\\Farming.per",
    "Economy\\Feudal Age.per",
    "Economy\\Castle Age.per",
    "builder market.per",
    "scenario market.per",
    "Military\\General Military.per",
    "Military\\Archer Upgrades.per",
    "Military\\Automatic Archer Upgrades.per",
    "Dr3\\personality p6 and 8.per",
    "Debug\\Print Pop.per",
    "Economy\\Boar Hunting.per",
    "Dr3\\personality p7.per",
    "Military\\Automatic Infantry Upgrades.per",
    "builder resign.per",
    "Military\\Infantry Upgrades.per",
    "Military\\Automatic Cavalry Upgrades.per",
};

// 0x635e50
// The first run of this version (option 17 of the registry not set yet), or
// with the option RELOCATE, unless NORELOCATE: the player's AI scripts, random
// maps and scenarios move from the game's directories to the new ones (the
// AI files the game brings stay), the old directories go, and a message says
// how many files there were.
void Game::relocateOldFiles()
{
    if (s_noRelocate.m_set || g_registryOptions->getNumberOption(17) != 0 && !s_relocate.m_set)
        return;
    g_registryOptions->setNumberOption(17, 1);

    unsigned int aiFiles = 0;
    unsigned int aiMoved = 0;
    if (g_fileSystem->DirectoryExists("AI", StoragePoint::ROOT)) {
        StringList directories;
        std::vector<TFileInfo> files;
        g_fileSystem->FindAllMatchingFiles("AI\\*", StoragePoint::ROOT, &files, &directories, (FindFlags)0x45);
        aiFiles = files.size();
        for (unsigned int i = 0; i < aiFiles; i++) {
            TFileInfo file(files[i]);
            {
                String directory = *directories.get(file.directory);
                int found = directory.FindNoCase("\\AI\\", 0);
                if (found != -1)
                    directory.ChopLeft(found + 4);
                String name = file.name;
                String source("AI\\%s%s", directory, name);
                String targetDirectory("%s%s", g_fileSystem->GetStoragePointRelativePath(StoragePoint::AI),
                                       directory);
                String target("%s%s", targetDirectory, name);
                for (const char **skip = s_shippedAiFiles;
                     skip < s_shippedAiFiles + sizeof(s_shippedAiFiles) / sizeof(s_shippedAiFiles[0]); skip++) {
                    if (source.FindNoCase(*skip, 0) != -1)
                        goto next;
                }
                if (!g_fileSystem->FileExists(target.cString(), StoragePoint::ROOT)) {
                    if (g_fileSystem->EnsurePathExists(targetDirectory.cString(), StoragePoint::ROOT, true)) {
                        if (g_fileSystem->copyFile(source.cString(), target.cString(), false, StoragePoint::ROOT)) {
                            g_fileSystem->DeleteFile(source.cString(), StoragePoint::ROOT);
                            aiMoved++;
                        }
                    }
                }
            }
        next:;
        }
        g_fileSystem->DeleteDirectory("AI", (DeleteRule)1, StoragePoint::ROOT);
    }

    unsigned int randomMaps = 0;
    if (g_fileSystem->DirectoryExists("Random", StoragePoint::ROOT)) {
        std::vector<TFileInfo> files;
        g_fileSystem->FindAllMatchingFiles("Random\\*.rms", StoragePoint::ROOT, &files, (FindFlags)0x41);
        g_fileSystem->FindAllMatchingFiles("Random\\*.rms2", StoragePoint::ROOT, &files, (FindFlags)0x141);
        randomMaps = files.size();
        for (unsigned int i = 0; i < randomMaps; i++) {
            String name = files[i].name;
            String source("Random\\%s", name);
            String target("%s%s", g_fileSystem->GetStoragePointRelativePath(StoragePoint::RANDOM_MAP_SCRIPTS), name);
            if (!g_fileSystem->FileExists(target.cString(), StoragePoint::ROOT)) {
                if (g_fileSystem->copyFile(source.cString(), target.cString(), false, StoragePoint::ROOT))
                    g_fileSystem->DeleteFile(source.cString(), StoragePoint::ROOT);
            }
        }
        g_fileSystem->DeleteDirectory("Campaign", (DeleteRule)1, StoragePoint::ROOT);
    }

    unsigned int scenarios = 0;
    if (g_fileSystem->DirectoryExists("Scenario", StoragePoint::ROOT)) {
        std::vector<TFileInfo> files;
        g_fileSystem->FindAllMatchingFiles("Scenario\\*.scn", StoragePoint::ROOT, &files, (FindFlags)0x41);
        g_fileSystem->FindAllMatchingFiles("Scenario\\*.scx", StoragePoint::ROOT, &files, (FindFlags)0x141);
        g_fileSystem->FindAllMatchingFiles("Scenario\\*.scx2", StoragePoint::ROOT, &files, (FindFlags)0x141);
        scenarios = files.size();
        for (unsigned int i = 0; i < scenarios; i++) {
            String name = files[i].name;
            String source("Scenario\\%s", name);
            String target("%s%s", g_fileSystem->GetStoragePointRelativePath(StoragePoint::SCENARIO), name);
            if (!g_fileSystem->FileExists(target.cString(), StoragePoint::ROOT)) {
                if (g_fileSystem->copyFile(source.cString(), target.cString(), false, StoragePoint::ROOT))
                    g_fileSystem->DeleteFile(source.cString(), StoragePoint::ROOT);
            }
        }
        g_fileSystem->DeleteDirectory("Scenario", (DeleteRule)1, StoragePoint::ROOT);
    }

    String line(localizedText("OLDFILES_RELOCATED_TITLE"));
    String message;
    message += line;
    message += "\n";
    line.Format(localizedText("OLDFILES_RELOCATED_AI"), aiMoved, aiFiles);
    message += line;
    message += "\n";
    line.Format(localizedText("OLDFILES_RELOCATED_RMS"), 0u, randomMaps);
    message += line;
    message += "\n";
    line.Format(localizedText("OLDFILES_RELOCATED_SCX"), 0u, scenarios);
    message += line;
    message += "\n";
    line.Format(localizedText("OLDFILES_RELOCATED_MSG1"));
    message += line;
    message += "\n";
    line.Format(localizedText("OLDFILES_RELOCATED_MSG2"));
    message += line;
    message += "\n";
    line.Format(localizedText("OLDFILES_RELOCATED_MSG3"));
    message += line;
    ScreenPanel *top = g_screenStack->getTop();
    if (top != NULL)
        top->popupOKDialog(message.cString(), "", std::function<void()>());
}

// 0x636ed0
// The save of the in-game menu (GameScreen's save screen's lambda): only
// while a game is on (program modes 1 to 4); the world saves the game into
// the file, then the files are compressed again and the file is the one a
// restart starts.
Result Game::saveGame(const ref_ptr<SaveGameFileInfo> &file)
{
    int mode = prog_mode.pointer->m_mode;
    if (mode == 1 || mode == 3 || mode == 4 || mode == 2) {
        RESULT_CHECK(world.get()->saveGame(file.pointer));
        g_rgeFileCompression = true;
        m_currentSavedGame = file;
        return Result();
    }
    return Result("", 0, "Can't save game, game is over");
}

// 0x6370c0
// The scenario of the world written into the file while a game is on (program
// modes 1 to 4), with the status text 1104 shown meanwhile.
Result Game::saveScenario(const FilePath &path)
{
    int mode = prog_mode.pointer->m_mode;
    if (mode == 1 || mode == 3 || mode == 4 || mode == 2) {
        // localizedText(1104), spelled out (startGame says why).
        _itoa_s(0x450, DAT_00ada368, 100, 10);
        const char *text = g_localization->GetString(DAT_00ada368);
        StatusMessage status(text != NULL ? text : "", NULL);
        // Checked by hand at the function's scope: the executable destroys
        // the result once, on the shared way out (0.906 in a block).
        Result checked = static_cast<World *>(world.get())->saveScenario(path);
        if (checked.failure)
            return checked;
        checked.inspected = true;
        return Result();
    }
    return Result("", 0, "Game is over, can't save");
}

// 0x637270
// Slot 11: the world seen from another player (BaseGame's), when the world
// has one of that number; the warnings that a resource runs short are taken
// again from that player's buildings (each building's +0x226 names the
// resource it is short of, in slot 15's numbering: 4 food, 0x20 wood, 0
// stone, 1 gold, 2 and 3, 0x38) and shown in the inventory panel, and the
// game screen shows the player.
// Exact: the panel's flag pushed as 1 or
// 0 by a branch (cmp with 0, jbe) is two calls, one per branch, which the
// compiler merges (lever u); `> 0`, ternaries and a char set by an `if` all
// gave setne.
void Game::setViewedPlayer(WorldPlayerIndexIncludingGaia player)
{
    if (player.m_value >= world->m_players.size())
        return;
    BaseGame::setViewedPlayer(player);
    for (int i = 0; i < 7; i++) {
        m_resourceWarningCounts[i] = false;
        m_resourceWarningTimes[i] = 0;
    }
    WorldPlayer *viewed = world->m_players[player.m_value].get();
    if (viewed->m_objects != NULL) {
        for (int i = 0; i < viewed->m_objects->m_count; i++) {
            RGE_Static_Object *object = viewed->m_objects->m_list[i];
            if (object->m_master->m_masterType != 80)
                continue;
            int resource = -1;
            switch (static_cast<TRIBE_Building_Object *>(object)->m_queueWaitReason) {
            case 4:
                resource = 0;
                break;
            case 0x20:
                resource = 1;
                break;
            case 0:
                resource = 2;
                break;
            case 1:
                resource = 3;
                break;
            case 2:
                resource = 4;
                break;
            case 3:
                resource = 5;
                break;
            case 0x38:
                resource = 6;
                break;
            }
            if (resource != -1) {
                m_resourceWarningCounts[resource]++;
                m_resourceWarningTimes[resource] = TimeSystem::GetMilliseconds();
            }
        }
    }
    if (g_inventoryPanel != NULL) {
        for (int i = 0; i < 7; i++) {
            if (m_resourceWarningCounts[i] > 0)
                g_inventoryPanel->setResourceBlink(i, 1);
            else
                g_inventoryPanel->setResourceBlink(i, 0);
        }
    }
    if (world.get() != NULL && g_gameScreen != NULL)
        g_gameScreen->setShownPlayer(WorldPlayerIndexIncludingGaia(world->m_localPlayerIndex));
}

// 0x637450
// Starts a plain program mode of that number.
void Game::setProgramMode(int mode)
{
    BaseGame::setProgramMode(new ProgramMode(mode));
}

// 0x6374e0
void Game::FUN_006374e0(int value)
{
    unk_0x9c0 = value;
}

// 0x6374f0
void Game::setUniquePlayerColors(int on)
{
    g_registryOptions->setNumberOption(8, on == 0);
    World *gameWorld = static_cast<World *>(world.get());
    if (gameWorld != NULL) {
        for (int i = 1; i < (int)world->m_players.size(); i++) {
            if (world->m_players[i])
                world->m_players[i]->updateDisplayColor();
        }
        if (g_gameScreen != NULL && gameWorld->m_scoreDisplayOn) {
            g_gameScreen->refreshScores();
            g_gameScreen->setScoreDisplay(gameWorld->m_scoreDisplayOn, g_gameScreen->m_scoreMode);
        }
    }
}

// 0x6375a0
// The game statistics, while there are some, hear of the change.
void Game::set_game_mode(int mode, int subMode)
{
    int oldMode = game_mode;
    BaseGame::set_game_mode(mode, subMode);
    if (g_gameScreen != NULL)
        g_gameScreen->onGameModeChanged(oldMode, game_mode);
}

// 0x6375e0
// The interface's messages (interfacemessages.h): those of a mouse with one
// button while option 3 of the registry is 0, else those of a mouse with two.
void Game::set_interface_messages()
{
    if (g_registryOptions->getNumberOption(3) == 0)
        SetInterfaceTables(g_oneButtonActionMessages, g_oneButtonActionMessageCount, g_oneButtonSelectMessages,
                           g_oneButtonSelectMessageCount);
    else
        SetInterfaceTables(g_twoButtonActionMessages, g_twoButtonActionMessageCount, g_twoButtonSelectMessages,
                           g_twoButtonSelectMessageCount);
}

// 0x637630
// The game's options, then the base game's.
void Game::setup_cmd_options()
{
    if (s_noTerrainSound.m_set)
        g_noTerrainSound = 1;
    if (s_populationLimit.m_set) {
        int limit = Clamp<int>(s_populationLimit.getNumber(), 25, 200);
        getGameOptions().pointer->mPopulationLimit = limit;
    }
    g_autoSaveOn = s_autoSave.m_set;
    if (s_autoSaveInterval.m_set)
        g_autoSaveInterval = s_autoSaveInterval.getNumber() * 1000;
    BaseGame::setup_cmd_options();
}

// 0x637720
// Makes the hotkeys anew from the hotkey file of the profile in use.
void Game::setup_hotkeys()
{
    if (m_hotKeyHandler != NULL)
        delete m_hotKeyHandler;
    Result result;
    // The profile in use, read where it is needed (a local moves the reads
    // out of the allocation's success).
    m_hotKeyHandler = new HotKeyHandler(
        result, g_playerProfileManager->m_profiles.pointer
                    ->m_profiles[g_playerProfileManager->m_profiles.pointer->m_current].pointer->getHotkeyFilePath());
    static_cast<void>(static_cast<bool>(result));
}

// 0x637890
// The game screen shows the window's title too, outside program mode 0.
void Game::show_window_title()
{
    if (g_game->prog_mode.pointer->m_mode != 0 && g_gameScreen != NULL)
        g_gameScreen->showWindowTitle(window_title, m_timingsText);
}

// Deletes the game's world when it goes out of scope, unless dismissed:
// what Game::startGame leaves of a world it could not start. Inline: the
// executable expands it.
class StartGameWorldGuard {
public:
    StartGameWorldGuard(Game *game) : m_game(game) {}
    ~StartGameWorldGuard()
    {
        if (m_game != NULL && m_game->world)
            m_game->deleteWorld();
    }
    void dismiss() { m_game = NULL; }

    Game *m_game;
};

// 0x6378d0
// In a multiplayer game, in the program modes 1 to 4, the others are told.
void Game::resignIfMultiplayer()
{
    if (comm_handler.get()->getState() != 0 && comm_handler.get()->isMultiplayer()) {
        int mode = prog_mode.pointer->m_mode;
        if (mode == 1 || mode == 3 || mode == 4 || mode == 2)
            comm_handler.get()->sendResign();
    }
}

// 0x637920
// A single player game first takes its teams' lock from its scenario (a
// mode 5 game from the scenario's rules, kinds 1 and 3 unlocking them; a
// mode 4 game from the scenario itself). A status message shows while the
// game starts (with the options in a multiplayer game). The game's speed
// factors, BaseGame's counters, the comm handler's command log and the
// per-player flags start again; a scenario's rules may fix the game's
// speed. A mode 3 game reads its scenario's file. Then the world is made
// and its new game played from this computer's player's place; a world of
// fewer than two players is "Not enough players". The world's units are
// checked, the fog of war set, the players' maps explored for the
// visibilities 1 and 2, the recorded game made, and the game's screen
// shown. A failure after the world exists deletes it.
// 0.813: the calls, tests and stores follow the executable's; the frame is
// laid out otherwise (its temporaries share fewer slots, and its early
// returns share their clean-up where this build repeats it). The executable
// clears the per-player flags 1 to 8 in two dword stores per array (an
// unrolled loop's merged stores): the loops here stay loops; memsets make
// movq stores and unrolled stores move the inlining budget (0.64 to 0.77;
// two attempts). Lever ak, two attempts: the speed
// key as a one-element array, 0.818; the executable keeps its
// key, the scenario temporaries and the status message right under the
// cookie (-0x14, -0x15) where this build puts the temporaries low in the
// frame; references bound to the scenario temporaries would change when
// they are destroyed, so not tried further. 0.819 with the
// speed's switch on the unsigned byte (the executable's movzx).
// Callscan's `name?` pair here (the executable's
// ~StatusMessage at 0x6386d2 against ___report_rangecheckfailure) is
// /sdl's range check in this build's loop over the flags 1 to 8, which
// the executable's unrolled stores do without; ~StatusMessage is called
// here too (the same callees, not another one).
// The mode 4 scenario's copy through a __forceinline getter (lever ii):
// 0.804, not kept.
Result Game::startGame()
{
    if (world)
        deleteWorld();
    ref_ptr<GameOptions> options = comm_handler->getGameOptions();
    m_gameEndTimed = 0;
    comm_handler->startGameState();
    if (options.pointer->mMultiPlayerKind == 0) {
        if (options.pointer->mGameMode == 5 && options.pointer->mrefScenarioServer.pointer != NULL) {
            ref_ptr<DlcCampaignScenario> rules =
                static_cast<ScenarioServer *>(options.pointer->mrefScenarioServer.pointer)->getDlcCampaignScenario();
            if (rules.pointer != NULL) {
                int kind = rules.pointer->m_campaign->m_group->m_id;
                if (kind == 1 || kind == 3)
                    options.pointer->mTeamsLocked = false;
                else if (static_cast<ScenarioServer *>(options.pointer->mrefScenarioServer.pointer)->getScenario().pointer != NULL)
                    options.pointer->mTeamsLocked =
                        static_cast<ScenarioServer *>(options.pointer->mrefScenarioServer.pointer)->getScenario().pointer->m_teamsLocked != 0;
            }
        } else if (options.pointer->mGameMode == 4 && options.pointer->mrefScenarioServer.pointer != NULL &&
                   static_cast<ScenarioServer *>(options.pointer->mrefScenarioServer.pointer)->getScenario().pointer != NULL) {
            options.pointer->mTeamsLocked =
                ref_ptr<TribeScenario>(static_cast<ScenarioServer *>(options.pointer->mrefScenarioServer.pointer)->m_scenario)
                    .pointer->m_teamsLocked != 0;
        }
    }
    StatusMessage status(NULL, (options.pointer->mMultiPlayerKind == 1 ? options : ref_ptr<GameOptions>()).pointer);
    if (options.pointer->mGameMode == 9) {
        if (g_turboSpeedFactor != 2.5f) {
            g_turboSpeedFactor = 2.5f;
            g_turboTradeFactor = 2.0f;
        }
    } else if (g_turboSpeedFactor != 1.0f) {
        g_turboSpeedFactor = 1.0f;
        g_turboTradeFactor = 1.0f;
    }
    if (!g_isGeneratingMap || g_alwaysShowStartStatus) {
        // localizedText(1105), spelled out: with a second caller of the
        // number's form this build stops expanding it in update.
        _itoa_s(1105, DAT_00ada368, 100, 10);
        status.show(localizedText(DAT_00ada368), options.pointer);
    }
    instant_work = 0;
    frame_rate_shown = 0;
    unk_0x5c0 = 0;
    setMapVisible(false);
    setFogOfWar(false);
    if (options.pointer->mMultiPlayerKind == 0) {
        options.pointer->mSpeedLocked = false;
        options.pointer->mCheatsEnabled = true;
    }
    comm_handler->m_commandLog.init();
    for (int i = 1; i < 9; i++) {
        player_resigned[i] = 0;
        player_dropped[i] = 0;
    }
    memset(g_commPlayerLeftNoticeShown, 0, sizeof(g_commPlayerLeftNoticeShown));
    for (int i = 1; i < 9; i++) {
        g_playerLeftNoticeShown[i] = false;
        g_playerDefeatedNoticeShown[i] = false;
    }
    g_outOfSync = 0;
    g_endedByDesync = 0;
    g_outOfSyncAnnounced = 0;
    g_outOfSyncTime = 0;
    g_outOfSyncTurn = 0;
    g_recordingFailed = 0;
    DAT_00af2d8c = 0;
    g_lastAutoSaveTime = 0;
    g_autoSaveCount = 0;
    ref_ptr<DlcCampaignScenario> rules = options.pointer->getScenarioRules();
    if (rules.pointer != NULL) {
        std::unordered_map<DlcCampaignValue, float> &speeds = rules.pointer->m_campaign->m_floatValues.m_values;
        DlcCampaignValue key[1] = {static_cast<DlcCampaignValue>(0)};
        std::unordered_map<DlcCampaignValue, float>::iterator speed = speeds.find(key[0]);
        if (speed != speeds.end()) {
            options.pointer->mGameSpeed = speed->second;
            options.pointer->mSpeedLocked = true;
        }
    }
    ref_ptr<RefCounted> scenario;
    int mode = options.pointer->mGameMode;
    if (mode == 5 || mode == 4) {
        scenario = options.pointer->mrefScenarioServer;
    } else if (mode == 3) {
        Result read = g_scenarioFileType.pointer->readScenario(&scenario, options.pointer->mCustomScenarioOrCampaignFile.m_filePath);
        if (!read)
            return read;
    }
    if (options.pointer->mNumPlayersExcludingGaia == 0)
        return Result("", 0, "No players trying to start game");
    resetCountdowns();
    StartGameWorldGuard guard(this);
    {
        Result created = createWorld(true);
        if (!created)
            return created;
    }
    Result result = world->new_game(options, false, g_commPlayers.getLocalPlayer()->getViewWorldPlayerIndex());
    if (result.failure == nullptr && world->m_players.end() - world->m_players.begin() < 2) {
        result = Result("", 0, "Not enough players");
        world->resetGame();
    }
    {
        Result started = result;
        if (!started)
            return started;
    }
    {
        Result checked = world->checkUnits();
        if (!checked)
            return checked;
    }
    world->updatePlayerVisibility();
    setMapVisible(false);
    setFogOfWar(options.pointer->mFogOfWarEnabled);
    if (options.pointer->mVisibility != 0) {
        if (options.pointer->mVisibility != 3 && world->m_players.end() - world->m_players.begin() > 1) {
            for (int i = 1; i < world->m_players.end() - world->m_players.begin(); i++) {
                if (!world->m_players[i]->isComputer())
                    world->m_players[i]->m_visibleMap->explore_all();
            }
        }
        if (options.pointer->mVisibility == 2 || options.pointer->mVisibility == 3)
            setFogOfWar(false);
    }
    switch ((unsigned char)getPathSearchLevel()) {
    case 1:
        g_pathSearchLimit = 5000;
        break;
    case 2:
        g_pathSearchLimit = 7500;
        break;
    default:
        g_pathSearchLimit = 2500;
        break;
    }
    {
        Result recorded = startRecordedGame();
        if (!recorded)
            return recorded;
    }
    if (options.pointer->mVisibility == 1)
        world->m_map->m_unifiedVisMap->addBits(0x4000000);
    else if (options.pointer->mVisibility == 2)
        world->m_map->m_unifiedVisMap->addBits(0x4000400);
    if (!result)
        return result;
    m_currentSavedGame = NULL;
    showGameScreen();
    guard.dismiss();
    if (getGameOptions().pointer->mMultiPlayerKind == 1)
        comm_handler->m_chatGroups.setFromChat(comm_handler->getLocalPlayerNumber(), g_chat);
    g_commHandler->m_provider->m_stats->vfunc_16();
    if (getGameOptions().pointer->mMultiPlayerKind == 0)
        g_commHandler->m_provider->m_stats->vfunc_17();
    startSpan(0, TimeSystem::GetMilliseconds());
    naval_unit_ids.clear();
    return Result();
}

// 0x6387d0
// The recorded game of a game starting (a new one, or a saved game read),
// when the options ask for one: its name of the date and time ("%s %s" of
// "yyyy.MM.dd" and "HHmmss"), the version ("VERSION_FORMAT" of "5.8") and
// the title, by "SP_REPLAY_FORMAT" (a game of kind 1: "MP_REPLAY_FORMAT",
// with the local player's number too); a saved game of the single-player
// kind's recording extension (.aoe2record) with the comm handler's settings;
// the world saved into it (BaseWorld::saveGame starts the command log on it)
// and read back from it, so that the game and its replay start alike; then
// every player's explored tiles marked changed.
// TODO(decomp): kept as the executable has them: an unused copy of the data
// set's file extensions, an unused buffer formatted empty, an unused String
// of the date and time cleared of "?" (the name takes the buffer, not it),
// and a file path never set, which a failure, or the options' recording
// turned off meanwhile, deletes (the Definitive Edition takes the saved
// game's path there).
// Below 0.90 (0.806 with the players' emptiness tests as
// `size() > 0` and `size() <= 0`, lever de; the version's and the name's texts formatted into
// default-constructed Strings give 0.775, not kept; the deletions' results go through
// PassOnReference, the format's arguments are plain values and the out parameter a
// std::reference_wrapper; checked in the browser: a game records,
// and its replay from Saved and Recorded Games follows it): the calls,
// their arguments and the tests are the executable's in order; what differs
// is the frame (the executable keeps the Strings and Results in other
// slots) and the order the compiler lays out the failure paths' blocks.
Result Game::startRecordedGame()
{
    bool record = getGameOptions().pointer->mRecordGameEnabled;
    DataSetFileExtensions extensions = world->m_dlcOptions.pointer->m_dataSet.pointer->m_extensions;
    if (record && world.get() != NULL && world->m_players.size() > 0) {
        char unused[260];
        FormatToBuffer(unused, 0x1000, "", 0, NULL);
        char date[256];
        GetDateFormatA(LOCALE_USER_DEFAULT, 0, NULL, "yyyy.MM.dd", date, 0x100);
        char time[256];
        GetTimeFormatA(LOCALE_USER_DEFAULT, 0, NULL, "HHmmss", time, 0x100);
        FormatArgument timeArgument(time);
        FormatArgument dateArgument(date);
        FormatArgument *arguments[] = {&dateArgument, &timeArgument};
        char dateTime[1024];
        FormatToBuffer(dateTime, 0x1000, "%s %s", 2, arguments);
        String cleared(dateTime);
        while (cleared.ReplaceNoCase("?", "", 0) != -1) {
        }
        ref_ptr<GameOptions> options = getGameOptions();
        int kind = options.pointer->mMultiPlayerKind;
        String versionFormat(getStringTextByKey("VERSION_FORMAT"));
        String version(versionFormat.cString(), "5.8");
        String format;
        String title;
        FilePath path;
        ref_ptr<SaveGameFileInfo> file;
        if (kind == 1) {
            String name;
            format = getStringTextByKey("MP_REPLAY_FORMAT");
            title = getStringTextByKey("MP_REPLAY");
            name.Format(format.cString(), title, version, dateTime,
                        comm_handler->getLocalPlayerNumber().m_value);
            g_singlePlayerSaveGameFileType.pointer->getRecordingExtension()->makeSaveInfo(file, name,
                                                                                        comm_handler->createSaveGameHeader());
        } else {
            format = getStringTextByKey("SP_REPLAY_FORMAT");
            title = getStringTextByKey("SP_REPLAY");
            String name(format.cString(), title, version, dateTime);
            g_singlePlayerSaveGameFileType.pointer->getRecordingExtension()->makeSaveInfo(file, name,
                                                                                        comm_handler->createSaveGameHeader());
        }
        if (world->m_players.size() <= 0)
            return Result("", 0, "World has no players");
        Result saved = world->saveGame(ref_ptr<SaveGameFileInfo>(file.pointer));
        if (saved.failure) {
            PassOnReference(g_fileSystem->DeleteFile(path));
            return Result(saved);
        }
        saved.inspected = true;
        Result loaded = world->loadGame(ref_ptr<SaveGameFileInfo>(file.pointer), false);
        if (loaded.failure) {
            PassOnReference(g_fileSystem->DeleteFile(path));
            return Result(loaded);
        }
        loaded.inspected = true;
        if (!getGameOptions().pointer->mRecordGameEnabled)
            g_fileSystem->DeleteFile(path);
        for (int i = 1; i < world->m_players.end() - world->m_players.begin(); i++)
            world->m_players[i]->m_visibleMap->markExploredChanged();
    }
    return Result();
}

// 0x639360
// Below 0.90 (0.782 with the options, the
// status, the rules and the sequencer one-element arrays, levers ag, cs): checked in the browser, the steps and the campaign's
// branch (its calls, tests and stores match the pseudocode; the temporaries'
// flags of the conditional items are the frame's). A game quit or over: what
// closing the window does, then a load asked for goes
// on (0x62eac0); else the program mode 0 and the sequence that closes a game
// plays: a campaign's mission's steps (the rules' won or lost list), its won or
// lost movie when the file is there and its aftermath text, and the
// achievements unless the rules' flag 1 says otherwise. Its end is 0x62eac0.
// Lever dx: the rules cleared twice as the executable does,
// 0.782; the scenario the same way drops it (0.70).
void Game::startGameOverSequence()
{
    ref_ptr<GameOptions> options[1] = {comm_handler->getGameOptions()};
    resignIfMultiplayer();
    if (m_testScenarioFile.m_fileName.m_Length != 0) {
        returnToMenus();
        return;
    }
    setProgramMode(0);
    stopSounds();
    char status[1] = {static_cast<char>(getViewedPlayer()->m_gameStatus)};
    ref_ptr<RefCounted> server = options[0].pointer->mrefScenarioServer;
    ref_ptr<TribeScenario> scenario;
    ref_ptr<DlcCampaignScenario> rules[1] = {NULL};
    rules[0] = NULL;
    if (server.pointer != NULL) {
        scenario = static_cast<ScenarioServer *>(server.pointer)->getScenario();
        rules[0] = static_cast<ScenarioServer *>(server.pointer)->getDlcCampaignScenario();
    }
    std::vector<ref_ptr<SequenceItem> > items;
    std::shared_ptr<void> keep;
    if (rules[0].pointer != NULL) {
        if (status[0] == 1)
            items = rules[0].pointer->createWinSequence();
        else
            items = rules[0].pointer->createLoseSequence();
        keep = rules[0].pointer->createKeep();
    }
    bool achievements = true;
    if (rules[0].pointer != NULL) {
        bool value;
        if (rules[0].pointer->m_campaign->m_flags.tryGet(static_cast<DlcCampaignFlag>(1), &value))
            achievements = value;
    }
    if (scenario.pointer != NULL) {
        String movie(status[0] == 1 ? scenario.pointer->m_winMovie : scenario.pointer->m_lossMovie);
        if (movie.m_Length != 0 && MovieProgramMode::LocateMovie(movie.cString(), NULL))
            items.push_back(ref_ptr<SequenceItem>(new MovieSequenceItem(movie)));
        const ScenarioText &text = status[0] == 1 ? scenario.pointer->m_winMessage : scenario.pointer->m_lossMessage;
        String aftermath(text.m_textId != -2 ? localizedTextOfRestart(text.m_textId) : text.m_text.cString());
        if (aftermath.m_Length != 0)
            items.push_back(ref_ptr<SequenceItem>(new AftermathSequenceItem(aftermath)));
    }
    if (achievements) {
        items.push_back(ref_ptr<SequenceItem>(new AchievementsSequenceItem(String(getWorldPlayerTitle()), 2)));
    }
    ref_ptr<Sequencer> sequencer[1] = {new Sequencer(items, keep)};
    Game *self = this;
    ref_ptr<Sequencer> held = sequencer[0];
    sequencer[0].pointer->start(std::function<void()>([held, self] { self->returnToMenus(); }));
    timeGameEnd();
}

// 0x62efe0
// The end's title: the text 0x47e for the world's player who won, else 0x47f, in
// a static buffer (0xaf36e0).
const char *Game::getWorldPlayerTitle()
{
    static char s_title[0x100];
    BaseWorld *current = world.get();
    get_string((current->m_players[current->m_localPlayerIndex].get()->m_gameStatus != 1) + 0x47e, s_title, 0x100);
    return s_title;
}

// 0x639b90
// Same 0.90, 0x639e80 0.92: the same calls, arguments, tests and stores in
// order; the frame's slots of the locals differ.
Result Game::startScenarioGame(const FilePath &file, bool ownDifficulty)
{
    ref_ptr<RefCounted> scenario;
    RESULT_CHECK(g_scenarioFileType.pointer->readScenario(&scenario, file));
    PlayerProfiles *profiles = g_playerProfileManager->m_profiles.pointer;
    ref_ptr<const Difficulty> difficulty = ownDifficulty
                                               ? g_difficulties[m_testDifficulty]
                                               : profiles->m_profiles[profiles->m_current].pointer->mrefCampaignDifficulty;
    ref_ptr<GameOptions> options =
        static_cast<ScenarioServer *>(scenario.pointer)->createGameOptions(difficulty, false);
    options.pointer->makeValid();
    comm_handler->m_commandLog.init();
    comm_handler->applyGameOptions(options, ref_ptr<GameFileInfo>(), false);
    return startGame();
}

// 0x639de0
// The states looked up in a temporary array (isOneOf: no stack cookie, as
// the executable has).
void Game::timeGameEnd()
{
    if (m_gameEndTimed != 0)
        return;
    int state = comm_handler->getState();
    if (!isOneOf(state, {3, 6, 8}))
        return;
    int age = timed_age;
    endSpan(ageSpan(age), TimeSystem::GetMilliseconds());
    endSpan(0, TimeSystem::GetMilliseconds());
    if (world)
        static_cast<World *>(world.get())->reportGameEnd();
    m_gameEndTimed = 1;
}

// 0x639e80
// Exact as it returns an int (lever r: the executable keeps the
// result in a dword and returns it whole; its one caller drops it).
int Game::testScenario(const FilePath &file)
{
    m_testScenarioFile = file;
    setProgramMode(0);
    Result result = startScenarioGame(m_testScenarioFile, true);
    if (!result) {
        g_screenStack->show<MainMenuScreen>();
        g_screenStack->getTop()->popupOKDialog(result.description().c_str(), NULL, std::function<void()>());
        return 0;
    }
    return 1;
}

// 0x639fd0
// Whether the game options' +0x9c is neither 2 nor 3.
bool Game::vfunc_19()
{
    int value = getGameOptions().pointer->mVisibility;
    return (unsigned int)(value - 2) > 1;
}

// 0x63a040
// The work of a frame: the queued calls, the program mode, the comm handler,
// the base game's update; then, unless the game runs as fast as it can, a wait
// until the tick's time is over. In a game, the autosave (with the option
// AUTOSAVE, every interval of the world's time), the statistics, and the end
// of a game lost by the connection.
bool Game::update()
{
    g_fpsControl->startFrame();
    ProcessMainThreadCalls();
    prog_mode.pointer->update();
    comm_handler->m_provider->m_stats->vfunc_12();
    bool updated = BaseGame::update();
    if (!updated)
        return updated;
    double start = (double)g_fpsControl->m_now.QuadPart * g_fpsControl->m_secondsPerTick;
    double sinceTick = g_fpsControl->getSecondsSinceTick();
    double spent = (double)g_fpsControl->m_now.QuadPart * g_fpsControl->m_secondsPerTick - start;
    g_fpsControl->measureFrame();
    if (!comm_handler->m_commandLog.m_replaying) {
        double left = g_fpsControl->m_updateInterval - spent;
        double none = 0.0;
        double tickTime = g_fpsControl->m_tickTime;
        if (!(sinceTick >= tickTime - Max(none, left)))
            return updated;
        double wait = g_fpsControl->m_tickTime - sinceTick;
        if (wait > 0.0) {
            int milliseconds = (int)(wait * 1000.0);
            if (milliseconds > 1)
                Sleep(milliseconds - 1);
            double end;
            do
                end = g_fpsControl->m_tickTime;
            while (end > g_fpsControl->getSecondsSinceTick());
        }
    }
    g_fpsControl->startTick();
    if (!prog_mode.pointer->update())
        setProgramMode(0);
    else {
        int mode = prog_mode.pointer->m_mode;
        if (mode == 1 || mode == 3 || mode == 2) {
            if (g_outOfSync && !g_outOfSyncAnnounced && TimeSystem::GetMilliseconds() - g_outOfSyncTime > 5000)
                announceOutOfSync();
            if (!g_endedByDesync) {
                if (g_autoSaveOn && (unsigned int)(world.get()->m_worldTime - g_lastAutoSaveTime) >= (unsigned int)g_autoSaveInterval) {
                    g_autoSaveCount++;
                    g_gameScreen->showSaveProgress(1, "", 0);
                    repaint();
                    ref_ptr<SaveGameFileInfo> file;
                    g_singlePlayerSaveGameFileType.pointer->getDefaultSaveExtension()->makeSaveInfo(
                        file, String("auto%03d", g_autoSaveCount), comm_handler->createSaveGameHeader());
                    world.get()->saveGame(file.pointer);
                    g_gameScreen->showSaveProgress(0, "", 0);
                    g_lastAutoSaveTime = world.get()->m_worldTime;
                }
                if (g_gameScreen != NULL)
                    g_gameScreen->runTurns();
                if (g_recordingFailed) {
                    returnToMenus();
                    g_panelSystem->deletePanel("MultiPlayer Wait Screen");
                    g_panelSystem->deletePanel("Status Screen");
                    ScreenPanel *top = g_screenStack->getTop();
                    if (top != NULL)
                        top->popupOKDialog(localizedText(2412), NULL, std::function<void()>());
                }
            }
        }
    }
    g_fpsControl->measureTick();
    return updated;
}

// 0x63a470
void Game::updateFrameRate(double framesPerSecond)
{
    m_performanceTracker.addFrameRateSample(framesPerSecond);
}

// Lines of the world's dump: TFile::Printf with the arguments by value, the
// list of their addresses made here (as String's formatting constructors
// do).
static inline bool printLine(TFile *file, const char *format)
{
    return file->Printf(format, 0, NULL);
}
static inline bool printLine(TFile *file, const char *format, FormatArgument a0)
{
    FormatArgument *arguments[] = {&a0};
    return file->Printf(format, 1, arguments);
}
static inline bool printLine(TFile *file, const char *format, FormatArgument a0, FormatArgument a1)
{
    FormatArgument *arguments[] = {&a0, &a1};
    return file->Printf(format, 2, arguments);
}
static inline bool printLine(TFile *file, const char *format, FormatArgument a0, FormatArgument a1,
                             FormatArgument a2)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2};
    return file->Printf(format, 3, arguments);
}
static inline bool printLine(TFile *file, const char *format, FormatArgument a0, FormatArgument a1,
                             FormatArgument a2, FormatArgument a3)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2, &a3};
    return file->Printf(format, 4, arguments);
}
static inline bool printLine(TFile *file, const char *format, FormatArgument a0, FormatArgument a1,
                             FormatArgument a2, FormatArgument a3, FormatArgument a4)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4};
    return file->Printf(format, 5, arguments);
}
static inline bool printLine(TFile *file, const char *format, FormatArgument a0, FormatArgument a1,
                             FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5,
                             FormatArgument a6)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5, &a6};
    return file->Printf(format, 7, arguments);
}
static inline bool printLine(TFile *file, const char *format, FormatArgument a0, FormatArgument a1,
                             FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5,
                             FormatArgument a6, FormatArgument a7, FormatArgument a8)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5, &a6, &a7, &a8};
    return file->Printf(format, 9, arguments);
}
static inline bool printLine(TFile *file, const char *format, FormatArgument a0, FormatArgument a1,
                             FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5,
                             FormatArgument a6, FormatArgument a7, FormatArgument a8, FormatArgument a9)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5, &a6, &a7, &a8, &a9};
    return file->Printf(format, 10, arguments);
}

// 0x63a490
// The world written into a text file of the log directory, for debugging
// (BaseWorld's turn calls it while g_outOfSync is set, with
// "aoeworld-at-<time>.txt"); nothing when the file is there already. Each
// player's objects, its sleeping and doppleganger objects, their paths and
// actions, its technologies' states, and checksums of them all.
// 0.961: calls, arguments and stores in order. Left: the frame places of
// the path, the file and the Result (the executable keeps the file
// nearest the top), and the action's type read as movzx/cwde where this
// build has movsx (two attempts: the dopple loop's name buffer at the
// player's scope is what gives the executable's frame size; nested scopes
// for the file did not move the slots).
void writeWorldDump(const char *name)
{
    String path("%s%s", g_log->getDirectory(), name);
    if (g_fileSystem->FileExists(path.cString(), StoragePoint::LOG_FILES))
        return;
    ref_ptr<TFile> file;
    Result opened = g_fileSystem->CreateFile(&file, path.cString(), StoragePoint::LOG_FILES, 10);
    if (!opened)
        return;
    long totalChecksum = 0;
    long totalActions = 0;
    BaseWorld *world = g_game->world.get();
    printLine(file.pointer, "world_time=%u\n", (unsigned int)world->m_worldTime);
    printLine(file.pointer, "old_world_time=%u\n", (unsigned long)world->m_oldWorldTime);
    printLine(file.pointer, "game_speed=%6.2f\n", (float)world->getTimeScale()); // x87.h: fstps
    for (int i = 0; i < (int)world->m_players.size(); i++) {
        WorldPlayer *player = world->m_players[i].get();
        printLine(file.pointer, "player %d, civ=%s, score=%d, %s\n", i, player->m_civilization.pointer->getName(),
                  (long)player->m_victoryConditions->getScore(), player->getName(0).cString());
        printLine(file.pointer, "  Writing=%f\n", player->m_attributes[50]);
        char doppleTargetName[50];
        long attributeSum = 0;
        long objectSum = 0;
        long checksum4 = player->m_dopplegangerObjects->m_count + player->m_sleepingObjects->m_count + player->m_index;
        long objectCount = 0;
        long actions = 0;
        printLine(file.pointer, "  num_objects=%d\n", player->m_objects->m_count);
        printLine(file.pointer, "  num_sleep_obj=%d\n", player->m_sleepingObjects->m_count);
        printLine(file.pointer, "  num_dopple_obj=%d\n", player->m_dopplegangerObjects->m_count);
        short age = player->m_techTree->getAge();
        switch (age) {
        case 104:
            printLine(file.pointer, "  player age=dark age\n");
            break;
        case 101:
            printLine(file.pointer, "  player age=feudal age\n");
            break;
        case 102:
            printLine(file.pointer, "  player age=castle age\n");
            break;
        case 103:
            printLine(file.pointer, "  player age=imperial age\n");
            break;
        default:
            printLine(file.pointer, "  player age=??(%d)\n", (int)age);
            break;
        }
        for (long a = 0; a < player->m_attributeCount; a++) {
            attributeSum += (int)player->m_attributes[a];
            printLine(file.pointer, "  p#%d attr[%d]=%12.8f\n", player->m_index, a, player->m_attributes[a]);
        }

        int count = player->m_objects->m_count;
        RGE_Static_Object **objects = player->m_objects->m_list;
        for (int o = 0; o < count; o++) {
            objectCount++;
            RGE_Static_Object *object = objects[o];
            objectSum += object->m_master->m_id + object->m_state + (int)object->m_heldAmount;
            actions += object->getActionChecksum();
            char targetName[50];
            int targetId;
            RGE_Static_Object *target = object->getActionTarget();
            if (target != NULL) {
                CopyText(targetName, target->m_master->m_name.cString());
                targetId = target->m_id;
            } else {
                targetName[0] = 0;
                targetId = -1;
            }
            printLine(file.pointer, "  p#%d ob=%d (%s), st=%d, at=%8.4f, pos=%6.4f,%6.4f,%6.4f, tar=%d (%s)\n",
                      player->m_index, object->m_id, object->m_master->m_name.cString(), (int)object->m_state,
                      object->m_heldAmount, object->m_x, object->m_y, object->m_z, targetId, targetName);
            if (object->m_master->m_masterType >= 30) {
                for (PathData *node = ((RGE_Moving_Object *)object)->m_pathData; node != NULL;
                     node = node->m_next) {
                    UnitPath *route = node->m_path;
                    if (route != NULL || (route = object->m_owner->m_world->findPath(node->m_pathId)) != NULL) {
                        for (int w = 0; w < route->m_pointCount; w++)
                            printLine(file.pointer, "        w%i=%f,%f,%f CTime=%d\n", w, route->getPoint(w)->x,
                                      route->getPoint(w)->y, route->getPoint(w)->z, (unsigned long)route->m_creationTime);
                    }
                }
            }
            if (object->m_master->m_masterType >= 40) {
                for (RGE_Action_Node *node = ((RGE_Action_Object *)object)->m_actions->m_list; node != NULL;
                     node = node->next) {
                    RGE_Action *action = node->action;
                    if (action != NULL)
                        printLine(file.pointer,
                                  "    action: typ=%d, st=%d, tar1=%d, tar2=%d, tp=%6.2f,%6.2f,%6.2f, subac=%d, "
                                  "tim=%6.2f\n",
                                  (int)action->m_actionType, (int)action->m_state, action->m_targetId,
                                  action->m_target2Id, action->getTargetX(), action->getTargetY(),
                                  action->getTargetZ(), (int)action->getSubActionValue(), action->m_timer);
                }
            }
        }

        count = player->m_dopplegangerObjects->m_count;
        objects = player->m_dopplegangerObjects->m_list;
        for (int o = 0; o < count; o++) {
            objectCount++;
            RGE_Static_Object *object = objects[o];
            objectSum += object->m_master->m_id + object->m_state + (int)object->m_heldAmount;
            actions += object->getActionChecksum();
            int targetId;
            RGE_Static_Object *target = object->getActionTarget();
            if (target != NULL) {
                CopyText(doppleTargetName, target->m_master->m_name.cString());
                targetId = target->m_id;
            } else {
                doppleTargetName[0] = 0;
                targetId = -1;
            }
            printLine(file.pointer, "  p#%d ob=%d (%s), st=%d, at=%8.4f, pos=%6.4f,%6.4f,%6.4f, tar=%d (%s)\n",
                      player->m_index, object->m_id, object->m_master->m_name.cString(), (int)object->m_state,
                      object->m_heldAmount, object->m_x, object->m_y, object->m_z, targetId, doppleTargetName);
            RGE_Master_Static_Object *original = ((RGE_Doppleganger_Object *)object)->m_originalMaster;
            if (original != NULL)
                printLine(file.pointer, "    Doppled master obj:  %s, %d.\n", original->m_name.cString(), original->m_id);
            else
                printLine(file.pointer, "    NULL doppled master obj.\n");
            if (object->m_master->m_masterType >= 30) {
                for (PathData *node = ((RGE_Moving_Object *)object)->m_pathData; node != NULL;
                     node = node->m_next) {
                    UnitPath *route = node->m_path;
                    if (route != NULL || (route = object->m_owner->m_world->findPath(node->m_pathId)) != NULL) {
                        for (int w = 0; w < route->m_pointCount; w++)
                            printLine(file.pointer, "        w%i=%f,%f,%f CTime=%d\n", w, route->getPoint(w)->x,
                                      route->getPoint(w)->y, route->getPoint(w)->z, (unsigned long)route->m_creationTime);
                    }
                }
            }
            if (object->m_master->m_masterType >= 40) {
                for (RGE_Action_Node *node = ((RGE_Action_Object *)object)->m_actions->m_list; node != NULL;
                     node = node->next) {
                    RGE_Action *action = node->action;
                    if (action != NULL)
                        printLine(file.pointer,
                                  "    action: typ=%d, st=%d, tar1=%d, tar2=%d, tp=%6.2f,%6.2f,%6.2f, subac=%d, "
                                  "tim=%6.2f\n",
                                  (int)action->m_actionType, (int)action->m_state, action->m_targetId,
                                  action->m_target2Id, action->getTargetX(), action->getTargetY(),
                                  action->getTargetZ(), (int)action->getSubActionValue(), action->m_timer);
                }
            }
        }

        count = player->m_sleepingObjects->m_count;
        objects = player->m_sleepingObjects->m_list;
        for (int o = 0; o < count; o++) {
            RGE_Static_Object *object = objects[o];
            char targetName[50];
            int targetId;
            RGE_Static_Object *target = object->getActionTarget();
            if (target != NULL) {
                CopyText(targetName, target->m_master->m_name.cString());
                targetId = target->m_id;
            } else {
                targetName[0] = 0;
                targetId = -1;
            }
            printLine(file.pointer, "  p#%d ob=%d (%s), st=%d, at=%8.4f, pos=%6.4f,%6.4f,%6.4f, tar=%d (%s)\n",
                      player->m_index, object->m_id, object->m_master->m_name.cString(), (int)object->m_state,
                      object->m_heldAmount, object->m_x, object->m_y, object->m_z, targetId, targetName);
        }

        // TODO(decomp): the heading passes the age as an argument it does not
        // format.
        printLine(file.pointer, "  player tech:\n", (int)age);
        PlayerTechTree *techTree = player->m_techTree;
        for (int t = 0; t < techTree->m_count; t++) {
            char state[100];
            switch (techTree->m_techs[t].m_state) {
            case -1:
                CopyText(state, "Disabled");
                break;
            case 0:
                CopyText(state, "Not Ready");
                break;
            case 1:
                CopyText(state, "Ready");
                break;
            case 2:
                CopyText(state, "Researching");
                break;
            case 3:
                CopyText(state, "Done");
                break;
            default:
                sprintf_s(state, "?? - %d", techTree->m_techs[t].m_state);
                break;
            }
            printLine(file.pointer, "    tech %d state: %s\n", t, state);
        }

        long checksum = (((checksum4 << 8) + objectCount << 8) + objectSum << 8) + attributeSum;
        totalActions += actions;
        totalChecksum += checksum;
        printLine(file.pointer, "  p#%d checksum=%d, 1=%d, 2=%d, 3=%d, 4=%d, act=%d\n", player->m_index, checksum,
                  attributeSum, objectSum, objectCount, checksum4, actions);
    }
    printLine(file.pointer, "total checksum=%d, act=%d\n", totalChecksum, totalActions);
}
