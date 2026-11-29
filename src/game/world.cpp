// world.cpp: the world of a game of this game (World, by RTTI; the old
// TRIBE_World), derived from BaseWorld (game/baseworld.cpp). Partly
// reconstructed: the constructor and destructor, the reset of a game's data
// (slot 9), its command-line options (the category "World", its six options
// and the function that adds the category, which Engine::create calls
// seventeenth), and five small functions new_game calls (0x689f90,
// 0x689fd0, 0x68c9f0, 0x68ca10, 0x68ddb0).
//
// Original path: game/world.cpp, the path the file's checks pass (0x68ffd0,
// 0x699d30). The file runs from 0x687df0 to 0x69cfb0. It starts with two
// instances of CopyText for arrays (0x687df0 for 4096 characters, 0x687e10
// for 150), which follow ToolBoxPanel's last method (0x687c50) and are
// called by the file's own functions; then come other instances, World's
// constructor (0x6889b0, which calls BaseWorld's 0x729360 and stores World's
// virtual table) and destructor (0x688ed0), the members of its one lambda's
// std::function (0x689ca0 to 0x689ed0) and its methods, to 0x69a0a0 (which
// makes that lambda). AboutDialog's constructor follows at 0x69cfb0. Its
// static initialisers are 421 to 427 (0x4227b0 to 0x422af0), the category and
// the six options; 420 in front (IDS_SCENARIO_EDITOR_FIELD_PLAYER_NAME) and
// 428 to 431 behind belong to other files. Its data here is 0xaf3aa0 to
// 0xaf3d80.
//
// The adder (0x68d0e0) lies between the overrides of BaseWorld's slot 19
// (0x68ceb0) and slot 29, loadDatFile (0x68d100): in game/baseworld.cpp the
// adder sorts between init_sprites (slot 24) and loadDatFile, after slot 19,
// so the same name fits both files; a name starting "add" does not. The name
// here is ours.
//
// Not reconstructed: everything else from 0x687df0 to 0x69cfb0 but new_game
// (0x68ffd0). Of the rest, 0x6881e0, 0x6883c0
// and 0x6885e0 are instances of SyncLogger's log template.

// The AI log's header formats with asctime, which /sdl rejects without this.
#define _CRT_SECURE_NO_WARNINGS

#include "game/world.h"
#include "game/dlc/dlccampaign.h"
#include "game/world/worldplayergaia.h"

#include <intrin.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <functional>
#include <map>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/commandline.h"
#include "engine/core/errors.h"
#include "engine/core/strformat.h"
#include "engine/filesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/rgefile.h"
#include "engine/filesystem/rgestream.h"
#include "engine/filesystem/pathutils.h"
#include "engine/localization/localizationmanager.h"
#include "engine/resource/resourcemanager.h"
#include "game/basegame.h"
#include "game/campaign/scenarioserver.h"
#include "game/campaign/tribescenario.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/comm/commhandler/commplayer.h"
#include "game/comm/providers/icomm_stats.h"
#include "game/dlc/gamedataset.h"
#include "game/randommap/rmm_obj.h"
#include "game/game.h"
#include "game/settings/difficulty.h"
#include "game/settings/gameoptions.h"
#include "game/settings/gamespeed.h"
#include "game/settings/mapinfo.h"
#include "game/settings/playerprofile.h"
#include "game/settings/playerprofilemanager.h"
#include "game/settings/playerprofiles.h"
#include "game/ui/gamescreen.h"
#include "game/world/worldplayer.h"
#include "game/world/worldplayerfactory.h"
#include "game/sound/gamesoundeffectsmanager.h"
#include "dmap.h"
#include "dopl_obj.h"
#include "map.h"
#include "masterobject.h"
#include "aspritelist.h"
#include "move_obj.h"
#include "obj_list.h"
#include "t_b_obj.h"
#include "t_c_obj.h"
#include "mapsize.h"
#include "tchat.h"
#include "task.h"
#include "tcommand.h"
#include "terrain.h"
#include "terraintables.h"
#include "game/ai/aiexpert.h"
#include "game/ai/aiscripts.h"
#include "game/ai/taiscript.h"
#include "engine/serialize/serializestream.h"
#include "engine/serialize/streamserializer.h"
#include "game/filetypes/scenario/scenariofileheader.h"
#include "techtree.h"
#include "techtreelayout.h"
#include "teffects.h"
#include "tmap.h"
#include "tmasterplayer.h"
#include "victoryconditions.h"
#include "ucs2utf8.h"
#include "view.h"
#include "libraryinstances.h"

// The data set's files' list: the executable calls its size and indexing
// out of line in new_game (0x6991f0, 0x689030; lever ab).
LIBRARY_INSTANCE(std::vector<String>::size_type std::vector<String>::size() const noexcept)
LIBRARY_INSTANCE(String &std::vector<String>::operator[](std::vector<String>::size_type))

// The formatting into a buffer the executable inlines everywhere, with a
// size of 0x1000 whatever the buffer's, its arguments taken by value (as
// statusmessagescreen.cpp's).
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

// 0x4227b0 (static initialiser 421)
// The options (the category at 0xaf3aa0). They have no callbacks: the world
// reads an option's m_set (+0x40) where it needs it, in functions not
// reconstructed yet. Only EXPORTMAP is read in this build (by 0x698be0); the
// other five are only written by their constructors. The compiler emits a
// file's static initialisers in the order of their names (??__E<name>@@YAXXZ),
// and these names sort as the executable has them (0x4227b0 the category,
// then 0x422870 EXPORTMAP, 0x4228f0 LOGCHECKSUM2, 0x422970 LOGCHECKSUM and on).
// The constructor of FlagCommandLineHandler is called out of line (0x53de60,
// a copy in game/basegame.cpp's code).
static CommandLineCategory s_commandLineOptions("World");   // 0xaf3aa0
// 0x422970 (static initialiser 422)
static FlagCommandLineHandler s_logChecksum(&s_commandLineOptions, "LOGCHECKSUM", "???");   // 0xaf3ae0
// 0x4228f0 (static initialiser 423)
static FlagCommandLineHandler s_logChecksum2(&s_commandLineOptions, "LOGCHECKSUM2", "???");   // 0xaf3b50
// 0x4229f0 (static initialiser 424)
static FlagCommandLineHandler s_logSoft(&s_commandLineOptions, "LOGSOFT", "???");   // 0xaf3bc0
// 0x422a70 (static initialiser 425)
static FlagCommandLineHandler s_logWorld(&s_commandLineOptions, "LOGWORLD", "???");   // 0xaf3c30
// 0x422af0 (static initialiser 426)
static FlagCommandLineHandler s_noTeamBonus(&s_commandLineOptions, "NOTEAMBONUS", "???");   // 0xaf3ca0
// 0x422870 (static initialiser 427)
static FlagCommandLineHandler s_exportMap(&s_commandLineOptions, "EXPORTMAP", "Export map when saving scenario file");   // 0xaf3d10

// A call that must succeed: its failure is the function's.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }
#define RESULT_CHECK_ELSE(expression)          \
    {                                          \
        const Result checked = (expression);   \
        if (!checked.failure)                  \
            checked.inspected = true;          \
        else                                   \
            return checked;                    \
    }

// A value written from a temporary (the Definitive Edition's SWrite takes
// it by reference): the code of SWrite's instances (engine/serialize/
// streamserializer.h), which the linker keeps once.
template <class T>
Result SWriteValue(const char *file, int line, const char *expression, Stream *stream, const T &value)
{
    T copy = value;
    return PassOn(stream->Write(&copy, sizeof(T)));
}

// 0x687df0
// CopyText's instances for the file's arrays (ucs2utf8.h): 4096 characters,
template
void CopyText<4096>(char (&buffer)[4096], const char *text);

// 0x687e10
// and 150.
template
void CopyText<150>(char (&buffer)[150], const char *text);

// 0x688940
// The executable zeroes +0x8c's first record and copies it over the other
// eight with a forward rep movsd overlapping its source (an
// overlapping memcpy compiles to it, but is undefined, and the browser's
// would not clear the eight). The copy is written as the __movsd
// intrinsic, which is that instruction by definition (the browser's
// intrin.h, platform/web/include, copies word by word forward):
// 0.921. Left: this build keeps `this` in a saved register and takes the
// copy's destination with its own lea where the executable moves `this`
// to edx and adds 0x10 to the source's register (a pointer local, a word
// pointer or a constructed record give the same), layout only.
TreatyTimer::TreatyTimer(int minutes)
{
    m_state = 0;
    m_townAreasSet = false;
    m_hasSecondTownAreas = false;
    m_length = minutes * 60;
    for (int i = 0; i < 9; i++)
        for (int j = 0; j < 9; j++)
            m_relations[i][j] = 0;
    memset(&m_townAreas[0], 0, sizeof(m_townAreas[0]));
    __movsd((unsigned long *)&m_townAreas[1], (const unsigned long *)&m_townAreas[0],
            (sizeof(m_townAreas) - sizeof(m_townAreas[0])) / 4);
}

// 0x6889b0
// Same 1.000 with the eight 1s at +0x2bc set by the array's
// fill(), which the executable expands into two 16-byte copies of a
// constant (0x9d3950); 0.920 as a loop.
// The members up to +0x2b0 that the executable sets first are initialised
// where the class declares them; the rest is set here in its order.
World::World()
    : m_treatyTimer(NULL), m_timeDisplayOn(0), m_controllingComputerPlayer(-1)
{
    m_aiExpert = NULL;
    m_aiScriptGlobals = NULL;
    m_techTree = NULL;
    m_techTreeHelp = NULL;
    m_victoryType = 0;
    m_artifactCount = 0;
    m_ruinCount = 0;
    m_isCountdownVictory = false;
    m_countdownClock = 0;
    m_scoreDisplayOn = false;
    m_aiExpertCrc = 0;
    m_marketPrices[0] = 1.0f;
    m_marketPrices[1] = 0.2f;
    m_marketPrices[2] = 99.99f;
    m_marketPrices[3] = 0.01f;
    m_marketPrices[4] = 1.0f;
    m_marketPrices[5] = 1.0f;
    m_marketPrices[6] = 1.3f;
    m_marketPrices[7] = 1.0f;
    for (int i = 0; i < 9; i++)
        m_marketTradeCounts[i] = 0;
    for (int i = 0; i < 4; i++)
        m_worldInventory[i] = 2000;
    m_timeSlice = 25;
    m_unitKillRate = 3;
    m_unitKillTotal = 6;
    m_unitHitPointRate = 300;
    m_unitHitPointTotal = 600;
    m_razingKillRate = 3;
    m_razingKillTotal = 6;
    unk_0x298 = 0;
    unk_0x29c = 0;
    m_wonderCountdown = 5500.0f;
    m_wonders = NULL;
    m_triggerSystem = NULL;
    m_cheatCodesUsed = 0;
    m_playerTeams.fill(1);
}

// 0x688ed0, 0x6892f0 (deleting)
World::~World()
{
    g_syncLogger->FUN_0076e1b0();
    if (m_aiExpert != NULL) {
        delete m_aiExpert;
        m_aiExpert = NULL;
    }
    if (m_aiScriptGlobals != NULL) {
        delete m_aiScriptGlobals;
        m_aiScriptGlobals = NULL;
    }
    if (m_techTree != NULL) {
        delete m_techTree;
        m_techTree = NULL;
    }
    if (m_triggerSystem != NULL) {
        delete m_triggerSystem;
        m_triggerSystem = NULL;
    }
    if (m_techTreeHelp != NULL) {
        delete m_techTreeHelp;
        m_techTreeHelp = NULL;
    }
    if (m_wonders != NULL) {
        delete m_wonders;
        m_wonders = NULL;
    }
    if (m_treatyTimer != NULL) {
        delete m_treatyTimer;
        m_treatyTimer = NULL;
    }
}

// 0x688e90
TreatyTimer::~TreatyTimer()
{
    if (m_townAreasSet)
        RGE_View::clearSharedRecords();
}

// 0x689050
// The players' index's post-increment (engine typed index), which the
// executable keeps out of line here for new_game.
template
TypedIndex<WorldPlayerIndexPhantomType, unsigned int, 9, 0xffffffff>
TypedIndex<WorldPlayerIndexPhantomType, unsigned int, 9, 0xffffffff>::operator++(int);

// 0x689320
// Exact with the places' test written `b != a` (the greedy
// operand swap, lever ll).
// The same tests in the same order; the executable keeps the second
// place in a saved register (layout only).
bool TreatyTimer::areAllied(WorldPlayerIndexIncludingGaia a, WorldPlayerIndexIncludingGaia b)
{
    if (b.m_value != a.m_value && (m_relations[a.m_value][b.m_value] != 0 || m_relations[b.m_value][a.m_value] != 0))
        return false;
    return true;
}

// 0x689360
bool TreatyTimer::setUpTownAreas()
{
    BaseWorld *world = g_game->world.get();
    if (g_gameScreen == NULL || g_gameScreen->m_mainView == NULL)
        return false;
    Bounds map;
    map.left = 0;
    map.top = 0;
    map.right = world->m_map->m_width - 1;
    map.bottom = world->m_map->m_height - 1;
    for (int i = 1; i < (int)world->m_players.size(); i++) {
        RGE_Player_Object_List *objects = world->m_players[i]->m_objects;
        RGE_Static_Object *center = objects->findNth(0x6d, 1);
        if (center != NULL) {
            getTownArea(&m_townAreas[i - 1], center, &map);
            RGE_View::addSharedRecord(&m_townAreas[i - 1]);
            m_hasSecondTownAreas = m_hasSecondTownAreas || objects->count(0x6d, -1, -1, -1, -1, -1, -1, -1, NULL) > 1;
            if (m_hasSecondTownAreas) {
                center = objects->findNth(0x6d, 2);
                if (center != NULL) {
                    getTownArea(&m_secondTownAreas[i - 1], center, &map);
                    RGE_View::addSharedRecord(&m_secondTownAreas[i - 1]);
                }
            }
        }
    }
    return true;
}

// 0x6894b0
int TreatyTimer::getNextWarningTime(int now)
{
    int time = m_length;
    if (time - now > 300)
        return time - 300;
    if (time - now > 60)
        return time - 60;
    return time;
}

// BaseGame::getViewedPlayer (0x540c90), which the executable expands in
// getViewedPlayerAllies (lever ii).
static __forceinline WorldPlayer *viewedPlayerOf(BaseGame *game)
{
    if (g_nullWorldPlayerIndex.m_value == (unsigned int)game->world->m_localPlayerIndex)
        return NULL;
    return game->world->m_players[game->world->m_localPlayerIndex].get();
}

// 0x6894e0
// TODO(decomp): the viewed player is not tested for none; the executable
// reads its place regardless.
void TreatyTimer::getViewedPlayerAllies(int *allied)
{
    WorldPlayer *viewed = viewedPlayerOf(g_game);
    for (WorldPlayerIndexIncludingGaia i(1); i.m_value < 9; i++)
        allied[i.m_value] = areAllied(i, WorldPlayerIndexIncludingGaia(viewed->m_index));
}

// 0x689560
void TreatyTimer::getAllies(WorldPlayerIndexIncludingGaia player, int *allied)
{
    for (WorldPlayerIndexIncludingGaia i(1); i.m_value < 9; i++)
        allied[i.m_value] = areAllied(i, player);
}

// 0x6895c0
// Each bound tested `x - 20 < left ? left : x - 20`, the place's bound
// first (1.000; the order of two loads is left).
void TreatyTimer::getTownArea(Bounds *area, RGE_Static_Object *center, const Bounds *map)
{
    int x = (int)center->m_x;
    int y = (int)center->m_y;
    area->left = x - 20 < map->left ? map->left : x - 20;
    area->right = x + 20 > map->right ? map->right : x + 20;
    area->top = y - 20 < map->top ? map->top : y - 20;
    area->bottom = y + 20 > map->bottom ? map->bottom : y + 20;
}

// 0x689620
void TreatyTimer::end(WorldPlayerKinds *players, bool clearRecords)
{
    unsigned int count = players->m_players->size();
    for (unsigned int i = 1; i < count; i++) {
        WorldPlayer *player = (*players->m_players)[i].get();
        player->setAlliedVictory((unsigned char)m_flags[i]);
        for (unsigned int j = 1; j < count; j++)
            player->setRelation(WorldPlayerIndexIncludingGaia(j), m_relations[i][j]);
    }
    if (m_townAreasSet && clearRecords) {
        RGE_View::clearSharedRecords();
        m_townAreasSet = false;
    }
    m_state = 2;
}

// 0x6896d0
// 0.914, layout only: the same calls, tests and stores in order; the
// executable walks the areas with a pointer to their last member and
// schedules the alliance test's two arguments otherwise (two attempts).
bool TreatyTimer::isInEnemyTownArea(int player, float x, float y, float radiusX, float radiusY)
{
    BaseWorld *world = g_game->world.get();
    bool found = false;
    x = (float)floor(x);
    y = (float)floor(y);
    radiusX = (float)floor(radiusX);
    radiusY = (float)floor(radiusY);
    Bounds area;
    area.left = (int)(x - radiusX);
    area.top = (int)(y - radiusY);
    area.right = (int)(x + radiusX);
    area.bottom = (int)(y + radiusY);
    for (unsigned int i = 1; i < world->m_players.size(); i++) {
        if (!areAllied(WorldPlayerIndexIncludingGaia(world->m_players[i]->m_index), WorldPlayerIndexIncludingGaia(player))
            && m_townAreas[i - 1].left < m_townAreas[i - 1].right && m_townAreas[i - 1].top < m_townAreas[i - 1].bottom) {
            if (area.Overlaps(m_townAreas[i - 1])) {
                found = true;
                break;
            }
            if (m_hasSecondTownAreas && area.Overlaps(m_secondTownAreas[i - 1])) {
                found = true;
                break;
            }
        }
    }
    return found;
}

// 0x689860
void TreatyTimer::begin(WorldPlayerKinds *players, int now)
{
    if (m_state == 0) {
        unsigned int count = players->m_players->size();
        for (unsigned int i = 1; i < count; i++) {
            WorldPlayer *player = (*players->m_players)[i].get();
            m_flags[i] = player->getAlliedVictory();
            for (unsigned int j = 1; j < count; j++) {
                m_relations[i][j] = player->getRelation(WorldPlayerIndexIncludingGaia(j));
                player->setRelation(WorldPlayerIndexIncludingGaia(j), 0);
            }
            player->setAlliedVictory(false);
        }
        m_nextWarning = getNextWarningTime(now / 1000);
        m_remaining = m_length - now / 1000;
    } else if (m_state == 2) {
        unsigned int count = players->m_players->size();
        for (unsigned int i = 1; i < count; i++) {
            WorldPlayer *player = (*players->m_players)[i].get();
            for (unsigned int j = 1; j < count; j++)
                player->setRelation(WorldPlayerIndexIncludingGaia(j), 0);
            player->setAlliedVictory(false);
        }
    }
    m_state = 1;
}

// 0x6899c0
int World::getTreatyRemaining()
{
    TreatyTimer *treaty = m_treatyTimer;
    if (treaty != NULL && treaty->m_state == 1)
        return treaty->m_remaining;
    return 0;
}

