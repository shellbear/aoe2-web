// gamescreen.cpp: the screen a game is played on (GameScreen, by RTTI; the
// old "scr_game"). Partly reconstructed: the constructor (0x6b35b0, with its
// two lambdas), the destructor (0x6b7fc0), the methods the constructor calls
// that are written (the shapes' loading, the views' flags, the countdown
// clocks, a button's text and hot key, the buttons of registry option 2, the
// watching player's choice), its paint, update, focus and window procedure
// (slots 20, 17, 48, 18), the hot key of a command (0x6c14c0), the
// selection's buttons by kind (0x6c6490), the placement modes' buttons
// (0x6bdf20), the general ones and those for nothing selected (0x6c9dc0,
// 0x6bdc80, with 0x6c6040 and their helpers 0x6b96f0, 0x6b9760, 0x6b9f40),
// the work of a frame (0x6c1cf0, with 0x6bc610, 0x6bf210, 0x6bf260, and
// 0x6c36c0, and the formatting of three arguments, 0x6c35f0), the map
// view's mode (0x6bf250) and the three kinds of scores of the map view's
// mode (0x6c7aa0, 0x6c6a40 with 0x6ba240, 0x6c89b0), what its panels tell
// it (slot 49, 0x6b8f60) and what its command buttons do (0x6bfc40, with
// the train, building, research buttons 0x6becd0, 0x6baf30, 0x6be390 and
// the two pages of a villager's buildings 0x6ba900, 0x6bac30, and the
// other handlers: the chat, diplomacy, menu and tech tree, the formations,
// the groups, the gather point, the idle villager, the mill's farms),
// the save (0x6cbbf0, with its two lambdas: the save screen),
// and its command-line options: the category "GameScreen", its
// two options and the function that adds the category, which Engine::create
// calls eighteenth.
//
// Original path: game/ui/gamescreen.cpp, the path the file's check passes
// (0x6baf30). The file runs from 0x6b30e0 to 0x6cc830. It starts after
// ForgottenSlideShowScreen's last override (0x6b30a0) with instances of
// templates (0x6b30e0 builds the std::function of one of the file's lambdas),
// then GameScreen's constructor (0x6b35b0, which stores its virtual table),
// destructor (0x6b7fc0), the members of its lambdas' std::functions (0x6b89c0
// on) and its methods, then HealthBarDrawable's (0x6cc6e0 to 0x6cc810; the
// last, setValues, is folded with RGE_Active_Sprite's slot 3, an inline
// method of that class's header, whose name the executable's table gives).
// HistoryScreen's constructor follows at 0x6cc830. Its static initialisers are 432 to 434 (0x422ca0
// to 0x422de0), the category and the two options; 431 in front and 435 to 437
// behind belong to other files (their data is used from 0x6ac3b0 and
// from 0x6d13f1 on). Its data here is 0xaf3da0 to 0xaf3ec0; GameScreen's own
// globals follow (0xaf3ec0 to 0xaf3ecc).
//
// The adder (0x6c36a0) lies after the override of Panel's slot 17 (0x6c3310)
// and four functions (0x6c3570 to 0x6c3640), before two (0x6c36c0, 0x6c36e0)
// and the overrides of slots 48, 46, 19 and 18. In Panel's own file
// (0x4839c0 to 0x485040) slot 17 sorts after slot 15, draw (the name the
// overrides pass to the profiler: "HotkeyScreen::draw"), and after thirteen
// more of Panel's methods, so a name starting "add" cannot sort there; the
// same holds in GameSetupScreen's and WorkshopTransferDialog's files. The name
// here is ours, the one game/baseworld.cpp's order allows.
//
// Not reconstructed: everything else from 0x6b30e0 to 0x6cc830, among them
// the overrides and methods gamescreen.h declares.

// strcpy, as the original calls it (the executable expands it).
#define _CRT_SECURE_NO_WARNINGS

#include "game/ui/gamescreen.h"

#include <stdlib.h>

#include <array>
#include <string>

#include "Decomp/Placeholders.h"
#include "engine/core/commandline.h"
#include "engine/core/strformat.h"
#include "engine/core/timesystem.h"
#include "engine/localization/localizationmanager.h"
#include "engine/render/drawarea.h"
#include "engine/render/shape.h"
#include "engine/strings/strings.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/dropdownpanel.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/listpanel.h"
#include "engine/ui/nullborder.h"
#include "engine/ui/nulldrawable.h"
#include "engine/ui/panelposition.h"
#include "engine/ui/panelsystem.h"
#include "engine/ui/solidcolordrawable.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/textstyle.h"
#include "engine/ui/uicolor.h"
#include "fpscontrol.h"
#include "group.h"
#include "game/basegame.h"
#include "keptoutofline.h"
#include "pauserequest.h"
#include "engine/ui/screenstack.h"
#include "engine/filesystem/filepath.h"
#include "engine/resource/resourcename.h"
#include "engine/sound/soundmanager.h"
#include "game/settings/gamespeed.h"
#include "game/comm/commcommandlog.h"
#include "game/comm/com_speed.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "game/settings/hotkeyhandler.h"
#include "game/settings/playerprofile.h"
#include "game/settings/playerprofilemanager.h"
#include "game/settings/playerprofiles.h"
#include "game/sound/gamesoundeffectsmanager.h"
#include "game/ui/messagepanel.h"
#include <stdio.h>
#include "game/ui/helptext.h"
#include "game/ui/ingamemenudialog.h"
#include "game/ui/techtreescreen.h"
#include "game/ui/tribediplomacydialog.h"
#include "game/ui/tribesendmessagedialog.h"
#include "game/ui/toolboxpanel.h"
#include "game/world.h"
#include "terrain.h"
#include "terraintables.h"
#include "temporaryaddress.h"
#include "game/world/worldplayer.h"
#include "game/ai/unitaimodule.h"
#include "dmap.h"
#include "keyname.h"
#include "map.h"
#include "m_s_obj.h"
#include "stat_obj.h"
#include "game/ui/tribeobjectivesdialog.h"
#include "game/ui/tribepanelbutton.h"
#include "t_b_obj.h"
#include "t_c_obj.h"
#include "tcommand.h"
#include "engine/render/sprite.h"
#include "tmasterobject.h"
#include "obj_list.h"
#include "rgesound.h"
#include "tchat.h"
#include "techtree.h"
#include "victoryconditions.h"
#include "game/comm/commhandler/commplayer.h"
#include "ucs2utf8.h"
#include "engine/filesystem/pathutils.h"
#include "game/filetypes/gamefiletype.h"
#include "game/filetypes/savegame/multiplayersavegamefiletype.h"
#include "game/filetypes/savegame/savegamefileextension.h"
#include "game/filetypes/savegame/singleplayersavegamefiletype.h"
#include "game/ui/savefilescreen.h"
#include "game/ui/filescreen.h"
#include "game/ui/mainmenuscreen.h"

// Not reconstructed yet.

// The screen's globals: 0xaf3ddc and 0xaf3ec0, cleared by the constructor
// (0xaf3d98, what the world's +0xc4 makes for the screen: gamescreen.h).
extern int g_forceHelpUpdate;
extern int g_lastHelpShownTime;
// Set once the window's close has been asked for (0xaf3d94).
extern int g_quitRequested;
// Set while the game runs without its sounds (0xaeefbc); the tech tree's
// hotkey is not taken then.
extern bool g_isGeneratingMap;
// A flag 0x6c1cf0 tests (0xaf3d9c, among the screen's globals); nothing
// writes it.
extern int DAT_00af3d9c;
// The frame rate's Alt+F5 asked once more while shown (0xaf2d7c,
// game/game.cpp; the game's frame reads it).
extern int g_frameRateToggledTwice;
// Set when a command quits the game (0xaef014, game/basegame.cpp).
extern int g_endedByDesync;
// A colour 0x6c1b90 gives the objectives' text (0xada838, after the
// interface's colours; zero in the file, and nothing found that sets it).
extern ui::Color DAT_00ada838;

// The buttons' borders of a bevel (engine/ui/buttonlook.cpp).
std::array<ref_ptr<ui::Border>, 4> FUN_00470b00(int thick, const std::array<ui::Color, 6> &colors, int colorIndex,
                                                int width);

// The comm handler's +0xa24 to +0xa30 are its command log's +0x30 to +0x3c
// (TCommCommandLog's m_viewLock, the watching player's view lock; unk_0x34,
// the kind the watching player's object is made with; m_replaySpeed, the replay's
// speed): reached through m_commandLog, as the browser's
// CommHandler lies 4 bytes later from +0x9ec (libc++'s containers in the
// command queue before it) and a raw +0xa24 misses them there.





// Defined here.

// A line of the scores (0x14 bytes, in an array the scores' work, 0x6c7aa0,
// sorts with compareScoreEntries).
struct ScoreEntry {
    unsigned int m_commPlayer;          // +0x0
    unsigned int m_worldPlayer;         // +0x4
    int m_team;                         // +0x8, numbered from 1 as found
    long m_score;                       // +0xc
    long m_teamScore;                   // +0x10, the team's mean

    ScoreEntry()
        : m_commPlayer(g_nullCommPlayerIndexIncludingGaia.m_value), m_worldPlayer(g_nullWorldPlayerIndex.m_value), m_team(0), m_score(0),
          m_teamScore(0)
    {
    }
};

// The two entries compareScoreEntries last compared.
const void *g_lastScoreCompareSecond;
const void *g_lastScoreCompareFirst;
int compareScoreEntries(const void *first, const void *second);

// 0x422ca0 (static initialiser 432)
// The options (the category at 0xaf3da0). They have no callbacks: the screen
// reads an option's m_set (+0x40) where it needs it, in functions not
// reconstructed yet. FASTREPLAY is read by 0x6c1cf0; REPLAYCONTINUE is only
// written by its constructor. The compiler emits a file's static initialisers
// in the order of their names (??__E<name>@@YAXXZ), and these names sort as
// the executable has them (0x422ca0 the category, 0x422d60 FASTREPLAY,
// 0x422de0 REPLAYCONTINUE). The constructor of FlagCommandLineHandler is
// called out of line (0x53de60, a copy in game/basegame.cpp's code).
static CommandLineCategory s_commandLineOptions("GameScreen");   // 0xaf3da0
// 0x422de0 (static initialiser 433)
static FlagCommandLineHandler s_replayContinue(&s_commandLineOptions, "REPLAYCONTINUE", "???");   // 0xaf3de0
// 0x422d60 (static initialiser 434)
static FlagCommandLineHandler s_fastReplay(&s_commandLineOptions, "FASTREPLAY",
                                           "Super fast replays during extra fast speed");   // 0xaf3e50


// The formatting into a buffer of three arguments, kept out of line here
// (0x6c35f0) as game/game.cpp's of none and two.
unsigned int formatMessage(char *buffer, const char *format, FormatArgument a0, FormatArgument a1, FormatArgument a2);

// Two numbers 0x6c6390 sets back to -1 with the help's state (0xaae124,
// a short, and 0xaae128; both -1 at the start). Nothing else in the
// executable uses them.
// A flag 0x6c1cf0 tests (0xaae120, 1); nothing writes it.
int DAT_00aae120 = 1;
short DAT_00aae124 = -1;
int DAT_00aae128 = -1;

// A text of the string tables, "" when there is none. Inline: the binary
// expands it at every use.
static __forceinline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// A result looked at, through the reference a call's temporary binds to.
static __forceinline void inspectResult(const Result &result)
{
    result.inspected = true;
}

// String's constructor from a text where the executable calls the copy the
// compiler kept out of line (0x43dac0) instead of expanding it (lever bz).
struct OutOfLineString : String {
    __declspec(noinline) OutOfLineString(const char *text) : String(text) {}
};

// A text of the string tables by its key, "" when there is none. Inline.
static inline const char *localizedName(const char *key)
{
    const char *text = g_localization->GetString(key);
    return text != NULL ? text : "";
}

// Whether a class of objects is a military one (the idle military unit's
// search, 0x6c10c0; the keys' 0x6bd430 tests the same classes, written out
// there, where this build would not expand the call).
static inline bool isMilitaryClass(short objectClass)
{
    return objectClass == 0 || objectClass == 6 || objectClass == 0xc || objectClass == 0xd || objectClass == 0x12
           || objectClass == 0x2b || objectClass == 0x16 || objectClass == 0x17 || objectClass == 0x18
           || objectClass == 0x1a || objectClass == 0x1c || objectClass == 0x23 || objectClass == 0x24
           || objectClass == 0x2c || objectClass == 0x2d || objectClass == 0x2e || objectClass == 0x2f
           || objectClass == 0x32 || objectClass == 0x33 || objectClass == 0x36 || objectClass == 0x14
           || objectClass == 0x3b || objectClass == 0x37;
}

// The formatting into a buffer the executable expands, with a size of 0x1000
// whatever the buffer's (as game/ui/statusmessagescreen.cpp's).
static inline unsigned int formatText(char *buffer, const char *format)
{
    return FormatToBuffer(buffer, 0x1000, format, 0, NULL);
}

static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0)
{
    FormatArgument *arguments[] = {&a0};
    return FormatToBuffer(buffer, 0x1000, format, 1, arguments);
}

static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0, FormatArgument a1)
{
    FormatArgument *arguments[] = {&a0, &a1};
    return FormatToBuffer(buffer, 0x1000, format, 2, arguments);
}

static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0, FormatArgument a1,
                                      FormatArgument a2)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2};
    return FormatToBuffer(buffer, 0x1000, format, 3, arguments);
}

static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0, FormatArgument a1,
                                      FormatArgument a2, FormatArgument a3)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2, &a3};
    return FormatToBuffer(buffer, 0x1000, format, 4, arguments);
}

static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0, FormatArgument a1,
                                      FormatArgument a2, FormatArgument a3, FormatArgument a4)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4};
    return FormatToBuffer(buffer, 0x1000, format, 5, arguments);
}

static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0, FormatArgument a1,
                                      FormatArgument a2, FormatArgument a3, FormatArgument a4, FormatArgument a5)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4, &a5};
    return FormatToBuffer(buffer, 0x1000, format, 6, arguments);
}

#define PLAYER (g_game->getViewedPlayer())

// A button's hot key, without Shift, Control or Alt. Inline: the
// executable expands it, through one load of the button.
static inline void setHotKey(ButtonPanel *button, int key)
{
    button->m_hotKey = key;
    button->m_hotKeyShift = 0;
    button->m_hotKeyControl = 0;
    button->m_hotKeyAlt = 0;
}

// 0x6b35b0, 0x6b8c20 (lambda), 0x6b8d60 (lambda)
// The panels in front are made last (the view, the map, the selection's
// panels, the buttons, the texts, the message panels, the tool box), each
// named for the panel system. The shapes are loaded first: without one of
// them the screen stays empty. +0x12c0's two bytes are cleared one by one
// (lever ck): the compiler joins them into the executable's word store.
GameScreen::GameScreen() : ScreenPanel(ui::Position(0, 0), "Game Screen"), unk_0xd9c(0), m_pauseRequest(0, 1)
{
    g_gameScreen = this;
    m_replayEndedCallback.connect(&g_commHandler->m_replayEnded, [this] { m_isReplayFinished = 1; });

    unsigned int now = TimeSystem::GetMilliseconds();
    m_world = reinterpret_cast<World *>(g_game->world.get());
    unk_0x12b0 = 0x7fffffff;
    m_lastIdleVillagerId = 0x7fffffff;
    m_lastIdleMilitaryId = 0x7fffffff;
    unk_0x12bc = 0x7fffffff;
    unk_0x12c0_low = 0;
    unk_0x12c1 = 0;
    unk_0x129c = 0;
    unk_0x12a0 = 0;
    m_chatScrollTopLine = 0;
    m_chatScrollBottomLine = 0;
    m_resetChatScroll = true;
    m_lastChatLine = 0;
    unk_0x12c4 = 0;
    m_groupKeyTime = 0;
    m_lastGroupKeyTime = 0xffff000;
    m_lastGroupKey = -1;
    m_interfaceShape = NULL;
    m_buttonBorderShapeA = NULL;
    unk_0xaa8 = NULL;
    m_buttonBorderShapeB = NULL;
    m_buttonBorderShapeC = NULL;
    m_commandShape = NULL;
    m_techShape = NULL;
    m_unitShape = NULL;
    m_gameButtonShape = NULL;
    m_gameShape = NULL;
    m_cursorShape = NULL;
    m_meetShape = NULL;
    m_miscShape = NULL;
    m_mapShapeB = NULL;
    m_mapShapeC = NULL;
    m_mapShapeD = NULL;
    m_logoShape = NULL;
    m_mapView = NULL;
    m_inventoryPanel = NULL;
    m_objectPanel = NULL;
    m_agePanel = NULL;
    m_fpsPanel = NULL;
    m_watchingViewOptions = NULL;
    unk_0xbb8 = 0;
    m_recordButtonsShape = NULL;
    unk_0xbc0 = 0;
    unk_0xbb8 = 0;
    m_viewlockTitle = NULL;
    m_fogOfWarTitle = NULL;
    m_demoloopTitle = NULL;
    m_viewlockButton = NULL;
    m_fogOfWarButton = NULL;
    m_demoloopButton = NULL;
    m_pauseButton = NULL;
    m_restartButton = NULL;
    m_speedupButton = NULL;
    m_extraSpeedupButton = NULL;
    m_slowdownButton = NULL;
    m_defaultSpeedButton = NULL;
    m_prevChapterButton = NULL;
    m_nextChapterButton = NULL;
    m_textLinePanel = NULL;
    m_instructionsPanels[0] = NULL;
    m_instructionsPanels[1] = NULL;
    m_instructionsPanels[2] = NULL;
    m_rolloverHelpPanel = NULL;
    m_quitMessagePanel = NULL;
    m_objectivesChangedText = NULL;
    m_timePanel = NULL;
    m_perfPanel = NULL;
    m_treatyCountdown = NULL;
    m_messagePanels[0] = NULL;
    m_messagePanels[1] = NULL;
    m_messagePanels[2] = NULL;
    m_messagePanels[3] = NULL;
    m_messagePanels[4] = NULL;
    m_messagePanels[5] = NULL;
    m_toolBox = NULL;
    m_waitCursor = false;
    m_typedCheatLength = 0;
    m_typedCheat[0] = 0;
    m_selectedObject = 0;
    m_researchableTechs = 0;
    m_buildingUnits = 0;
    m_trainableUnits = 0;
    unk_0xd70 = 0;
    unk_0x11f0 = 0;
    unk_0x11f8 = 0;
    unk_0x11fc = 0;
    unk_0x1200 = 0;
    unk_0x1204 = 0;
    unk_0x1208 = 0;
    unk_0x120c = 0;
    unk_0x1210 = 0;
    unk_0x11f4 = 1;
    clearFoundCarriers(0);
    clearFoundCarriers(1);
    unk_0x27c = 0;
    unk_0x280 = 0;
    unk_0x284 = 0;
    m_commandButtonsKind = 0;
    unk_0x128c = 1;
    m_hasNewChatLine = 0;
    unk_0x1294 = 0;
    m_scoreMode = 0;
    m_statisticsKind = 0;
    for (int i = 0; i < 5; i++) {
        unk_0x288[i] = 0;
        unk_0x29c[i] = 0;
    }
    for (int i = 0; i < 6; i++)
        m_buildingShapes[i] = NULL;
    g_forceHelpUpdate = 0;
    for (int i = 0; i < 29; i++)
        m_buttons[i] = NULL;
    g_lastHelpShownTime = 0;
    m_pauseText = NULL;
    for (int i = 0; i < 10; i++)
        m_countdownClocks[i] = NULL;
    for (int i = 0; i < 8; i++)
        m_chatPanels[i] = NULL;
    m_chatWordWrapPanel = NULL;
    m_chatPanelCount = 8;
    unk_0xd74 = 0;
    unk_0xd78 = 0;
    unk_0xd48 = g_game->prog_info->unk_0x384;
    m_lastWorldUpdateTime = now;
    unk_0x12c8 = now;
    unk_0xd54 = now;
    unk_0xd50 = 333;
    m_needsRedraw = 0;
    unk_0xd7c = -1;
    m_terrainSoundInterval = 0;
    m_terrainSoundChecked = 0;
    m_terrainSoundPlaying = 0;
    m_terrainSoundStarted = 0;
    m_helpMouseX = -1;
    m_helpMouseY = -1;
    m_helpRestStartTime = 0;
    m_helpPanel = 0;
    unk_0xda4 = 0;
    unk_0xda8 = 0;
    m_isRolloverHelp = 0;
    m_helpUnitOrTechId = 0;
    m_helpIsTech = false;
    m_helpStringId = -2;
    m_helpNameStringId = -2;
    m_helpText[0] = '\0';
    m_shownAge = 0;
    m_shownCulture = -1;
    m_interfaceWidth = 0;
    m_gameEndTime = 0;
    m_isEndRevealPending = 0;
    m_shownChatLineCount = 0;
    unk_0x11d8 = 100;
    unk_0x11dc = now;
    unk_0x11e0 = 1000;
    unk_0x11e4 = now;
    m_hasResigned = 0;
    m_countdownClocksChanged = 1;
    m_scoreRefreshInterval = 1000;
    m_lastScoreRefreshTime = now;
    m_isFollowingSelection = 0;
    m_isGameOver = 0;
    m_isReplayFinished = 0;
    m_replayTimeLeft = 0;
    m_lastSpeedChangeTime = 0;
    m_lastPauseTime = 0;
    m_isDiplomacyFlashing = false;
    m_diplomacyFlashTime = 0;
    m_objectivesFlashTime = 0;
    unk_0x12c2 = false;
    unk_0x12d0 = 0;
    m_savedProgramMode = 0;
    m_clockPlayers[0] = 0;
    m_clockPlayers[1] = 0;
    m_clockPlayers[2] = 0;
    m_clockPlayers[3] = 0;
    m_clockPlayers[4] = 0;
    m_clockPlayers[5] = 0;
    m_clockPlayers[6] = 0;
    m_clockPlayers[7] = 0;
    m_clockPlayers[8] = 0;
    m_clockPlayers[9] = 0;

    setup("scr6", 0xc388, 0);
    load_shape(&m_unitShape, "ico_unit.shp", 0xc62a);
    load_shape(&m_techShape, "btntech.shp", 0xc629);
    load_shape(&m_commandShape, "btncmd.shp", 0xc621);
    for (int i = 1; i < 6; i++)
        load_shape(&m_buildingShapes[i], "ico_bld2.shp", 0xc612);
    m_buildingShapes[0] = m_buildingShapes[1];
    if (!load_shape(&m_gameButtonShape, "btngame.shp", 0xc63f) ||
        !load_shape(&m_gameButtonShape2x, "btngame2x.shp", 0xc642) ||
        !load_shape(&m_gameShape, "ico_game.shp", 0xc640) || !load_shape(&m_cursorShape, "mcursors.shp", 0xc738) ||
        !load_shape(&m_meetShape, "meet.shp", 0xcf12) || !load_shape(&m_mapShapeB, "icomap_b.slp", 0xc664) ||
        !load_shape(&m_mapShapeC, "icomap_c.slp", 0xc665) || !load_shape(&m_mapShapeD, "icomap_d.slp", 0xc666) ||
        !load_shape(&m_logoShape, "c_logo.slp", 0xcfd7) || !load_shape(&m_miscShape, "ico_misc.shp", 0xcf13))
        return;

    // The view of the world, and the map.
    m_mainView = new TRIBE_Main_View(this, ui::Rect(), true);
    m_mainView->set_name("TRIBE_Main_View");
    set_focus_child(m_mainView);
    m_mainView->set_world(m_world);
    m_mainView->set_player(static_cast<WorldPlayer *>(PLAYER));
    m_mainView->followObjects();
    m_mapView = new TRIBE_Diamond_Map_View(this);
    m_mapView->set_name("Diamond_Map_View");
    m_mapView->set_area(0, 0, 0, 0, false, 0, g_game->map_save_area);
    m_mapView->set_world(m_world);
    m_mapView->set_player(static_cast<WorldPlayer *>(PLAYER));
    m_mapView->m_view = m_mainView;

    // The panels of the selection.
    const ui::Font *font = g_fontManager->GetFont(11);
    m_inventoryPanel = new TRIBE_Panel_Inven(m_renderArea, this, font, static_cast<WorldPlayer *>(PLAYER));
    m_inventoryPanel->set_name("Panel_Inven");
    font = g_fontManager->GetFont(7);
    m_objectPanel = new TRIBE_Panel_Object(m_renderArea, this, font, m_gameButtonShape, m_unitShape,
                                           m_buildingShapes, static_cast<WorldPlayer *>(PLAYER));
    m_objectPanel->set_name("Panel_Object");

    // The buttons.
    font = g_fontManager->GetFont(6);
    ref_ptr<SoundTrigger> sound = g_gameSoundEffectsManager->GetSound(1);
    for (int i = 0; i < 29; i++) {
        m_buttons[i] = new TRIBE_Panel_Button(m_renderArea, this, sound, font, m_gameButtonShape.pointer);
        m_buttons[i]->set_name(String("buttons[%d]", i).cString());
        m_buttons[i]->SetTextColors(0, ui::Color(0xffffff, false), ui::Color(0, false));
        m_buttons[i]->set_game_sound(1);
    }
    std::array<ref_ptr<ui::Border>, 4> borders = FUN_00470b00(0, GetBevelColors(), 1, 2);

    m_buttons[27]->set_notify_info(0, 0xa8, 0);
    m_buttons[27]->setTextId(0x1031);
    m_buttons[27]->set_help_info(PanelHelp(localizedText(0x1351), -1));
    m_buttons[27]->m_drawStyle = 100;
    m_buttons[27]->m_drawType = 2;
    m_buttons[27]->m_shape = 0;
    m_buttons[27]->set_picture(m_gameButtonShape2x.pointer, 8, 1);
    m_buttons[27]->SetStateBorders(borders);
    setButtonTextAndHotKey(m_buttons[27], 0, 0xa8, 0, g_game->getStringText(0x1031), 0);

    m_buttons[15]->set_notify_info(0, 0xd, 0);
    m_buttons[15]->setTextId(0x1011);
    m_buttons[15]->set_help_info(PanelHelp(localizedText(0x1331), -1));
    m_buttons[15]->m_drawStyle = 100;
    m_buttons[15]->m_drawType = 2;
    m_buttons[15]->m_shape = 0;
    m_buttons[15]->set_picture(m_gameButtonShape2x.pointer, 2, 1);
    m_buttons[15]->SetStateBorders(borders);
    setButtonTextAndHotKey(m_buttons[15], 0, 0xd, 0, g_game->getStringText(0x1011), 0);

    m_buttons[16]->set_notify_info(0, 0xe, 0);
    m_buttons[16]->setTextId(0x1012);
    m_buttons[16]->set_help_info(PanelHelp(localizedText(0x1332), -1));
    m_buttons[16]->m_drawStyle = 100;
    m_buttons[16]->m_drawType = 2;
    m_buttons[16]->m_shape = 0;
    m_buttons[16]->set_picture(m_gameButtonShape2x.pointer, 6, 1);
    m_buttons[16]->SetStateBorders(borders);
    setButtonTextAndHotKey(m_buttons[16], 0, 0xe, 0, g_game->getStringText(0x1012), 0);

    m_buttons[17]->set_notify_info(0, 0xf, 0);
    m_buttons[17]->setTextId(0x1013);
    m_buttons[17]->set_help_info(PanelHelp(localizedText(0x1333), -1));
    m_buttons[17]->m_drawStyle = 100;
    m_buttons[17]->m_drawType = 2;
    m_buttons[17]->m_shape = 0;
    m_buttons[17]->set_picture(m_gameButtonShape2x.pointer, 0, 1);
    m_buttons[17]->SetStateBorders(borders);
    setButtonTextAndHotKey(m_buttons[17], 0, 0xf, 0, g_game->getStringText(0x1013), 0);

    m_buttons[20]->set_notify_info(0, 0x95, 0);
    m_buttons[20]->setTextId(0x9ca5);
    m_buttons[20]->set_help_info(PanelHelp(localizedText(0xa08d), -1));
    m_buttons[20]->m_drawStyle = 100;
    m_buttons[20]->m_drawType = 2;
    m_buttons[20]->m_shape = 0;
    m_buttons[20]->set_picture(m_gameButtonShape2x.pointer, 4, 1);
    m_buttons[20]->SetStateBorders(borders);
    setButtonTextAndHotKey(m_buttons[20], 0, 0x95, 0, g_game->getStringText(0x9ca5), 0);
    setHotKey(m_buttons[20], 0);

    m_buttons[19]->set_notify_info(0, 0x18, 0);
    m_buttons[19]->m_drawStyle = 100;
    m_buttons[19]->m_drawType = 2;
    m_buttons[19]->m_shape = 0;
    m_buttons[19]->setHighlighted();
    m_buttons[19]->set_picture(0, m_gameShape, 6);
    if (!m_world->m_scoreDisplayOn) {
        setButtonTextAndHotKey(m_buttons[19], 0, 0x18, 0, g_game->getStringText(0x1014), 0);
        m_buttons[19]->set_help_info(PanelHelp(localizedText(0x1334), -1));
    } else {
        setButtonTextAndHotKey(m_buttons[19], 0, 0x18, 0, g_game->getStringText(0x1015), 0);
        m_buttons[19]->set_help_info(PanelHelp(localizedText(0x1335), -1));
    }

    // The three views of the diplomacy and the statistics: one of them at a
    // time.
    m_buttons[22]->set_notify_info(0, 0x28, 0);
    m_buttons[22]->set_notify_info(1, 0x28, 0);
    m_buttons[22]->setTextId(0x9c72);
    m_buttons[22]->set_help_info(PanelHelp(localizedText(0xa05a), -1));
    m_buttons[22]->m_drawStyle = 100;
    m_buttons[22]->m_drawType = 2;
    m_buttons[22]->m_shape = 0;
    m_buttons[22]->setHighlighted();
    m_buttons[22]->set_picture(0, m_gameShape, 8);
    m_buttons[22]->set_picture(1, m_gameShape, 8);
    setButtonTextAndHotKey(m_buttons[22], 0, 0x28, 0, g_game->getStringText(0x9c72), 0);

    m_buttons[23]->set_notify_info(0, 0x29, 0);
    m_buttons[23]->set_notify_info(1, 0x29, 0);
    m_buttons[23]->setTextId(0x9c73);
    m_buttons[23]->set_help_info(PanelHelp(localizedText(0xa05b), -1));
    m_buttons[23]->m_drawStyle = 100;
    m_buttons[23]->m_drawType = 2;
    m_buttons[23]->m_shape = 0;
    m_buttons[23]->setHighlighted();
    m_buttons[23]->set_picture(0, m_gameShape, 4);
    m_buttons[23]->set_picture(1, m_gameShape, 4);
    setButtonTextAndHotKey(m_buttons[23], 0, 0x29, 0, g_game->getStringText(0x9c73), 0);

    m_buttons[24]->set_notify_info(0, 0x2a, 0);
    m_buttons[24]->set_notify_info(1, 0x2a, 0);
    m_buttons[24]->setTextId(0x9c75);
    m_buttons[24]->set_help_info(PanelHelp(localizedText(0xa05d), -1));
    m_buttons[24]->m_drawStyle = 100;
    m_buttons[24]->m_drawType = 2;
    m_buttons[24]->m_shape = 0;
    m_buttons[24]->setHighlighted();
    m_buttons[24]->set_picture(0, m_gameShape, 10);
    m_buttons[24]->set_picture(1, m_gameShape, 10);
    setButtonTextAndHotKey(m_buttons[24], 0, 0x2a, 0, g_game->getStringText(0x9c75), 0);
    for (int i = 0; i < 3; i++)
        m_buttons[22 + i]->set_radio_info(reinterpret_cast<ButtonPanel **>(&m_buttons[22]), 3);
    m_buttons[22]->set_radio_button();
    m_buttons[21]->set_visible(0);

    m_buttons[25]->set_notify_info(0, 0xa1, 0);
    m_buttons[25]->setTextId(0x9cac);
    m_buttons[25]->set_help_info(PanelHelp(localizedText(0xa094), -1));
    m_buttons[25]->m_drawStyle = 100;
    m_buttons[25]->m_drawType = 2;
    m_buttons[25]->m_shape = 0;
    m_buttons[25]->setHighlighted();
    m_buttons[25]->set_picture(0, m_gameShape, 12);
    setButtonTextAndHotKey(m_buttons[25], 0, 0xa1, 0, g_game->getStringText(0x9cac), 0);

    m_buttons[26]->set_notify_info(0, 0x32, 0);
    m_buttons[26]->setTextId(0x102c);
    m_buttons[26]->set_help_info(PanelHelp(localizedText(0x134c), -1));
    m_buttons[26]->m_drawStyle = 100;
    m_buttons[26]->m_drawType = 2;
    m_buttons[26]->m_shape = 0;
    m_buttons[26]->setHighlighted();
    m_buttons[26]->set_picture(0, m_gameShape, 14);
    m_buttons[26]->set_visible(!m_world->isWatching());
    setButtonTextAndHotKey(m_buttons[26], 0, 0x32, 0, g_game->getStringText(0x102c), 0);

    if (g_registryOptions->getNumberOption(11) != 0) {
        m_buttons[18]->set_notify_info(0, 0xa2, 0);
        m_buttons[18]->setTextId(0x9cae);
        m_buttons[18]->set_help_info(PanelHelp(localizedText(0xa096), -1));
        setButtonTextAndHotKey(m_buttons[18], 0, 0xa2, 0, g_game->getStringText(0x9cae), 0);
    } else {
        m_buttons[18]->set_notify_info(0, 0x15, 0);
        m_buttons[18]->setTextId(0x9cad);
        m_buttons[18]->set_help_info(PanelHelp(localizedText(0xa095), -1));
        setButtonTextAndHotKey(m_buttons[18], 0, 0x15, 0, g_game->getStringText(0x9cad), 0);
    }
    m_buttons[18]->m_drawStyle = 100;
    m_buttons[18]->m_drawType = 2;
    m_buttons[18]->m_shape = 0;
    m_buttons[18]->setHighlighted();
    m_buttons[18]->set_picture(0, m_gameShape, 0);

    if (g_registryOptions->getNumberOption(2) != 0) {
        m_buttons[28]->set_notify_info(0, 0xa9, 0);
        m_buttons[28]->setTextId(0x1021);
        m_buttons[28]->set_help_info(PanelHelp(localizedText(0x1341), -1));
        setButtonTextAndHotKey(m_buttons[28], 0, 0xa6, 0, g_game->getStringText(0x1021), 0);
    } else {
        m_buttons[28]->set_notify_info(0, 0xa6, 0);
        m_buttons[28]->setTextId(0x1020);
        m_buttons[28]->set_help_info(PanelHelp(localizedText(0x1340), -1));
        setButtonTextAndHotKey(m_buttons[28], 0, 0xa6, 0, g_game->getStringText(0x1020), 0);
    }
    m_buttons[28]->m_drawStyle = 100;
    m_buttons[28]->m_drawType = 2;
    m_buttons[28]->m_shape = 0;
    m_buttons[28]->setHighlighted();
    m_buttons[28]->set_picture(0, m_gameShape, 16);

    // The market's two labels, Sell: and Buy:.
    String text(g_game->getStringText(0x50aa));
    create_text(this, &m_sellLabel, text.cString(), 0, 0x299, 0x4c, 0x28, 11, false, false, true);
    static_cast<TextPanel *>(m_sellLabel)->set_alignment(2, 0, 0);
    m_sellLabel->set_visible(0);
    text = g_game->getStringText(0x50ac);
    create_text(this, &m_buyLabel, text.cString(), 0, 0x2c2, 0x4c, 0x28, 11, false, false, true);
    static_cast<TextPanel *>(m_buyLabel)->set_alignment(2, 0, 0);
    m_buyLabel->set_visible(0);

    // The message panels over the view.
    font = g_fontManager->GetFont(11);
    m_textLinePanel = new TMessagePanel(m_mainView, font, 0);
    m_textLinePanel->set_name("text_line_panel");
    m_textLinePanel->setLayout(2, 1, 1);
    font = g_fontManager->GetFont(22);
    for (int i = 0; i < 3; i++) {
        m_instructionsPanels[i] = new TMessagePanel(m_mainView, font, 0);
        m_instructionsPanels[i]->set_name(String("instructions_panel[%d]", i).cString());
        m_instructionsPanels[i]->setLayout(2, 0, 1);
    }
    m_instructionsPanels[0]->m_groupPanel1 = m_instructionsPanels[1];
    m_instructionsPanels[0]->m_groupPanel2 = m_instructionsPanels[2];
    m_instructionsPanels[1]->m_groupPanel1 = m_instructionsPanels[0];
    m_instructionsPanels[1]->m_groupPanel2 = m_instructionsPanels[2];
    m_instructionsPanels[2]->m_groupPanel1 = m_instructionsPanels[0];
    m_instructionsPanels[2]->m_groupPanel2 = m_instructionsPanels[1];

    create_text(m_mainView, &m_rolloverHelpPanel, "", 0, 0, 0, 0, 11, false, false, true);
    if (m_rolloverHelpPanel != NULL) {
        m_rolloverHelpPanel->set_name("rollover_help_panel");
        static_cast<TextPanel *>(m_rolloverHelpPanel)->set_colors(ui::Color(0xffffff, false), ui::Color(0, false));
        static_cast<TextPanel *>(m_rolloverHelpPanel)
            ->m_look.SetBackground(new ui::SolidColorDrawable(ui::Color(0x7f000000, false)));
        FontSet fonts;
        fonts.m_fonts[0] = g_fontManager->GetFont(10);
        fonts.m_fonts[1] = g_fontManager->GetFont(17);
        fonts.m_fonts[2] = g_fontManager->GetFont(18);
        fonts.m_fonts[3] = g_fontManager->GetFont(19);
        static_cast<TextPanel *>(m_rolloverHelpPanel)->set_fonts(fonts);
        m_rolloverHelpPanel->set_visible(0);
    }
    create_text(m_mainView, &m_quitMessagePanel, 0x232e, 0, 0, 600, 60, 11, true, true, false);
    if (m_quitMessagePanel != NULL) {
        m_quitMessagePanel->set_name("quit_message_panel");
        static_cast<TextPanel *>(m_quitMessagePanel)->set_colors(ui::Color(0xffffff, false), ui::Color(0, false));
        m_quitMessagePanel->set_visible(0);
    }
    create_text(m_mainView, &m_objectivesChangedText, -2, 0, 0, 300, 20, 22, true, false, false);
    m_objectivesChangedText->set_name("objectives_changed_text");
    create_text(m_mainView, &m_pauseText, 0x2329, 0, 0, 600, 60, 1, true, true, false);
    if (m_pauseText != NULL) {
        m_pauseText->set_name("pause_text");
        static_cast<TextPanel *>(m_pauseText)->set_colors(ui::Color(0xffffff, false), ui::Color(0, false));
        m_pauseText->set_visible(0);
        static_cast<TextPanel *>(m_pauseText)->m_look.SetBackground(ui::g_nullDrawable.pointer);
    }

    // The clocks.
    m_timePanel = new TRIBE_Panel_Time(m_mainView);
    m_timePanel->set_name("time_panel");
    m_timePanel->set_visible(0);
    m_perfPanel = new TRIBE_Panel_Performance(m_renderArea, m_mainView);
    m_perfPanel->set_name("perf_panel");
    m_perfPanel->set_visible(0);
    m_treatyCountdown = new TextPanel(m_mainView, ui::Rect());
    m_treatyCountdown->set_name("treaty_countdown");
    m_treatyCountdown->set_visible(m_world->isTreatyOn());
    m_treatyCountdown->m_styles[0] = ui::TextStyle(g_uiColors[ColorPreset::White], g_uiColors[ColorPreset::Black],
                                                   ui::TextStyle::Outlined);
    for (int i = 0; i < 10; i++) {
        m_countdownClocks[i] = new TRIBE_Panel_Time(m_mainView);
        m_countdownClocks[i]->set_name(String("countdown_clock[%d]", i).cString());
        m_countdownClocks[i]->set_visible(0);
    }

    // The messages and the chat.
    sound = g_gameSoundEffectsManager->GetSound(1);
    font = g_fontManager->GetFont(11);
    m_messagePanels[0] = new TMessagePanel(m_mainView, font, 0);
    m_messagePanels[1] = new TMessagePanel(m_mainView, font, 0);
    m_messagePanels[2] = new TMessagePanel(m_mainView, font, 0);
    m_messagePanels[3] = new TMessagePanel(m_mainView, font, 0);
    m_messagePanels[4] = new TMessagePanel(m_mainView, font, 0);
    m_messagePanels[5] = new TMessagePanel(m_mainView, font, 0);
    m_messagePanels[0]->set_name("message_panel");
    m_messagePanels[1]->set_name("message_panel2");
    m_messagePanels[2]->set_name("message_panel3");
    m_messagePanels[3]->set_name("message_panel4");
    m_messagePanels[4]->set_name("message_panel5");
    m_messagePanels[5]->set_name("message_panel6");
    for (int i = 0; i < 8; i++) {
        m_chatPanels[i] = new TMessagePanel(m_mainView, font, 0);
        m_chatPanels[i]->set_name(String("chat_panel[%d]", i).cString());
    }
    m_chatWordWrapPanel = new TextPanel(m_mainView, ui::Rect());
    m_chatWordWrapPanel->set_font(font);
    m_chatWordWrapPanel->set_name("chat_word_wrap_panel");
    m_chatWordWrapPanel->set_visible(0);

    // The age and the frame rate.
    font = g_fontManager->GetFont(11);
    m_agePanel = new TextPanel(this, ui::Rect());
    m_agePanel->set_font(font);
    m_agePanel->set_name("age_panel");
    m_agePanel->set_alignment(0, 0, 0);
    font = g_fontManager->GetFont(10);
    m_fpsPanel = new TextPanel(this, ui::Rect(0, 0, 10, 10));
    m_fpsPanel->set_font(font);
    m_fpsPanel->m_look.SetBackground(ui::g_nullDrawable.pointer);
    m_fpsPanel->set_name("fps_panel");
    m_fpsPanel->set_alignment(1, 0, 0);
    m_fpsPanel->set_visible(g_game->frame_rate_shown);
    m_inventoryPanel->set_visible(g_game->frame_rate_shown == 0);
    m_agePanel->set_visible(g_game->frame_rate_shown == 0);

    // The scores.
    font = g_fontManager->GetFont(11);
    g_game->getGameOptions().pointer->getNumPlayingPlayers();
    for (unsigned int i = 0; i < 15; i++) {
        m_scorePanels[i] = new TMessagePanel(m_mainView, font, 0);
        m_scorePanels[i].get()->set_name(String("mScorePanels[%d]", i).cString());
    }

    // The tool box.
    font = g_fontManager->GetFont(7);
    sound = g_gameSoundEffectsManager->GetSound(1);
    m_toolBox = new ToolBoxPanel(m_renderArea, m_mainView, 0, 0, 0, 0, font, sound, this, m_mainView, m_mapView);
    m_toolBox->set_name("tool_box");
    m_toolBox->set_visible(0);
    for (int i = 0; i < 29; i++)
        m_buttons[i]->move_to_top();

    // What a watching player is shown.
    int watching = 0;
    if (m_world->isInReplay())
        watching = g_commHandler->m_commandLog.unk_0x34;
    else if (m_world->isLocalPlayerSpectator())
        watching = g_game->getGameOptions().pointer->mVisibility;
    m_watchingViewOptions = new WatchingViewOptions(watching);
    if (!load_shape(&m_recordButtonsShape, "RECOBUTT.SLP", 0xcf10))
        return;

    // The buttons of a recorded game.
    font = g_fontManager->GetFont(11);
    sound = g_gameSoundEffectsManager->GetSound(0);
    m_restartButton = new TRIBE_Panel_Button(m_renderArea, this, sound, font, m_gameButtonShape.pointer);
    m_viewlockButton = new TRIBE_Panel_Button(m_renderArea, this, sound, font, m_gameButtonShape.pointer);
    m_fogOfWarButton = new TRIBE_Panel_Button(m_renderArea, this, sound, font, m_gameButtonShape.pointer);
    m_demoloopButton = new TRIBE_Panel_Button(m_renderArea, this, sound, font, m_gameButtonShape.pointer);
    m_pauseButton = new TRIBE_Panel_Button(m_renderArea, this, sound, font, m_gameButtonShape.pointer);
    m_speedupButton = new TRIBE_Panel_Button(m_renderArea, this, sound, font, m_gameButtonShape.pointer);
    m_extraSpeedupButton = new TRIBE_Panel_Button(m_renderArea, this, sound, font, m_gameButtonShape.pointer);
    m_slowdownButton = new TRIBE_Panel_Button(m_renderArea, this, sound, font, m_gameButtonShape.pointer);
    m_defaultSpeedButton = new TRIBE_Panel_Button(m_renderArea, this, sound, font, m_gameButtonShape.pointer);
    m_prevChapterButton = new TRIBE_Panel_Button(m_renderArea, this, sound, font, m_gameButtonShape.pointer);
    m_nextChapterButton = new TRIBE_Panel_Button(m_renderArea, this, sound, font, m_gameButtonShape.pointer);
    m_restartButton->set_name("restart_button");
    m_viewlockButton->set_name("viewlock_button");
    m_fogOfWarButton->set_name("fog_of_war_button");
    m_demoloopButton->set_name("demoloop_button");
    m_pauseButton->set_name("pause_button");
    m_speedupButton->set_name("speedup_button");
    m_extraSpeedupButton->set_name("extra_speedup_button");
    m_slowdownButton->set_name("slowdown_button");
    m_defaultSpeedButton->set_name("default_speed_button");
    m_prevChapterButton->set_name("prev_chapter_button");
    m_nextChapterButton->set_name("next_chapter_button");
    m_restartButton->m_drawStyle = 100;
    m_restartButton->m_shape = 0;
    m_restartButton->m_drawType = 4;
    m_restartButton->set_help_info(PanelHelp(localizedText(0x5ff4), 0));
    m_viewlockButton->m_drawStyle = 100;
    m_viewlockButton->m_shape = 0;
    m_viewlockButton->m_drawType = 4;
    m_viewlockButton->set_face_count(2);
    m_viewlockButton->set_picture(0, m_buttonPics, 0);
    m_viewlockButton->set_picture(1, m_buttonPics, 2);
    m_viewlockButton->SetStateBorders(borders);
    m_viewlockButton->set_help_info(PanelHelp(localizedText(0x5ff5), 0));
    m_fogOfWarButton->m_drawStyle = 100;
    m_fogOfWarButton->m_shape = 0;
    m_fogOfWarButton->m_drawType = 4;
    m_fogOfWarButton->set_face_count(2);
    m_fogOfWarButton->set_picture(0, m_buttonPics, 0);
    m_fogOfWarButton->set_picture(1, m_buttonPics, 2);
    m_fogOfWarButton->SetStateBorders(borders);
    m_fogOfWarButton->set_help_info(PanelHelp(localizedText(0x5ff6), 0));
    m_demoloopButton->m_drawStyle = 100;
    m_demoloopButton->m_shape = 0;
    m_demoloopButton->m_drawType = 4;
    m_demoloopButton->set_face_count(2);
    m_demoloopButton->set_picture(0, m_buttonPics, 0);
    m_demoloopButton->set_picture(1, m_buttonPics, 2);
    m_demoloopButton->SetStateBorders(borders);
    m_demoloopButton->set_help_info(PanelHelp(localizedText(0x5ff7), 0));
    m_pauseButton->m_drawStyle = 100;
    m_pauseButton->m_shape = 0;
    m_pauseButton->m_drawType = 4;
    m_pauseButton->set_help_info(PanelHelp(localizedText(0x5ff8), 0));
    m_speedupButton->m_drawStyle = 100;
    m_speedupButton->m_shape = 0;
    m_speedupButton->m_drawType = 4;
    m_speedupButton->set_help_info(PanelHelp(localizedText(0x5ff9), 0));
    m_extraSpeedupButton->m_drawStyle = 100;
    m_extraSpeedupButton->m_shape = 0;
    m_extraSpeedupButton->m_drawType = 4;
    m_extraSpeedupButton->set_help_info(PanelHelp(localizedText(0x5ff9), 0));
    m_slowdownButton->m_drawStyle = 100;
    m_slowdownButton->m_shape = 0;
    m_slowdownButton->m_drawType = 4;
    m_slowdownButton->set_help_info(PanelHelp(localizedText(0x5ffa), 0));
    m_defaultSpeedButton->m_drawStyle = 100;
    m_defaultSpeedButton->m_shape = 0;
    m_defaultSpeedButton->m_drawType = 4;
    m_defaultSpeedButton->set_help_info(PanelHelp(localizedText(0x5ffb), 0));
    m_prevChapterButton->m_drawStyle = 100;
    m_prevChapterButton->m_shape = 0;
    m_prevChapterButton->m_drawType = 4;
    m_prevChapterButton->set_help_info(PanelHelp(localizedText(0x5ffd), 0));
    m_nextChapterButton->m_drawStyle = 100;
    m_nextChapterButton->m_shape = 0;
    m_nextChapterButton->m_drawType = 4;
    m_nextChapterButton->set_help_info(PanelHelp(localizedText(0x5ffe), 0));
    create_text(this, &m_viewlockTitle, 0x2f48, 100, 100, 300, 30, 11, false, false, true);
    create_text(this, &m_fogOfWarTitle, 0x2f46, 100, 100, 300, 30, 11, false, false, true);
    create_text(this, &m_demoloopTitle, 0x2f47, 100, 100, 100, 30, 11, false, false, true);
    m_watchingPlayerDrop = create_drop_down(this, 0x20, 0x1e, 0x8a, 0x18, 11, NULL);
    m_watchingPlayerDrop.get()->set_help_info(PanelHelp(localizedText(0x5ffc), 0));
    m_watchingPlayerDrop.get()->set_name("watching_player_drop");
    m_watchingPlayerDrop.get()->m_list->m_look.SetBackground(new ui::SolidColorDrawable(ui::Color(0x3d, true)));
    m_watchingPlayerDrop.get()->m_onSelect = [this](int value) { onWatchingPlayerChosen(value); };
    m_viewlockTitle->set_name("viewlock_title");
    m_fogOfWarTitle->set_name("fog_of_war_title");
    m_demoloopTitle->set_name("demoloop_title");
    TRIBE_Panel_Button *speeds[5] = {m_pauseButton, m_speedupButton, m_extraSpeedupButton, m_slowdownButton,
                                     m_defaultSpeedButton};
    for (int i = 0; i < 5; i++)
        speeds[i]->set_radio_info(reinterpret_cast<ButtonPanel **>(speeds), 5);
    g_commHandler->m_commandLog.m_replaySpeed = 1;
    m_defaultSpeedButton->set_radio_button();
    m_restartButton->set_picture(0, m_recordButtonsShape, 0);
    m_restartButton->m_drawType = 1;
    m_pauseButton->set_picture(0, m_recordButtonsShape, 2);
    m_pauseButton->set_picture(1, m_recordButtonsShape, 2);
    m_pauseButton->m_drawType = 1;
    m_slowdownButton->set_picture(0, m_recordButtonsShape, 4);
    m_slowdownButton->set_picture(1, m_recordButtonsShape, 4);
    m_slowdownButton->m_drawType = 1;
    m_defaultSpeedButton->set_picture(0, m_recordButtonsShape, 6);
    m_defaultSpeedButton->set_picture(1, m_recordButtonsShape, 6);
    m_defaultSpeedButton->m_drawType = 1;
    m_speedupButton->set_picture(0, m_recordButtonsShape, 8);
    m_speedupButton->set_picture(1, m_recordButtonsShape, 8);
    m_speedupButton->m_drawType = 1;
    m_extraSpeedupButton->set_picture(0, m_recordButtonsShape, 8);
    m_extraSpeedupButton->set_picture(1, m_recordButtonsShape, 8);
    m_extraSpeedupButton->m_drawType = 1;
    m_prevChapterButton->set_picture(0, m_recordButtonsShape, 0);
    m_prevChapterButton->m_drawType = 1;
    m_nextChapterButton->set_picture(0, m_recordButtonsShape, 10);
    m_nextChapterButton->m_drawType = 1;
    static_cast<TextPanel *>(m_viewlockTitle)->m_styles[0].m_style = ui::TextStyle::Outlined;
    static_cast<TextPanel *>(m_fogOfWarTitle)->m_styles[0].m_style = ui::TextStyle::Outlined;
    static_cast<TextPanel *>(m_demoloopTitle)->m_styles[0].m_style = ui::TextStyle::Outlined;

    refreshReplayControls();
    setShownPlayer(WorldPlayerIndexIncludingGaia(PLAYER->m_index));
    set_focus_child(m_mainView);
    m_terrainSoundInterval = 20000;
    m_terrainSoundChecked = now;
    m_timePanel->start();
    m_timePanel->setMode(0, 0);
    m_perfPanel->start();
    m_perfPanel->setMode(0, 0);
    for (int i = 0; i < 10; i++) {
        m_countdownClocks[i]->start();
        m_countdownClocks[i]->setMode(0, 0);
    }
    refreshCountdownClocks();
    if (m_world->m_timeDisplayOn)
        setTimeDisplayOn(true);
    g_gatherPointFlag = m_world->m_particleSystem->addSpriteParticle(0xb92, 0.0f, 0.0f, 0.0f, 0, 0x13, 0, -1);
    showAdvancedButtons();
    PlayerProfiles *profiles = g_playerProfileManager->m_profiles.pointer;
    PlayerProfile *profile = profiles->m_profiles[profiles->m_current].pointer;
    setScoreDisplay(profile->m_screenOptions.mScoreDisplayOn, profile->m_screenOptions.mScoreMode);
    setTimeDisplayOn(profile->m_screenOptions.mTimeDisplayOn);
    switch (profile->m_screenOptions.mScoreMode) {
    case 0:
        m_buttons[22]->set_radio_button();
        break;
    case 2:
        m_buttons[23]->set_radio_button();
        break;
    case 3:
        m_buttons[24]->set_radio_button();
        break;
    }
}

// 0x6b7f70
// The score panels' array's destructor (std::array's, the compiler's), kept
// out of line for the constructor's unwinding.
KEPT_OUT_OF_LINE_CALLED(std::array<Handle<TMessagePanel>, 15>::~array);

// 0x6b7fc0, 0x6b88c0 (deleting)
GameScreen::~GameScreen()
{
    GameMusicManager::getInstance()->stopTrack(1);
    // The profile's options are stored whole (0x6b8038, 0x6b803b: the
    // mode, then the two flags' four bytes).
    GameScreenOptions options;
    options.mScoreMode = m_scoreMode;
    options.mScoreDisplayOn = m_world->m_scoreDisplayOn;
    options.mTimeDisplayOn = m_world->m_timeDisplayOn;
    PlayerProfiles *profiles = g_playerProfileManager->m_profiles.pointer;
    PlayerProfile *profile = profiles->m_profiles[profiles->m_current].pointer;
    profile->m_screenOptions = options;
    if (g_gatherPointFlag != NULL) {
        m_world->m_particleSystem->removeEntry(static_cast<SpriteParticle *>(g_gatherPointFlag));
        g_gatherPointFlag = NULL;
    }
    if (m_researchableTechs != NULL) {
        free(m_researchableTechs);
        m_researchableTechs = NULL;
    }
    if (m_buildingUnits != NULL) {
        free(m_buildingUnits);
        m_buildingUnits = NULL;
    }
    if (m_trainableUnits != NULL) {
        free(m_trainableUnits);
        m_trainableUnits = NULL;
    }
    if (unk_0xd70 != NULL) {
        free(unk_0xd70);
        unk_0xd70 = NULL;
    }
    g_gameScreen = NULL;
}

// 0x6b83d0
// A trainable unit's destructor (worldplayer.h; the compiler's: its help
// text), kept out of line for showBuildingButtons's unwinding (its local `farm`).
KEPT_OUT_OF_LINE_CALLED(TrainableUnit::~TrainableUnit);

// 0x6b8430
// LocalizedString's implicit move assignment (engine/reflect/pending.h),
// whose copy kept out of line lies here; showBuildingButtons calls it.
KEPT_OUT_OF_LINE_CALLED(LocalizedString::operator=);

// 0x6b88f0
bool GameScreen::load_shape(ref_ptr<TShape> *shape, const char *name, int resourceId)
{
    *shape = TShape::LoadShared(name, resourceId, StoragePoint::SLP);
    if (shape->pointer == NULL) {
        *shape = NULL;
        return false;
    }
    return true;
}

// 0x6b8f60, 0x6b8bd0 (lambda)
// What the screen's panels tell it. The tool box (the editor's) is asked
// first. A press (1): while a game is watched, the view lock and the fog of
// war buttons (the fog and the visibility the button asks for set on the
// map, as 0x6c96b0 does; when a change does not take the button goes back);
// while it is not, or the restart button is shown, the demo loop, pause,
// restart (in a game being replayed (mode 2) at once, else after a
// question, the game held paused while it is asked), speed and chapter
// buttons. A press or a right press (4) on a command button does its
// command (doCommand); 2 and 3 set +0xd58. The selected object's panel: a
// press refreshes the selection's panels, a 2 does its command. The quit
// question answered: the game screen again, and yes (0) closes the
// program; the configuration dialog's press: 0x6cbf00.
// Same 0.85: the calls, tests and stores are the executable's in order; the
// executable expands localizedText and calls String's constructor out of
// line (0x43dac0) where this compiler does the reverse, computes the fog
// with cmov from a frame slot holding 1, and lays the frame out otherwise.
// 0.887: the null panel's case as an early return (the
// executable's first test), the question's text through String's
// constructor called out of line (OutOfLineString, 0x43dac0), and the
// chapters' results looked at through the returned temporary
// (inspectResult), as the executable stores through the call's result.
// The fog button's `visibleChanged` declared at its
// block's top and `fog` after `visible` (0.893).
int GameScreen::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    if (from == NULL)
        return StyledPanel::action(from, action, value1, value2);
    if (from != m_toolBox && m_toolBox->m_visible && m_toolBox->action(from, action, value1, value2))
        return 1;
    if (action == 1) {
        if (g_commHandler != NULL) {
            if (m_world->isWatching()) {
                if (from == m_viewlockButton)
                    g_commHandler->m_commandLog.m_viewLock = m_viewlockButton->m_state;
                if (from == m_fogOfWarButton) {
                    int visibleChanged = 0;
                    // The fog and the visibility the button asks for. A
                    // world without a map is read through all the same
                    // (the executable does).
                    int visible = 0;
                    int fog = 0;
                    if (m_fogOfWarButton->m_state == 0) {
                        if (m_world != NULL)
                            visible = m_world->m_map != NULL;
                    } else if (m_world != NULL && m_world->m_map != NULL) {
                        int mode = m_watchingViewOptions->m_visibilityMode;
                        fog = mode == 0 || mode == 1 || mode == 2;
                        visible = mode == 2;
                        if (mode == 3)
                            visible = 1;
                    }
                    int fogChanged = 0;
                    unsigned char oldFog = m_world->m_map->m_fogFlag;
                    unsigned char oldVisible = m_world->m_map->m_mapVisibleFlag;
                    if (oldFog != fog) {
                        fogChanged = 1;
                        toggleFogOfWar();
                    }
                    if (m_world->m_map->m_mapVisibleFlag != visible) {
                        visibleChanged = 1;
                        toggleVisibility();
                    }
                    if ((fogChanged && oldFog == m_world->m_map->m_fogFlag)
                        || (visibleChanged && oldVisible == m_world->m_map->m_mapVisibleFlag))
                        m_fogOfWarButton->set_state(m_fogOfWarButton->m_state == 0);
                    else
                        m_watchingViewOptions->setFogState(m_fogOfWarButton->m_state);
                }
            }
            if (!m_world->isWatching() || (m_restartButton != NULL && m_restartButton->m_visible)) {
                if (from == m_demoloopButton) {
                    m_watchingViewOptions->m_demoLoopState = m_demoloopButton->m_state;
                    if (g_game->prog_mode.pointer->m_mode == 2)
                        g_commHandler->PostWindowMessage(0x17a8, 0);
                }
                if (from == m_pauseButton && !g_commHandler->isHoldingGame())
                    togglePause();
                if (from == m_restartButton) {
                    if (g_game->prog_mode.pointer->m_mode == 2) {
                        g_commHandler->PostWindowMessage(0x17a8, 0);
                    } else {
                        // The lambda keeps a copy of the request: the
                        // game stays held until the question goes.
                        PauseRequest request(1, 0);
                        OutOfLineString text(localizedText(0x2f44));
                        popupYesNoDialog(text,
                                         [request] { g_commHandler->PostWindowMessage(0x17a8, 0); }, [] {});
                    }
                }
                if (from == m_speedupButton) {
                    g_commHandler->m_commandLog.m_replaySpeed = 2;
                    if (g_commHandler->isHoldingGame())
                        togglePause();
                }
                if (from == m_extraSpeedupButton) {
                    g_commHandler->m_commandLog.m_replaySpeed = 3;
                    if (g_commHandler->isHoldingGame())
                        togglePause();
                }
                if (from == m_slowdownButton) {
                    g_commHandler->m_commandLog.m_replaySpeed = 0;
                    if (g_commHandler->isHoldingGame())
                        togglePause();
                }
                if (from == m_defaultSpeedButton) {
                    g_commHandler->m_commandLog.m_replaySpeed = 1;
                    if (g_commHandler->isHoldingGame())
                        togglePause();
                }
                if (from == m_prevChapterButton) {
                    inspectResult(g_commHandler->m_commandLog.replayPrevious());
                }
                if (from == m_nextChapterButton) {
                    inspectResult(g_commHandler->m_commandLog.replayNext());
                }
            }
        }
    }
    if (action == 1 || action == 4) {
        for (int i = 0; i < 29; i++) {
            if (from == m_buttons[i]) {
                doCommand(value1, value2, action == 4);
                return 1;
            }
        }
    }
    if (action == 2 || action == 3)
        m_needsRedraw = 1;
    if (from == m_objectPanel) {
        if (action == 1)
            updateSelection();
        else if (action == 2)
            doCommand(value1, value2, 1);
        return 1;
    }
    if (from->m_name.cString() != NULL) {
        if (strcmp(from->m_name.cString(), "CloseProgramDialog") == 0) {
            g_screenStack->push("Game Screen");
            g_panelSystem->deletePanel("CloseProgramDialog");
            if (action == 0)
                g_game->closeProgramWindow();
            else
                g_quitRequested = 0;
            return 1;
        }
        if (strcmp(from->m_name.cString(), "Config Dialog") == 0 && action == 1) {
            showAdvancedButtons();
            return 1;
        }
    }
    return StyledPanel::action(from, action, value1, value2);
}

// 0x6b95e0
// A number added to one of the two lists (0 or 1), in a ring of 250.
void GameScreen::addFoundCarrier(int id, int which)
{
    if (which == 0) {
        m_idleVillagerCarriers[m_idleVillagerCarrierWriteIndex] = id;
        m_idleVillagerCarrierWriteIndex++;
        if (m_idleVillagerCarrierWriteIndex >= 250)
            m_idleVillagerCarrierWriteIndex = 0;
    } else if (which == 1) {
        m_idleMilitaryCarriers[m_idleMilitaryCarrierWriteIndex] = id;
        m_idleMilitaryCarrierWriteIndex++;
        if (m_idleMilitaryCarrierWriteIndex >= 250)
            m_idleMilitaryCarrierWriteIndex = 0;
    }
}

// 0x6b9660
void GameScreen::refreshAgePanel()
{
    int age = (int)g_game->getViewedPlayer()->m_attributes[6];
    m_shownAge = age;
    switch (age) {
    case 0:
        m_agePanel->set_text(0x1069);
        break;
    case 1:
        m_agePanel->set_text(0x106a);
        break;
    case 2:
        m_agePanel->set_text(0x106b);
        break;
    case 3:
        m_agePanel->set_text(0x106c);
        break;
    }
    m_agePanel->m_look.SetBackground(ui::g_nullDrawable.pointer);
    m_agePanel->m_look.SetBorder(ui::g_nullBorder.pointer);
}

// 0x6b96f0
// The selection is searched until as many objects as are selected are seen.
// `this` is not used.
int GameScreen::canStopSelection()
{
    WorldPlayer *player = g_game->getViewedPlayer();
    int seen = 0;
    for (int i = 0; i < 0x3c; i++) {
        if (seen >= player->m_selectionCount)
            return 0;
        if (RGE_Static_Object *object = player->m_selection[i]) {
            if ((unsigned char)(object->m_master->m_masterType - 40) <= 40 && !object->isIdle())
                return 1;
            seen++;
        }
    }
    return 0;
}

// 0x6b9760
short GameScreen::getButtonSlot(unsigned char buttonId)
{
    if ((unsigned char)(buttonId - 1) <= 13)
        return buttonId - 1;
    if ((unsigned char)(buttonId - 15) <= 13)
        return buttonId - 15;
    return 0;
}

// 0x6b9790
// What the help is for under a point of the screen: the map (the
// diamond's own text, or its advanced one), the main view, the panel of
// the selected object, the inventory, a command button (its text, or with
// the advanced help its second text or help text, and its hot key's text
// below: "Hotkey: ..."), the record buttons and the speed buttons, the
// chapters' buttons, the watched player's list. The text goes to
// +0xdc0, its numbers to +0xda0 on.
// TODO(decomp): the panels found last (the record buttons on) are read as
// command buttons whatever they are (their +0x620 and +0x728, the
// watched player's list's too), and a NULL text is read before it is
// tested; both as the executable does.
void GameScreen::findHelpAt(int x, int y)
{
    char *helpText = m_helpText;
    m_helpPanel = NULL;
    unk_0xda4 = 0;
    unk_0xda8 = 0;
    m_isRolloverHelp = 0;
    m_helpUnitOrTechId = 0;
    m_helpIsTech = false;
    m_helpStringId = -2;
    *helpText = '\0';
    if (x < 0 || x >= m_rect.width || y < 0 || y > m_rect.height)
        return;
    short tileX;
    short tileY;
    RGE_Tile *tile;
    if (m_mapView->tile_at(x, y, &tileX, &tileY, &tile)) {
        m_helpPanel = m_mapView;
        if (g_registryOptions->getNumberOption(0xb)) {
            m_isRolloverHelp = 1;
            m_helpStringId = 43000;
        } else {
            m_isRolloverHelp = 0;
            m_helpStringId = 42000;
        }
        return;
    }
    Panel *found;
    if (m_mainView->pick_help_info(x, y, &unk_0xda4, &unk_0xda8, &m_isRolloverHelp, &m_helpStringId, m_helpText, 0x400)) {
        found = m_mainView;
    } else if (m_objectPanel->pick_help_info(x, y, &unk_0xda4, &unk_0xda8, &m_isRolloverHelp, &m_helpStringId, &m_helpNameStringId,
                                             m_helpText, 0x400)) {
        m_helpPanel = m_objectPanel;
        if (m_helpStringId == 0)
            m_helpStringId = -2;
        if (m_helpNameStringId == 0)
            m_helpNameStringId = -2;
        return;
    } else if (m_inventoryPanel->pick_help_info(x, y, &unk_0xda4, &unk_0xda8, &m_isRolloverHelp, &m_helpStringId, m_helpText,
                                                0x400)) {
        found = m_inventoryPanel;
    } else {
        int index = -1;
        for (int i = 0; i < 29; i++) {
            TRIBE_Panel_Button *button = m_buttons[i];
            if (button->m_visible && button->m_states[button->m_state].notifyId != -1 &&
                button->is_inside(x, y, false)) {
                index = i;
                break;
            }
        }
        const char *text;
        if (index != -1) {
            m_helpPanel = m_buttons[index];
            m_isRolloverHelp = g_registryOptions->getNumberOption(0xb);
            if (m_isRolloverHelp == 0) {
                CopyText(m_helpText, m_buttons[index]->m_text);
                return;
            }
            if (m_buttons[index]->get_help().text.m_Length == 0) {
            plain:
                m_isRolloverHelp = 0;
                CopyText(m_helpText, m_buttons[index]->m_text);
                return;
            }
            text = m_buttons[index]->m_text2;
            if (text == NULL || *text == '\0') {
                PanelHelp &help = m_buttons[index]->get_help();
                text = help.text.cString();
                if (help.text.m_Length == 0)
                    goto plain;
            }
            TRIBE_Panel_Button *button = m_buttons[index];
            ButtonState *state = &button->m_states[button->m_state];
            switch (state->notifyId) {
            case 0x11:
                m_helpUnitOrTechId = state->notifyValue;
                m_helpIsTech = true;
                break;
            case 0x12:
            case 0x13:
            case 0xad:
                m_helpUnitOrTechId = state->notifyValue;
                break;
            }
            button = m_buttons[index];
            int notify = button->m_states[button->m_state].notifyId;
            if (notify == 0x11) {
                CopyText(m_helpText, text);
                return;
            }
            int command;
            if (notify == 0x12)
                command = button->m_hotKeyCommand;
            else if (notify == 0x13)
                command = button->m_hotKeyCommand;
            else
                command = button->m_hotKey;
            char hotKey[256];
            getCommandHotKey(command, notify, hotKey);
            if (hotKey[0] == '\0') {
                CopyText(m_helpText, text);
                return;
            }
            char format[256];
            get_string(0x4d14, format, 0x100);
            char line[512];
            formatMessage(line, format, hotKey);
            formatMessage(m_helpText, "%s\n%s", text, line);
            return;
        }
        m_isRolloverHelp = g_registryOptions->getNumberOption(0xb);
        TRIBE_Panel_Button *button;
        if (m_restartButton->is_inside_picture(x, y) && m_restartButton->m_visible)
            button = m_restartButton;
        else if (m_viewlockButton->is_inside_picture(x, y) && m_viewlockButton->m_visible)
            button = m_viewlockButton;
        else if (m_fogOfWarButton->is_inside_picture(x, y) && m_fogOfWarButton->m_visible)
            button = m_fogOfWarButton;
        else if (m_demoloopButton->is_inside_picture(x, y) && m_demoloopButton->m_visible)
            button = m_demoloopButton;
        else if (m_pauseButton->is_inside_picture(x, y) && m_pauseButton->m_visible)
            button = m_pauseButton;
        else if (m_speedupButton->is_inside_picture(x, y) && m_speedupButton->m_visible)
            button = m_speedupButton;
        else if (m_extraSpeedupButton->is_inside_picture(x, y) && m_extraSpeedupButton->m_visible)
            button = m_extraSpeedupButton;
        else if (m_slowdownButton->is_inside_picture(x, y) && m_slowdownButton->m_visible)
            button = m_slowdownButton;
        else if (m_defaultSpeedButton->is_inside_picture(x, y) && m_defaultSpeedButton->m_visible)
            button = m_defaultSpeedButton;
        else if (m_prevChapterButton->is_inside(x, y, false))
            button = m_prevChapterButton;
        else if (m_nextChapterButton->is_inside(x, y, false))
            button = m_nextChapterButton;
        else if (m_watchingPlayerDrop.get()->is_inside(x, y, true) && m_watchingPlayerDrop.get()->m_visible)
            button = reinterpret_cast<TRIBE_Panel_Button *>(m_watchingPlayerDrop.get());
        else
            return;
        m_helpPanel = button;
        if (m_isRolloverHelp == 0)
            text = button->m_text;
        else if (button->get_help().text.m_Length == 0) {
            text = static_cast<TRIBE_Panel_Button *>(m_helpPanel)->m_text2;
            m_isRolloverHelp = 0;
            if (text == NULL || *text == '\0')
                text = static_cast<TRIBE_Panel_Button *>(m_helpPanel)->m_text;
            if (text == NULL && *text == '\0')
                return;
        } else
            text = button->get_help().text.cString();
        CopyText(m_helpText, text);
        return;
    }
    m_helpPanel = found;
    if (m_helpStringId == 0)
        m_helpStringId = -2;
}

// 0x6b9f40
// The costs are "%s: %d" for the first and "  %s: %d" for the others, the
// resource's name the game's text of the type 100; a cost of a type -1 or
// above 3 is left out.
char *GameScreen::formatNameWithCost(char *text, TrainableUnit *unit, int unused, int nameId)
{
    char name[512];
    char costs[512];
    char cost1[512];
    char cost2[512];
    char cost3[512];
    char resource[512];
    g_game->get_string(nameId, name, 0x200);
    costs[0] = '\0';
    if (unit != NULL) {
        if (unit->m_costType1 != -1 && unit->m_costType1 <= 3) {
            g_game->getTypedStringWithValue(100, unit->m_costType1, 0, resource, 0x200);
            formatText(cost1, "%s: %d", resource, (int)unit->m_costAmount1);
        } else {
            cost1[0] = '\0';
        }
        if (unit->m_costType2 != -1 && unit->m_costType2 <= 3) {
            g_game->getTypedStringWithValue(100, unit->m_costType2, 0, resource, 0x200);
            formatMessage(cost2, "  %s: %d", resource, (int)unit->m_costAmount2);
        } else {
            cost2[0] = '\0';
        }
        if (unit->m_costType3 != -1 && unit->m_costType3 <= 3) {
            g_game->getTypedStringWithValue(100, unit->m_costType3, 0, resource, 0x200);
            formatMessage(cost3, "  %s: %d", resource, (int)unit->m_costAmount3);
        } else {
            cost3[0] = '\0';
        }
        if (cost1[0] != '\0' || cost2[0] != '\0' || cost3[0] != '\0')
            formatMessage(costs, "(%s%s%s)", cost1, cost2, cost3);
    }
    if (name[0] != '\0') {
        if (costs[0] != '\0')
            formatText(text, "%s %s", name, costs);
        else
            formatText(text, "%s", name);
    } else {
        text[0] = '\0';
    }
    return text;
}

// 0x6ba240
// How many finished objects of the masters the viewed player has.
int GameScreen::countFinished(std::vector<unsigned int> masters)
{
    int count = 0;
    for (const unsigned int &master : masters)
        count += m_world->getViewPlayer()->m_finishedMasterCounts[master];
    return count;
}

// 0x6ba2e0
// Whether the player may give orders: every command and view click asks;
// false only while the comm handler holds a multiplayer game paused (its
// game options' +0x408 not 0).
bool GameScreen::canTakeOrders()
{
    if (!PauseRequest::isGameHeld())
        return true;
    int kind = g_game->getGameOptions().pointer->mMultiPlayerKind;
    return kind == 0;
}

// 0x6ba370
void GameScreen::clearInstructions(unsigned int panel)
{
    if (panel <= 2)
        m_instructionsPanels[panel]->clear();
}

// 0x6ba390
// The views' second flag (the world's +0x225), and the clock's show of it.
void GameScreen::setTimeDisplayOn(bool value)
{
    m_timePanel->setMode(value * 2, 0);
    m_world->m_timeDisplayOn = value;
    refreshCountdownClocks();
}

// 0x6ba3d0
// The command 0xb7: the text 0xc33 shown and the game in mode 0x7d, in which
// the main view's next left click sends the selection's 0x73eed0 to the tile
// under it, as the mode 0x69 does.
void GameScreen::askSiegeTowerUnloadPlace()
{
    if (!g_gameScreen->canTakeOrders())
        return;
    m_messagePanels[0]->show_message(1, get_text(0xc33), 0xf3, 0, NULL, -1, NULL, -1);
    g_game->set_game_mode(0x7d, 0);
}

// 0x6ba420
// The command 0x50: the selected object's group (+0x84, when it has one)
// given to the viewed player's slot 63 (the command 0x1a), after the
// object's slot 47.
void GameScreen::aboutFaceFormation()
{
    if (!canTakeOrders())
        return;
    if (g_game->getViewedPlayer()->m_selectedObject == NULL)
        return;
    if (g_game->getViewedPlayer()->m_selectedObject->m_unitGroupId == -1)
        return;
    g_game->getViewedPlayer()->m_selectedObject->playCommandSound();
    g_game->getViewedPlayer()->aboutFaceGroup(g_game->getViewedPlayer()->m_selectedObject->m_unitGroupId);
}

// 0x6ba4b0
// The commands 0xad and 0xae: `count` farms queued at the selected mill
// (master 0x44): never more than 40 in all (at 40 already, the sound 3 and
// the text 0xbdf); when the viewed player cannot pay for them (a farm,
// master 0x32), as many as it can, the sound 3 and the text 0x67 of what
// it misses shown; none when it cannot pay for one.
void GameScreen::queueFarms(int count)
{
    char text[0x200];
    short missing;
    if (!g_gameScreen->canTakeOrders() || m_selectedObject == NULL || m_selectedObject->m_master->m_id != 0x44)
        return;
    if (g_game->getViewedPlayer()->getFarmQueueCount() >= 40) {
        g_gameSoundEffectsManager->cueSound(3, 0, 0);
        g_game->get_string(0xbdf, text, 0x200);
        showColoredMessage(1, text, 0x24, 0);
        return;
    }
    if (g_game->getViewedPlayer()->getFarmQueueCount() + count > 40)
        count = 40 - g_game->getViewedPlayer()->getFarmQueueCount();
    if (count > 0 && !g_game->getViewedPlayer()->canAfford(0x32, &missing, (float)count, 1, 0, 0)) {
        bool canPay = false;
        while (count > 1) {
            count--;
            if (g_game->getViewedPlayer()->canAfford(0x32, &missing, (float)count, 1, 0, 0) == true) {
                canPay = true;
                break;
            }
        }
        g_gameSoundEffectsManager->cueSound(3, 0, 0);
        g_game->getTypedStringWithValue(0x67, 1, missing, text, 0x200);
        m_messagePanels[0]->show_message(1, text, 0x24, 0, NULL, -1, NULL, -1);
        if (!canPay)
            return;
    }
    static_cast<TRIBE_Command *>(m_world->m_commands)
        ->sendQueueFarms(WorldPlayerIndexIncludingGaia(g_game->getViewedPlayer()->m_index), count);
}

// 0x6ba6c0
// The command 0x1e: the text 0xbe2 shown and the game in mode 0x67, in which
// the main view's next left click orders the selection on the object under
// it with the action 7 (attack).
void GameScreen::askAttackTarget()
{
    if (!g_gameScreen->canTakeOrders())
        return;
    m_messagePanels[0]->show_message(1, get_text(0xbe2), 0xf3, 0, NULL, -1, NULL, -1);
    g_game->set_game_mode(0x67, 0);
}

// 0x6ba760
// The command 0x5a: the text 0x30d44 shown, the game in mode 0x89 and the
// main view's kept places emptied (clearTables), which the mode's clicks
// then fill.
void GameScreen::askWaypointsAlt()
{
    if (!g_gameScreen->canTakeOrders())
        return;
    m_messagePanels[0]->show_message(1, get_text(0x30d44), 0xf3, 0, NULL, -1, NULL, -1);
    g_game->set_game_mode(0x89, 0);
    m_mainView->clearTables();
}

// 0x6ba7c0
// The commands 0x3b (1) and 0x58 (0): the selected object's slot 47, its
// group (+0x84, when it has one) given to the viewed player's slot 61
// (nothing); with 0, the group of the first selected object whose slot 192
// is above 0 (its slot 191 of 0; -1 for none) given to the player's
// 0x74f0c0, and the game's mode back to 0 (0x6bc610).
void GameScreen::disbandFormation(int value)
{
    if (!g_gameScreen->canTakeOrders())
        return;
    if (g_game->getViewedPlayer()->m_selectedObject != NULL) {
        g_game->getViewedPlayer()->m_selectedObject->playCommandSound();
        if (g_game->getViewedPlayer()->m_selectedObject->m_unitGroupId != -1)
            g_game->getViewedPlayer()->vfunc_61(g_game->getViewedPlayer()->m_selectedObject->m_unitGroupId);
    }
    if (value != 0)
        return;
    WorldPlayer *player = g_game->getViewedPlayer();
    int group = -1;
    for (int i = 0; i < player->m_selectionCount; i++) {
        RGE_Static_Object *object = player->m_selection[i];
        if (object != NULL && (int)object->getGroups() > 0) {
            group = object->getNextGroup(0);
            break;
        }
    }
    g_game->getViewedPlayer()->assignSelectionToGroup(group);
    cancelCommand();
}

// 0x6ba8e0
// The command 3: the general buttons again.
void GameScreen::FUN_006ba8e0()
{
    if (g_gameScreen->canTakeOrders())
        showSelectionButtons();
}

// 0x6ba710
// The command 0x17: the text 0xbe5 in the message panel and the game mode 0x64
// (Attack Ground: the selection's target picked on the map).
void GameScreen::askAttackGroundTarget()
{
    if (g_gameScreen->canTakeOrders()) {
        m_messagePanels[0]->show_message(1, get_text(0xbe5), 0xf3, 0, NULL, -1, NULL, -1);
        g_game->set_game_mode(0x64, 0);
    }
}

// 0x6ba900
// The first page of a villager's buildings (the command 0x74): the
// buttons' kind 3, the masters the viewed player can build (at the
// location 0x76) of unit level 2 (any while the attribute 82 is above
// 0), each on its button with the culture's icons (the second culture's
// for one past 5), a press a placement (0x13); while the attribute 82 is
// not above 0, the button 0xc (the second page); the button 0x89 (back to
// the units' buttons).
void GameScreen::showEconomicBuildings()
{
    m_commandButtonsKind = 3;
    WorldPlayer *player = g_game->getViewedPlayer();
    player->getTrainableUnits(&m_trainableUnits, &m_trainableCount, 0x76);
    unsigned int culture = player->m_culture;
    if (culture > 5)
        culture = 2;
    clearCommandButtons();
    char name[0x200];
    char help[0x200];
    for (int i = 0; i < m_trainableCount; i++) {
        TRIBE_Master_Building_Object *master =
            static_cast<TRIBE_Master_Building_Object *>(player->m_masterObjects[m_trainableUnits[i].m_master]);
        unsigned char buttonId = master->m_buttonId;
        if (buttonId < 0xe6 && (master->m_unitLevel == 2 || player->m_attributes[82] > 0.0f)) {
            g_game->get_string(master->m_nameStringId, name, 0x200);
            formatNameWithCost(help, &m_trainableUnits[i], 0x13, master->m_creationStringId);
            short button = getButtonSlot(buttonId);
            setCommandButton(m_buildingShapes[culture].pointer, button,
                         m_trainableUnits[i].m_iconId + master->m_graphicsAngle, 0x13, m_trainableUnits[i].m_master,
                         LocalizedString(master->m_creationStringId + 20000), 0, master->unk_0xc0, 0, name, help, 0);
            TRIBE_Panel_Button *panel = m_buttons[button];
            panel->m_alternateNotifyId = 0x13;
            panel->m_alternateNotifyValue = m_trainableUnits[i].m_master;
        }
    }
    if (!(player->m_attributes[82] > 0.0f))
        setCommandButton(m_commandShape.pointer, 13, 0x20, 0xc, 0, LocalizedString(0x1330), -1, 0, 0, 0, 0, 0);
    setCommandButton(m_commandShape.pointer, 14, 0, 0x89, 0, LocalizedString(0x132f), -1, 0, 0, 0, 0, 0);
    hideUnusedButtons();
}

// 0x6bac30
// The second page of a villager's buildings (the command 0x73): the
// buttons' kind 4, the masters the viewed player can build (at the
// location 0x76) of unit level 10, each on its button with the culture's
// icons (the second culture's for one past 5), a press a placement
// (0x13); the button 0xc; the button 0x89 (back to the units' buttons).
void GameScreen::showMilitaryBuildings()
{
    m_commandButtonsKind = 4;
    WorldPlayer *player = g_game->getViewedPlayer();
    player->getTrainableUnits(&m_trainableUnits, &m_trainableCount, 0x76);
    unsigned int culture = player->m_culture;
    if (culture > 5)
        culture = 2;
    clearCommandButtons();
    char name[0x200];
    char help[0x200];
    for (int i = 0; i < m_trainableCount; i++) {
        TRIBE_Master_Building_Object *master =
            static_cast<TRIBE_Master_Building_Object *>(player->m_masterObjects[m_trainableUnits[i].m_master]);
        unsigned char buttonId = master->m_buttonId;
        if (buttonId < 0xe6 && master->m_unitLevel == 10) {
            g_game->get_string(master->m_nameStringId, name, 0x200);
            formatNameWithCost(help, &m_trainableUnits[i], 0x13, master->m_creationStringId);
            short button = getButtonSlot(buttonId);
            setCommandButton(m_buildingShapes[culture].pointer, button,
                         m_trainableUnits[i].m_iconId + master->m_graphicsAngle, 0x13, m_trainableUnits[i].m_master,
                         LocalizedString(master->m_creationStringId + 20000), 0, master->unk_0xc0, 0, name, help, 0);
            TRIBE_Panel_Button *panel = m_buttons[button];
            panel->m_alternateNotifyId = 0x13;
            panel->m_alternateNotifyValue = m_trainableUnits[i].m_master;
        }
    }
    setCommandButton(m_commandShape.pointer, 13, 0x20, 0xc, 0, LocalizedString(0x1330), -1, 0, 0, 0, 0, 0);
    setCommandButton(m_commandShape.pointer, 14, 0, 0x89, 0, LocalizedString(0x132f), -1, 0, 0, 0, 0, 0);
    hideUnusedButtons();
}

// 0x6baf30
// A building's button (the command 0x13): when the viewed player can pay
// for one, the master is the game's placed one (a random frame of its
// standing sprite when that sprite's frames are chosen at random) and the
// game mode is 7 (0x15 for a wall, class 0x1b), with the text 0xc17 (0xc18)
// in the message panel; else the sound 3 and the reason.
void GameScreen::placeBuilding(int master)
{
    if (!g_gameScreen->canTakeOrders())
        return;
    short missing;
    char text[0x200];
    if (g_game->getViewedPlayer()->canAfford((short)master, &missing, 1.0f, 0, 0, 0)) {
        RGE_Master_Static_Object *kind = g_game->getViewedPlayer()->m_masterObjects[master];
        short frame = 0;
        RGE_Sprite *sprite = kind->m_standingSprite;
        if ((sprite->m_sequenceType & 4) != 0) {
            short frames = sprite->m_frameCount;
            frame = (short)(debug_rand(__FILE__, 7196) * frames / 0x7fff);
            if (frame >= frames)
                frame = frames - 1;
        }
        g_game->setPlacedMaster((short)master, 0, frame);
        if (kind->m_objectClass == 0x1b) {
            m_messagePanels[0]->show_message(1, get_text(0xc18), 0xf3, 0, NULL, -1, NULL, -1);
            g_game->set_game_mode(0x15, 0);
        } else {
            m_messagePanels[0]->show_message(1, get_text(0xc17), 0xf3, 0, NULL, -1, NULL, -1);
            g_game->set_game_mode(7, 0);
        }
        m_commandButtonsKind = 1;
        return;
    }
    g_gameSoundEffectsManager->cueSound(3, 0, 0);
    g_game->getTypedStringWithValue(0x67, 1, missing, text, 0x200);
    m_messagePanels[0]->show_message(1, text, 0x24, 0, NULL, -1, NULL, -1);
}

// 0x6bb100
// The buttons of the viewed player's selected building (unit levels 2 and
// 10; +0x1288 is the level), after the first 15 are cleared (0x6c6040);
// none (+0x1288 cleared) unless the selected object is a building (type 80)
// of the viewed player's:
//  - a finished mill (master 0x44): button 4, a farm to build (0x4a3 on a
//    bog or rice farm under the mill, else 0x32), with its cost;
//  - unless the building is busy (its slot 225's task 0x66, 0x67 or 0x7b to
//    0x7d, not while its third is 100), and finished: the units it trains
//    (level 1: buttons below 20; level 10: those above 20, less 20),
//    disabled while it advances an age (tasks 0x66, 0x67); with its queue
//    empty, the technologies it researches the same way (disabled too with
//    a queue), and for a town centre (0x6d) before the third age with the
//    next age not available yet, that age shown disabled; a dock (0x2d)'s
//    button 14 once its owner is past the first age; with the queue empty
//    and the player's attribute 95 at 1, the town centre's button 13 or the
//    master 0x1bc's buttons 0 and 9 (0x6b96f0);
//  - finished: the garrison's button 4 (when it trains units or holds
//    some), the unload buttons of the selection (9 for one that carries
//    objects; 8 for a town centre, a Khmer house, a castle (0x52) or class 0x34
//    that carries some of the group 4), the market's (0x54) buying and
//    selling buttons, a gate's lock (class 0x27, of the player's index), a
//    town centre's bell (14) and, in game mode 1 (GameOptions' mGameMode), a
//    castle's button 14, disabled below 400 gold (200 with attribute 197).
// TODO(decomp): the mill's terrain is read at (y, x) of the building's place,
// in this order, as the executable passes them to RGE_Map::terrainAt.
// Score 0.921: as in 0x6c9dc0, the executable builds some help texts'
// LocalizedString in place where this build calls 0x5d7f80 and the reverse,
// and loads the shapes into a register before pushing them. The building's
// slot 225 writes three shorts (0x8c2b60, 0x8cb0a0) and the executable
// tests the third as one; t_c_obj.h declares the last two int.
void GameScreen::showBuildingButtons()
{
    char name[512];
    char help[512];
    clearCommandButtons();
    WorldPlayer *player = g_game->getViewedPlayer();
    if (player == NULL || m_selectedObject == NULL || m_selectedObject->m_owner != player
        || m_selectedObject->m_master->m_masterType != 80) {
        m_commandButtonsKind = 0;
        hideUnusedButtons();
        return;
    }
    if (m_selectedObject->m_master->m_id == 0x44 && m_selectedObject->m_state == 2) {
        TrainableUnit farm;
        RGE_Map *map = m_selectedObject->m_owner->m_world->m_map;
        Terrain *terrain = g_terrains[map->terrainAt((short)m_selectedObject->m_y, (short)m_selectedObject->m_x)].pointer;
        short farmId = terrain->isBog() || terrain->isRiceFarm() ? 0x4a3 : 0x32;
        farm.m_master = farmId;
        farm.m_iconId = player->m_masterObjects[farmId]->m_iconId;
        farm.m_name = player->m_masterObjects[farmId]->m_name.cString();
        short type1;
        short amount1;
        short type2;
        short amount2;
        short type3;
        short amount3;
        player->getDisplayCost(farmId, NULL, &type1, &amount1, &type2, &amount2, &type3, &amount3, 1.0f);
        farm.m_costType1 = type1;
        farm.m_costAmount1 = (float)amount1;
        farm.m_costType2 = type2;
        farm.m_costAmount2 = (float)amount2;
        farm.m_costType3 = type3;
        farm.m_costAmount3 = (float)amount3;
        farm.m_help = player->m_masterObjects[farmId]->getHelp();
        farm.m_hotkeyId = player->m_masterObjects[farmId]->FUN_00898920();
        formatNameWithCost(help, &farm, 0x12, 0x1032);
        setCommandButton(getBuildingShape(), 4, 0x23, 0xad, farmId, LocalizedString(0x1352), 0, -1, 0, 0, help, 0);
        m_buttons[4]->m_alternateNotifyId = 0xae;
        m_buttons[4]->m_alternateNotifyValue = 0;
    }
    TRIBE_Building_Object *building = static_cast<TRIBE_Building_Object *>(m_selectedObject);
    m_buildingUnitCount = 0;
    short task;
    short itemId;
    short percent;
    building->getCurrentActivity(&task, &itemId, &percent, 0, 0);
    if (percent == 100)
        task = 0;
    else if (task == 0x67 || task == 0x66 || task == 0x7b || task == 0x7c || task == 0x7d)
        goto finished;
    if (building->m_state == 2) {
        int advancing = 0;
        if (task == 0x67 || task == 0x66)
            advancing = 1;
        m_buildingUnitCount = 0;
        player->getTrainableUnits(&m_buildingUnits, &m_buildingUnitCount, m_selectedObject->m_master->m_id);
        for (int i = 0; i < m_buildingUnitCount; i++) {
            TRIBE_Master_Building_Object *master =
                static_cast<TRIBE_Master_Building_Object *>(player->m_masterObjects[m_buildingUnits[i].m_master]);
            unsigned char buttonId = master->m_buttonId;
            if (buttonId >= 0xe6)
                continue;
            if (m_commandButtonsKind == 1) {
                if (buttonId >= 20)
                    continue;
            } else {
                if (m_commandButtonsKind != 10 || buttonId <= 20)
                    continue;
                buttonId -= 20;
            }
            g_game->get_string(master->m_nameStringId, name, 0x200);
            formatNameWithCost(help, &m_buildingUnits[i], 0x12, master->m_creationStringId);
            short button = getButtonSlot(buttonId);
            button = setCommandButton(m_unitShape.pointer, button, m_buildingUnits[i].m_iconId, 0x12,
                                  m_buildingUnits[i].m_master, LocalizedString(master->m_creationStringId + 20000), 0,
                                  master->unk_0xc0, 0, name, help, advancing);
            TRIBE_Panel_Button *panel = m_buttons[button];
            panel->m_alternateNotifyId = 0x71;
            panel->m_alternateNotifyValue = m_buildingUnits[i].m_master;
        }
        if (building->m_queueEntryCount <= 0) {
            m_researchableTechCount = 0;
            player->getResearchableTechs(&m_researchableTechs, &m_researchableTechCount, m_selectedObject->m_master->m_id);
            int disabled = 0;
            if (task == 0x67 || task == 0x66 || building->m_queueEntryCount > 0)
                disabled = 1;
            for (int i = 0; i < m_researchableTechCount; i++) {
                unsigned int buttonId = player->m_techTree->getButtonId(m_researchableTechs[i].m_master);
                if (buttonId >= 0xe6)
                    continue;
                if (m_commandButtonsKind == 1) {
                    if (buttonId >= 20)
                        continue;
                } else {
                    if (m_commandButtonsKind != 10 || buttonId <= 20)
                        continue;
                    buttonId -= 20;
                }
                g_game->get_string(player->m_techTree->getNameId(m_researchableTechs[i].m_master), name, 0x200);
                int descriptionId = player->m_techTree->getDescriptionId(m_researchableTechs[i].m_master);
                int helpId = descriptionId + 20000;
                if (m_researchableTechs[i].m_master == 0x198) {
                    descriptionId = 0x9cb1;
                    helpId = 0xa099;
                }
                formatNameWithCost(help, &m_researchableTechs[i], 0x11, descriptionId);
                short button = getButtonSlot((unsigned char)buttonId);
                setCommandButton(m_techShape.pointer, button, m_researchableTechs[i].m_iconId, 0x11,
                             m_researchableTechs[i].m_master, LocalizedString(helpId), 0,
                             player->m_techTree->getHotkey(m_researchableTechs[i].m_master), 0, name, help,
                             disabled);
            }
            if (building->m_master->m_id == 0x6d && (int)g_game->getViewedPlayer()->m_attributes[6] < 3) {
                short age = (short)((int)g_game->getViewedPlayer()->m_attributes[6] + 0x65);
                if (player->m_techTree->getTechState(age) == 0) {
                    if (m_researchableTechs != NULL)
                        free(m_researchableTechs);
                    m_researchableTechs = (TrainableUnit *)calloc(1, sizeof(TrainableUnit));
                    if (m_researchableTechs != NULL) {
                        m_researchableTechCount = 1;
                        short type1;
                        short amount1;
                        short type2;
                        short amount2;
                        short type3;
                        short amount3;
                        player->m_techTree->getTechCost(age, &type1, &amount1, &type2, &amount2, &type3, &amount3);
                        m_researchableTechs->m_master = age;
                        m_researchableTechs->m_name = m_world->m_techTree->m_techs[age].m_name;
                        m_researchableTechs->m_iconId = m_world->m_techTree->m_techs[age].m_iconId;
                        m_researchableTechs->m_costType1 = type1;
                        m_researchableTechs->m_costAmount1 = (float)amount1;
                        m_researchableTechs->m_costType2 = type2;
                        m_researchableTechs->m_costAmount2 = (float)amount2;
                        m_researchableTechs->m_costType3 = type3;
                        m_researchableTechs->m_costAmount3 = (float)amount3;
                        m_researchableTechs->m_help = player->m_techTree->getHelp(age);
                        m_researchableTechs->m_hotkeyId = player->m_techTree->getTechTreeId(age);
                        g_game->get_string(player->m_techTree->getNameId(m_researchableTechs->m_master), name,
                                             0x200);
                        formatNameWithCost(help, m_researchableTechs, 0x11,
                                     player->m_techTree->getDescriptionId(m_researchableTechs->m_master));
                        short button = getButtonSlot(player->m_techTree->getButtonId(m_researchableTechs->m_master));
                        setCommandButton(m_techShape.pointer, button, m_researchableTechs->m_iconId, 0x11,
                                     m_researchableTechs->m_master,
                                     LocalizedString(player->m_techTree->getDescriptionId(m_researchableTechs->m_master)
                                                     + 20000),
                                     0, player->m_techTree->getHotkey(m_researchableTechs->m_master), 0, name, help,
                                     1);
                    }
                }
            }
        }
        if (building->m_master->m_id == 0x2d && building->m_owner->m_attributes[6] > 0.0f)
            setCommandButton(m_commandShape.pointer, 14, 0x20, 0xaa, 0, LocalizedString(0x1336), -1, 0, 0, 0, 0, 0);
        if (building->m_queueEntryCount == 0 && player->m_attributes[95] == 1.0f) {
            short id = m_selectedObject->m_master->m_id;
            if (id == 0x6d) {
                setCommandButton(m_commandShape.pointer, 13, 0xc, 0x6e, 0, LocalizedString(0xa05f), -1, 0, 0, 0, 0, 0);
            } else if (id == 0x1bc) {
                setCommandButton(m_commandShape.pointer, 0, 0xd, 0x6f, 0, LocalizedString(0xa060), -1, 0, 0, 0, 0, 0);
                if (canStopSelection())
                    setCommandButton(m_commandShape.pointer, 9, 3, 5, 0, LocalizedString(0x1329), -1, 0, 0, 0, 0, 0);
            }
        }
    }
finished:
    if (building->m_state != 2) {
        hideUnusedButtons();
        return;
    }
    if (m_buildingUnitCount == 0)
        player->getTrainableUnits(&m_buildingUnits, &m_buildingUnitCount, m_selectedObject->m_master->m_id);
    if (m_buildingUnitCount > 0
        || (building->m_master->m_garrisonCapacity > 0
            && static_cast<TRIBE_Master_Building_Object *>(building->m_master)->m_garrisonType != 0))
        setCommandButton(m_commandShape.pointer, 4, 0x2d, 0x33, 0, LocalizedString(0x1350), -1, 0, 0, 0, 0, 0);
    int carrying = 0;
    int unloadable = 0;
    // The selection's loop as a while
    // (0.936).
    int i = 0;
    while (i < player->m_selectionCount) {
        RGE_Static_Object *object = player->m_selection[i];
        if (object != NULL && object->getCarriedCount() > 0) {
            carrying = 1;
            short id = object->m_master->m_id;
            if ((id == 0x6d || (id == 0x46 ? player->m_civilization.pointer->m_id == KHMER_CIV : id == 0x52)
                 || object->m_master->m_objectClass == 0x34)
                && object->m_carried != NULL
                && object->m_carried->count(-1, 4, -1, -1, -1, -1, -1, -1, NULL) > 0)
                unloadable = 1;
        }
        i++;
    }
    if (carrying)
        setCommandButton(m_commandShape.pointer, 9, 2, 0x4e, 0, LocalizedString(0xa036), -1, 0, 0, 0, 0, 0);
    if (unloadable)
        setCommandButton(m_commandShape.pointer, 8, 0x40, 0xab, 0, LocalizedString(0xa037), -1, 0, 0, 0, 0, 0);
    if (building->m_master->m_id == 0x54) {
        setCommandButton(NULL, 5, -1, -1, -1, LocalizedString(), -1, 0, 0, 0, 0, 0);
        m_buttons[5]->m_hasCommand = 0;
        m_sellLabel->set_visible(1);
        setCommandButton(m_commandShape.pointer, 6, 0x12, 0x7f, 0, LocalizedString(0xa070), -1, 0, 0, 0, 0, 0);
        setCommandButton(m_commandShape.pointer, 7, 0x13, 0x80, 0, LocalizedString(0xa071), -1, 0, 0, 0, 0, 0);
        setCommandButton(m_commandShape.pointer, 8, 0x15, 0x81, 0, LocalizedString(0xa072), -1, 0, 0, 0, 0, 0);
        m_buttons[6]->m_alternateNotifyId = 0xaf;
        m_buttons[6]->m_alternateNotifyValue = 0;
        m_buttons[7]->m_alternateNotifyId = 0xb0;
        m_buttons[7]->m_alternateNotifyValue = 0;
        m_buttons[8]->m_alternateNotifyId = 0xb1;
        m_buttons[8]->m_alternateNotifyValue = 0;
        m_buttons[6]->set_game_sound(0x2a);
        m_buttons[7]->set_game_sound(0x2a);
        m_buttons[8]->set_game_sound(0x2a);
        setCommandButton(NULL, 10, -1, -1, -1, LocalizedString(), -1, 0, 0, 0, 0, 0);
        m_buttons[10]->m_hasCommand = 0;
        m_buyLabel->set_visible(1);
        setCommandButton(m_commandShape.pointer, 11, 0x12, 0x83, 0, LocalizedString(0xa074), -1, 0, 0, 0, 0, 0);
        setCommandButton(m_commandShape.pointer, 12, 0x13, 0x84, 0, LocalizedString(0xa075), -1, 0, 0, 0, 0, 0);
        setCommandButton(m_commandShape.pointer, 13, 0x15, 0x85, 0, LocalizedString(0xa076), -1, 0, 0, 0, 0, 0);
        m_buttons[11]->m_alternateNotifyId = 0xb3;
        m_buttons[11]->m_alternateNotifyValue = 0;
        m_buttons[12]->m_alternateNotifyId = 0xb4;
        m_buttons[12]->m_alternateNotifyValue = 0;
        m_buttons[13]->m_alternateNotifyId = 0xb5;
        m_buttons[13]->m_alternateNotifyValue = 0;
        m_buttons[11]->set_game_sound(0x29);
        m_buttons[12]->set_game_sound(0x29);
        m_buttons[13]->set_game_sound(0x29);
        refreshMarketButtons(1);
        refreshMarketButtons(0);
        refreshMarketButtons(2);
    }
    if (building->m_master->m_objectClass == 0x27 && building->m_owner->m_index == player->m_index) {
        if (building->isGateLocked() == 0)
            setCommandButton(m_commandShape.pointer, 0, 0x2f, 0x9d, 0, LocalizedString(0xa090), -1, 0, 0, 0, 0, 0);
        else
            setCommandButton(m_commandShape.pointer, 0, 0x30, 0x9e, 0, LocalizedString(0xa091), -1, 0, 0, 0, 0, 0);
    }
    if (building->m_master->m_id == 0x6d) {
        if (building->m_townBellLevel)
            setCommandButton(m_commandShape.pointer, 14, 0x3d, 0xa3, 0, LocalizedString(0xa097), -1, 0, 0, 0, 0, 0);
        else
            setCommandButton(m_commandShape.pointer, 14, 0x31, 0xa3, 0, LocalizedString(0xa097), -1, 0, 0, 0, 0, 0);
    }
    if (building->m_master->m_id == 0x52 && g_game->getGameOptions().pointer->mGameMode == 1) {
        if (player->m_attributes[197] > 0.0f)
            setCommandButton(m_commandShape.pointer, 14, 0x3a, 0xa4, 0, LocalizedString(0xa09a), 0, 0, 0, 0, 0,
                         player->m_attributes[3] < 200.0f);
        else
            setCommandButton(m_commandShape.pointer, 14, 0x3a, 0xa4, 0, LocalizedString(0xa098), 0, 0, 0, 0, 0,
                         player->m_attributes[3] < 400.0f);
    }
    hideUnusedButtons();
}

// 0x6bc610
void GameScreen::cancelCommand()
{
    if (m_waitCursor) {
        clear_wait_cursor();
        return;
    }
    if (g_gameScreen->canTakeOrders()) {
        int mode = g_game->game_mode;
        if (mode != 0) {
            m_mainView->releaseFollowedObjects();
            if (mode != 0x6f && mode == 0x15) {
                m_mainView->endDrag();
                m_mainView->set_selected_area(-1, -1, -1, -1);
            }
            g_game->set_game_mode(0, 0);
        } else {
            int kind = m_commandButtonsKind;
            if (kind == 3 || kind == 4 || kind == 5 || kind == 0x11) {
                m_commandButtonsKind = 1;
                m_objectPanel->setMode(1);
                showSelectionButtons();
            } else {
                clearSelection();
            }
        }
    }
}

// 0x6bc6d0
// The delete command (0x14, and 0xa7 before the mode is let go): the first
// object of the viewed player's selection that may be deleted (not of the
// classes 0x3a, 0x2a, 1 or 0x3c) and is its own, or of a player of the
// state 2 (+0x35) allied both ways with it, sent to be cancelled. The
// selection's count is tested before each object.
void GameScreen::deleteSelected()
{
    WorldPlayer *player = g_game->getViewedPlayer();
    for (int i = 0; i < 0x3c; i++) {
        if (player->m_selectionCount <= 0)
            return;
        RGE_Static_Object *object = player->m_selection[i];
        if (object == NULL)
            continue;
        short objectClass = object->m_master->m_objectClass;
        bool deletable = objectClass != 0x3a && objectClass != 0x2a && objectClass != 1 && objectClass != 0x3c;
        WorldPlayerBase *owner = object->m_owner;
        bool own = owner == player;
        bool allied = owner->m_gameStatus == 2 && owner->isAllyOf(player) && player->isAllyOf(object->m_owner);
        if (deletable && (own || allied)) {
            static_cast<TRIBE_Command *>(m_world->m_commands)->cancelBuild(object);
            return;
        }
    }
}

// 0x6bc7b0, 0x6b8bf0 (lambda)
// The command 0xd: the chat dialog (0x685ae0), unless the viewed player is
// out of the game (+0x35) or +0x11e8 is set while the game is not over
// (+0x125c), when the text 0xbfe is shown instead; not while the
// game is watched. When the dialog closes, the main view gets the focus
// back up its parents.
void GameScreen::showChatDialog()
{
    if (m_isGameOver == 0 && (g_game->getViewedPlayer()->m_gameStatus != 0 || m_hasResigned != 0)) {
        m_messagePanels[0]->show_message(1, get_text(0xbfe), 0xf3, 0, NULL, -1, NULL, -1);
        return;
    }
    if (m_world->isWatching())
        return;
    openChatDialog(this, [this] {
        Panel *child = m_mainView;
        for (Panel *parent = m_mainView->m_parent; parent != NULL; parent = parent->m_parent) {
            parent->push_focus(child);
            child = parent;
        }
    });
}

// 0x6bc8b0
// The command 0x1d: the text 0xbe4 shown and the game in mode 0x65, in which
// the main view's next left click orders the selection on the object under
// it with the action 0x68 (convert).
void GameScreen::askConvertTarget()
{
    if (!g_gameScreen->canTakeOrders())
        return;
    m_messagePanels[0]->show_message(1, get_text(0xbe4), 0xf3, 0, NULL, -1, NULL, -1);
    g_game->set_game_mode(0x65, 0);
}

// 0x6bc900
// The command 0xe: the diplomacy dialog (TribeDiplomacyDialog) over the
// screen, and the diplomacy button's flash stopped (0x6c9670).
void GameScreen::showDiplomacyDialog()
{
    if (!g_gameScreen->canTakeOrders())
        return;
    new TribeDiplomacyDialog(this);
    setDiplomacyFlash(false);
}

// 0x6bc990
// The command 0xa0: the viewed player's 0x73e820.
void GameScreen::FUN_006bc990()
{
    if (g_gameScreen->canTakeOrders())
        g_game->getViewedPlayer()->sendSelectionToDropOff();
}

// 0x6bc9c0
// The command 0x9f: the relic the viewed player's selected object carries
// dropped.
// Same 0.88: the calls and arguments are the executable's; it pushes the
// selected object from memory where this compiler loads it first.
void GameScreen::dropRelic()
{
    if (g_gameScreen->canTakeOrders()) {
        RGE_Static_Object *carrier = g_game->getViewedPlayer()->m_selectedObject;
        static_cast<TRIBE_Command *>(g_game->world->m_commands)->sendDropRelic(carrier);
    }
}

// 0x6bca00
// The command 0x32: the text 0xc19 shown and the game in mode 0x88, unless
// the viewed player is out of the game (+0x35) or +0x11e8 is set while the
// game is not over (+0x125c).
void GameScreen::askSignalPlace()
{
    if (!g_gameScreen->canTakeOrders())
        return;
    if (m_isGameOver == 0) {
        if (g_game->getViewedPlayer()->m_gameStatus != 0)
            return;
        if (m_hasResigned != 0)
            return;
    }
    m_messagePanels[0]->show_message(1, get_text(0xc19), 0xf3, 0, NULL, -1, NULL, -1);
    g_game->set_game_mode(0x88, 0);
}

// 0x6bca80
// The fog of war toggled (while the game is watched, or with cheats in a
// game whose kind is not 1): the world's fog flag flipped, and the tiles'
// fogged bit (0x4000000) set everywhere when it went off, or cleared when
// it came on and the screen's +0xb88 is 0; the map view redrawn.
void GameScreen::toggleFogOfWar()
{
    if (m_world->isWatching()
        || g_game->getGameOptions().pointer->mMultiPlayerKind != 1 && g_game->getGameOptions().pointer->mCheatsEnabled) {
        g_game->setFogOfWar(m_world->m_map->m_fogFlag == 0);
        if (!m_world->getFogOfWar())
            m_world->m_map->m_unifiedVisMap->addBits(0x4000000);
        else if (m_watchingViewOptions->m_visibilityMode == 0)
            m_world->m_map->m_unifiedVisMap->removeBits(0x4000000);
        if (RGE_Diamond_Map *map = reinterpret_cast<RGE_Diamond_Map *>(g_game->getMapView()))
            map->redrawAll();
    }
}

// 0x6bcc10
// The command 0x25: the text 0xc00 shown and the game in mode 0x6a, in which
// the main view's next left click gives the object under it (its slot 67's
// kind 2) to the player's slot 55.
void GameScreen::askFollowTarget()
{
    if (!g_gameScreen->canTakeOrders())
        return;
    m_messagePanels[0]->show_message(1, get_text(0xc00), 0xf3, 0, NULL, -1, NULL, -1);
    g_game->set_game_mode(0x6a, 0);
}

// 0x6bcc60
// The formation buttons (the commands 0x53 to 0x57, `formation` 0, 4, 2,
// 7, 8): with an object selected, the viewed player's slot 60 (the
// command 0x17) and the four buttons 10 to 13 drawn up (slot 52 with 0),
// then the one of the formation down (11 for 4, 12 for 7, 13 for 8, else
// 10); with none, the game's mode back to 0 (0x6bc610).
void GameScreen::setFormation(int formation)
{
    if (!g_gameScreen->canTakeOrders())
        return;
    if (m_selectedObject == NULL) {
        cancelCommand();
        return;
    }
    g_game->getViewedPlayer()->setSelectionFormation(formation);
    m_buttons[10]->set_state(0);
    m_buttons[11]->set_state(0);
    m_buttons[12]->set_state(0);
    m_buttons[13]->set_state(0);
    if (formation == 4)
        m_buttons[11]->set_state(1);
    else if (formation == 7)
        m_buttons[12]->set_state(1);
    else if (formation == 8)
        m_buttons[13]->set_state(1);
    else
        m_buttons[10]->set_state(1);
}

// 0x6bcd60
// The formation buttons (the command 0xa): the buttons' kind 5, the five
// formations (the commands 0x53 to 0x57, their help 0xa03b to 0xa03f) and
// the button 0x89 (back to the units' buttons).
void GameScreen::showFormationButtons()
{
    m_commandButtonsKind = 5;
    clearCommandButtons();
    setCommandButton(m_commandShape.pointer, 0, 0x2c, 0x53, 0, LocalizedString(0xa03b), -1, 0, 0, 0, 0, 0);
    setCommandButton(m_commandShape.pointer, 1, 0x2b, 0x54, 0, LocalizedString(0xa03c), -1, 0, 0, 0, 0, 0);
    setCommandButton(m_commandShape.pointer, 2, 0x28, 0x55, 0, LocalizedString(0xa03d), -1, 0, 0, 0, 0, 0);
    setCommandButton(m_commandShape.pointer, 3, 0x3f, 0x56, 0, LocalizedString(0xa03e), -1, 0, 0, 0, 0, 0);
    setCommandButton(m_commandShape.pointer, 4, 0x3e, 0x57, 0, LocalizedString(0xa03f), -1, 0, 0, 0, 0, 0);
    setCommandButton(m_commandShape.pointer, 14, 0, 0x89, 0, LocalizedString(0x132f), -1, 0, 0, 0, 0, 0);
    hideUnusedButtons();
}

// 0x6bcfd0
// Alt+F5: the frame rate shown in place of the inventory's panel; asked
// again, nothing the first time, and the next the inventory back.
void GameScreen::toggleFrameRate()
{
    if (g_game->frame_rate_shown != 0) {
        if (g_frameRateToggledTwice == 0) {
            g_frameRateToggledTwice = 1;
            return;
        }
        g_game->frame_rate_shown = 0;
        m_fpsPanel->set_visible(0);
        m_inventoryPanel->set_visible(1);
        return;
    }
    g_frameRateToggledTwice = 0;
    g_game->frame_rate_shown = 1;
    m_fpsPanel->set_visible(1);
    m_inventoryPanel->set_visible(0);
}

// 0x6bd050
// The speed keys (the commands 0x15, `faster` set, and 0x16): unless the
// game's speed is locked, the next speed up or down from the world's, sent
// as the viewed player's command; in a multiplayer game no faster than the
// speed 2 and at most one change each 200 ms; nothing in the program mode 2.
// 0.893 for the layout only: the calls, the tests and the stores match in
// order; the executable sets its flags of the multiplayer tests the other way
// round (1, then 0 when multiplayer) and keeps the temporaries in other slots.
// Comparisons written with their operands in the executable's order
// (0.897).
void GameScreen::changeGameSpeed(int faster)
{
    if (g_game->getGameOptions().pointer->mSpeedLocked)
        return;
    DWORD now = TimeSystem::GetMilliseconds();
    bool allowed = now - m_lastSpeedChangeTime >= 200 || g_game->getGameOptions().pointer->mMultiPlayerKind == 0;
    if (!allowed)
        return;
    m_lastSpeedChangeTime = now;
    if (g_game->prog_mode.pointer->m_mode == 2)
        return;
    float speed = m_world->getSpeed();
    float next;
    if (faster) {
        if (speed == getGameSpeed(0)) {
            next = getGameSpeed(1);
        } else if (speed == getGameSpeed(1)) {
            next = getGameSpeed(2);
        } else {
            bool single = speed == getGameSpeed(2) && g_game->getGameOptions().pointer->mMultiPlayerKind == 0;
            next = getGameSpeed(3);
            if (!single) {
                if (!(next == speed && g_game->getGameOptions().pointer->mMultiPlayerKind == 0))
                    return;
                next = getGameSpeed(4);
            }
        }
    } else {
        if (speed == getGameSpeed(4))
            next = getGameSpeed(3);
        else if (speed == getGameSpeed(3))
            next = getGameSpeed(2);
        else if (speed == getGameSpeed(2))
            next = getGameSpeed(1);
        else if (speed == getGameSpeed(1))
            next = getGameSpeed(0);
        else
            return;
    }
    if (next != 0.0f) {
        WorldPlayerIndexIncludingGaia player(g_game->getViewedPlayer()->m_index);
        static_cast<TRIBE_Command *>(m_world->m_commands)->sendGameSpeed(player, next);
    }
}

// 0x6bd380
// The command 0x2f: with an object selected, the selection sent to the
// viewed player's second point (+0x2698's place, when not at 0, 0; slot
// 42 without a target).
// Each getViewedPlayer called first, in the executable's order,
// and the coordinates read after (exact).
void GameScreen::sendSelectionToOtherPoint()
{
    if (!g_gameScreen->canTakeOrders() || g_game->getViewedPlayer()->m_selectedObject == NULL)
        return;
    int x = (int)g_game->getViewedPlayer()->m_otherPointX;
    WorldPlayer *forY = g_game->getViewedPlayer();
    if (x != 0 || (int)forY->m_otherPointY != 0) {
        WorldPlayer *player = g_game->getViewedPlayer();
        forY = g_game->getViewedPlayer();
        WorldPlayer *forX = g_game->getViewedPlayer();
        player->moveSelection(NULL, forX->m_otherPointX, forY->m_otherPointY);
    }
}

// 0x6bd430
// The commands 0x2e and 0x2f: the next idle military unit (0x6c10c0, after
// the selected object when it is ready, +0x4c 2, and of a military class,
// else after the last one found, +0x12b8) selected alone and the view moved
// to it; the sound 3 when there is none.
// The viewed player of each call fetched before its arguments,
// and the found object's branch first (0.984).
void GameScreen::nextIdleMilitary()
{
    RGE_Static_Object *selected = g_game->getViewedPlayer()->m_selectedObject;
    int after;
    short objectClass;
    if (selected != NULL && selected->m_state == 2
        && ((objectClass = selected->m_master->m_objectClass) == 0 || objectClass == 6 || objectClass == 0xc
            || objectClass == 0xd || objectClass == 0x12 || objectClass == 0x2b || objectClass == 0x16
            || objectClass == 0x17 || objectClass == 0x18 || objectClass == 0x1a || objectClass == 0x1c
            || objectClass == 0x23 || objectClass == 0x24 || objectClass == 0x2c || objectClass == 0x2d
            || objectClass == 0x2e || objectClass == 0x2f || objectClass == 0x32 || objectClass == 0x33
            || objectClass == 0x36 || objectClass == 0x14 || objectClass == 0x3b || objectClass == 0x37))
        after = selected->m_id;
    else
        after = m_lastIdleMilitaryId;
    RGE_Static_Object *object = findIdleMilitary(after);
    if (object != NULL) {
        g_game->getViewedPlayer()->deselectAll();
        g_game->getViewedPlayer()->selectObject(object, 1);
        WorldPlayer *player = g_game->getViewedPlayer();
        float shift = -player->heightOffset(object->m_z);
        player = g_game->getViewedPlayer();
        player->setViewPosition(object->m_x - shift, shift + object->m_y, 0);
        player = g_game->getViewedPlayer();
        player->setMapPosition((short)object->m_x, (short)object->m_y);
    } else {
        g_gameSoundEffectsManager->cueSound(3, 0, 0);
    }
}

// 0x6bd5e0
// The command 0xa1: the next idle villager (0x6c1290, after the selected
// object when it is of the classes 4, 0x15, 0x13 or 2, else after the last
// one found, +0x12b4) selected alone and the view moved to it; the sound 3
// when there is none.
// The viewed player of each call fetched before its arguments,
// and the found object's branch first (0.976; the rest is which
// operand of the sum is loaded first).
void GameScreen::nextIdleVillager()
{
    RGE_Static_Object *selected = g_game->getViewedPlayer()->m_selectedObject;
    int after;
    if (selected != NULL) {
        short objectClass = selected->m_master->m_objectClass;
        if (objectClass == 4 || objectClass == 0x15 || objectClass == 0x13 || objectClass == 2) {
            after = selected->m_id;
            goto found;
        }
    }
    after = m_lastIdleVillagerId;
found:
    RGE_Static_Object *object = findIdleVillager(after);
    if (object != NULL) {
        g_game->getViewedPlayer()->deselectAll();
        g_game->getViewedPlayer()->selectObject(object, 1);
        WorldPlayer *player = g_game->getViewedPlayer();
        float shift = -player->heightOffset(object->m_z);
        player = g_game->getViewedPlayer();
        player->setViewPosition(object->m_x - shift, shift + object->m_y, 0);
        player = g_game->getViewedPlayer();
        player->setMapPosition((short)object->m_x, (short)object->m_y);
    } else {
        g_gameSoundEffectsManager->cueSound(3, 0, 0);
    }
}

// 0x6bd710
// The command 0x30: with an object selected, the selection sent to the
// viewed player's retreat point (+0x26a8's place, when not at 0, 0; slot
// 42 without a target).
// Each getViewedPlayer called first, in the executable's order,
// and the coordinates read after (exact).
void GameScreen::sendSelectionToRetreatPoint()
{
    if (!g_gameScreen->canTakeOrders() || g_game->getViewedPlayer()->m_selectedObject == NULL)
        return;
    int x = (int)g_game->getViewedPlayer()->m_retreatX;
    WorldPlayer *forY = g_game->getViewedPlayer();
    if (x != 0 || (int)forY->m_retreatY != 0) {
        WorldPlayer *player = g_game->getViewedPlayer();
        forY = g_game->getViewedPlayer();
        WorldPlayer *forX = g_game->getViewedPlayer();
        player->moveSelection(NULL, forX->m_retreatX, forY->m_retreatY);
    }
}

// 0x6bd7c0
// The command 8: the viewed player's groups' 0x74f0c0 (with -1), then the
// general buttons again.
void GameScreen::FUN_006bd7c0()
{
    if (g_gameScreen->canTakeOrders()) {
        g_game->getViewedPlayer()->assignSelectionToGroup(-1);
        showSelectionButtons();
    }
}

// 0x6bd7f0
// The hotkeys 0 to 9 (0 as 10): the same with that group.
void GameScreen::assignGroup(int value)
{
    if (g_gameScreen->canTakeOrders()) {
        g_game->getViewedPlayer()->assignSelectionToGroup(value);
        showSelectionButtons();
    }
}

// 0x6bd830
// The command 0x24: the text 0xbff shown and the game in mode 0x6b, in which
// the main view's next left click gives the object under it (its slot 67's
// kind 0xd) to the player's slot 54.
void GameScreen::askGuardTarget()
{
    if (!g_gameScreen->canTakeOrders())
        return;
    m_messagePanels[0]->show_message(1, get_text(0xbff), 0xf3, 0, NULL, -1, NULL, -1);
    g_game->set_game_mode(0x6b, 0);
}

// 0x6bd880
// The command 0x1c: the text 0xbe3 shown and the game in mode 0x66, in which
// the main view's next left click orders the selection on the object under
// it with the action 0x69 (heal).
void GameScreen::askHealTarget()
{
    if (!g_gameScreen->canTakeOrders())
        return;
    m_messagePanels[0]->show_message(1, get_text(0xbe3), 0xf3, 0, NULL, -1, NULL, -1);
    g_game->set_game_mode(0x66, 0);
}

// 0x6bd8d0
// The market's buttons, each a resource (1, 0, 2 and 0x38 in that order):
// the commands 0x7f to 0x82 (one) and 0xaf to 0xb2 (five, `count`) the
// viewed player's 0x73f0a0, 0x83 to 0x86 and 0xb3 to 0xb6 its 0x73e740.
void GameScreen::marketTrade(int command, int count)
{
    if (!g_gameScreen->canTakeOrders())
        return;
    switch (command) {
    case 0x7f:
    case 0xaf:
        g_game->getViewedPlayer()->sendSellCommand(1, count);
        break;
    case 0x80:
    case 0xb0:
        g_game->getViewedPlayer()->sendSellCommand(0, count);
        break;
    case 0x81:
    case 0xb1:
        g_game->getViewedPlayer()->sendSellCommand(2, count);
        break;
    case 0x82:
    case 0xb2:
        g_game->getViewedPlayer()->sendSellCommand(0x38, count);
        break;
    case 0x83:
    case 0xb3:
        g_game->getViewedPlayer()->sendBuyCommand(1, count);
        break;
    case 0x84:
    case 0xb4:
        g_game->getViewedPlayer()->sendBuyCommand(0, count);
        break;
    case 0x85:
    case 0xb5:
        g_game->getViewedPlayer()->sendBuyCommand(2, count);
        break;
    case 0x86:
    case 0xb6:
        g_game->getViewedPlayer()->sendBuyCommand(0x38, count);
        break;
    }
}

// 0x6bd9c0
// The command 0xf (and Alt+F10): the in-game menu (InGameMenuDialog) over
// the screen; in the program's mode 3 the commands received for the turn
// are carried out first.
void GameScreen::showInGameMenu()
{
    if (g_game->prog_mode.pointer->m_mode == 3)
        static_cast<TRIBE_Command *>(m_world->m_commands)->executeReceived();
    new InGameMenuDialog(this);
}

// 0x6bda60
// The command 0xc: the other page of a villager's buildings.
void GameScreen::toggleBuildingsPage()
{
    if (m_commandButtonsKind == 3)
        showMilitaryBuildings();
    else if (m_commandButtonsKind == 4)
        showEconomicBuildings();
}

// 0x6bda80
// The command 2: with any of the viewed player's objects selected, the text 0xbe0
// shown and the game in mode 4, in which the main view's next left
// click goes to its slot 64.
void GameScreen::askMoveTarget()
{
    if (!g_gameScreen->canTakeOrders())
        return;
    RGE_Static_Object **objects;
    short count;
    if (g_game->getViewedPlayer()->findSelectedObjects(&objects, &count, -1, -1, -1, -1, 0, 0, 0)) {
        m_messagePanels[0]->show_message(1, get_text(0xbe0), 0xf3, 0, NULL, -1, NULL, -1);
        g_game->set_game_mode(4, 0);
    }
}

// 0x6bdb20
// The command 0x7d: the view moved to the viewed player's second point
// (+0x2698) when it has one.
// The three getViewedPlayer of each call made first, in the
// executable's order (the y's, the x's, then the one called), and the
// coordinates read after (exact).
void GameScreen::moveViewToOtherPoint()
{
    if (g_game->getViewedPlayer()->m_otherPointFlag != 0) {
        WorldPlayer *forY = g_game->getViewedPlayer();
        WorldPlayer *forX = g_game->getViewedPlayer();
        WorldPlayer *player = g_game->getViewedPlayer();
        player->setViewPosition(forX->m_otherPointX, forY->m_otherPointY, 0);
        forY = g_game->getViewedPlayer();
        forX = g_game->getViewedPlayer();
        player = g_game->getViewedPlayer();
        player->setMapPosition((short)forX->m_otherPointX, (short)forY->m_otherPointY);
    }
}

// 0x6bdbd0
// The command 0x7e: the view moved to the viewed player's retreat point
// (+0x26a8) when it has one.
// The three getViewedPlayer of each call made first, in the
// executable's order (the y's, the x's, then the one called), and the
// coordinates read after (exact).
void GameScreen::moveViewToRetreatPoint()
{
    if (g_game->getViewedPlayer()->m_retreatFlag != 0) {
        WorldPlayer *forY = g_game->getViewedPlayer();
        WorldPlayer *forX = g_game->getViewedPlayer();
        WorldPlayer *player = g_game->getViewedPlayer();
        player->setViewPosition(forX->m_retreatX, forY->m_retreatY, 0);
        forY = g_game->getViewedPlayer();
        forX = g_game->getViewedPlayer();
        player = g_game->getViewedPlayer();
        player->setMapPosition((short)forX->m_retreatX, (short)forY->m_retreatY);
    }
}

// 0x6bdc80
void GameScreen::showNoSelectionButtons()
{
    clearCommandButtons();
    hideUnusedButtons();
}

// 0x6bdc90
// The command 0x6e: with an object selected, the viewed player's selected
// objects of the class 0x36 (the unpacked siege), or else those of 0x6d
// (findSelectedObjects's third test), given the unit order 1 (packing).
void GameScreen::packSelection()
{
    if (!g_gameScreen->canTakeOrders())
        return;
    if (g_game->getViewedPlayer()->m_selectedObject == NULL)
        return;
    RGE_Static_Object **objects;
    short count;
    if (g_game->getViewedPlayer()->findSelectedObjects(&objects, &count, -1, 0x36, -1, -1, 0, 0, 0)
        || g_game->getViewedPlayer()->findSelectedObjects(&objects, &count, -1, -1, 0x6d, -1, 0, 0, 0))
        static_cast<TRIBE_Command *>(m_world->m_commands)->sendUnitOrder(objects, count, 1, 0, NULL, 0.0f, 0.0f, -1);
}

// 0x6bdd70
// The command 0x26: the text 0xc01 shown, the game in mode 0x6d and the main
// view's kept places emptied (clearTables), which the mode's clicks then
// fill.
void GameScreen::askWaypoints()
{
    if (!g_gameScreen->canTakeOrders())
        return;
    m_messagePanels[0]->show_message(1, get_text(0xc01), 0xf3, 0, NULL, -1, NULL, -1);
    g_game->set_game_mode(0x6d, 0);
    m_mainView->clearTables();
}

// 0x6bddd0
// Pause (its button, the key): unless this computer's player only watches,
// and not twice within a second in a multiplayer game, the screen's
// request turns the pause on or off (not in the program's mode 2); the
// pressed button among the speeds shown again: pause while the game is
// held, else the speed's.
// The speeds tested in an if/else chain as the executable does
// (a switch made a subtraction ladder; exact).
void GameScreen::togglePause()
{
    if (g_game->world->isLocalPlayerSpectator())
        return;
    TimeSystem::TimeMs now = TimeSystem::GetMilliseconds();
    bool toggle = now - m_lastPauseTime >= 1000 || g_game->getGameOptions().pointer->mMultiPlayerKind == 0;
    if (toggle) {
        m_lastPauseTime = now;
        if (g_game->prog_mode.pointer->m_mode != 2)
            m_pauseRequest.toggleRequest();
    }
    if (m_pauseButton->m_visible) {
        if (g_commHandler->isHoldingGame()) {
            m_pauseButton->set_radio_button();
        } else {
            int speed = g_commHandler->m_commandLog.m_replaySpeed;
            if (speed == 0)
                m_slowdownButton->set_radio_button();
            else if (speed == 1)
                m_defaultSpeedButton->set_radio_button();
            else if (speed == 2)
                m_speedupButton->set_radio_button();
            else
                m_extraSpeedupButton->set_radio_button();
        }
    }
}

// 0x6bdf20
// Placement's buttons (modes 7, 0x15, 0x6f: building, wall, gather point):
// +0x720 cleared, Remove Gather Point (0) in 0x6f only, and Cancel (14).
void GameScreen::showPlacementButtons()
{
    for (int i = 0; i < 15; i++)
        m_buttons[i]->m_hasCommand = 0;
    if (g_game->game_mode == 0x6f)
        setCommandButton(m_commandShape.pointer, 0, 0x2e, 0x98, 0, LocalizedString(0x1355), -1, 0, 0, 0, 0, 0);
    setCommandButton(m_commandShape.pointer, 14, 0, 0x89, 0, LocalizedString(0x132f), -1, 0, 0, 0, 0, 0);
    hideUnusedButtons();
}

// 0x6be050
// The world seen from another player (the watching player's drop-down),
// with cheats on or while the game is watched: the viewed player's
// selection emptied, the game's mode 6 (in its sub-mode 1) left for 0, and
// the game's slot 11 given the player.
// The player goes to slot 11 as a world player's index, a four-byte object
// copied into its argument slot.
void GameScreen::viewAsPlayer(WorldPlayerIndexIncludingGaia player)
{
    if (g_game->getGameOptions().pointer->mCheatsEnabled || m_world->isWatching()) {
        g_game->getViewedPlayer()->deselectAll();
        if (g_game->game_mode == 6 && g_game->sub_game_mode == 1)
            g_game->set_game_mode(0, 0);
        g_game->setViewedPlayer(player);
    }
}

// 0x6be150
// The command 0x14: the quick chat dialog opened, unless the viewed player
// is out of the game (+0x35) or has resigned (+0x11e8) in a game that is not
// over (+0x125c), which shows the text 0xbfe instead.
void GameScreen::openQuickChat()
{
    if (m_isGameOver == 0 && (g_game->getViewedPlayer()->m_gameStatus != 0 || m_hasResigned != 0)) {
        m_messagePanels[0]->show_message(1, get_text(0xbfe), 0xf3, 0, NULL, -1, NULL, -1);
        return;
    }
    new TribeSendQuickMessageDialog(this, 0);
}

// 0x6be230
// The command 0x31: the buttons' kind 0x11, the delete button (the
// command 0xa7, its help 0x1342) and the button 0x89 (back to the units'
// buttons).
void GameScreen::showDeleteButtons()
{
    m_commandButtonsKind = 0x11;
    clearCommandButtons();
    setCommandButton(m_commandShape.pointer, 0, 0x3b, 0xa7, 0, LocalizedString(0x1342), -1, 0, 0, 0, 0, 0);
    setCommandButton(m_commandShape.pointer, 14, 0, 0x89, 0, LocalizedString(0x132f), -1, 0, 0, 0, 0, 0);
    hideUnusedButtons();
}

// 0x6be340
// The command 0x1f: the text 0xbec shown and the game in mode 0x68, in which
// the main view's next left click orders the selection on the object under
// it of the action 0x6a (repair).
void GameScreen::askRepairTarget()
{
    if (!g_gameScreen->canTakeOrders())
        return;
    m_messagePanels[0]->show_message(1, get_text(0xbec), 0xf3, 0, NULL, -1, NULL, -1);
    g_game->set_game_mode(0x68, 0);
}

// 0x6be390
// A technology's button (the command 0x11): the object panel back to its
// mode 1 from 3; when the viewed player can pay for it, it is researched at
// the selected building, else the sound 3 and the reason in the message
// panel.
void GameScreen::researchTech(unsigned short tech)
{
    if (!g_gameScreen->canTakeOrders())
        return;
    if (m_objectPanel->getMode() == 3)
        m_objectPanel->setMode(1);
    short missing;
    if (!g_game->getViewedPlayer()->canResearch(tech, &missing, 0, 0)) {
        char text[0x200];
        g_gameSoundEffectsManager->cueSound(3, 0, 0);
        g_game->getTypedStringWithValue(0x67, 1, missing, text, 0x200);
        m_messagePanels[0]->show_message(1, text, 0x24, 0, NULL, -1, NULL, -1);
        return;
    }
    g_game->getViewedPlayer()->researchAtSelection(tech);
}

// 0x6be490
// The views' first flag (the world's +0x224; button 19's hot key and help
// follow it) and the kind of the three views (+0x2c4: 0, 2 or 3), which the
// score panels and +0x11ec follow.
void GameScreen::setScoreDisplay(bool value, int kind)
{
    if (value != m_world->m_scoreDisplayOn) {
        if (!value) {
            setButtonTextAndHotKey(m_buttons[19], 0, 0x18, 0, g_game->getStringText(0x1014), 0);
            m_buttons[19]->set_help_info(PanelHelp(localizedText(0x1334), -1));
        } else {
            setButtonTextAndHotKey(m_buttons[19], 0, 0x18, 0, g_game->getStringText(0x1015), 0);
            m_buttons[19]->set_help_info(PanelHelp(localizedText(0x1335), -1));
        }
        resetHelp();
    }
    m_world->m_scoreDisplayOn = value;
    m_scoreMode = kind;
    if (kind == 2)
        m_statisticsKind = 1;
    else if (kind == 3)
        m_statisticsKind = 2;
    else
        m_statisticsKind = 0;
    setStatisticsKind(m_statisticsKind);
    for (int i = 0; i < 15; i++) {
        if (TMessagePanel *panel = m_scorePanels[i].get())
            panel->set_visible(value);
    }
    if (value)
        refreshScores();
}

// 0x6be6c0
// The command 0x27: the text 0xc02 shown and the game in mode 0x6c, in which
// the main view's next left click gives the tile under it to the player's
// slot 59.
void GameScreen::askScoutPlace()
{
    if (!g_gameScreen->canTakeOrders())
        return;
    m_messagePanels[0]->show_message(1, get_text(0xc02), 0xf3, 0, NULL, -1, NULL, -1);
    g_game->set_game_mode(0x6c, 0);
}

// 0x6be980
// A group of units (1 to 10) selected, `replace` set, or added to the
// selection; nothing while the screen takes no orders.
void GameScreen::selectGroup(int group, int replace)
{
    if (!g_gameScreen->canTakeOrders())
        return;
    if (replace)
        g_game->getViewedPlayer()->deselectAll();
    g_game->getViewedPlayer()->selectGroup(group);
}

// 0x6be710
// The keys of the buildings (0 to 14: the town center, barracks, ... ): the
// viewed player's next building of that kind after the selected one (the
// first when the selection is not one), selected alone and the view moved
// to it; for the town center, when the player has none, the same with the
// kind 0x1bc. Nothing while the screen takes no orders.
// The viewed player of the last three calls fetched before their
// arguments (0.930). Each search an if/else with its
// own call (the executable's tail is merged but each branch fetches the
// viewed player for the call) and the kind an int as the executable
// compares it (0.962). Left: the selection read after the call's
// viewed player rather than before, and the view's y summed in the other
// operand order (`object->m_y + shift` tried, no change): layout only.
void GameScreen::selectNextBuilding(int key)
{
    if (!g_gameScreen->canTakeOrders())
        return;
    int kind;
    switch (key) {
    case 0:
        kind = 0x6d;
        break;
    case 1:
        kind = 0xc;
        break;
    case 2:
        kind = 0x2d;
        break;
    case 3:
        kind = 0x54;
        break;
    case 4:
        kind = 0x31;
        break;
    case 5:
        kind = 0x65;
        break;
    case 6:
        kind = 0x68;
        break;
    case 7:
        kind = 0x6e;
        break;
    case 8:
        kind = 0x52;
        break;
    case 9:
        kind = 0x67;
        break;
    case 10:
        kind = 0x44;
        break;
    case 11:
        kind = 0xd1;
        break;
    case 12:
        kind = 0x57;
        break;
    case 13:
        kind = 0x248;
        break;
    case 14:
        kind = 0x232;
        break;
    default:
        return;
    }
    RGE_Static_Object *object;
    if (g_game->getViewedPlayer()->m_selectedObject != NULL
        && g_game->getViewedPlayer()->m_selectedObject->m_master->m_id == kind)
        object = g_game->getViewedPlayer()->findNextObjectOfMaster(kind, g_game->getViewedPlayer()->m_selectedObject);
    else
        object = g_game->getViewedPlayer()->findNextObjectOfMaster(kind, NULL);
    if (object == NULL) {
        if (kind != 0x6d)
            return;
        if (g_game->getViewedPlayer()->m_selectedObject != NULL
            && g_game->getViewedPlayer()->m_selectedObject->m_master->m_id == 0x1bc)
            object = g_game->getViewedPlayer()->findNextObjectOfMaster(0x1bc, g_game->getViewedPlayer()->m_selectedObject);
        else
            object = g_game->getViewedPlayer()->findNextObjectOfMaster(0x1bc, NULL);
        if (object == NULL)
            return;
    }
    g_game->getViewedPlayer()->deselectAll();
    g_game->getViewedPlayer()->selectObject(object, 1);
    WorldPlayer *player = g_game->getViewedPlayer();
    float shift = -player->heightOffset(object->m_z);
    player = g_game->getViewedPlayer();
    player->setViewPosition(object->m_x - shift, shift + object->m_y, 0);
    player = g_game->getViewedPlayer();
    player->setMapPosition((short)object->m_x, (short)object->m_y);
}

// 0x6be9d0
// The command 0x33 (a gather point): with an object selected, a building
// (unit level 10 or 2) whose gather point is an object has that object
// flashed (1.5 s); the text 0xc0c shown and the game in mode 0x6f, in
// which the main view's next click places the gather point.
void GameScreen::askGatherPoint()
{
    if (!g_gameScreen->canTakeOrders() || g_game->getViewedPlayer()->m_selectedObject == NULL)
        return;
    unsigned char level = g_game->getViewedPlayer()->getSelectionUnitLevel();
    if (level == 10 || level == 2) {
        TRIBE_Building_Object *building = static_cast<TRIBE_Building_Object *>(m_selectedObject);
        if (building->m_hasGatherPoint != 0 && building->m_gatherPointObject != -1) {
            RGE_Static_Object *object = m_world->getObject(building->m_gatherPointObject);
            if (object != NULL)
                m_mainView->flashObject(object->m_id, 1500, 2, 2);
        }
    }
    m_messagePanels[0]->show_message(1, get_text(0xc0c), 0xf3, 0, NULL, -1, NULL, -1);
    g_game->set_game_mode(0x6f, 0);
}

// 0x6beaa0
// The command 0x34: the selected object flashed (1.5 s) and its command 0x79
// sent (0x812fc0).
void GameScreen::FUN_006beaa0()
{
    if (!g_gameScreen->canTakeOrders() || g_game->getViewedPlayer()->m_selectedObject == NULL)
        return;
    m_mainView->flashObject(g_game->getViewedPlayer()->m_selectedObject->m_id, 1500, 2, 2);
    static_cast<TRIBE_Command *>(m_world->m_commands)->sendSetRetreatPoint(g_game->getViewedPlayer()->m_selectedObject->m_id);
}

// 0x6beb20
// The command 0x4f: with an object selected, the text 0xbe2 shown and the
// game in mode 0x6e, in which the main view's next left click gives the
// object under it to the player's orders.
void GameScreen::askMode6eTarget()
{
    if (!g_gameScreen->canTakeOrders())
        return;
    if (g_game->getViewedPlayer()->m_selectedObject == NULL)
        return;
    m_messagePanels[0]->show_message(1, get_text(0xbe2), 0xf3, 0, NULL, -1, NULL, -1);
    g_game->set_game_mode(0x6e, 0);
}

// 0x6beb80
// The command 5: the viewed player's slot 46.
void GameScreen::stopSelection()
{
    if (g_gameScreen->canTakeOrders())
        g_game->getViewedPlayer()->stopSelection();
}

// 0x6bebb0, 0x44a090 (lambda)
// The command 0x95: the tech tree screen (TechTreeScreen) of the game's
// options and the viewed player pushed on the screen stack, with nothing
// to do when it closes (the lambda's empty body is folded with the other
// empty functions).
void GameScreen::showTechTree()
{
    GameOptions *options = g_game->getGameOptions().pointer;
    g_screenStack->push(new TechTreeScreen([] {}, options, g_game->getViewedPlayer(), 0, -1));
}

// 0x6beca0
// The commands 0x19 to 0x1b and 0x96: the viewed player's 0x73f340 with 0
// to 2 and -1.
void GameScreen::setSelectionTradeAttribute(int value)
{
    if (g_gameScreen->canTakeOrders())
        g_game->getViewedPlayer()->sendSelectionTradeAttribute(value);
}

// 0x6becd0
// The train button (the commands 0x12 and 0x71): `count` of a master (below
// 0, taken off the queues) at the viewed player's selected buildings of the
// selected one's master, no more than their queues have room for (15
// each); with no room, the sound 3 and the text 0xc10. More than the player
// can pay for: as many as it can, with the sound and the reason in the
// message panel (none at all: nothing more). Then the master is the game's
// placed one and the training is sent (kind 129).
void GameScreen::trainUnit(int master, short count)
{
    if (!g_gameScreen->canTakeOrders())
        return;
    if (m_objectPanel->getMode() == 3)
        m_objectPanel->setMode(1);
    if (m_selectedObject == NULL || m_selectedObject->m_master->m_masterType != 0x50)
        return;
    RGE_Static_Object **buildings;
    short buildingCount;
    if (!g_game->getViewedPlayer()->findSelectedObjects(&buildings, &buildingCount, 3, -1, -1, -1, 0, 0, 0))
        return;
    int room = 0;
    for (int i = 0; i < buildingCount; i++) {
        RGE_Static_Object *building = buildings[i];
        if (building != NULL && building->m_master->m_id == m_selectedObject->m_master->m_id)
            room += 15 - static_cast<TRIBE_Building_Object *>(building)->m_queueCount;
    }
    if (room < count)
        count = (short)room;
    char text[0x200];
    if (count == 0) {
        g_gameSoundEffectsManager->cueSound(3, 0, 0);
        g_game->get_string(0xc10, text, 0x200);
        showColoredMessage(1, text, 0x24, 0);
        return;
    }
    if (count > 0) {
        short missing;
        if (!g_game->getViewedPlayer()->canAfford(master, &missing, count, 1, 0, 0)) {
            bool affordable = false;
            while (count > 1) {
                count--;
                if (g_game->getViewedPlayer()->canAfford(master, &missing, count, 1, 0, 0) == true) {
                    affordable = true;
                    break;
                }
            }
            if (missing == 0xbbd || missing == 0xbe6)
                g_gameSoundEffectsManager->cueSound(0x24, 0, 0);
            else
                g_gameSoundEffectsManager->cueSound(3, 0, 0);
            g_game->getTypedStringWithValue(0x67, 1, missing, text, 0x200);
            m_messagePanels[0]->show_message(1, text, 0x24, 0, NULL, -1, NULL, -1);
            if (!affordable)
                return;
        }
    }
    g_game->setPlacedMaster(master, 0, 0);
    static_cast<TRIBE_Command *>(m_world->m_commands)
        ->sendMultiQueue(WorldPlayerIndexIncludingGaia(g_game->getViewedPlayer()->m_index), buildings,
                       g_game->getViewedPlayer()->m_selectedObject->m_master->m_id, buildingCount, master, count);
}

// 0x6befe0
// The command 9: the viewed player's groups' 0x755370, then the general
// buttons again.
void GameScreen::ungroupSelection()
{
    if (g_gameScreen->canTakeOrders()) {
        g_game->getViewedPlayer()->ungroupSelection();
        showSelectionButtons();
    }
}

// 0x6bf010
// The stance buttons (the commands 0x21, 0x22, 0x16 and 0x23): the viewed
// player's units given the stance (its slot 53), the four buttons (5 to
// 8) let go and the stance's held down.
void GameScreen::setStance(unsigned char stance)
{
    if (!g_gameScreen->canTakeOrders())
        return;
    g_game->getViewedPlayer()->setSelectionStance(stance);
    m_buttons[5]->set_state(0);
    m_buttons[6]->set_state(0);
    m_buttons[7]->set_state(0);
    m_buttons[8]->set_state(0);
    if (stance == 0)
        m_buttons[5]->set_state(1);
    else if (stance == 1)
        m_buttons[6]->set_state(1);
    else if (stance == 2)
        m_buttons[7]->set_state(1);
    else if (stance == 3)
        m_buttons[8]->set_state(1);
}

// 0x6bf100
// The command 0x7: the text 0xbed shown and the game in mode 0x69, in which
// the main view's next left click sends the selection's 0x73eed0 to the tile
// under it.
void GameScreen::askPlaceTarget()
{
    if (!g_gameScreen->canTakeOrders())
        return;
    m_messagePanels[0]->show_message(1, get_text(0xbed), 0xf3, 0, NULL, -1, NULL, -1);
    g_game->set_game_mode(0x69, 0);
}

// 0x6bf150
// The command 0x6f: with an object selected (tested twice), the viewed
// player's selected objects of the class 0x33 (the packed units) given the
// unit order 2 (unpacking) where they stand (-1, -1).
void GameScreen::unpackSelection()
{
    if (!g_gameScreen->canTakeOrders())
        return;
    if (g_game->getViewedPlayer()->m_selectedObject == NULL)
        return;
    if (g_game->getViewedPlayer()->m_selectedObject == NULL)
        return;
    RGE_Static_Object **objects;
    short count;
    if (g_game->getViewedPlayer()->findSelectedObjects(&objects, &count, -1, 0x33, -1, -1, 0, 0, 0))
        static_cast<TRIBE_Command *>(m_world->m_commands)->sendUnitOrder(objects, count, 2, 0, NULL, -1.0f, -1.0f, -1);
}

// 0x6bf210
void GameScreen::clearSelection()
{
    if (g_gameScreen->canTakeOrders()) {
        g_game->getViewedPlayer()->deselectAll();
        g_game->getViewedPlayer()->clearGroups();
    }
}

// 0x6bf250
void GameScreen::setStatisticsKind(int value)
{
    m_mapView->setMode(value);
}

// 0x6bf260
// The viewed player of each call fetched before its arguments
// (0.982).
void GameScreen::centerViewOnSelection()
{
    if (!g_gameScreen->canTakeOrders())
        return;
    if (g_game->getViewedPlayer()->m_selectionCount > 0) {
        float minY = 9999999.0f;
        float minX = 9999999.0f;
        float maxY = -999999.0f;
        float maxX = -999999.0f;
        int count = 0;
        for (int i = 0; i < g_game->getViewedPlayer()->m_selectionCount; i++) {
            RGE_Static_Object *object = g_game->getViewedPlayer()->m_selection[i];
            if (object != NULL) {
                if (object->m_carrier != NULL)
                    object = object->m_carrier;
                count++;
                float x = object->m_x;
                float y = object->m_y;
                minX = x < minX ? x : minX;
                maxX = x > maxX ? x : maxX;
                minY = y < minY ? y : minY;
                maxY = y > maxY ? y : maxY;
            }
        }
        if (count > 0) {
            float x = (maxX + minX) / 2.0f;
            float y = (maxY + minY) / 2.0f;
            WorldPlayer *player = g_game->getViewedPlayer();
            float shift = -player->tileHeightOffset(x, y);
            player = g_game->getViewedPlayer();
            player->setViewPosition(x - shift, shift + y, 0);
            player = g_game->getViewedPlayer();
            player->setMapPosition((short)x, (short)y);
            return;
        }
    }
    RGE_Static_Object *selected = g_game->getViewedPlayer()->m_selectedObject;
    if (selected != NULL) {
        WorldPlayer *player = g_game->getViewedPlayer();
        player->setViewPosition(selected->m_x, selected->m_y, 0);
        player = g_game->getViewedPlayer();
        player->setMapPosition((short)selected->m_x, (short)selected->m_y);
    }
}

// 0x6bf490
// The map's visibility toggled, as 0x6bca80 toggles the fog (while the game
// is watched, or with cheats in a game whose kind is not 1): the world's
// visible flag flipped, and the tiles' visible bit (0x400) cleared
// everywhere when it went off, set when it came on; the map view redrawn.
void GameScreen::toggleVisibility()
{
    if (m_world->isWatching()
        || g_game->getGameOptions().pointer->mMultiPlayerKind != 1 && g_game->getGameOptions().pointer->mCheatsEnabled) {
        g_game->setMapVisible(m_world->m_map->m_mapVisibleFlag == 0);
        if (!m_world->getMapVisible())
            m_world->m_map->m_unifiedVisMap->removeBits(0x400);
        else
            m_world->m_map->m_unifiedVisMap->addBits(0x400);
        if (RGE_Diamond_Map *map = reinterpret_cast<RGE_Diamond_Map *>(g_game->getMapView()))
            map->redrawAll();
    }
}

// 0x6bf5f0
// The commands 0x51 (-45) and 0x52 (45): the selected object's group
// (+0x84, when it has one) turned by an angle (the viewed player's slot
// 62, the command 0x19), after the object's slot 47.
void GameScreen::rotateFormation(int angle)
{
    if (!g_gameScreen->canTakeOrders())
        return;
    if (g_game->getViewedPlayer()->m_selectedObject == NULL)
        return;
    if (g_game->getViewedPlayer()->m_selectedObject->m_unitGroupId == -1)
        return;
    g_game->getViewedPlayer()->m_selectedObject->playCommandSound();
    g_game->getViewedPlayer()->wheelGroup(g_game->getViewedPlayer()->m_selectedObject->m_unitGroupId, angle);
}

// 0x6bf680
// The command 1: with any of the viewed player's objects selected, the text 0xbe1
// shown and the game in mode 5, in which the main view's next left
// click orders the selection to the object or the place under it
// (RGE_Main_View's slot 65).
void GameScreen::pickOrderTarget()
{
    if (!g_gameScreen->canTakeOrders())
        return;
    RGE_Static_Object **objects;
    short count;
    if (g_game->getViewedPlayer()->findSelectedObjects(&objects, &count, -1, -1, -1, -1, 0, 0, 0)) {
        m_messagePanels[0]->show_message(1, get_text(0xbe1), 0xf3, 0, NULL, -1, NULL, -1);
        g_game->set_game_mode(5, 0);
    }
}

// 0x6bf720
// The colours of a chat line: a line that starts with a player colour's tag
// ("<BLUE>", anywhere in it) takes that colour's palette index and loses the
// tag's length from its start; one that starts "@#" or "@$" and the number
// of a comm player takes that player's colour (none for one without a place
// in the world) and loses those three characters. Otherwise 0xff on 0.
void GameScreen::chatLineColors(char **text, unsigned char *color, unsigned char *background)
{
    *color = 0xff;
    *background = 0;
    if (text == NULL)
        return;
    if (**text == '<') {
        for (unsigned int i = 0; i < 8; i++) {
            const ColorPlayerSet &set = g_uiPlayerColors[i];
            if (strstr(*text, set.m_tag.cString()) != NULL) {
                *color = set.m_paletteIndex;
                if ((int)set.m_tag.Length() > 0)
                    *text += set.m_tag.Length();
                return;
            }
        }
    } else if (**text == '@') {
        if ((*text)[1] == '#' || (*text)[1] == '$') {
            WorldPlayerIndexIncludingGaia player =
                g_game->getWorldPlayerIndex(CommPlayerIndexIncludingGaia((*text)[2] - '0'));
            if (player.m_value != 0 && !(player == g_nullWorldPlayerIndex) && player.m_value < 9)
                *color = g_uiPlayerColors[g_game->world->m_players[player.m_value]->m_displayColor->m_id]
                             .m_paletteIndex;
            *text += 3;
        }
    }
}

// 0x6bf840
// Each of the first 15 buttons a command was not given to (+0x720) is
// hidden and tells nothing, the others shown.
void GameScreen::hideUnusedButtons()
{
    for (int i = 0; i < 15; i++) {
        if (m_buttons[i]->m_hasCommand == 0) {
            m_buttons[i]->set_visible(0);
            m_buttons[i]->set_notify_info(0, 0, -1);
            m_buttons[i]->set_help_info(PanelHelp("", -1));
        } else {
            m_buttons[i]->set_visible(1);
        }
    }
}

// 0x6bf910
// A scenario's instructions (a trigger's effect) in one of the three
// instruction panels (`panel` 0 to 2, another does nothing): the text put
// into the chat's next line first (not told to the listeners); none clears
// the panel. A text that starts with a player colour's tag (anywhere in
// it) takes that colour and loses the tag, as chatLineColors does; shown in
// the font 11, for `seconds` (kind 3) or until replaced (kind 0, <= 0), with
// the sound of the scenario's file `soundName`.
// The colour's entry named once (a reference), so that the loop
// walks the table by its byte offset as the executable does: 0.964.
void GameScreen::showInstructions(const char *text, const char *soundName, int seconds, unsigned int panel)
{
    if (panel > 2)
        return;
    g_chat->addMessage(NULL, text, g_nullCommPlayerIndexIncludingGaia, 2, 0, 0);
    if (text == NULL || *text == '\0') {
        m_instructionsPanels[panel]->clear();
        return;
    }
    unsigned char color = 0xff;
    if (*text == '<') {
        for (unsigned int i = 0; i < 8; i++) {
            const ColorPlayerSet &set = g_uiPlayerColors[i];
            if (strstr(text, set.m_tag.cString()) != NULL) {
                color = set.m_paletteIndex;
                if ((int)set.m_tag.Length() > 0)
                    text += set.m_tag.Length();
                break;
            }
        }
    }
    if (seconds > 0)
        m_instructionsPanels[panel]->show_message(3, text, color, 0, g_fontManager->GetFont(11), seconds * 1000,
                                                   soundName, 2);
    else
        m_instructionsPanels[panel]->show_message(0, text, color, 0, g_fontManager->GetFont(11), -1, soundName, 2);
}

// 0x6bfa30
// The pause text while a game is saved (the autosave and the like): hidden
// when it is done (`saving` 0); else, in a game of kind 1, the text 0x233a
// (0x232f without `done`), followed by the name in brackets when there is
// one; in another kind the text 0x233a (0x2330 without `done`). Shown, and
// the game's window repainted.
void GameScreen::showSaveProgress(int saving, const char *name, int done)
{
    if (saving == 0) {
        m_pauseText->set_visible(0);
        return;
    }
    int kind = g_game->getGameOptions().pointer->mMultiPlayerKind;
    int id = 0x233a;
    if (kind == 1) {
        char text[512];
        if (done == 0)
            id = 0x232f;
        if (name != NULL)
            formatText(text, "%s (%s)", get_text(id), name);
        else
            formatText(text, "%s", get_text(id));
        static_cast<TextPanel *>(m_pauseText)->set_text(text, std::vector<TextFontChange>());
    } else {
        if (done == 0)
            id = 0x2330;
        static_cast<TextPanel *>(m_pauseText)->set_text(id);
    }
    m_pauseText->set_visible(1);
    g_baseGame->repaint();
}

// 0x6bfc40
// The commands of the buttons, by number. Some swap their button for its
// opposite (0x15 and 0xa2, the option 11; 0xa6 and 0xa9, the option 2).
// While a game is watched only the view's, the map's and the menus'
// commands are taken; 0xa8 (the objectives) is then shown without holding
// the game.
// Same 0.973 with localizedText forced inline (as the
// executable expands it): the calls, arguments and tests are the
// executable's; the cases' tails are shared differently.
void GameScreen::doCommand(int command, int value, int alternate)
{
    if (g_game->world->isWatching()) {
        switch (command) {
        case 6:
            clearSelection();
            break;
        case 8:
            FUN_006bd7c0();
            break;
        case 9:
            ungroupSelection();
            break;
        case 0xb:
            clearMessage();
            cancelCommand();
            break;
        case 0xc:
            toggleBuildingsPage();
            break;
        case 0xd:
            showChatDialog();
            break;
        case 0xe:
            showDiplomacyDialog();
            break;
        case 0xf:
            showInGameMenu();
            break;
        case 0x15:
            g_registryOptions->setNumberOption(11, 1);
            m_buttons[18]->set_notify_info(0, 0xa2, 0);
            m_buttons[18]->setTextId(0x9cae);
            m_buttons[18]->set_help_info(PanelHelp(localizedText(0xa096), -1));
            setButtonTextAndHotKey(m_buttons[18], 0, 0xa2, 0, g_game->getStringText(0x9cae), 0);
            resetHelp();
            break;
        case 0x18:
            setScoreDisplay(!m_world->m_scoreDisplayOn, m_scoreMode);
            break;
        case 0x20:
            setStatisticsKind(0);
            break;
        case 0x28:
            setScoreDisplay(m_world->m_scoreDisplayOn, 0);
            break;
        case 0x29:
            setScoreDisplay(m_world->m_scoreDisplayOn, 2);
            break;
        case 0x2a:
            setScoreDisplay(m_world->m_scoreDisplayOn, 3);
            break;
        case 0x95:
            showTechTree();
            break;
        case 0xa1:
            nextIdleVillager();
            break;
        case 0xa2:
            g_registryOptions->setNumberOption(11, 0);
            m_buttons[18]->set_notify_info(0, 0x15, 0);
            m_buttons[18]->setTextId(0x9cad);
            m_buttons[18]->set_help_info(PanelHelp(localizedText(0xa095), -1));
            setButtonTextAndHotKey(m_buttons[18], 0, 0x15, 0, g_game->getStringText(0x9cad), 0);
            resetHelp();
            break;
        case 0xa6:
            g_registryOptions->setNumberOption(2, 1);
            m_buttons[28]->set_notify_info(0, 0xa9, 0);
            m_buttons[28]->setTextId(0x1021);
            m_buttons[28]->set_help_info(PanelHelp(localizedText(0x1341), -1));
            showAdvancedButtons();
            showSelectionButtons();
            setButtonTextAndHotKey(m_buttons[28], 0, 0xa9, 0, g_game->getStringText(0x1021), 0);
            resetHelp();
            break;
        case 0xa8:
            if (m_objectivesChangedText->m_visible)
                m_objectivesChangedText->set_visible(0);
            new TRIBE_Objectives_Dialog(this);
            break;
        case 0xa9:
            g_registryOptions->setNumberOption(2, 0);
            m_buttons[28]->set_notify_info(0, 0xa6, 0);
            m_buttons[28]->setTextId(0x1020);
            m_buttons[28]->set_help_info(PanelHelp(localizedText(0x1340), -1));
            showAdvancedButtons();
            showSelectionButtons();
            setButtonTextAndHotKey(m_buttons[28], 0, 0xa6, 0, g_game->getStringText(0x1020), 0);
            resetHelp();
            break;
        }
        return;
    }
    switch (command) {
    case 1:
        pickOrderTarget();
        break;
    case 2:
        askMoveTarget();
        break;
    case 3:
        FUN_006ba8e0();
        break;
    case 5:
        stopSelection();
        break;
    case 6:
        clearSelection();
        break;
    case 7:
        askPlaceTarget();
        break;
    case 8:
        FUN_006bd7c0();
        break;
    case 9:
        ungroupSelection();
        break;
    case 0xa:
        showFormationButtons();
        break;
    case 0xb:
        clearMessage();
        cancelCommand();
        break;
    case 0xc:
        toggleBuildingsPage();
        break;
    case 0xd:
        showChatDialog();
        break;
    case 0xe:
        showDiplomacyDialog();
        break;
    case 0xf:
        showInGameMenu();
        break;
    case 0x11:
        researchTech((unsigned short)value);
        break;
    case 0x12:
        trainUnit(value, alternate == 0 ? 1 : -1);
        break;
    case 0x13:
        placeBuilding(value);
        break;
    case 0x14:
        deleteSelected();
        break;
    case 0x15:
        g_registryOptions->setNumberOption(11, 1);
        m_buttons[18]->set_notify_info(0, 0xa2, 0);
        m_buttons[18]->setTextId(0x9cae);
        m_buttons[18]->set_help_info(PanelHelp(localizedText(0xa096), -1));
        setButtonTextAndHotKey(m_buttons[18], 0, 0xa2, 0, g_game->getStringText(0x9cae), 0);
        resetHelp();
        break;
    case 0x16:
        setStance(2);
        break;
    case 0x17:
        askAttackGroundTarget();
        break;
    case 0x18:
        setScoreDisplay(!m_world->m_scoreDisplayOn, m_scoreMode);
        break;
    case 0x19:
        setSelectionTradeAttribute(0);
        break;
    case 0x1a:
        setSelectionTradeAttribute(1);
        break;
    case 0x1b:
        setSelectionTradeAttribute(2);
        break;
    case 0x1c:
        askHealTarget();
        break;
    case 0x1d:
        askConvertTarget();
        break;
    case 0x1e:
        askAttackTarget();
        break;
    case 0x1f:
        askRepairTarget();
        break;
    case 0x21:
        setStance(0);
        break;
    case 0x22:
        setStance(1);
        break;
    case 0x23:
        setStance(3);
        break;
    case 0x24:
        askGuardTarget();
        break;
    case 0x25:
        askFollowTarget();
        break;
    case 0x26:
        askWaypoints();
        break;
    case 0x27:
        askScoutPlace();
        break;
    case 0x28:
        setScoreDisplay(m_world->m_scoreDisplayOn, 0);
        break;
    case 0x29:
        setScoreDisplay(m_world->m_scoreDisplayOn, 2);
        break;
    case 0x2a:
        setScoreDisplay(m_world->m_scoreDisplayOn, 3);
        break;
    case 0x2f:
        sendSelectionToOtherPoint();
        break;
    case 0x30:
        sendSelectionToRetreatPoint();
        break;
    case 0x31:
        showDeleteButtons();
        break;
    case 0x32:
        askSignalPlace();
        break;
    case 0x33:
        askGatherPoint();
        break;
    case 0x34:
        FUN_006beaa0();
        break;
    case 0x3b:
        disbandFormation(1);
        break;
    case 0x4d:
    case 0x4e:
        ungarrisonBuildings(command, value);
        break;
    case 0x4f:
        askMode6eTarget();
        break;
    case 0x50:
        aboutFaceFormation();
        break;
    case 0x51:
        rotateFormation(-45);
        break;
    case 0x52:
        rotateFormation(45);
        break;
    case 0x53:
        setFormation(0);
        break;
    case 0x54:
        setFormation(4);
        break;
    case 0x55:
        setFormation(2);
        break;
    case 0x56:
        setFormation(7);
        break;
    case 0x57:
        setFormation(8);
        break;
    case 0x58:
        disbandFormation(0);
        break;
    case 0x5a:
        askWaypointsAlt();
        break;
    case 0x6e:
        packSelection();
        break;
    case 0x6f:
        unpackSelection();
        break;
    case 0x71:
        trainUnit(value, alternate != 0 ? -5 : 5);
        break;
    case 0x73:
        showMilitaryBuildings();
        break;
    case 0x74:
        showEconomicBuildings();
        break;
    case 0x79:
        showBuildingButtons();
        break;
    case 0x7b:
        if (g_gameScreen->canTakeOrders()) {
            m_messagePanels[0]->show_message(1, get_text(0xc14), 0xf3, 0, NULL, -1, NULL, -1);
            g_game->set_game_mode(0x71, 0);
        }
        break;
    case 0x7d:
        moveViewToOtherPoint();
        break;
    case 0x7e:
        moveViewToRetreatPoint();
        break;
    case 0x7f:
    case 0x80:
    case 0x81:
    case 0x82:
    case 0x83:
    case 0x84:
    case 0x85:
    case 0x86:
        marketTrade(command, 1);
        break;
    case 0x89:
        cancelCommand();
        showSelectionButtons();
        break;
    case 0x95:
        showTechTree();
        break;
    case 0x96:
        setSelectionTradeAttribute(-1);
        break;
    case 0x97:
        static_cast<TRIBE_Command *>(m_world->m_commands)
            ->sendUnitOrder(&g_game->getViewedPlayer()->m_selectedObject, 1, 4, (char)value, NULL, 0.0f, 0.0f, -1);
        break;
    case 0x98: {
        if (g_gatherPointFlag != NULL)
            m_world->m_particleSystem->setParticleShown(g_gatherPointFlag, 0);
        RGE_Static_Object **buildings;
        short count;
        if (g_game->getViewedPlayer()->findSelectedObjects(&buildings, &count, 3, -1, -1, -1, 0, 0, 0)) {
            static_cast<TRIBE_Command *>(m_world->m_commands)->sendSetGatherPoint(buildings, count, -1, -1.0f, -1.0f);
            g_game->set_game_mode(0, 0);
        }
        break;
    }
    case 0x9b:
        m_buttons[21]->setText(get_text(0x9ca7));
        m_buttons[21]->set_state(1);
        resetHelp();
        static_cast<TRIBE_Command *>(m_world->m_commands)
            ->sendProdQueueOn(WorldPlayerIndexIncludingGaia(g_game->getViewedPlayer()->m_index), 0);
        break;
    case 0x9c:
        m_buttons[21]->setText(get_text(0x9ca6));
        m_buttons[21]->set_state(0);
        resetHelp();
        static_cast<TRIBE_Command *>(m_world->m_commands)
            ->sendProdQueueOn(WorldPlayerIndexIncludingGaia(g_game->getViewedPlayer()->m_index), 1);
        break;
    case 0x9d:
    case 0x9e:
        if (g_gameScreen->canTakeOrders() && m_selectedObject != NULL) {
            m_selectedObject->m_master->playCommandSound(NULL);
            static_cast<TRIBE_Command *>(m_world->m_commands)->sendToggleGate(m_selectedObject->m_id);
        }
        break;
    case 0x9f:
        dropRelic();
        break;
    case 0xa0:
        FUN_006bc990();
        break;
    case 0xa1:
        nextIdleVillager();
        break;
    case 0xa2:
        g_registryOptions->setNumberOption(11, 0);
        m_buttons[18]->set_notify_info(0, 0x15, 0);
        m_buttons[18]->setTextId(0x9cad);
        m_buttons[18]->set_help_info(PanelHelp(localizedText(0xa095), -1));
        setButtonTextAndHotKey(m_buttons[18], 0, 0x15, 0, g_game->getStringText(0x9cad), 0);
        resetHelp();
        break;
    case 0xa3:
        if (g_gameScreen->canTakeOrders() && m_selectedObject != NULL)
            g_game->getViewedPlayer()->toggleSelectionTownBell();
        break;
    case 0xa4:
        if (g_gameScreen->canTakeOrders() && m_selectedObject != NULL)
            static_cast<TRIBE_Command *>(m_world->m_commands)
                ->sendBuySpies(WorldPlayerIndexIncludingGaia(g_game->getViewedPlayer()->m_index));
        break;
    case 0xa6:
        g_registryOptions->setNumberOption(2, 1);
        m_buttons[28]->set_notify_info(0, 0xa9, 0);
        m_buttons[28]->setTextId(0x1021);
        m_buttons[28]->set_help_info(PanelHelp(localizedText(0x1341), -1));
        showAdvancedButtons();
        showSelectionButtons();
        setButtonTextAndHotKey(m_buttons[28], 0, 0xa9, 0, g_game->getStringText(0x1021), 0);
        resetHelp();
        break;
    case 0xa7:
        deleteSelected();
        cancelCommand();
        break;
    case 0xa8: {
        // The game is held while the objectives are made.
        PauseRequest request(1, 0);
        if (m_objectivesChangedText->m_visible)
            m_objectivesChangedText->set_visible(0);
        new TRIBE_Objectives_Dialog(this);
        break;
    }
    case 0xa9:
        g_registryOptions->setNumberOption(2, 0);
        m_buttons[28]->set_notify_info(0, 0xa6, 0);
        m_buttons[28]->setTextId(0x1020);
        m_buttons[28]->set_help_info(PanelHelp(localizedText(0x1340), -1));
        showAdvancedButtons();
        showSelectionButtons();
        setButtonTextAndHotKey(m_buttons[28], 0, 0xa6, 0, g_game->getStringText(0x1020), 0);
        resetHelp();
        break;
    case 0xaa:
        m_commandButtonsKind = m_commandButtonsKind == 1 ? 10 : 1;
        showBuildingButtons();
        break;
    case 0xab:
        if (g_gameScreen->canTakeOrders() && m_selectedObject != NULL)
            g_game->getViewedPlayer()->sendSelectionBackToWork();
        break;
    case 0xac:
        if (g_gameScreen->canTakeOrders())
            g_game->getViewedPlayer()->unloadSelection(-1.0f, -1.0f);
        break;
    case 0xad:
        if (alternate == 0)
            queueFarms(1);
        else
            static_cast<TRIBE_Command *>(m_world->m_commands)
                ->sendUnqueueFarms(WorldPlayerIndexIncludingGaia(g_game->getViewedPlayer()->m_index), 1);
        break;
    case 0xae:
        if (alternate == 0)
            queueFarms(5);
        else
            static_cast<TRIBE_Command *>(m_world->m_commands)
                ->sendUnqueueFarms(WorldPlayerIndexIncludingGaia(g_game->getViewedPlayer()->m_index), 5);
        break;
    case 0xaf:
    case 0xb0:
    case 0xb1:
    case 0xb2:
    case 0xb3:
    case 0xb4:
    case 0xb5:
    case 0xb6:
        marketTrade(command, 5);
        break;
    case 0xb7:
        askSiegeTowerUnloadPlace();
        break;
    }
}

// 0x6c0de0
// The interface's frame (m_interfaceShape, the civilization's game_b%d.slp): frame
// 0 repeated along the top, 6 at the corner, the bottom bar of frames 1
// (left), 2 and every fourth 3 (the middle), 4 (right), 5 in the middle of
// it, 7 behind the age's text, and the logo's frame 1 when there is one.
void GameScreen::draw()
{
    if (m_renderArea->Lock("scr_game::draw3") == NULL)
        return;
    int width = 0;
    int height = 0;
    if (m_interfaceShape.pointer->shape_bounds(0, &width, &height)) {
        for (int x = 0; x < m_rect.width; x += width)
            m_interfaceShape.pointer->shape_draw(m_renderArea, x, 0, 0, NULL, &g_shapeDrawOptions);
    }
    m_interfaceShape.pointer->shape_draw(m_renderArea, 0, 0, 6, NULL, &g_shapeDrawOptions);
    int leftWidth = 0;
    int rightWidth = 0;
    m_interfaceShape.pointer->get_extent(1, &leftWidth, &height);
    m_interfaceShape.pointer->get_extent(4, &rightWidth, &height);
    int y = m_rect.height - height;
    int middleWidth = 0;
    int fourthWidth = 0;
    m_interfaceShape.pointer->shape_bounds(2, &middleWidth, &height);
    m_interfaceShape.pointer->shape_bounds(3, &fourthWidth, &height);
    int right = m_rect.width - rightWidth;
    int x = leftWidth - middleWidth;
    int piece = 0;
    m_interfaceShape.pointer->shape_draw(m_renderArea, 0, y, 1, NULL, &g_shapeDrawOptions);
    if (middleWidth > 0 || fourthWidth > 0) {
        while (x < right + middleWidth) {
            if (piece % 4 == 3) {
                m_interfaceShape.pointer->shape_draw(m_renderArea, x, y, 3, NULL, &g_shapeDrawOptions);
                x += fourthWidth;
            } else {
                m_interfaceShape.pointer->shape_draw(m_renderArea, x, y, 2, NULL, &g_shapeDrawOptions);
                x += middleWidth;
            }
            piece++;
        }
    }
    m_interfaceShape.pointer->shape_draw(m_renderArea, m_rect.width - rightWidth, y, 4, NULL, &g_shapeDrawOptions);
    int centerWidth = 0;
    int centerHeight = 0;
    m_interfaceShape.pointer->shape_bounds(5, &centerWidth, &centerHeight);
    m_interfaceShape.pointer->shape_draw(m_renderArea, (right - leftWidth) / 2 - centerWidth / 2 + leftWidth,
                                  m_rect.height - height / 2 - centerHeight / 2, 5, NULL, &g_shapeDrawOptions);
    m_interfaceShape.pointer->shape_bounds(7, &width, &height);
    m_interfaceShape.pointer->shape_draw(m_renderArea, m_agePanel->m_rect.x - (width - m_agePanel->m_rect.width) / 2 - 2, 1,
                                  7, NULL, &g_shapeDrawOptions);
    if (m_logoShape.pointer != NULL)
        m_logoShape.pointer->shape_draw(m_renderArea, right - 0x78, m_rect.height - 0x23, 1, NULL,
                                        &g_shapeDrawOptions);
    m_renderArea->Unlock("scr_game::draw3");
}

// 0x6c10c0
// The next idle military unit, as 0x6c1290 the next idle villager: the
// viewed player's objects after the one of `after`, round to the start
// (where the second list, 0x6c5db0(1), is emptied), the first ready one
// (+0x4c 2) of a military class whose slot 90 says it is idle: itself when
// it is not carried, else its carrier when that was not found yet (which
// is then kept in the list); its number kept (+0x12b8). NULL for none (the
// list emptied).
RGE_Static_Object *GameScreen::findIdleMilitary(int after)
{
    if (!canTakeOrders())
        return NULL;
    WorldPlayer *player = g_game->getViewedPlayer();
    RGE_Static_Object *previous = m_world->getObject(after);
    RGE_Static_Object **objects = player->m_objects->m_list;
    int count = player->m_objects->m_count;
    int index = 0;
    if (previous != NULL) {
        for (int i = 0; i < count; i++) {
            if (objects[i] != NULL && objects[i]->m_id == after) {
                index = i;
                break;
            }
        }
    }
    for (int tried = 0; tried < count; tried++) {
        index++;
        if (index == count) {
            index = 0;
            clearFoundCarriers(1);
        }
        RGE_Static_Object *object = objects[index];
        if (object->m_state == 2 && isMilitaryClass(object->m_master->m_objectClass) && object->isIdle()) {
            if (object->m_carrier == NULL) {
                m_lastIdleMilitaryId = object->m_id;
                return object;
            }
            int carrier = object->m_carrier->m_id;
            if (!isCarrierFound(carrier, 1)) {
                addFoundCarrier(carrier, 1);
                m_lastIdleMilitaryId = object->m_id;
                return object->m_carrier;
            }
        }
    }
    clearFoundCarriers(1);
    return NULL;
}

// 0x6c1290
// The next idle villager (the command 0xa1): the viewed player's objects
// after the one of `after` (from the first when it is not there), round
// to the start (where the list of those found, 0x6c5db0(0), is emptied),
// the first of the classes 4, 0x15, 0x13 or 2 whose slot 90 says it is
// idle: itself when it is not carried, else its carrier when that was not
// found yet (which is then kept in the list); its number kept (+0x12b4).
// NULL for none (the list emptied).
RGE_Static_Object *GameScreen::findIdleVillager(int after)
{
    if (!canTakeOrders())
        return NULL;
    WorldPlayer *player = g_game->getViewedPlayer();
    RGE_Static_Object *previous = m_world->getObject(after);
    RGE_Static_Object **objects = player->m_objects->m_list;
    int count = player->m_objects->m_count;
    int index = 0;
    if (previous != NULL) {
        for (int i = 0; i < count; i++) {
            if (objects[i] != NULL && objects[i]->m_id == after) {
                index = i;
                break;
            }
        }
    }
    for (int tried = 0; tried < count; tried++) {
        index++;
        if (index == count) {
            index = 0;
            clearFoundCarriers(0);
        }
        RGE_Static_Object *object = objects[index];
        short objectClass = object->m_master->m_objectClass;
        if ((objectClass == 4 || objectClass == 0x15 || objectClass == 0x13 || objectClass == 2) && object->isIdle()) {
            if (object->m_carrier == NULL) {
                m_lastIdleVillagerId = object->m_id;
                return object;
            }
            int carrier = object->m_carrier->m_id;
            if (!isCarrierFound(carrier, 0)) {
                addFoundCarrier(carrier, 0);
                m_lastIdleVillagerId = object->m_id;
                return object->m_carrier;
            }
        }
    }
    clearFoundCarriers(0);
    return NULL;
}

// 0x6c13d0
// The game's mode changed: the selection's state reset, the messages
// cleared for mode 0, the tool box told; with the commands' buttons made,
// the editors' modes (7, 0x15, 0x6f) take the scenario editor's buttons,
// the others the selection's.
void GameScreen::onGameModeChanged(int oldMode, int newMode)
{
    resetHelp();
    if (newMode == 0)
        clearMessage();
    if (m_toolBox != NULL)
        m_toolBox->setMode(oldMode, newMode);
    m_needsRedraw = 1;
    if (m_buttons[0] != NULL) {
        if ((oldMode == 7 || oldMode == 0x15) && (m_commandButtonsKind == 3 || m_commandButtonsKind == 4))
            m_commandButtonsKind = 1;
        if (newMode != 7 && newMode != 0x15 && newMode != 0x6f) {
            FUN_006c60e0();
            return;
        }
        showPlacementButtons();
    }
}

// 0x6c1470
TShape *GameScreen::getBuildingShape()
{
    return m_buildingShapes[g_game->getViewedPlayer()->m_culture].pointer;
}

// 0x6c1490
TShape *GameScreen::getCommandShape()
{
    return m_commandShape.pointer;
}

// 0x6c14a0
TShape *GameScreen::getTechShape()
{
    return m_techShape.pointer;
}

// 0x6c14b0
TShape *GameScreen::getUnitShape()
{
    return m_unitShape.pointer;
}

// 0x6c14c0
// Without the game's hotkeys the command is its own key.
// A switch on the id, and the command taken as the key in its own
// else branch after the switch (exact).
unsigned int GameScreen::getCommandHotKey(int command, int id, char *text)
{
    unsigned int key;
    if (g_game->m_hotKeyHandler != NULL) {
        switch (id) {
        case 0x12:
            key = g_game->m_hotKeyHandler->getUnitCommandKey(command);
            break;
        case 0x13:
            key = g_game->m_hotKeyHandler->getBuildingCommandKey(command);
            break;
        default:
            key = g_game->m_hotKeyHandler->getButtonCommandKey(id);
            break;
        }
    } else {
        key = command;
    }
    unsigned int control = key & 0x40000000;
    unsigned int withoutControl = control != 0 ? key & ~0x40000000 : key;
    unsigned int alt = withoutControl & 0x20000000;
    unsigned int withoutAlt = alt != 0 ? withoutControl & ~0x20000000 : withoutControl;
    unsigned int shift = withoutAlt & 0x10000000;
    strcpy(text, getKeyName(shift != 0 ? withoutAlt & ~0x10000000 : withoutAlt, control != 0, alt != 0,
                              shift != 0)
                     .c_str());
    return key;
}

// 0x6c15e0
// A new line of the chat (by its number) shown in the chat's panels, the
// newest in the last: each panel takes the text and the shown time of the
// one after it (a panel after one that shows nothing left as it is), the
// last the new line, and the count of lines shown (+0x11d4) grows up to the
// number of panels less one. The first time (+0x128c 0: dead, set to 1 by
// the constructor) every panel is emptied and takes its line, counted back.
// The first two reads go through
// TChat::GetShownLine (0x8040b0, the calls at 0x6c16c7 and 0x6c17a5), which
// hides lines of kind 2; only the new line is read with GetLine (0x804090).
void GameScreen::showChatLine(int line)
{
    unsigned char color = 0;
    unsigned char background = 0;
    char buffer[0x200];
    g_chat->GetLineCount();
    m_lastChatLine = line;
    m_hasNewChatLine = 1;
    if (unk_0x128c == 0) {
        for (int i = 0; i < m_chatPanelCount; i++) {
            formatText(buffer, "");
            m_chatPanels[m_chatPanelCount - i - 1]->show_message(3, buffer, 0xff, 0, NULL, -1, NULL, -1);
            m_chatPanels[m_chatPanelCount - i - 1]->m_shownTime = 0;
        }
        for (int i = 0; i < m_chatPanelCount; i++, line--) {
            char *lineText = g_chat->GetShownLine(line);
            if (lineText != NULL) {
                char *text = buffer;
                CopyText(text, 0x200, lineText);
                chatLineColors(&text, &color, &background);
                m_chatPanels[m_chatPanelCount - i - 1]->show_message(3, text, color, background, NULL, -1, NULL, -1);
            }
        }
        unk_0x128c = 1;
        return;
    }
    for (int i = 0; i < m_chatPanelCount - 1; i++) {
        int shownTime = m_chatPanels[i + 1]->m_shownTime;
        if (shownTime != 0) {
            char *lineText = g_chat->GetShownLine(line - m_chatPanelCount + 1 + i);
            if (lineText != NULL) {
                char *text = buffer;
                CopyText(text, 0x200, lineText);
                chatLineColors(&text, &color, &background);
                m_chatPanels[i]->show_message(3, text, color, background, NULL, -1, NULL, -1);
                m_chatPanels[i]->m_shownTime = shownTime;
            }
        }
    }
    char *lineText = g_chat->GetLine(line);
    if (lineText != NULL) {
        char *text = buffer;
        CopyText(text, 0x200, lineText);
        chatLineColors(&text, &color, &background);
        m_chatPanels[m_chatPanelCount - 1]->show_message(3, text, color, background, NULL, -1, NULL, -1);
    }
    m_shownChatLineCount++;
    if (m_shownChatLineCount >= m_chatPanelCount)
        m_shownChatLineCount = m_chatPanelCount - 1;
}

// 0x6c18f0
// The wheel: when one of the main view's four scroll keys (the hotkeys'
// group 2: up, down, left, right) is the wheel turned that way (0xff
// forward, 0xfe back) with the keys held as the last one's, the view
// scrolls that way; otherwise a turn is the key 0xff or 0xfe, pressed and
// let go.
int GameScreen::handleMouseWheel(const MouseWheel &wheel)
{
    bool ctrl;
    bool alt;
    bool shift;
    unsigned int up = g_game->m_hotKeyHandler->getKey(2, 2, &ctrl, &alt, &shift);
    unsigned int down = g_game->m_hotKeyHandler->getKey(2, 3, &ctrl, &alt, &shift);
    unsigned int left = g_game->m_hotKeyHandler->getKey(2, 0, &ctrl, &alt, &shift);
    unsigned int right = g_game->m_hotKeyHandler->getKey(2, 1, &ctrl, &alt, &shift);
    bool control = wheel.state.control;
    short notches = wheel.notches;
    bool shifted = wheel.state.shift;
    bool held = control == (ctrl != 0) && shifted == (shift != 0);
    if ((unsigned char)up != 0xff ? (unsigned char)up == 0xfe && held && notches < 0 : held && notches > 0) {
        m_mainView->scrollOneStep(2);
        return 1;
    }
    if ((unsigned char)down != 0xff ? (unsigned char)down == 0xfe && held && notches < 0 : held && notches > 0) {
        m_mainView->scrollOneStep(3);
        return 1;
    }
    if ((unsigned char)left != 0xff ? (unsigned char)left == 0xfe && held && notches < 0 : held && notches > 0) {
        m_mainView->scrollOneStep(0);
        return 1;
    }
    if ((unsigned char)right == 0xff ? held && notches > 0 : (unsigned char)right == 0xfe && held && notches < 0) {
        m_mainView->scrollOneStep(1);
        return 1;
    }
    if (notches > 0) {
        key_down_action(0xff, 0, 0, control, shifted);
        Panel::wnd_proc(m_renderArea->m_window, WM_KEYDOWN, 0xff, 0);
        Panel::wnd_proc(m_renderArea->m_window, WM_KEYUP, 0xff, 0);
        return 1;
    }
    if (notches < 0) {
        key_down_action(0xfe, 0, 0, control, shifted);
        Panel::wnd_proc(m_renderArea->m_window, WM_KEYDOWN, 0xfe, 0);
        Panel::wnd_proc(m_renderArea->m_window, WM_KEYUP, 0xfe, 0);
        return 1;
    }
    return 0;
}

// 0x6c1b40
// None of its own: the panel's (none taken). Score 0: the panel's slot is
// defined in its class (panel.h), so it is inlined here (xor, ret) where
// the executable jumps to it (0x4773c0); the same result.
int GameScreen::handle_user_command(WPARAM wParam, LPARAM lParam)
{
    return Panel::handle_user_command(wParam, lParam);
}

// 0x6c1b50
// The diplomacy button's flash (while +0x1270 is set): once a second its
// face swaps between 0 and 1.
void GameScreen::flashDiplomacyButton()
{
    TimeSystem::TimeMs now = TimeSystem::GetMilliseconds();
    if (now - m_diplomacyFlashTime < 1000)
        return;
    m_diplomacyFlashTime = now;
    if (m_buttons[16]->m_face == 0)
        m_buttons[16]->setFace(1);
    else
        m_buttons[16]->setFace(0);
}

// 0x6c1b90
// The objectives' button (the 28th) and text: while the world's tables say
// the objectives changed (TriggerSystem's +0x4), once a second the button's
// picture swaps between its frames 8 and 10 and the text "objectives
// changed" (string 3117) shows, in white or in 0xada838 with it; otherwise
// the button's frame 8 back and the text hidden.
// The frame tested as a short and the frame 8 branch first, the
// text panel read again for each call (same 1.000, order 0.933).
void GameScreen::flashObjectivesButton()
{
    if (static_cast<World *>(g_game->world.get())->m_triggerSystem->m_objectivesChanged) {
        TimeSystem::TimeMs now = TimeSystem::GetMilliseconds();
        if (now - m_objectivesFlashTime < 1000)
            return;
        m_objectivesFlashTime = now;
        if ((short)m_buttons[27]->m_states[0].frame != 8) {
            m_buttons[27]->set_picture(m_gameButtonShape2x.pointer, 8, 1);
            static_cast<TextPanel *>(m_objectivesChangedText)->set_text(3117);
            static_cast<TextPanel *>(m_objectivesChangedText)->set_colors(DAT_00ada838, ui::Color(0, false));
        } else {
            m_buttons[27]->set_picture(m_gameButtonShape2x.pointer, 10, 1);
            static_cast<TextPanel *>(m_objectivesChangedText)->set_text(3117);
            static_cast<TextPanel *>(m_objectivesChangedText)
                ->set_colors(ui::Color(0xffffff, false), ui::Color(0, false));
        }
        m_objectivesChangedText->set_visible(1);
        return;
    }
    if (m_buttons[27]->m_states[0].frame != 8)
        m_buttons[27]->set_picture(0, m_gameButtonShape2x, 8);
    if (m_objectivesChangedText->m_visible)
        m_objectivesChangedText->set_visible(0);
}

// 0x6c1cf0
// Two ternaries in the executable's sense,
// the pass count's `!(spent < tick)` keeping a NaN's result: 0.918.
// Not in the program mode 3. The turns of a frame: two when a multiplayer
// game's computer is behind (timers 2 and 3 against the paints, while 0xaae120
// is set and the local player's +0x1b0 entry of the comm handler's
// +0x9ec is 0x43 to 0x7d), else one; while a recorded game is replayed the
// file's times (at most 500 a turn) are added up against the tick (the
// game's speed by the replay's speed, 16 for FASTREPLAY's fastest, times
// the time since the world's last turn, at most 500), and one more pass is
// made while they fall short. The world's turn (slot 10) returns 1 when the
// game is over and 4 when it ends otherwise (+0x1260); either ends the
// game's turns (+0x125c), the main view's own, the game mode and the
// selection. Each pass the frame's time is kept (+0xd4c, timer 1), the
// countdowns and the view lock done when asked, the selected object's
// panel told of a new selection; and at a game's end (or a lost player's,
// or while +0x11e8 is 1): in the program mode 2, five seconds after the
// end, the fog lifted (unless the game holds) and the quit message shown;
// in another, the messages cleared, the program mode 2, the screens above
// let go, the end's message and sound (won.wav or lost.wav), the game's
// end told (0x639de0). Then, while the screen is the top one: the age
// panel and the scores when turns were made, and the times of the clocks
// (+0x11dc and +0xd54) kept when the main view or one of two dialogs has
// the focus.
// TODO(decomp): 0xaf3d9c and 0xaae120 are never written: the first always
// 0 (the program mode 3 and no turn when it is set), the second always 1.
// 0.915: the calls, tests and stores in order; the frame's slots, the
// executable's g_game kept in a register across two timer calls, the order
// of a call and a load in the focus test and two tests' branch layout
// differ (two attempts each). The pause text's id by a call per
// branch (0.916). The end test's view player is a call
// of getViewPlayer's copy kept out of line (0x6866b0) in the executable,
// expanded here; a constant member pointer to it is expanded too.
// `pass`, `spent` and `going` declared at the top of
// their block (0.928).
void GameScreen::runTurns()
{
    int turns = 0;
    int mode = g_game->prog_mode.pointer->m_mode;
    if (mode != 3) {
        int pass = 0;
        float spent = 0.0f;
        int going = 1;
        int passes;
        if (g_game->getGameOptions().pointer->mMultiPlayerKind == 1) {
            unsigned int busy = g_game->getTimingLast(3) + g_game->getTimingLast(2);
            unsigned int paint;
            if (g_game->getLastSecondUpdateCount() == 0) {
                paint = 1;
            } else {
                paint = g_game->getTimingLastSecond(1) / g_game->getLastSecondUpdateCount();
                if (paint == 0)
                    paint = 1;
            }
            CommPlayerIndexIncludingGaia local = g_commHandler->getLocalPlayerNumber();
            int state = g_commHandler->m_speed->m_reportedSpeeds[local.m_value];
            if (DAT_00aae120 == 0 || (unsigned int)(state - 0x43) > 0x3a || !((float)paint / (float)busy > 2.0f))
                passes = 1;
            else
                passes = 2;
            g_game->setTimingLast(2, 0);
            g_game->setTimingLast(3, 0);
        } else {
            passes = 1;
        }
        TCommCommandLog *log = &m_world->m_comm->m_commandLog;
        float tick = getGameSpeed(1);
        if (log->m_replaying) {
            int speed = log->m_replaySpeed;
            if (speed == 0) {
                tick = getGameSpeed(0);
            } else if (speed == 2) {
                tick = getGameSpeed(3);
            } else if (speed == 3) {
                if (s_fastReplay.m_set)
                    tick = 16.0f;
                else
                    tick = getGameSpeed(4);
            }
        }
        TimeSystem::TimeMs last = TimeSystem::GetMilliseconds();
        float since = (float)(unsigned int)(last - m_world->m_oldTime);
        tick = (500.0f < since ? 500.0f : since) * tick;
        if (m_replayTimeLeft >= 500.0f)
            m_replayTimeLeft = 499.0f;
        int result;
        do {
            if (DAT_00af3d9c != 0) {
                result = 0;
                g_game->setProgramMode(3);
                m_replayTimeLeft = 0;
            } else if (m_isGameOver == 0) {
                int replaying = m_world->isInReplay();
                if (m_isReplayFinished == 0 && log->m_replaying) {
                    if (!PauseRequest::isGameHeld() && tick > m_replayTimeLeft) {
                        unsigned int time = 0;
                        going = log->getTurn(&time);
                        if (time > 500)
                            time = 500;
                        float waited;
                        if (going == 1) {
                            waited = (float)time + m_replayTimeLeft;
                            m_replayTimeLeft = waited;
                        } else {
                            waited = m_replayTimeLeft;
                        }
                        if (waited >= tick)
                            m_replayTimeLeft = waited - tick;
                        else if (pass + 1 == passes)
                            passes++;
                        result = m_world->World::update(going);
                    } else {
                        result = m_world->m_gameState;
                    }
                } else {
                    m_replayTimeLeft = 0;
                    result = m_world->World::update(going);
                }
                if (g_endedByDesync != 0)
                    return;
                if (m_isReplayFinished != 0 || result == 4 || (replaying != 0 && result == 1)) {
                    if (m_watchingViewOptions->m_demoLoopState != 0)
                        g_commHandler->PostWindowMessage(0x17a8, 0);
                    if (m_isReplayFinished != 0)
                        result = 4;
                }
                if (result == 1 || result == 4) {
                    m_isGameOver = 1;
                    if (result == 4)
                        m_isReplayFinished = 1;
                    m_mainView->endDrag();
                    m_mainView->set_selected_area(-1, -1, -1, -1);
                    g_game->set_game_mode(0, 0);
                    clearSelection();
                }
            } else {
                result = m_isReplayFinished == 0 ? 1 : 4;
                m_replayTimeLeft = 0;
            }
            if (g_endedByDesync != 0)
                return;
            m_lastWorldUpdateTime = TimeSystem::GetMilliseconds();
            if ((unsigned int)m_world->m_worldTimeDelta > 0) {
                g_game->addTiming(1, m_lastWorldUpdateTime - m_world->m_oldTime);
                g_game->countUpdate();
            }
            if (m_countdownClocksChanged != 0) {
                refreshCountdownClocks();
                m_countdownClocksChanged = 0;
            }
            if (m_isFollowingSelection != 0)
                centerViewOnSelection();
            if (m_selectedObject != g_game->getViewedPlayer()->m_selectedObject
                || m_selectionCount != g_game->getViewedPlayer()->m_selectionCount) {
                m_objectPanel->setObject(g_game->getViewedPlayer()->m_selectedObject);
                updateSelection();
            }
            if (DAT_00af3d9c == 0) {
                if (result == 1 || result == 4
                    || (!isRestartButtonShown() && !m_world->isWatching() && m_world->getViewPlayer()->m_gameStatus == 2)
                    || m_hasResigned == 1) {
                    if (mode != 2) {
                        cancelCommand();
                        clearSelection();
                        m_textLinePanel->clear();
                        for (int i = 0; i < 3; i++)
                            m_instructionsPanels[i]->clear();
                        m_messagePanels[0]->clear();
                        m_messagePanels[1]->clear();
                        m_messagePanels[2]->clear();
                        m_messagePanels[3]->clear();
                        m_messagePanels[4]->clear();
                        m_messagePanels[5]->clear();
                        g_game->setProgramMode(2);
                        if (get_screen()->get_mouse_panel() != NULL)
                            get_screen()->get_mouse_panel()->release_mouse();
                        g_screenStack->clear(this);
                        Panel *focus = m_focusChain.GetFirst();
                        set_focus_child(m_mainView);
                        if (focus != NULL)
                            push_focus(focus);
                        m_pauseText->set_visible(1);
                        if (result == 4) {
                            static_cast<TextPanel *>(m_pauseText)->set_text(0x2338);
                        } else {
                            if (g_game->getViewedPlayer()->m_gameStatus == 1)
                                static_cast<TextPanel *>(m_pauseText)->set_text(0x232c);
                            else
                                static_cast<TextPanel *>(m_pauseText)->set_text(0x232d);
                            bool won = g_game->getViewedPlayer()->m_gameStatus == 1;
                            m_endSound = g_soundManager->createStreamingSound(
                                ResourceName(won ? 0xc490 : 0xc491,
                                             FilePath(StoragePoint::NONE, !won ? "lost.wav" : "won.wav"), 'wav '),
                                1, 0);
                            m_endSound.pointer->start();
                        }
                        m_gameEndTime = TimeSystem::GetMilliseconds();
                        m_isEndRevealPending = 1;
                        g_game->timeGameEnd();
                    } else {
                        if (m_isEndRevealPending != 0 && TimeSystem::GetMilliseconds() - m_gameEndTime > 5000) {
                            m_isEndRevealPending = 0;
                            bool ends = g_game->getGameOptions().pointer->mMultiPlayerKind == 1 || m_isReplayFinished != 0;
                            bool held = PauseRequest::isGameHeld();
                            if (ends) {
                                if (!held)
                                    m_pauseText->set_visible(0);
                                if (result == 1 || result == 4) {
                                    bool reveal = g_game->getGameOptions().pointer->mMultiPlayerKind != 1 && m_isReplayFinished != 0;
                                    if (reveal) {
                                        m_world->m_map->m_unifiedVisMap->addBits(0x14001400);
                                        m_world->updatePlayerVisibility();
                                    }
                                    g_game->setMapVisible(true);
                                    g_game->setFogOfWar(false);
                                }
                            } else {
                                if (!held)
                                    m_pauseText->set_visible(0);
                                m_world->m_map->m_unifiedVisMap->addBits(0x14001400);
                                m_world->updatePlayerVisibility();
                                g_game->setMapVisible(true);
                                g_game->setFogOfWar(false);
                            }
                            static_cast<TextPanel *>(m_quitMessagePanel)->set_text(0x232e);
                            m_quitMessagePanel->set_visible(1);
                            if (m_isReplayFinished != 0 && m_viewlockButton != NULL) {
                                g_commHandler->m_commandLog.m_viewLock = 0;
                                m_viewlockButton->set_state(0);
                                m_viewlockButton->set_enabled(false);
                            }
                            m_isReplayFinished = 0;
                        }
                    }
                }
            }
            turns += m_world->m_worldTimeDelta;
            TimeSystem::TimeMs now = TimeSystem::GetMilliseconds();
            unsigned int frame = now - last;
            if (frame > 500)
                frame = 500;
            last = now;
            spent += (float)frame;
            pass = !(spent < tick) ? passes : pass + 1;
        } while (pass < passes);
    }
    if (g_screenStack->getTop() == this) {
        TimeSystem::TimeMs now = TimeSystem::GetMilliseconds();
        if (turns != 0) {
            if ((int)g_game->getViewedPlayer()->m_attributes[6] != m_shownAge)
                refreshAgePanel();
            if (m_scorePanels[14].get() != NULL && now - m_lastScoreRefreshTime >= (unsigned int)m_scoreRefreshInterval) {
                refreshScores();
                m_lastScoreRefreshTime = TimeSystem::GetMilliseconds();
            }
        }
        if (!m_mainView->get_focus() && m_focusChain.GetFirst() != g_panelSystem->findPanel("Send Quick Message Dialog")
            && m_focusChain.GetFirst() != g_panelSystem->findPanel("Help Dialog"))
            return;
        if (turns != 0 || now - unk_0x11dc >= (unsigned int)unk_0x11d8)
            unk_0x11dc = now;
        if (turns != 0 || PauseRequest::isGameHeld()) {
            if (now - unk_0xd54 >= (unsigned int)unk_0xd50)
                unk_0xd54 = now;
        }
    }
}

// 0x6c2880
// Panel's own, past StyledPanel's.
int GameScreen::handle_mouse_dbl_click(unsigned char button, int x, int y, int control, int shift)
{
    return Panel::handle_mouse_dbl_click(button, x, y, control, shift);
}

// 0x6c2890
// The mouse's button 3 is the key 0xfd: pressed (slot 21) and let go (the
// window procedure of Panel told of a WM_KEYUP); the others as a styled
// panel takes them.
int GameScreen::handle_mouse_down(unsigned char button, int x, int y, int control, int shift)
{
    if (button == 3) {
        handle_key_down(0xfd, 0, 0, control, shift);
        Panel::wnd_proc(m_renderArea->m_window, WM_KEYUP, 0xfd, 0);
        return 1;
    }
    return ScreenPanel::handle_mouse_down(button, x, y, control, shift);
}

// 0x6c28f0
// The help under the mouse, while the game's window is in front and no
// dialog is up: found again each time (findHelpAt); nothing there hides
// it. Over the screen's own buttons it shows at once; elsewhere once the
// mouse has rested on the same thing an eighth of a second (or at once
// when 0xaf3ddc asks for it, or while another help was shown within the
// last eighth): the advanced help in the rollover panel, sized to its
// text, or the plain one in the text line.
void GameScreen::updateHelp()
{
    int forced = g_forceHelpUpdate;
    g_forceHelpUpdate = 0;
    HWND window = g_game->prog_window;
    if (GetForegroundWindow() != window)
        return;
    if (get_screen()->get_dialog() != NULL)
        return;
    POINT mouse;
    g_game->getCursorInWindow(&mouse);
    Panel *oldPanel = m_helpPanel;
    int oldText = unk_0xda4;
    int oldPage = unk_0xda8;
    findHelpAt(mouse.x, mouse.y);
    if (m_helpPanel == NULL) {
        m_textLinePanel->clear();
        m_rolloverHelpPanel->set_visible(0);
        return;
    }
    unsigned int now = TimeSystem::GetMilliseconds();
    Panel *panel = m_helpPanel;
    if (panel == m_restartButton || panel == m_viewlockButton || panel == m_fogOfWarButton ||
        panel == m_demoloopButton || panel == m_pauseButton || panel == m_speedupButton ||
        panel == m_extraSpeedupButton || panel == m_slowdownButton || panel == m_defaultSpeedButton ||
        panel == m_prevChapterButton || panel == m_nextChapterButton || panel == m_watchingPlayerDrop.get()) {
        m_helpMouseX = mouse.x;
        m_helpRestStartTime = now;
        m_helpMouseY = mouse.y;
    } else if (panel == oldPanel && unk_0xda4 == oldText && unk_0xda8 == oldPage) {
        if (!forced) {
            if (unk_0xd9c != 0)
                return;
            if (abs(mouse.x - m_helpMouseX) >= 0x14 || abs(mouse.y - m_helpMouseY) >= 0x14) {
                m_helpMouseX = mouse.x;
                m_helpMouseY = mouse.y;
                m_helpRestStartTime = now;
                return;
            }
            if (now - m_helpRestStartTime < 0x7d)
                return;
        }
    } else {
        m_textLinePanel->clear();
        m_rolloverHelpPanel->set_visible(0);
        if (!forced &&
            (oldPanel == NULL || oldPanel == m_mainView || oldPanel == m_mapView || unk_0xd9c == 0) &&
            now - g_lastHelpShownTime > 0x7d) {
            m_helpMouseX = mouse.x;
            m_helpRestStartTime = now;
            m_helpMouseY = mouse.y;
            unk_0xd9c = 0;
            return;
        }
    }
    if (m_helpStringId != -2) {
        if (m_helpNameStringId != -2) {
            char name[0x400];
            get_string(m_helpNameStringId, name, 0x400);
            if (name[0] != '\0')
                sprintf_s(m_helpText, 0x400, get_text(m_helpStringId), name);
            else
                get_string(m_helpStringId, m_helpText, 0x400);
        } else
            get_string(m_helpStringId, m_helpText, 0x400);
    }
    if (m_helpText[0] == '\0') {
        m_textLinePanel->set_visible(0);
        m_rolloverHelpPanel->set_visible(0);
        return;
    }
    g_lastHelpShownTime = TimeSystem::GetMilliseconds();
    Panel *shown;
    if (m_isRolloverHelp != 0) {
        m_textLinePanel->set_visible(0);
        TextPanel *rollover = static_cast<TextPanel *>(m_rolloverHelpPanel);
        rollover->set_formatted_text(FormatHelpText(m_helpText, m_helpUnitOrTechId, m_helpIsTech));
        int height = rollover->get_total_height();
        int width = m_rolloverHelpPanel->m_rect.width;
        m_rolloverHelpPanel->set_positioning(
            PanelPosition(0x90, 4, 0, 0xb8, 3, width, width, height, height, NULL, NULL, NULL, NULL));
        shown = m_rolloverHelpPanel;
    } else {
        m_rolloverHelpPanel->set_visible(0);
        m_textLinePanel->show_message(0, m_helpText, 0xff, 0, 0, -1, 0, -1);
        shown = m_textLinePanel;
    }
    shown->set_visible(1);
    unk_0xd9c = 1;
}

// 0x6c2db0
// Panel's own, past StyledPanel's.
int GameScreen::handle_mouse_up(unsigned char button, int x, int y, int control, int shift)
{
    return Panel::handle_mouse_up(button, x, y, control, shift);
}

// 0x6c2dc0
// The mouse's two extra buttons are the keys 0xfc and 0xfb: pressed (the
// panel's own key handling) and let go (the window's message).
// The constant first in the 16-bit tests, as the executable's
// `mov ecx, 0x20; cmp cx, ax` (exact).
int GameScreen::handle_mouse_xbutton(UINT message, WPARAM wParam, LPARAM lParam)
{
    if (MK_XBUTTON1 == (short)wParam) {
        handle_key_down(0xfc, 0, 0, 0, 0);
        Panel::wnd_proc(m_renderArea->m_window, WM_KEYUP, 0xfc, 0);
        return 1;
    }
    if (MK_XBUTTON2 == (short)wParam) {
        handle_key_down(0xfb, 0, 0, 0, 0);
        Panel::wnd_proc(m_renderArea->m_window, WM_KEYUP, 0xfb, 0);
        return 1;
    }
    return 0;
}

// 0x6c2e40
// The screen is drawn again once the frame control's redraw interval has
// passed (a thirtieth of a second while a panel other than the main view or
// the quick message dialog has the focus), or when +0xd58 asks for it;
// half-way there the frame control is told (and the screen's background
// cleared, unless another panel has the focus). The main view's children are
// painted only when the background was cleared.
// The interval is the executable's literal 0.0333333333 (its
// constant at 0x9e0688), not 1.0 / 30 (a behaviour fix: 1.0 / 30 is larger).
int GameScreen::handle_paint()
{
    if (m_renderArea != NULL && m_visible && !IsIconic(m_renderArea->m_window)) {
        bool redraw = false;
        bool cleared = false;
        double interval = g_fpsControl->m_redrawInterval;
        Panel *dialog = NULL;
        bool otherFocus = false;
        Panel *focus = m_focusChain.GetFirst();
        if (focus != m_mainView) {
            dialog = g_panelSystem->findPanel("Send Quick Message Dialog");
            if (dialog == NULL || focus != dialog) {
                otherFocus = true;
                interval = 0.0333333333;
            }
        }
        double elapsed = g_fpsControl->getSecondsSinceRedraw();
        if (elapsed >= interval || m_needsRedraw != 0) {
            g_fpsControl->startRedraw();
            redraw = true;
            m_needsRedraw = 0;
        } else if (!g_fpsControl->m_redrawHalfway && elapsed >= interval * 0.5) {
            cleared = true;
            g_fpsControl->m_redrawHalfway = cleared;
        }
        if ((otherFocus ? redraw : cleared) || !g_fpsControl->m_gameScreenShown) {
            m_renderArea->Clear(&m_viewBandRect, ui::Color(0xff000000, false));
            cleared = true;
        }
        if (redraw)
            draw();
        if (m_mainView != NULL)
            m_mainView->m_paintChildren = cleared;
        if (m_mainView != NULL && !otherFocus) {
            m_mainView->handle_paint();
            if (redraw) {
                for (Panel *child = m_children.GetFirst(); child != NULL; child = m_children.GetNext(child)) {
                    if (child != m_mainView)
                        child->handle_paint();
                }
            } else if (dialog != NULL) {
                dialog->handle_paint();
            }
        } else if (redraw) {
            for (Panel *child = m_children.GetFirst(); child != NULL; child = m_children.GetNext(child))
                child->handle_paint();
        }
    }
    return 0;
}

// 0x6c3030
void GameScreen::showPauseText()
{
    static_cast<TextPanel *>(m_pauseText)->set_text(0x2329);
    if (!m_pauseText->m_visible)
        m_pauseText->set_visible(1);
}

// 0x6c3060
void GameScreen::hidePauseText()
{
    if (m_pauseText->m_visible)
        m_pauseText->set_visible(0);
}

// 0x6c3080
// The terrain's sound is chosen among those of the map's valid terrains,
// by the count of each drawn (its +0x4d), the first of the largest; the
// time is read once more before the sound is made, and not used. 0.930:
// the calls and tests match in order; the executable builds the sound's
// resource name in place (the file path copied into it inline).
void GameScreen::playTerrainSound()
{
    if (g_noTerrainSound != 0)
        return;
    unsigned int now = TimeSystem::GetMilliseconds();
    if (m_terrainSoundPlaying != 0) {
        if (now - m_terrainSoundChecked < 1000)
            return;
        m_terrainSoundChecked = now;
        if (now - m_terrainSoundStarted < 6000)
            return;
        if (m_terrainSound.pointer != NULL) {
            m_terrainSound.pointer->fadeOut();
            m_terrainSound = NULL;
        }
        m_terrainSoundPlaying = 0;
        return;
    }
    if (now - m_terrainSoundChecked < m_terrainSoundInterval)
        return;
    m_terrainSoundChecked = now;
    unsigned char terrain = 0xff;
    short most = 0;
    RGE_Map *map = m_world->m_map;
    for (unsigned int i = 0; i < (unsigned int)map->mNumValidTerrainTypes; i++) {
        RGE_Tile_Set *set = &map->m_terrainTypes[(unsigned char)i];
        unsigned char drawn = set->m_drawn;
        if (drawn > most && set->m_sound != NULL) {
            terrain = (unsigned char)i;
            most = drawn;
        }
    }
    if (terrain == 0xff)
        return;
    RGE_Sound_Info *info = static_cast<RGE_Sound *>(map->m_terrainTypes[terrain].m_sound)->pickInfo();
    if (info == NULL || info->m_fileName[0] == 0)
        return;
    TimeSystem::GetMilliseconds();
    SoundManager *manager = g_soundManager;
    if (manager != NULL) {
        m_terrainSound = manager->createStreamingSound(
            ResourceName(0, FilePath(StoragePoint::SOUND_TERRAIN, String(info->m_fileName)), 0), 1, 0);
        if (m_terrainSound.pointer != NULL)
            m_terrainSound.pointer->start();
    }
    m_terrainSoundPlaying = 1;
    m_terrainSoundStarted = TimeSystem::GetMilliseconds();
}

// 0x6c3310
// While the program is in a mode: the work of modes 1 and 3, then the
// treaty's countdown ("TREATY_LENGTH: m:ss", below the time or the
// performance panel when one is shown, hidden without a treaty), then the
// panels' update.
// 0.78 for the compiler's inlining only: the executable calls the copy of
// PanelPosition's inline destructor kept out of line (0x478010) where this
// build expands it; the calls, their arguments, the tests and the stores
// match in order.
int GameScreen::handle_update()
{
    int mode = g_game->prog_mode.pointer->m_mode;
    if (mode == 0)
        return 0;
    if (mode == 1 || mode == 3) {
        playTerrainSound();
        updateHelp();
    }
    if (m_isDiplomacyFlashing)
        flashDiplomacyButton();
    flashObjectivesButton();
    if (m_treatyCountdown != NULL) {
        if (m_world->getTreatyRemaining() > 0) {
            char text[128];
            formatText(text, "%s: %i:%02i", localizedName("TREATY_LENGTH"), m_world->getTreatyRemaining() / 60,
                       m_world->getTreatyRemaining() % 60);
            m_treatyCountdown->set_text(String(text));
            if (m_treatyCountdown->m_visible) {
                int top = 0;
                Panel *above = m_timePanel;
                if (above->m_visible != 0 || (above = m_perfPanel, above->m_visible != 0))
                    top = above->m_rect.height;
                m_treatyCountdown->set_positioning(PanelPosition(0x50, 4, top, 4, 4, 300, 300, 20, 20, NULL, NULL,
                                                                 NULL, NULL));
            }
        } else {
            m_treatyCountdown->set_visible(false);
        }
    }
    return ScreenPanel::handle_update();
}

// 0x6c3570
bool GameScreen::showsRelics(int player)
{
    if (m_world->unk_0x29b && m_world->m_players[player]->m_attributes[7] > 0.0f)
        return true;
    return false;
}

// 0x6c35b0
int GameScreen::wonderCount(int player)
{
    if (static_cast<World *>(g_game->world.get())->m_victoryType != 0)
        return 0;
    return m_world->m_players[player]->m_masterCounts[0x114];
}

// 0x6c35f0
unsigned int formatMessage(char *buffer, const char *format, FormatArgument a0, FormatArgument a1, FormatArgument a2)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2};
    return FormatToBuffer(buffer, 0x1000, format, 3, arguments);
}

// 0x6c3640
// Whether a number is in one of the two lists (0 or 1).
bool GameScreen::isCarrierFound(int id, int which)
{
    if (which == 0) {
        for (int i = 0; i < 250; i++)
            if (m_idleVillagerCarriers[i] == id)
                return true;
    } else if (which == 1) {
        for (int i = 0; i < 250; i++)
            if (m_idleMilitaryCarriers[i] == id)
                return true;
    }
    return false;
}

// 0x6c36a0
void installGameScreenOptions(CommandLine *commandLine)
{
    commandLine->addCategory(&s_commandLineOptions);
}

// 0x6c36c0
int GameScreen::isRestartButtonShown()
{
    if (m_restartButton != NULL && m_restartButton->m_visible != 0)
        return 1;
    return 0;
}

// 0x6c36e0
// The gather point's third number is a float (t_b_obj.h keeps it as an int).
void GameScreen::updateSelection()
{
    RGE_Static_Object *selected = g_game->getViewedPlayer()->m_selectedObject;
    void *previous = m_selectedObject;
    m_selectedObject = g_game->getViewedPlayer()->m_selectedObject;
    m_selectionCount = (short)g_game->getViewedPlayer()->m_selectionCount;
    resetHelp();
    if (previous == selected) {
        refreshCommandButtons();
        return;
    }
    if (g_game->game_mode == 0x15) {
        m_mainView->endDrag();
        m_mainView->set_selected_area(-1, -1, -1, -1);
    }
    char mode = (char)g_game->game_mode;
    if (mode != 1 && mode != 0x12 && mode != 0xe && mode != 2 && mode != 3 && mode != 8 && mode != 9 && mode != 10
        && mode != 0x14)
        g_game->set_game_mode(0, 0);
    TRIBE_Building_Object *building = static_cast<TRIBE_Building_Object *>(m_selectedObject);
    if (m_selectedObject != NULL && building->m_owner == g_game->getViewedPlayer() && building->m_master->m_masterType == 80
        && building->m_hasGatherPoint != 0 && building->m_gatherPointObject != building->m_id) {
        m_world->m_particleSystem->moveParticle(static_cast<SpriteParticle *>(g_gatherPointFlag), building->m_gatherPointX,
                                        building->m_gatherPointY,
                                        *reinterpret_cast<float *>(&building->m_gatherPointZ));
        m_world->m_particleSystem->setParticleShown(static_cast<SpriteParticle *>(g_gatherPointFlag), 1);
    } else {
        m_world->m_particleSystem->setParticleShown(static_cast<SpriteParticle *>(g_gatherPointFlag), 0);
    }
    showSelectionButtons();
}

// 0x6c3860
// The game's music plays while the screen has the focus.
void GameScreen::on_focus(unsigned char focused)
{
    ScreenPanel::on_focus(focused);
    GameMusicManager *music = GameMusicManager::getInstance();
    if (focused)
        music->playTrack(1, 0);
    else
        music->stopTrack(1);
}

// 0x6c38a0
// A key, unless a dialog is up: the tool box's first while it is shown;
// with Ctrl, Alt and Shift held, a letter or digit typed into the cheat
// tried each time (not in the program's mode 2); else the hotkey of the
// game screen's group (1) it is: the view's and menus' commands, the
// groups of units (10 to 19: Ctrl sets, Alt adds, twice within half a
// second centres the view), then the delete key of the units' group (0)
// with an object selected, Alt+F5, a building's key on the build page (3
// and 4) or a unit's on the train page of the building (Shift trains
// five), Ctrl+F12, Escape (the message cleared, the mode back to 0) and F1
// (the help, unless registry option 11 is set).
// The command 0x1b's viewed players fetched first, the arguments'
// right to left and the called one last (lever ae, 0.981).
int GameScreen::key_down_action(int key, short count, int alt, int control, int shift)
{
    if (get_screen()->get_dialog() != NULL)
        return 0;
    if (m_toolBox->m_visible && m_toolBox->key_down_action(key, count, alt, control, shift))
        return 1;
    int mode = g_game->prog_mode.pointer->m_mode;
    if (control && shift && alt) {
        if (mode == 2)
            return 1;
        if (key <= 'z' && key >= 'a')
            key -= 0x20;
        else if (!(key <= 'Z' && key >= 'A') && (key < '0' || key > '9'))
            return 1;
        if (key == 0)
            return 1;
        if (m_typedCheatLength == 0x32) {
            m_typedCheat[0x32] = (char)key;
            char kept[0x33];
            memmove(kept, m_typedCheat + 1, 0x33);
            memmove(m_typedCheat, kept, 0x33);
        } else {
            m_typedCheat[m_typedCheatLength] = (char)key;
            m_typedCheatLength++;
            m_typedCheat[m_typedCheatLength] = 0;
        }
        if (g_game->tryCommandOrCheat(WorldPlayerIndexIncludingGaia(m_world->m_localPlayerIndex), m_typedCheat)) {
            m_typedCheatLength = 0;
            m_typedCheat[0] = 0;
        }
        return 1;
    }
    int command = g_game->getHotKeyHandler()->resolveKey(1, key, control, alt, shift);
    // The cases in the executable's order of their code.
    switch (command) {
    case 0x3d:
        togglePause();
        return 1;
    case 0x30:
        askSignalPlace();
        return 1;
    case 0x31:
        selectNextBuilding(8);
        return 1;
    case 0x32:
        selectNextBuilding(0xd);
        return 1;
    case 0x33:
        selectNextBuilding(0xe);
        return 1;
    case 0x22:
        selectNextBuilding(1);
        return 1;
    case 0x23:
        selectNextBuilding(0xc);
        return 1;
    case 0x24:
        selectNextBuilding(5);
        return 1;
    case 0x25:
        selectNextBuilding(4);
        return 1;
    case 0x26:
        selectNextBuilding(2);
        return 1;
    case 0x27:
        selectNextBuilding(6);
        return 1;
    case 0x28:
        selectNextBuilding(9);
        return 1;
    case 0x29:
        selectNextBuilding(0xa);
        return 1;
    case 0x2a:
        selectNextBuilding(0xb);
        return 1;
    case 0x1c:
    case 0x1d:
        selectNextBuilding(0);
        return 1;
    case 0x1e:
        selectNextBuilding(3);
        return 1;
    case 0x34:
        setScoreDisplay(m_world->m_scoreDisplayOn, 2);
        return 1;
    case 0x35:
        setScoreDisplay(m_world->m_scoreDisplayOn, 3);
        return 1;
    case 0x36:
        setScoreDisplay(m_world->m_scoreDisplayOn, 0);
        return 1;
    case 0x14:
        if (!m_world->isWatching())
            openQuickChat();
        return 1;
    case 0x15:
        changeGameSpeed(1);
        return 1;
    case 0x16:
        changeGameSpeed(0);
        return 1;
    case 0x17:
    case 0x18:
        nextIdleVillager();
        return 1;
    case 0x2e:
    case 0x2f:
        nextIdleMilitary();
        return 1;
    case 0x19:
    case 0x1a:
        m_mapView->goToLastFlare();
        return 1;
    case 0x1b:
        if (g_game->getViewedPlayer()->m_selectedObject != NULL) {
            WorldPlayer *forY = g_game->getViewedPlayer();
            WorldPlayer *forX = g_game->getViewedPlayer();
            WorldPlayer *player = g_game->getViewedPlayer();
            player->setViewPosition((float)(short)forX->m_selectedObject->m_x,
                                    (float)(short)forY->m_selectedObject->m_y, 0);
            forY = g_game->getViewedPlayer();
            forX = g_game->getViewedPlayer();
            player = g_game->getViewedPlayer();
            player->setMapPosition((short)forX->m_selectedObject->m_x, (short)forY->m_selectedObject->m_y);
        }
        return 1;
    case 0x1f:
        scrollChat(-1);
        return 1;
    case 0x20:
        scrollChat(1);
        return 1;
    case 0x21:
        setScoreDisplay(!m_world->m_scoreDisplayOn, m_scoreMode);
        return 1;
    case 0x2d:
        if (m_timePanel->getMode() == 0 && m_perfPanel->getMode() == 0) {
            setTimeDisplayOn(true);
        } else if (m_timePanel->getMode() == 2 && m_perfPanel->getMode() == 0) {
            setTimeDisplayOn(false);
            m_perfPanel->setMode(7, 0);
        } else if (m_perfPanel->getMode() == 7) {
            m_perfPanel->setMode(0, 0);
        }
        return 1;
    case 0x2b:
        if (!g_isGeneratingMap)
            showTechTree();
        return 1;
    case 0x40:
        g_game->getViewedPlayer()->popViewPosition();
        return 1;
    case 0x41:
        if (g_commHandler->m_commandLog.m_recording)
            m_world->m_commands->commandChapter();
        return 1;
    case 0x3f:
        g_game->setUniquePlayerColors(g_registryOptions->getNumberOption(8));
        return 1;
    case 0x3e:
        openSaveScreen(false);
        return 1;
    case 0x2c:
        return 1;
    }
    if ((unsigned int)command <= 0x13) {
        if (command <= 9)
            assignGroup(command != 0 ? command : 10);
        if ((unsigned int)(command - 10) <= 9) {
            int group = command - 10 != 0 ? command - 10 : 10;
            m_groupKeyTime = TimeSystem::GetMilliseconds();
            selectGroup(group, 1);
            if ((unsigned int)(m_groupKeyTime - m_lastGroupKeyTime) < 500 && m_lastGroupKey == group)
                centerViewOnSelection();
            m_lastGroupKeyTime = m_groupKeyTime;
            m_lastGroupKey = group;
        }
        return 1;
    }
    if (shift || alt) {
        int groupCommand = g_game->getHotKeyHandler()->resolveKey(1, key, control, 0, 0);
        if ((unsigned int)(groupCommand - 10) <= 9) {
            int group = groupCommand - 10 != 0 ? groupCommand - 10 : 10;
            if (shift) {
                selectGroup(group, 0);
                return 1;
            }
            if (alt) {
                selectGroup(group, 1);
                centerViewOnSelection();
                return 1;
            }
        }
    }
    if (m_selectedObject != NULL && g_game->getHotKeyHandler()->resolveKey(0, key, control, alt, shift) == 0xc) {
        if (mode != 2 && !g_game->world->isWatching())
            deleteSelected();
        return 1;
    }
    if (alt && !shift && !control) {
        if (key != 0x74)
            return 0;
        toggleFrameRate();
        return 1;
    }
    if (g_gameScreen->canTakeOrders() && (m_commandButtonsKind == 3 || m_commandButtonsKind == 4) && g_game->m_hotKeyHandler != NULL) {
        for (int i = 0; i < m_trainableCount; i++) {
            RGE_Master_Static_Object *master =
                g_game->getViewedPlayer()->m_masterObjects[m_trainableUnits[i].m_master];
            if ((master->m_unitLevel == 2 && m_commandButtonsKind == 4) || (master->m_unitLevel == 10 && m_commandButtonsKind == 3)) {
                HotKeyHandlerBase::HotKey *hotKey = g_game->m_hotKeyHandler->keyFromPacked(
                    g_game->m_hotKeyHandler->getBuildingCommandKey(master->unk_0xc0));
                // TODO(decomp): Shift matches whether the key's Shift is
                // the one held or Shift is held at all, as the executable
                // tests.
                if (hotKey->key == key && hotKey->ctrl == control && hotKey->alt == alt &&
                    (hotKey->shift == shift || shift)) {
                    g_gameSoundEffectsManager->cueSound(1, 0, 0);
                    placeBuilding(master->m_id);
                    return 1;
                }
            }
        }
    }
    if (g_gameScreen->canTakeOrders() && m_selectedObject != NULL && m_buttons[14]->m_visible &&
        m_buttons[14]->m_states[m_buttons[14]->m_state].notifyId == 0xaa && g_game->m_hotKeyHandler != NULL) {
        for (int i = 0; i < m_buildingUnitCount; i++) {
            TRIBE_Master_Combat_Object *master = static_cast<TRIBE_Master_Combat_Object *>(
                g_game->getViewedPlayer()->m_masterObjects[m_buildingUnits[i].m_master]);
            unsigned char button = master->m_buttonId;
            if (button < 0xe6 && ((m_commandButtonsKind == 10 && button < 0x14) || (m_commandButtonsKind == 1 && button > 0x14))) {
                HotKeyHandlerBase::HotKey *hotKey = g_game->m_hotKeyHandler->keyFromPacked(
                    g_game->m_hotKeyHandler->getUnitCommandKey(master->unk_0xc0));
                if (hotKey->key == key && hotKey->ctrl == control && hotKey->alt == alt &&
                    (hotKey->shift == shift || shift)) {
                    g_gameSoundEffectsManager->cueSound(1, 0, 0);
                    trainUnit(master->m_id, shift != 0 ? 5 : 1);
                    return 1;
                }
            }
        }
    }
    if (control) {
        if (key == 0x7b)
            reinterpret_cast<Panel *>(g_game->getMainView())->vfunc_10();
        return 0;
    }
    if (key == 0x1b) {
        clearMessage();
        cancelCommand();
        return 0;
    }
    if (key == 0x70) {
        if (g_registryOptions->getNumberOption(0xb) == 0)
            doCommand(0x15, 0, 0);
        return 1;
    }
    return 0;
}

// 0x6c4400
// The watching player chosen in the drop-down: the view lock's state goes to
// the comm handler, the choice to the screen; the map is redrawn, and the
// view takes the focus up its parents.
void GameScreen::onWatchingPlayerChosen(int value)
{
    g_commHandler->m_commandLog.m_viewLock = m_viewlockButton->m_state;
    viewAsPlayer(WorldPlayerIndexIncludingGaia(value));
    if (int map = g_game->getMapView())
        reinterpret_cast<TRIBE_Diamond_Map_View *>(map)->redrawAll();
    Panel *child = m_mainView;
    for (Panel *parent = m_mainView->m_parent; parent != NULL; parent = parent->m_parent) {
        parent->push_focus(child);
        child = parent;
    }
}

// 0x6c4470
// Lays the screen out for its new size. The panels that may be hidden are
// shown while it does (the instructions' and the scores' as they were
// after), the map's buttons get their pictures, and, with the interface's
// frame (m_interfaceShape), the bars, the views, the panels and the buttons their
// places; the texts are held between the borders; then the player shown
// again, and the controls of a recorded game.
void GameScreen::parent_resized(const ui::Rect &area)
{
    ScreenPanel::parent_resized(area);
    m_textLinePanel->set_visible(1);
    int instructionsVisible[3];
    for (int i = 0; i < 3; i++) {
        instructionsVisible[i] = m_instructionsPanels[i]->m_visible;
        m_instructionsPanels[i]->set_visible(1);
    }
    m_messagePanels[0]->set_visible(1);
    m_messagePanels[1]->set_visible(1);
    m_messagePanels[2]->set_visible(1);
    m_messagePanels[3]->set_visible(1);
    m_messagePanels[4]->set_visible(1);
    m_messagePanels[5]->set_visible(1);
    m_rolloverHelpPanel->set_visible(1);
    int scoresVisible[15];
    for (int i = 0; i < 15; i++) {
        if (TMessagePanel *score = m_scorePanels[i].get()) {
            scoresVisible[i] = score->m_visible;
            score->set_visible(1);
        }
    }
    m_buttons[18]->set_picture(0, m_mapShapeC, 0);
    m_buttons[26]->set_picture(0, m_mapShapeC, 2);
    m_buttons[23]->set_picture(0, m_mapShapeC, 4);
    m_buttons[19]->set_picture(0, m_mapShapeC, 6);
    m_buttons[22]->set_picture(0, m_mapShapeC, 8);
    m_buttons[24]->set_picture(0, m_mapShapeC, 10);
    m_buttons[25]->set_picture(0, m_mapShapeC, 12);
    m_buttons[28]->set_picture(0, m_mapShapeC, 14);
    m_buttons[24]->set_picture(1, m_mapShapeC, 10);
    m_buttons[22]->set_picture(1, m_mapShapeC, 8);
    m_buttons[23]->set_picture(1, m_mapShapeC, 4);
    if (m_interfaceShape.pointer != NULL) {
        int top = m_topBarHeight;
        m_topBarRect.left = 0;
        m_topBarRect.top = 0;
        m_topBarRect.right = m_rect.width;
        m_topBarRect.bottom = top;
        if (m_toolBox->m_visible != 0) {
            m_toolBox->set_fixed_position(ui::Rect(0, top, m_rect.width, 0x1e));
            top += 0x1e;
            m_topBarRect.bottom += 0x1e;
        }
        int bottom = m_rect.height - m_bottomBarHeight;
        m_bottomBarRect.top = bottom;
        m_viewBandRect.bottom = bottom;
        m_bottomBarRect.left = 0;
        m_bottomBarRect.bottom = m_rect.height;
        m_bottomBarRect.right = m_rect.width;
        m_viewBandRect.left = 0;
        m_viewBandRect.top = top;
        m_viewBandRect.right = m_rect.width;
        m_mainView->set_fixed_position(ui::Rect(0, top, m_rect.width, bottom - top));
        int width;
        int height;
        m_interfaceShape.pointer->shape_bounds(6, &width, &height);
        m_inventoryPanel->set_fixed_position(ui::Rect(0, 0, width, height));
        m_fpsPanel->set_fixed_position(ui::Rect(2, 2, 0x1a4, 0x10));
        m_mapView->set_fixed_position(ui::Rect(m_rect.width - 0x150, m_rect.height - 0xa9, 0x146, 0xa4));
        m_mapView->load_shape("map1024.bmp", 0xc4e8);
        int inventoryWidth = m_inventoryPanel->m_rect.width;
        int rest = m_rect.width - inventoryWidth;
        int ageWidth;
        int unused;
        m_interfaceShape.pointer->shape_bounds(7, &ageWidth, &unused);
        m_agePanel->set_fixed_position(ui::Rect((rest - 0x104) / 2 - ageWidth / 2 + inventoryWidth, 6, ageWidth, 0x14));
        m_objectivesChangedText->set_fixed_position(ui::Rect(m_rect.width / 2 - 0x9b, 0x10, 0x136, 0x14));
        int leftWidth;
        int rightWidth;
        m_interfaceShape.pointer->shape_bounds(1, &leftWidth, &unused);
        m_interfaceShape.pointer->shape_bounds(4, &rightWidth, &unused);
        m_objectPanel->set_fixed_position(
            ui::Rect(leftWidth, bottom + 0x17, m_rect.width - rightWidth - leftWidth, 0x96));
        TRIBE_Panel_Button **button = m_buttons;
        int y = bottom + 0x17 + 8;
        for (int row = 3; row != 0; row--) {
            for (int x = 0x25; x < 0xf2; x += 0x29) {
                (*button)->set_fixed_position(ui::Rect(x, y, 0x28, 0x28));
                (*button)->setFace(0x24);
                button++;
            }
            y += 0x29;
        }
        m_buttons[27]->set_fixed_position(ui::Rect(m_rect.width - 0x104, 3, 0x32, 0x13));
        m_buttons[20]->set_fixed_position(ui::Rect(m_rect.width - 0xd2, 3, 0x32, 0x13));
        m_buttons[15]->set_fixed_position(ui::Rect(m_rect.width - 0xa0, 3, 0x32, 0x13));
        m_buttons[16]->set_fixed_position(ui::Rect(m_rect.width - 0x6e, 3, 0x32, 0x13));
        m_buttons[17]->set_fixed_position(ui::Rect(m_rect.width - 0x3c, 3, 0x32, 0x13));
        m_buttons[26]->set_fixed_position(ui::Rect(m_rect.width - 0x134, m_rect.height - 0x9a, 0x23, 0x23));
        m_buttons[25]->set_fixed_position(ui::Rect(m_rect.width - 0x135, m_rect.height - 0x31, 0x23, 0x23));
        m_buttons[19]->set_fixed_position(ui::Rect(m_rect.width - 0x60, m_rect.height - 0x9c, 0x19, 0x19));
        m_buttons[18]->set_fixed_position(ui::Rect(m_rect.width - 0x45, m_rect.height - 0xa2, 0x19, 0x19));
        m_buttons[28]->set_fixed_position(ui::Rect(m_rect.width - 0x3c, m_rect.height - 0x89, 0x19, 0x19));
        m_buttons[22]->set_fixed_position(ui::Rect(m_rect.width - 0x3d, m_rect.height - 0x3b, 0x19, 0x19));
        m_buttons[23]->set_fixed_position(ui::Rect(m_rect.width - 0x4a, m_rect.height - 0x23, 0x19, 0x19));
        m_buttons[24]->set_fixed_position(ui::Rect(m_rect.width - 0x66, m_rect.height - 0x27, 0x19, 0x19));
        m_sellLabel->set_fixed_position(ui::Rect(0, m_rect.height - 0x67, 0x4c, 0x28));
        m_buyLabel->set_fixed_position(ui::Rect(0, m_rect.height - 0x3e, 0x4c, 0x28));
    } else {
        m_mainView->set_fixed_position(ui::Rect(0, 0, m_rect.width, m_rect.height));
    }
    m_pauseText->set_positioning(PanelPosition(2, 4, 4, 4, 4, 600, 600, 0x3c, 0x3c, NULL, NULL, NULL, NULL));
    m_timePanel->set_positioning(PanelPosition(0x50, 4, 4, 4, 4, 300, 300, 0x14, 0x14, NULL, NULL, NULL, NULL));
    m_perfPanel->set_positioning(PanelPosition(0x50, 4, 4, 4, 4, 600, 300, 0x14, 0x14, NULL, NULL, NULL, NULL));
    for (int i = 0, top = 0x18; i < 10; i++, top += 0x14)
        m_countdownClocks[i]->set_positioning(
            PanelPosition(0x60, 4, top, 4, 4, 0xaa, 0xaa, 0x14, 0x14, NULL, NULL, NULL, NULL));
    m_treatyCountdown->set_positioning(PanelPosition(0x50, 4, 0, 4, 4, 300, 300, 0x14, 0x14, NULL, NULL, NULL, NULL));
    m_textLinePanel->set_positioning(
        PanelPosition(0x90, 4, 0, 0xb8, 2, 0x21c, 0x21c, 0x3c, 0x3c, NULL, NULL, NULL, NULL));
    for (int i = 0, top = 0x22; i < 3; i++, top += 0x3c)
        m_instructionsPanels[i]->set_fixed_position(ui::Rect(4, top, 0x26e, 0x33));
    m_rolloverHelpPanel->set_positioning(
        PanelPosition(0x90, 4, 0, 0xb8, 3, 0x21c, 0x21c, 0x73, 0x73, NULL, NULL, NULL, NULL));
    int side = (m_mainView->m_rect.width - 500) / 2;
    m_quitMessagePanel->set_positioning(PanelPosition(0x50, side, 8, side, 8, 0, 0, 0x14, 0x14, NULL, NULL, NULL, NULL));
    m_messagePanels[0]->set_positioning(
        PanelPosition(0x90, 4, 0, 4, 0, 0, 0, 0x14, 0x14, NULL, NULL, NULL, m_textLinePanel));
    m_messagePanels[1]->set_positioning(
        PanelPosition(0x90, 4, 0, 4, 0, 0, 0, 0x14, 0x14, NULL, NULL, NULL, m_messagePanels[0]));
    m_messagePanels[2]->set_positioning(
        PanelPosition(0x90, 4, 0, 4, 0, 0, 0, 0x14, 0x14, NULL, NULL, NULL, m_messagePanels[1]));
    m_messagePanels[3]->set_positioning(
        PanelPosition(0x90, 4, 0, 4, 0, 0, 0, 0x14, 0x14, NULL, NULL, NULL, m_messagePanels[2]));
    m_messagePanels[4]->set_positioning(
        PanelPosition(0x90, 4, 0, 4, 0, 0, 0, 0x14, 0x14, NULL, NULL, NULL, m_messagePanels[3]));
    m_messagePanels[5]->set_positioning(
        PanelPosition(0x90, 4, 0, 4, 0, 0, 0, 0x14, 0x14, NULL, NULL, NULL, m_messagePanels[4]));
    // The chat's lines start lower in a scenario of one player, under the
    // instructions.
    bool belowInstructions = g_game->getGameOptions().pointer->isScenarioMode()
                             && g_game->getGameOptions().pointer->mMultiPlayerKind == 0;
    int chatTop = !belowInstructions ? 0 : 0xd6;
    int lineTop = chatTop + 0x14;
    for (int i = 0, top = lineTop; i < 8; i++, top += 0x14)
        m_chatPanels[i]->set_fixed_position(ui::Rect(4, top, 0x26c, 0x14));
    m_chatWordWrapPanel->set_fixed_position(ui::Rect(4, lineTop, 0x26c, 0x64));
    int lines = (m_mainView->m_rect.height - chatTop - 0x72) / 0x14;
    if (lines > 8)
        lines = 8;
    m_chatPanelCount = lines;
    // The scores stack up from the bottom, each on the one under it.
    for (short i = 14; i >= 0; i--) {
        if (m_scorePanels[i].m_object != NULL) {
            m_scorePanels[i].get()->set_positioning(PanelPosition(0xa0, 4, 0, 4, i == 14 ? 4 : 0, 400, 500, 0x14,
                                                                  0x14, NULL, NULL, NULL,
                                                                  i == 14 ? NULL : m_scorePanels[i + 1].get()));
        }
    }
    m_textLinePanel->set_visible(0);
    for (int i = 0; i < 3; i++) {
        if (instructionsVisible[i] == 0)
            m_instructionsPanels[i]->set_visible(0);
    }
    m_messagePanels[0]->set_visible(0);
    m_messagePanels[1]->set_visible(0);
    m_messagePanels[2]->set_visible(0);
    m_messagePanels[3]->set_visible(0);
    m_messagePanels[4]->set_visible(0);
    m_messagePanels[5]->set_visible(0);
    m_rolloverHelpPanel->set_visible(0);
    for (int i = 0; i < 15; i++) {
        if (TMessagePanel *score = m_scorePanels[i].get())
            score->set_visible(scoresVisible[i]);
    }
    WorldPlayer *player = PLAYER;
    if (player == NULL) {
        if (m_mainView != NULL)
            m_mainView->set_player(NULL);
        if (m_mapView != NULL)
            m_mapView->set_player(NULL);
        m_selectedObject = NULL;
    } else {
        setShownPlayer(WorldPlayerIndexIncludingGaia(player->m_index));
    }
    refreshReplayControls();
}

// 0x6c56b0
// The three border shapes' names are temporaries, not named locals (the
// frame's slots then fall as the executable's: exact).
void GameScreen::setShownPlayer(WorldPlayerIndexIncludingGaia index)
{
    String name;
    m_commandButtonsKind = 0;
    WorldPlayer *player = index == g_nullWorldPlayerIndex ? NULL : g_game->world->m_players[index.m_value].get();
    m_mainView->set_player(player);
    m_mapView->set_player(player);
    m_inventoryPanel->setPlayer(player);
    m_objectPanel->setPlayer(player);
    if (m_world->isWatching())
        m_watchingPlayerDrop.get()->SetChoiceByValue(index.m_value);
    onGameModeChanged(g_game->game_mode, g_game->game_mode);
    updateSelection();
    refreshAgePanel();
    if (player != NULL) {
        unsigned char culture = player->m_culture;
        int look = culture;
        if (look != m_shownCulture || m_rect.width != m_interfaceWidth) {
            m_shownCulture = look;
            m_interfaceWidth = m_rect.width;
            if (culture >= 5 || culture < 1)
                look = 1;
            switch (look) {
            case 1:
                SetBevelColors({ui::Color(0x7b, true), ui::Color(0x5b, true), ui::Color(0x49, true),
                                ui::Color(0x49, true), ui::Color(0x48, true), ui::Color(0x3a, true)});
                break;
            case 2:
                SetBevelColors({ui::Color(0x9e, true), ui::Color(0x9b, true), ui::Color(0x97, true),
                                ui::Color(0x97, true), ui::Color(0x94, true), ui::Color(0x90, true)});
                break;
            case 3:
                SetBevelColors({ui::Color(0x49, true), ui::Color(0x3a, true), ui::Color(0x2a, true),
                                ui::Color(0x2a, true), ui::Color(0x1e, true), ui::Color(0x1a, true)});
                break;
            default:
                SetBevelColors({ui::Color(0x4d, true), ui::Color(0x3e, true), ui::Color(0x2d, true),
                                ui::Color(0x2d, true), ui::Color(0x1c, true), ui::Color(0x90, true)});
                break;
            }
            m_buttonBorderShapeA = TShape::Load(String("btnbrda%d.shp", 2).cString(), 0xc61b, StoragePoint(0x12));
            m_buttonBorderShapeB = TShape::Load(String("btnbrdb%d.shp", 2).cString(), 0xc61f, StoragePoint(0x12));
            m_buttonBorderShapeC = TShape::Load(String("btnbrdc%d.shp", 2).cString(), 0xc63d, StoragePoint(0x12));
            name.Format("game_b%d.slp", (int)player->m_civilization.pointer->m_id);
            m_interfaceShape = TShape::LoadShared(name.cString(), 0, StoragePoint(0x12));
            int width;
            m_interfaceShape.pointer->shape_bounds(0, &width, &m_topBarHeight);
            m_interfaceShape.pointer->shape_bounds(1, &width, &m_bottomBarHeight);
            m_inventoryPanel->setTextColors(ui::Color(0xffffff, false), ui::Color(0, false));
            m_agePanel->set_colors(ui::Color(0xffffff, false), ui::Color(0, false));
            m_buttons[15]->SetTextColors(0, ui::Color(0xffffff, false), ui::Color(0, false));
            m_buttons[16]->SetTextColors(0, ui::Color(0xffffff, false), ui::Color(0, false));
            m_buttons[17]->SetTextColors(0, ui::Color(0xffffff, false), ui::Color(0, false));
            m_buttons[20]->SetTextColors(0, ui::Color(0xffffff, false), ui::Color(0, false));
            m_buttons[21]->SetTextColors(0, ui::Color(0xffffff, false), ui::Color(0, false));
        }
    }
    showSelectionButtons();
}

// 0x6c5cc0
void GameScreen::quitGame()
{
    g_quitRequested = 1;
    delete this;
    g_game->startGameOverSequence();
}

// 0x6c5ce0
void GameScreen::endChapterLoad()
{
    if (m_mainView != NULL)
        m_mainView->set_world(m_world);
    if (m_mapView != NULL)
        m_mapView->set_world(static_cast<World *>(g_game->world.get()));
    setShownPlayer(WorldPlayerIndexIncludingGaia(g_game->getViewedPlayer()->m_index));
    for (int i = 0; i < 10; i++)
        m_countdownClocks[i]->setMode(m_countdownClocks[i]->getMode(), m_clockPlayers[i]);
    refreshReplayControls();
    g_gatherPointFlag = g_game->world->m_particleSystem->addSpriteParticle(0xb92, 0.0f, 0.0f, 0.0f, 0, 0x13, 0, -1);
    g_game->setProgramMode(m_savedProgramMode);
}

// 0x6c5db0
// Empties one of the two lists (0 or 1).
void GameScreen::clearFoundCarriers(int which)
{
    if (which == 0) {
        for (int i = 0; i < 250; i++)
            m_idleVillagerCarriers[i] = 0;
        m_idleVillagerCarrierWriteIndex = 0;
    } else if (which == 1) {
        for (int i = 0; i < 250; i++)
            m_idleMilitaryCarriers[i] = 0;
        m_idleMilitaryCarrierWriteIndex = 0;
    }
}

// 0x6c5e00
// The top bar's buttons given their hot keys again (after the hot keys
// changed): the texts the constructor gives them, the view button 19's 0x1024
// for either of its two, and button 18's and 28's by the registry's
// options 11 and 2. Exact: button 28's call made in
// each branch (the executable pushes 0x1021 or 0x1020 where a ternary gave
// neg/sbb; boolscan).
void GameScreen::refreshHotKeys()
{
    setButtonTextAndHotKey(m_buttons[27], 0, 0xa8, 0, g_game->getStringText(0x1031), 0);
    setButtonTextAndHotKey(m_buttons[15], 0, 0xd, 0, g_game->getStringText(0x1011), 0);
    setButtonTextAndHotKey(m_buttons[16], 0, 0xe, 0, g_game->getStringText(0x1012), 0);
    setButtonTextAndHotKey(m_buttons[17], 0, 0xf, 0, g_game->getStringText(0x1013), 0);
    setButtonTextAndHotKey(m_buttons[20], 0, 0x95, 0, g_game->getStringText(0x9ca5), 0);
    setButtonTextAndHotKey(m_buttons[19], 0, 0x18, 0, g_game->getStringText(0x1024), 0);
    setButtonTextAndHotKey(m_buttons[22], 0, 0x28, 0, g_game->getStringText(0x9c72), 0);
    setButtonTextAndHotKey(m_buttons[23], 0, 0x29, 0, g_game->getStringText(0x9c73), 0);
    setButtonTextAndHotKey(m_buttons[24], 0, 0x2a, 0, g_game->getStringText(0x9c75), 0);
    setButtonTextAndHotKey(m_buttons[25], 0, 0xa1, 0, g_game->getStringText(0x9cac), 0);
    setButtonTextAndHotKey(m_buttons[26], 0, 0x32, 0, g_game->getStringText(0x102c), 0);
    if (g_registryOptions->getNumberOption(11) != 0)
        setButtonTextAndHotKey(m_buttons[18], 0, 0xa2, 0, g_game->getStringText(0x9cae), 0);
    else
        setButtonTextAndHotKey(m_buttons[18], 0, 0x15, 0, g_game->getStringText(0x9cad), 0);
    if (g_registryOptions->getNumberOption(2) != 0)
        setButtonTextAndHotKey(m_buttons[28], 0, 0xa6, 0, g_game->getStringText(0x1021), 0);
    else
        setButtonTextAndHotKey(m_buttons[28], 0, 0xa6, 0, g_game->getStringText(0x1020), 0);
}

// 0x6c6040
void GameScreen::clearCommandButtons()
{
    for (int i = 0; i < 15; i++) {
        m_buttons[i]->m_hasCommand = 0;
        m_buttons[i]->set_enabled(true);
        m_buttons[i]->m_rightButtonEnabled = false;
        m_buttons[i]->m_type = 1;
        m_buttons[i]->m_drawStyle = 0;
        m_buttons[i]->m_shape = m_gameButtonShape.pointer;
        m_buttons[i]->setText2(NULL);
        m_buttons[i]->set_game_sound(1);
        m_buttons[i]->set_state(0);
    }
    m_sellLabel->set_visible(0);
    m_buyLabel->set_visible(0);
    m_needsRedraw = 1;
}

// 0x6c60e0
void GameScreen::FUN_006c60e0()
{
    unk_0xd7a = 0;
    refreshCommandButtons();
}

// 0x6c60f0
// The countdown clocks: one for each countdown a player has (4), and for
// each of its two times that one of the players before it may see (5, 6:
// not when an earlier player with the flag at +0xf8 is no one's ally of it),
// ten at most; the clocks left over show nothing. In a game of the kind 2,
// the first clock shows its own (3).
void GameScreen::refreshCountdownClocks()
{
    if (m_world->m_victoryType == 2) {
        m_countdownClocks[0]->setMode(3, 0);
        return;
    }
    if (m_world->m_victoryType != 0)
        return;
    int shown = 0;
    TRIBE_Panel_Time **clock = m_countdownClocks;
    for (unsigned int i = 1; i < (unsigned int)(m_world->m_players.end() - m_world->m_players.begin()); i++) {
        int countdown;
        g_game->getCountdown(WorldPlayerIndexIncludingGaia(i), &countdown);
        if (countdown > 0) {
            shown++;
            (*clock++)->setMode(4, i);
            if (shown > 9)
                break;
        }
        WorldPlayer *player = m_world->m_players[i].get();
        if (player->m_artifactHeldTime != -1.0f) {
            if (player->m_alliedVictory) {
                for (unsigned int j = 1; j < i; j++) {
                    if (!m_world->m_players[i]->getRelation(WorldPlayerIndexIncludingGaia(j)) &&
                        !m_world->m_players[j]->getRelation(WorldPlayerIndexIncludingGaia(i)) && m_world->m_players[j]->m_alliedVictory)
                        goto second;
                }
            }
            shown++;
            (*clock++)->setMode(5, i);
            if (shown > 9)
                break;
        }
    second:
        player = m_world->m_players[i].get();
        if (player->m_ruinHeldTime != -1.0f) {
            if (player->m_alliedVictory) {
                for (unsigned int j = 1; j < i; j++) {
                    if (!m_world->m_players[i]->getRelation(WorldPlayerIndexIncludingGaia(j)) &&
                        !m_world->m_players[j]->getRelation(WorldPlayerIndexIncludingGaia(i)) && m_world->m_players[j]->m_alliedVictory)
                        goto next;
                }
            }
            shown++;
            (*clock++)->setMode(6, i);
            if (shown > 9)
                break;
        }
    next:;
    }
    if (shown < 10) {
        for (int i = shown; i < 10; i++)
            m_countdownClocks[i]->setMode(0, 0);
    }
}

// 0x6c6380
void GameScreen::clearMessage()
{
    m_messagePanels[0]->clear();
}

// 0x6c6390
// The help under the mouse reset (+0xd90 to +0xda0, 0xaae124, 0xaae128).
void GameScreen::resetHelp()
{
    m_helpMouseX = -1;
    m_helpMouseY = -1;
    m_helpRestStartTime = 0;
    m_helpPanel = 0;
    g_forceHelpUpdate = 1;
    DAT_00aae124 = -1;
    DAT_00aae128 = -1;
}

// 0x6c63e0
void GameScreen::refreshScores()
{
    if (m_world->m_scoreDisplayOn) {
        switch (m_mapView->getMode()) {
        case 0:
            showPlayerScores();
            return;
        case 1:
            showMilitaryCounts();
            return;
        case 2:
            showUnitCounts();
            return;
        }
    }
}

// 0x6c6430
void GameScreen::resignGame()
{
    m_hasResigned = 1;
    g_game->getViewedPlayer()->sendResign(g_commHandler->getLocalPlayerNumber(), 0);
}

// 0x6c6470
void GameScreen::restartGame()
{
    delete this;
    g_game->restartGame();
}

// 0x6c6490
// The commands' buttons for what the player shown has selected (kept at
// +0xd5c): by the kind of panel at +0x1288 (0 when nothing is selected);
// another kind gets the gather point's placement buttons (game mode
// 0x6f) or the general ones.
void GameScreen::refreshCommandButtons()
{
    m_selectedObject = PLAYER->m_selectedObject;
    if (m_selectedObject == NULL)
        m_commandButtonsKind = 0;
    switch (m_commandButtonsKind) {
    case 0:
        showNoSelectionButtons();
        break;
    case 3:
        showEconomicBuildings();
        break;
    case 4:
        showMilitaryBuildings();
        break;
    case 5:
        showFormationButtons();
        break;
    case 10:
        showBuildingButtons();
        break;
    case 17:
        showDeleteButtons();
        break;
    default:
        if (g_game->game_mode == 0x6f)
            showPlacementButtons();
        else
            showSelectionButtons();
        break;
    }
}

// 0x6c6550
// The chat's panels scrolled a page (the commands 0x1f, back with -1, and
// 0x20, on with 1): every panel emptied, then filled with the lines before
// the oldest one shown (+0x12a4), from the last panel up, or after the
// newest shown (+0x12a8), from the first down; each line word-wrapped in
// the panel at +0xc60 and taking as many panels as it has rows. A line
// number past either end goes round when the chat's lines went round once
// (else the page ends there). A new line (+0x1290) or +0x12ac starts from
// the newest line again.
// 0.980: the vector of colours a temporary whose
// address is passed (TEMPORARY_ADDRESS), zeroed with three stores as in the
// executable (a named local gets one more 8-byte store). Left: locals in
// other slots, layout only.
void GameScreen::scrollChat(int step)
{
    unsigned char color;
    unsigned char background;
    char buffer[0x200];
    g_chat->GetLineCount();
    int maxLines = g_chat->GetMaxLines();
    if (m_hasNewChatLine != 0) {
        m_hasNewChatLine = 0;
        m_chatScrollTopLine = m_lastChatLine;
        m_chatScrollBottomLine = m_lastChatLine;
    }
    if (m_resetChatScroll) {
        m_chatScrollTopLine = m_lastChatLine;
        m_chatScrollBottomLine = m_lastChatLine;
        m_resetChatScroll = false;
    }
    for (int i = 0; i < m_chatPanelCount; i++) {
        formatText(buffer, "");
        m_chatPanels[m_chatPanelCount - i - 1]->show_message(3, buffer, 0xff, 0, NULL, -1, NULL, -1);
        m_chatPanels[m_chatPanelCount - i - 1]->m_shownTime = 0;
    }
    if (step < 0) {
        int line = m_chatScrollTopLine;
        m_chatScrollBottomLine = line;
        for (int panel = m_chatPanelCount - 1; panel >= 0; panel--, line--) {
            if (line < 0) {
                if (!g_chat->hasWrapped())
                    break;
                line += maxLines;
            }
            char *lineText = g_chat->GetLine(line);
            if (lineText != NULL) {
                char *text = buffer;
                m_chatScrollTopLine = line;
                CopyText(text, 0x200, lineText);
                chatLineColors(&text, &color, &background);
                m_chatWordWrapPanel->remove_all_lines();
                m_chatWordWrapPanel->wrap_text(text, TEMPORARY_ADDRESS(std::vector<TextFontChange>()), 0);
                for (int row = (int)m_chatWordWrapPanel->m_lines.size() - 1; row >= 0; row--) {
                    if (panel < 0)
                        break;
                    m_chatPanels[panel]->show_message(3, m_chatWordWrapPanel->get_line_text(row, 0), color,
                                                      background, NULL, -1, NULL, -1);
                    panel--;
                }
                panel++;
            }
        }
    } else {
        int line = m_chatScrollBottomLine;
        m_chatScrollTopLine = line;
        for (int panel = 0; panel < m_chatPanelCount; panel++, line++) {
            if (line >= maxLines) {
                if (!g_chat->hasWrapped())
                    break;
                line -= maxLines;
            }
            char *lineText = g_chat->GetLine(line);
            if (lineText != NULL) {
                char *text = buffer;
                m_chatScrollBottomLine = line;
                CopyText(text, 0x200, lineText);
                chatLineColors(&text, &color, &background);
                m_chatWordWrapPanel->remove_all_lines();
                m_chatWordWrapPanel->wrap_text(text, TEMPORARY_ADDRESS(std::vector<TextFontChange>()), 0);
                int rows = (int)m_chatWordWrapPanel->m_lines.size();
                for (int row = 0; row < rows; row++) {
                    if (panel >= m_chatPanelCount)
                        break;
                    m_chatPanels[panel]->show_message(3, m_chatWordWrapPanel->get_line_text(row, 0), color,
                                                      background, NULL, -1, NULL, -1);
                    panel++;
                }
                panel--;
            }
        }
    }
}

// 0x6c6a40
// The viewed player's military by kind (the map view's +0x1ac 1): the
// finished objects of seven lists of masters, a line for each list with
// some (texts 0x5023 to 0x502a, not 0x5027), upwards from the last panel;
// the panels above are hidden. In the seventh player's colours and font
// 11. TODO(decomp): the viewed player is asked for and not used, as the
// executable does.
void GameScreen::showMilitaryCounts()
{
    ui::Color color = g_uiPlayerColors[6].m_normal;
    ui::Color background = g_uiPlayerColors[6].m_outline;
    std::vector<unsigned int> uniqueUnits = {0x1c0, 0x28,  0x149, 0x11a, 0x27e, 0x27c, 0x14a, 0x1a8, 0x239, 0x278,
                                    0x28c, 0x1ae, 0x275, 0x288, 0x2be, 0x27a, 0x2a8, 0x2a6, 0x286, 0x26,
                                    0x25,  0x222, 0xef,  0x11b, 0x229, 0x22c, 0x22e, 0x1b9, 0x2f3, 0x2f5,
                                    0x376, 0x377, 0x36c, 0x36e, 0xcf,  0x365, 0x367, 0x46c, 0x46e};
    std::vector<unsigned int> siegeUnits = {0x24,  0x23,  0x1a6, 0x28a, 0x284, 0x118, 0x226, 0x224, 0x24c, 0x2aa, 0x2ab, 0x2a,
                                   0x1df, 0x14b, 0x117, 0x21e, 0x1b8, 0x2c2, 0x3e9, 0x3eb, 0x451, 0x460, 0x462};
    std::vector<unsigned int> archers = {0x1ec, 0x1ed, 4,     0x18,  0x49,  0x2ae, 0x282, 6,     8,     0x22f, 0x212, 7,
                                5,     0x2e,  0x22d, 0x2fb, 0x2fd, 0x362, 0x364, 0xb9,  0x469, 0x46b, 0x483};
    std::vector<unsigned int> cavalry = {0x27,  0xb,   0x231, 0x2ba, 0x1da, 0x303, 0x305, 0x33b, 0x33d,
                                0x369, 0x36b, 0x3f2, 0x3f4, 0x3ef, 0x3f1, 0x466, 0x468};
    std::vector<unsigned int> infantry = {0x5e,  0x2b4, 0x2b6, 0x29,  0x2f7, 0x237, 0x280, 0x1ac, 0x2c0, 0x1d9, 0x4c,
                                 0x1b0, 700,   299,   0x166, 0x5d,  0x123, 0x4a,  0x4b,  0x119, 0x4d,  0x19,
                                 0x22b, 0x2f9, 0x230, 0x213, 0x22a, 0x216, 0xe8,  0x167, 0x2f1, 0x2f0, 0x2ef,
                                 0x2d5, 0x2d6, 0x36f, 0x371, 0x372, 0x3f5, 0x3f7, 0x3f8, 0x3fa, 0x463, 0x465};
    std::vector<unsigned int> ships = {0x1a4, 0x2b3, 0x210, 0x211, 0x15,  0x214, 0xfa,  0x20f, 0x21b,
                              0x215, 0x1ba, 0x221, 0x33f, 0x340, 0x3ec, 0x3ee, 0x450, 0x44f};
    std::vector<unsigned int> monks = {0x7d, 0x11e, 0x307};

    g_game->getViewedPlayer();
    const ui::Font *font = g_fontManager->GetFont(11);
    for (int k = 0; k < 15; k++)
        m_scorePanels[k].get()->set_visible(0);

    char text[0x200];
    int lines = 0;
    int count = countFinished(infantry);
    if (count > 0) {
        lines++;
        formatText(text, g_game->getStringText(0x5023), count);
        m_scorePanels[15 - lines].get()->show_line(5, text, color, background, font, NULL, 0, NULL, 0);
        m_scorePanels[15 - lines].get()->set_visible(1);
    }
    count = countFinished(archers);
    if (count > 0) {
        lines++;
        formatText(text, g_game->getStringText(0x5024), count);
        m_scorePanels[15 - lines].get()->show_line(5, text, color, background, font, NULL, 0, NULL, 0);
        m_scorePanels[15 - lines].get()->set_visible(1);
    }
    count = countFinished(siegeUnits);
    if (count > 0) {
        lines++;
        formatText(text, g_game->getStringText(0x5025), count);
        m_scorePanels[15 - lines].get()->show_line(5, text, color, background, font, NULL, 0, NULL, 0);
        m_scorePanels[15 - lines].get()->set_visible(1);
    }
    count = countFinished(ships);
    if (count > 0) {
        lines++;
        formatText(text, g_game->getStringText(0x5026), count);
        m_scorePanels[15 - lines].get()->show_line(5, text, color, background, font, NULL, 0, NULL, 0);
        m_scorePanels[15 - lines].get()->set_visible(1);
    }
    count = countFinished(cavalry);
    if (count > 0) {
        lines++;
        formatText(text, g_game->getStringText(0x5028), count);
        m_scorePanels[15 - lines].get()->show_line(5, text, color, background, font, NULL, 0, NULL, 0);
        m_scorePanels[15 - lines].get()->set_visible(1);
    }
    count = countFinished(uniqueUnits);
    if (count > 0) {
        lines++;
        formatText(text, g_game->getStringText(0x5029), count);
        m_scorePanels[15 - lines].get()->show_line(5, text, color, background, font, NULL, 0, NULL, 0);
        m_scorePanels[15 - lines].get()->set_visible(1);
    }
    count = countFinished(monks);
    if (count > 0) {
        lines++;
        formatText(text, g_game->getStringText(0x502a), count);
        m_scorePanels[15 - lines].get()->show_line(5, text, color, background, font, NULL, 0, NULL, 0);
        m_scorePanels[15 - lines].get()->set_visible(1);
    }
    for (int k = 0; k < 15 - lines; k++)
        m_scorePanels[k].get()->set_visible(0);
}

// 0x6c7aa0
// The scores by player (the map view's +0x1ac 0): a line for each world
// player that plays (the host's comm player for one played by several),
// with the mean score of its team while a treaty is on or it has +0xf8 set,
// sorted by team score; in a multiplayer game (the options' +0x408 is 1) the comm
// players' turn rates and latencies give two icons of the misc shape. The
// lines take the last of the 15 panels; the first panels are hidden.
// TODO(decomp): a new entry's team is always 0 when it is tested, and the
// lowest turn rate of the humans (`slowest`) is worked out and not used:
// both as the executable has them.
// 0.75: the frame only (0.89 with the frame's offsets set aside): the calls,
// their arguments, the tests and the stores match in order; the locals and
// spill slots lie elsewhere, and this build points at an entry's start
// where the executable points at its team (two attempts).
// The loop hiding the first panels counts with an unsigned index
// (hidden is 15 less the lines, never negative): 0.750;
// the font fetched by a call per branch (0.753). The latency's
// frame stored 0x14 first and replaced at or under 400, the executable's
// branch (0.757).
// The players' count and the comm players' size
// read once (0.768; both bounds are local copies).
// `count` declared before the entries, and a line's
// `out` and `rateShape` at the top of the loop's body: their slots follow
// (0.876; the frame note above is mostly that).
void GameScreen::showPlayerScores()
{
    int count = 0;
    ScoreEntry entries[8];
    int teams = 0;
    CommPlayerIndexExcludingGaia players = g_commPlayers.getPlayerCount();
    int done = 0;
    ScoreEntry *entry = entries;
    for (unsigned int i = 0, iCount = players.m_value; i < iCount; i++) {
        CommPlayer *commPlayer = &g_commPlayers.m_players.m_items[i];
        if (!commPlayer->hasWorldPlace())
            continue;
        WorldPlayerIndexIncludingGaia index = commPlayer->getWorldPlayerIndex();
        WorldPlayer *player = m_world->m_players[index.m_value].get();
        if (!player->isPlaying())
            continue;
        int found;
        for (found = 0; found < count; found++) {
            if (index.m_value == entries[found].m_worldPlayer)
                break;
        }
        if (found < count) {
            if (commPlayer->isHost())
                entries[found].m_commPlayer = i + 1;
            continue;
        }
        count++;
        if (entry->m_team == 0)
            entry->m_team = ++teams;
        entry->m_commPlayer = i + 1;
        entry->m_worldPlayer = index.m_value;
        entry->m_score = entry->m_teamScore = player->m_victoryConditions->getScore();
        int members = 1;
        if (m_world->isTreatyOn() || m_world->m_players[index.m_value]->m_alliedVictory) {
            bool teamFound = false;
            for (unsigned int other = 1; other < m_world->m_players.size(); other++) {
                if (index.m_value == other)
                    continue;
                WorldPlayer *ally = m_world->m_players[other].get();
                if (m_world->areAllies(index, WorldPlayerIndexIncludingGaia(other))
                    && (m_world->isTreatyOn() || ally->m_alliedVictory)) {
                    entry->m_teamScore += ally->m_victoryConditions->getScore();
                    members++;
                    if (!teamFound) {
                        for (int k = 0; k < done; k++) {
                            if (other == entries[k].m_worldPlayer) {
                                teamFound = true;
                                entry->m_team = entries[k].m_team;
                            }
                        }
                    }
                }
            }
        }
        done++;
        entry->m_teamScore /= members;
        entry++;
    }
    qsort(entries, count, sizeof(ScoreEntry), compareScoreEntries);

    if (g_game->getGameOptions().pointer->mMultiPlayerKind == 1) {
        unsigned int slowest = 11;
        for (int k = 0; k < 8; k++) {
            if (g_nullWorldPlayerIndex.m_value != entries[k].m_worldPlayer && g_nullCommPlayerIndexIncludingGaia.m_value != entries[k].m_commPlayer
                && g_commHandler->getPlayer(CommPlayerIndexIncludingGaia(entries[k].m_commPlayer))->isHuman()) {
                unsigned int rate = g_commHandler->m_speed->m_reportedSpeeds[entries[k].m_commPlayer];
                unsigned int value;
                if (rate > 999)
                    value = 1;
                else if (rate < 10)
                    value = 100;
                else
                    value = 1000 / rate;
                if (value < slowest)
                    slowest = value;
            }
        }
    }

    char wonderText[0x20];
    char relicText[0x20];
    get_string(0xc22, wonderText, 0x1e);
    get_string(0xc23, relicText, 0x1e);
    int hidden = 15 - count;
    Handle<TMessagePanel> *linePanels = &m_scorePanels[hidden];
    for (int k = 0; k < count; k++) {
        TShape *rateShape = NULL;
        bool out = false;
        TMessagePanel *panel = m_scorePanels[k].get();
        if (panel == NULL)
            break;
        ScoreEntry *line = &entries[k];
        if (line->m_worldPlayer == 0) {
            panel->set_visible(0);
            continue;
        }
        WorldPlayer *player = m_world->m_players[line->m_worldPlayer].get();
        CommPlayer *commPlayer = g_commHandler->getPlayer(CommPlayerIndexIncludingGaia(line->m_commPlayer));
        String name(commPlayer->getWorldPlayer()->getName(0).cString());
        if (commPlayer->isHost())
            name = String("*") + name;
        char ageText[0x28];
        g_game->get_string(PlayerTechTree::getAgeNameId(player->m_techTree->getAge()), ageText, 0x28);
        char text[0x200];
        if (showsRelics(line->m_worldPlayer)) {
            if (wonderCount(line->m_worldPlayer) != 0)
                formatText(text, "%s%s %s: %d/%d (%s)", wonderText, relicText, name.cString(), line->m_score,
                           line->m_teamScore, ageText);
            else
                formatText(text, "%s %s: %d/%d (%s)", relicText, name.cString(), line->m_score, line->m_teamScore,
                           ageText);
        } else {
            if (wonderCount(line->m_worldPlayer) != 0)
                formatText(text, "%s %s: %d/%d (%s)", wonderText, name.cString(), line->m_score, line->m_teamScore,
                           ageText);
            else
                formatText(text, "%s: %d/%d (%s)", name.cString(), line->m_score, line->m_teamScore, ageText);
        }
        const ColorPlayerSet &colors = g_uiPlayerColors[m_world->m_players[line->m_worldPlayer]->m_displayColor->m_statisticsText];
        ui::Color color = colors.m_normal;
        ui::Color background = colors.m_outline;
        std::shared_ptr<WorldPlayer> worldPlayer = m_world->m_players[line->m_worldPlayer];
        if (worldPlayer->m_gameStatus == 2) {
            out = true;
        } else if (g_game->getGameOptions().pointer->mMultiPlayerKind == 1) {
            std::vector<CommPlayer *> commPlayers = worldPlayer->getCommPlayers();
            unsigned int gone = 0;
            for (unsigned int j = 0, jCount = commPlayers.size(); j < jCount; j++) {
                CommPlayer *each = commPlayers[j];
                if (each != NULL) {
                    int humanity = each->getHumanity();
                    if ((humanity != 2 && humanity != 4) || g_game->player_resigned[each->getIndexIncludingGaia().m_value])
                        gone++;
                }
                if (gone == commPlayers.size())
                    out = true;
            }
        }
        ui::Font *font;
        if (out)
            font = g_fontManager->GetFont(8);
        else
            font = g_fontManager->GetFont(11);
        TShape *latencyShape = NULL;
        int latencyFrame = 0;
        int rateFrame = 0;
        if (g_game->getGameOptions().pointer->mMultiPlayerKind == 1 && commPlayer->m_channel.pointer != NULL) {
            unsigned int latency = commPlayer->getLatency();
            unsigned int rate = g_commHandler->m_speed->m_reportedSpeeds[line->m_commPlayer];
            if (rate < 1)
                rate = 1;
            unsigned int turns = 1000 / rate;
            if (turns < (unsigned int)(g_fpsControl->m_ticksPerSecond * 0.5)) {
                rateShape = m_miscShape.pointer;
                rateFrame = 0x11;
            }
            if (latency <= 200) {
                latencyFrame = 0x12;
            } else {
                latencyShape = m_miscShape.pointer;
                latencyFrame = 0x14;
                if (latency <= 400)
                    latencyFrame = 0x13;
            }
        }
        TMessagePanel *linePanel = linePanels->get();
        linePanel->show_line(5, text, color, background, font, latencyShape, latencyFrame, rateShape, rateFrame);
        linePanels++;
    }
    for (unsigned int k = 0; k < hidden; k++) {
        if (TMessagePanel *panel = m_scorePanels[k].get())
            panel->set_visible(0);
    }
    for (int k = hidden; k < 15; k++) {
        if (TMessagePanel *panel = m_scorePanels[k].get())
            panel->set_visible(1);
    }
}

// 0x6c89b0
// The viewed player's units by what they do (the map view's +0x1ac 2): with
// a market built by the player shown, the market's prices of food, wood
// and stone (to buy, to sell; texts 0x5014 to 0x5016) on the last three
// panels; then a line for each kind of unit there is (texts 0x5017 to
// 0x5022, 0x502b and 0x502c), upwards; the panels above are hidden. All in
// the seventh player's colours and font 11. The count of 0x5018 is never
// raised. The executable clears the counts inline (xmm stores) where
// `= {}` calls memset; a loop clears them inline but moves the table in the
// frame (0.853): kept as `= {}`.
void GameScreen::showUnitCounts()
{
    ui::Color color = g_uiPlayerColors[6].m_normal;
    ui::Color background = g_uiPlayerColors[6].m_outline;
    int counts[14] = {};
    int lines = 0;
    const char *format = NULL;
    WorldPlayer *player = g_game->getViewedPlayer();
    const ui::Font *font = g_fontManager->GetFont(11);
    RGE_Static_Object **objects = player->m_objects->m_list;
    int count = player->m_objects->m_count;
    for (int i = 0; i < count; i++) {
        RGE_Static_Object *object = objects[i];
        switch (object->m_master->m_objectClass) {
        case 2:
        case 0x13:
            counts[12]++;
            break;
        case 4:
            if (object->isIdle()) {
                counts[9]++;
                break;
            }
            switch (object->m_master->m_id) {
            case 0x38:
            case 0x39:
                counts[10]++;
                break;
            case 0x76:
            case 0xd4:
                counts[8]++;
                break;
            case 0x78:
            case 0x162:
                counts[5]++;
                break;
            case 0x7a:
            case 0xd8:
                counts[4]++;
                break;
            case 0x7b:
            case 0xda:
                counts[3]++;
                break;
            case 0x7c:
            case 0xdc:
            case 0x243:
            case 0x245:
                counts[2]++;
                break;
            case 0x9c:
            case 0xde:
                counts[7]++;
                break;
            case 0xd6:
            case 0x103:
                counts[6]++;
                break;
            case 0x24e:
            case 0x250:
                counts[11]++;
                break;
            }
            break;
        case 0x15:
            if (object->isIdle())
                counts[0]++;
            else
                counts[13]++;
            break;
        }
    }
    char text[0x200];
    WorldPlayer *shown = m_world->getViewPlayer();
    if (shown->m_finishedMasterCounts[0x54] > 0) {
        int buy = player->getMarketPrice(1, 1);
        int sell = player->getMarketPrice(1, 2);
        formatText(text, g_game->getStringText(0x5014), buy, sell);
        m_scorePanels[14].get()->show_line(5, text, color, background, font, NULL, 0, NULL, 0);
        m_scorePanels[14].get()->set_visible(1);
        buy = player->getMarketPrice(0, 1);
        sell = player->getMarketPrice(0, 2);
        formatText(text, g_game->getStringText(0x5015), buy, sell);
        m_scorePanels[13].get()->show_line(5, text, color, background, font, NULL, 0, NULL, 0);
        m_scorePanels[13].get()->set_visible(1);
        buy = player->getMarketPrice(2, 1);
        sell = player->getMarketPrice(2, 2);
        lines = 3;
        formatText(text, g_game->getStringText(0x5016), buy, sell);
        m_scorePanels[12].get()->show_line(5, text, color, background, font, NULL, 0, NULL, 0);
        m_scorePanels[12].get()->set_visible(1);
    }
    for (int kind = 0; kind < 14; kind++) {
        if (counts[kind] < 1)
            continue;
        switch (kind) {
        case 0:
            format = g_game->getStringText(0x5017);
            break;
        case 1:
            format = g_game->getStringText(0x5018);
            break;
        case 2:
            format = g_game->getStringText(0x5019);
            break;
        case 3:
            format = g_game->getStringText(0x501a);
            break;
        case 4:
            format = g_game->getStringText(0x501b);
            break;
        case 5:
            format = g_game->getStringText(0x501c);
            break;
        case 6:
            format = g_game->getStringText(0x501d);
            break;
        case 7:
            format = g_game->getStringText(0x501e);
            break;
        case 8:
            format = g_game->getStringText(0x501f);
            break;
        case 9:
            format = g_game->getStringText(0x5020);
            break;
        case 10:
            format = g_game->getStringText(0x5021);
            break;
        case 11:
            format = g_game->getStringText(0x5022);
            break;
        case 12:
            format = g_game->getStringText(0x502b);
            break;
        case 13:
            format = g_game->getStringText(0x502c);
            break;
        }
        formatText(text, format, counts[kind]);
        lines++;
        m_scorePanels[15 - lines].get()->show_line(5, text, color, background, font, NULL, 0, NULL, 0);
        m_scorePanels[15 - lines].get()->set_visible(1);
    }
    for (int k = 0; k < 15 - lines; k++)
        m_scorePanels[k].get()->set_visible(0);
}

// 0x6bfc10
void GameScreen::addChatNotice(const char *text, int unk)
{
    g_chat->addMessage(NULL, text, g_nullCommPlayerIndexIncludingGaia, unk, 0, 1);
}

// 0x6c9170
// The scores' order (qsort): by the team's score, the team, the player's
// score, then the player's place in the world, the greater first. The two
// entries compared are kept (0xaf3ec4, 0xaf3ec8).
int compareScoreEntries(const void *first, const void *second)
{
    const ScoreEntry *b = static_cast<const ScoreEntry *>(second);
    const ScoreEntry *a = static_cast<const ScoreEntry *>(first);
    g_lastScoreCompareSecond = b;
    g_lastScoreCompareFirst = a;
    if (b->m_teamScore > a->m_teamScore)
        return 1;
    if (b->m_teamScore < a->m_teamScore)
        return -1;
    if (b->m_team > a->m_team)
        return 1;
    if (b->m_team < a->m_team)
        return -1;
    if (b->m_score > a->m_score)
        return 1;
    if (b->m_score < a->m_score)
        return -1;
    if (b->m_worldPlayer > a->m_worldPlayer)
        return 1;
    if (b->m_worldPlayer < a->m_worldPlayer)
        return -1;
    return 0;
}

// 0x6c91d0
void WatchingViewOptions::setFogState(int state)
{
    if (state != 0) {
        if (m_visibilityMode != 3)
            m_fogState = state;
    } else {
        m_fogState = 0;
    }
}

// 0x6c9200
// The button takes the command (+0x720), told disabled by `disabled`
// (+0x724, and its enabled state); when its notification or frame changed:
// its face (1 for the notifications 0x7f to 0x82 and 0x19 to 0x1b, 3 for 0x83
// to 0x86), its text and hot key (the hot key's text, `hotKey` or
// `hotKeyText`; `command`), the frame of the shape, the notification in
// both states, +0x618, the help text, shown, and the help asked for again
// when the pointer is over it.
// TODO(decomp): the help's text is LocalizedString::GetText's logic
// inlined (the executable keeps that function out of line elsewhere).
// The face and the hot key's text each picked by a call per
// branch (lever u: the executable pushes a value per branch before one
// call): 0.982.
short GameScreen::setCommandButton(TShape *shape, short slot, short frame, int notificationId, int notificationValue, LocalizedString help,
                               int helpId, int command, int colorTable, const char *name, const char *nameWithCost, int disabled)
{
    TRIBE_Panel_Button *button = m_buttons[slot];
    button->m_hasCommand = 1;
    button->m_alternateNotifyId = 0;
    button->m_alternateNotifyValue = 0;
    if (button->m_commandDisabled != disabled)
        button->m_commandDisabled = disabled;
    if ((button->m_enabled == false) != (disabled != 0))
        button->set_enabled(disabled == 0);
    button->m_type = 1;
    if (button->m_states[button->m_state].notifyId != notificationId || button->m_states[button->m_state].notifyValue != notificationValue
        || button->m_states[0].frame != frame) {
        if ((unsigned int)(notificationId - 0x7f) <= 3)
            button->setNumberMode(1);
        else if ((unsigned int)(notificationId - 0x83) <= 3)
            button->setNumberMode(3);
        else if ((unsigned int)(notificationId - 0x19) <= 2)
            button->setNumberMode(1);
        else
            button->setNumberMode(0);
        button->release_button();
        if (nameWithCost != NULL)
            setButtonTextAndHotKey(button, 0x66, notificationId, notificationValue, nameWithCost, command);
        else
            setButtonTextAndHotKey(button, 0x66, notificationId, notificationValue, name, command);
        button->set_picture(0, shape, frame);
        button->set_notify_info(0, notificationId, notificationValue);
        button->set_notify_info(1, notificationId, notificationValue);
        button->m_colorTable = colorTable;
        const char *text;
        if (!help.m_isLocalized) {
            text = help.m_keyOrText.cString();
        } else if (help.m_id != -2) {
            text = StyledPanel::GetString(help.m_id);
        } else if (help.m_keyOrText.Length() == 0) {
            text = "";
        } else {
            const char *found = g_localization->GetString(help.m_keyOrText.cString());
            text = found != NULL ? found : "";
        }
        button->set_help_info(PanelHelp(text, helpId));
        button->setFace(0x24);
        button->set_visible(1);
        if (button->is_inside(m_helpMouseX, m_helpMouseY, true))
            resetHelp();
    }
    return slot;
}

// 0x6c9470
// The button's text: its hot key's text (or else the game's text of the
// notification), followed by the key the hot keys give the command when they
// give one; and that key, with its shift, control and alt, as the button's.
void GameScreen::setButtonTextAndHotKey(TRIBE_Panel_Button *button, int type, int id, int id2, const char *hotKey, int command)
{
    char text[256];
    char key[256];
    char format[256];
    char keyText[512];
    char label[512];
    button->m_hotKeyCommand = command;
    if (hotKey != NULL && hotKey[0] != '\0')
        CopyText(text, hotKey);
    else
        g_game->getTypedStringWithValue(type, id, id2, text, 256);
    unsigned int keys = getCommandHotKey(command, id, key);
    unsigned int control = keys & 0x40000000;
    unsigned int shift = keys & 0x10000000;
    unsigned int virtualKey = keys & 0xff;
    unsigned int alt = keys & 0x20000000;
    const char *shown;
    if (key[0] == '\0') {
        shown = text;
    } else {
        get_string(0x4d13, format, 256);
        formatText(keyText, format, key);
        formatText(label, "%s %s", text, keyText);
        shown = label;
    }
    button->setText(shown);
    button->m_hotKey = virtualKey;
    button->m_hotKeyShift = shift != 0;
    button->m_hotKeyControl = control != 0;
    button->m_hotKeyAlt = alt != 0;
}

// 0x6c9650
void GameScreen::FUN_006c9650(char unk1, char unk2)
{
    unk_0x12c2 = unk1;
    unk_0x12c1 = unk2;
}

// 0x6c9670
// The diplomacy button's flash (+0x1270) on or off; off, the button's face
// back to 0.
void GameScreen::setDiplomacyFlash(bool flash)
{
    if (m_isDiplomacyFlashing != flash) {
        m_isDiplomacyFlashing = flash;
        m_diplomacyFlashTime = 0;
        if (!flash)
            m_buttons[16]->setFace(0);
    }
}

// 0x6c96b0
// The controls of a recorded game: shown while one is replayed (the
// world's 0x72ee00), the speed's and chapters' while 0x72edd0. While one is, they
// are brought to the top and laid out along the screen's bottom; the fog of
// war button's state goes to the map's fog and visibility
// (0x6bca80, 0x6bf490: when a change does not take, the button goes back); the
// watching player's list is filled with the world's players; then the
// buttons of the view lock, the demo loop, the speed and the chapters.
void GameScreen::refreshReplayControls()
{
    int replaying = m_world->isWatching();
    int controls = m_world->isInReplay();
    m_watchingPlayerDrop.get()->set_visible(replaying);
    m_viewlockTitle->set_visible(replaying);
    m_fogOfWarTitle->set_visible(replaying);
    m_viewlockButton->set_visible(replaying);
    m_fogOfWarButton->set_visible(replaying);
    m_demoloopTitle->set_visible(controls);
    m_demoloopButton->set_visible(controls);
    m_pauseButton->set_visible(controls);
    m_restartButton->set_visible(controls);
    m_speedupButton->set_visible(controls);
    m_extraSpeedupButton->set_visible(controls);
    m_slowdownButton->set_visible(controls);
    m_defaultSpeedButton->set_visible(controls);
    m_prevChapterButton->set_visible(controls);
    m_nextChapterButton->set_visible(controls);
    if (!replaying)
        return;
    m_viewlockTitle->move_to_top();
    m_fogOfWarTitle->move_to_top();
    m_demoloopTitle->move_to_top();
    m_watchingPlayerDrop.get()->move_to_top();
    m_viewlockButton->move_to_top();
    m_fogOfWarButton->move_to_top();
    m_demoloopButton->move_to_top();
    m_pauseButton->move_to_top();
    m_restartButton->move_to_top();
    m_speedupButton->move_to_top();
    m_extraSpeedupButton->move_to_top();
    m_slowdownButton->move_to_top();
    m_defaultSpeedButton->move_to_top();
    m_prevChapterButton->move_to_top();
    m_nextChapterButton->move_to_top();
    int height = m_rect.height;
    m_watchingPlayerDrop.get()->set_fixed_position(ui::Rect(0x28, height - 0x8d, 0xc4, 0x14));
    m_viewlockTitle->set_fixed_position(ui::Rect(0x3c, height - 0x75, 0xc9, 0x14));
    m_fogOfWarTitle->set_fixed_position(ui::Rect(0x3c, height - 0x61, 0xc9, 0x14));
    m_demoloopTitle->set_fixed_position(ui::Rect(0x3c, height - 0x4d, 100, 0x14));
    m_viewlockButton->set_fixed_position(ui::Rect(0x28, height - 0x75, 0x19, 0x14));
    m_fogOfWarButton->set_fixed_position(ui::Rect(0x28, height - 0x61, 0x19, 0x14));
    m_demoloopButton->set_fixed_position(ui::Rect(0x28, height - 0x4d, 0x19, 0x14));
    m_prevChapterButton->set_fixed_position(ui::Rect(0xb0, height - 99, 0x1e, 0x1e));
    m_nextChapterButton->set_fixed_position(ui::Rect(0xce, height - 99, 0x1e, 0x1e));
    m_restartButton->set_fixed_position(ui::Rect(0x28, height - 0x33, 0x1e, 0x1e));
    m_pauseButton->set_fixed_position(ui::Rect(0x4e, height - 0x33, 0x1e, 0x1e));
    m_slowdownButton->set_fixed_position(ui::Rect(0x74, height - 0x33, 0x1e, 0x1e));
    m_defaultSpeedButton->set_fixed_position(ui::Rect(0x92, height - 0x33, 0x1e, 0x1e));
    m_speedupButton->set_fixed_position(ui::Rect(0xb0, height - 0x33, 0x1e, 0x1e));
    m_extraSpeedupButton->set_fixed_position(ui::Rect(0xce, height - 0x33, 0x1e, 0x1e));
    m_fogOfWarButton->set_state(m_watchingViewOptions->m_fogState);
    // The fog and the visibility the button asks for. A world without a
    // map is read through all the same (the executable does).
    int fog = 0;
    int visible = 0;
    if (m_fogOfWarButton->m_state == 0) {
        if (m_world != NULL)
            visible = m_world->m_map != NULL;
    } else if (m_world != NULL && m_world->m_map != NULL) {
        int mode = m_watchingViewOptions->m_visibilityMode;
        fog = mode == 0 || mode == 1 || mode == 2;
        visible = mode == 2;
        if (mode == 3)
            visible = 1;
    }
    unsigned char oldFog = m_world->m_map->m_fogFlag;
    unsigned char oldVisible = m_world->m_map->m_mapVisibleFlag;
    bool fogChanged = false;
    if (oldFog != fog) {
        fogChanged = true;
        toggleFogOfWar();
    }
    bool visibleChanged;
    if (m_world->m_map->m_mapVisibleFlag != visible) {
        visibleChanged = true;
        toggleVisibility();
    } else {
        visibleChanged = false;
    }
    if ((fogChanged && oldFog == m_world->m_map->m_fogFlag)
        || (visibleChanged && oldVisible == m_world->m_map->m_mapVisibleFlag)) {
        m_fogOfWarButton->set_state(m_fogOfWarButton->m_state == 0);
    } else {
        int state = m_fogOfWarButton->m_state;
        if (state == 0)
            m_watchingViewOptions->m_fogState = 0;
        else if (m_watchingViewOptions->m_visibilityMode != 3)
            m_watchingViewOptions->m_fogState = state;
    }
    m_watchingPlayerDrop.get()->ClearChoice();
    for (int player = 1; player < (int)m_world->m_players.size(); player++)
        m_watchingPlayerDrop.get()->AddLine(m_world->m_players[player]->getName(0).cString(), player);
    m_watchingPlayerDrop.get()->SetChoiceByValue(m_world->m_localPlayerIndex);
    m_demoloopButton->set_state((short)m_watchingViewOptions->m_demoLoopState);
    TCommCommandLog *log = &g_commHandler->m_commandLog;
    m_viewlockButton->set_state((short)log->m_viewLock);
    int speed = log->m_replaySpeed;
    (speed == 0 ? m_slowdownButton
                : speed == 1 ? m_defaultSpeedButton : speed == 2 ? m_speedupButton : m_extraSpeedupButton)
        ->set_radio_button();
    m_prevChapterButton->set_enabled(g_commHandler->m_commandLog.isPreviousChapterKnown() != 0);
    m_nextChapterButton->set_enabled(g_commHandler->m_commandLog.isNextChapterKnown() != 0);
}

// 0x6c9dc0
// The buttons of the viewed player's selection (kind 1), after the first 15
// are cleared (0x6c6040); none while the game is watched, nor in the program
// mode 2. In a game mode other than 0 only button 14 (text 0x132f). For an
// object of another player of the unit levels 2 or 10: button 9 (unload)
// when it carries one of the player's objects, and for a gate (class 0x27)
// of the player's index the lock (0x2f/0x30 by slot 187). For the player's
// own:
//  - level 2 or 10: the buildings' buttons (0x6bb100);
//  - by level: 6 (not class 0x35) the buttons 0x1d (when attribute 67 is
//    above 0) and 0x1c; 7 and 12 the unload (0x07, 0xb7) when it carries
//    objects; 8 for class 0x2b the button 0x9f;
//  - 0x6b96f0's button 9, the busy unit's 14, registry option 2's button
//    3 (no hot key; not for level 1), button 4 (0x7b) when a selected object
//    is of one of the classes below and not master 700;
//  - level 3 (not while busy): buttons 0x74, 0x73 (attribute 82 not above
//    0) and 0x1f; else level 9: a button for each unit trainable at place 0xd
//    whose button number is below 0xe6;
//  - level 4: the siege's buttons (classes 0x36 and 0x33: those of a task
//    other than 0x7c and 0x7d), the stances (two for a selection all of
//    siege, else four, the shared stance's down) with registry option 2
//    (not for master 0x1b2), button 0x5a when no siege is selected, a
//    treaty-free button 0x17 for the masters 0x118, 0x226, 0x24c, 0x24 and
//    0xec, button 0xac for a master 0x23, 0x1a6 or 0x224 holding objects,
//    and else the buttons 0x26, 0x24 and 0x25 (the last two when not busy);
//  - level 4 or 6, more than one selected and registry option 2: the
//    formations (10 to 13, the selection's own down; 0x7d8f60), not when
//    some but not all selected masters have trait 2.
// TODO(decomp): the frame of a trainable unit's button is its master's
// +0x1e6 (TRIBE_Master_Building_Object's m_graphicsAngle) plus the unit's
// icon, as the executable reads it whatever the master's type.
// The executable builds some of the help texts' LocalizedString in place
// and calls its out-of-line copy (0x5d7f80) for the others; this source's
// build chooses differently for a few. Score 0.867: with that, the
// remaining difference is the frame's slots, the button shape loaded into a
// register before it is pushed, and the stances' set_state calls the
// executable merges into one (calls, arguments and tests in order).
// The masters holding objects tested by a switch (the
// executable's subtraction ladder; 0.908).
void GameScreen::showSelectionButtons()
{
    char name[512];
    char help[512];
    WorldPlayer *player = g_game->getViewedPlayer();
    clearCommandButtons();
    if (player == NULL || m_selectedObject == NULL) {
        m_commandButtonsKind = 0;
        hideUnusedButtons();
        return;
    }
    if (m_world->isWatching())
        return;
    m_commandButtonsKind = 1;
    if (g_game->prog_mode.pointer->m_mode != 2) {
        if (g_game->game_mode == 0) {
            unsigned char level = player->getSelectionUnitLevel();
            if (m_selectedObject->m_owner != player) {
                if (level == 10 || level == 2) {
                    TRIBE_Master_Building_Object *master =
                        static_cast<TRIBE_Master_Building_Object *>(m_selectedObject->m_master);
                    if (master->m_garrisonType != 0 && m_selectedObject->getCarriedCount() > 0) {
                        if (ObjectArray *carried = m_selectedObject->m_carried) {
                            for (int i = 0; i < carried->m_count; i++) {
                                if (carried->m_objects[i]->m_owner == player) {
                                    setCommandButton(m_commandShape.pointer, 9, 2, 0x4d, player->m_index,
                                                 LocalizedString(0xa036), -1, 0, 0, 0, 0, 0);
                                    break;
                                }
                            }
                        }
                    }
                    if (m_selectedObject->m_master->m_objectClass == 0x27 && m_selectedObject->m_owner->m_index == player->m_index) {
                        if (m_selectedObject->isGateLocked() == 0)
                            setCommandButton(m_commandShape.pointer, 0, 0x2f, 0x9d, 0, LocalizedString(0xa090), -1, 0, 0,
                                         0, 0, 0);
                        else
                            setCommandButton(m_commandShape.pointer, 0, 0x30, 0x9e, 0, LocalizedString(0xa091), -1, 0, 0,
                                         0, 0, 0);
                    }
                }
            } else {
                int slot = 0;
                switch (level) {
                case 2:
                case 10:
                    showBuildingButtons();
                    return;
                case 6:
                    if (m_selectedObject->m_master->m_objectClass != 0x35) {
                        if (player->m_attributes[67] > 0.0f) {
                            setCommandButton(m_commandShape.pointer, 0, 0xe, 0x1d, 0, LocalizedString(0x133d), -1, 0, 0,
                                         0, 0, 0);
                            slot = 1;
                        }
                        setCommandButton(m_commandShape.pointer, (short)slot, 0xf, 0x1c, 0, LocalizedString(0x133c), -1,
                                     0, 0, 0, 0, 0);
                        slot++;
                    }
                    break;
                case 8:
                    if (m_selectedObject->m_master->m_objectClass == 0x2b) {
                        setCommandButton(m_commandShape.pointer, 0, 0x10, 0x9f, 0, LocalizedString(0xa092), -1, 0, 0, 0,
                                     0, 0);
                        slot = 1;
                    }
                    break;
                case 7:
                    if (m_selectedObject->getCarriedCount() > 0 && m_selectedObject->m_carried != NULL)
                        slot = setCommandButton(m_commandShape.pointer, 0, 0x11, 7, 0, LocalizedString(0x132b), -1, 0, 0,
                                            0, 0, 0) + 1;
                    break;
                case 12:
                    if (m_selectedObject->getCarriedCount() > 0 && m_selectedObject->m_carried != NULL)
                        slot = setCommandButton(m_commandShape.pointer, 0, 0x2a, 0xb7, 0, LocalizedString(0x1337), -1, 0,
                                            0, 0, 0, 0) + 1;
                    break;
                }
                if (canStopSelection())
                    setCommandButton(m_commandShape.pointer, 9, 3, 5, 0, LocalizedString(0x1329), -1, 0, 0, 0, 0, 0);
                if (m_selectedObject->isInFormation())
                    setCommandButton(m_commandShape.pointer, 14, 0x27, 0x3b, 0, LocalizedString(0xa02e), -1, 0, 0, 0, 0,
                                 0);
                if (g_registryOptions->getNumberOption(2) && level != 1) {
                    setCommandButton(m_commandShape.pointer, 3, 0x3b, 0x31, 0, LocalizedString(0x134d), -1, 0, 0, 0, 0,
                                 0);
                    TRIBE_Panel_Button *button = m_buttons[3];
                    button->m_hotKey = 0;
                    button->m_hotKeyShift = 0;
                    button->m_hotKeyControl = 0;
                    button->m_hotKeyAlt = 0;
                }
                for (int i = 0; i < player->m_selectionCount; i++) {
                    if (RGE_Static_Object *object = player->m_selection[i]) {
                        RGE_Master_Static_Object *master = object->m_master;
                        switch (master->m_objectClass) {
                        case 0x0:
                        case 0x4:
                        case 0x6:
                        case 0xc:
                        case 0x12:
                        case 0x17:
                        case 0x23:
                        case 0x24:
                        case 0x2b:
                        case 0x2c:
                        case 0x2d:
                        case 0x2e:
                        case 0x2f:
                        case 0x32:
                        case 0x38:
                        case 0x39:
                        case 0x3b:
                            if (master->m_id != 700) {
                                setCommandButton(m_commandShape.pointer, 4, 0x45, 0x7b, 0, LocalizedString(0xa06c), -1,
                                             0, 0, 0, 0, 0);
                                goto searched;
                            }
                        }
                    }
                }
            searched:
                int monks = 0;
                int traders = player->hasSelectedUnitLevel(9);
                if (!m_selectedObject->isInFormation()) {
                    monks = player->hasSelectedUnitLevel(3);
                    if (monks) {
                        setCommandButton(m_commandShape.pointer, 0, 0x1e, 0x74, 0, LocalizedString(0xa065), -1, 0, 0, 0,
                                     0, 0);
                        if (!(player->m_attributes[82] > 0.0f))
                            setCommandButton(m_commandShape.pointer, 1, 0x1f, 0x73, 0, LocalizedString(0xa066), -1, 0, 0,
                                         0, 0, 0);
                        setCommandButton(m_commandShape.pointer, 2, 0x1c, 0x1f, 0, LocalizedString(0x133f), -1, 0, 0, 0,
                                     0, 0);
                    } else if (traders) {
                        player->getTrainableUnits(&m_trainableUnits, &m_trainableCount, 0xd);
                        for (int i = 0; i < m_trainableCount; i++) {
                            TRIBE_Master_Building_Object *master = static_cast<TRIBE_Master_Building_Object *>(
                                player->m_masterObjects[m_trainableUnits[i].m_master]);
                            unsigned char buttonId = master->m_buttonId;
                            if (buttonId < 0xe6) {
                                int command = master->unk_0xc0;
                                g_game->get_string(master->m_nameStringId, name, 0x200);
                                formatNameWithCost(help, &m_trainableUnits[i], 0x13, master->m_creationStringId);
                                short button = getButtonSlot(buttonId);
                                slot = button;
                                setCommandButton(m_buildingShapes[2].pointer, button,
                                             master->m_graphicsAngle + m_trainableUnits[i].m_iconId, 0x13,
                                             m_trainableUnits[i].m_master,
                                             LocalizedString(master->m_creationStringId + 20000), 0, command, 0, name,
                                             help, 0);
                                TRIBE_Panel_Button *panel = m_buttons[slot];
                                slot++;
                                panel->m_alternateNotifyId = 0x13;
                                panel->m_alternateNotifyValue = m_trainableUnits[i].m_master;
                            }
                        }
                    }
                }
                int anyTrait2 = 0;
                int allTrait2 = 1;
                if (player->hasSelectedUnitLevel(4)) {
                    int rams = 0;
                    int mangonels = 0;
                    int ramsFree = 0;
                    int mangonelsFree = 0;
                    int trebuchets = 0;
                    int holding = 0;
                    int allSiege = 1;
                    short masterId = m_selectedObject->m_master->m_id;
                    for (int i = 0; i < player->m_selectionCount; i++) {
                        RGE_Static_Object *object = player->m_selection[i];
                        if (object == NULL)
                            continue;
                        unsigned int trait = object->m_master->m_traits & 2;
                        if (trait != 0)
                            anyTrait2 = 1;
                        if (trait == 0)
                            allTrait2 = 0;
                        short objectClass = object->m_master->m_objectClass;
                        if (objectClass == 0x36) {
                            rams = 1;
                            if (!ramsFree) {
                                short task;
                                short itemId;
                                short percent;
                                static_cast<TRIBE_Combat_Object *>(object)->getCurrentActivity(&task, &itemId, &percent, 0, 0);
                                if (task != 0x7c && task != 0x7d)
                                    ramsFree = 1;
                            }
                        } else if (objectClass == 0x33) {
                            mangonels = 1;
                            if (!mangonelsFree) {
                                short task;
                                short itemId;
                                short percent;
                                static_cast<TRIBE_Combat_Object *>(object)->getCurrentActivity(&task, &itemId, &percent, 0, 0);
                                if (task != 0x7c && task != 0x7d)
                                    mangonelsFree = 1;
                            }
                        } else {
                            allSiege = 0;
                        }
                        short id = object->m_master->m_id;
                        if (id == 0x118 || id == 0x226 || id == 0x24c || id == 0x24 || id == 0xec)
                            trebuchets = 1;
                        switch (id) {
                        case 0x23:
                        case 0x1a6:
                        case 0x224:
                            if (object->getCarriedCount() > 0)
                                holding = 1;
                            break;
                        }
                    }
                    if (!rams && !mangonels)
                        setCommandButton(m_commandShape.pointer, 14, 0x29, 0x5a, 0, LocalizedString(200003), -1, 0, 0, 0,
                                     0, 0);
                    if (g_registryOptions->getNumberOption(2) && masterId != 0x1b2) {
                        char stance = 0;
                        bool shared = false;
                        if (m_selectedObject->getUnitAI() != NULL) {
                            stance = -1;
                            shared = true;
                            int siegeStance = 0;
                            for (int i = 0; i < player->m_selectionCount; i++) {
                                RGE_Static_Object *object = player->m_selection[i];
                                if (object != NULL && object->getUnitAI() != NULL
                                    && object->m_master->m_unitLevel == 4) {
                                    char own = object->getUnitAI()->m_state;
                                    int siege = 0;
                                    short objectClass = object->m_master->m_objectClass;
                                    if (objectClass == 0x36 || objectClass == 0x33)
                                        siege = 1;
                                    if (stance == -1) {
                                        stance = own;
                                        siegeStance = siege;
                                    } else if (own != stance) {
                                        if (siegeStance && own != 3 && stance != 3) {
                                            stance = own;
                                            siegeStance = 0;
                                        } else if (!siege || own == 3 || stance == 3) {
                                            shared = false;
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                        if (allSiege && (rams || mangonels)) {
                            setCommandButton(m_commandShape.pointer, 5, shared && stance == 0 ? 0x35 : 9, 0x21, 0,
                                         LocalizedString(0x1345), -1, 0, 0, 0, 0, 0);
                            setCommandButton(m_commandShape.pointer, 6, shared && stance == 3 ? 0x36 : 0x32, 0x23, 0,
                                         LocalizedString(0x1347), -1, 0, 0, 0, 0, 0);
                            m_buttons[5]->m_drawStyle = 100;
                            m_buttons[5]->m_drawType = 6;
                            m_buttons[5]->m_shape = NULL;
                            m_buttons[6]->m_drawStyle = 100;
                            m_buttons[6]->m_drawType = 6;
                            m_buttons[6]->m_shape = NULL;
                            m_buttons[5]->set_picture(0, m_commandShape, 9);
                            m_buttons[5]->set_picture(1, m_commandShape, 0x35);
                            m_buttons[6]->set_picture(0, m_commandShape, 0x32);
                            m_buttons[6]->set_picture(1, m_commandShape, 0x36);
                            if (shared) {
                                if (stance == 0 || stance == 1 || stance == 2)
                                    m_buttons[5]->set_state(1);
                                else if (stance == 3)
                                    m_buttons[6]->set_state(1);
                            }
                        } else {
                            setCommandButton(m_commandShape.pointer, 5, shared && stance == 0 ? 0x35 : 9, 0x21, 0,
                                         LocalizedString(0x1345), -1, 0, 0, 0, 0, 0);
                            setCommandButton(m_commandShape.pointer, 6, shared && stance == 1 ? 0x34 : 10, 0x22, 0,
                                         LocalizedString(0x1346), -1, 0, 0, 0, 0, 0);
                            setCommandButton(m_commandShape.pointer, 7, shared && stance == 2 ? 0x33 : 0xb, 0x16, 0,
                                         LocalizedString(0x133a), -1, 0, 0, 0, 0, 0);
                            setCommandButton(m_commandShape.pointer, 8, shared && stance == 3 ? 0x36 : 0x32, 0x23, 0,
                                         LocalizedString(0x1347), -1, 0, 0, 0, 0, 0);
                            m_buttons[5]->m_drawStyle = 100;
                            m_buttons[5]->m_drawType = 6;
                            m_buttons[5]->m_shape = NULL;
                            m_buttons[6]->m_drawStyle = 100;
                            m_buttons[6]->m_drawType = 6;
                            m_buttons[6]->m_shape = NULL;
                            m_buttons[7]->m_drawStyle = 100;
                            m_buttons[7]->m_drawType = 6;
                            m_buttons[7]->m_shape = NULL;
                            m_buttons[8]->m_drawStyle = 100;
                            m_buttons[8]->m_drawType = 6;
                            m_buttons[8]->m_shape = NULL;
                            m_buttons[5]->set_picture(0, m_commandShape, 9);
                            m_buttons[5]->set_picture(1, m_commandShape, 0x35);
                            m_buttons[6]->set_picture(0, m_commandShape, 10);
                            m_buttons[6]->set_picture(1, m_commandShape, 0x34);
                            m_buttons[7]->set_picture(0, m_commandShape, 0xb);
                            m_buttons[7]->set_picture(1, m_commandShape, 0x33);
                            m_buttons[8]->set_picture(0, m_commandShape, 0x32);
                            m_buttons[8]->set_picture(1, m_commandShape, 0x36);
                            if (shared) {
                                if (stance == 0)
                                    m_buttons[5]->set_state(1);
                                else if (stance == 1)
                                    m_buttons[6]->set_state(1);
                                else if (stance == 2)
                                    m_buttons[7]->set_state(1);
                                else if (stance == 3)
                                    m_buttons[8]->set_state(1);
                            }
                        }
                    }
                    if (!monks && !traders) {
                        bool others = true;
                        if (rams || mangonels) {
                            if (ramsFree) {
                                setCommandButton(m_commandShape.pointer, 2, 0x3c, 0x17, 0, LocalizedString(0x133b), -1, 0,
                                             0, 0, 0, 0);
                                setCommandButton(m_commandShape.pointer, 1, 0xc, 0x6e, 0, LocalizedString(0xa05f), -1, 0,
                                             0, 0, 0, 0);
                            }
                            if (mangonelsFree)
                                setCommandButton(m_commandShape.pointer, 0, 0xd, 0x6f, 0, LocalizedString(0xa060), -1, 0,
                                             0, 0, 0, 0);
                            slot = 3;
                            others = false;
                        }
                        if (trebuchets) {
                            if (!m_world->isTreatyOn())
                                setCommandButton(m_commandShape.pointer, (short)slot, 0x3c, 0x17, 0,
                                             LocalizedString(0x133b), -1, 0, 0, 0, 0, 0);
                            others = false;
                        }
                        if (holding)
                            setCommandButton(m_commandShape.pointer, 4, 2, 0xac, 0, LocalizedString(0x1356), -1, 0, 0, 0,
                                         0, 0);
                        if (others && g_registryOptions->getNumberOption(2) && masterId != 0x1b2) {
                            setCommandButton(m_commandShape.pointer, 0, 6, 0x26, 0, LocalizedString(0x134a), -1, 0, 0, 0,
                                         0, 0);
                            if (!m_selectedObject->isInFormation()) {
                                setCommandButton(m_commandShape.pointer, 1, 7, 0x24, 0, LocalizedString(0x1348), -1, 0,
                                             0, 0, 0, 0);
                                setCommandButton(m_commandShape.pointer, 2, 8, 0x25, 0, LocalizedString(0x1349), -1, 0,
                                             0, 0, 0, 0);
                            }
                        }
                    }
                } else if (!player->hasSelectedUnitLevel(6)) {
                    goto done;
                }
                if (g_registryOptions->getNumberOption(2) && player->m_selectionCount > 1 && (!anyTrait2 || allTrait2)) {
                    setCommandButton(m_commandShape.pointer, 10, 0x28, 0x55, 0, LocalizedString(0xa03d), -1, 0, 0, 0, 0,
                                 0);
                    setCommandButton(m_commandShape.pointer, 11, 0x2b, 0x54, 0, LocalizedString(0xa03c), -1, 0, 0, 0, 0,
                                 0);
                    setCommandButton(m_commandShape.pointer, 12, 0x3f, 0x56, 0, LocalizedString(0xa03e), -1, 0, 0, 0, 0,
                                 0);
                    setCommandButton(m_commandShape.pointer, 13, 0x3e, 0x57, 0, LocalizedString(0xa03f), -1, 0, 0, 0, 0,
                                 0);
                    m_buttons[10]->set_picture(0, m_commandShape, 0x28);
                    m_buttons[10]->set_picture(1, m_commandShape, 0x41);
                    m_buttons[11]->set_picture(0, m_commandShape, 0x2b);
                    m_buttons[11]->set_picture(1, m_commandShape, 0x42);
                    m_buttons[12]->set_picture(0, m_commandShape, 0x3f);
                    m_buttons[12]->set_picture(1, m_commandShape, 0x44);
                    m_buttons[13]->set_picture(0, m_commandShape, 0x3e);
                    m_buttons[13]->set_picture(1, m_commandShape, 0x43);
                    int formation = mostCommonFormation(player->m_selection, player->m_selectionCount);
                    if (formation == 4)
                        m_buttons[11]->set_state(1);
                    else if (formation == 7)
                        m_buttons[12]->set_state(1);
                    else if (formation == 8)
                        m_buttons[13]->set_state(1);
                    else
                        m_buttons[10]->set_state(1);
                }
            }
        } else {
            setCommandButton(m_commandShape.pointer, 14, 0, 0x89, 0, LocalizedString(0x132f), -1, 0, 0, 0, 0, 0);
        }
    }
done:
    hideUnusedButtons();
}

// 0x6cb9d0, 0x6b8470 (lambda)
// The in-game menu's load (after its question): the open file screen of
// the single-player saved games, on the game's current saved game, with
// no packages to narrow the list. The chosen file's lambda deletes this
// screen first, then starts the saved game (Game::loadGame, with the
// screen's flag); a failure leaves a new main menu alone on the stack,
// the failure in an OK dialog on it. A cancel does nothing more (the
// screen takes itself away).
// Same 0.87: the calls and their arguments in order; the executable
// expands the empty vector's destructor here, where this build calls it
// (0x44e7a0, as the main menu's copy of this code does in the executable:
// the compiler's inlining of a library call). Both counted
// pointers passed as raw pointers, converted at the call, so that both
// are built first as in the executable (0.868).
void GameScreen::openLoadScreen()
{
    g_screenStack->push(new OpenFileScreen(
        g_singlePlayerSaveGameFileType.pointer, g_game->m_currentSavedGame.pointer,
        [this](const ref_ptr<const GameFileInfo> &file, bool unk) {
            delete this;
            ref_ptr<SaveGameFileInfo> saved(static_cast<SaveGameFileInfo *>(const_cast<GameFileInfo *>(file.pointer)));
            Result result = g_game->loadGame(saved, unk);
            if (!result) {
                MainMenuScreen *menu = new MainMenuScreen();
                g_screenStack->clear(menu);
                menu->popupOKDialog(result.description().c_str(), NULL, std::function<void()>());
            }
        },
        [] {}, std::vector<ref_ptr<DlcPackage> >()));
}

// 0x6cbbf0, 0x6b8600 (lambda), 0x6b8c30 (lambda)
// A multiplayer game is saved by the comm handler; a single-player one on
// the save screen, of the single-player saved games' kind, showing the
// game's current saved game. The screen hands the name to the second
// lambda, which saves through the first: the name's base name made a saved
// game of the kind's default extension with the comm handler's settings,
// the game saved into it (Game::saveGame), and the game quit after when
// asked; a failure is shown on the screen on top.
//
// TODO(decomp): the executable keeps a counted copy of the game's current
// saved game (+0x794) in a local it does not use, and reads the member
// again for the screen's argument; kept. The saved game's info comes back
// through a std::reference_wrapper to a ref_ptr<SaveGameFileInfo>
// (SaveGameFileExtension::makeSaveInfo, 0x5e5670).
// The first lambda (0x6b8600) is 0.831: the calls, their arguments and the
// stores are the executable's in order. The executable expands the
// failure's copy, which the compiler here calls out of line, as
// Result's copy constructor is inline with no move constructor
// (engine/result.h; 0.85 with an inline move constructor; with
// both inline the tree scores lower): its inlining budget, not
// the source (a const local and the check without its own scope tried;
// the copy written out, a default Result given the failure and
// the lines, drops to 0.779).
// The place of `file` goes to 0x5e5670 as the std::reference_wrapper by
// value built on the stack, as in the executable (0.817 when
// this build pushes the pointer). The settings' destructor is expanded, as in the executable
// (savegamefileheader.h).
void GameScreen::openSaveScreen(bool quit)
{
    ref_ptr<GameFileType> fileType;
    std::function<Result(const String &, bool)> save;
    if (g_commHandler->isMultiplayer()) {
        fileType = g_multiPlayerSaveGameFileType.pointer;
        g_commHandler->requestSave(quit);
    } else {
        fileType = g_singlePlayerSaveGameFileType.pointer;
        ref_ptr<SaveGameFileInfo> current = g_game->m_currentSavedGame;
        save = [this](const String &name, bool quit) -> Result {
            ref_ptr<SaveGameFileInfo> file;
            g_singlePlayerSaveGameFileType.pointer->getDefaultSaveExtension()->makeSaveInfo(
                file, GetBaseName(name), g_commHandler->createSaveGameHeader());
            {
                Result checked = g_game->saveGame(file);
                if (checked.failure)
                    return checked;
                checked.inspected = true;
            }
            if (quit)
                quitGame();
            return Result();
        };
        auto onSave = [this, save, quit](const String &name) {
            Result result = save(name, quit);
            if (!result)
                g_screenStack->getTop()->popupOKDialog(result.description().c_str(), NULL, std::function<void()>());
        };
        g_screenStack->push(new SaveFileScreen(
            fileType, ref_ptr<const GameFileInfo>(g_game->m_currentSavedGame.pointer), onSave));
    }
}

// 0x6cbed0
// A message shown in the first message panel, in two colours, in its own
// font, for the default time and without a sound.
void GameScreen::showColoredMessage(int kind, const char *text, int color1, int color2)
{
    m_messagePanels[0]->show_message(kind, text, (unsigned char)color1, (unsigned char)color2, NULL, -1, NULL, -1);
}

// 0x6cbf00
// The buttons a game shows only with the registry's option 2: the views'
// three and button 19; and button 26, unless the world has a watching player.
void GameScreen::showAdvancedButtons()
{
    bool shown = g_registryOptions->getNumberOption(2) != 0;
    m_buttons[26]->set_visible(shown && !m_world->isWatching());
    m_buttons[19]->set_visible(shown);
    m_buttons[22]->set_visible(shown);
    m_buttons[23]->set_visible(shown);
    m_buttons[24]->set_visible(shown);
    refreshCommandButtons();
}

// 0x6cbf80
// What the window's title shows (Game's slot 61): the frame panel gets the
// world's time, "Frame: %d"; the title and the text given are not read.
void GameScreen::showWindowTitle(const char *title, const char *text)
{
    String frame("Frame: %d", (unsigned int)g_game->world->m_worldTime);
    m_fpsPanel->set_text(frame.cString(), std::vector<TextFontChange>());
}

// 0x6cc070
// The market's buttons after the price of a resource (0 food, 1 wood, 2
// stone) changed, while a market (0x54) is selected (the selection of the
// unit level 5 has its own, 0x6c60e0): its sell button (6, 7, 8) and buy
// button (11, 12, 13) given the price, whether the player can trade, their
// label, their help and notification; the help shown again.
// 0.919 (the format's argument a plain value): the calls, their
// arguments and the stores match in order. The
// index is `volatile` (lever cd; behaviour unchanged), as the executable
// keeps it (1 to 3) in a frame slot and adds the numbers at each use where
// this build made the six numbers in each case of the first switch; the
// resource read from the argument's byte at each use.
void GameScreen::refreshMarketButtons(int attribute)
{
    if (m_selectedObject == NULL || attribute == 0x38)
        return;
    RGE_Master_Static_Object *master = static_cast<RGE_Static_Object *>(m_selectedObject)->m_master;
    if (master->m_unitLevel == 5) {
        FUN_006c60e0();
        return;
    }
    if (master->m_id != 0x54)
        return;
    TRIBE_Panel_Button *button;
    volatile int index;
    switch (attribute) {
    case 0:
        button = m_buttons[7];
        index = 2;
        break;
    case 1:
        button = m_buttons[6];
        index = 1;
        break;
    case 2:
        button = m_buttons[8];
        index = 3;
        break;
    default:
        return;
    }
    WorldPlayer *player = g_game->getViewedPlayer();
    int price = player->getMarketPrice((unsigned char)attribute, 2);
    button->setNumbers(price, 0);
    button->set_enabled(player->canSellCommodity((unsigned char)attribute, 0, 0) != 0);
    char text[200];
    button->setText(g_game->getTypedStringWithValue(0x66, index + 0x7e, price, text, 200));
    button->m_alternateNotifyValue = 0;
    button->m_alternateNotifyId = index + 0xae;
    char help[0x200];
    formatMessage(help, get_text(index + 0xa06f), price);
    button->setText2(help);
    if (button->is_inside(m_helpMouseX, m_helpMouseY, true))
        resetHelp();

    int frame = 0;
    switch (attribute) {
    case 0:
        button = m_buttons[12];
        frame = 0x13;
        break;
    case 1:
        button = m_buttons[11];
        frame = 0x12;
        break;
    case 2:
        button = m_buttons[13];
        frame = 0x15;
        break;
    }
    int amount = 0;
    int canBuy = player->canBuyCommodity((unsigned char)attribute, &amount, 0, 0);
    int buyPrice = player->getMarketPrice((unsigned char)attribute, 1);
    button->setNumbers(buyPrice, m_world->getWorldInventory((unsigned char)attribute));
    button->set_enabled(canBuy != 0);
    button->setText(g_game->getTypedStringWithValue(0x66, index + 0x82, buyPrice, text, 200));
    button->m_alternateNotifyValue = 0;
    button->m_alternateNotifyId = index + 0xb2;
    button->set_picture(0, m_commandShape, frame);
    formatMessage(help, get_text(index + 0xa073), buyPrice);
    button->setText2(help);
    resetHelp();
}

// 0x6cc3d0
void GameScreen::beginChapterLoad()
{
    g_screenStack->push("Game Screen");
    g_game->repaint();
    m_savedProgramMode = g_game->prog_mode.pointer->m_mode;
    g_game->setProgramMode(0);
    if (m_mainView != NULL)
        m_mainView->releaseFollowedObjects();
    if (g_gatherPointFlag != NULL) {
        m_world->m_particleSystem->removeEntry(g_gatherPointFlag);
        g_gatherPointFlag = NULL;
    }
    for (int i = 0; i < 10; i++) {
        m_clockPlayers[i] = m_countdownClocks[i]->getPlayerIndex();
        m_countdownClocks[i]->setMode(m_countdownClocks[i]->getMode(), 0);
    }
    if (m_mainView != NULL)
        m_mainView->set_world(NULL);
    if (m_mapView != NULL)
        m_mapView->set_world(NULL);
}

// 0x6cc4a0
// The commands 0x4d and 0x4e, with a building selected (master type 80):
// the units of the selection's buildings (slot 39; any owner's for 0x4d)
// unloaded (0x813390): 0x4d of the kind 1 with `value`, 0x4e of the kind
// 0 without (-1).
// A switch on the command, as the executable tests it (exact).
void GameScreen::ungarrisonBuildings(int command, int value)
{
    RGE_Static_Object **objects;
    short count;
    if (g_game->getViewedPlayer()->m_selectedObject == NULL
        || g_game->getViewedPlayer()->m_selectedObject->m_master->m_masterType != 80
        || !g_gameScreen->canTakeOrders())
        return;
    if (!g_game->getViewedPlayer()->findSelectedObjects(&objects, &count, -1, -1, -1, -1, command == 0x4d, 0, 0))
        return;
    switch (command) {
    case 0x4d:
        static_cast<TRIBE_Command *>(m_world->m_commands)->sendUnload(objects, count, -1.0f, -1.0f, 1, value);
        break;
    case 0x4e:
        static_cast<TRIBE_Command *>(m_world->m_commands)->sendUnload(objects, count, -1.0f, -1.0f, 0, -1);
        break;
    }
}

// 0x6cc590
// Alt+F10 while the main view has the focus (0x6bd9c0); Pause with no
// modifier while the main view has the focus (0x6bddd0); the window's close
// asked for the first time in a game's mode, the window not minimised:
// "CloseProgramDialog" asks whether to quit.
LRESULT GameScreen::wnd_proc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_SYSKEYDOWN) {
        if (wParam == VK_F10 && get_focus() && m_focusChain.GetFirst() == m_mainView) {
            showInGameMenu();
            return 1;
        }
    } else if (message == WM_KEYUP) {
        if (m_mainView->get_focus() && wParam == VK_PAUSE) {
            BOOL alt = GetKeyState(VK_MENU) < 0;
            BOOL control = GetKeyState(VK_CONTROL) < 0;
            BOOL shift = GetKeyState(VK_SHIFT) < 0;
            if (!alt && !control && !shift)
                togglePause();
        }
    } else if (message == WM_CLOSE && g_quitRequested == 0) {
        g_quitRequested = 1;
        int mode = g_game->prog_mode.pointer->m_mode;
        if ((mode == 2 || mode == 1 || mode == 3 || mode == 4) && !IsIconic(m_renderArea->m_window)) {
            g_panelSystem->deletePanel("RestartReplayDlg");
            popupYesNoDialog(0xc1d, "CloseProgramDialog");
            return 1;
        }
    }
    return ScreenPanel::wnd_proc(window, message, wParam, lParam);
}

// 0x6cc6e0
HealthBarDrawable::HealthBarDrawable(int value, int maximum)
{
    setValues(value, maximum);
}

// 0x6cc760
// The healthy part first (its width the value's share of the area's), then
// the rest.
void HealthBarDrawable::Draw(ui::DrawContext *context, const ui::Rect &area)
{
    int filled = m_value * area.width / m_maximum;
    ui::Rect healthy(area.x, area.y, filled, area.height);
    ui::Rect damaged(filled + area.x, area.y, area.width - filled, area.height);
    context->DrawFilledRect(healthy, ColorPreset::Get(ColorPreset::LifeBarHealthy));
    context->DrawFilledRect(damaged, ColorPreset::Get(ColorPreset::LifeBarDamaged));
}

// 0x6cc810
void HealthBarDrawable::setValues(int value, int maximum)
{
    m_value = value;
    m_maximum = maximum;
}