// 0x6899e0
// The text is 150 characters, but the countdown's is formatted with room
// for 0x1000 (kept). The last notice is copied by CopyText<150> (0x687e10,
// the file's second instance, not strcpy_s: CopyText truncates a
// longer text where strcpy_s would fail). The executable keeps the players
// in a frame slot; the rest matches in order.
void TreatyTimer::update(int now, WorldPlayerKinds *players)
{
    char text[150];
    int seconds = now / 1000;
    m_remaining = m_length - seconds;
    if (!m_townAreasSet && m_state == 1)
        m_townAreasSet = setUpTownAreas();
    if (seconds > m_length) {
        g_chat->addMessage(NULL, g_game->getStringTextByKey("TREATY_OVER_MSG"), g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
        end(players, true);
        m_state = 3;
        m_remaining = 0;
        return;
    }
    if (seconds > m_nextWarning) {
        int left = m_length - m_nextWarning;
        if (left >= 120) {
            formatText(text, g_game->getStringTextByKey("TREATY_COUNTDOWN_MSG"), left / 60);
        } else {
            g_gameSoundEffectsManager->cueSound(0x31, 0, 0);
            CopyText(text, g_game->getStringTextByKey("TREATY_COUNTDOWN_MSG_1"));
        }
        g_chat->addMessage(NULL, text, g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
        m_nextWarning = getNextWarningTime(seconds);
    }
}

// 0x689ee0
// Its result is not looked at: a file that cannot be read leaves the CRC as
// it was.
void World::addFileCrc(const FilePath &file)
{
    unsigned int crc = m_aiExpertCrc;
    g_fileSystem->calculateFileCrc32(file, &crc);
    m_aiExpertCrc = crc;
}

// 0x689f90
void makeIndestructible(RGE_Master_Combat_Object *master)
{
    int count = master->m_armorCount;
    master->m_baseArmor = 1000;
    for (int i = 0; i < count; i++)
        master->m_armors[i].amount = 1000;
}

// 0x689fd0
bool World::areAllies(WorldPlayerIndexIncludingGaia a, WorldPlayerIndexIncludingGaia b)
{
    if (m_treatyTimer != NULL)
        return m_treatyTimer->areAllied(a, b);
    return m_players[a.m_value].get()->isAlly(b) && m_players[b.m_value].get()->isAlly(a);
}

// 0x68a050
void World::getViewedTreatyAllies(int *allied)
{
    if (m_treatyTimer != NULL)
        m_treatyTimer->getViewedPlayerAllies(allied);
}

// 0x68a070
void World::getTreatyAllies(WorldPlayerIndexIncludingGaia player, int *allied)
{
    if (m_treatyTimer != NULL)
        m_treatyTimer->getAllies(player, allied);
}

// 0x68a0a0
int World::computePriceAdjustment(int trades, float adjustment, float *newAdjustment, float *change)
{
    *newAdjustment = adjustment + 0.03f * 100.0f;
    float difference = *newAdjustment - adjustment;
    if (difference < 0.0f)
        difference = difference * -1.0f;
    *change = (float)(int)difference / 100.0f;
    return 1;
}

// 0x68a100
int World::masterHasTask(int player, int masterId, unsigned char action,
                         unsigned char objectGroup)
{
    RGE_Task_List *tasks =
        static_cast<RGE_Master_Action_Object *>(m_players[player].get()->m_masterObjects[masterId])->m_tasks;
    for (int i = 0; i < tasks->m_count; i++) {
        if (tasks->m_tasks[i]->m_actionType == action && tasks->m_tasks[i]->m_objectGroup == objectGroup)
            return 1;
    }
    return 0;
}

// 0x68a170
// A cheat, from a player's command in every player's game. Only with cheats
// on; some only in a game with one human (the options' kind 0) and not one
// being recorded (the log's +0x2c).
//   100 NATURAL WONDERS: the selection emptied, slot 11 of the game with 0
//   codes 0x65 to 0x68: 10000 of a resource
//   0x69 BLACK DEATH: everyone's but the player's and those of the allies
//   who ally back
//   codes 0x6a to 0x71 TORPEDO1 to 8: one player's units die (not an ally who
//   allies back, not the player's own: the test is on the player itself)
//   0x72 I R WINNER; 0x73 WIMPYWIMPYWIMPY: its own die; 0x74 RESIGN
//   0x75 MARCO: the map, 0x76 POLO: the fog; 0x77 AEGIS: instant build
//   codes 0x7a to 0x7d, 0x7f, 0x80: a unit let out of the Town Center (not for Gaia,
//   but for the last two)
//   0x7e WOOF WOOF: Gaia's master 0x60 upgraded to 0x35e
// 0.927: calls, arguments and tests match in order; the executable keeps the
// byte `allowed` in its frame, with flag words for the options' temporaries
// (layout only). Two attempts.
// Tried: the flag words come from an inline function returning
// getGameOptions's result (a __forceinline `optionsOf(g_game)` at the five
// tests reproduces them), but this build then keeps the flag word at -0x10
// and `allowed` in a register (0.919; `allowed` as a one-byte array changes
// nothing): not kept.
// 0.952: the cases in the executable's
// layout order (lever bi; its jump table's targets sorted), and `allowed`
// volatile, which keeps it in the frame byte the executable reloads after
// the options' release (0.927 without; a one-byte array changes nothing).
void World::doCheat(WorldPlayerIndexIncludingGaia player, short cheat)
{
    volatile bool allowed = g_game->getGameOptions().pointer->mCheatsEnabled;
    if (!allowed)
        return;
    RGE_Static_Object *centre;
    RGE_Static_Object *unit;
    switch (cheat) {
    case 0x7c:
        if (player.m_value == 0)
            break;
        centre = m_players[player.m_value]->m_objects->findObject(0x6d, -1.0f, -1.0f, 1, 2, 0);
        if (centre == NULL)
            break;
        unit = m_players[player.m_value]->createObject(0x2c2, centre->m_z, centre->m_y, centre->m_z, 1);
        unit->enterCarrier(centre, 0);
        static_cast<TRIBE_Building_Object *>(centre)->ejectObject(unit, -1.0f, -1.0f);
        break;
    case 0x7a:
        if (player.m_value == 0)
            break;
        centre = m_players[player.m_value]->m_objects->findObject(0x6d, -1.0f, -1.0f, 1, 2, 0);
        if (centre == NULL)
            break;
        unit = m_players[player.m_value]->createObject(0x2ec, centre->m_z, centre->m_y, centre->m_z, 1);
        unit->enterCarrier(centre, 0);
        static_cast<TRIBE_Building_Object *>(centre)->ejectObject(unit, -1.0f, -1.0f);
        break;
    case 0x7b:
        if (player.m_value == 0)
            break;
        centre = m_players[player.m_value]->m_objects->findObject(0x6d, -1.0f, -1.0f, 1, 2, 0);
        if (centre == NULL)
            break;
        unit = m_players[player.m_value]->createObject(0xce, centre->m_z, centre->m_y, centre->m_z, 1);
        unit->enterCarrier(centre, 0);
        static_cast<TRIBE_Building_Object *>(centre)->ejectObject(unit, -1.0f, -1.0f);
        break;
    case 0x69:
        allowed = g_game->getGameOptions().pointer->mMultiPlayerKind == 0 && m_comm->m_commandLog.m_isMultiplayer != 1;
        if (!allowed)
            break;
        for (unsigned int i = 1; i < m_players.size(); i++) {
            if (player.m_value == i && m_players[player.m_value]->isAlly(WorldPlayerIndexIncludingGaia(i))
                && m_players[i]->isAlly(player))
                continue;
            RGE_Static_Object **list = m_players[i]->m_objects->m_list;
            int count = m_players[i]->m_objects->m_count;
            for (int j = 0; j < count; j++) {
                RGE_Static_Object *object = list[j];
                if (object->m_state < 3 && object->m_master->m_objectClass != 1 && object->m_master->m_objectClass != 0x2a
                    && object->m_master->m_objectClass != 0x3c)
                    object->kill();
            }
        }
        break;
    case 0x73: {
        RGE_Player_Object_List *objects = m_players[player.m_value]->m_objects;
        int count = objects->m_count;
        RGE_Static_Object **list = objects->m_list;
        for (int j = 0; j < count; j++) {
            RGE_Static_Object *object = list[j];
            if (object->m_state < 3 && object->m_master->m_objectClass != 1 && object->m_master->m_objectClass != 0x2a
                && object->m_master->m_objectClass != 0x3c)
                object->kill();
        }
        break;
    }
    case 0x72:
        allowed = g_game->getGameOptions().pointer->mMultiPlayerKind == 0 && m_comm->m_commandLog.m_isMultiplayer != 1;
        if (!allowed)
            break;
        m_players[player.m_value]->winWithAllies();
        m_victoryKind = 0x68;
        break;
    case 0x74:
        m_players[player.m_value]->lose();
        break;
    case 0x6a:
    case 0x6b:
    case 0x6c:
    case 0x6d:
    case 0x6e:
    case 0x6f:
    case 0x70:
    case 0x71: {
        allowed = g_game->getGameOptions().pointer->mMultiPlayerKind == 0 && m_comm->m_commandLog.m_isMultiplayer != 1;
        if (!allowed)
            break;
        unsigned int target = cheat - 0x69;
        unsigned int end = g_game->world->m_players.size();
        if (player.m_value == target && m_players[player.m_value]->isAlly(WorldPlayerIndexIncludingGaia(target))
            && m_players[target]->isAlly(player))
            break;
        if (target >= end)
            break;
        RGE_Player_Object_List *objects = m_players[target]->m_objects;
        int count = objects->m_count;
        RGE_Static_Object **list = objects->m_list;
        for (int j = 0; j < count; j++) {
            RGE_Static_Object *object = list[j];
            if (object->m_state < 3 && object->m_master->m_objectClass != 1 && object->m_master->m_objectClass != 0x2a
                && object->m_master->m_objectClass != 0x3c)
                object->kill();
        }
        break;
    }
    case 0x75: {
        allowed = g_game->getGameOptions().pointer->mMultiPlayerKind == 0 && m_comm->m_commandLog.m_isMultiplayer != 1;
        if (!allowed)
            break;
        g_game->setMapVisible(getMapVisible() == 0);
        if (getMapVisible())
            m_map->m_unifiedVisMap->addBits(0x4000000);
        else
            m_map->m_unifiedVisMap->removeBits(0x4000000);
        RGE_Diamond_Map *map = (RGE_Diamond_Map *)g_game->getMapView();
        if (map != NULL)
            map->redrawAll();
        break;
    }
    case 0x76:
        allowed = g_game->getGameOptions().pointer->mMultiPlayerKind == 0 && m_comm->m_commandLog.m_isMultiplayer != 1;
        if (!allowed)
            break;
        g_game->setFogOfWar(getFogOfWar() == 0);
        if (getFogOfWar())
            m_map->m_unifiedVisMap->removeBits(0x400);
        else
            m_map->m_unifiedVisMap->addBits(0x400);
        break;
    case 100:
        allowed = g_game->getGameOptions().pointer->mMultiPlayerKind == 0 && m_comm->m_commandLog.m_isMultiplayer != 1;
        if (!allowed)
            break;
        g_game->getViewedPlayer()->deselectAll();
        if (g_game->game_mode == 6 && g_game->sub_game_mode == 1)
            g_game->set_game_mode(0, 0);
        g_game->setViewedPlayer(WorldPlayerIndexIncludingGaia(0));
        break;
    case 0x65:
        m_players[player.m_value]->setAttribute(1, 10000.0f, 0);
        break;
    case 0x66:
        m_players[player.m_value]->setAttribute(0, 10000.0f, 0);
        break;
    case 0x67:
        m_players[player.m_value]->setAttribute(3, 10000.0f, 0);
        break;
    case 0x68:
        m_players[player.m_value]->setAttribute(2, 10000.0f, 0);
        break;
    case 0x77:
        static_cast<TRIBE_Command *>(g_game->world->m_commands)
            ->sendGameFlag(WorldPlayerIndexIncludingGaia(g_game->getViewedPlayer()->m_index),
                           g_game->instant_work == 0);
        break;
    case 0x7d:
        if (player.m_value == 0)
            break;
        centre = m_players[player.m_value]->m_objects->findObject(0x6d, -1.0f, -1.0f, 1, 2, 0);
        if (centre == NULL)
            break;
        unit = m_players[player.m_value]->createObject(0x35c, centre->m_z, centre->m_y, centre->m_z, 1);
        unit->enterCarrier(centre, 0);
        static_cast<TRIBE_Building_Object *>(centre)->ejectObject(unit, -1.0f, -1.0f);
        break;
    case 0x7e:
        m_players[0]->upgradeMasterObject(0x60, 0x35e);
        break;
    case 0x7f:
        centre = m_players[player.m_value]->m_objects->findObject(0x6d, -1.0f, -1.0f, 1, 2, 0);
        if (centre == NULL)
            break;
        unit = m_players[player.m_value]->createObject(0x27f, centre->m_z, centre->m_y, centre->m_z, 1);
        unit->enterCarrier(centre, 0);
        static_cast<TRIBE_Building_Object *>(centre)->ejectObject(unit, -1.0f, -1.0f);
        break;
    case 0x80:
        centre = m_players[player.m_value]->m_objects->findObject(0x6d, -1.0f, -1.0f, 1, 2, 0);
        if (centre == NULL)
            break;
        // TODO(decomp): each is made at (the centre's z, y, z), as the
        // executable passes them; the place doesn't count, since it goes in
        // at once.
        unit = m_players[player.m_value]->createObject(0x3a6, centre->m_z, centre->m_y, centre->m_z, 1);
        unit->enterCarrier(centre, 0);
        static_cast<TRIBE_Building_Object *>(centre)->ejectObject(unit, -1.0f, -1.0f);
        break;
    }
}


// 0x68af60
// 0.736: the calls, their arguments, the tests and the stores follow the
// executable's in order. The loops over a team's players count in shorts:
// with an int the compiler here unrolls them by four (0.65), where the
// executable walks them one by one; it still walks them with a down-counter
// and a pointer where this build indexes them (four forms tried: index,
// pointer, down-counting, short), and keeps its locals in other slots
// (layout only). The team's size a short as well (at most 9, so
// the same value): this build then counts each loop down from it with a
// moving pointer, as the executable does. The
// wonder's two notices cleared as two bytes (the executable's
// immediate word store; the union's short takes a register). The
// relics' count in a one-element array (lever ag, arr3).
// While no game is over (+0x78): under a time limit (+0x210 2) with its
// clock on (+0x21c), the warnings at 1000 and 500 seconds (0x8f, 0x90)
// and the clock counted down by twice the time step; under 1, the player
// of the best score wins with its allies (each player's score the mean of
// its own and its allied-victory allies'), the end 0x67. Then, for a
// relic victory (+0x214, the relics to hold) or a wonder's (+0x218, the
// wonders), the players grouped in teams (a player with allied victory on
// with those allied with it both ways that have it on too): a team that
// holds them all gets its countdown (the players' +0x212c and +0x2128),
// told and counted down by twice the time step (with the notices 0x72, 0x8d, 0x8e,
// and 0x74, 0x92, 0x93); out, its first player wins with its
// allies (0x65 for the relics, 0x66 for the wonder). A team that holds
// them no more has its countdown taken back (0x73, 0x75). Then
// BaseWorld's.
// 0.773, the teams' loop bound read once (lever el; the
// body never changes the players).
// `winner` declared at its block's top (declup).
// The first divergences are register choice: the
// executable spills `this` at the entry and reloads it, keeps the players'
// loop index scaled at each use (`[R + 8*R]`) where this build keeps a
// scaled copy (`lea R, [8*R]`), and orders the scores' table set-up
// differently. No call, test or store differs; layout only.
int World::checkGameOver()
{
    if (m_gameState == 0) {
        if (m_victoryType == 2 && m_isCountdownVictory) {
            float score = m_countdownClock;
            if (score < 1000.0f && !m_scoreBelow1000) {
                g_game->notify(0x8f, -1, 1000, 0, 0);
                score = m_countdownClock;
                m_scoreBelow1000 = true;
            }
            if (score < 500.0f && !m_scoreBelow500) {
                g_game->notify(0x90, -1, 500, 0, 0);
                score = m_countdownClock;
                m_scoreBelow500 = true;
            }
            if (score >= 1.0f) {
                score = score - m_worldTimeDeltaSeconds * 2.0f;
                m_countdownClock = score;
                if (score < 1.0f) {
                    WorldPlayer *winner = NULL;
                    int scores[9] = {-1, -1, -1, -1, -1, -1, -1, -1, -1};
                    for (unsigned int i = 1; i < m_players.size(); i++) {
                        scores[i] = m_players[i]->m_victoryConditions->getScore();
                        int count = 1;
                        if (m_players[i]->m_alliedVictory) {
                            for (unsigned int j = 1; j < m_players.size(); j++) {
                                if (i != j && m_players[i]->getRelation(WorldPlayerIndexIncludingGaia(j)) == 0 &&
                                    m_players[j]->getRelation(WorldPlayerIndexIncludingGaia(i)) == 0 &&
                                    m_players[j]->m_alliedVictory) {
                                    scores[i] += m_players[j]->m_victoryConditions->getScore();
                                    count++;
                                }
                            }
                        }
                        scores[i] /= count;
                    }
                    unsigned int count = m_players.size();
                    if (count > 1) {
                        int best = -1;
                        for (unsigned int i = 1; i < count; i++) {
                            if (scores[i] > best) {
                                winner = m_players[i].get();
                                best = scores[i];
                            }
                        }
                        if (winner != NULL) {
                            winner->winWithAllies();
                            m_victoryKind = 0x67;
                        }
                    }
                }
            }
        }
        if (m_artifactCount > 0 || m_ruinCount > 0) {
            unsigned int count = m_players.size();
            int teamSizes[9];
            int teamOf[9];
            if (count != 0) {
                for (unsigned int i = 0; i < count; i++)
                    teamSizes[i] = 0;
                for (unsigned int i = 0; i < count; i++)
                    teamOf[i] = -1;
            }
            WorldPlayer *teams[9][9];
            int teamCount = 0;
            for (unsigned int i = 1, iCount = m_players.size(); i < iCount; i++) {
                if (teamOf[i] != -1)
                    continue;
                WorldPlayer *player = m_players[i].get();
                teamOf[i] = teamCount;
                teams[teamCount][teamSizes[teamCount]++] = player;
                if (player->m_alliedVictory) {
                    for (unsigned int j = 1; j < m_players.size(); j++) {
                        if (teamOf[j] == -1 && m_players[j]->m_alliedVictory &&
                            m_players[i]->getRelation(WorldPlayerIndexIncludingGaia(j)) == 0 &&
                            m_players[j]->getRelation(WorldPlayerIndexIncludingGaia(i)) == 0) {
                            teamOf[j] = teamCount;
                            teams[teamCount][teamSizes[teamCount]++] = m_players[j].get();
                        }
                    }
                }
                teamCount++;
            }
            if (m_artifactCount > 0) {
                for (int team = 0; team < teamCount; team++) {
                    short size = teamSizes[team];
                    WorldPlayer **members = teams[team];
                    int relics[1] = {0};
                    for (short k = 0; k < size; k++) {
                        if (!members[k]->m_gameStatus)
                            relics[0] += (int)members[k]->m_attributes[7];
                    }
                    WorldPlayer *first = members[0];
                    if (relics[0] == m_artifactCount) {
                        if (first->m_artifactHeldTime == -1.0f) {
                            for (short k = 0; k < size; k++)
                                members[k]->m_attributes[55] = 1.0f;
                            if (m_victoryType == 0) {
                                unk_0x298 = 0x1000000;
                                if (g_game->getGameOptions().pointer->mGameMode == 10) {
                                    first->winWithAllies();
                                    m_victoryKind = 0x65;
                                }
                                else {
                                    float time;
                                    switch (g_game->getGameOptions().pointer->mMapSize) {
                                    case 0:
                                    case 1:
                                    case 2:
                                        time = 2000.0f;
                                        break;
                                    case 4:
                                        time = 3500.0f;
                                        break;
                                    case 5:
                                        time = 4000.0f;
                                        break;
                                    case 6:
                                        time = 5000.0f;
                                        break;
                                    default:
                                        time = 3000.0f;
                                        break;
                                    }
                                    WorldPlayer *viewed = getViewPlayer();
                                    if (viewed != NULL && viewed->isPlaying() && viewed->m_attributes[196] > 0.0f) {
                                        time += viewed->m_attributes[196];
                                        unk_0x298_0[0] = 1;
                                    }
                                    for (short k = 0; k < size; k++)
                                        members[k]->m_artifactHeldTime = time;
                                    g_game->notify(0x72, first->m_index, (int)time, 0, 0);
                                }
                            }
                        }
                        else if (first->m_artifactHeldTime >= 1.0f && m_victoryType == 0) {
                            unk_0x29b = true;
                            float time = first->m_artifactHeldTime - m_worldTimeDeltaSeconds * 2.0f;
                            for (short k = 0; k < size; k++)
                                members[k]->m_artifactHeldTime = time;
                            if (time < 1000.0f && !unk_0x298_0[2]) {
                                g_game->notify(0x8d, first->m_index, 1000, 0, 0);
                                unk_0x298_0[2] = 1;
                            }
                            if (time < 500.0f && !unk_0x298_0[1]) {
                                g_game->notify(0x8e, first->m_index, 500, 0, 0);
                                unk_0x298_0[1] = 1;
                            }
                            if (time < 1.0f) {
                                first->winWithAllies();
                                m_victoryKind = 0x65;
                            }
                            WorldPlayer *viewed = getViewPlayer();
                            if (viewed != NULL && viewed->isPlaying() && viewed->m_attributes[196] > 0.0f &&
                                !unk_0x298_0[0]) {
                                float extended = viewed->m_attributes[196] + time;
                                if (extended > 500.0f)
                                    unk_0x298_0[1] = 0;
                                if (extended > 1000.0f)
                                    unk_0x298_0[2] = 0;
                                unk_0x298_0[0] = 1;
                                for (short k = 0; k < size; k++)
                                    members[k]->m_artifactHeldTime = extended;
                            }
                        }
                    }
                    else if (first->m_artifactHeldTime != -1.0f) {
                        for (short k = 0; k < size; k++)
                            members[k]->m_attributes[55] = 0.0f;
                        if (m_victoryType == 0) {
                            for (short k = 0; k < size; k++)
                                members[k]->m_artifactHeldTime = -1.0f;
                            unk_0x29b = false;
                            g_game->notify(0x73, first->m_index, 0, 0, 0);
                        }
                    }
                }
            }
            if (m_ruinCount > 0) {
                for (int team = 0; team < teamCount; team++) {
                    short size = teamSizes[team];
                    WorldPlayer **members = teams[team];
                    int wonders = 0;
                    for (short k = 0; k < size; k++)
                        wonders += (int)members[k]->m_attributes[14];
                    if (wonders == m_ruinCount) {
                        WorldPlayer *first = members[0];
                        if (first->m_ruinHeldTime == -1.0f) {
                            float time = m_wonderCountdown;
                            m_wonderBelow500 = false;
                            m_wonderBelow1000 = false;
                            if (time < 1000.0f) {
                                m_wonderCountdown = 1000.0f;
                                time = 1000.0f;
                            }
                            if (time <= 1000.0f)
                                m_wonderBelow1000 = true;
                            if (time <= 500.0f)
                                m_wonderBelow500 = true;
                            for (short k = 0; k < size; k++)
                                members[k]->m_attributes[54] = 1.0f;
                            for (short k = 0; k < size; k++)
                                members[k]->m_ruinHeldTime = time;
                            g_game->notify(0x74, first->m_index, (int)time, 0, 0);
                        }
                        else if (first->m_ruinHeldTime >= 1.0f) {
                            float time = first->m_ruinHeldTime - m_worldTimeDeltaSeconds * 2.0f;
                            m_wonderCountdown = time;
                            for (short k = 0; k < size; k++)
                                members[k]->m_ruinHeldTime = time;
                            if (time < 1000.0f && !m_wonderBelow1000) {
                                g_game->notify(0x92, first->m_index, 1000, 0, 0);
                                m_wonderBelow1000 = true;
                            }
                            if (time < 500.0f && !m_wonderBelow500) {
                                g_game->notify(0x93, first->m_index, 500, 0, 0);
                                m_wonderBelow500 = true;
                            }
                            if (time < 1.0f) {
                                first->winWithAllies();
                                m_victoryKind = 0x66;
                            }
                        }
                    }
                    else {
                        WorldPlayer *first = members[0];
                        if (first->m_ruinHeldTime != -1.0f) {
                            for (short k = 0; k < size; k++)
                                members[k]->m_attributes[54] = 0.0f;
                            for (short k = 0; k < size; k++)
                                members[k]->m_ruinHeldTime = -1.0f;
                            g_game->notify(0x75, first->m_index, 0, 0, 0);
                        }
                    }
                }
            }
        }
    }
    return BaseWorld::checkGameOver();
}

// 0x68ac70
// 0.90 (two attempts): the bounds, tests, calls and their order follow the
// executable's; the frame's slots and the registers differ. 0.919 with
// the master and the first bounds in one-element arrays (levers ag/cs, arr3).
// The bounds are shorts (cut from the place 4 tiles each way), as the
// executable has them.
void World::clearUnderObject(WorldPlayerIndexIncludingGaia player, short masterId, float x, float y, bool remove)
{
    RGE_Master_Static_Object *master[1] = {m_players[player.m_value].get()->m_masterObjects[masterId]};
    if (master[0] == NULL)
        return;
    float radiusX = master[0]->m_radiusX;
    float radiusY = master[0]->m_radiusY;
    if (radiusX <= 0.0f && radiusY <= 0.0f)
        return;
    short fromX[1] = {(short)(x - 4.0f)};
    short fromY[1] = {(short)(y - 4.0f)};
    short toX = (short)(x + 4.0f);
    short toY = (short)(y + 4.0f);
    if (fromX[0] < 0)
        fromX[0] = 0;
    if (toX >= m_map->m_width)
        toX = (short)(m_map->m_width - 1);
    if (fromY[0] < 0)
        fromY[0] = 0;
    if (toY >= m_map->m_height)
        toY = (short)(m_map->m_height - 1);
    int keptGate = 0;
    for (short j = fromY[0]; j <= toY; j++) {
        RGE_Tile *tile = &m_map->m_tileRows[j][fromX[0]];
        for (short i = fromX[0]; i <= toX; i++, tile++) {
            for (int k = 0; k < tile->m_objectCount; k++) {
                RGE_Static_Object *object = tile->m_objectArray[k];
                RGE_Master_Static_Object *other = object->m_master;
                if (other->m_id == masterId)
                    continue;
                if (!other->m_canBeBuiltOn &&
                    !((master[0]->m_objectClass == 39 || master[0]->m_objectClass == 52) && other->m_objectClass == 27) &&
                    !(other->m_objectClass == 15 && object->m_hitPoints <= 1.0f))
                    continue;
                float dy = object->m_y - y;
                float dx = object->m_x - x;
                if (dy < 0.0f)
                    dy = -dy;
                if (dx < 0.0f)
                    dx = -dx;
                if (!(dx < other->m_radiusX + radiusX && dy < other->m_radiusY + radiusY))
                    continue;
                if (!remove && g_game->prog_mode.pointer->m_mode != 4) {
                    // A doppelganger (class 37) of the master 0x165 or 0x4a4
                    // is kept, the first one only: the master it stands for
                    // (+0xd0, read by name, the same offset in
                    // the browser).
                    short kind = static_cast<RGE_Doppleganger_Object *>(object)->m_originalMaster->m_id;
                    if (masterId == 50 || masterId == 0x4a3 || keptGate || other->m_objectClass != 37 ||
                        (kind != 0x165 && kind != 0x4a4))
                        object->flagForDeletion();
                    else
                        keptGate = 1;
                } else {
                    m_map->deleteObjectAt(tile, k);
                    k--;
                }
            }
        }
    }
}

// 0x68bc40
// The game's commands, for this world and the comm handler.
void World::createCommands(CommHandler *comm)
{
    m_commands = new TRIBE_Command(this, comm);
}

// 0x68bcf0
TechTreeLayout *World::makeTechTreeLayout(int civilization)
{
    if (m_techTreeHelp == NULL)
        return NULL;
    int count = const_cast<GameDataSet *>(g_game->getGameOptions().pointer->mrefDlcOptions.pointer->m_dataSet.pointer)
                    ->GetCivilizationCount();
    for (int i = 1; i <= count; i++) {
        if (i == civilization) {
            TechTreeLayout *layout = new TechTreeLayout(m_techTreeHelp, reinterpret_cast<int>(m_techTreeHelp));
            if (layout != NULL) {
                layout->unk_0x24 = civilization;
                if (layout->setCivilization(civilization) == 1) {
                    layout->clearPlaces();
                    layout->computePlaces();
                    return layout;
                }
            }
            break;
        }
    }
    return NULL;
}

// 0x68be50
// Exact, the price's test written again in the reset
// branch with its own return, as the executable keeps it (the same test and
// call, once on each path).
// 0.899: the switch, the arithmetic, the stores and the call follow the
// executable; it keeps the old price and the count in other frame slots
// and compares the reset price with the old one inside its branch.
void World::lowerPrice(unsigned char attribute)
{
    int *trades;
    float *price;
    float *adjustment;
    float start;
    switch (attribute) {
    case 1:
        trades = &m_woodPriceDelta;
        price = &m_woodPrice;
        adjustment = &m_oldWoodPriceAdj;
        start = 1.0f;
        break;
    case 0:
        trades = &m_foodPriceDelta;
        price = &m_foodPrice;
        adjustment = &m_oldFoodPriceAdj;
        start = 1.0f;
        break;
    case 2:
        trades = &m_stonePriceDelta;
        price = &m_stonePrice;
        adjustment = &m_oldStonePriceAdj;
        start = 1.3f;
        break;
    case 0x38:
        trades = &m_orePriceDelta;
        price = &m_orePrice;
        adjustment = &m_oldOrePriceAdj;
        start = 1.0f;
        break;
    default:
        return;
    }
    float oldPrice = *price;
    int count = --*trades;
    if (count == 0) {
        *adjustment = 0.0f;
        *price = start;
        if (*price != oldPrice)
            g_game->notify(0x80, attribute, 0, 0, 0);
        return;
    } else {
        float newAdjustment;
        float change;
        computePriceAdjustment(count, *adjustment, &newAdjustment, &change);
        *price -= change;
        *adjustment = newAdjustment;
        if (*price < m_minPrice)
            *price = m_minPrice;
    }
    if (*price != oldPrice)
        g_game->notify(0x80, attribute, 0, 0, 0);
}

// 0x68bfb0
void World::resetGame()
{
    if (m_aiExpert != NULL) {
        delete m_aiExpert;
        m_aiExpert = NULL;
    }
    if (m_aiScriptGlobals != NULL) {
        delete m_aiScriptGlobals;
        m_aiScriptGlobals = NULL;
    }
    BaseWorld::resetGame();
    if (m_triggerSystem != NULL) {
        delete m_triggerSystem;
        m_triggerSystem = NULL;
    }
}

// 0x68c030
Result World::initEffects(Stream *stream)
{
    Result result;
    m_effects = new TRIBE_Effects(&result, stream);
    return result;
}

// 0x68c110
void World::vfunc_7()
{
    if (m_treatyTimer != NULL) {
        m_treatyTimer->end(m_playerKinds, true);
        delete m_treatyTimer;
        m_treatyTimer = NULL;
    }
    m_cheatCodesUsed = 0;
}

// A write of the file, forced inline: the executable expands each such write
// with a flag on its returned Result (lever p, as view.cpp's readFile).
static __forceinline Result writeFile(TFile *file, const void *data, unsigned int size)
{
    return file->Write(data, size);
}

// 0x68c170
// 0.970: the writes, their order, sizes and the
// tests match the executable's. The byte writes go through writeFile, a
// forced inline: the executable's flag on each discarded Result comes from
// it (lever p).
void World::exportMap(const char *name)
{
    if (name == NULL || *name == 0 || m_map == NULL || m_map->m_height <= 0 || m_map->m_width <= 0)
        return;
    String path(name);
    SetExtension(path, ".exp");
    ref_ptr<TFile> file;
    g_fileSystem->CreateFile(&file, path.cString(), StoragePoint::SAVEGAMES, 0x3000a);
    if (file.pointer == NULL)
        return;
    file.pointer->Write(&m_map->m_height);
    file.pointer->Write(&m_map->m_width);
    int terrains = m_map->mNumValidTerrainTypes;
    file.pointer->Write(&terrains);
    for (unsigned int i = 0; i < (unsigned int)m_map->mNumValidTerrainTypes; i++) {
        RGE_Tile_Set *terrain = &m_map->m_terrainTypes[(unsigned char)i];
        if (terrain->m_enabled == 0) {
            unsigned char loaded = 0;
            writeFile(file.pointer, &loaded, 1);
        } else {
            unsigned char loaded = 1;
            writeFile(file.pointer, &loaded, 1);
            writeFile(file.pointer, m_map->m_terrainTypes[(unsigned char)i].m_name, 13);
        }
    }
    for (int y = 0; y < m_map->m_height; y++) {
        for (int x = 0; x < m_map->m_width; x++) {
            unsigned char kind = m_map->m_tileRows[y][x].m_terrain;
            writeFile(file.pointer, &kind, 1);
        }
    }
    unsigned char height;
    for (int y = 0; y < m_map->m_height; y++) {
        for (int x = 0; x < m_map->m_width; x++) {
            height = m_map->m_tileRows[y][x].m_height;
            writeFile(file.pointer, &height, 1);
        }
        writeFile(file.pointer, &height, 1);
    }
    for (int x = 0; x < m_map->m_width; x++) {
        height = m_map->m_tileRows[m_map->m_height - 1][x].m_height;
        writeFile(file.pointer, &height, 1);
    }
    writeFile(file.pointer, &height, 1);

    int trees = 0;
    RGE_Static_Object **objects = m_players[0]->m_objects->m_list;
    int count = m_players[0]->m_objects->m_count;
    for (int i = 0; i < count; i++) {
        if (objects[i]->m_master->m_objectClass == 15)
            trees++;
    }
    objects = m_players[0]->m_sleepingObjects->m_list;
    count = m_players[0]->m_sleepingObjects->m_count;
    for (int i = 0; i < count; i++) {
        if (objects[i]->m_master->m_objectClass == 15)
            trees++;
    }
    writeFile(file.pointer, &trees, 4);
    objects = m_players[0]->m_objects->m_list;
    count = m_players[0]->m_objects->m_count;
    for (int i = 0; i < count; i++) {
        if (objects[i]->m_master->m_objectClass == 15) {
            writeFile(file.pointer, &objects[i]->m_y, 4);
            writeFile(file.pointer, &objects[i]->m_x, 4);
        }
    }
    objects = m_players[0]->m_sleepingObjects->m_list;
    count = m_players[0]->m_sleepingObjects->m_count;
    for (int i = 0; i < count; i++) {
        if (objects[i]->m_master->m_objectClass == 15) {
            writeFile(file.pointer, &objects[i]->m_y, 4);
            writeFile(file.pointer, &objects[i]->m_x, 4);
        }
    }
}

// std::array<int, 8>::fill as the executable calls it once in new_game (the
// players' teams cleared): a copy the compiler kept out of line there, its
// budget spent (lever cm). The same code, called.
struct OutOfLineTeams : std::array<int, 8> {
    __declspec(noinline) void fill(const int &value);
};

// 0x68c9c0
void OutOfLineTeams::fill(const int &value)
{
    std::array<int, 8>::fill(value);
}

// 0x68c9f0
WorldPlayerIndexIncludingGaia World::getLastPlayerIndex()
{
    return WorldPlayerIndexIncludingGaia(m_players.size() - 1);
}

// 0x68ca10
WorldPlayerIndexIncludingGaia World::getPlayerEnd()
{
    return WorldPlayerIndexIncludingGaia(m_players.size());
}

// 0x68ca30
int World::getPlayerTeam(WorldPlayerIndexIncludingGaia player)
{
    return m_playerTeams[player.m_value - 1];
}

// 0x68ca50
void World::getPrice(unsigned char attribute, float *price)
{
    switch (attribute) {
    case 0:
        *price = m_foodPrice;
        break;
    case 1:
        *price = m_woodPrice;
        break;
    case 2:
        *price = m_stonePrice;
        break;
    case 0x38:
        *price = m_orePrice;
        break;
    default:
        *price = -1.0f;
        break;
    }
}

// 0x68ccb0
// A number of the market's for a resource (0 +0x270, 1 +0x26c, 2 +0x274, 0x38
// +0x278; 0 for another).
int World::getWorldInventory(unsigned char attribute)
{
    switch (attribute) {
    case 0:
        return m_worldInventory[1];
    case 1:
        return m_worldInventory[0];
    case 2:
        return m_worldInventory[2];
    case 0x38:
        return m_worldInventory[3];
    }
    return 0;
}

// 0x68cd50
// 0.975, the price's test written again in the reset
// branch with its own return, as the executable keeps it (the same test and
// call, once on each path). The rest: the executable loads the price and
// adds the change, this build the reverse (the same sum; `change + *price`,
// `+change` and a named old price tried; layout only).
// 0.899: the switch, the arithmetic, the stores and the call follow the
// executable; it keeps the old price and the count in other frame slots
// and compares the reset price with the old one inside its branch.
void World::raisePrice(unsigned char attribute)
{
    int *trades;
    float *price;
    float *adjustment;
    float start;
    switch (attribute) {
    case 1:
        trades = &m_woodPriceDelta;
        price = &m_woodPrice;
        adjustment = &m_oldWoodPriceAdj;
        start = 1.0f;
        break;
    case 0:
        trades = &m_foodPriceDelta;
        price = &m_foodPrice;
        adjustment = &m_oldFoodPriceAdj;
        start = 1.0f;
        break;
    case 2:
        trades = &m_stonePriceDelta;
        price = &m_stonePrice;
        adjustment = &m_oldStonePriceAdj;
        start = 1.3f;
        break;
    case 0x38:
        trades = &m_orePriceDelta;
        price = &m_orePrice;
        adjustment = &m_oldOrePriceAdj;
        start = 1.0f;
        break;
    default:
        return;
    }
    float oldPrice = *price;
    int count = ++*trades;
    if (count == 0) {
        *adjustment = 0.0f;
        *price = start;
        if (*price != oldPrice)
            g_game->notify(0x80, attribute, 0, 0, 0);
        return;
    } else {
        float newAdjustment;
        float change;
        computePriceAdjustment(count, *adjustment, &newAdjustment, &change);
        *price += change;
        *adjustment = newAdjustment;
        if (*price > m_maxPrice)
            *price = m_maxPrice;
    }
    if (*price != oldPrice)
        g_game->notify(0x80, attribute, 0, 0, 0);
}

// 0x68cb20
// TODO(decomp): the amounts 0 and 1 are asked for and not used.
int World::getPlayerStatTotal(WorldPlayerIndexIncludingGaia player)
{
    if (player.m_value != 0 && player.m_value < m_players.size()) {
        WorldPlayer *worldPlayer = m_players[player.m_value].get();
        if (worldPlayer != NULL && worldPlayer->m_victoryConditions != NULL) {
            worldPlayer->m_victoryConditions->getEntryAmount(0);
            int razed = worldPlayer->m_victoryConditions->getEntryAmount(0x1f);
            worldPlayer->m_victoryConditions->getEntryAmount(1);
            return worldPlayer->m_victoryConditions->getEntryAmount(0x50) + razed;
        }
    }
    return -1;
}

// 0x68cb90
// Exact (0.970 with std::max's arguments as (other, best), which
// the compiler folds to `other` after the `other >= best` test; the same value
// either way). The totals are asked for with the index type, the result an
// int; std::max's reference to `best` is the executable's stack
// cookie.
int World::isTopOfTeam(WorldPlayerIndexIncludingGaia player)
{
    int first = 1;
    if (player.m_value != 0 && (unsigned int)player.m_value < m_players.size()
        && m_players[player.m_value].get() != NULL) {
        short team = (short)getPlayerTeam(player);
        if (team >= 1) {
            int total = getPlayerStatTotal(player);
            int best = total;
            if (total > 0) {
                for (unsigned int i = 1; i < m_players.size(); i++) {
                    if ((short)getPlayerTeam(WorldPlayerIndexIncludingGaia(i)) == team) {
                        int other = getPlayerStatTotal(WorldPlayerIndexIncludingGaia(i));
                        if (other >= best) {
                            best = (std::max)(other, best);
                            if (i < (unsigned int)player.m_value)
                                first = 0;
                        }
                    }
                }
                if (best == total && first == 1)
                    return 1;
            }
        }
    }
    return 0;
}

// 0x68ceb0
// 0.974 with the success returned as Result with a place, rule 19.
// The game's master player is type 1; the others are the engine's.
Result World::initPlayerType(Stream *stream, short index, int type)
{
    if (type == 1) {
        Result result;
        m_masterPlayers[index] = new TRIBE_Master_Player(&result, stream);
        RESULT_CHECK(result);
        RESULT_CHECK(m_masterPlayers[index]->loadObjects(stream, &m_sprites, &m_sounds));
    } else {
        return BaseWorld::initPlayerType(stream, index, type);
    }
    return Result("", 0);
}

// 0x68d100
// Same 1.000: the two constructors' results
// are locals of the function's own scope, not of blocks.
// The base world's parts, then the world's own: the object at +0x204, six
// numbers (+0x27c to +0x294), and the object at +0x2a8; the rest of the
// settings take their defaults.
Result World::loadDatFile(Stream *stream, CommHandler *comm, bool unk)
{
    RESULT_CHECK(BaseWorld::loadDatFile(stream, comm, unk));
    Result result;
    m_techTree = new TechTree(&result, stream, this);
    RESULT_CHECK(result);
    RESULT_CHECK(stream->Read(&m_timeSlice, 4));
    RESULT_CHECK(stream->Read(&m_unitKillRate, 4));
    RESULT_CHECK(stream->Read(&m_unitKillTotal, 4));
    RESULT_CHECK(stream->Read(&m_unitHitPointRate, 4));
    RESULT_CHECK(stream->Read(&m_unitHitPointTotal, 4));
    RESULT_CHECK(stream->Read(&m_razingKillRate, 4));
    RESULT_CHECK(stream->Read(&m_razingKillTotal, 4));
    m_marketTradeCounts[8] = 0;
    Result layoutResult;
    m_techTreeHelp = new TechTreeLayout(&layoutResult, stream, 0);
    RESULT_CHECK(layoutResult);
    m_victoryType = 0;
    m_artifactCount = 0;
    m_ruinCount = 0;
    m_isCountdownVictory = false;
    m_countdownClock = 0;
    m_scoreDisplayOn = false;
    m_timeDisplayOn = 0;
    m_marketPrices[0] = 1.0f;
    m_marketPrices[1] = 0.2f;
    m_marketPrices[2] = 99.99f;
    m_marketPrices[3] = 0.01f;
    m_marketPrices[4] = 1.0f;
    m_marketPrices[5] = 1.0f;
    m_marketPrices[6] = 1.3f;
    m_marketPrices[7] = 1.0f;
    for (int i = 0; i < 8; i++)
        m_marketTradeCounts[i] = 0;
    for (int i = 0; i < 4; i++)
        m_worldInventory[i] = 2000;
    unk_0x298 = 0;
    unk_0x29c = 0;
    m_wonderCountdown = 5500.0f;
    return Result("", 0);
}

// 0x68d6e0
// The terrains the world keeps (+0x180, a short) of the data set's table.
Result World::createMap(Stream *stream)
{
    unsigned int terrainTableSize = m_dlcOptions.pointer->m_dataSet.pointer->m_terrainTableSize;
    Result result;
    m_map = new TRIBE_Map(&result, (short)m_terrainCount, terrainTableSize, stream, &m_sounds, true);
    return result;
}

// 0x7d4360 (the only code of the game's map sizes by width kept here; its
// address lies among the maths' files)
// A map's width as the game options' number of its size, -1 for none.
static int getMapSizeOfWidth(int width)
{
    switch (width) {
    case 0x78:
        return 0;
    case 0x90:
        return 1;
    case 0xa8:
        return 2;
    case 200:
        return 3;
    case 0xdc:
        return 4;
    case 0xf0:
    case 0xff:
        return 5;
    case 0x1c2:
    case 0x1e0:
        return 6;
    }
    return -1;
}

// 0x68d7f0
// The computers' setup is 0x68ddb0's body, which the executable expands
// here.
Result World::loadOrCreateScenarioEditorScenario(const ref_ptr<GameOptions> &options, unsigned int seed,
                                                 unsigned char baseTerrain)
{
    RESULT_CHECK(BaseWorld::loadOrCreateScenarioEditorScenario(options, seed, baseTerrain));
    unk_0x298 = 0;
    unk_0x29c = 0;
    m_wonderCountdown = 5500.0f;
    for (unsigned int i = 1; i < m_players.size(); i++) {
        m_players[i]->m_attributes[0] = 200.0f;
        m_players[i]->m_attributes[1] = 200.0f;
        m_players[i]->m_attributes[3] = 100.0f;
        m_players[i]->m_attributes[2] = 100.0f;
        m_players[i]->m_attributes[56] = 100.0f;
        if (m_players[i]->m_attributes[32] < 25.0f)
            m_players[i]->m_attributes[32] = (float)g_game->getGameOptions().pointer->mPopulationLimit;
    }
    if (m_aiExpert != NULL) {
        defineAIScriptPlayerNames(0, 0, NULL);
        for (unsigned int i = 1; i < m_players.size(); i++) {
            WorldPlayer *player = m_players[i].get();
            if (player->isComputer() != 0) {
                Result checked = player->setupAiForContent(m_dlcOptions.pointer);
                if (checked.failure)
                    return checked;
                checked.inspected = true;
            }
        }
    }
    if (m_triggerSystem == NULL)
        m_triggerSystem = new TriggerSystem(this);
    return Result("", 0);
}

// 0x68dc00
// The game options' map size from the map just read.
Result World::loadScenario(const ref_ptr<ScenarioServer> &server, bool forRandomMap)
{
    RESULT_CHECK(BaseWorld::loadScenario(server, forRandomMap));
    int mapSize = getMapSizeOfWidth(m_map->m_width);
    g_game->getGameOptions().pointer->mMapSize = mapSize;
    return Result("", 0);
}

// 0x68fbc0
// The world's part of the AI log: the first time, a banner with the time
// the game started, the number of players (Gaia not counted), and the
// scenario's name, or for a random map its size, its type and the victory
// condition by their strings' numbers.
void World::writeAILog(FILE *file, int first)
{
    if (file == NULL || first != 1)
        return;
    fprintf(file, "\n\n\n*****************************************************\n");
    time_t now;
    time(&now);
    fprintf(file, "AI Log file for Game Started %s", asctime(gmtime(&now)));
    fprintf(file, "Number Players:          %d\n", (int)m_players.size() - 1);
    TribeScenario *game = scenario();
    if (game->m_scenarioName.Length() != 0) {
        fprintf(file, "Scenario:                %s\n", game->m_scenarioName.cString());
        return;
    }
    char text[256];
    g_game->get_string(g_game->getGameOptions().pointer->mMapSize + 0x2973, text, 0x100);
    fprintf(file, "Map Size:                %s\n", text);
    g_game->get_string(g_game->getGameOptions().pointer->getMapType() + 0x296a, text, 0x100);
    fprintf(file, "Map Type:                %s\n", text);
    g_game->get_string(g_game->getGameOptions().pointer->mVictory.m_type + 0x28a6, text, 0x100);
    fprintf(file, "Victory Condition:       %s\n", text);
}

// 0x68fde0
// 0.947 (Gaia and the civilization's master
// player read again at each use, lever m): the base's slot 31 is called out of
// line, as there; the copies, upgrades and ages follow the executable's in
// order; the rest is registers and slots (layout only). The
// count's test with the index first (lever ll), the
// master in a one-element array (lever cs, arr3).
bool World::setupGaiaForScenario()
{
    BaseWorld::setupGaiaForScenario();
    if (m_scenario.pointer == NULL || m_players[0].get() == NULL)
        return false;
    int age = m_scenario.pointer->getPlayerStartingAge(8);
    if (age >= 0) {
        int civilization = m_scenario.pointer->getPlayerCivilization(g_gaiaScenarioPlayerIndex);
        m_players[0].get()->m_culture = m_masterPlayers[civilization]->m_culture;
        short count = m_masterPlayers[civilization]->m_masterObjectCount;
        for (int i = 0; i < count; i++) {
            RGE_Master_Static_Object *object[1] = {m_masterPlayers[civilization]->m_masterObjects[i]};
            if (object[0] != NULL && (civilization == 0 || !isClassKeptForGaia(object[0]->m_objectClass))) {
                RGE_Master_Static_Object **own = m_players[0].get()->m_masterObjects;
                if (own[i] == NULL || i >= m_players[0].get()->m_masterObjectCount) {
                    m_players[0].get()->m_masterObjects[i] = object[0]->copy();
                } else {
                    RGE_Player_Object_List *objects = m_players[0].get()->m_objects;
                    if (objects != NULL) {
                        RGE_Static_Object **list = objects->m_list;
                        int objectCount = objects->m_count;
                        for (int j = 0; j < objectCount; j++) {
                            if (list[j]->m_master->m_id == i)
                                list[j]->upgradeTo(object[0]);
                        }
                        own = m_players[0].get()->m_masterObjects;
                    }
                    unsigned char keep56 = object[0]->m_hiddenInEditor;
                    short keep14 = object[0]->m_baseId;
                    own[i]->upgradeTo(object[0]);
                    object[0]->m_hiddenInEditor = keep56;
                    object[0]->m_baseId = keep14;
                }
            }
        }
        switch (age) {
        case 3:
            m_players[0].get()->researchAgesUpTo(0x19);
            return true;
        case 4:
            m_players[0].get()->researchAgesUpTo(0x17);
            return true;
        case 5:
            m_players[0].get()->researchAgesUpTo(0x18);
            return true;
        case 6:
            m_players[0].get()->researchAgesUpTo(0x27);
            break;
        }
    }
    return true;
}

// 0x68ddb0
Result World::setupComputerPlayersAi()
{
    defineAIScriptPlayerNames(0, 0, NULL);
    for (unsigned int i = 1; i < m_players.size(); i++) {
        WorldPlayer *player = m_players[i].get();
        if (player->isComputer() != 0) {
            Result checked = player->setupAiForContent(m_dlcOptions.pointer);
            if (checked.failure)
                return checked;
            checked.inspected = true;
        }
    }
    return Result("", 0);
}

// 0x68df70
// The AI flag's read checked success-if, failure-else
// (RESULT_CHECK_ELSE, tools/greedy/elsegreedy.py): 0.971.
// The calls, reads, version tests and stores
// follow the executable's in order. The byte read through its address is
// an array of one: the executable keeps it under the stack cookie (-0x11)
// as /GS does a byte buffer, which puts every result's slot 4 bytes off.
// Left: the AI's result 4 bytes off and the replay flag's test (layout
// only). The defaults' three short stores written as two
// byte stores each, which the compiler joins into the executable's
// immediate word stores (a short or a cast pointer takes a register).
// What save (0x697800) writes, read back in its order and sizes, and what
// a save of an older version lacks set to the defaults the reads test for.
// The world's object list (+0x2ac) is made anew and the game's countdowns
// cleared first. The computer players' AI, when the save has it, is made
// from the stream and its scripts' names defined again as createAi does,
// with the map's symbols and the players' names. The game options' values
// a saved game keeps are set back on the game's options (before 11.46 the
// visibility and the fog come from the map's flags); a treaty of another
// length than the one on is ended, and one longer than the time gone is
// begun anew. The chat's lines are put back (and dropped again while a
// recorded game is replayed). A save of a version up to 12.3 has one byte
// more behind the teams, read and not used.
// The divergences are frame and register choice only: the
// frame is 4 bytes larger here; the replay flag (+0x9f5) is loaded into a
// register and tested where this build compares the byte in memory; the
// chat's lines' conditional temporary's flag is kept in a frame byte
// there and in a register here; the treaty's time product (0xea60) is
// computed before its test there and after it here. A
// `/d2SSAOptimizer-` reading (0.990) points at the same spill slots; no
// source form found (one look, no try).
// The scenario mode's test kept in a bool of its own
// (`scenarioMode`, a byte as the executable stores it, not flag[0], an
// int, reused): the exception states agree all through (176 each,
// none diverging).
// The executable tests the AI flag's read failure-first
// (`je` over an inline failure path) where this build's else form jumps
// out; the failure-first form with a const or plain Result gives 0.901,
// the else form without const 0.971. Left: the frame 8 bytes
// larger, the parameters' and the object list's spill slots (layout only,
// two tries).
Result World::load(Stream *stream, int mpSave)
{
    if (m_wonders != NULL) {
        delete m_wonders;
        m_wonders = NULL;
    }
    unsigned char flag[1];
    m_wonders = new RGE_Object_List();
    for (unsigned int i = 0; i < 9; i++)
        g_game->resetCountdown(WorldPlayerIndexIncludingGaia(i));

    int hasAi;
    RESULT_CHECK_ELSE(stream->Read(&hasAi, 4));
    if (hasAi) {
        Result result;
        m_aiExpert = new AIExpert(&result, stream);
        RESULT_CHECK(result);
        m_aiScriptGlobals = new AIScriptGlobals(&result, stream, this, m_aiExpert);
        RESULT_CHECK(result);
        defineAIScriptLanguage(this, m_aiExpert);
        defineAIScriptActions(this, m_aiExpert);
        defineAIScriptDataNames(this, m_aiExpert);
        g_randomMapInfo.defineAiSymbols(m_aiExpert);
        if (m_dlcOptions.pointer->m_dataSet.pointer->m_id == 1) {
            defineAIScriptExpansionNames1(this, m_aiExpert);
            defineAIScriptExpansionNames2(this, m_aiExpert);
        }
        m_aiExpert->updateFacts();
        defineAIScriptPlayerNames(1, 0, NULL);
    }
    RESULT_CHECK(BaseWorld::load(stream, mpSave));

    RESULT_CHECK(stream->Read(&m_victoryType, 4));
    RESULT_CHECK(stream->Read(&m_artifactCount, 4));
    RESULT_CHECK(stream->Read(&m_ruinCount, 4));
    RESULT_CHECK(stream->Read(&m_isCountdownVictory, 1));
    RESULT_CHECK(stream->Read(&m_countdownClock, 4));
    RESULT_CHECK(ReadWithTypeConversion<unsigned char>("", 0, "&mScoreDisplayOn", stream, &m_scoreDisplayOn));
    RESULT_CHECK(ReadWithTypeConversion<unsigned char>("", 0, "&mTimeDisplayOn", stream, &m_timeDisplayOn));
    RESULT_CHECK(stream->Read(&m_controllingComputerPlayer, 1));
    RESULT_CHECK(stream->Read(&m_startDefaultPrice, 4));
    RESULT_CHECK(stream->Read(&m_minPrice, 4));
    RESULT_CHECK(stream->Read(&m_maxPrice, 4));
    RESULT_CHECK(stream->Read(&m_priceDelta, 4));
    RESULT_CHECK(stream->Read(&m_woodPrice, 4));
    RESULT_CHECK(stream->Read(&m_foodPrice, 4));
    RESULT_CHECK(stream->Read(&m_stonePrice, 4));
    RESULT_CHECK(stream->Read(&m_orePrice, 4));
    RESULT_CHECK(stream->Read(&m_woodPriceDelta, 4));
    RESULT_CHECK(stream->Read(&m_oldWoodPriceAdj, 4));
    RESULT_CHECK(stream->Read(&m_stonePriceDelta, 4));
    RESULT_CHECK(stream->Read(&m_oldStonePriceAdj, 4));
    RESULT_CHECK(stream->Read(&m_foodPriceDelta, 4));
    RESULT_CHECK(stream->Read(&m_oldFoodPriceAdj, 4));
    RESULT_CHECK(stream->Read(&m_orePriceDelta, 4));
    RESULT_CHECK(stream->Read(&m_oldOrePriceAdj, 4));
    RESULT_CHECK(stream->Read(&m_lastTradeUpdateTime, 4));
    RESULT_CHECK(stream->Read(&m_worldInventory[0], 4));
    RESULT_CHECK(stream->Read(&m_worldInventory[1], 4));
    RESULT_CHECK(stream->Read(&m_worldInventory[2], 4));
    RESULT_CHECK(stream->Read(&m_worldInventory[3], 4));
    if (g_readVersion >= 10.52f) {
        RESULT_CHECK(stream->Read(flag, 1));
        if (flag[0])
            g_game->getGameOptions().pointer->setGameMode(2);
        RESULT_CHECK(stream->Read(flag, 1));
        if (flag[0])
            g_game->getGameOptions().pointer->setGameMode(1);
    }
    if (g_readVersion >= 11.61f) {
        RESULT_CHECK(stream->Read(&unk_0x298_0[0], 1));
    } else {
        unk_0x298_0[0] = 0;
    }
    if (g_readVersion >= 11.23f) {
        RESULT_CHECK(stream->Read(&unk_0x298_0[1], 1));
        RESULT_CHECK(stream->Read(&unk_0x298_0[2], 1));
    } else {
        // Both bytes cleared; the compiler joins them into one short store
        // (+0x299, unaligned), as the executable has it.
        unk_0x298_0[1] = 0;
        unk_0x298_0[2] = 0;
    }
    if (g_readVersion >= 11.31f) {
        RESULT_CHECK(stream->Read(&m_scoreBelow500, 1));
        RESULT_CHECK(stream->Read(&m_scoreBelow1000, 1));
    } else {
        m_scoreBelow500 = false;
        m_scoreBelow1000 = false;
    }
    if (g_readVersion >= 11.59f) {
        RESULT_CHECK(stream->Read(&m_wonderBelow500, 1));
        RESULT_CHECK(stream->Read(&m_wonderBelow1000, 1));
    } else {
        m_wonderBelow500 = false;
        m_wonderBelow1000 = false;
    }
    if (g_readVersion >= 11.66f) {
        RESULT_CHECK(stream->Read(&m_wonderCountdown, 4));
    } else {
        m_wonderCountdown = 5500.0f;
    }
    delete m_triggerSystem;
    Result result;
    m_triggerSystem = new TriggerSystem(&result, stream, this);
    RESULT_CHECK(result);
    if (g_readVersion >= 11.28f) {
        for (unsigned int i = 0; i < 8; i++)
            // The unsigned char instance 0x613d00 (callscan TARG),
            // a team byte zero-extended (the char one, 0x613b90, sign-extends).
            RESULT_CHECK(ReadWithTypeConversion<unsigned char>("", 0, "& playerTeams[ i ]", stream, &m_playerTeams[i]));
        if (g_readVersion <= 12.3f) {
            flag[0] = 0;
            RESULT_CHECK(stream->Read(flag, 1));
        }
    }
    if (g_readVersion >= 11.46f) {
        int visibility;
        RESULT_CHECK(stream->Read(&visibility, 4));
        g_game->getGameOptions().pointer->mVisibility = visibility;
        int fogOfWar;
        RESULT_CHECK(stream->Read(&fogOfWar, 4));
        g_game->getGameOptions().pointer->mFogOfWarEnabled = fogOfWar != 0;
    } else {
        g_game->getGameOptions().pointer->mVisibility = m_map->m_mapVisibleFlag;
        g_game->getGameOptions().pointer->mFogOfWarEnabled = m_map->m_fogFlag != 0;
    }
    if (g_readVersion >= 11.47f) {
        int mapSize;
        RESULT_CHECK(stream->Read(&mapSize, 4));
        g_game->getGameOptions().pointer->mMapSize = mapSize;
    }
    if (g_readVersion >= 11.5f) {
        int populationLimit;
        RESULT_CHECK(stream->Read(&populationLimit, 4));
        g_game->getGameOptions().pointer->mPopulationLimit = populationLimit;
    }
    if (g_readVersion >= 11.6f) {
        RESULT_CHECK(stream->Read(flag, 1));
        g_game->getGameOptions().pointer->setGameMode(flag[0]);
    }
    if (g_readVersion >= 11.64f) {
        RESULT_CHECK(stream->Read(flag, 1));
        g_game->getGameOptions().pointer->mTeamsLocked = flag[0] != 0;
    }
    if (g_readVersion >= 11.96f) {
        RESULT_CHECK(stream->Read(flag, 1));
        g_game->getGameOptions().pointer->mTreatyLength = flag[0];
        TreatyTimer *treaty = m_treatyTimer;
        if (treaty != NULL && treaty->m_length / 60 != flag[0]) {
            m_treatyTimer->end(m_playerKinds, true);
            delete m_treatyTimer;
            m_treatyTimer = NULL;
            treaty = NULL;
        }
        if (flag[0] != 0 && flag[0] * 60000u > m_worldTime && treaty == NULL) {
            m_treatyTimer = new TreatyTimer(flag[0]);
            m_treatyTimer->begin(m_playerKinds, m_worldTime);
        }
    }
    if (g_readVersion >= 11.97f)
        RESULT_CHECK(stream->Read(&m_cheatCodesUsed, 4));

    // The chat's lines, oldest first.
    int lineCount = 0;
    if (g_readVersion >= 11.67f)
        RESULT_CHECK(stream->Read(&lineCount, 4));
    g_chat->ClearLines();
    g_lastRecordedChatLine = 0;
    for (int i = 0; i < lineCount; i++) {
        int length;
        RESULT_CHECK(stream->Read(&length, 4));
        if (length > 0) {
            String text;
            text.SetLength(length, ' ');
            RESULT_CHECK(stream->Read(text.m_Data, length));
            g_chat->addMessage(NULL, text.m_Data, g_nullCommPlayerIndexIncludingGaia, 2, 1, 0);
            g_lastRecordedChatLine++;
        }
    }
    if (g_commHandler->m_commandLog.m_replaying) {
        g_chat->ClearLines();
        g_lastRecordedChatLine = 0;
    }
    m_regionMaps->addFor(m_players[0]->m_masterObjects[0x53]);
    m_regionMaps->addFor(m_players[0]->m_masterObjects[0x217]);
    bool scenarioMode = g_readVersion >= 11.7f && g_game->getGameOptions().pointer->isScenarioMode();
    if (scenarioMode)
        setupGaiaForScenario();
    return Result("", 0);
}

// The game's modes that play a scenario: 5, 3 and 4, tested in that order
// (GameOptions' inline, see above).
static inline bool isScenarioMode(int mode)
{
    return mode == 5 || mode == 3 || mode == 4;
}

// The text of a key of the string tables, or "". Inline: the binary
// expands it (as statusmessagescreen.cpp's).
static inline const char *localizedString(const char *key)
{
    const char *text = g_localization->GetString(key);
    return text != NULL ? text : "";
}

// The text of a game text's number in the player's language, "" for none
// (-2) or when there is no such text. Inline.
static inline const char *localizedText(int id)
{
    if (id == -2)
        return "";
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// Whether two comm players are on one side: both play, and they have the
// same place in the world or their places are allied. Inline: the binary
// expands it in the chat's setup (each player's 0x598800 is asked twice).
static inline bool areTeammates(CommPlayer *a, CommPlayer *b)
{
    if (!a->isPlaying() || !b->isPlaying())
        return false;
    WorldPlayerIndexIncludingGaia placeA = a->getWorldPlayerIndex();
    WorldPlayerIndexIncludingGaia placeB = b->getWorldPlayerIndex();
    return placeB.m_value == placeA.m_value
           || static_cast<World *>(g_game->world.get())->areAllies(placeA, placeB);
}

// The world's player of a place. The binary keeps every index in a
// temporary of its own: the vector's accessor takes the TypedIndex by
// value.
static inline WorldPlayer *worldPlayer(BaseWorld *world, WorldPlayerIndexIncludingGaia index)
{
    return world->m_players[index.m_value].get();
}

// The same for a place counted without Gaia's (the accessor adds one).
static inline WorldPlayer *worldPlayerNoGaia(BaseWorld *world, WorldPlayerIndexIncludingGaia index)
{
    return world->m_players[index.m_value + 1].get();
}

#define PLAYER(i) worldPlayer(this, WorldPlayerIndexIncludingGaia(i))
#define PLAYER_NO_GAIA(i) worldPlayerNoGaia(this, i)

// ===========================================================================
// World::new_game, first half
// ===========================================================================

// A run of bytes cleared one by one: the compiler makes the loop the
// executable's inline rep stosd, then rep stosb of the size's last two bits.
static inline void clearBytes(void *block, unsigned int size)
{
    unsigned char *byte = static_cast<unsigned char *>(block);
    for (unsigned int i = 0; i < size; i++)
        byte[i] = 0;
}

// A temporary copied in as the executable copies it (String's copy
// assignment, 0x432970), never moved (lever k).
template <class T>
static __forceinline const T &copyOf(const T &value)
{
    return value;
}

// 0x68ffd0
// A scenario's score victory (case 3) jumps here into the score
// mode's (7) last test and store (`if (... < 500) m_scoreBelow500`), a
// cross-jump the executable does not make (it keeps both copies, the
// values in other registers); the tests written against the member or the
// local, either sense, two tries: no change (layout only). Tried: mode
// 7's stored value in a float local of its own (the executable's second
// conversion in xmm2), compared at its 500 test: 0.878, no change; layout.
// The logged values passed as temporaries (`+i`, `+y` at two of its logs): a
// named local's address given to the log makes this build add a frame cookie
// or slot the executable does not have.
// The game's start in this world, after BaseWorld's (0x732ba0): the allies'
// flares, the chat's destinations, the game's description for the scenario,
// the victory, and the setup of the modes King of the Hill, Capture the
// Relic and Defend the Wonder; then the modes' rules, the players' resources
// and starting objects, and the content's files.
//
// 0.876, 6,424 instructions against 6,403 (the team's civilizations
// cleared byte by byte: the executable's rep stos): the calls, their arguments and
// the tests follow the executable's. What differs: the frame (the executable
// keeps `this` and more of the locals in other slots, and spills `this`);
// the destructors of the options' temporaries and of Result, which the
// executable calls out of line late in the function (0x430cb0, 0x42bab0:
// its inlining budget ran out) where this build expands some; and the map
// style's text, whose three calls of 0x540d50 the executable merges into
// one (each branch copying its own text, so that the branches
// end alike, merges nothing here: 0.854). The executable also calls the
// players' index's post-increment out of line (0x689050, thirteen times);
// that instance declared extern (LIBRARY_INSTANCE) applies to
// the whole file, and TreatyTimer::getAllies, which the executable expands,
// falls to 0.811, this function to 0.837. Not kept. With
// getAllies' step written `i.unk_0x0++` (no drop there) the thirteen calls
// match, but this build gives each loop's index and each call's returned
// copy a frame slot of its own where the executable shares two (-0x14d4,
// -0x14d0): 6,575 instructions, 0.837; one index declared for all the
// loops, 0.849. Not kept (two attempts). The map
// style's text copied in each branch (the executable's cross-jumped call,
// one push per branch), and the teams' clear calling the array's fill
// out of line (OutOfLineTeams, 0x68c9c0) as the executable does. The
// reset's eight teams as
// `fill(1)` give the executable's movaps/movups. Written from the
// instructions in two halves.
// The yes/no
// texts of the reveal and the cheats a call in each branch of the
// ternary and the chat's destination a call per branch (the executable
// merges them into one call after a push per branch, lever u).
// The
// scenario's name cleared through copyOf(String("")): the executable
// copies the temporary in with String's copy assignment (0x432970, at
// 0x690840) where a move would differ (lever k).
// 0.881, the defender's `defender` (constant-initialised)
// declared at the function's top (declared at its first use, at its
// block's top or in another order: no gain).
// Tried: the map style's text chosen per branch and copied once after
// the join (the executable's one CopyText for the four branches): 0.880,
// not kept.
// Divergences in order: the frame is 0x48 bytes larger
// (0x1da0 against 0x1d58) and nearly every slot differs, which is most of
// the gap; first, this build keeps the teams' address (this + 0x2bc) in a
// frame slot from the reset to the teams' clear where the executable
// computes it again at both (the reset as a loop of eight stores: same
// lea kept, 0.880, not kept); then the chat's destinations loops, which
// this build turns into a count down and a moving pointer where the
// executable keeps the index and compares it with 9; then the scenario's
// description block, placed before the chat's loops here and after them
// there (block placement). No source form found for these.
Result World::new_game(const ref_ptr<GameOptions> &options, bool unk, WorldPlayerIndexIncludingGaia player)
{
    unsigned int defender = 0;
    // --- block 1: the reset (0x68ffd0) ---
    g_randomMapInfo.reset();
    m_playerTeams.fill(1);
    m_ruinCount = 0;
    m_artifactCount = 0;
    unk_0x298 = 0;
    unk_0x29c = 0;
    m_wonderCountdown = 5500.0f;
    m_marketPrices[0] = 1.0f;
    m_marketPrices[1] = 0.2f;
    m_marketPrices[2] = 99.99f;
    m_marketPrices[3] = 0.01f;
    m_marketPrices[4] = 1.0f;
    m_marketPrices[5] = 1.0f;
    m_marketPrices[6] = 1.3f;
    m_marketPrices[7] = 1.0f;
    for (int i = 0; i < 9; i++)
        m_marketTradeCounts[i] = 0;
    for (int i = 0; i < 4; i++)
        m_worldInventory[i] = 2000;
    if (m_wonders != NULL) {
        delete m_wonders;
        m_wonders = NULL;
    }
    m_wonders = new RGE_Object_List();
    if (m_treatyTimer != NULL) {
        delete m_treatyTimer;
        m_treatyTimer = NULL;
    }
    // A game of the mode 1 (TODO(decomp): which) is won by the standard
    // victory unless it is the sudden death (11).
    if (options.pointer->mGameMode == 1 && options.pointer->mVictory.m_type != 11) {
        options.pointer->mVictory.m_type = 1;
        options.pointer->mVictory.m_amount = 1;
    }
    m_scoreDisplayOn = false;
    m_timeDisplayOn = 0;
    m_controllingComputerPlayer = -1;
    {
        Result checked = BaseWorld::new_game(options, unk, player);
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }

    // --- block 2: the allies' flares (0x690275) ---
    // Each pair of allied players becomes allies in diplomacy (4); unless the
    // game plays a scenario, the map is of the type 33 or every centre shows
    // at once (0xdd9f8c), each sees a flare (object 0x14c, OBJECT_FLARE3) at
    // the other's town centre (0x6d, or 0x53 without one).
    unsigned int playerCount = m_players.size();
    for (unsigned int i = 1; i < playerCount; i++) {
        for (unsigned int j = 1; j < playerCount; j++) {
            if (!PLAYER(i)->isAlly(WorldPlayerIndexIncludingGaia(j)))
                continue;
            PLAYER(i)->setDiplomacy(WorldPlayerIndexIncludingGaia(j), 4);
            bool flare = !(isScenarioMode(g_game->getGameOptions().pointer->mGameMode)
                           || g_game->getGameOptions().pointer->getMapType() == 33 || g_randomMapInfo.m_nomadStyle);
            if (flare && PLAYER(j)->isAlly(WorldPlayerIndexIncludingGaia(i))) {
                RGE_Static_Object *centre = PLAYER(j)->m_objects->findObject(0x6d, -1.0f, -1.0f, 0, 0, 0);
                if (centre == NULL)
                    centre = PLAYER(j)->m_objects->findObject(0x53, -1.0f, -1.0f, 0, 0, 0);
                if (centre != NULL) {
                    PLAYER(i)->createObject(0x14c, centre->m_x, centre->m_y, centre->m_z, 0);
                    if (g_syncLogger->FUN_0076bc60(13))
                        g_syncLogger->FUN_006883c0(__FILE__, __LINE__, 13, // :1518
                                                   "OBJECT_FLARE3 created at %.1f, %.1f, %.1f", centre->m_x,
                                                   centre->m_y, centre->m_z);
                }
            }
        }
    }

    // --- block 3: the chat's destinations (0x690541) ---
    // When another player who plays is on this computer's side, each player
    // who plays is a destination when allied (or this computer's own); else
    // every player who plays is.
    CommPlayer *local = g_commPlayers.getLocalPlayer();
    bool teammate = false;
    for (unsigned int i = 0; i < 8; i++) {
        CommPlayer *other = &g_commPlayers.m_players.m_items[i];
        if (!other->isLocal() && other->isPlaying() && areTeammates(local, other)) {
            teammate = true;
            break;
        }
    }
    if (teammate) {
        for (unsigned int i = 1; i < 9; i++) {
            CommPlayer *other = &g_commPlayers.m_players.m_items[i - 1];
            if (local->isPlaying() && other->isPlaying()) {
                WorldPlayerIndexIncludingGaia localPlace = local->getWorldPlayerIndex();
                WorldPlayerIndexIncludingGaia otherPlace = other->getWorldPlayerIndex();
                if (static_cast<World *>(g_game->world.get())->areAllies(localPlace, otherPlace) || other->isLocal())
                    g_chat->setDestination(CommPlayerIndexIncludingGaia(i), true);
                else
                    g_chat->setDestination(CommPlayerIndexIncludingGaia(i), false);
            }
        }
    } else {
        for (unsigned int i = 1; i < 9; i++) {
            CommPlayer *other = &g_commPlayers.m_players.m_items[i - 1];
            if (local->isPlaying() && other->isPlaying())
                g_chat->setDestination(CommPlayerIndexIncludingGaia(i), true);
        }
    }
    updateChatGroups(g_commHandler, g_chat);

    // --- block 4: the game's description for the scenario (0x690675) ---
    // For a game on a random map, a scenario with objectives (+0x69c,
    // +0x6a4), or a game with a victory. (The mode 5 is tested first: its
    // game only has a description for a victory.)
    GameOptions *gameOptions = g_game->getGameOptions().pointer;
    if ((gameOptions->mGameMode != 5
         && (gameOptions->isRandomMapMode()
             || (isScenarioMode(gameOptions->mGameMode)
                 && (scenario()->m_description.m_textId != -2 || scenario()->m_description.m_text.m_Length > 0))))
        || gameOptions->mVictory.m_type != 0) {
        char text[4096];
        char value[256];
        char line[256];
        char line2[256];
        if (gameOptions->mGameMode != 5 && gameOptions->isRandomMapMode())
            scenario()->m_scenarioName = copyOf(String(""));

        // The title: the mode's name, or the victory's.
        int mode = gameOptions->mGameMode;
        if (mode == 1) {
            g_game->get_string(0x2676, text, 0x1000);
        } else if (mode == 6) {
            g_game->get_string(0x268b, text, 0x1000);
        } else if (mode == 7) {
            g_game->get_string(0x268c, text, 0x1000);
        } else if (mode == 8) {
            g_game->get_string(0x268d, text, 0x1000);
        } else if (mode == 10) {
            g_game->get_string(0x75e2, text, 0x1000);
        } else if (mode == 11) {
            formatText(text, localizedString("SUDDEN_DEATH_MODE_ROLLOVER"));
        } else {
            switch (gameOptions->mVictory.m_type) {
            case 0:
            case 9:
                g_game->get_string(0x265c, text, 0x1000);
                break;
            case 1:
                g_game->get_string(0x265f, text, 0x1000);
                break;
            case 7:
                g_game->get_string(0x265d, text, 0x1000);
                break;
            case 8:
                g_game->get_string(0x265e, text, 0x1000);
                break;
            case 11:
                g_game->get_string(0x2661, text, 0x1000);
                break;
            case 12:
                CopyText(text, GetString("SUDDEN_DEATH_MODE"));
                break;
            }
        }

        // The map, for a game on a random map: its style, its place, its
        // size (as the status screen's, game/ui/statusmessagescreen.cpp).
        if (gameOptions->isRandomMapMode()) {
            if (gameOptions->mGameMode != 3 && gameOptions->getMapType() - 0x31U <= 9) {
                CopyText(value, g_game->getStringText(0x34e7));
            } else if (gameOptions->mGameMode != 3 && gameOptions->getMapType() == 0x3b) {
                CopyText(value, g_game->getStringText(0x34fa));
            } else {
                int type = gameOptions->getMapType();
                if (type == 0x41 || type - 0x60U <= 10 || type - 0x75U <= 4)
                    CopyText(value, localizedString("SPECIAL_MAPS_LABEL"));
                else
                    CopyText(value, g_game->getStringText(0x34f9));
            }
            formatText(line, "%s: %s", g_game->getStringText(0x34f8), value);
            formatText(text, "%s\n%s", text, line);

            const char *place;
            if (gameOptions->mGameMode != 3 && gameOptions->getMapType() == 0x3b) {
                place = gameOptions->mCustomRandomMapFile.m_filePath.m_fileName.cString();
            } else {
                MapInfo *map = getMapInfo(gameOptions->getMapType());
                place = map != NULL ? map->m_name.GetText() : "";
            }
            CopyText(value, place);
            formatText(line, "%s: %s", g_game->getStringText(0x34c7), value);
            formatText(text, "%s\n%s", text, line);

            if (gameOptions->mGameMode == 3 || gameOptions->getMapType() - 0x31U > 9) {
                int type = gameOptions->getMapType();
                if (type != 0x41 && type - 0x60U > 10 && type - 0x75U > 4) {
                    // TODO(decomp): the name's temporary is destroyed before
                    // its text is copied, as the executable does it (the text
                    // of a numbered name lies in the string tables).
                    const char *size = getMapSizeName(gameOptions->mMapSize).GetText();
                    CopyText(value, size);
                    formatText(line, g_game->getStringText(0x25da), value);
                    formatText(text, "%s\n%s", text, line);
                }
            }
        }

        // The treaty, in minutes.
        formatText(line, "%s: %d %s", localizedString("TREATY_LENGTH"), gameOptions->mTreatyLength,
                   localizedString("MINUTES"));
        formatText(text, "%s\n%s", text, line);

        // The starting and ending ages: "Standard", "Dark Age" (0x106e) or
        // the age's own.
        if (gameOptions->mStartingAge == 0)
            g_game->get_string(0x10e7, value, 0x100);
        else if (gameOptions->mStartingAge == 1)
            g_game->get_string(0x106e, value, 0x100);
        else
            g_game->get_string(gameOptions->mStartingAge + 0x1067, value, 0x100);
        formatText(line, "%s: %s", g_game->getStringText(0x34cb), value);
        formatText(text, "%s\n%s", text, line);
        if (gameOptions->mEndingAge == 0)
            g_game->get_string(0x10e7, value, 0x100);
        else if (gameOptions->mEndingAge == 1)
            g_game->get_string(0x106e, value, 0x100);
        else
            g_game->get_string(gameOptions->mEndingAge + 0x1067, value, 0x100);
        formatText(line, "%s: %s", g_game->getStringText(0x34fb), value);
        formatText(text, "%s\n%s", text, line);

        // The resources.
        if (gameOptions->mResourceLevel == 0)
            g_game->get_string(0x10e7, value, 0x100);
        else
            g_game->get_string(gameOptions->mResourceLevel + 0x25e5, value, 0x100);
        formatText(line, g_game->getStringText(0x25e5), value);
        formatText(text, "%s\n%s", text, line);

        // The difficulty (into the third buffer).
        formatText(line2, localizedText(0x25e0),
                   ref_ptr<const Difficulty>(gameOptions->mrefDifficulty).pointer->m_name.GetText());
        formatText(text, "%s\n%s", text, line2);

        // The positions, the map's reveal and all the techs: yes (0xfa3) or
        // no (0xfa4).
        if (gameOptions->mRandomizePositions)
            g_game->get_string(0xfa4, value, 0x100);
        else
            g_game->get_string(0xfa3, value, 0x100);
        formatText(line, g_game->getStringText(0x25e9), value);
        formatText(text, "%s\n%s", text, line);
        CopyText(value, gameOptions->mVisibility != 0 ? g_game->getStringText(0xfa3) : g_game->getStringText(0xfa4));
        formatText(line, g_game->getStringText(0x25b8), value);
        formatText(text, "%s\n%s", text, line);
        if (gameOptions->mFullTechTreeEnabled)
            g_game->get_string(0xfa3, value, 0x100);
        else
            g_game->get_string(0xfa4, value, 0x100);
        formatText(line, g_game->getStringText(0x25ec), value);
        formatText(text, "%s\n%s", text, line);

        // The cheats, in a multiplayer game.
        if (gameOptions->mMultiPlayerKind == 1) {
            CopyText(value, gameOptions->mCheatsEnabled ? g_game->getStringText(0xfa3) : g_game->getStringText(0xfa4));
            formatText(line, g_game->getStringText(0x25bb), value);
            formatText(text, "%s\n%s", text, line);
        }

        // The population.
        formatText(line, g_game->getStringText(0x25f0), gameOptions->mPopulationLimit);
        formatText(text, "%s\n%s", text, line);

        // The speed, in a multiplayer game, locked or not (into the third
        // buffer).
        if (gameOptions->mMultiPlayerKind == 1) {
            // TODO(decomp): the executable has no else after the first test
            // (as the status screen's): a speed of the number 0 is then named
            // by the third text.
            if (gameOptions->mGameSpeed == getGameSpeed(0))
                g_game->get_string(0x332d, line2, 0x100);
            if (gameOptions->mGameSpeed == getGameSpeed(1))
                g_game->get_string(0x332e, line2, 0x100);
            else
                g_game->get_string(0x332f, line2, 0x100);
            if (gameOptions->mSpeedLocked)
                formatText(line, g_game->getStringText(0x2643), line2);
            else
                formatText(line, g_game->getStringText(0x2644), line2);
            formatText(text, "%s\n%s", text, line);
        }

        // The teams, locked or not.
        if (gameOptions->mTeamsLocked)
            g_game->get_string(0xfa3, value, 0x100);
        else
            g_game->get_string(0xfa4, value, 0x100);
        formatText(line, g_game->getStringText(0x2645), value);
        formatText(text, "%s\n%s", text, line);

        scenario()->setDescription(text);
    }

    // --- block 5: the victory (0x691a87) ---
    m_victoryType = 4;
    m_isCountdownVictory = false;
    m_countdownClock = 0.0f;
    if (g_game->getGameOptions().pointer->mVictory.m_type == 11) {
        // The sudden death: no player is spared (+0xf8), and the teams are
        // not locked.
        for (unsigned int i = 1; i < m_players.size(); i++)
            PLAYER(i)->m_alliedVictory = false;
        g_game->getGameOptions().pointer->mTeamsLocked = false;
    }
    if (isScenarioMode(g_game->getGameOptions().pointer->mGameMode)) {
        // A scenario's own victory. (Case 0's store is the same code as the
        // end of the mode 7's setup below: the executable shares it,
        // 0x69347b.)
        switch (scenario()->getVictoryType()) {
        case 0:
            m_victoryType = 0;
            break;
        case 1:
            m_victoryType = 1;
            break;
        case 3: {
            m_victoryType = 2;
            m_isCountdownVictory = true;
            float amount = (float)scenario()->getVictoryTime();
            m_countdownClock = amount;
            if (amount < 1000.0f)
                m_scoreBelow1000 = true;
            if (amount < 500.0f)
                m_scoreBelow500 = true;
            break;
        }
        case 2: {
            m_victoryType = 3;
            int amount = scenario()->getVictoryScore();
            for (unsigned int i = 1; i < m_players.size(); i++)
                PLAYER(i)->m_victoryConditions->addAmount(0, amount, 1);
            break;
        }
        }
        // (continues at 0x693ddf, in block 9: C2's half)
    } else if (g_game->getGameOptions().pointer->mGameMode == 6) {
        // --- block 6: King of the Hill (0x691d22) ---
        // A square of rock (40) around the map's centre, within 3 tiles and
        // wherever the ground is land, and Gaia's flag (object 0x33a, its
        // master a random civilization's) at the centre, which every player
        // is told of.
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, "BEGIN KING OF THE HILL MODE SETUP..."); // :1854
        scenario()->setVictoryAll(0);
        scenario()->setVictoryConquest(1);
        scenario()->setVictoryRuins(0);
        scenario()->setVictoryRelics(0);
        scenario()->setVictoryDiscoveries(0);
        scenario()->setVictoryExploration(0);
        scenario()->setVictoryGold(0);
        float centreX;
        float centreY;
        if (m_players[0].get()->m_startX != -1 && m_players[0].get()->m_startY != -1) {
            centreX = (float)m_players[0].get()->m_startX;
            centreY = (float)m_players[0].get()->m_startY;
        } else {
            centreX = (float)m_map->m_width / 2.0f + 0.5f;
            centreY = (float)m_map->m_height / 2.0f + 0.5f;
        }
        int tileX = (int)centreX;
        int tileY = (int)centreY;
        for (int i = tileX - 5; i < tileX + 5; i++)
            for (int j = tileY - 5; j < tileY + 5; j++)
                m_map->evictTileObjects(this, j, i, -1, 0, -1, -1);
        for (int x = (int)(centreX - 5.0f); (float)x < centreX + 5.0f; x++) {
            for (int y = (int)(centreY - 5.0f); (float)y < centreY + 5.0f; y++) {
                Terrain *terrain = getTerrainAt(x, y);
                bool land = !(terrain->isWater() || terrain->isIce() || terrain->isWalkableShallows());
                bool nearX = x >= tileX - 3 && x <= tileX + 3;
                bool nearY = y >= tileY - 3 && y <= tileY + 3;
                bool nearCentre = nearX && nearY;
                if (land || nearCentre) {
                    m_map->setTerrainRect(m_players[0].get(), this, x, y, x, y, 40, 1, 0);
                    if (g_syncLogger->FUN_0076bc60(13))
                        g_syncLogger->FUN_0053d1a0(__FILE__, __LINE__, 13, // :1908
                                                   "  Tile %d,%d converted to UNBUILDABLE_ROCK", x, +y);
                }
            }
        }
        m_victoryType = 0;
        // Gaia's master of the flag is a copy of a random civilization's
        // (the first, 0, is never drawn). TODO(decomp): the old master is
        // deleted and not cleared before the copy is made.
        if (m_players[0].get()->m_masterObjects[0x33a] != NULL)
            delete m_players[0].get()->m_masterObjects[0x33a];
        int civilizationCount = m_masterPlayers.size();
        int civilization = debug_rand(__FILE__, __LINE__) * civilizationCount / 0x7fff; // :1917
        if (civilization < 1)
            civilization = 1;
        m_players[0].get()->m_masterObjects[0x33a] = reinterpret_cast<RGE_Master_Player *>(m_masterPlayers[civilization])->m_masterObjects[0x33a]->copy();
        RGE_Static_Object *flag = m_players[0].get()->createObject(0x33a, centreX, centreY, 0.0f, 1);
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_006881e0(__FILE__, __LINE__, 13, // :1924
                                       "  King of the Hill flag created at %.1f, %.1f", centreX, centreY);
        static_cast<TRIBE_Combat_Object *>(flag)->useOwnMaster();
        m_ruinCount = 1;
        for (unsigned int i = 1; i < m_players.size(); i++)
            flag->exploreTerrain(PLAYER(i), 0, -1, 0);
        // TODO(decomp): the executable passes the centre to the log again,
        // though the text formats nothing.
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_006881e0(__FILE__, __LINE__, 13, "  COMPLETED KING OF THE HILL SETUP", // :1930
                                       centreX, centreY);
    } else if (g_game->getGameOptions().pointer->mGameMode == 10) {
        // --- block 7: Capture the Relic (0x6922d7) ---
        // Rock (40) around the centre, within 3 tiles, and on land; water 4
        // tiles out becomes walkable shallows (4). Gaia's relics (0x11d) are
        // removed and one relic is made at the centre. Every player's
        // monasteries (masters 104, 30, 31, 32) are made cheap, unique and
        // tough (0x689f90); then a random object generator places one
        // monastery (0x68) for each player: in nomad mode out from the relic
        // towards the player's villagers, else next to the player's town
        // centre.
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, "BEGIN CAPTURE THE RELIC MODE SETUP"); // :1937
        scenario()->setVictoryAll(1);
        scenario()->setVictoryConquest(1);
        scenario()->setVictoryRuins(0);
        scenario()->setVictoryRelics(1);
        scenario()->setVictoryDiscoveries(0);
        scenario()->setVictoryExploration(0);
        scenario()->setVictoryGold(0);
        float centreX;
        float centreY;
        if (m_players[0].get()->m_startX != -1 && m_players[0].get()->m_startY != -1) {
            centreX = (float)m_players[0].get()->m_startX;
            centreY = (float)m_players[0].get()->m_startY;
        } else {
            centreX = (float)m_map->m_width / 2.0f + 0.5f;
            centreY = (float)m_map->m_height / 2.0f + 0.5f;
        }
        int tileX = (int)centreX;
        int tileY = (int)centreY;
        for (int i = tileX - 5; i < tileX + 5; i++)
            for (int j = tileY - 5; j < tileY + 5; j++)
                m_map->evictTileObjects(this, j, i, -1, 0, -1, -1);
        for (int x = (int)(centreX - 5.0f); (float)x < centreX + 5.0f; x++) {
            for (int y = (int)(centreY - 5.0f); (float)y < centreY + 5.0f; y++) {
                Terrain *terrain = getTerrainAt(x, y);
                bool water = terrain->isWater() || terrain->isWalkableShallows();
                int distanceX = (int)(centreX > (float)x ? centreX - (float)x : (float)x - centreX);
                int distanceY = (int)(centreY > (float)y ? centreY - (float)y : (float)y - centreY);
                int distance = distanceX > distanceY ? distanceX : distanceY;
                if (!water || distance <= 3) {
                    m_map->setTerrainRect(m_players[0].get(), this, x, y, x, y, 40, 1, 0);
                    if (g_syncLogger->FUN_0076bc60(13))
                        g_syncLogger->FUN_0053d1a0(__FILE__, __LINE__, 13, // :1997
                                                   "  Tile %d,%d converted to UNBUILDABLE_ROCK", x, y);
                } else if (distance == 4) {
                    m_map->setTerrainRect(m_players[0].get(), this, x, y, x, y, 4, 1, 0);
                    if (g_syncLogger->FUN_0076bc60(13))
                        g_syncLogger->FUN_0053d1a0(__FILE__, __LINE__, 13, // :2002
                                                   "  Tile %d,%d converted to WALKABLE_SHALLOWS", x, y);
                }
            }
        }
        m_victoryType = 0;
        {
            RGE_Player_Object_List *gaiaObjects = m_players[0].get()->m_objects;
            RGE_Static_Object **objects = gaiaObjects->m_list;
            int count = gaiaObjects->m_count;
            for (int i = 0; i < count; i++) {
                if (objects[i]->m_master->m_id == 0x11d)
                    objects[i]->flagForDeletion();
            }
        }
        // TODO(decomp): Gaia's own world's first player (Gaia again) makes
        // the relic, as the executable reads it.
        RGE_Static_Object *relic = m_players[0].get()->m_world->m_players[0].get()->createObject(
            0x11d, centreX, centreY, 0.0f, 1);
        m_artifactCount = 1;
        for (unsigned int i = 1; i < m_players.size(); i++)
            relic->exploreTerrain(PLAYER(i), 0, -1, 0);
        for (unsigned int i = 1; i < m_players.size(); i++) {
            PLAYER(i)->m_masterObjects[104]->m_disabled = 1;
            PLAYER(i)->m_masterObjects[30]->m_disabled = 1;
            PLAYER(i)->m_masterObjects[31]->m_disabled = 1;
            PLAYER(i)->m_masterObjects[32]->m_disabled = 1;
            PLAYER(i)->m_masterObjects[104]->m_hitPoints = 9999;
            PLAYER(i)->m_masterObjects[30]->m_hitPoints = 9999;
            PLAYER(i)->m_masterObjects[31]->m_hitPoints = 9999;
            PLAYER(i)->m_masterObjects[32]->m_hitPoints = 9999;
            PLAYER(i)->m_masterObjects[104]->m_areaEffectLevel = 0;
            PLAYER(i)->m_masterObjects[30]->m_areaEffectLevel = 0;
            PLAYER(i)->m_masterObjects[31]->m_areaEffectLevel = 0;
            PLAYER(i)->m_masterObjects[32]->m_areaEffectLevel = 0;
            PLAYER(i)->m_masterObjects[104]->m_objectClass = 60;
            PLAYER(i)->m_masterObjects[30]->m_objectClass = 60;
            PLAYER(i)->m_masterObjects[31]->m_objectClass = 60;
            PLAYER(i)->m_masterObjects[32]->m_objectClass = 60;
            makeIndestructible(static_cast<RGE_Master_Combat_Object *>(PLAYER(i)->m_masterObjects[104]));
            makeIndestructible(static_cast<RGE_Master_Combat_Object *>(PLAYER(i)->m_masterObjects[30]));
            makeIndestructible(static_cast<RGE_Master_Combat_Object *>(PLAYER(i)->m_masterObjects[31]));
            makeIndestructible(static_cast<RGE_Master_Combat_Object *>(PLAYER(i)->m_masterObjects[32]));
        }
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, "  Creating a random object generator..."); // :2063
        RGE_RMM_Object_Generator *generator = new RGE_RMM_Object_Generator(m_map, NULL, this, NULL, false);
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, "  Process each player..."); // :2065
        // Where the monasteries of the nomad mode went, one for each player.
        Vector3 placed[8];
        Vector3 *next = placed;
        for (unsigned int i = 1; i < m_players.size(); i++, next++) {
            if (g_syncLogger->FUN_0076bc60(13))
                g_syncLogger->FUN_0056b100(__FILE__, __LINE__, 13, "    Processing world player %d...", i); // :2069
            bool nomad = (g_game->getGameOptions().pointer->getMapType() == 33 || g_randomMapInfo.m_nomadStyle) && relic != NULL;
            if (nomad) {
                if (g_syncLogger->FUN_0076bc60(13))
                    g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, "      Nomad mode..."); // :2072
                RGE_Static_Object *villager =
                    PLAYER(i)->m_objects->findObject(0x53, 0x125, -1.0f, -1.0f, 1, 2, 0);
                if (villager == NULL)
                    continue;
                // Out from the relic towards the player, starting at 0.4 of
                // the map's width and moving in by 0.005 a try; a place on
                // water, or too near another player's monastery (0.4 of the
                // distance), turns the direction (0.15) for at most 20 tries.
                Vector3 direction(villager->m_x - relic->m_x, villager->m_y - relic->m_y, 0.0f);
                float relicX = relic->m_x;
                float relicY = relic->m_y;
                float distance = (float)m_map->m_width * 0.4f;
                float length = sqrt(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
                direction.x /= length;
                direction.y /= length;
                direction.z /= length;
                unsigned int turns = 0;
                Vector3 position;
                for (;;) {
                    position = direction * distance;
                    position.x += relicX;
                    position.y += relicY;
                    Terrain *terrain = getTerrainAt(position.x, position.y);
                    if (!terrain->isWater() && !terrain->isWalkableShallows()) {
                        bool clear = true;
                        for (unsigned int j = 0; turns < 20 && j < i - 1; j++) {
                            Vector3 apart = position - placed[j];
                            if (distance * 0.4f > sqrt(apart.x * apart.x + apart.y * apart.y + apart.z * apart.z)) {
                                clear = false;
                                break;
                            }
                        }
                        if (clear)
                            break;
                        direction.x += direction.y * 0.15f;
                        direction.y -= direction.x * 0.15f;
                        length = sqrt(direction.x * direction.x + direction.y * direction.y
                                      + direction.z * direction.z);
                        direction.x /= length;
                        direction.y /= length;
                        direction.z /= length;
                        turns++;
                    }
                    distance -= 0.005f;
                }
                generator->add_object(0x68, 1, (int)position.x, (int)position.y, 0, 7,
                                        WorldPlayerIndexIncludingGaia(i), 0);
                *next = position;
            } else {
                RGE_Static_Object *centre =
                    PLAYER(i)->m_objects->findObject(0x6d, -1.0f, -1.0f, 1, 2, 0);
                if (centre == NULL)
                    continue;
                float x = centre->m_x;
                float y = centre->m_y;
                generator->add_object(0x68, 1, (int)x, (int)y, 6, 12, WorldPlayerIndexIncludingGaia(i), 0);
                if (g_syncLogger->FUN_0076bc60(13)) {
                    int id = 0x68;
                    int count = 1;
                    int innerRadius = 6;
                    int outerRadius = 12;
                    g_syncLogger->FUN_006885e0(__FILE__, __LINE__, 13, // :2159
                                               "  Setup monastery parameters to generator: id=%d, count=%d, "
                                               "x=%.1f, y=%.1f, inner_radius=%d, outer_radius=%d, player_id=%d",
                                               id, count, x, y, innerRadius, outerRadius, +i);
                }
            }
        }
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, "Running generator..."); // :2163
        {
            Result generated = generator->generate();
            generated.inspected = true;
        }
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, "Deleting generator..."); // :2165
        delete generator;
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, "  END CAPTURE THE RELIC SETUP"); // :2167
    } else if (g_game->getGameOptions().pointer->mGameMode == 7) {
        // The mode 7 (Wonder Race; the description's title is text
        // 0x268c): every comm player in team 1, ten of every player's
        // masters' +0x5b set, every pair of players at the relation 0
        // (0x755130) and 0x754e50(false), and the teams locked.
        scenario()->setVictoryAll(0);
        scenario()->setVictoryConquest(1);
        scenario()->setVictoryRuins(0);
        scenario()->setVictoryRelics(0);
        scenario()->setVictoryDiscoveries(0);
        scenario()->setVictoryExploration(0);
        scenario()->setVictoryGold(0);
        for (int i = 0; i < 8; i++)
            g_commPlayers.m_players.m_items[i].setTeam(1);
        for (unsigned int i = 1; i < m_players.size(); i++) {
            PLAYER(i)->m_masterObjects[72]->m_disabled = 1;
            PLAYER(i)->m_masterObjects[117]->m_disabled = 1;
            PLAYER(i)->m_masterObjects[155]->m_disabled = 1;
            PLAYER(i)->m_masterObjects[280]->m_disabled = 1;
            PLAYER(i)->m_masterObjects[550]->m_disabled = 1;
            PLAYER(i)->m_masterObjects[588]->m_disabled = 1;
            PLAYER(i)->m_masterObjects[487]->m_disabled = 1;
            PLAYER(i)->m_masterObjects[488]->m_disabled = 1;
            PLAYER(i)->m_masterObjects[36]->m_disabled = 1;
            PLAYER(i)->m_masterObjects[792]->m_disabled = 1;
            for (unsigned int j = 1; j < m_players.size(); j++) {
                PLAYER(i)->setRelation(WorldPlayerIndexIncludingGaia(j), 0);
                PLAYER(i)->setAlliedVictory(false);
            }
        }
        g_game->getGameOptions().pointer->mTeamsLocked = true;
        m_victoryType = 0;
// --- block 8: Defend the Wonder (0x69348a) ------------------------------------

    } else if (g_game->getGameOptions().pointer->mGameMode == 8) {
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, "BEGIN DEFEND THE WONDER MODE SETUP"); // :2213
        scenario()->setVictoryAll(0);
        scenario()->setVictoryConquest(1);
        scenario()->setVictoryRuins(0);
        scenario()->setVictoryRelics(0);
        scenario()->setVictoryDiscoveries(0);
        scenario()->setVictoryExploration(0);
        scenario()->setVictoryGold(0);
        m_victoryType = 0;

        // The defender: of the players who play (isPlaying), the one
        // with the lowest getEntryNumber (below 100); the first player's place
        // (0) when there is none.
        int lowest = 100;
        for (unsigned int i = 1; i < m_players.size(); i++) {
            int value = PLAYER(i)->getEntryNumber();
            if (PLAYER(i)->isPlaying() && value < lowest) {
                defender = i;
                lowest = value;
            }
        }

        // The walls' ring around each town centre: none on the maps of
        // water (49 to 58, unless the game is a scenario's), 65, 96 to 106,
        // 117 to 121, nor on 29.
        unsigned int wallInner = 0;
        unsigned int wallOuter = 0;
        if (gameOptions->mGameMode == 3 || (unsigned int)(gameOptions->getMapType() - 0x31) > 9) {
            int mapType = gameOptions->getMapType();
            if (mapType != 0x41 && (unsigned int)(mapType - 0x60) > 10 && (unsigned int)(mapType - 0x75) > 4
                && g_game->getGameOptions().pointer->getMapType() != 0x1d) {
                if (g_game->getGameOptions().pointer->mMapSize == 6) {
                    wallInner = 0x1c;
                    wallOuter = 0x23;
                } else {
                    wallInner = 0xf;
                    wallOuter = 0x14;
                }
            }
        }

        RGE_RMM_Object_Generator *generator = new RGE_RMM_Object_Generator(m_map, NULL, this, NULL, false);

        // The defender: walls, a second ring, villagers, and the
        // attributes of a wonder's defence.
        RGE_Static_Object *defenderCentre =
            PLAYER(defender)->m_objects->findObject(0x6d, -1.0f, -1.0f, 1, 2, 0);
        if (defenderCentre != NULL) {
            float x = defenderCentre->m_x;
            float y = defenderCentre->m_y;
            if (wallInner != 0 && wallOuter > wallInner)
                generator->add_object(0x75, 1, (int)x, (int)y, wallInner + 5, wallOuter + 8,
                                        WorldPlayerIndexIncludingGaia(defender), 0);
            generator->add_object(0x6d, 1, (int)x, (int)y, 6, 10, WorldPlayerIndexIncludingGaia(defender), 0);
            generator->add_object(0x53, 7, (int)x, (int)y, 3, 7, WorldPlayerIndexIncludingGaia(defender), 0);
        }
        PLAYER(defender)->researchAgesUpTo(0x27);
        PLAYER(defender)->m_attributes[92] = 700.0f;
        PLAYER(defender)->m_attributes[91] = 700.0f;
        PLAYER(defender)->m_attributes[93] = 700.0f;
        PLAYER(defender)->m_attributes[94] = 800.0f;

        // The defender's allies.
        for (unsigned int i = 1; i < m_players.size(); i++) {
            if (i != defender && PLAYER(i)->isAlly(WorldPlayerIndexIncludingGaia(defender))) {
                PLAYER(i)->researchAgesUpTo(0x27);
                PLAYER(i)->m_attributes[92] = 400.0f;
                PLAYER(i)->m_attributes[91] = 400.0f;
                PLAYER(i)->m_attributes[93] = 400.0f;
                PLAYER(i)->m_attributes[94] = 500.0f;
                PLAYER(i)->m_masterObjects[0x114]->m_disabled = 1;
                RGE_Static_Object *centre = PLAYER(i)->m_objects->findObject(0x6d, -1.0f, -1.0f, 1, 2, 0);
                // TODO(decomp): the binary tests the defender's town centre
                // here, not this player's, and then reads this one's.
                if (defenderCentre != NULL) {
                    float x = centre->m_x;
                    float y = centre->m_y;
                    if (wallInner != 0 && wallOuter > wallInner)
                        generator->add_object(0x75, 1, (int)x, (int)y, wallInner, wallOuter,
                                                WorldPlayerIndexIncludingGaia(i), 0);
                    generator->add_object(0x53, 7, (int)x, (int)y, 3, 7, WorldPlayerIndexIncludingGaia(i), 0);
                }
            }
        }

        // The attackers (0x74f320 of the defender).
        for (unsigned int i = 1; i < m_players.size(); i++) {
            if (i != defender && PLAYER(i)->isEnemy(WorldPlayerIndexIncludingGaia(defender))) {
                PLAYER(i)->researchAgesUpTo(0x27);
                PLAYER(i)->m_attributes[92] = 700.0f;
                PLAYER(i)->m_attributes[91] = 1000.0f;
                PLAYER(i)->m_attributes[93] = 400.0f;
                PLAYER(i)->m_attributes[94] = 1100.0f;
                PLAYER(i)->m_masterObjects[0x114]->m_disabled = 1;
                RGE_Static_Object *centre = PLAYER(i)->m_objects->findObject(0x6d, -1.0f, -1.0f, 1, 2, 0);
                if (centre != NULL) {
                    float x = centre->m_x;
                    float y = centre->m_y;
                    if (wallInner != 0 && wallOuter > wallInner)
                        generator->add_object(0x75, 1, (int)x, (int)y, wallInner, wallOuter,
                                                WorldPlayerIndexIncludingGaia(i), 0);
                    generator->add_object(0x52, 1, (int)x, (int)y, 3, 12, WorldPlayerIndexIncludingGaia(i), 0);
                    generator->add_object(0x53, 7, (int)x, (int)y, 3, 7, WorldPlayerIndexIncludingGaia(i), 0);
                }
            }
        }

        generator->generate();

        // The wonder takes the defender's town centre's place.
        if (defenderCentre != NULL) {
            float x = defenderCentre->m_x;
            float y = defenderCentre->m_y;
            defenderCentre->flagForDeletion();
            PLAYER(defender)->createObject(0x114, x, y, 0.0f, 1);
            PLAYER(defender)->m_masterObjects[0x114]->m_disabled = 1;
        }
        delete generator;
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, "  END CAPTURE THE RELIC MODE SETUP"); // :2351

// --- the other kinds (0x694201) -----------------------------------------------
// A game that is not a scenario's of kind 5 and has a random map, or that has
// a victory condition: the scenario's settings from the options' victory.

    } else if ((g_game->getGameOptions().pointer->mGameMode != 5 && g_game->getGameOptions().pointer->isRandomMapMode())
               || g_game->getGameOptions().pointer->mVictory.m_type != 0) {
        scenario()->setVictoryAll(0);
        scenario()->setVictoryConquest(0);
        scenario()->setVictoryRuins(0);
        scenario()->setVictoryRelics(0);
        scenario()->setVictoryDiscoveries(0);
        scenario()->setVictoryExploration(0);
        scenario()->setVictoryGold(0);
        int amount = g_game->getGameOptions().pointer->mVictory.m_amount;
        switch (g_game->getGameOptions().pointer->mVictory.m_type) {
        case 0:
        case 9:
        case 11:
            m_victoryType = 0;
            scenario()->setVictoryConquest(1);
            break;
        case 1:
            m_victoryType = 1;
            scenario()->setVictoryConquest(1);
            break;
        case 7:
            m_victoryType = 2;
            scenario()->setVictoryConquest(1);
            break;
        case 8:
            m_victoryType = 3;
            scenario()->setVictoryConquest(1);
            break;
        case 2:
            scenario()->setVictoryExploration(amount);
            break;
        case 3:
            scenario()->setVictoryRuins(amount);
            break;
        case 4:
            scenario()->setVictoryRelics(amount);
            break;
        case 5:
            scenario()->setVictoryDiscoveries(amount);
            break;
        case 6:
            scenario()->setVictoryGold(amount);
            break;
        }
        scenario()->applyVictoryConditions(this, 0);
        switch (g_game->getGameOptions().pointer->mVictory.m_type) {
        case 7:
            m_isCountdownVictory = true;
            m_countdownClock = (float)amount;
            if (1000.0f > (float)amount)
                m_scoreBelow1000 = true;
            if (500.0f > m_countdownClock)
                m_scoreBelow500 = true;
            break;
        case 8:
            for (unsigned int i = 1; i < m_players.size(); i++)
                PLAYER(i)->m_victoryConditions->addAmount(0, amount, 1);
            break;
        }
    }

// --- block 9: after the modes (0x693ddf) ---------------------------------------

    if (g_game->getGameOptions().pointer->mGameMode != 10)
        m_artifactCount = 0;
    // The relics (object 0x11d) every player has, but in the modes that
    // place their own.
    bool countRelics = g_game->getGameOptions().pointer->mGameMode != 6
                       && g_game->getGameOptions().pointer->mGameMode != 7
                       && g_game->getGameOptions().pointer->mGameMode != 8
                       && g_game->getGameOptions().pointer->mGameMode != 10;
    if (countRelics) {
        for (unsigned int i = 0; i < m_players.size(); i++) {
            RGE_Static_Object **objects = PLAYER(i)->m_objects->m_list;
            int count = PLAYER(i)->m_objects->m_count;
            for (int j = 0; j < count; j++) {
                if (objects[j]->m_master->m_id == 0x11d)
                    m_artifactCount++;
            }
        }
    }

    // The civilizations' effects: each player's own, and unless the teams'
    // bonuses are off, those of the civilizations of the player and its
    // allies (each once), but with every technology on or when the
    // scenario's 0x565370(2) says so.
    bool applyEffects = !g_game->getGameOptions().pointer->mFullTechTreeEnabled
                        && scenario()->getRule(2) == 0;
    if (applyEffects) {
        unsigned char *teamCivilizations = (unsigned char *)malloc(m_masterPlayers.size());
        for (unsigned int i = 1; i < m_players.size(); i++) {
            m_effects->applyEffect((unsigned short)PLAYER(i)->m_techTreeEffectId, PLAYER(i));
            if (teamCivilizations != NULL && !g_game->getGameOptions().pointer->mTeamBonusesDisabled) {
                clearBytes(teamCivilizations, m_masterPlayers.size());
                teamCivilizations[PLAYER(i)->m_civilization.pointer->m_id] = 1;
                for (unsigned int j = 1; j < m_players.size(); j++) {
                    if (j != i && PLAYER(i)->isAlly(WorldPlayerIndexIncludingGaia(j)))
                        teamCivilizations[PLAYER(j)->m_civilization.pointer->m_id] = 1;
                }
                for (int k = 1; k < (int)m_masterPlayers.size(); k++) {
                    if (teamCivilizations[k] != 0) {
                        unsigned short effect = reinterpret_cast<RGE_Master_Player *>(m_masterPlayers[k])->m_teamBonusEffectId;
                        if (effect != 0xffff)
                            m_effects->applyEffect(effect, PLAYER(i));
                    }
                }
            }
        }
        if (teamCivilizations != NULL)
            free(teamCivilizations);
    }

// --- block 10: sudden death and the starting resources (0x6947ae) ------------

    // Sudden death (mode 11): a player's town centre counts (+0x26c4), and
    // its master object 621 is made available.
    if (gameOptions->mGameMode == 11) {
        BaseWorld *world = g_game->world.get();
        for (unsigned int i = 1; i < m_players.size(); i++) {
            WorldPlayer *player = worldPlayer(world, WorldPlayerIndexIncludingGaia(i));
            RGE_Static_Object *centre = player->findNextObjectOfMaster(0x6d, NULL);
            player->m_suddenDeathCanBeEliminated = centre != NULL;
            if (centre != NULL)
                player->m_masterObjects[0x26d]->m_disabled = 1;
        }
    }

    // The starting resources (attributes 0 food, 1 wood, 2 stone, 3 gold),
    // from the civilization's (91 to 94) and the options' level.
    switch (g_game->getGameOptions().pointer->mResourceLevel) {
    case 0: {
        int mode = g_game->getGameOptions().pointer->mGameMode;
        bool scenario = mode == 5 || mode == 3 || mode == 4;
        if (scenario) {
            if (g_game->getGameOptions().pointer->mMultiPlayerKind == 1) {
                // A multiplayer scenario: what the civilization's own
                // player template gives, on top.
                for (unsigned int i = 1; i < m_players.size(); i++) {
                    RGE_Master_Player *civilization =
                        reinterpret_cast<RGE_Master_Player *>(m_masterPlayers[PLAYER(i)->m_civilization.pointer->m_id]);
                    PLAYER(i)->m_attributes[0] += civilization->m_attributes[91];
                    PLAYER(i)->m_attributes[1] += civilization->m_attributes[92];
                    PLAYER(i)->m_attributes[3] += civilization->m_attributes[94];
                    PLAYER(i)->m_attributes[2] += civilization->m_attributes[93];
                }
            } else if (ref_ptr<const Difficulty>(g_game->getGameOptions().pointer->mrefDifficulty).pointer->allows(1)) {
                for (unsigned int i = 1; i < m_players.size(); i++) {
                    if (PLAYER(i)->isComputer() != 0) {
                        PLAYER(i)->m_attributes[0] += PLAYER(i)->m_attributes[91];
                        PLAYER(i)->m_attributes[1] += PLAYER(i)->m_attributes[92];
                        PLAYER(i)->m_attributes[3] += PLAYER(i)->m_attributes[94];
                        PLAYER(i)->m_attributes[2] += PLAYER(i)->m_attributes[93];
                    }
                }
            }
        } else {
            for (unsigned int i = 1; i < m_players.size(); i++) {
                PLAYER(i)->m_attributes[0] = PLAYER(i)->m_attributes[91] + 200.0f;
                PLAYER(i)->m_attributes[1] = PLAYER(i)->m_attributes[92] + 200.0f;
                PLAYER(i)->m_attributes[3] = PLAYER(i)->m_attributes[94] + 100.0f;
                PLAYER(i)->m_attributes[2] = PLAYER(i)->m_attributes[93] + 200.0f;
            }
        }
        break;
    }
    case 1:
        for (unsigned int i = 1; i < m_players.size(); i++) {
            PLAYER(i)->m_attributes[0] = PLAYER(i)->m_attributes[91] + 200.0f;
            PLAYER(i)->m_attributes[1] = PLAYER(i)->m_attributes[92] + 200.0f;
            PLAYER(i)->m_attributes[3] = PLAYER(i)->m_attributes[94] + 100.0f;
            PLAYER(i)->m_attributes[2] = PLAYER(i)->m_attributes[93] + 200.0f;
        }
        break;
    case 2:
        for (unsigned int i = 1; i < m_players.size(); i++) {
            PLAYER(i)->m_attributes[0] = PLAYER(i)->m_attributes[91] + 500.0f;
            PLAYER(i)->m_attributes[1] = PLAYER(i)->m_attributes[92] + 500.0f;
            PLAYER(i)->m_attributes[3] = PLAYER(i)->m_attributes[94] + 300.0f;
            PLAYER(i)->m_attributes[2] = PLAYER(i)->m_attributes[93] + 400.0f;
        }
        break;
    case 3:
        for (unsigned int i = 1; i < m_players.size(); i++) {
            PLAYER(i)->m_attributes[0] = PLAYER(i)->m_attributes[91] + 1000.0f;
            PLAYER(i)->m_attributes[1] = PLAYER(i)->m_attributes[92] + 1000.0f;
            PLAYER(i)->m_attributes[3] = PLAYER(i)->m_attributes[94] + 700.0f;
            PLAYER(i)->m_attributes[2] = PLAYER(i)->m_attributes[93] + 800.0f;
        }
        break;
    }

    // Map 33 (or the pathing system's +0x9 flag): wood below 475 gets 275
    // more, and stone 100 more.
    if (g_game->getGameOptions().pointer->getMapType() == 0x21 || g_randomMapInfo.m_nomadResources) {
        for (unsigned int i = 1; i < m_players.size(); i++) {
            if (475.0f > PLAYER(i)->m_attributes[1])
                PLAYER(i)->m_attributes[1] += 275.0f;
        }
        for (unsigned int i = 1; i < m_players.size(); i++)
            PLAYER(i)->m_attributes[2] += 100.0f;
    }

    // Death match (mode 2) and mode 1's resources.
    if (g_game->getGameOptions().pointer->mGameMode == 2) {
        for (unsigned int i = 1; i < m_players.size(); i++) {
            PLAYER(i)->m_attributes[0] = PLAYER(i)->m_attributes[91] + 20000.0f;
            PLAYER(i)->m_attributes[1] = PLAYER(i)->m_attributes[92] + 20000.0f;
            PLAYER(i)->m_attributes[3] = PLAYER(i)->m_attributes[94] + 10000.0f;
            PLAYER(i)->m_attributes[2] = PLAYER(i)->m_attributes[93] + 5000.0f;
        }
    }
    if (g_game->getGameOptions().pointer->mGameMode == 1) {
        for (unsigned int i = 1; i < m_players.size(); i++) {
            PLAYER(i)->m_attributes[0] = PLAYER(i)->m_attributes[91] + 500.0f;
            PLAYER(i)->m_attributes[1] = PLAYER(i)->m_attributes[92] + 500.0f;
            PLAYER(i)->m_attributes[3] = PLAYER(i)->m_attributes[94] + 0.0f;
            PLAYER(i)->m_attributes[2] = PLAYER(i)->m_attributes[93] + 150.0f;
        }
    }

    // The teams of the players (+0x2bc, by their place without Gaia's): the
    // team of the last of the comm players that play each.
    static_cast<OutOfLineTeams &>(m_playerTeams).fill(0);
    for (WorldPlayerIndexIncludingGaia i(0); i < getLastPlayerIndex(); i++) {
        std::vector<CommPlayer *> commPlayers = PLAYER_NO_GAIA(i)->getCommPlayers();
        for (unsigned int j = 0; j < commPlayers.size(); j++)
            m_playerTeams[i.m_value] = commPlayers[j]->getTeam();
    }

// --- block 11: each player's attributes and resources (0x6955cc) --------------

    for (WorldPlayerIndexIncludingGaia i(1); i < getPlayerEnd(); i++) {
        if (!g_game->getGameOptions().pointer->isScenarioMode())
            PLAYER(i)->setAttribute(0x20, (float)g_game->getGameOptions().pointer->mPopulationLimit, 0);
        PLAYER(i)->setAttributeValue(0x21, 0.0f);
        PLAYER(i)->setAttributeValue(0x1e, 500.0f);
        PLAYER(i)->setAttributeValue(0x2d, 1.0f);
        PLAYER(i)->m_victoryConditions->addAttribute(0, 0x1f, 0xaa, 5, 1);
        PLAYER(i)->m_victoryConditions->addAttribute(0, 0x0, 0x14, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(0, 0x58, 0x9a, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(0, 0x31, 0x45, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(0, 0x32, 0x46, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(0, 0x33, 0x47, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(0, 0x34, 0x48, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(0, 0x35, 0x49, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(0, 0x36, 0x4a, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(0, 0x37, 0x4b, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(0, 0x38, 0x4c, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(0, 0x50, 0xac, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(0, 0x1, 0x2b, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(0, 0x59, 0x9b, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(0, 0x40, 0x76, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(0, 0x41, 0x77, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(0, 0x42, 0x78, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(0, 0x43, 0x79, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(0, 0x44, 0x7a, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(0, 0x45, 0x7b, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(0, 0x46, 0x7c, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(0, 0x47, 0x7d, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttributeOfKind3(0, 0x3, 0x28, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(0, 0xa, 0x29, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(1, 0x18, 0x0, 10, 1);
        PLAYER(i)->m_victoryConditions->addAttribute(1, 0x19, 0x1, 10, 1);
        PLAYER(i)->m_victoryConditions->addAttribute(1, 0x1a, 0x2, 10, 1);
        PLAYER(i)->m_victoryConditions->addAttribute(1, 0x4, 0x3, 10, 1);
        PLAYER(i)->m_victoryConditions->addAttribute(1, 0x54, 0xa6, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(1, 0x55, 0xa7, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(1, 0x56, 0xa8, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(1, 0x57, 0xa9, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(1, 0x1c, 0x65, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(1, 0x1d, 0x62, 5, 1);
        PLAYER(i)->m_victoryConditions->addAttributePair(1, 0x9, 0xaf, 0xab, 10, 1);
        PLAYER(i)->m_victoryConditions->addAttribute(1, 0x5b, 0x35, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(1, 0x21, 0x66, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(1, 0x22, 0x67, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(1, 0x23, 0x68, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(1, 0x24, 0x69, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(1, 0x25, 0x6a, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(1, 0x26, 0x6b, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(1, 0x27, 0x6c, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(1, 0x28, 0x6d, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(1, 0x20, 0xab, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttributeOfKind3(5, 0x6, 0x25, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttributeOfKind4(5, 0x5, 0x25, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(5, 0xd, 0x7, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(5, 0x51, 0xad, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(5, 0x53, 0xae, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(5, 0x1b, 0x64, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(5, 0x16, 0x2d, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(5, 0x7b, 0xb8, 5, 1);
        PLAYER(i)->m_victoryConditions->addAttribute(3, 0x1e, 0x63, 5, 1);
        PLAYER(i)->m_victoryConditions->addAttribute(3, 0x11, 0x15, 1, 0);
        PLAYER(i)->m_victoryConditions->addAttribute(3, 0x7, 0x16, 1, 10);
        PLAYER(i)->recordStartingHistory();
    }

// --- block 12: the treaty, the ages, the starting objects (0x695e93) ---------

    int treatyLength = g_game->getGameOptions().pointer->mTreatyLength;
    if (treatyLength > 0 && g_game->getGameOptions().pointer->mGameMode != 5) {
        m_treatyTimer = new TreatyTimer(treatyLength);
        m_treatyTimer->begin(m_playerKinds, 0);
    }

    if (g_game->getGameOptions().pointer->mGameMode != 8) {
        // The starting age's technologies (none for 1).
        switch (g_game->getGameOptions().pointer->mStartingAge) {
        case 0:
        case 2:
            for (WorldPlayerIndexIncludingGaia i(1); i < getPlayerEnd(); i++)
                PLAYER(i)->researchAgesUpTo(0x3a);
            break;
        case 3:
            for (WorldPlayerIndexIncludingGaia i(1); i < getPlayerEnd(); i++)
                PLAYER(i)->researchAgesUpTo(0x19);
            break;
        case 4:
            for (WorldPlayerIndexIncludingGaia i(1); i < getPlayerEnd(); i++)
                PLAYER(i)->researchAgesUpTo(0x17);
            break;
        case 5:
            for (WorldPlayerIndexIncludingGaia i(1); i < getPlayerEnd(); i++)
                PLAYER(i)->researchAgesUpTo(0x18);
            break;
        case 6:
            for (WorldPlayerIndexIncludingGaia i(1); i < getPlayerEnd(); i++)
                PLAYER(i)->researchAgesUpTo(0x27);
            break;
        }
        // The ending age's.
        switch (g_game->getGameOptions().pointer->mEndingAge) {
        case 2:
            for (WorldPlayerIndexIncludingGaia i(1); i < getPlayerEnd(); i++)
                PLAYER(i)->disableAgesAfter(0x3a);
            break;
        case 3:
            for (WorldPlayerIndexIncludingGaia i(1); i < getPlayerEnd(); i++)
                PLAYER(i)->disableAgesAfter(0x19);
            break;
        case 4:
            for (WorldPlayerIndexIncludingGaia i(1); i < getPlayerEnd(); i++)
                PLAYER(i)->disableAgesAfter(0x17);
            break;
        }
    }

    // Gaia's objects that a player's attribute 210 names (an object's
    // master's +0x16) are given to that player (slot 61).
    for (WorldPlayerIndexIncludingGaia i(1); i < getPlayerEnd(); i++) {
        if (PLAYER(i)->m_attributeCount > 0xd2 && PLAYER(i)->m_attributes[210] != -1.0f) {
            RGE_Static_Object **objects = m_players[0]->m_objects->m_list;
            int count = m_players[0]->m_objects->m_count;
            for (int j = 0; j < count; j++) {
                RGE_Static_Object *object = objects[j];
                if ((float)objects[j]->m_master->m_objectClass == PLAYER(i)->m_attributes[210])
                    object->exploreTerrain(PLAYER(i), 0, -1, 0);
            }
        }
    }

    int computerPlays = 0;
    for (WorldPlayerIndexIncludingGaia i(1); i < getPlayerEnd(); i++) {
        if (PLAYER(i) != NULL && PLAYER(i)->isComputer() != 0)
            computerPlays = 1;
    }

// --- block 13: the computers' content, the data set's files, the rules ------

    if (m_aiExpert != NULL) {
        Result checked = setupComputerPlayersAi();
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }

    // The CRC of each file of the data set's kind 1 (a multiplayer game
    // with a computer player).
    String extension(g_game->getGameOptions().pointer->mrefDlcOptions.pointer->m_dataSet.pointer->m_extensions.getExtension(1));
    std::vector<String> files;
    gResourceManager.FindFilesInPackages(extension, files);
    for (unsigned int i = 0; i < files.size(); i++) {
        if (g_game->getGameOptions().pointer->mMultiPlayerKind == 1 && computerPlays != 0)
            addFileCrc(FilePath((StoragePoint)0, files[i]));
    }

    if (m_triggerSystem == NULL)
        m_triggerSystem = new TriggerSystem(this);
    m_regionMaps->addFor(m_players[0]->m_masterObjects[0x53]);
    m_regionMaps->addFor(m_players[0]->m_masterObjects[0x217]);
    if (m_aiExpert != NULL)
        findAIWalls();

    // Unless the scenario's rules say otherwise, ten of every player's
    // master objects lose their +0x30 flag.
    bool keep = true;
    if (getScenarioRules().pointer != NULL)
        getScenarioRules().pointer->m_flags.tryGet(static_cast<DlcCampaignScenarioFlag>(0), &keep);
    if (!keep) {
        for (WorldPlayerIndexIncludingGaia i(0); i < getPlayerEnd(); i++) {
            if (PLAYER(i)->m_masterObjects[109] != NULL)
                PLAYER(i)->m_masterObjects[109]->m_garrisonCapacity = 0;
            if (PLAYER(i)->m_masterObjects[71] != NULL)
                PLAYER(i)->m_masterObjects[71]->m_garrisonCapacity = 0;
            if (PLAYER(i)->m_masterObjects[141] != NULL)
                PLAYER(i)->m_masterObjects[141]->m_garrisonCapacity = 0;
            if (PLAYER(i)->m_masterObjects[142] != NULL)
                PLAYER(i)->m_masterObjects[142]->m_garrisonCapacity = 0;
            if (PLAYER(i)->m_masterObjects[79] != NULL)
                PLAYER(i)->m_masterObjects[79]->m_garrisonCapacity = 0;
            if (PLAYER(i)->m_masterObjects[234] != NULL)
                PLAYER(i)->m_masterObjects[234]->m_garrisonCapacity = 0;
            if (PLAYER(i)->m_masterObjects[235] != NULL)
                PLAYER(i)->m_masterObjects[235]->m_garrisonCapacity = 0;
            if (PLAYER(i)->m_masterObjects[236] != NULL)
                PLAYER(i)->m_masterObjects[236]->m_garrisonCapacity = 0;
            if (PLAYER(i)->m_masterObjects[82] != NULL)
                PLAYER(i)->m_masterObjects[82]->m_garrisonCapacity = 0;
            if (PLAYER(i)->m_masterObjects[33] != NULL)
                PLAYER(i)->m_masterObjects[33]->m_garrisonCapacity = 0;
        }
    }

    g_obstructionManager->setGroundKinds();
    return Result("", 0);
}

#undef PLAYER
#undef PLAYER_NO_GAIA

// 0x696c70
// The game screen's saving message shown around BaseWorld's autosave.
Result World::autoSave()
{
    GameScreen *screen = g_gameScreen;
    if (screen != NULL)
        screen->showSaveProgress(1, NULL, 0);
    Result result = BaseWorld::autoSave();
    if (screen != NULL)
        screen->showSaveProgress(0, NULL, 0);
    return result;
}

// A parser's error kept in a scenario (DE's errorInfo): an AIErrorInfo
// (aiexpert.h) as the scenario's readers make it, empty, its line 0 and its
// code 0x16.
static inline void clearParseError(AIErrorInfo *error)
{
    error->m_line = 0;
    error->m_code = 0x16;
    error->m_file[0] = 0;
    error->m_message[0] = 0;
}

// String's formatting constructor of two arguments as the executable has
// it at World::readScenario: the copy kept out of line (0x53e030,
// game/basegame.cpp), its arguments passed by value.
struct OutOfLineText : String {
    __declspec(noinline) OutOfLineText(const char *format, FormatArgument a0, FormatArgument a1)
        : String(format, a0, a1)
    {
    }
};

// 0x696d10
// 0.904. What brings it there, first
// divergence first: (1) the data's read checked in a block of its own, its
// Result destroyed before the path is made (EH state 0x15), 0.700; (2) the
// path made by String's two-argument formatting constructor kept out of
// line (OutOfLineText above: 0x53e030, the arguments by value), 0.836:
// it pays only with (1) in place (see lever bz below); (3) the data a
// std::vector<unsigned char> (the Definitive Edition's
// `std::vector<BYTE> fileData`), given to SaveMemoryToFile as its chars:
// MSVC expands a destructor instance only when it has a single site in
// the file (headers' inline code included), and vector<char> has others
// here (rgefile.h's inline ~RgeFile, memorywritestream.h's implicit
// destructor, writeScenario's file data), so the executable's expansion
// at the three ways out says the type is another, 0.904. Left: the last
// success, which the executable builds by calling 0x4327c0, and the frame.
// The base's, then (not for a random map) what the world's scenario keeps
// after it: its terrain tables and, from version 1.18, whether AI scripts
// follow, a parser's error (kept in a local, not looked at), and each script
// (a name, its size and its bytes) saved among the data set's AI files.
// 0.66 for the compiler's inlining only (checked op by op with the frame
// offsets set aside: 0.90, the rest is the inlining): the reads, their
// sizes and order, the version tests, the calls and their arguments are the
// executable's. The executable calls two copies the compiler kept out of
// line, Result's success constructor (0x4327c0, shared by the two
// `return Result("", 0)`) and String's two-argument formatting constructor
// (0x53e030, its arguments passed by value), where this build expands
// both; that adds two exception states and 0x1c bytes to the frame, which
// moves every slot. Tried: 0.684 with the data's read check written out
// (lever ss). The executable also calls the data's resize out of line
// (std::vector<char>::_Resize, 0x43d380): a member template of resize's own
// lambda, which no declaration can name. One
// `return Result("", 0)`, the scripts' part under the
// version test, as the executable's one call of 0x4327c0 suggests. Without
// (1), lever bz (the path built by an out-of-line OutOfLineText) drops it
// to 0.660, the executable's frame being the larger, and the scripts' loop
// as a while (lever cb) to 0.683: the loop not taken. The flag passed on
// as `+forRandomMap` (lever pp; a bool parameter: the
// same value).
Result World::readScenario(Stream *infile, int version, bool forRandomMap)
{
    RESULT_CHECK(BaseWorld::readScenario(infile, version, +forRandomMap));
    if (forRandomMap)
        return Result("", 0);
    if (m_triggerSystem != NULL)
        delete m_triggerSystem;
    Result result;
    m_triggerSystem = new TriggerSystem(&result, infile, this);
    RESULT_CHECK(result);
    if (!(version == 0x34312e31 || version == 0x35312e31 || version == 0x36312e31 || version == 0x37312e31)) {
        AIErrorInfo parseError;
        clearParseError(&parseError);
        int hasAiFiles;
        int hasParseError;
        RESULT_CHECK(infile->Read(&hasAiFiles, 4));
        RESULT_CHECK(infile->Read(&hasParseError, 4));
        if (hasParseError != 0)
            RESULT_CHECK(infile->Read(&parseError, 0x18c));
        if (hasAiFiles != 0) {
            int numAiFiles = 0;
            RESULT_CHECK(SRead("", 0, "&numAiFiles", infile, &numAiFiles));
            for (int i = 0; i < numAiFiles; i++) {
                int nameLength;
                RESULT_CHECK(infile->Read(&nameLength, 4));
                String name;
                name.SetLength(nameLength, ' ');
                RESULT_CHECK(infile->Read(const_cast<char *>(name.cString()), nameLength));
                int size;
                RESULT_CHECK(infile->Read(&size, 4));
                if (size > 0) {
                    std::vector<unsigned char> data;
                    data.resize(size);
                    {
                        Result checked = (infile->Read(data.data(), data.end() - data.begin()));
                        if (checked.failure)
                            return checked;
                        checked.inspected = true;
                    }
                    OutOfLineText path("%s%s", name.cString(),
                                g_game->getGameOptions().pointer->mrefDlcOptions.pointer->m_dataSet.pointer->m_extensions.getExtension(1));
                    path.ReplaceAll("/", "\\", true);
                    RESULT_CHECK(g_fileSystem->SaveMemoryToFile(reinterpret_cast<const char *>(data.data()), data.end() - data.begin(), path.cString(),
                                                                StoragePoint::TEMP_FILES, true));
                }
            }
        }
    }
    return Result("", 0);
}


// 0x697620
// Frame and registers only: the calls, their arguments, the tests
// and their order and the stores are the executable's; it keeps the count,
// this and the second player in other frame slots and registers.
// 0.913 with the team and the count in one-element arrays (lever ag, arr3).
void World::remakeTeams()
{
    if (g_game->getGameOptions().pointer->mTeamsLocked)
        return;
    int team[1] = {2};
    unsigned int count[1] = {m_players.size()};
    m_playerTeams.fill(1);
    for (unsigned int i = 1; i < count[0]; i++) {
        WorldPlayer *player = m_players[i].get();
        if (player == NULL || getPlayerTeam(WorldPlayerIndexIncludingGaia(i)) > 1 || team[0] == 1)
            continue;
        int allies = 0;
        for (unsigned int j = 1; j < count[0]; j++) {
            WorldPlayer *other = m_players[j].get();
            if (other != NULL && j != i && getPlayerTeam(WorldPlayerIndexIncludingGaia(j)) <= 1
                && player->getRelation(WorldPlayerIndexIncludingGaia(j)) == 0
                && other->getRelation(WorldPlayerIndexIncludingGaia(i)) == 0 && player->getAlliedVictory() == true
                && other->getAlliedVictory() == true) {
                allies++;
                setPlayerTeam(WorldPlayerIndexIncludingGaia(j), team[0]);
            }
        }
        if (allies > 0) {
            setPlayerTeam(WorldPlayerIndexIncludingGaia(i), team[0]);
            team[0]++;
            if (team[0] > 5)
                team[0] = 1;
        }
    }
}

// 0x697800
// The treaty is ended around BaseWorld's part (the players' relations are
// saved as they were before it) and begun again after it at the world's
// time. The first loop of the chat's lines (those after the last written,
// when the lines went past the end and started again) writes each text's
// length without its end, the second loop with it: both as the executable
// has them.
Result World::save(Stream *outfile, int mpSave)
{
    int hasAi = m_aiExpert != NULL;
    RESULT_CHECK(outfile->Write(&hasAi, 4));
    if (hasAi) {
        RESULT_CHECK(m_aiExpert->save(outfile));
        RESULT_CHECK(m_aiScriptGlobals->save(outfile));
    }
    int treatyOn = isTreatyOn();
    if (treatyOn == 1)
        m_treatyTimer->end(m_playerKinds, false);
    RESULT_CHECK(BaseWorld::save(outfile, mpSave));
    if (treatyOn == 1)
        m_treatyTimer->begin(m_playerKinds, m_worldTime);

    RESULT_CHECK(outfile->Write(&m_victoryType, 4));
    RESULT_CHECK(outfile->Write(&m_artifactCount, 4));
    RESULT_CHECK(outfile->Write(&m_ruinCount, 4));
    RESULT_CHECK(outfile->Write(&m_isCountdownVictory, 1));
    RESULT_CHECK(outfile->Write(&m_countdownClock, 4));
    RESULT_CHECK(SWriteValue("", 0, "mScoreDisplayOn", outfile, static_cast<unsigned char>(m_scoreDisplayOn)));
    RESULT_CHECK(SWriteValue("", 0, "mTimeDisplayOn", outfile, static_cast<unsigned char>(m_timeDisplayOn)));
    RESULT_CHECK(outfile->Write(&m_controllingComputerPlayer, 1));
    RESULT_CHECK(outfile->Write(&m_startDefaultPrice, 4));
    RESULT_CHECK(outfile->Write(&m_minPrice, 4));
    RESULT_CHECK(outfile->Write(&m_maxPrice, 4));
    RESULT_CHECK(outfile->Write(&m_priceDelta, 4));
    RESULT_CHECK(outfile->Write(&m_woodPrice, 4));
    RESULT_CHECK(outfile->Write(&m_foodPrice, 4));
    RESULT_CHECK(outfile->Write(&m_stonePrice, 4));
    RESULT_CHECK(outfile->Write(&m_orePrice, 4));
    RESULT_CHECK(outfile->Write(&m_woodPriceDelta, 4));
    RESULT_CHECK(outfile->Write(&m_oldWoodPriceAdj, 4));
    RESULT_CHECK(outfile->Write(&m_stonePriceDelta, 4));
    RESULT_CHECK(outfile->Write(&m_oldStonePriceAdj, 4));
    RESULT_CHECK(outfile->Write(&m_foodPriceDelta, 4));
    RESULT_CHECK(outfile->Write(&m_oldFoodPriceAdj, 4));
    RESULT_CHECK(outfile->Write(&m_orePriceDelta, 4));
    RESULT_CHECK(outfile->Write(&m_oldOrePriceAdj, 4));
    RESULT_CHECK(outfile->Write(&m_lastTradeUpdateTime, 4));
    RESULT_CHECK(outfile->Write(&m_worldInventory[0], 4));
    RESULT_CHECK(outfile->Write(&m_worldInventory[1], 4));
    RESULT_CHECK(outfile->Write(&m_worldInventory[2], 4));
    RESULT_CHECK(outfile->Write(&m_worldInventory[3], 4));
    bool flag = g_game->getGameOptions().pointer->mGameMode == 2;
    RESULT_CHECK(outfile->Write(&flag, 1));
    flag = g_game->getGameOptions().pointer->mGameMode == 1;
    RESULT_CHECK(outfile->Write(&flag, 1));
    RESULT_CHECK(outfile->Write(&unk_0x298, 1));
    RESULT_CHECK(outfile->Write(reinterpret_cast<char *>(&unk_0x298) + 1, 1));
    RESULT_CHECK(outfile->Write(reinterpret_cast<char *>(&unk_0x298) + 2, 1));
    RESULT_CHECK(outfile->Write(&m_scoreBelow500, 1));
    RESULT_CHECK(outfile->Write(&m_scoreBelow1000, 1));
    RESULT_CHECK(outfile->Write(&m_wonderBelow500, 1));
    RESULT_CHECK(outfile->Write(&m_wonderBelow1000, 1));
    RESULT_CHECK(outfile->Write(&m_wonderCountdown, 4));
    RESULT_CHECK(m_triggerSystem->save(outfile));
    for (unsigned int i = 0; i < 8; i++)
        RESULT_CHECK(SWriteWithTypeConversion<char>("", 0, "playerTeams[ i ]", outfile, &m_playerTeams[i]));

    int visibility = g_game->getGameOptions().pointer->mVisibility;
    RESULT_CHECK(outfile->Write(&visibility, 4));
    int fogOfWar = g_game->getGameOptions().pointer->mFogOfWarEnabled;
    RESULT_CHECK(outfile->Write(&fogOfWar, 4));
    int mapSize = g_game->getGameOptions().pointer->mMapSize;
    RESULT_CHECK(outfile->Write(&mapSize, 4));
    int populationLimit = g_game->getGameOptions().pointer->mPopulationLimit;
    RESULT_CHECK(outfile->Write(&populationLimit, 4));
    char gameMode = static_cast<char>(g_game->getGameOptions().pointer->mGameMode);
    RESULT_CHECK(outfile->Write(&gameMode, 1));
    bool teamsLocked = g_game->getGameOptions().pointer->mTeamsLocked;
    RESULT_CHECK(outfile->Write(&teamsLocked, 1));
    char treatyLength = static_cast<char>(g_game->getGameOptions().pointer->mTreatyLength);
    RESULT_CHECK(outfile->Write(&treatyLength, 1));
    RESULT_CHECK(outfile->Write(&m_cheatCodesUsed, 4));

    // The chat's lines, oldest first (none in a multiplayer save).
    int count = 0;
    if (mpSave) {
        RESULT_CHECK(outfile->Write(&count, 4));
        return Result("", 0);
    }
    int last = g_chat->GetLineCount();
    int next = last + 1;
    count = 50;
    if (!g_chat->hasWrapped())
        count = next;
    RESULT_CHECK(outfile->Write(&count, 4));
    if (g_chat->hasWrapped()) {
        for (int i = next; i < 50; i++) {
            char *text = g_chat->GetLine(i);
            int length = 0;
            if (text != NULL)
                length = strlen(text);
            RESULT_CHECK(outfile->Write(&length, 4));
            if (length > 0)
                RESULT_CHECK(outfile->Write(text, length));
        }
    }
    for (int i = 0; i <= last; i++) {
        char *text = g_chat->GetLine(i);
        int length = 0;
        if (text != NULL)
            length = strlen(text) + 1;
        RESULT_CHECK(outfile->Write(&length, 4));
        if (length > 0)
            RESULT_CHECK(outfile->Write(text, length));
    }
    return Result("", 0);
}

// 0x698be0
Result World::saveScenario(const FilePath &path)
{
    ref_ptr<RgeFile> file;
    RESULT_CHECK(RgeFile::openWrite(&file, path));
    RESULT_CHECK(writeScenario(file));
    if (s_exportMap.m_set)
        exportMap(path.Resolve().cString());
    return Result("", 0);
}

// 0x698e40
// A cheat sent to all, from the world's player. The game counts as cheated
// (its report at the end says so).
void World::sendCheat(short cheat)
{
    m_cheatCodesUsed = 1;
    static_cast<TRIBE_Command *>(m_commands)->sendCheat(WorldPlayerIndexIncludingGaia(m_localPlayerIndex), cheat);
}

// 0x698e70
int World::setPlayerTeam(WorldPlayerIndexIncludingGaia player, int team)
{
    m_playerTeams[player.m_value - 1] = team;
    return 1;
}

// 0x698e90
// 0.906: the calls, the tests and their order are the executable's; it keeps
// the index and the count in registers and the settings' offset in the
// frame, and decrements the counts through a register of -1.
// 0.967 with the count in a one-element array (lever ag, arr3).
void World::createPlayers(const std::vector<WorldPlayerSettings> &settings)
{
    if (m_commands->m_comm->IsHost() && hasComputerPlayer(settings))
        createAi();
    unsigned int count[1] = {settings.size()};
    for (unsigned int i = 0; i < count[0]; i++)
        m_players[i] = createWorldPlayer(this, settings[i]);
    m_dummyPlayer.reset();
    m_dummyPlayer = createWorldPlayer(this, settings[0]);
    m_playerKinds->countPlayers();
}

// 0x6990c0
void World::createAi()
{
    m_aiExpert = new AIExpert(m_aiExpertLimits[0], m_aiExpertLimits[1], m_aiExpertLimits[2], m_aiExpertLimits[3]);
    m_aiScriptGlobals = new AIScriptGlobals(this, m_aiExpert);
    defineAIScriptLanguage(this, m_aiExpert);
    defineAIScriptActions(this, m_aiExpert);
    defineAIScriptDataNames(this, m_aiExpert);
    if (m_dlcOptions.pointer->m_dataSet.pointer->m_id == 1) {
        defineAIScriptExpansionNames1(this, m_aiExpert);
        defineAIScriptExpansionNames2(this, m_aiExpert);
    }
    m_aiExpert->updateFacts();
}

// The report's cheats: 0 off, 1 on, 2 on and used (0x699210 expands it).
static __forceinline unsigned char cheatsUsed(unsigned char enabled, int used)
{
    if (enabled)
        enabled = (used != 0) + 1;
    return enabled;
}

// 0x699210
// ehstates.py: 34 states each; the one divergence is the
// last: the report's entries' array destructor (8 x 0x74) runs under
// state 0x13 there with the array's address kept in a frame word, 0x14
// here: a state numbered one higher, not tried.
// The report goes to the provider's statistics, which the browser's offline
// provider ignores; a won scenario also marks the player's progress. The
// jump table of the victory's kinds (0x699c78) is the switch's.
// The players' state call made to WorldPlayer's
// slot 1 directly as the executable does (every player class keeps
// 0x748a40 there, so the same code runs) and the size test as `> 0` (sar,
// lever de).
// The calls, tests and stores are in order; the frame's slots (the
// report's temporaries, the loops' counters kept in registers across the
// statistics' calls) differ, two attempts. The executable's
// exception states run one ahead from the report's players' array on (3
// where a plain report has 2; an empty constructor written for GameEndReport
// changes nothing): the report is a class derived
// without members from the one holding its data (icomm_stats.h: the states
// run 0, 3, 4, 5 as the executable's) and the cheats' kind through
// cheatsUsed. Left: the computers' count kept in a register (this build
// spills it) and the frame 8 bytes larger, layout only. The count
// as an unsigned char local (0.850) or read after the scenario's copy
// (0.862, the same) does not keep it in a register; left. boolscan:
// the entry's won and top-of-team bytes are unsigned char, not
// bool (the executable stores isTopOfTeam's int as a byte with no test, and
// tests the won byte against 0 for setFinalState): 0.865, values unchanged
// (both are 0 or 1). 0.867 with the players' end read once (lever eg; the
// loop does not change the players' list).
void World::reportGameEnd()
{
    GameEndReport report;
    int computers = m_playerKinds->m_computerCount;
    ref_ptr<TribeScenario> scenario = m_scenario;
    if (scenario.pointer != NULL)
        report.m_scenarioFile = scenario.pointer->m_scenarioName.cString();
    report.m_computerCount = (unsigned char)computers;
    report.m_seconds = m_worldTime / 1000;
    report.m_cheats = cheatsUsed(g_game->getGameOptions().pointer->mCheatsEnabled, m_cheatCodesUsed);
    switch (m_victoryKind) {
    case 0:
        report.m_victoryKind = 0;
        break;
    case 1:
        report.m_victoryKind = 1;
        break;
    case 2:
        report.m_victoryKind = 6;
        break;
    case 100:
        report.m_victoryKind = 2;
        break;
    case 101:
        report.m_victoryKind = 3;
        break;
    case 102:
        report.m_victoryKind = 4;
        break;
    case 103:
        report.m_victoryKind = 5;
        break;
    case 104:
        report.m_victoryKind = 7;
        break;
    default:
        report.m_victoryKind = 8;
        break;
    }
    report.m_version = g_game->getGameOptions().pointer->mVersion;
    GameOptions *options = g_game->getGameOptions().pointer;
    report.m_mapSize = (unsigned char)options->mMapSize;
    report.m_mapType = (unsigned char)options->getMapType();
    report.m_victory = *(unsigned char *)&options->mVictory;
    report.m_startingAge = (unsigned char)options->mStartingAge;
    report.m_endingAge = (unsigned char)options->mEndingAge;
    report.m_resourceLevel = (unsigned char)options->mResourceLevel;
    report.m_fullTechTree = options->mFullTechTreeEnabled;
    report.m_randomizePositions = options->mRandomizePositions;
    report.m_visibility = (unsigned char)g_game->getGameOptions().pointer->mVisibility;
    report.m_deathmatch = options->mGameMode == 2;
    report.m_populationLimit = (short)g_game->getGameOptions().pointer->mPopulationLimit;
    report.m_regicide = options->mGameMode == 1;
    report.m_startingUnits = options->mNumberOfStartingUnits;
    report.m_teamsLocked = g_game->getGameOptions().pointer->mTeamsLocked;
    report.m_speedLocked = g_game->getGameOptions().pointer->mSpeedLocked;
    for (auto it = m_players.begin(), itEnd = m_players.end(); it != itEnd; ++it) {
        std::vector<CommPlayer *> commPlayers = (*it)->getCommPlayers();
        bool allGone = true;
        for (auto commPlayer = commPlayers.begin(); commPlayer != commPlayers.end(); ++commPlayer) {
            if ((*commPlayer)->m_state != 3) {
                allGone = false;
                break;
            }
        }
        if (allGone && commPlayers.size() > 0)
            (*it)->WorldPlayer::setGameStatus(2); // the executable calls WorldPlayer's directly
    }
    CommPlayerIndexExcludingGaia count = g_commPlayers.getPlayerCount();
    for (unsigned int i = 0; i < (unsigned int)count.m_value; i++) {
        CommPlayer &commPlayer = g_commPlayers.m_players.m_items[i];
        GameEndPlayerReport &entry = report.m_players[i];
        if (!commPlayer.hasWorldPlace())
            continue;
        WorldPlayer *player = commPlayer.getWorldPlayer();
        if (player == NULL)
            continue;
        report.m_playerCount++;
        entry.m_name = player->getName(0);
        entry.m_score = (short)player->m_victoryConditions->getScore();
        int allies = 0;
        for (unsigned int j = 0; j < (unsigned int)count.m_value; j++) {
            CommPlayer &other = g_commPlayers.m_players.m_items[j];
            if (!other.hasWorldPlace())
                continue;
            // TODO(decomp): each place gets the reported player's own score,
            // not the other's: the executable asks commPlayer for its world
            // player here (`mov ecx, edi` at 0x69976e, edi the outer entry;
            // loopscan.py's stride hit), as kept.
            entry.m_scores[j] = (short)commPlayer.getWorldPlayer()->m_victoryConditions->getScore();
            if (commPlayer.m_index.m_value != other.m_index.m_value && commPlayer.getTeam() == other.getTeam())
                allies++;
        }
        GameOptionsPlayer *optionsPlayer = commPlayer.getGameOptionsPlayer();
        entry.m_won = player->m_gameStatus == 1;
        entry.m_civilization = (unsigned char)commPlayer.getCivilization().pointer->m_id;
        entry.m_scenarioPlace = (unsigned char)(optionsPlayer->mScenarioPlayerIndex.m_value + 1);
        entry.m_team = (unsigned char)(optionsPlayer->mResolvedTeam != 0 ? optionsPlayer->mResolvedTeam
                                                                         : optionsPlayer->mUserChosenTeam);
        entry.m_randomCivilization = optionsPlayer->mCivilizationChoice.getMode()->GetId() == 1;
        entry.m_allies = (unsigned char)allies;
        if (g_game->getGameOptions().pointer->mMultiPlayerKind == 1) {
            if (commPlayer.m_state == 5)
                commPlayer.setFinalState(entry.m_won != 0);
            entry.m_state = commPlayer.m_state;
        }
        entry.m_topOfTeam = isTopOfTeam(WorldPlayerIndexIncludingGaia(player->m_index));
        entry.m_militaryScore = (short)player->m_victoryConditions->getEntriesScore(0);
        entry.m_unitsKilled = (short)player->m_victoryConditions->getEntryAmount(0);
        entry.m_unitsRazed = (short)player->m_victoryConditions->getEntryAmount(0x1f);
        entry.m_amount0x58 = (short)player->m_victoryConditions->getEntryAmount(0x58);
        entry.m_unitsLost = (short)player->m_victoryConditions->getEntryAmount(1);
        entry.m_amount0x50 = (short)player->m_victoryConditions->getEntryAmount(0x50);
        entry.m_amount0x59 = (short)player->m_victoryConditions->getEntryAmount(0x59);
        entry.m_amount10 = (short)player->m_victoryConditions->getEntryAmount(10);
        entry.m_economyScore = (short)player->m_victoryConditions->getEntriesScore(1);
        entry.m_amount0x54 = player->m_victoryConditions->getEntryAmount(0x54);
        entry.m_amount0x55 = player->m_victoryConditions->getEntryAmount(0x55);
        entry.m_amount0x56 = player->m_victoryConditions->getEntryAmount(0x56);
        entry.m_amount0x57 = player->m_victoryConditions->getEntryAmount(0x57);
        entry.m_amount0x5b = (short)player->m_victoryConditions->getEntryAmount(0x5b);
        entry.m_amount0x20 = (short)player->m_victoryConditions->getEntryAmount(0x20);
        entry.m_amount0x1c = (short)player->m_victoryConditions->getEntryAmount(0x1c);
        entry.m_amount0x1b = (short)player->m_victoryConditions->getEntryAmount(0x1b);
        entry.m_scoreGroup3 = (short)player->m_victoryConditions->getEntriesScore(3);
        entry.m_feudalTime = -1;
        entry.m_castleTime = -1;
        entry.m_imperialTime = -1;
        PlayerHistoryEvent *event = player->m_history->findEvent(0);
        if (event != NULL)
            entry.m_feudalTime = (unsigned int)event->m_time / 1000;
        event = player->m_history->findEvent(1);
        if (event != NULL)
            entry.m_castleTime = (unsigned int)event->m_time / 1000;
        event = player->m_history->findEvent(2);
        if (event != NULL)
            entry.m_imperialTime = (unsigned int)event->m_time / 1000;
        entry.m_amount7 = (unsigned char)player->m_victoryConditions->getEntryAmount(7);
        unsigned short researched = (unsigned short)player->m_victoryConditions->getEntryAmount(0x11);
        entry.m_techsResearched = (unsigned char)researched;
        entry.m_techsPercent = (unsigned char)(int)((float)researched / (float)player->m_techTree->countResearchable() * 100.0f);
        entry.m_scoreGroup5 = (short)player->m_victoryConditions->getEntriesScore(5);
        entry.m_amount0x53 = (unsigned char)player->m_victoryConditions->getEntryAmount(0x53);
        entry.m_amount0x51 = (unsigned char)player->m_victoryConditions->getEntryAmount(0x51);
        entry.m_amount13 = (unsigned char)player->m_victoryConditions->getEntryAmount(0xd);
        entry.m_amount5 = (short)player->m_victoryConditions->getEntryAmount(5);
    }
    CommPlayer *local = g_commPlayers.getLocalPlayer();
    if (local->hasWorldPlace() && local->getWorldPlayer()->m_gameStatus == 1) {
        PlayerProfile *profile = g_playerProfileManager->m_profiles.pointer
                                     ->m_profiles[g_playerProfileManager->m_profiles.pointer->m_current].pointer;
        ref_ptr<GameOptions> options2 = g_game->getGameOptions();
        ref_ptr<RefCounted> server = options2.pointer->mrefScenarioServer;
        if (server.pointer != NULL) {
            ref_ptr<RefCounted> progress = static_cast<ScenarioServer *>(server.pointer)->getCampaignScenario();
            if (progress.pointer != NULL)
                profile->m_campaignProgressList.markMissionWon(progress.pointer);
        }
    }
    m_commands->m_comm->reportGameEnd(report);
}

// 0x699d10
int World::isTreatyOn()
{
    if (m_treatyTimer != NULL && m_treatyTimer->m_state == 1)
        return 1;
    return 0;
}

// 0x699d30
// The chapter's random draw reseeds the generator with itself (lines 5673
// and 5674 of the original world.cpp; 5684 and 5685 when neither recording
// nor replaying).
// 0.990, the treaty's state read through the member, not
// a copy, so the compiler keeps the delete's test against NULL as the
// executable does.
int World::update(int unk)
{
    m_worldTimeDeltaSeconds = 0.0f;
    BaseWorld::update(unk);
    if (m_worldTimeDeltaSeconds > 0.0f) {
        if (m_treatyTimer != NULL) {
            m_treatyTimer->update(m_worldTime, m_playerKinds);
            if (m_treatyTimer->m_state == 3) {
                delete m_treatyTimer;
                m_treatyTimer = NULL;
            }
        }
        if (m_triggerSystem != NULL)
            m_triggerSystem->update();
    }
    if (g_chapterPending != 0) {
        TCommCommandLog &log = m_comm->m_commandLog;
        if (log.m_recording) {
            log.saveChapter().warnIfFailed();
            bool host = g_game->getGameOptions().pointer->mMultiPlayerKind == 1 && m_comm->IsHost();
            if (host)
                m_comm->setSpeedAdjustEnabled(false);
        } else if (log.m_replaying) {
            debug_srand(__FILE__, 5674, debug_rand(__FILE__, 5673));
            log.loadChapter(0).warnIfFailed();
        } else {
            debug_srand(__FILE__, 5685, debug_rand(__FILE__, 5684));
        }
        if (g_gameScreen != NULL)
            g_gameScreen->showSaveProgress(0, NULL, 0);
        g_chapterPending = 0;
    }
    updatePlayerVisibility();
    return m_gameState;
}

// 0x699f60
// A treaty's alliances are put away around the base's, then the treaty
// begun again at the world's time; outside a game's state 2, with friend or
// foe colours (option 8 off: the unique colours) the players' colours made
// again (Game 0x6374f0) and the game screen's 0x6c63e0 and 0x6be490 while
// the world shows it.
void World::updatePlayerVisibility()
{
    int treaty = isTreatyOn();
    if (treaty == 1)
        m_treatyTimer->end(m_playerKinds, false);
    BaseWorld::updatePlayerVisibility();
    if (treaty == 1)
        m_treatyTimer->begin(m_playerKinds, m_worldTime);
    if (m_gameState != 2 && g_registryOptions->getNumberOption(8) == 0) {
        GameScreen *screen = g_gameScreen;
        g_game->setUniquePlayerColors(1);
        if (m_scoreDisplayOn && screen != NULL) {
            screen->refreshScores();
            screen->setScoreDisplay(m_scoreDisplayOn, g_gameScreen->m_scoreMode);
        }
    }
}

// 0x69a010
// (Result's, engine/result.h: kept out of line here.)
bool Result::warnIfFailed() const
{
    if (!*this) {
        Warning(description().c_str());
        return true;
    }
    return false;
}

// The version a scenario's file begins with, its four characters written as
// one number. The name is the executable's: the stream's text for the write
// below spells it (strscan).
#define SCENARIO_VERSION_STRING_1_21 "1.21"

// 0x69a0a0, 0x689070 (lambda)
// Tried: ~RgeFile taken out of rgefile.h (declared there, defined
// inline in rgefile.cpp) leaves this function at 0.777 and the file data's
// vector<char> destructor still called: other headers this file parses
// have vector<char> inline code too (filesystem.h, strings.h, json.h,
// stdserializer.h, resourcemanager.h...); reverted. Measured with
// shadow copies of the headers (compare.py --flag=/I, vector<char> made
// vector<signed char> in each): the destructor expands (same 0.786, order
// 0.468 against 0.555, 3128 bytes) only when rgefile.h, resourcemanager.h
// AND commpackets.h all lose their vector<char> inline code (~RgeFile,
// RawMemoryResource's inline constructors and implicit destructor,
// CommandPacket's set/getCommandData); any one of them left stops it, the
// other five headers with vector<char> do not matter. Not kept: three
// shared headers for a same-up, order-down mix in one function.
// The version and the header go through a stream of the bytes as they are,
// the rest through the compressor: the scenario's own part through a
// SerializeStream on one stream, everything after it through another on
// the same file. The objects kept are those of each player's two lists but
// for the dopplegangers (class 25) and the annexes of a building (class 80
// with a head building). The AI scripts the players' rules files load are
// found through an expert set up for the time it takes to read them (a
// script that does not read fails the write), and written whole after
// their names: what World::readScenario reads.
// 0.756, frame and the Result question only (two attempts): the calls, their
// arguments, the tests and the writes are the executable's in order
// (checked call by call). The executable keeps the streams and the
// Results in other frame slots, destroys some checked Results with the
// shared pointer's release expanded and 0x431a30 where this build calls
// the destructor (and the reverse), shares one slot for the two loops'
// facing, and expands the file data's vector's destructor (calling only
// the deallocation, 0x5cbd70) where this build calls it. Declaring the
// facing once for both loops moves the whole frame (0.676). The
// stream and the objects' count held in one-element arrays
// (lever ag).
// The lambda: exact (the name found returns
// first, with its own success, as the executable has it; it passes
// resolveAiFile's first two arguments by value, built in place on the
// stack as the executable has them).
// The count of the second list read once (lever
// el; the loop only counts).
// `parserError` declared first (declup; constant-initialised,
// no earlier use of the name): the rest as above.
// 0.777, the carrier declared at the top of the
// objects' loop body (declup2; constant-initialised, no earlier use in the body).
// The next object id's write checked as the executable
// tests it (`failure.get() != nullptr` into a flag, its setne;
// boolscan). What is left, in order: a parser error
// store and the streams' set-up stores scheduled apart; the error ways
// out of the players' loops laid out in another order (the executable
// puts each loop's returns after its body; block placement), and the
// frame (4 bytes smaller here). The file data's std::vector<char>
// destructor, expanded there and called here: the instance has other
// sites in this file's headers (rgefile.h's inline ~RgeFile and
// memorywritestream.h's implicit destructor each stop a lone vector<char>
// local from being expanded, measured one header at a time), so the
// original file had no such inline code in sight. Lead for a shared-header
// change: ~RgeFile out of the header.
Result World::writeScenario(const ref_ptr<RgeFile> &file)
{
    int parserError = 0;
    int scenario_player_num = m_players.size();
    RgeStream rgeUncompressedStream(file, 1);
    RESULT_CHECK(SWrite("", 0, "*reinterpret_cast<long*>(SCENARIO_VERSION_STRING_1_21)", &rgeUncompressedStream,
                        reinterpret_cast<const long *>(SCENARIO_VERSION_STRING_1_21)));
    RESULT_CHECK(ScenarioFileHeader::writeScenarioHeader(&rgeUncompressedStream, m_scenario.pointer));

    RgeStream rgeCompressedStream(file, 0);
    SerializeStream serializeCompressedStream(&rgeCompressedStream, 1);
    RgeStream rgeStream(file, 0);
    Stream *outfile[1] = {&rgeStream};
    int nextObjectId = getNextObjectId();
    {
        Result checked = SWrite("", 0, "getNextObjectId()", outfile[0], &nextObjectId);
        bool failed = checked.failure.get() != nullptr;
        if (failed)
            return checked;
        checked.inspected = true;
    }
    RESULT_CHECK(m_scenario.pointer->write(this, &serializeCompressedStream));
    RESULT_CHECK(m_map->scenario_save(outfile[0]));

    RESULT_CHECK(outfile[0]->Write(&scenario_player_num, 4));
    for (int index = 1; index < (int)m_players.size(); index++)
        RESULT_CHECK(m_players[index]->scenario_save(outfile[0]));

    for (int index = 0; index < (int)m_players.size(); index++) {
        int count = 0;
        RGE_Player_Object_List *objects = m_players[index]->m_objects;
        for (int i = 0; i < objects->m_count; i++) {
            RGE_Static_Object *object = objects->m_list[i];
            if (object->m_master->m_masterType == 25)
                continue;
            if (object->m_master->m_masterType == 80 &&
                static_cast<TRIBE_Building_Object *>(object)->m_headBuilding != NULL)
                continue;
            count++;
        }
        objects = m_players[index]->m_sleepingObjects;
        for (int i = 0, iCount = objects->m_count; i < iCount; i++) {
            RGE_Static_Object *object = objects->m_list[i];
            if (object->m_master->m_masterType == 25)
                continue;
            if (object->m_master->m_masterType == 80 &&
                static_cast<TRIBE_Building_Object *>(object)->m_headBuilding != NULL)
                continue;
            count++;
        }
        RESULT_CHECK(outfile[0]->Write(&count, 4));

        RGE_Static_Object **list = m_players[index]->m_objects->m_list;
        int number[1] = {m_players[index]->m_objects->m_count};
        for (int i = 0; i < number[0]; i++) {
            RGE_Static_Object *object = list[i];
            if (object->m_master->m_masterType == 25)
                continue;
            if (object->m_master->m_masterType == 80 &&
                static_cast<TRIBE_Building_Object *>(object)->m_headBuilding != NULL)
                continue;
            RESULT_CHECK(outfile[0]->Write(&object->m_x, 4));
            RESULT_CHECK(outfile[0]->Write(&object->m_y, 4));
            RESULT_CHECK(outfile[0]->Write(&object->m_z, 4));
            RESULT_CHECK(outfile[0]->Write(&object->m_id, 4));
            RESULT_CHECK(outfile[0]->Write(&object->m_master->m_id, 2));
            RESULT_CHECK(outfile[0]->Write(&object->m_state, 1));
            float angle;
            if (object->m_master->m_masterType > 30)
                angle = static_cast<RGE_Moving_Object *>(object)->m_facing;
            else
                angle = (float)object->m_frame;
            RESULT_CHECK(outfile[0]->Write(&angle, 4));
            int frame = object->m_frame;
            if (object->m_sprite != NULL && object->m_spriteList != NULL)
                frame = (unsigned short)object->m_spriteList->getFrame(object->m_sprite);
            RESULT_CHECK(outfile[0]->Write(&frame, 2));
            int carrier = -1;
            if (object->m_carrier != NULL) {
                RESULT_CHECK(outfile[0]->Write(&object->m_carrier->m_id, 4));
            } else {
                RESULT_CHECK(outfile[0]->Write(&carrier, 4));
            }
        }

        list = m_players[index]->m_sleepingObjects->m_list;
        number[0] = m_players[index]->m_sleepingObjects->m_count;
        for (int i = 0; i < number[0]; i++) {
            int carrier = -1;
            RGE_Static_Object *object = list[i];
            if (object->m_master->m_masterType == 25)
                continue;
            if (object->m_master->m_masterType == 80 &&
                static_cast<TRIBE_Building_Object *>(object)->m_headBuilding != NULL)
                continue;
            RESULT_CHECK(outfile[0]->Write(&object->m_x, 4));
            RESULT_CHECK(outfile[0]->Write(&object->m_y, 4));
            RESULT_CHECK(outfile[0]->Write(&object->m_z, 4));
            RESULT_CHECK(outfile[0]->Write(&object->m_id, 4));
            RESULT_CHECK(outfile[0]->Write(&object->m_master->m_id, 2));
            RESULT_CHECK(outfile[0]->Write(&object->m_state, 1));
            float angle;
            if (object->m_master->m_masterType > 30)
                angle = static_cast<RGE_Moving_Object *>(object)->m_facing;
            else
                angle = (float)object->m_frame;
            RESULT_CHECK(outfile[0]->Write(&angle, 4));
            int frame = object->m_frame;
            if (object->m_sprite != NULL && object->m_spriteList != NULL)
                frame = (unsigned short)object->m_spriteList->getFrame(object->m_sprite);
            RESULT_CHECK(outfile[0]->Write(&frame, 2));
            if (object->m_carrier != NULL) {
                RESULT_CHECK(outfile[0]->Write(&object->m_carrier->m_id, 4));
            } else {
                RESULT_CHECK(outfile[0]->Write(&carrier, 4));
            }
        }
    }

    RESULT_CHECK(outfile[0]->Write(&scenario_player_num, 4));
    for (int index = 1; index < scenario_player_num; index++)
        RESULT_CHECK(m_players[index]->scenario_postsave(outfile[0]));
    RESULT_CHECK(m_triggerSystem->save(outfile[0]));

    // The rules files of the computer players, read by an expert of their
    // own; each file a script loads is kept in aiFiles under its name.
    m_aiExpert = new AIExpert(m_aiExpertLimits[0], g_readVersion < 12.4f ? m_aiExpertLimits[4] : m_aiExpertLimits[1], m_aiExpertLimits[2],
                             m_aiExpertLimits[3]);
    m_aiScriptGlobals = new AIScriptGlobals(this, m_aiExpert);
    std::map<String, FilePath> aiFiles;
    if (m_aiExpert != NULL && m_aiScriptGlobals != NULL) {
        defineAIScriptLanguage(this, m_aiExpert);
        defineAIScriptActions(this, m_aiExpert);
        defineAIScriptDataNames(this, m_aiExpert);
        if (m_dlcOptions.pointer->m_dataSet.pointer->hasCompatiblePackage(3)) {
            defineAIScriptExpansionNames1(this, m_aiExpert);
            defineAIScriptExpansionNames2(this, m_aiExpert);
        }
        m_aiExpert->updateFacts();

        int ruleSets[9];
        for (int index = 1; index < (int)m_players.size(); index++) {
            if (m_scenario.pointer->m_aiRulesFileNames[index - 1].Length() == 0 ||
                m_scenario.pointer->m_aiRulesTypes[index - 1] == 2 || m_scenario.pointer->m_aiRulesTypes[index - 1] == 1)
                ruleSets[index] = -1;
            else
                ruleSets[index] = m_aiExpert->addPlayerWithSymbols(10000);
        }
        defineAIScriptPlayerNames(0, 1, ruleSets);

        const DlcOptions *dlcOptions = m_dlcOptions.pointer;
        for (int index = 1; index < (int)m_players.size(); index++) {
            if (ruleSets[index] == -1)
                continue;
            AIErrorInfo error;
            clearParseError(&error);
            RESULT_CHECK(m_aiExpert->loadScript(
                ruleSets[index], GetBaseName(m_scenario.pointer->m_aiRulesFileNames[index - 1]),
                [&aiFiles, dlcOptions](const String &aiScriptBaseName, FilePath *resolvedPath) -> Result {
                    std::map<String, FilePath>::iterator found = aiFiles.find(aiScriptBaseName);
                    if (found != aiFiles.end()) {
                        *resolvedPath = found->second;
                        return Result("", 0);
                    }
                    RESULT_CHECK(resolveAiFile(dlcOptions, aiScriptBaseName, resolvedPath));
                    aiFiles.insert(std::make_pair(aiScriptBaseName, *resolvedPath));
                    return Result("", 0);
                },
                &error));
        }
        for (int index = 1; index < (int)m_players.size(); index++) {
            if (ruleSets[index] != -1)
                m_aiExpert->resetPlayer(ruleSets[index]);
        }
        if (m_aiExpert != NULL) {
            delete m_aiExpert;
            m_aiExpert = NULL;
        }
        if (m_aiScriptGlobals != NULL) {
            delete m_aiScriptGlobals;
            m_aiScriptGlobals = NULL;
        }
    }

    size_t numAiFiles = aiFiles.size();
    AIErrorInfo errorInfo;
    clearParseError(&errorInfo);
    int hasAiFiles = numAiFiles > 0;
    RESULT_CHECK(SWrite("", 0, "numAiFiles > 0", outfile[0], &hasAiFiles));
    RESULT_CHECK(SWrite("", 0, "parserError", outfile[0], &parserError));
    if (parserError)
        RESULT_CHECK(outfile[0]->Write(&errorInfo, sizeof(errorInfo)));
    if (numAiFiles > 0) {
        int count = numAiFiles;
        RESULT_CHECK(SWrite("", 0, "numAiFiles", outfile[0], &count));
        for (std::map<String, FilePath>::iterator entry = aiFiles.begin(); entry != aiFiles.end(); ++entry) {
            const String &baseName = entry->first;
            int length = baseName.Length() + 1;
            RESULT_CHECK(SWrite("", 0, "baseName.Length() + 1", outfile[0], &length));
            RESULT_CHECK(outfile[0]->Write(baseName.cString(), baseName.Length() + 1));
            std::vector<char> fileData;
            RESULT_CHECK(g_fileSystem->loadFileToMemoryBuffer(fileData, entry->second));
            unsigned int size = fileData.size();
            RESULT_CHECK(SWrite("", 0, "fileData.size()", outfile[0], &size));
            RESULT_CHECK(outfile[0]->Write(&fileData[0], fileData.size()));
        }
    }
    return Result("", 0);
}

// 0x68d0e0
void installWorldOptions(CommandLine *commandLine)
{
    commandLine->addCategory(&s_commandLineOptions);
}
