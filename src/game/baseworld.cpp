// baseworld.cpp: the world of a game (BaseWorld, by RTTI; the old
// RGE_Game_World), the base of World (game/world.cpp). Partly reconstructed:
// the constructor and destructor, the reset of a game's data (slot 9), the
// two lists the constructor and the destructor empty, the world's time, the
// placing of the teams (0x72b070 to 0x72b700), the shuffle of the players'
// places in the scenario (0x737ba0), the world's turn (slot 10, 0x738720)
// with the time scale (0x72ce80) and the time's advance (0x72d150), and its
// command-line options: the category "BaseWorld", its ten options and
// the function that adds the category, which Engine::create calls
// twenty-fourth (last).
//
// Original path: game/baseworld.cpp, the path the file's checks pass
// (0x729360 and others). The file runs from 0x729280 to about 0x73c6b0. It
// starts with two instances of the standard library's templates (0x729280, a
// std::shared_ptr's copy, and 0x7292b0, a std::vector's constructor, whose
// decorated names sort before the class's own), then BaseWorld's constructor
// (0x729360, which stores its virtual table) and destructors, the members of
// its one lambda's std::function (0x72a680 to 0x72a760) and its methods. Its
// last functions, read and write helpers ("readMarker" 0x73a710,
// "writeMarker" 0x73a890) and 0x73a9f0 ("PlayerMarker1"), sort after the
// methods; game/world/worldplayer.cpp's code begins at 0x73c6b0. In front
// lies code without virtual tables (from 0x722eb0, the workshop dialog's file
// and perhaps others).
// Its static initialisers are 463 to 473 (0x424050 to 0x424590), the category
// and the ten options and nothing else; its data here is 0xaf4734 to
// 0xaf4bd0.
//
// The adder (0x72ed50) sorts between the methods init_sprites (virtual slot
// 24, 0x72e190, which logs "init_sprites() begins") and loadDatFile (slot 29,
// 0x72ee50, "loadDatFile() begins"), after 0x72ed20 and before five small
// functions (0x72ed70 to 0x72ee30), four of them tests (of a unit class, of
// a player): a name starting "add" cannot sort there. World's file
// puts its adder between the same two slots (game/world.cpp). The name here
// is ours.
//
// Not reconstructed: everything else from 0x729280 to 0x73c6b0, among it
// slot 1 (init, 0x72d1a0), slot 2 (new_game, 0x732ba0), slot 15 (0x739e90)
// and the units' check 0x72bb00.

#include "game/baseworld.h"

#include <float.h>
#include <algorithm>
#include <stdio.h>
#include <string.h>

#include <windows.h>

#include "Decomp/Placeholders.h"
#include "engine/core/commandline.h"
#include "engine/core/log.h"
#include "engine/core/timesystem.h"
#include "engine/core/strformat.h"
#include "engine/localization/localizationmanager.h"
#include "engine/render/drawsystem.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/screenstack.h"
#include "engine/strings/strings.h"
#include "group.h"
#include "playermapinfo.h"
#include "fpscontrol.h"
#include "engine/filesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/rgefile.h"
#include "engine/filesystem/rgestream.h"
#include "engine/render/sprite.h"
#include "engine/serialize/streamserializer.h"
#include "engine/resource/resourcemanager.h"
#include "game/dlc/dlcpackage.h"
#include "game/dlc/dlcpackageunit.h"
#include "game/dlc/gamedataset.h"
#include "game/basegame.h"
#include "game/campaign/scenarioserver.h"
#include "game/settings/gamespeed.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/comm/commhandler/commplayer.h"
#include "game/comm/commcommandlog.h"
#include "game/filetypes/savegame/savegamefileextension.h"
#include "game/filetypes/savegame/singleplayersavegamefiletype.h"
#include "game/game.h"
#include "game/campaign/campaign.h"
#include "game/dlc/dlccampaign.h"
#include "game/filetypes/scenario/campaignfile.h"
#include "game/settings/difficulty.h"
#include "game/settings/gamemode.h"
#include "game/world/worldplayerfactory.h"
#include "game/world.h"
#include "game/world/worldplayer.h"
#include "game/campaign/tribescenario.h"
#include "game/filetypes/gamefiletype.h"
#include "command.h"
#include "game/settings/gameoptions.h"
#include "game/settings/gameoptionsplayer.h"
#include "game/settings/playerprofile.h"
#include "game/settings/playerprofilemanager.h"
#include "game/settings/playerprofiles.h"
#include "dmap.h"
#include "aspritelist.h"
#include "effects.h"
#include "map.h"
#include "masterplayer.h"
#include "obstructionmanager.h"
#include "pauserequest.h"
#include "rgesound.h"
#include "tchat.h"
#include "terrain.h"
#include "unit.h"

// The options (the category at 0xaf4734). They have no callbacks: the world
// reads an option's m_set (+0x40) where it needs it, in functions not
// reconstructed yet. Only REPLAY_AUTO_CHAPTER_SAVE is read in this build
// (by 0x730600 and 0x738720); the other nine are only written by their
// constructors. The compiler emits a file's static initialisers in the order
// of their names (??__E<name>@@YAXXZ), and these names sort as the
// executable has them (0x424050 the category, then 0x424110 to 0x424590 in
// the order of the options' names). The constructor of FlagCommandLineHandler
// is called out of line (0x53de60, a copy in game/basegame.cpp's code).

// Whether the world's time step is fixed (0xaeefa0, never set in this
// build), and the fixed step in seconds (0xaad418): with it, getWorldTimeDeltaSeconds
// gives that rather than the world's +0xe4.
static int s_fixedTimeStepOn = 0;
static float s_fixedTimeStep = 0.1f;

// Whether the comm handler's cycle is replaced by a fixed one (0xaeef9c,
// never set in this build), and its milliseconds (0xaad414, 100).
static int s_fixedCycleOn = 0;
static unsigned int s_fixedCycleTime = 100;
// Whether the AI log is kept (0xaeefdc, never set in this build), and the
// world's time it was last written at, plus one (0xaf4730).
static int s_aiLogOn = 0;
static unsigned int s_aiLogTime = 0;
// Cleared by the world's turn (0xaf46e8); nothing reads it.
static int DAT_00af46e8;
// The chat line a replay reads (0xaf4bd0).
static char s_replayChatText[0x200];

// 0x424050 (static initialiser 463)
static CommandLineCategory s_commandLineOptions("BaseWorld");   // 0xaf4734
// 0x424110 (static initialiser 464)
static FlagCommandLineHandler s_killPaths(&s_commandLineOptions, "KILLPATHS", "???");   // 0xaf4770
// 0x424510 (static initialiser 465)
static FlagCommandLineHandler s_randomizeFrames(&s_commandLineOptions, "RANDOMIZEFRAMES", "???");   // 0xaf47e0
// 0x424490 (static initialiser 466)
static FlagCommandLineHandler s_noWalls(&s_commandLineOptions, "NOWALLS", "???");   // 0xaf4850
// 0x424390 (static initialiser 467)
static FlagCommandLineHandler s_noHouses(&s_commandLineOptions, "NOHOUSES", "???");   // 0xaf48c0
// 0x424310 (static initialiser 468)
static FlagCommandLineHandler s_noGates(&s_commandLineOptions, "NOGATES", "???");   // 0xaf4930
// 0x424210 (static initialiser 469)
static FlagCommandLineHandler s_noCliffs(&s_commandLineOptions, "NOCLIFFS", "???");   // 0xaf49a0
// 0x424410 (static initialiser 470)
static FlagCommandLineHandler s_noHunting(&s_commandLineOptions, "NOHUNTING", "???");   // 0xaf4a10
// 0x424290 (static initialiser 471)
static FlagCommandLineHandler s_noFish(&s_commandLineOptions, "NOFISH", "???");   // 0xaf4a80
// 0x424190 (static initialiser 472)
static FlagCommandLineHandler s_noBirds(&s_commandLineOptions, "NOBIRDS", "???");   // 0xaf4af0
// 0x424590 (static initialiser 473)
static FlagCommandLineHandler s_replayAutoChapterSave(&s_commandLineOptions, "REPLAY_AUTO_CHAPTER_SAVE", "???");   // 0xaf4b60

// Not reconstructed yet.

// The world written into a text file of the name, for debugging (the
// world's turn, while g_outOfSync is set): game/game.cpp's 0x63a490.
void writeWorldDump(const char *name);
// fopen, kept in a function of main.cpp (0x7d4160).
FILE *openLogFile(const char *path, const char *mode);
// Globals of game/basegame.cpp (its data, 0xaef010 to 0xaef018).
extern int g_outOfSync;
// 0xab1b20: how near in speed two groups must be to merge for a player
// that breaks its formations by speed (0.2).
extern float g_groupSpeedTolerance;
extern int g_recordingFailed;

// The text of a game text's number in the player's language, "" when there
// is no such text. Inline (forced: the world's turn is too large for the
// compiler to expand it otherwise).
static __forceinline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// LocalizedString::GetText (inline; 0x5970a0 is its copy kept out of
// line), which checkUnits expands: its text itself when it is not looked
// up, else the language's text of its number or key ("" for none).
static __forceinline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    const char *found;
    if (text.m_id != -2) {
        _itoa_s(text.m_id, DAT_00ada368, 100, 10);
        found = g_localization->GetString(DAT_00ada368);
    } else {
        if (text.m_keyOrText.Length() == 0)
            return "";
        found = g_localization->GetString(text.m_keyOrText.cString());
    }
    return found != NULL ? found : "";
}

// A call that must succeed: its failure is the function's.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// Raises DAT_00af2740 while the world's new game runs (the executable's
// exception states show an object made first and destroyed last; inline,
// the name is ours).
struct NewGameScope {
    NewGameScope() { DAT_00af2740++; }
    ~NewGameScope() { DAT_00af2740--; }
};

// The world a world is (a function template outside a class, so called:
// every instance is the code that returns its argument, 0x426d40; the
// Definitive Edition's up_cast).
template <class T, class U>
T *worldCast(U *world);

template <class T, class U>
T *worldCast(U *world)
{
    return static_cast<T *>(world);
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

// Defined here.

float g_readVersion = FLT_MAX;     // 0xaae3e8
// The executable's number a saved game was written by (0xaae3ec, the
// save's temp_exe_id, 40600), read back by the world's load from 11.07;
// nothing else reads it.
static int s_readExeId = 40600;   // 0xaae3ec
// The markers the players' saves write between their parts (11, 22,
// 33; 0xaae3f3 to 0xaae3f5; the three bytes before them hold the same values).
unsigned char g_writeMarker1 = 11;  // 0xaae3f3
unsigned char g_writeMarker2 = 22;  // 0xaae3f4
unsigned char g_writeMarker3 = 33;  // 0xaae3f5
int DAT_00af46ec[13];       // 0xaf46ec
void **DAT_00de1160;        // 0xde1160
int g_worldTurnCount;           // 0xaf4720
int g_chapterPending;           // 0xaf4724
int g_lastRecordedChatLine;           // 0xaf4728
FILE *g_aiStatusLog;         // 0xaf472c

// 0x436a60 (the linker's one copy of the empty constructors that return
// their object; it lies in an earlier file's code)
GroupAttackPlanner::GroupAttackPlanner()
{
}

// The destructor (0x44a090, the linker's one copy of the empty functions
// of no argument) is in Decomp/Folded.cpp: defined here, its empty body let
// the compiler drop the call ~BaseWorld makes.

// 0x729360
// The members with a destructor are built in the order of the class; the
// rest is set in the body, in the executable's order.
// 0.959 (the world time's line, 278 in the
// executable, and +0x100's ten words cleared with memset, which the
// executable expands into stores and movups); the rest is the frame slot
// of the objects' count.
BaseWorld::BaseWorld()
    : m_allianceLocked(0),
      m_list(0),
      m_listCount(0),
      m_pathCounter(1),
      m_unitGroups(NULL),
      m_unitGroupCount(0),
      m_unitGroupCounter(1),
      m_groupAttackPlanner(NULL),
      m_objects(NULL),
      m_enteredObjectCount(0),
      m_objectCount(10000),
      m_negativeObjects(NULL),
      m_enteredNegativeObjectCount(1),
      m_negativeObjectCount(1000),
      m_playerGameVersion(1.14f),
      m_localPlayerIndex(-1),
      m_aiTimePerTurn(2),
      m_aiTimeLeft(2),
      m_aiTurnPlayer(g_nullWorldPlayerIndex.m_value)
{
    g_worldTurnCount = 0;
    m_particleSystem = NULL;
    m_regionMaps = new TerrainRegionMaps(this);
    m_unitGroups = new BUnitGroup();
    m_groupAttackPlanner = new GroupAttackPlanner();
    m_objects = new void *[m_objectCount];
    for (int i = 0; i < m_objectCount; i++)
        m_objects[i] = NULL;
    m_negativeObjects = new void *[m_negativeObjectCount];
    for (int i = 0; i < m_negativeObjectCount; i++)
        m_negativeObjects[i] = NULL;
    DAT_00de1160 = m_objects;
    unk_0x58 = 0;
    unk_0x5c = 0;
    unk_0x60 = 0;
    m_commands = NULL;
    m_effects = NULL;
    m_map = NULL;
    setWorldTime(0, __FILE__, __LINE__); // :278
    m_oldWorldTime = 0;
    m_worldTimeDelta = 0;
    m_worldTimeDeltaSeconds = 0;
    m_timer = 0;
    m_oldTime = 0;
    setSpeed(0);
    m_nextObjectId = 0;
    m_nextNegativeObjectId = -2;
    m_randomNumber = 14;
    m_localPlayerIndex = g_nullWorldPlayerIndex.m_value;
    m_gameState = 2;
    m_victoryKind = false;
    memset(unk_0x100, 0, sizeof(unk_0x100));
    m_objectLists[0] = new RGE_Object_List();
    m_objectLists[1] = new RGE_Object_List();
    m_objectLists[2] = new RGE_Object_List();
    m_objectLists[3] = new RGE_Object_List();
    m_objectLists[4] = new RGE_Object_List();
    m_objectLists[5] = new RGE_Object_List();
    m_objectLists[6] = new RGE_Object_List();
    m_usePresetObjectId = false;
    m_particleSystem = new ParticleSystem(this);
    clearList();
    clearUnitGroups();
    m_autosaveNumber = 0;
    m_taskLists = NULL;
    m_taskListCount = 0;
    m_lastChapterTime = 0;
    createActiveSpriteNodeManager();
}

// 0x729d90, 0x72a540 (deleting)
// 0.945: the two vectors' clear() expand their loop of releases in the
// executable; this compiler's library calls _Destroy out of line.
BaseWorld::~BaseWorld()
{
    if (m_particleSystem != NULL) {
        delete m_particleSystem;
        m_particleSystem = NULL;
    }
    if (m_regionMaps != NULL) {
        delete m_regionMaps;
        m_regionMaps = NULL;
    }
    if (m_commands != NULL) {
        delete m_commands;
        m_commands = NULL;
    }
    BaseWorld::resetGame();
    if (m_groupAttackPlanner != NULL) {
        delete m_groupAttackPlanner;
        m_groupAttackPlanner = NULL;
    }
    clearUnitGroups();
    if (m_unitGroups != NULL) {
        delete m_unitGroups;
        m_unitGroups = NULL;
    }
    if (m_objectLists[0] != NULL)
        delete m_objectLists[0];
    if (m_objectLists[1] != NULL)
        delete m_objectLists[1];
    if (m_objectLists[2] != NULL)
        delete m_objectLists[2];
    if (m_objectLists[3] != NULL)
        delete m_objectLists[3];
    if (m_objectLists[4] != NULL)
        delete m_objectLists[4];
    if (m_objectLists[5] != NULL)
        delete m_objectLists[5];
    if (m_objectLists[6] != NULL)
        delete m_objectLists[6];
    for (unsigned int i = 0; i < m_masterPlayers.size(); i++) {
        if (m_masterPlayers[i] != NULL) {
            delete m_masterPlayers[i];
            m_masterPlayers[i] = NULL;
        }
    }
    if (m_effects != NULL) {
        delete m_effects;
        m_effects = NULL;
    }
    if (m_map != NULL && m_map->m_tiles != NULL) {
        delete m_map;
        m_map = NULL;
    }
    m_sprites.clear();
    m_sounds.clear();
    if (m_objects != NULL) {
        delete[] m_objects;
        m_objects = NULL;
        DAT_00de1160 = NULL;
    }
    if (m_negativeObjects != NULL) {
        delete[] m_negativeObjects;
        m_negativeObjects = NULL;
    }
    if (g_aiStatusLog != NULL) {
        fclose(g_aiStatusLog);
        g_aiStatusLog = NULL;
    }
    clearList();
    if (m_taskLists != NULL) {
        for (int i = 0; i < m_taskListCount; i++) {
            if (m_taskLists[i] != NULL)
                delete m_taskLists[i];
        }
        // free (0x8ea484): the table is calloc'd (not delete[]).
        free(m_taskLists);
        m_taskLists = NULL;
        m_taskListCount = 0;
    }
    gResourceManager.ClosePackage(m_dlcOptions.pointer->m_dataSet.pointer->m_dataFolder);
    m_dlcOptions = NULL;
    destroyActiveSpriteNodeManager();
}

// 0x72aba0
int BaseWorld::addObject(RGE_Static_Object *object)
{
    int id = object->m_id;
    if (id < 0) {
        id = -id;
        if (id > m_negativeObjectCount - 1) {
            int size = m_negativeObjectCount * 2;
            if (size < id)
                size = (int)((float)id / 10.0f + (float)id);
            void **objects = new void *[size];
            if (objects == NULL)
                return 0;
            for (int i = 0; i < size; i++) {
                if (i >= m_negativeObjectCount) {
                    for (; i < size; i++)
                        objects[i] = NULL;
                    break;
                }
                objects[i] = m_negativeObjects[i];
            }
            delete[] m_negativeObjects;
            m_negativeObjects = objects;
            m_negativeObjectCount = size;
        }
        m_negativeObjects[id] = object;
        m_enteredNegativeObjectCount++;
    } else {
        if (id > m_objectCount - 1) {
            int size = m_objectCount * 2;
            if (size < id)
                size = (int)((float)id / 10.0f + (float)id);
            void **objects = new void *[size];
            if (objects == NULL)
                return 0;
            int i;
            for (i = 0; i < m_objectCount; i++)
                objects[i] = m_objects[i];
            for (; i < size; i++)
                objects[i] = NULL;
            delete[] m_objects;
            m_objects = objects;
            DAT_00de1160 = objects;
            m_objectCount = size;
            id = object->m_id;
        }
        RGE_Static_Object *previous = static_cast<RGE_Static_Object *>(m_objects[id]);
        m_objects[id] = object;
        m_enteredObjectCount++;
        if (previous != NULL && m_usePresetObjectId) {
            m_usePresetObjectId = false;
            previous->assignNewId();
            return 1;
        }
    }
    return 1;
}

// 0x72b070
// 0.887: the calls, the tests and the stores follow the executable's in
// order; the executable reads the position back from the table before
// testing it, and keeps the count of the players in the frame.
// 0.898 with the choice flag and the players' count in one-element arrays
// (lever ag, arr3).
void BaseWorld::placeTeams(int *teams, unsigned int teamCount)
{
    unsigned int count = m_players.size();
    WorldTeamPlace places[9];
    places[0].m_plays = false;
    bool chosen[1] = {false};
    int players[1] = {0};
    for (unsigned int i = 0; i < count; i++) {
        WorldPlayer *player = m_players[i].get();
        if (player->isPlaying()) {
            players[0]++;
            places[i].m_placed = false;
            places[i].m_plays = true;
            places[i].m_team = teams[i] - 1;
            places[i].m_start.x = (float)player->m_startX;
            places[i].m_start.y = (float)player->m_startY;
            places[i].m_position = player->m_basePriority;
            places[i].m_start.z = 0;
            places[i].m_distance = 0;
            if (places[i].m_position != 0) {
                chosen[0] = true;
                if (places[i].m_position > 9)
                    places[i].m_position = 9;
            }
        } else {
            places[i].m_position = 0;
            places[i].m_placed = true;
            places[i].m_plays = false;
            places[i].m_team = -1;
        }
    }
    if (chosen[0]) {
        for (unsigned int i = 1; i < count; i++) {
            if (places[i].m_position == 0)
                places[i].m_position = 10;
        }
        placeTeamsByPosition(places, teamCount, players[0]);
    } else {
        placeTeamsFromCorners(places, teamCount, players[0]);
    }
    for (unsigned int i = 1; i < count; i++) {
        if (places[i].m_plays) {
            m_players[i]->m_startX = (int)places[i].m_start.x;
            m_players[i]->m_startY = (int)places[i].m_start.y;
            m_players[i]->m_basePriority = (unsigned char)places[i].m_position;
        }
    }
}

// 0x72b330
// 0.982: the loops, the tests, the random draw, the swaps and the stores
// follow the executable's in order. The pick is clamped with std::min
// (its reference to the temporary `count - 1` is the executable's stack
// cookie; 0.771 with an if).
// For each team but the last: its first player (or, when the team has none,
// the first unplaced player of a team past the last, whose place is then all
// that is settled) takes the start of one of the players with the lowest
// chosen position, picked at random among them. The team's other players
// then take, in turn, the nearest start of the next positions chosen, else
// the nearest of the players without one, else the farthest of the highest
// position.
void BaseWorld::placeTeamsByPosition(WorldTeamPlace *places, int teamCount, int players)
{
    int count = m_players.size();
    for (int team = 0; team < teamCount - 1; team++) {
        int first;
        for (first = 1; first < count; first++) {
            if (places[first].m_team == team)
                break;
        }
        bool other = false;
        if (first == count) {
            for (first = 1; first < count; first++) {
                if (!places[first].m_placed && places[first].m_team >= teamCount)
                    break;
            }
            if (first == count)
                continue;
            other = true;
        }
        int lowest = 10;
        for (int i = 1; i < count; i++) {
            if (!places[i].m_placed && places[i].m_position != 0 && places[i].m_position < lowest)
                lowest = places[i].m_position;
        }
        int candidates[9];
        int candidateCount = 0;
        for (int i = 1; i < count; i++) {
            if (!places[i].m_placed && places[i].m_position == lowest)
                candidates[candidateCount++] = i;
        }
        int pick = 0;
        if (candidateCount > 1)
            pick = debug_rand(__FILE__, __LINE__) * candidateCount / 0x7fff; // :2233
        int chosen = (std::min)(count - 1, candidates[pick]);
        if (chosen != first) {
            std::swap(places[chosen].m_start, places[first].m_start);
            std::swap(places[chosen].m_position, places[first].m_position);
        }
        places[first].m_placed = true;
        places[first].m_distance = 0.0f;
        if (other)
            continue;
        for (int i = 1; i < count; i++) {
            if (!places[i].m_placed)
                places[i].m_distance = places[i].m_start.distanceSquared(places[first].m_start);
        }
        for (int i = 1; i < count; i++) {
            if (places[i].m_team != team || places[i].m_placed)
                continue;
            bool found = false;
            int best = 0;
            while (lowest < 10) {
                if (found)
                    break;
                best = 0;
                lowest++;
                float nearest = 1000000.0f;
                for (int j = 1; j < count; j++) {
                    if (!places[j].m_placed && places[j].m_position == lowest && places[j].m_distance < nearest) {
                        best = j;
                        nearest = places[j].m_distance;
                    }
                }
                if (best != 0)
                    found = true;
            }
            if (!found) {
                float nearest = 1000000.0f;
                best = 0;
                for (int j = 1; j < count; j++) {
                    if (!places[j].m_placed && places[j].m_position == 0 && places[j].m_distance < nearest) {
                        best = j;
                        nearest = places[j].m_distance;
                    }
                }
                if (best == 0) {
                    int highest = 0;
                    for (int j = 1; j < count; j++) {
                        if (!places[j].m_placed) {
                            int position = places[j].m_position;
                            if (position > highest || (places[j].m_distance < nearest && position >= highest)) {
                                nearest = places[j].m_distance;
                                best = j;
                                highest = position;
                            }
                        }
                    }
                }
            }
            if (best != 0 && best != i) {
                std::swap(places[best].m_start, places[i].m_start);
                std::swap(places[best].m_distance, places[i].m_distance);
                std::swap(places[best].m_position, places[i].m_position);
            }
            places[i].m_placed = true;
        }
    }
}

// 0x72b700
// For each team but the last: while corners of the map are left (and more
// than one player is to be placed) a free corner is picked at random and the
// unplaced player nearest it is the place the team starts from, else an
// unplaced player picked at random is. The team's first player (or, when the
// team has none, the first unplaced player of a team past the last, whose
// place is then all that is settled) takes that start, and the team's other
// players in turn the nearest unplaced start to it.
void BaseWorld::placeTeamsFromCorners(WorldTeamPlace *places, int teamCount, int players)
{
    Vector3 corners[4] = {Vector3(0.0f, 0.0f, 0.0f), Vector3((float)m_map->m_width, 0.0f, 0.0f),
                          Vector3(0.0f, (float)m_map->m_height, 0.0f),
                          Vector3((float)m_map->m_width, (float)m_map->m_height, 0.0f)};
    int count = m_players.size();
    int cornersLeft = 4;
    bool cornerFree[4] = {true, true, true, true};
    for (int team = 0; team < teamCount - 1; team++) {
        int chosen;
        if (cornersLeft != 0 && players > 1) {
            int pick = 0;
            if (cornersLeft > 1)
                pick = debug_rand(__FILE__, __LINE__) * cornersLeft / 0x7fff; // :2010
            cornersLeft--;
            int nth = pick < cornersLeft ? pick : cornersLeft;
            unsigned int corner = 0;
            int seen = 0;
            bool done = false;
            do {
                if (cornerFree[corner]) {
                    seen++;
                    if (seen > nth)
                        done = true;
                    else
                        corner++;
                } else {
                    corner++;
                }
            } while (!done);
            cornerFree[corner] = false;
            for (int i = 1; i < count; i++) {
                if (!places[i].m_placed)
                    places[i].m_distance = places[i].m_start.distanceSquared(corners[corner]);
            }
            float nearest = 1000000.0f;
            chosen = 1;
            for (int i = 1; i < count; i++) {
                if (!places[i].m_placed && places[i].m_distance < nearest) {
                    nearest = places[i].m_distance;
                    chosen = i;
                }
            }
        } else {
            int pick = 0;
            if (players > 1)
                pick = debug_rand(__FILE__, __LINE__) * players / 0x7fff; // :2058
            if (pick >= players - 1)
                pick = players - 1;
            chosen = pick;
            int seen = 0;
            for (int i = 1; i < count; i++) {
                if (!places[i].m_placed) {
                    if (seen == pick) {
                        chosen = i;
                        break;
                    }
                    seen++;
                }
            }
        }
        int first;
        for (first = 1; first < count; first++) {
            if (places[first].m_team == team)
                break;
        }
        bool other = false;
        if (first == count) {
            for (first = 1; first < count; first++) {
                if (!places[first].m_placed && places[first].m_team >= teamCount)
                    break;
            }
            if (first == count)
                continue;
            other = true;
        }
        if (chosen != first)
            std::swap(places[chosen].m_start, places[first].m_start);
        players--;
        places[first].m_placed = true;
        places[first].m_distance = 0.0f;
        if (other)
            continue;
        for (int i = 1; i < count; i++) {
            if (!places[i].m_placed)
                places[i].m_distance = places[i].m_start.distanceSquared(places[first].m_start);
        }
        for (int i = 1; i < count; i++) {
            if (places[i].m_team != team || places[i].m_placed)
                continue;
            float nearest = 1000000.0f;
            int best = 0;
            for (int j = 1; j < count; j++) {
                if (!places[j].m_placed && places[j].m_distance < nearest) {
                    nearest = places[j].m_distance;
                    best = j;
                }
            }
            if (best != 0 && best != i) {
                std::swap(places[best].m_start, places[i].m_start);
                std::swap(places[best].m_distance, places[i].m_distance);
            }
            players--;
            places[i].m_placed = true;
        }
    }
}

// 0x72be70
// The conquest test is BaseScenario's (0x5448c0, the byte at +0x738),
// which the executable calls (callscan); TribeScenario's of the same
// name (0x565410, +0x18dc) would hide it here (behaviour).
int BaseWorld::checkGameOver()
{
    unsigned int first = 0;
    int team = 0;
    int playing = 0;
    int won = 0;
    int lost = 0;
    for (unsigned int i = 1; i < m_players.size(); i++) {
        switch (m_players[i]->checkVictory()) {
        case 0:
            playing++;
            if (first == 0 || team == 0) {
                team = 1;
                first = i;
            }
            else if (!m_players[i]->m_alliedVictory ||
                     m_players[first]->getRelation(WorldPlayerIndexIncludingGaia(i)) != 0 ||
                     m_players[i]->getRelation(WorldPlayerIndexIncludingGaia(first)) != 0 ||
                     !static_cast<World *>(g_game->world.get())
                          ->areAllies(WorldPlayerIndexIncludingGaia(i), WorldPlayerIndexIncludingGaia(first)))
                team = -1;
            break;
        case 1:
            won++;
            break;
        case 2:
            lost++;
            break;
        }
    }
    if (won > 0) {
        m_gameState = 1;
        for (unsigned int i = 1; i < m_players.size(); i++)
            m_players[i]->lose();
        return m_gameState;
    }
    if (static_cast<BaseScenario *>(m_scenario.pointer)->getVictoryConquest()
        && ((lost > 0 && team > 0) || playing == 0)) {
        m_gameState = 1;
        for (unsigned int i = 1; i < m_players.size(); i++)
            m_players[i]->win();
        m_victoryKind = 1;
    }
    return m_gameState;
}

// 0x72c050
// The tables are checked against the data file (15, ids 0 to 14).
// "& numColorTables" (a short), then the tables in turn.
Result BaseWorld::readColorTables(Stream *stream)
{
    m_colorTables.clear();
    short numColorTables = 0;
    RESULT_CHECK(SRead("", 0, "& numColorTables", stream, &numColorTables));
    for (short i = 0; i < numColorTables; i++) {
        Result result;
        ref_ptr<RGE_Color_Table> table = new RGE_Color_Table(&result, stream);
        RESULT_CHECK(result);
        m_colorTables.push_back(ref_ptr<RGE_Color_Table>(table));
    }
    return Result("", 0);
}

// 0x72c4f0
int BaseWorld::findCommonGroup(int *units, int count)
{
    if (units != NULL && count > 0) {
        int number = -1;
        for (int i = 0; i < count; i++) {
            RGE_Static_Object *unit = getObject(units[i]);
            if (unit != NULL) {
                int group = unit->m_unitGroupId;
                if (group == -1)
                    return -1;
                if (i == 0)
                    number = group;
                else if (number != group)
                    return -1;
            }
        }
        return number;
    }
    return -1;
}

// 0x72c560
UnitPath *BaseWorld::newPath()
{
    UnitPath *path = new UnitPath(m_pathCounter);
    path->m_next = &m_list;
    path->m_previous = m_list.m_previous;
    m_list.m_previous->m_next = path;
    m_listCount++;
    m_pathCounter++;
    m_list.m_previous = path;
    path->m_creationTime = m_worldTime;
    return path;
}

// 0x72c600
BUnitGroup *BaseWorld::newUnitGroup(int numbered)
{
    BUnitGroup *group = new BUnitGroup();
    if (group == NULL)
        return NULL;
    group->m_next = m_unitGroups;
    group->m_previous = m_unitGroups->m_previous;
    m_unitGroups->m_previous->m_next = group;
    m_unitGroups->m_previous = group;
    if (numbered == 1) {
        group->setNumber(m_unitGroupCounter);
        m_unitGroupCount++;
        m_unitGroupCounter++;
    }
    return group;
}

// 0x72c6e0
// 0.974 with +0x100's ten words cleared by memset,
// which the executable expands. Older note: 0.904: the players' clear() calls the library's _Destroy_range with the
// allocator in the executable, a member _Destroy here; and the set's clear
// keeps its head in a register.
void BaseWorld::resetGame()
{
    m_invalidUnits.clear();
    m_unknownUnitIds.clear();
    g_worldTurnCount = 0;
    m_gameState = 2;
    m_victoryKind = false;
    if (m_regionMaps != NULL)
        m_regionMaps->clear();
    m_aiExpertCrc = 0;
    m_objectLists[0]->deleteAll();
    m_objectLists[1]->deleteAll();
    m_objectLists[2]->deleteAll();
    m_objectLists[3]->deleteAll();
    m_objectLists[4]->deleteAll();
    m_objectLists[5]->deleteAll();
    m_objectLists[6]->deleteAll();
    m_nextNegativeObjectId = -2;
    m_nextObjectId = 0;
    m_allianceLocked = 0;
    for (int i = 0; i < m_objectCount; i++)
        m_objects[i] = NULL;
    for (int i = 0; i < m_negativeObjectCount; i++)
        m_negativeObjects[i] = NULL;
    stopSounds();
    for (const std::shared_ptr<WorldPlayer> &player : m_players) {
        if (player)
            player->flagObjectsForDeletion();
    }
    applyScenarioPlayerIndexes();
    m_players.clear();
    if (m_playerKinds != NULL)
        delete m_playerKinds;
    m_playerKinds = NULL;
    m_players.clear();
    m_dummyPlayer.reset();
    m_nextObjectId = 0;
    memset(unk_0x100, 0, sizeof(unk_0x100));
    setWorldTime(0, __FILE__, __LINE__); // :564
    if (m_particleSystem != NULL)
        m_particleSystem->reset();
    if (m_map != NULL)
        m_map->destroyObjectListPools();
    if (m_commands != NULL) {
        m_commands->clearCommandedUnits();
        m_commands->clearAIOrders();
    }
    g_lastRecordedChatLine = 0;
    g_chapterPending = 0;
}

// 0x72bb00
// 0.907, layout only: the names' LocalizedString::GetText expanded (the
// helper above), the empty Result made last, the package names passed as
// text; the calls, messages and tests match in order. What differs: the
// executable keeps `this` and the loop's end in registers where this build
// spills them (frame slots one word apart). 0.925 with the set's end
// read once before the loop (lever eg; the loop only reads the set).
Result BaseWorld::checkUnits()
{
    if (m_invalidUnits.size() > 0 || m_unknownUnitIds.size() > 0) {
        String message("Attempt to access invalid units.\n\n");
        message += String("This world allows the following packages: %s\n\n", m_dlcOptions.pointer->getPackageNames().cString());
        for (std::set<ref_ptr<DlcPackageUnit>, DlcPackageUnitOrder>::iterator i = m_invalidUnits.begin(),
                                                                               iEnd = m_invalidUnits.end();
             i != iEnd; ++i) {
            DlcPackageUnit *unit = i->pointer;
            message += String("%d : %s (%s)\n", unit->m_unit->m_id, localizedText(unit->m_unit->m_name),
                              localizedText(unit->m_package->m_name));
        }
        for (int id : m_unknownUnitIds)
            message += String("%d - Unit Id unknown to DLC system\n", id);
        return Result("", 0, message.cString());
    }
    return Result();
}

// 0x72c9c0
int BaseWorld::deletePathByNumber(int number)
{
    if (number > 0) {
        for (UnitPath *path = m_list.m_next; path != &m_list; path = path->m_next) {
            if (path->m_number == number) {
                m_listCount--;
                path->m_next->m_previous = path->m_previous;
                path->m_previous->m_next = path->m_next;
                delete path;
                return 1;
            }
        }
    }
    return 0;
}

// 0x72ca20
int BaseWorld::deletePath(UnitPath *path)
{
    if (path == NULL)
        return 0;
    m_listCount--;
    path->m_next->m_previous = path->m_previous;
    path->m_previous->m_next = path->m_next;
    delete path;
    return 1;
}

// 0x72ca60
int BaseWorld::deleteUnitGroup(int number)
{
    for (BUnitGroup *group = m_unitGroups->m_next; group != m_unitGroups; group = group->m_next) {
        if (group->m_number == number) {
            m_unitGroupCount--;
            group->m_next->m_previous = group->m_previous;
            group->m_previous->m_next = group->m_next;
            delete group;
            return 1;
        }
    }
    return 0;
}

// 0x72cad0
Result BaseWorld::initEffects(Stream *stream)
{
    Result result;
    m_effects = new RGE_Effects(&result, stream);
    return result;
}

// 0x72cbb0
RGE_Static_Object *BaseWorld::getObjectAt(int player, int x, int y)
{
    if (x >= 0 && y >= 0 && x < m_map->m_width && y < m_map->m_height) {
        RGE_Tile *tile = &m_map->m_tileRows[y][x];
        for (int i = 0; i < tile->m_objectCount; i++) {
            RGE_Static_Object *object = tile->m_objectArray[i];
            if (object == NULL)
                return NULL;
            if (player == -1 || object->m_owner->m_index == player)
                return object;
        }
    }
    return NULL;
}

// 0x72cc30
GameOptions *BaseWorld::getGameOptions()
{
    return g_commHandler->getGameOptions().pointer;
}

// 0x72cc40
std::vector<WorldPlayer *> BaseWorld::getComputerPlayers()
{
    std::vector<WorldPlayer *> computers;
    for (std::shared_ptr<WorldPlayer> player : m_players) {
        if (player->isComputer())
            computers.push_back(player.get());
    }
    return computers;
}

// 0x540e60 (the linker's one body with BaseGame's getter of its +0x1dc)
unsigned int BaseWorld::getAITimeLeft()
{
    return m_aiTimeLeft;
}

// 0x72cd70
unsigned int BaseWorld::getTime()
{
    return TimeSystem::GetMilliseconds();
}

// 0x72cd80
WorldPlayerIndexIncludingGaia BaseWorld::getAITurnPlayer()
{
    return WorldPlayerIndexIncludingGaia(m_aiTurnPlayer);
}

// 0x72cda0
ref_ptr<DlcCampaignScenario> BaseWorld::getScenarioRules()
{
    GameOptions *options = getGameOptions();
    if (options == NULL)
        return ref_ptr<DlcCampaignScenario>();
    ref_ptr<RefCounted> server = options->mrefScenarioServer;
    if (server.pointer == NULL)
        return ref_ptr<DlcCampaignScenario>();
    return static_cast<ScenarioServer *>(server.pointer)->getDlcCampaignScenario();
}

// 0x72ce80
X87Float BaseWorld::getTimeScale()
{
    return X87(g_fpsControl->normalSpeedRatio()) * m_gameSpeed;
}

// 0x72cea0
float BaseWorld::getSpeed()
{
    return m_gameSpeed;
}

// 0x72ceb0
// Exact with the bound written `m_objectCount - 1 >= id`
// (the executable's count less one kept for the loop's test; 0.929).
int BaseWorld::getNextObjectId()
{
    if (!m_usePresetObjectId) {
        while (m_objectCount - 1 >= m_nextObjectId && m_objects[m_nextObjectId] != NULL)
            m_nextObjectId++;
        return m_nextObjectId++;
    }
    return m_presetObjectId;
}

// 0x72cf10
BUnitGroup *BaseWorld::getUnitGroup(int number)
{
    if (number != -1) {
        for (BUnitGroup *group = m_unitGroups->m_next; group != m_unitGroups; group = group->m_next) {
            if (group->m_number == number)
                return group;
        }
    }
    return NULL;
}

// 0x72cf40
WorldPlayerIndexIncludingGaia BaseWorld::findPlayerIndexByScenarioIndex(WorldPlayerIndexIncludingGaia index, bool find)
{
    if (find) {
        WorldPlayer *player = getPlayerByScenarioIndex(index);
        if (player != NULL)
            return WorldPlayerIndexIncludingGaia(player->m_index);
    }
    return g_nullWorldPlayerIndex;
}

// 0x72cf80
// 0.911 (the index computed before `found` is
// declared): the calls, the test and the choice (a cmov) follow the
// executable's; the difference is registers and frame slots.
WorldPlayer *BaseWorld::getPlayerByScenarioIndex(WorldPlayerIndexIncludingGaia index)
{
    if (index.m_value == 0)
        return m_players[0].get();
    unsigned int scenarioIndex = index.m_value - 1;
    WorldPlayer *found = NULL;
    for (std::shared_ptr<WorldPlayer> player : m_players) {
        if (scenarioIndex == player->getScenarioPlayerIndex().m_value)
            found = player.get();
    }
    return found;
}

// 0x72d090
float BaseWorld::getWorldTimeDeltaSeconds()
{
    if (s_fixedTimeStepOn == 0)
        return m_worldTimeDeltaSeconds;
    return s_fixedTimeStep;
}

// 0x72d0b0
int BaseWorld::getPlayerTimeDelta(int player)
{
    return unk_0x100[player + 1];
}

// 0x72d0d0
unsigned char BaseWorld::getFogOfWar()
{
    if (m_map == NULL)
        return false;
    return m_map->m_fogFlag;
}

// 0x72d0f0
unsigned char BaseWorld::getMapVisible()
{
    if (m_map == NULL)
        return true;
    return m_map->m_mapVisibleFlag;
}

// 0x72d110
// Exact with one result for both ways (0.903 otherwise).
int BaseWorld::getNextNegativeObjectId()
{
    int result;
    int next = m_nextNegativeObjectId;
    if (m_usePresetObjectId) {
        result = m_presetObjectId;
        if (result < next)
            m_nextNegativeObjectId = result - 1;
    } else {
        result = next;
        m_nextNegativeObjectId = next - 1;
    }
    return result;
}

// 0x72d150
// 0.898: the same addition, test and call with its arguments; the executable
// pushes the place's file and line from the arguments where this build loads
// one into a register first (layout only).
void BaseWorld::advanceWorldTime(unsigned int amount, const char *file, int line)
{
    m_worldTime += amount;
    if (g_syncLogger->FUN_0076bc60(0x14))
        g_syncLogger->FUN_00728ea0(file, line, 0x14, "incrementWorldTime by %d to %d", amount, m_worldTime);
}

// 0x72d1a0
Result BaseWorld::init(const ref_ptr<const DlcOptions> &dlcOptions, CommHandler *comm, bool unk)
{
    m_dlcOptions = dlcOptions;
    gResourceManager.OpenPackage(dlcOptions.pointer->m_dataSet.pointer->m_dataFolder, 0);
    m_nextObjectId = 0;
    String dataFile(dlcOptions.pointer->m_dataSet.pointer->m_dataFile);
    String path(g_modManager->getFilePath(StoragePoint::DAT, dataFile, 0));
    ref_ptr<RgeFile> file;
    RESULT_CHECK(RgeFile::openRead(&file, FilePath(StoragePoint::NONE, path)));
    RgeStream stream(file, 0);
    Stream *pS = &stream;
    char version[8];
    RESULT_CHECK(pS->Read(version, sizeof(version)));
    if (strcmp(version, "VER 5.7") != 0)
        return Result("", 0, "Database file version missmatch");
    RESULT_CHECK(loadDatFile(&stream, comm, unk));
    return Result("", 0);
}

// A text formatted into a buffer of 0x1000 characters whatever its size,
// the arguments taken by value (each made where the text is formatted;
// inline).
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

// A run of bytes cleared one by one: the compiler makes the loop the
// executable's inline rep stosd, then rep stosb of the size's last two bits.
static inline void clearBytes(void *block, unsigned int size)
{
    unsigned char *byte = static_cast<unsigned char *>(block);
    for (unsigned int i = 0; i < size; i++)
        byte[i] = 0;
}

// 0x72ada0
// TODO(decomp): a bonus goes only to master players 0x1b and 0x1f: kept.
// 0.922 (the civilizations cleared byte by byte, the
// executable's rep stos): the calls, tests and stores follow the
// executable's in order; the executable keeps the bonuses' test in a frame
// byte where this build keeps it in a register (an if of the condition
// itself, tried, is the same), and the frame's slots differ: layout only.
// 0.931 with the bonus in a one-element array (lever ag, arr3).
void BaseWorld::applyScenarioPlayers(WorldPlayerIndexIncludingGaia count)
{
    bool bonuses = !g_game->getGameOptions().pointer->mFullTechTreeEnabled && m_scenario.pointer->getRule(2) == 0;
    if (bonuses) {
        unsigned int masters = m_masterPlayers.size();
        char *civilizations = (char *)malloc(masters);
        for (unsigned int i = 1; i < m_players.size(); i++) {
            if (civilizations != NULL && !g_game->getGameOptions().pointer->mTeamBonusesDisabled) {
                clearBytes(civilizations, m_masterPlayers.size());
                civilizations[m_players[i]->m_civilization.pointer->m_id] = 1;
                for (unsigned int other = 1; other < m_players.size(); other++) {
                    if (i != other && m_players[i]->isAlly(WorldPlayerIndexIncludingGaia(other)))
                        civilizations[m_players[other]->m_civilization.pointer->m_id] = 1;
                }
                for (int master = 1; master < (int)m_masterPlayers.size(); master++) {
                    if (civilizations[master] != 0) {
                        short bonus[1] = {m_masterPlayers[master]->m_teamBonusEffectId};
                        if ((master == 0x1b || master == 0x1f) && bonus[0] != -1)
                            m_effects->applyEffect(bonus[0], m_players[i].get());
                    }
                }
            }
        }
        if (civilizations != NULL)
            free(civilizations);
    }
    for (unsigned int i = 1; i < count.raw(); i++)
        m_scenario.pointer->applyToPlayer(getPlayerByScenarioIndex(WorldPlayerIndexIncludingGaia(i)));
}

// Shared body: 0x49b080, the linker's one body that returns true (scored
// with the saved games' extensions); slot 31.
bool BaseWorld::setupGaiaForScenario()
{
    return true;
}

// 0x72d610
void BaseWorld::newScenario()
{
    m_scenario = new TribeScenario(m_dlcOptions);
}

// 0x72d6c0
Result BaseWorld::readMasterPlayers(Stream *stream)
{
    int count = 0;
    RESULT_CHECK(stream->Read(&count, 2));
    if (count > 0) {
        m_masterPlayers.resize(count, NULL);
        for (int i = 0; i < count; i++) {
            int type;
            RESULT_CHECK(ReadWithTypeConversion<unsigned char>("", 0, "&type", stream, &type));
            RESULT_CHECK(initPlayerType(stream, (short)i, type));
        }
    }
    return Result();
}

// 0x72da00
// The engine's master player is type 0; the game's world makes the others.
// The player's own reading first, then its master objects (slot 1).
Result BaseWorld::initPlayerType(Stream *stream, short index, int type)
{
    if (type == 0) {
        Result result;
        m_masterPlayers[index] = new RGE_Master_Player(&result, stream);
        RESULT_CHECK(result);
        RESULT_CHECK(m_masterPlayers[index]->loadObjects(stream, &m_sprites, &m_sounds));
    }
    return Result();
}

// 0x72dc20
// 0.916: as slot 22 (the frame and the returned result's flags); the
// sounds are checked against the data file (548, ids 0 to 547). 0.919
// with the cost in a one-element array (lever ag, arr3); 0.921 with
// the count passed as the short it is (the executable's argument kind 1,
// Short, lever dt; the same text for %d).
// "&numSounds" (a short), then the sounds in turn; each goes into the list
// before its reading's result is checked. The count and the time it took
// go to the debugger's output.
Result BaseWorld::initSounds(Stream *stream, bool preload)
{
    short numSounds = 0;
    RESULT_CHECK(SRead("", 0, "&numSounds", stream, &numSounds));
    double start = g_fpsControl->now();
    OutputDebugStringA(String("  init_sounds() begins. There are %d sounds to preload.\n", numSounds).cString());
    m_sounds.reserve(numSounds);
    for (int i = 0; i < numSounds; i++) {
        Result result;
        ref_ptr<RefCounted> sound = new RGE_Sound(&result, stream, preload);
        m_sounds.push_back(sound);
        RESULT_CHECK(result);
    }
    double cost[1] = {g_fpsControl->now() - start};
    OutputDebugStringA(String("  init_sounds() complete. Cost: %.3f seconds (%s)\n", cost[0],
                              preload ? "preloading" : "NOT preloading")
                           .cString());
    return Result("", 0);
}

// 0x72e190
// 0.769, order 0.724, 715 instructions
// both sides. Causes found from the first divergences: (1) the table of
// old pointers is a std::vector<unsigned int> (the Definitive Edition's
// `std::vector<ptr32_t> oldPointerList`): a type of its own whose
// destructor has no other site in the file, so it is expanded at each way
// out as the executable does, where vector<int>'s (two sites in
// ~BaseWorld) was called; (2) the edits' loop as a `while` on the file's
// end and its Read, the Scanf a statement of its own after it: the Read's
// temporary is destroyed before the Scanf (EH state 0x20) and its flag is
// set as the executable sets it; (3) the opened file's Result a temporary
// tested and dropped (`static_cast<bool>`), marked inspected through the
// returned address, not a named local. Left: the frame (the executable
// shares its top 0x10 bytes between the first message's argument, the
// command and the last message's argument list, which this build places
// lower: declaration order and scope, two tries, no change) and the
// sprite's pointer re-read in each switch case where this build keeps the
// tested load (the test as a `continue`: no change).
// The file's end test is `position < size`.
// The edit's command is a switch (the executable's subtraction
// ladder, lever an). The count is passed as the short it
// is (the executable's argument kind, Short, lever dt); the file
// as an array cleared twice (lever dr: the executable stores its null
// twice) 0.705-0.707, not kept.
// The table of present sprites is made empty and then resized, as
// the executable calls vector<int>'s resize (0x727f40, the count and the
// value-initialising tag) on a vector it zeroes first: order 0.572 (0.542
// otherwise), same 0.699 (0.713), kept as the executable's form. What is left: the
// executable expands the vector's release (allocator's 0x1000 test) at each
// of its three ways out where this build calls ~vector, and its frame is
// 0x18 bytes larger (rule 2).
// 0.70: the reads, the calls and their order follow the executable's; it
// frees the table of present sprites inline at each of its three ways out,
// and keeps its locals in another frame; this build destroys the table and
// the results' temporaries otherwise (see RGE_Sprite's constructor).
// The sprites: their number, a table saying which numbers have one (a word
// each, read whole), each sprite read, then each one's deltas found among
// the others. Then the data set's file of edits ("tr_spred_x2.txt"): a line
// a sprite, its name, number, another's number, a command and an offset:
// `A` adds the other as a delta at the offset, `C` changes the deltas of the
// other to the offset, `D` drops the deltas of the other. A line for a sprite
// that does not exist is passed over. The time it took goes to the
// debugger's output.
Result BaseWorld::initSprites(Stream *stream, bool preload)
{
    short numSprites = 0;
    RESULT_CHECK(SRead("", 0, "&numSprites", stream, &numSprites));
    double start = g_fpsControl->now();
    OutputDebugStringA(String("  init_sprites() begins. There are %d sprites to preload.\n", numSprites).cString());
    m_sprites.resize(numSprites, ref_ptr<RGE_Sprite>());
    std::vector<unsigned int> oldPointerList;
    oldPointerList.resize(numSprites);
    RESULT_CHECK(stream->Read(&oldPointerList[0], numSprites << 2));
    for (int i = 0; i < numSprites; i++) {
        if (oldPointerList[i] != 0) {
            Result result;
            m_sprites[i] = new RGE_Sprite(&result, stream, &m_sounds, &m_colorTables, preload);
            RESULT_CHECK(result);
        }
    }
    for (int i = 0; i < numSprites; i++) {
        if (m_sprites[i].pointer != NULL)
            RESULT_CHECK(m_sprites[i].pointer->resolveDeltas(&m_sprites));
    }
    ref_ptr<TFile> file;
    {
        static_cast<bool>(g_fileSystem->CreateFile(&file, m_dlcOptions.pointer->m_dataSet.pointer->m_spriteEditsFile,
                                                   StoragePoint::DAT, 0x1004));
    }
    if (file.pointer != NULL) {
        String line;
        while (file.pointer->m_position < file.pointer->m_size && file.pointer->Read(&line)) {
            char name[100];
            int id;
            int other;
            char command[4];
            int x;
            int y;
            int read = line.Scanf("%s %d %d %s %d %d\n", name, &id, &other, command, &x, &y);
            if (read == 0 || read == -1)
                break;
            if (id >= 0 && id < (int)m_sprites.size() && m_sprites[id].pointer != NULL) {
                switch (command[0]) {
                case 'A': {
                    RGE_Sprite *sprite = m_sprites[other].pointer;
                    if (sprite != NULL)
                        m_sprites[id].pointer->addDelta(sprite, x, y);
                    break;
                }
                case 'C':
                    m_sprites[id].pointer->moveDelta(other, x, y);
                    break;
                case 'D':
                    m_sprites[id].pointer->removeDelta(other);
                    break;
                }
            }
        }
    }
    double cost = g_fpsControl->now() - start;
    OutputDebugStringA(String("  init_sprites() complete. Cost: %.3f seconds (%s)\n", cost,
                              preload ? "preloading" : "NOT preloading")
                           .cString());
    return Result();
}

// 0x72ed20
int BaseWorld::initPathingSystem()
{
    if (m_map == NULL)
        return 0;
    g_pathingSystem.initialize(m_map->m_width, m_map->m_height, m_map, this);
    return 1;
}

// 0x72ed50
void installBaseWorldOptions(CommandLine *commandLine)
{
    commandLine->addCategory(&s_commandLineOptions);
}

// 0x72edd0
// The name is ours, chosen to sort in front of isLocalPlayerSpectator.
bool BaseWorld::isInReplay()
{
    return g_commHandler->m_commandLog.m_replaying;
}

// 0x72ede0
// Its name sorts between init_sprites and loadDatFile, as the file's header
// says.
bool BaseWorld::isLocalPlayerSpectator()
{
    return g_commPlayers.getLocalPlayer()->isSpectator();
}

// 0x72ee00
// The name is ours, chosen to sort between isLocalPlayerSpectator and
// loadDatFile.
bool BaseWorld::isWatching()
{
    return g_commPlayers.getLocalPlayer()->isSpectator() || isInReplay();
}

// 0x72ee30
int BaseWorld::isPlayerTurn(int player)
{
    return unk_0x100[0] == player;
}

// 0x72ed70
bool BaseWorld::isClassKeptForGaia(short objectClass)
{
    bool kept = false;
    switch (objectClass) {
    case 5:
    case 9:
    case 10:
    case 0xb:
    case 0xe:
    case 0x1f:
    case 0x22:
    case 0x29:
        kept = true;
    }
    return kept;
}

// 0x72ee50
// The parts of the data file in turn, each its own slot: the terrains'
// restrictions, the colour tables, the sounds, the sprites, the map, slot
// 26, the lists of tasks (a count, then a byte for each saying whether it
// is there), slot 27; then slot 28 with the comm handler. The time it took
// goes to the debugger's output.
Result BaseWorld::loadDatFile(Stream *stream, CommHandler *comm, bool unk)
{
    double start = g_fpsControl->now();
    OutputDebugStringA(String("loadDatFile() begins...\n").cString());
    m_comm = comm;
    RESULT_CHECK(readTerrainRestrictions(stream));
    RESULT_CHECK(readColorTables(stream));
    RESULT_CHECK(initSounds(stream, 0));
    RESULT_CHECK(initSprites(stream, unk));
    RESULT_CHECK(createMap(stream));
    RESULT_CHECK(initEffects(stream));
    RESULT_CHECK(stream->Read(&m_taskListCount, 4));
    m_taskLists = (RGE_Task_List **)calloc(m_taskListCount, 4);
    for (int i = 0; i < m_taskListCount; i++) {
        char present;
        RESULT_CHECK(stream->Read(&present, 1));
        if (present) {
            m_taskLists[i] = new TRIBE_Task_List();
            RESULT_CHECK(m_taskLists[i]->load(stream, &m_sprites, &m_sounds));
        }
    }
    RESULT_CHECK(initMasterPlayers(stream));
    createCommands(comm);
    double cost = g_fpsControl->now() - start;
    OutputDebugStringA(String("loadDatFile() complete. Cost: %.3f seconds.\n", cost).cString());
    return Result("", 0);
}

// 0x72f360
// "Loading game" in the Definitive Edition; saveGame's counterpart. The
// world is cleared as a new game clears it (the place of the tactical AI's
// turn, the thirteen numbers, slot 9), the file opened for reading to the
// end of its header, and the world read through the decompressor (mode 0)
// at the version the header gives. The next autosave's name is chosen as
// the new game chooses it. With `replay`, the log of the game's start is
// told 3 and the command log replays the file; else (or after) it is told
// 2 unless its +0x2c is 1 or 3. The file is not closed here.
// The executable clears the thirteen marker words inline (three
// movups and a store) where this build calls memset; the loop new_game
// uses gives 0.856, a value-initialised 13-word struct assigned through a
// helper 0.884 (0.980 with memset): either changes how the compiler expands
// the date's format arguments further on. memset kept (rule 2).
Result BaseWorld::loadGame(const ref_ptr<SaveGameFileInfo> &file, bool replay)
{
    NewGameScope scope;
    g_worldTurnCount = 0;
    m_aiTurnPlayer = g_nullWorldPlayerIndex.m_value;
    memset(DAT_00af46ec, 0, sizeof(DAT_00af46ec));
    resetGame();
    ref_ptr<RgeFile> rgeFile;
    RESULT_CHECK(file.pointer->openForReading(&rgeFile));
    int saveFileType = file.pointer->getSaveGameExtension()->getSaveFileType();
    RgeStream rgeStream(rgeFile, 0);
    g_readVersion = file.pointer->m_header.m_saveVersion;
    RESULT_CHECK(load(&rgeStream, saveFileType == 1));

    // The next autosave's name: the first number not taken today.
    TOSServices::CalendarDate date = g_osServices->getDate();
    do {
        m_autosaveNumber++;
        m_autosaveName.Format("Auto-save %2d-%2d-%2d %d%s", date.month, date.day, date.year, m_autosaveNumber,
                              g_singlePlayerSaveGameFileType.pointer->getDefaultSaveExtension()->m_extension.cString());
    } while (g_fileSystem->FileExists(m_autosaveName.cString(), StoragePoint::SAVEGAMES));
    m_autosaveTimer = 0;
    if (replay) {
        g_syncLogger->FUN_0076a4c0(3);
        m_comm->m_commandLog.init();
        if (m_comm->m_commandLog.startReplay(file.pointer->m_path) != 1) {
            m_comm->m_commandLog.stopReplay();
            return Result("", 0, "Command log reported an error");
        }
    }
    if (g_syncLogger->unk_0x2c != 1 && g_syncLogger->unk_0x2c != 3)
        g_syncLogger->FUN_0076a4c0(2);
    return Result();
}

// The server's scenario as a counted copy: the getter (0x5985b0) the
// executable expands in loadScenario and
// loadOrCreateScenarioEditorScenario.
static __forceinline ref_ptr<TribeScenario> scenarioOfServer(ScenarioServer *server)
{
    return server->m_scenario;
}

// 0x72f7d0
// 0.889 (the server's scenario through the expanded
// getter, and the settings maker's scenario as a class by value, built in
// the slot debug_srand's call leaves): the calls, their arguments, the
// tests and the stores match the executable's in order; frame slots differ.
// 0.945 with the server a one-element array, kept in the frame's top
// word as the executable has it (levers ag, ba); the same in new_game
// lowers it (0.790). The executable stores the scenario's null
// twice (lever dr's sign); `scenario = NULL` after it, a temporary's copy
// or a null-constructed one: 0.943-0.945, no gain.
Result BaseWorld::loadOrCreateScenarioEditorScenario(const ref_ptr<GameOptions> &options, unsigned int seed,
                                                     unsigned char baseTerrain)
{
    ref_ptr<ScenarioServer> server[1] = {static_cast<ScenarioServer *>(options.pointer->mrefScenarioServer.pointer)};
    ref_ptr<TribeScenario> scenario;
    if (server[0].pointer != NULL) {
        scenario = scenarioOfServer(server[0].pointer);
    } else {
        newScenario();
        scenario = m_scenario;
    }
    g_worldTurnCount = 0;
    m_gameState = 3;
    resetGame();
    m_localPlayerIndex = g_nullWorldPlayerIndex.m_value;
    if (seed == 0)
        m_randomNumber = m_commands->m_comm->GetRandomSeed();
    else
        m_randomNumber = seed;
    debug_srand(__FILE__, __LINE__, m_randomNumber); // :2772
    std::vector<WorldPlayerSettings> settings = makeScenarioEditorPlayerSettings(g_commHandler, scenario.pointer);
    m_map->new_map(options.pointer->getMapSizeInTiles(), options.pointer->getMapSizeInTiles(),
                   WorldPlayerIndexIncludingGaia(settings.size()));
    m_map->fillTiles(baseTerrain, 0);
    m_players.clear();
    m_players.resize(settings.size(), std::shared_ptr<WorldPlayer>());
    m_playerKinds = new WorldPlayerKinds(&m_players);
    createPlayers(settings);
    m_localPlayerIndex = 1;
    setWorldTime(0, __FILE__, __LINE__); // :2798
    m_oldWorldTime = 0;
    m_worldTimeDelta = 0;
    m_oldTime = 0;
    setSpeed(getGameSpeed(1));
    m_worldTimeDeltaSeconds = 0;
    if (server[0].pointer != NULL)
        RESULT_CHECK(loadScenario(server[0], false));
    resetPlayerColors();
    seeAll();
    RESULT_CHECK(checkUnits());
    return Result();
}


// 0x72fcc0
// Exact: the scenario through the expanded
// getter's counted copy, and the file through the server's one-pointer
// argument class.
// The next object's id and the scenario are the server's; the file, after
// the scenario object, read through a stream.
Result BaseWorld::loadScenario(const ref_ptr<ScenarioServer> &server, bool forRandomMap)
{
    g_worldTurnCount = 0;
    m_nextObjectId = server.pointer->m_objectId;
    m_scenario = scenarioOfServer(server.pointer);
    int version = server.pointer->m_version;
    ref_ptr<RgeFile> file;
    RESULT_CHECK(server.pointer->getFilePositionedAfterScenarioObject(&file));
    RgeStream stream(file, 0);
    RESULT_CHECK(readScenario(&stream, version, forRandomMap));
    return Result();
}

// 0x72ffe0
Result BaseWorld::loadUnitGroups(Stream *file)
{
    if (g_readVersion < 9.64f)
        return Result();
    RESULT_CHECK(file->Read(&m_unitGroupCount, 4));
    RESULT_CHECK(file->Read(&m_unitGroupCounter, 4));
    for (int i = 0; i < m_unitGroupCount; i++) {
        BUnitGroup *group = newUnitGroup(0);
        if (group != NULL)
            RESULT_CHECK(group->load(file));
    }
    return Result();
}

// 0x7301e0
// The executable clears the thirteen marker words inline (three
// movups and a store) where this build calls memset; the loop new_game
// uses gives 0.667, a value-initialised 13-word struct assigned through a
// helper 0.921 (0.986 with memset): either changes the frame and the
// header's read. memset kept (rule 2).
Result BaseWorld::readChapter(const ref_ptr<RgeFile> &file)
{
    g_worldTurnCount = 0;
    m_aiTurnPlayer = g_nullWorldPlayerIndex.m_value;
    memset(DAT_00af46ec, 0, sizeof(DAT_00af46ec));
    int pos = 0;
    RgeStream stream(file, 1);
    RESULT_CHECK(SRead("", 0, "& pos", &stream, &pos));
    RESULT_CHECK(SRead("", 0, "& pos", &stream, &pos));
    stream.m_mode = 0;
    SaveGameFileHeader header;
    RESULT_CHECK(header.read(file.pointer->m_path.getExtension(), &stream));
    g_readVersion = header.m_saveVersion;
    RESULT_CHECK(load(&stream, 0));
    return Result();
}

// A mode by its number as a counted copy: getGameMode (0x60cfd0), which the
// executable expands in load.
static __forceinline ref_ptr<const GameMode> gameModeOf(int mode)
{
    return g_gameModes[mode];
}

// 0x730600
// The Definitive Edition's BaseWorld::load; save's counterpart, field for
// field, each later one only from the version that added it (the older
// saves get defaults). The game's state read is kept and set at the end.
// The campaign the game belongs to (by its group, campaign and scenario
// numbers, from 10.13) gives the options their scenario server again: a
// campaign's scenario (mode 5), or, in a scenario game of 12.4 or later, the
// scenario of its index of the options' campaign file when its packages are
// there. The scenario's description read is kept when the scenario read
// has none. The comm players' names and the resignations go to the options
// and the game only in a single player game (kind 0).
// 0.831: compare.py finds no call that differs, and the reads, their
// sizes, the version tests and the stores follow the executable's in
// order; the frame does not (every result and temporary sits in another
// slot), the conditional temporaries' flags are numbered differently (the
// game mode's is 0x20 there) and the campaign branch's blocks are laid out
// in another order (two attempts, rule 2). Two more attempts,
// each lowering the score through the frame though the code came closer):
// the executable has one EH state and one temporaries' flag bit (0x2,
// never used) more than this build, both in the campaign branch, which
// shifts every later state and flag by one; there the scenario is built
// from the returned pointer's copy (`scenario(FUN_005cd8e0(...).pointer)`),
// the missing scenario's error comes first, and the game mode comes
// through an expanded getter returning a counted copy (flag 0x20).
// The getter is expanded (gameModeOf; the flag pattern
// appears, as bit 0x10 where the executable has 0x20, the 0x2 missing;
// same 0.832, kept as the
// executable's form). The scenario as the executable has it (null, then
// the returned temporary's pointer copied in; error first) aligns the EH
// states up to 0x20 but makes the frame 4 bytes larger (this build gives the
// mode's copy its own slot where the executable reuses the returned
// scenario's, -0xf4), which drops the score to 0.743-0.753: not kept (two
// attempts). The scenario server read through an expanded
// getter returning a counted copy (lever tt) in either branch: 0.831, no
// flag bit appears; not kept. The campaign's null is stored
// twice in the executable (lever dr's sign): as an array cleared again, a
// second assignment or a second store, 0.827-0.832; not kept.
// Zscan: the executable zeroes the kept description (16 bytes)
// before choosing it, then moves the chosen temporary in, as this build
// does but for the zeroing; direct initialisation gives the same 0.832.
// The first divergence is still the campaign branch (the
// scenario's null stored before the call and the returned temporary's
// pointer copied in, the error first; the mode's flag bit 0x20 here 0x10);
// that form was tried above (frame 4 bytes larger, 0.743-0.753).
// The rest is the frame (0x1a8 here, 0x1a4 there). Not tried again.
// In ehstates.py: 185 states there, 179 here, 15 divergences,
// the first at state 0x1d of the campaign branch (the executable copies a
// counted pointer there first, `inc [R + 4]`, where this build stores the
// game mode); the error return first without the else gives 0.743: not
// kept. elsegreedy.py over all 171 checks of the file: none gains.
Result BaseWorld::load(Stream *stream, int mpSave)
{
    m_gameState = 2;
    m_victoryKind = 0;
    clearList();
    clearUnitGroups();
    if (g_readVersion >= 9.77f) {
        RESULT_CHECK(SRead("", 0, "&old_time", stream, &m_oldTime));
        if (m_oldTime != 0)
            m_oldTime = TimeSystem::GetMilliseconds();
    } else {
        m_oldTime = 0;
    }
    unsigned int worldTime;
    RESULT_CHECK(stream->Read(&worldTime, 4));
    setWorldTime(worldTime, __FILE__, __LINE__); // :1422
    RESULT_CHECK(stream->Read(&m_oldWorldTime, 4));
    RESULT_CHECK(stream->Read(&m_worldTimeDelta, 4));
    RESULT_CHECK(stream->Read(&m_worldTimeDeltaSeconds, 4));
    RESULT_CHECK(stream->Read(&m_timer, 4));
    float game_speed;
    RESULT_CHECK(stream->Read(&game_speed, 4));
    setSpeed(game_speed);
    char temp_pause = 0;
    RESULT_CHECK(SRead("", 0, "&temp_pause", stream, &temp_pause));
    RESULT_CHECK(stream->Read(&m_nextObjectId, 4));
    RESULT_CHECK(stream->Read(&m_nextNegativeObjectId, 4));
    unsigned int currand;
    RESULT_CHECK(stream->Read(&currand, 4));
    RESULT_CHECK(SRead("", 0, "& mCurrentFrameRandomSeed", stream, &m_randomNumber));
    RESULT_CHECK(ReadWithTypeConversion<short>("", 0, "& mLocalPlayerIndex", stream, &m_localPlayerIndex));
    int numPlayers = -1;
    RESULT_CHECK(ReadWithTypeConversion<short>("", 0, "& numPlayers", stream, &numPlayers));
    if (g_readVersion >= 11.76f) {
        unsigned char temp_byte;
        RESULT_CHECK(stream->Read(&temp_byte, 1));
        g_game->instant_work = temp_byte;
        RESULT_CHECK(stream->Read(&temp_byte, 1));
        getGameOptions()->mCheatsEnabled = temp_byte != 0;
    } else {
        g_game->instant_work = 0;
    }
    debug_srand(__FILE__, __LINE__, currand); // :1462
    int tempGameState;
    RESULT_CHECK(ReadWithTypeConversion<unsigned char>("", 0, "&tempGameState", stream, &tempGameState));
    int campaignIndex;
    int campaignPlayerIndex;
    int campaignScenarioIndex;
    RESULT_CHECK(SRead("", 0, "& campaignIndex", stream, &campaignIndex));
    RESULT_CHECK(SRead("", 0, "& campaignPlayerIndex", stream, &campaignPlayerIndex));
    RESULT_CHECK(SRead("", 0, "& campaignScenarioIndex", stream, &campaignScenarioIndex));

    int campaignSection = 7;
    unsigned char campaignSubIndex = 0;
    unsigned char scenarioSubIndex = 0;
    if (g_readVersion >= 10.13f) {
        RESULT_CHECK(ReadWithTypeConversion<int>("", 0, "&campaignSection", stream, &campaignSection));
        RESULT_CHECK(SRead("", 0, "&campaignSubIndex", stream, &campaignSubIndex));
        RESULT_CHECK(SRead("", 0, "&scenarioSubIndex", stream, &scenarioSubIndex));
    }
    ref_ptr<GameOptions> options(getGameOptions());
    if (campaignSection != 0) {
        ref_ptr<DlcCampaignScenario> scenario = FUN_005cd8e0(campaignSection, campaignSubIndex, scenarioSubIndex);
        if (scenario.pointer != NULL) {
            options.pointer->mGameMode = 5;
            if (gameModeOf(5).pointer->m_usesScenario != 1)
                options.pointer->mrefScenarioServer = NULL;
            ref_ptr<RefCounted> server = options.pointer->mrefScenarioServer;
            if (server.pointer == NULL) {
                RESULT_CHECK(scenario.pointer->createScenarioServer(&server));
                options.pointer->setScenarioServer(server);
            }
        } else {
            return Result(0, "", 0, "No such campaign scenario: %d %d %d", campaignSection, campaignSubIndex,
                          scenarioSubIndex);
        }
    } else if (g_readVersion > 12.4f && scenarioSubIndex >= 1) {
        scenarioSubIndex--;
        if (getGameOptions()->mGameMode == 4
            && options.pointer->mCustomScenarioOrCampaignFile.m_filePath.m_fileName.Length() != 0) {
            ref_ptr<RefCounted> server = options.pointer->mrefScenarioServer;
            std::vector<ref_ptr<DlcPackage>> packages;
            bool found = server.pointer == NULL
                         && g_campaignFileType.pointer->readCampaignPackages(
                             options.pointer->mCustomScenarioOrCampaignFile.getFilePath(), &packages);
            if (found && DlcPackage::getLowestSubscriptionState(packages) >= SteamApp::UNSUBSCRIBED) {
                ref_ptr<Campaign> campaign;
                if (g_campaignFileType.pointer->readCampaign(
                        options.pointer->mCustomScenarioOrCampaignFile.getFilePath(), &campaign)) {
                    RESULT_CHECK(campaign.pointer->createScenarioServer(&server, scenarioSubIndex));
                    options.pointer->setScenarioServer(server);
                }
            }
        }
    }

    RESULT_CHECK(stream->Read(&unk_0x100[0], 4));
    for (unsigned int i = 0; i < 9; i++)
        RESULT_CHECK(stream->Read(&unk_0x100[1 + i], 4));

    RESULT_CHECK(m_map->load_map(stream, WorldPlayerIndexIncludingGaia(numPlayers)));
    if (g_readVersion >= 11.4f && mpSave) {
        TimeSystem::TimeMs mpscrew;
        RESULT_CHECK(stream->Read(&mpscrew, 4));
    }
    if (g_readVersion >= 9.55f)
        RESULT_CHECK(m_particleSystem->load(stream));
    if (g_readVersion >= 11.07f)
        RESULT_CHECK(stream->Read(&s_readExeId, 4));
    initPathingSystem();
    m_aiTurnPlayer = g_nullWorldPlayerIndex.m_value;
    m_players.resize(numPlayers, std::shared_ptr<WorldPlayer>());
    for (unsigned int index = 0; index < (unsigned int)numPlayers; index++) {
        std::shared_ptr<WorldPlayer> player;
        Result read = readWorldPlayer(stream, &player, this, WorldPlayerIndexIncludingGaia(index));
        if (read.failure) {
            m_players[index] = std::shared_ptr<WorldPlayer>();
            return read;
        }
        read.inspected = true;
    }
    m_playerKinds = new WorldPlayerKinds(&m_players);
    m_playerKinds->countPlayers();
    updatePlayerVisibility();
    m_map->m_unifiedVisMap->setFrozen(1);
    for (std::shared_ptr<WorldPlayer> player : m_players) {
        RESULT_CHECK(player->afterLoad(stream));
        player->reapplyLoadedTech();
    }
    m_map->m_unifiedVisMap->setFrozen(0);

    // The scenario's description, kept when the scenario read has none.
    ScenarioText description = m_scenario.pointer != NULL ? m_scenario.pointer->m_description : ScenarioText(-2, "");
    m_scenario = new TribeScenario(m_dlcOptions);
    RESULT_CHECK(m_scenario.pointer->load(stream));
    if ((description.m_textId != -2 || description.m_text.Length() != 0)
        && m_scenario.pointer->m_description.m_textId == -2 && m_scenario.pointer->m_description.m_text.Length() == 0)
        m_scenario.pointer->setDescription(description.m_textId != -2 ? localizedText(description.m_textId)
                                                                       : description.m_text.cString());
    if (g_readVersion >= 7.16f) {
        int difficultyId = -1;
        RESULT_CHECK(stream->Read(&difficultyId, 4));
        if (difficultyId != -1) {
            ref_ptr<const Difficulty> difficulty = g_difficulties[difficultyId];
            getGameOptions()->mrefDifficulty = difficulty;
        }
    }
    if (g_readVersion >= 10.23f) {
        RESULT_CHECK(stream->Read(&m_allianceLocked, 4));
    } else {
        m_allianceLocked = 0;
    }
    getGameOptions()->mTeamsLocked = m_allianceLocked != 0;

    // Gaia and the eight comm players.
    if (g_readVersion >= 11.32f) {
        for (unsigned int i = 0; i < 9; i++) {
            int worldPlayerIndex = -1;
            int humanity;
            int length;
            char playerName[0x81];
            RESULT_CHECK(ReadWithTypeConversion<int>("", 0, "& worldPlayerArrayIndex", stream, &worldPlayerIndex));
            RESULT_CHECK(ReadWithTypeConversion<int>("", 0, "& humanity", stream, &humanity));
            RESULT_CHECK(stream->Read(&length, 4));
            if (length > 0)
                RESULT_CHECK(stream->Read(playerName, length));
            playerName[length] = 0;
            if (getGameOptions()->mMultiPlayerKind == 0 && i != 0)
                getGameOptions()->mPlayerInfo[i - 1].setLoadedPlayer(
                    humanity, WorldPlayerIndexIncludingGaia(worldPlayerIndex), playerName);
        }
    }
    if (g_readVersion >= 11.35f) {
        for (unsigned int i = 0; i < 9; i++) {
            int is_resigned;
            RESULT_CHECK(stream->Read(&is_resigned, 4));
            if (getGameOptions()->mMultiPlayerKind == 0)
                g_game->player_resigned[i] = is_resigned != 0;
        }
    }
    if (g_readVersion >= 11.36f) {
        int num_players = -1;
        RESULT_CHECK(ReadWithTypeConversion<int>("", 0, "& num_players", stream, &num_players));
        if (m_comm->m_hostState2.m_restoreGameUniqueFile.m_filePath.m_fileName.Length() == 0)
            getGameOptions()->setPlayerCount(ScenarioPlayerIndexNoGaia(num_players));
    }
    if (g_readVersion >= 12.49f)
        RESULT_CHECK(stream->Read(&m_playerGameVersion, 4));
    if (g_readVersion >= 11.38f)
        RESULT_CHECK(m_commands->load_commanded(stream));

    // The pool of paths; the next path's number follows the highest read.
    int pathCount;
    RESULT_CHECK(stream->Read(&pathCount, 4));
    for (int i = 0; i < pathCount; i++) {
        UnitPath *path = newPath();
        Result read = path->load(stream);
        if (!read) {
            deletePathByNumber(0);
            return read;
        }
        if (path->m_referenceCount == 0)
            deletePath(path);
    }
    int highest = -1;
    for (UnitPath *path = m_list.m_next; path != &m_list; path = path->m_next) {
        if (path->m_number > highest)
            highest = path->m_number;
    }
    m_pathCounter = highest + 1;

    RESULT_CHECK(loadUnitGroups(stream));
    if (mpSave && g_readVersion >= 12.46) {
        RESULT_CHECK(CommHandler::s_instance->m_chatGroups.loadChatGroup(stream));
        CommHandler::s_instance->applyChatGroups();
    }
    m_gameState = tempGameState;
    if (g_syncLogger->FUN_0076bc60(2))
        g_syncLogger->FUN_005ac7f0(__FILE__, __LINE__, 2, "load (temp_pause=%d, old_time=%d, pturn=%d)", 0, // :1806
                                   static_cast<int>(m_oldTime), unk_0x100[0]);
    g_obstructionManager->setGroundKinds();
    if (s_replayAutoChapterSave.m_set)
        m_lastChapterTime = m_worldTime;
    return Result("", 0);
}

// 0x732af0
void BaseWorld::seeAll()
{
    for (unsigned int i = 0; i < m_players.size(); i++)
        m_players[i]->seeAll();
}

// 0x732b40
Result BaseWorld::initMasterPlayers(Stream *stream)
{
    return readMasterPlayers(stream);
}

// 0x732ba0
// The logged values are passed as temporaries (`+seed`): a
// named local's address given to the log makes this build add a frame cookie
// or slot the executable does not have. The
// markers' words are cleared by a loop: memset stays a call here (not in
// loadGame or readChapter), the loop gives the executable's three movups
// and a store; the settings' _Tidy (0x72a770) declared LIBRARY_INSTANCE
// changes nothing.
//
// The calls, the tests and their order follow the executable's. The
// executable destroys the players' settings in one place, through the
// vector's destructor kept out of line (0x72a770), where its four ways out
// meet; this build expands that destructor at each of them (166 more
// instructions).
//
// A new game: the world cleared, the game's random seed chosen (the
// synchronisation log's, a multiplayer game's, the game's own or a new one),
// a new map of the options' size, the players made of their settings (slot
// 30), the players of a team made allies, the map made (a random map, slot
// 32, or the scenario's, slot 18), a team game's players placed together,
// each player's setup, and the next autosave's name.
// The techs' loop bound is read once (lever el;
// the body never changes the players).
// Order 0.754 (same 0.831) with the scenario's
// branch first (`server != NULL && !fromScenario`): the executable numbers
// loadScenario's exception states (6, 7) before generateMap's (0xc, 0xd),
// so its source has that branch first. Still one state fewer here in that
// branch (the executable's success path is 0xa, this build's 9: an
// inlined destructor's state more there). The teams' loops: the executable
// keeps each index and compares it with 9 where this build counts down a
// moving pointer (the indexes as int: 0.815, not kept). The rest is the
// frame.
// In ehstates.py: 35 states each, 8 divergences, the first
// in loadScenario's success way out: the executable marks the Result
// inspected (a byte store) then expands the shared pointer's release
// under a state of its own (0xa) before 0x431a30, as at its failure way
// (state 7); the same inlining of Result's destructor is what differs
// later. `generated` as a bool (the byte store's other reading): 0.806,
// not kept.
Result BaseWorld::new_game(const ref_ptr<GameOptions> &options, bool unk, WorldPlayerIndexIncludingGaia player)
{
    NewGameScope scope;
    g_worldTurnCount = 0;
    clearList();
    clearUnitGroups();
    m_aiTurnPlayer = g_nullWorldPlayerIndex.m_value;
    for (int i = 0; i < 13; i++)
        DAT_00af46ec[i] = 0;
    resetGame();
    m_gameState = 3;
    m_allianceLocked = getGameOptions()->mTeamsLocked;
    m_localPlayerIndex = player.m_value;
    int seed = g_syncLogger->m_explicitGameRandomSeed;
    if (seed >= 0) {
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 13, // :2473
                                       "Using explicity random seed %d for game from SyncLogger settings", +seed);
        m_randomNumber = seed;
    } else if (getGameOptions()->mMultiPlayerKind == 1) {
        m_randomNumber = m_commands->m_comm->GetRandomSeed();
    } else if (g_game->getRandomSeedGame() != -1) {
        m_randomNumber = g_game->getRandomSeedGame();
    } else {
        m_randomNumber = debug_rand(__FILE__, __LINE__); // :2486
    }
    debug_srand(__FILE__, __LINE__, m_randomNumber); // :2489
    g_game->saveRandomSeedGame(m_randomNumber);
    m_randomNumber = debug_rand(__FILE__, __LINE__); // :2493
    FUN_0044a090(g_debuggingLog, "World: new_game (rand=%d)", m_randomNumber);

    std::vector<WorldPlayerSettings> settings = makeWorldPlayerSettings(g_commHandler);
    int count = settings.size();
    m_map->new_map(options.pointer->getMapSizeInTiles(), options.pointer->getMapSizeInTiles(),
                   WorldPlayerIndexIncludingGaia(count));
    m_randomNumber = debug_rand(__FILE__, __LINE__); // :2507
    FUN_0044a090(g_debuggingLog, "  World: after_new_map (rand=%d)", m_randomNumber);
    m_players.resize(count, std::shared_ptr<WorldPlayer>());
    m_playerKinds = new WorldPlayerKinds(&m_players);
    m_randomNumber = debug_rand(__FILE__, __LINE__); // :2513
    createPlayers(settings);
    m_randomNumber = debug_rand(__FILE__, __LINE__); // :2518
    FUN_0044a090(g_debuggingLog, "  World: after_players (rand=%d)", m_randomNumber);

    // The players of each team are made allies of one another.
    if (options.pointer->areTeamsAllied(m_players.size())) {
        for (unsigned int i = 1; i < 9; i++) {
            int humanity = g_commPlayers.m_players.m_items[i - 1].getHumanity();
            if (humanity == 2 || humanity == 4) {
                int team = getGameOptions()->mPlayerInfo[i - 1].getTeam();
                if (team > 1) {
                    for (unsigned int j = 1; j < 9; j++) {
                        GameOptions *gameOptions = getGameOptions();
                        int otherHumanity = gameOptions->mPlayerInfo[j - 1].mHumanity;
                        if ((otherHumanity == 2 || otherHumanity == 4) && gameOptions->mPlayerInfo[j - 1].getTeam() == team) {
                            WorldPlayerIndexIncludingGaia first = g_game->getWorldPlayerIndex(CommPlayerIndexIncludingGaia(i));
                            WorldPlayerIndexIncludingGaia second = g_game->getWorldPlayerIndex(CommPlayerIndexIncludingGaia(j));
                            if (second.m_value != first.m_value && first.m_value != 0 && second.m_value != 0
                                && g_nullWorldPlayerIndex.m_value != first.m_value && g_nullWorldPlayerIndex.m_value != second.m_value) {
                                m_players[first.m_value]->setRelation(second, 0);
                                m_players[first.m_value]->setAlliedVictory(true);
                            }
                        }
                    }
                }
            }
        }
    }

    setWorldTime(0, __FILE__, __LINE__); // :2570
    m_oldWorldTime = 0;
    m_worldTimeDelta = 0;
    m_oldTime = 0;
    setSpeed(getGameOptions()->mGameSpeed);
    m_worldTimeDeltaSeconds = 0;
    int generated = 0;
    ref_ptr<ScenarioServer> server(static_cast<ScenarioServer *>(getGameOptions()->mrefScenarioServer.pointer));
    if (server.pointer == NULL) {
        for (int i = 1, iCount = (int)m_players.size(); i < iCount; i++)
            m_players[i]->m_techTree->setFirstStates();
    }
    resetPlayerColors();
    bool fromScenario = getGameOptions()->isMapFromScenario();
    if (server.pointer != NULL && !fromScenario) {
        RESULT_CHECK(loadScenario(server, false));
    } else {
        resetPlayerColors();
        RESULT_CHECK(generateMap(options.pointer, unk));
        generated = 1;
    }

    // TODO(decomp): the count of the teams is raised for a player of a team
    // when the player's own entry was still 0, which it always is: every
    // player counts.
    unsigned int teamCount = 0;
    int teams[9] = {};
    for (unsigned int i = 1; i < m_players.size(); i++) {
        std::vector<CommPlayer *> commPlayers = m_players[i]->getCommPlayers();
        int team = commPlayers[0]->getTeam();
        if (team == 1) {
            teamCount++;
            teams[i] = i + 8;
        } else {
            int previous = teams[i];
            teams[i] = team - 1;
            if (previous == 0)
                teamCount++;
        }
    }
    int mode = getGameOptions()->mGameMode;
    if ((mode == 5 || mode == 3 || mode == 4) && !getGameOptions()->mRandomizePositions && m_players.size() > 3
        && teamCount + 1 < m_players.size() && m_scenario.pointer->m_randomStartPoints) {
        placeTeams(teams, teamCount);
        for (unsigned int i = 1; i < m_players.size(); i++)
            g_randomMapInfo.setPlayerStart(i, m_players[i]->m_startX, m_players[i]->m_startY);
    }
    initPathingSystem();
    for (unsigned int i = 0; i < m_players.size(); i++) {
        if (m_players[i] != nullptr)
            m_players[i]->placeStart();
    }
    m_gameState = 0;
    m_randomNumber = debug_rand(__FILE__, __LINE__); // :2678
    FUN_0044a090(g_debuggingLog, "  World: end_of_new_game (rand=%d)", m_randomNumber);
    if (generated == 1) {
        for (std::shared_ptr<WorldPlayer> &worldPlayer : m_players) {
            if (worldPlayer->isComputer())
                RESULT_CHECK(worldPlayer->WorldPlayer::setupAI());
        }
    }

    // The next autosave's name: the first number not taken today.
    TOSServices::CalendarDate date = g_osServices->getDate();
    DataSetFileExtensions extensions = m_dlcOptions.pointer->m_dataSet.pointer->m_extensions;
    do {
        m_autosaveNumber++;
        m_autosaveName.Format("Auto-save %2d-%2d-%2d %d%s", date.month, date.day, date.year, m_autosaveNumber,
                              g_singlePlayerSaveGameFileType.pointer->getDefaultSaveExtension()->m_extension.cString());
    } while (g_fileSystem->FileExists(m_autosaveName.cString(), StoragePoint::SAVEGAMES));
    m_autosaveTimer = 0;
    g_obstructionManager->setGroundKinds();
    return Result();
}

// 0x7338c0
Result BaseWorld::generateMap(GameOptions *options, bool)
{
    g_worldTurnCount = 0;
    newScenario();
    m_randomNumber = debug_rand(__FILE__, __LINE__); // :2829
    FUN_0044a090(g_debuggingLog, "  World: before_map_gen (rand=%d)", m_randomNumber);
    FilePath scriptFile;
    FilePath scenarioFile;
    options->getRandomMapFiles(&scriptFile, &scenarioFile);
    ref_ptr<PlayerMapInfo> players(new PlayerMapInfoGame(this));
    {
        const Result result =
            m_map->generateRandomMap(m_map->m_width, m_map->m_height, scriptFile, scenarioFile, players);
        if (!result)
            return result;
    }
    initPathingSystem();
    m_randomNumber = debug_rand(__FILE__, __LINE__); // :2851
    FUN_0044a090(g_debuggingLog, "  World: after_map_gen (rand=%d)", m_randomNumber);
    m_randomNumber = debug_rand(__FILE__, __LINE__); // :2855
    FUN_0044a090(g_debuggingLog, "  World: after_player_random_start (rand=%d)", m_randomNumber);
    m_randomNumber = debug_rand(__FILE__, __LINE__); // :2858
    FUN_0044a090(g_debuggingLog, "  World: after_player_update (rand=%d)", m_randomNumber);
    return Result();
}

// 0x733bf0
RGE_Static_Object *BaseWorld::getObject(int id)
{
    if (id < 0) {
        int index = -id;
        if (index < m_negativeObjectCount)
            return static_cast<RGE_Static_Object *>(m_negativeObjects[index]);
    }
    if (id > -1 && id < m_objectCount && m_objects != NULL)
        return static_cast<RGE_Static_Object *>(m_objects[id]);
    return NULL;
}

// 0x733c40
int BaseWorld::findObjectOfClassAt(int player, int objectClass, int x, int y, unsigned int *count, int otherPlayers)
{
    if (x < 0 || y < 0 || x >= m_map->m_width || y >= m_map->m_height) {
        *count = 0;
        return -1;
    }
    RGE_Tile *tile = &m_map->m_tileRows[y][x];
    *count = tile->m_objectCount;
    for (int i = 0; i < tile->m_objectCount; i++) {
        RGE_Static_Object *object = tile->m_objectArray[i];
        if (object == NULL)
            return -1;
        if (player != -1) {
            if (object->m_owner->m_index != player) {
                if (otherPlayers == 0)
                    continue;
            } else if (otherPlayers != 0) {
                continue;
            }
        }
        if (object->m_master->m_objectClass == objectClass)
            return object->m_id;
    }
    return -1;
}

// 0x733d00
UnitPath *BaseWorld::findPath(int number)
{
    if (number != -1) {
        for (UnitPath *path = m_list.m_next; path != &m_list; path = path->m_next) {
            if (path->m_number == number)
                return path;
        }
    }
    return NULL;
}

// 0x733d30
// The sounds stopped when turned on (each one's stop does nothing in this
// build).
void BaseWorld::vfunc_14(bool on)
{
    if (on) {
        for (const ref_ptr<RefCounted> &sound : m_sounds)
            static_cast<RGE_Sound *>(sound.pointer)->stop();
    }
}

// 0x733d70
// Slot 11: the game saved as the next autosave (m_autosaveName, of the
// single-player saved games' default extension, with the comm handler's
// settings); the autosave's timer (+0x154) set to 300000 once it is saved.
// 0.903: the calls, their arguments and the stores are the executable's in
// order (the settings' destructor expanded, implicit in
// savegamefileheader.h). The place of `file` goes to 0x5e5670
// as a std::reference_wrapper by value, converted implicitly (std::ref
// pushes the pointer instead, 0.891). What is left is the
// frame: the executable keeps `file` in its topmost slot, which a
// one-element array gives (0.936, levers ag and ba).
// 0.960 with the array cleared a second time (lever dr: the
// executable stores the null twice). Its assignment checks the old pointer,
// which is null (the same code runs); the executable's second store has no
// such check, and `file[0].pointer = NULL` gives 0.939 (two attempts).
Result BaseWorld::autoSave()
{
    ref_ptr<SaveGameFileInfo> file[1] = {NULL};
    file[0] = NULL;
    g_singlePlayerSaveGameFileType.pointer->getDefaultSaveExtension()->makeSaveInfo(file[0], m_autosaveName,
                                                                                    g_commHandler->createSaveGameHeader());
    RESULT_CHECK(saveGame(file[0].pointer));
    m_autosaveTimer = 300000;
    return Result();
}


// 0x733fb0
// 0.936: the executable copies `this` and the
// stream into its frame first, a lambda's captures by value, and calls the
// read through it; the rest is the order of the returned result's flags.
// What the read returned is let go: a short data file reads as zeros.
Result TerrainAccessibility::read(Stream *stream)
{
    auto read = [=]() { Result result = PassOn(stream->Read(this, 4)); return result; };
    return read();
}

// 0x7340a0
// 0.796 (the player count read twice through
// ReadWithTypeConversion<int>, 0x543bb0, where the executable calls it;
// 0.914 op by op with the frame offsets set aside): the reads, the
// version tests, the calls, their arguments and the stores follow the
// executable's in order (with the check that the scenario has no
// fewer players than the world, the early return for a random map and the
// three separate copies of the start-place store). What is left is the
// frame (the executable keeps its many Results in other slots).
// The two arguments of shuffleScenarioPlayerIndexes and the one of
// applyScenarioPlayers are small classes passed by value, built in
// place on the stack as in the executable.
// The players' scenario_load, scenario_postload and setupAI are WorldPlayer's,
// called directly (the Definitive Edition's source names the class too).
// With the frame offsets set aside the sequences agree to
// 0.907; the divergences are the slots of the Results and register choice
// (layout only, no try).
Result BaseWorld::readScenario(Stream *infile, int version, bool forRandomMap)
{
    g_worldTurnCount = 0;
    bool runningScenarioEditor = g_baseGame->prog_mode.pointer->m_mode == 4;
    bool randomStartLocations = false;
    if (!runningScenarioEditor && m_scenario.pointer->m_randomStartPoints)
        randomStartLocations = true;
    RESULT_CHECK(scenario_make_map(infile, WorldPlayerIndexIncludingGaia(m_players.size())));
    for (unsigned int i = 0; i < m_players.size(); i++)
        m_players[i]->remakeVisibleMap();
    float playerVersion = 1.14f;
    if (version == 0x37312e31 || version == 0x38312e31 || version == 0x39312e31)
        playerVersion = 1.13f;
    else if (version == 0x34312e31 || version == 0x35312e31 || version == 0x36312e31)
        playerVersion = 1.12f;
    m_playerGameVersion = playerVersion;
    unsigned int scenario_player_num = 0xffffffff;
    RESULT_CHECK((ReadWithTypeConversion<int>("", 0, "& scenario_player_num", infile, (int *)&scenario_player_num)));
    if (scenario_player_num < m_players.size())
        return Result(0, "", 0, "The scenario has fewer players than the world.");
    unsigned int positions = m_players.size();
    if ((forRandomMap || (positions = scenario_player_num, randomStartLocations)) && positions - 1 != 0)
        shuffleScenarioPlayerIndexes(ScenarioPlayerIndexNoGaia(positions - 1), *m_scenario.pointer);
    for (unsigned int i = 1; i < scenario_player_num; i++) {
        WorldPlayer *player = getPlayerByScenarioIndex(WorldPlayerIndexIncludingGaia(i));
        if (!forRandomMap && player != NULL) {
            RESULT_CHECK(player->WorldPlayer::scenario_load(infile, playerVersion, runningScenarioEditor));
        } else {
            if (m_dummyPlayer.get() == NULL)
                return Result("", 0, "Game failed to create DummyPlayer and try to load unused players slot into game.");
            RESULT_CHECK(m_dummyPlayer->WorldPlayer::scenario_load(infile, playerVersion, runningScenarioEditor));
        }
    }
    for (unsigned int index = 0; index < scenario_player_num; index++) {
        int objectCount;
        RESULT_CHECK(infile->Read(&objectCount, 4));
        for (int i = 0; i < objectCount; i++) {
            float x;
            float y;
            float z;
            int id;
            short master;
            unsigned char state;
            float facing;
            RESULT_CHECK(infile->Read(&x, 4));
            RESULT_CHECK(infile->Read(&y, 4));
            RESULT_CHECK(infile->Read(&z, 4));
            RESULT_CHECK(infile->Read(&id, 4));
            RESULT_CHECK(infile->Read(&master, 2));
            RESULT_CHECK(infile->Read(&state, 1));
            RESULT_CHECK(infile->Read(&facing, 4));
            if (master == 0x66 || master == 0x42 || master == 0x3b) {
                x = (float)(int)x + 0.5f;
                y = (float)(int)y + 0.5f;
            }
            if (master == 0x300)
                master = 0x1a4;
            else if (master == 0x302)
                master = 0x2b3;
            short frame = -1;
            if (version != 0x34312e31)
                RESULT_CHECK(infile->Read(&frame, 2));
            int carrier;
            RESULT_CHECK(infile->Read(&carrier, 4));
            if ((version == 0x33312e31 || version == 0x34312e31 || version == 0x35312e31 || version == 0x36312e31 ||
                 version == 0x37312e31 || version == 0x38312e31 || version == 0x39312e31 || version == 0x30322e31) &&
                carrier == 0)
                carrier = -1;
            WorldPlayer *player = getPlayerByScenarioIndex(WorldPlayerIndexIncludingGaia(index));
            if (m_scenario.pointer != NULL && player != NULL)
                player->m_basePriority = m_scenario.pointer->getPlayerBasePriority(ScenarioPlayerIndexNoGaia(index));
            if (randomStartLocations && master == 0x6d && player != NULL) {
                if (player->m_startX == -1 || player->m_startY == -1) {
                    player->m_startX = (int)x;
                    player->m_startY = (int)y;
                }
                continue;
            }
            if (forRandomMap) {
                if (player == NULL)
                    continue;
                if (player->m_index != 0) {
                    if (player->m_startX == -1 || player->m_startY == -1) {
                        player->m_startX = (int)x;
                        player->m_startY = (int)y;
                    }
                    continue;
                }
                if (master == 0x33a) {
                    if (player->m_startX == -1 || player->m_startY == -1) {
                        player->m_startX = (int)x;
                        player->m_startY = (int)y;
                    }
                    continue;
                }
            }
            if (player == NULL)
                continue;
            m_presetObjectId = id;
            m_usePresetObjectId = true;
            RGE_Static_Object *object = player->placeObject(x, y, z, master, state, facing);
            m_usePresetObjectId = false;
            if (object == NULL) {
                recordInvalidUnit(master);
            } else {
                if (frame != -1) {
                    if (object->m_spriteList != NULL)
                        object->m_spriteList->setSpriteFrame(object->m_sprite, frame);
                    else if (frame != 0 && object->m_frame == 0)
                        object->setFrame((unsigned char)frame);
                }
                if (carrier >= 0)
                    *(int *)&object->m_carrier = carrier + 1;
            }
        }
    }
    if (forRandomMap)
        return Result();
    RESULT_CHECK((ReadWithTypeConversion<int>("", 0, "&scenario_player_num", infile, (int *)&scenario_player_num)));
    for (unsigned int i = 1; i < scenario_player_num; i++) {
        WorldPlayer *player = getPlayerByScenarioIndex(WorldPlayerIndexIncludingGaia(i));
        if (player != NULL) {
            RESULT_CHECK(player->WorldPlayer::scenario_postload(infile, m_scenario.pointer, playerVersion));
        } else {
            if (m_dummyPlayer.get() == NULL)
                return Result("", 0, "Game failed to create DummyPlayer and try to load unused players slot into game.");
            RESULT_CHECK(m_dummyPlayer->WorldPlayer::scenario_postload(infile, m_scenario.pointer, playerVersion));
        }
    }
    applyScenarioPlayers(WorldPlayerIndexIncludingGaia(scenario_player_num));
    for (unsigned int i = 0; i < m_players.size(); i++) {
        RGE_Player_Object_List *objects = m_players[i]->m_objects;
        int count = objects->m_count;
        RGE_Static_Object **list = objects->m_list;
        for (int j = 0; j < count; j++)
            RESULT_CHECK(list[j]->rehook());
    }
    setupGaiaForScenario();
    for (std::shared_ptr<WorldPlayer> &player : m_players) {
        if (player->isComputer()) {
            RESULT_CHECK(player->WorldPlayer::setupAI());
        }
    }
    return Result();
}

// 0x735680
RGE_Static_Object *BaseWorld::getRecycledObject(unsigned char type)
{
    RGE_Static_Object *object = NULL;
    RGE_Object_List *list;
    switch (type) {
    case 10:
        list = m_objectLists[0];
        break;
    case 20:
        list = m_objectLists[1];
        break;
    case 30:
        list = m_objectLists[2];
        break;
    case 40:
        list = m_objectLists[3];
        break;
    case 50:
        list = m_objectLists[4];
        break;
    case 60:
        list = m_objectLists[5];
        break;
    case 25:
        list = m_objectLists[6];
        break;
    default:
        goto done;
    }
    if (list->m_head != NULL) {
        object = list->m_head->m_object;
        list->removeNode(object, NULL);
    }
done:
    return object;
}

// 0x735750
bool BaseWorld::keepForRecycling(unsigned char type, RGE_Static_Object *object)
{
    switch (type) {
    case 10:
        m_objectLists[0]->addNode(object);
        return true;
    case 20:
        m_objectLists[1]->addNode(object);
        return true;
    case 30:
        m_objectLists[2]->addNode(object);
        return true;
    case 40:
        m_objectLists[3]->addNode(object);
        return true;
    case 50:
        m_objectLists[4]->addNode(object);
        return true;
    case 60:
        m_objectLists[5]->addNode(object);
        return true;
    case 25:
        m_objectLists[6]->addNode(object);
        return true;
    }
    return false;
}

// 0x735860
int BaseWorld::removeObject(int id)
{
    if (id < 0) {
        int index = -id;
        if (index < m_negativeObjectCount) {
            m_negativeObjects[index] = NULL;
            return 1;
        }
    }
    if (id > -1 && id < m_objectCount) {
        m_objects[id] = NULL;
        return 1;
    }
    return 0;
}

// 0x7358c0
void BaseWorld::clearList()
{
    UnitPath *entry = m_list.m_next;
    while (entry != &m_list) {
        UnitPath *next = entry->m_next;
        delete entry;
        entry = next;
    }
    m_list.m_next = &m_list;
    m_list.m_previous = &m_list;
    m_listCount = 0;
    m_pathCounter = 1;
}

// 0x735910
void BaseWorld::clearUnitGroups()
{
    if (m_unitGroups != NULL) {
        BUnitGroup *entry = m_unitGroups->m_next;
        while (entry != m_unitGroups) {
            BUnitGroup *next = entry->m_next;
            delete entry;
            entry = next;
        }
        m_unitGroups->m_next = m_unitGroups;
        m_unitGroups->m_previous = m_unitGroups;
        m_unitGroupCount = 0;
        m_unitGroupCounter = 1;
    }
}

// 0x735960
void BaseWorld::beginMapChange()
{
    setWorldTime(0, __FILE__, __LINE__); // :587
    m_oldWorldTime = 0;
    m_worldTimeDelta = 0;
    m_worldTimeDeltaSeconds = 0;
    m_timer = 0;
    m_oldTime = 0;
    m_nextObjectId = 0;
    // The executable stores the first and the last word and clears the eight
    // between as one block: three members, of which only the middle one's
    // type (eight words) shows.
    unk_0x100[0] = 0;
    memset(&unk_0x100[1], 0, 8 * sizeof(int));
    unk_0x100[9] = 0;
}

// 0x7359d0
void BaseWorld::endMapChange()
{
    for (const std::shared_ptr<WorldPlayer> &player : m_players)
        player->remakeVisibleMap();
}

// 0x735a00
// The Definitive Edition's BaseWorld::save. The random number the world
// draws is written and the generator seeded with it again, so that a game
// saved and one played on draw the same numbers. The comm players' names
// are written without their end (the length, then its characters).
// 0.675: the calls, their arguments, the random draws and the bytes written
// match in order (compare.py finds no call that differs); the frame does
// not: the original keeps one int at the top of the frame for most of the
// temporaries and the results 4 bytes lower, which shifts every slot (two
// attempts, rule 2). 0.861 with the nine words of +0x100 written by
// a `while` with the step at its end (the `for` form gave the frame its
// shift; the other loops' forms change nothing); 0.955 with the
// scenario's rules held in a one-element array (lever ag): the int at the
// top of the frame was the counted pointer's.
Result BaseWorld::save(Stream *outfile, int mpSave)
{
    int temp_pause = 0;
    if (g_syncLogger->FUN_0076bc60(3))
        g_syncLogger->FUN_005ac7f0(__FILE__, __LINE__, 3, "save (temp_pause=%d, old_time=%d, pturn=%d)", // :3772
                                   temp_pause, static_cast<int>(m_oldTime), unk_0x100[0]);
    unsigned int currand = debug_rand(__FILE__, __LINE__); // :3774
    g_readVersion = 12.5f;

    RESULT_CHECK(outfile->Write(&m_oldTime, 4));
    unsigned long worldTime = m_worldTime;
    RESULT_CHECK(outfile->Write(&worldTime, 4));
    RESULT_CHECK(outfile->Write(&m_oldWorldTime, 4));
    RESULT_CHECK(outfile->Write(&m_worldTimeDelta, 4));
    RESULT_CHECK(outfile->Write(&m_worldTimeDeltaSeconds, 4));
    RESULT_CHECK(outfile->Write(&m_timer, 4));
    float game_speed = getSpeed();
    RESULT_CHECK(outfile->Write(&game_speed, 4));
    RESULT_CHECK(outfile->Write(&temp_pause, 1));
    RESULT_CHECK(outfile->Write(&m_nextObjectId, 4));
    RESULT_CHECK(outfile->Write(&m_nextNegativeObjectId, 4));
    RESULT_CHECK(outfile->Write(&currand, 4));
    RESULT_CHECK(SWrite("", 0, "mCurrentFrameRandomSeed", outfile, &m_randomNumber));
    RESULT_CHECK(SWriteValue("", 0, "mLocalPlayerIndex.raw()", outfile, static_cast<short>(m_localPlayerIndex)));
    RESULT_CHECK(SWriteValue("", 0, "(short) mPlayers.size()", outfile, static_cast<short>(m_players.size())));
    unsigned char temp_byte = static_cast<unsigned char>(g_game->instant_work);
    RESULT_CHECK(outfile->Write(&temp_byte, 1));
    temp_byte = getGameOptions()->mCheatsEnabled;
    RESULT_CHECK(outfile->Write(&temp_byte, 1));
    RESULT_CHECK(outfile->Write(&m_gameState, 1));
    debug_srand(__FILE__, __LINE__, currand); // :3810

    RESULT_CHECK(SWriteValue("", 0, "0", outfile, 0));
    RESULT_CHECK(SWriteValue("", 0, "0", outfile, 0));
    RESULT_CHECK(SWriteValue("", 0, "0", outfile, 0));

    // The campaign the game belongs to: of the scenario rules', or, in a
    // scenario game (mode 4) saved by version 12.4 or later, the index of
    // the scenario server alone.
    int campaignGroupId = 0;
    unsigned char campaignIndex = 0;
    unsigned char scenarioIndex = 0;
    ref_ptr<DlcCampaignScenario> rules[1] = {getScenarioRules()};
    if (rules[0].pointer != NULL) {
        scenarioIndex = static_cast<unsigned char>(rules[0].pointer->m_index + 1);
        campaignGroupId = rules[0].pointer->m_campaign->m_group->m_id;
        campaignIndex = static_cast<unsigned char>(rules[0].pointer->m_campaign->m_number);
    } else if (g_readVersion > 12.4f && getGameOptions()->mGameMode == 4 && getGameOptions()->mrefScenarioServer.pointer != NULL
               && static_cast<ScenarioServer *>(getGameOptions()->mrefScenarioServer.pointer)->getCampaignScenario().pointer != NULL) {
        scenarioIndex = static_cast<ScenarioServer *>(getGameOptions()->mrefScenarioServer.pointer)->m_index + 1;
    }
    RESULT_CHECK(SWriteWithTypeConversion<int>("", 0, "campaignGroupId", outfile, &campaignGroupId));
    RESULT_CHECK(SWrite("", 0, "campaignIndex", outfile, &campaignIndex));
    RESULT_CHECK(SWrite("", 0, "scenarioIndex", outfile, &scenarioIndex));

    RESULT_CHECK(outfile->Write(&unk_0x100[0], 4));
    unsigned int i = 0;
    while (i < 9) {
        RESULT_CHECK(outfile->Write(&unk_0x100[1 + i], 4));
        i++;
    }

    RESULT_CHECK(m_map->save_map(outfile));
    TimeSystem::TimeMs mpscrew = TimeSystem::GetMilliseconds();
    if (mpSave)
        RESULT_CHECK(SWrite("", 0, "mpscrew", outfile, &mpscrew));
    RESULT_CHECK(m_particleSystem->save(outfile));
    int temp_exe_id = 0x9e98;
    RESULT_CHECK(outfile->Write(&temp_exe_id, 4));

    for (unsigned int index = 0; index < m_players.size(); index++) {
        RESULT_CHECK(m_players[index]->save(outfile));
        RESULT_CHECK(m_players[index]->save2(outfile));
    }
    for (unsigned int index = 0; index < m_players.size(); index++)
        RESULT_CHECK(m_players[index]->save_info(outfile));

    RESULT_CHECK(m_scenario.pointer->write(worldCast<World>(this), outfile));
    int difficultyId = ref_ptr<const Difficulty>(getGameOptions()->mrefDifficulty).pointer->m_id;
    RESULT_CHECK(outfile->Write(&difficultyId, 4));
    RESULT_CHECK(outfile->Write(&m_allianceLocked, 4));

    // Gaia and the eight comm players.
    for (unsigned int i = 0; i < 9; i++) {
        String playerName;
        int humanity;
        int worldPlayerIndex;
        if (i == 0) {
            humanity = 1;
            worldPlayerIndex = 0;
            playerName = "Gaia";
        } else {
            CommPlayer *player = &g_commPlayers.m_players.m_items[i - 1];
            humanity = player->getHumanity();
            worldPlayerIndex = player->getWorldPlayerIndex().m_value;
            playerName = player->getDisplayName(0).m_name;
        }
        RESULT_CHECK(SWrite("", 0, "worldPlayerIndex", outfile, &worldPlayerIndex));
        RESULT_CHECK(SWriteWithTypeConversion<int>("", 0, "humanity", outfile, &humanity));
        RESULT_CHECK(SWriteValue("", 0, "playerName.Length()", outfile, static_cast<int>(playerName.Length())));
        RESULT_CHECK(outfile->Write(playerName.cString(), playerName.Length()));
    }
    for (unsigned int i = 0; i < 9; i++) {
        int is_resigned = static_cast<unsigned char>(g_game->player_resigned[i]);
        RESULT_CHECK(outfile->Write(&is_resigned, 4));
    }

    int num_players = getGameOptions()->mNumPlayersExcludingGaia;
    RESULT_CHECK(outfile->Write(&num_players, 4));
    RESULT_CHECK(outfile->Write(&m_playerGameVersion, 4));
    RESULT_CHECK(m_commands->save_commanded(outfile));

    // The pool of paths.
    RESULT_CHECK(outfile->Write(&m_listCount, 4));
    for (UnitPath *path = m_list.m_next; path != &m_list; path = path->m_next)
        RESULT_CHECK(path->save(outfile));

    RESULT_CHECK(saveUnitGroups(outfile));
    if (mpSave)
        RESULT_CHECK(CommHandler::s_instance->m_chatGroups.saveChatGroup(outfile));
    return Result();
}

// 0x736f50
// "Saving game" in the Definitive Edition. The stream writes through the
// compressor (mode 0). A recording's file then has the command log started
// on it; when that fails, a game of the options' kind 1 is ended (Game's
// update reads g_recordingFailed) and the log stopped.
// 0.933 (the file as a one-element array, which /GS
// puts in the frame's top word where the executable keeps it, lever s for
// a class): the calls, their arguments, the tests and the stores match in
// order; the executable stores the stream's mode twice. The file declared
// first, or the save's check written out (lever ss): 0.849 and 0.758.
// 0.950 with the array initialised (lever ba).
// 0.968 with the array cleared again (lever dr: the executable
// stores its null twice; the assignment's test of the old, null, pointer
// runs the same).
Result BaseWorld::saveGame(const ref_ptr<SaveGameFileInfo> &file)
{
    g_readVersion = 12.5f;
    int saveFileType = file.pointer->getSaveGameExtension()->getSaveFileType();
    ref_ptr<RgeFile> rgeFile[1] = {NULL};
    rgeFile[0] = NULL;
    RESULT_CHECK(file.pointer->openForWriting(rgeFile));
    RgeStream rgeStream(rgeFile[0], 0);
    RESULT_CHECK(save(&rgeStream, saveFileType == 1));
    rgeFile[0].pointer->close();
    if (saveFileType == 2) {
        m_comm->m_commandLog.init();
        if (m_comm->m_commandLog.startRecord(file.pointer->m_path) == 0) {
            if (getGameOptions()->mMultiPlayerKind == 1)
                g_recordingFailed = 1;
            m_comm->m_commandLog.stopRecord();
            return Result("", 0, "Comm handler reported an error starting logging ");
        }
    }
    return Result();
}

// 0x737280
// 0.965: the groups walked by a `while` with the
// step at its end, where a `for` made this build expand Result's
// destructor (0x42bab0) the executable calls on the group's failed save.
// The groups of units: their count and the counter of their numbers, then
// each group of the list (from the head's next) in turn.
Result BaseWorld::saveUnitGroups(Stream *file)
{
    RESULT_CHECK(file->Write(&m_unitGroupCount, 4));
    RESULT_CHECK(file->Write(&m_unitGroupCounter, 4));
    BUnitGroup *group = m_unitGroups->m_next;
    while (group != m_unitGroups) {
        RESULT_CHECK(group->save(file));
        group = group->m_next;
    }
    return Result("", 0);
}

// 0x737500
Result BaseWorld::writeChapter(const ref_ptr<RgeFile> &file)
{
    int pos = 0;
    RESULT_CHECK(file.pointer->writeUncompressed(&pos, 4));
    RESULT_CHECK(file.pointer->writeUncompressed(&pos, 4));
    RgeStream stream(file, 0);
    SaveGameFileHeader header;
    {
        ref_ptr<GameOptions> options = getGameOptions();
        header.m_gameOptions = options;
    }
    RESULT_CHECK(header.write(&stream));
    g_readVersion = header.m_saveVersion;
    RESULT_CHECK(save(&stream, 0));
    return Result("", 0);
}

// 0x7379b0
void BaseWorld::passAITurn()
{
    if (g_nullWorldPlayerIndex.m_value == m_aiTurnPlayer)
        m_aiTurnPlayer = 0;
    unsigned int count = m_players.size();
    for (unsigned int i = 1; i < count; i++) {
        WorldPlayer *player = m_players[(m_aiTurnPlayer + i) % count].get();
        if (player->isComputer()) {
            m_aiTurnPlayer = player->m_index;
            return;
        }
    }
}

// 0x737850
Result BaseWorld::scenario_make_map(Stream *infile, WorldPlayerIndexIncludingGaia numPlayers)
{
    RESULT_CHECK(m_map->scenario_load(infile, NULL, numPlayers));
    return Result();
}

// 0x737a40
void BaseWorld::setSpeed(float value)
{
    m_gameSpeed = value;
}

// 0x737a60
// 0.927 with the logged values passed as temporaries (`+time`): a
// named local's address given to the log makes this build add a frame cookie
// or slot the executable does not have. This build keeps the file's name in
// a register across the test; the executable reads it from its argument
// again.
void BaseWorld::setWorldTime(unsigned int time, const char *file, int line)
{
    m_worldTime = time;
    if (g_syncLogger->FUN_0076bc60(0x14))
        g_syncLogger->FUN_0053d540(file, line, 0x14, "setWorldTime: %d", +time);
}

// 0x737aa0
void BaseWorld::setFogOfWar(bool on)
{
    if (m_map != NULL)
        m_map->set_map_fog(on);
}

// 0x737ac0
void BaseWorld::setMapVisible(bool visible)
{
    if (m_map != NULL)
        m_map->set_map_visible(visible);
}

// 0x737ae0
void BaseWorld::resetPlayerColors()
{
    for (std::shared_ptr<WorldPlayer> worldPlayer : m_players)
        worldPlayer->resetColor();
}

// 0x737ba0
// 0.881 (the count and the scenario passed as small
// classes by value, baseworld.h): the calls, the shuffle's draws (the standard library's, inlined)
// and the stores follow the executable's in order; only the frame's slots
// differ (it keeps the list's start in the slot the place returned then
// takes). 0.948 with the returned place named before it is stored
// (the executable's top frame word, where the call returns it).
void BaseWorld::shuffleScenarioPlayerIndexes(ScenarioPlayerIndexNoGaia count,
                                             std::reference_wrapper<TribeScenario> scenario)
{
    applyScenarioPlayerIndexes();
    m_scenarioPlayerIndexes.resize(m_players.size());
    std::vector<ScenarioPlayerIndexNoGaia> order(count.raw());
    unsigned int index = 0;
    for (std::vector<ScenarioPlayerIndexNoGaia>::iterator it = order.begin(); it != order.end(); ++it)
        *it = ScenarioPlayerIndexNoGaia(index++);
    std::random_shuffle(order.begin(), order.end());
    for (unsigned int i = 1; i < m_players.size(); i++) {
        std::shared_ptr<WorldPlayer> player = m_players[i];
        ScenarioPlayerIndexNoGaia index = player->getScenarioPlayerIndex();
        m_scenarioPlayerIndexes[i] = index;
        player->setScenarioPlayerIndex(order[i - 1]);
    }
}

// 0x737e30
// Ifflip on the kinds' else-if chain: 0.888, the
// first kind tested `!(flags & 7)` (order 0.828).
// 0.829 (the terrain's name through the expanded
// LocalizedString::GetText, and the logged values as temporaries,
// `+i`, `+name`, `+kinds`): the reads, loops, tests and log calls follow
// the executable's (the
// data file's layout is checked against empires2_x2_p1.dat: 23
// restrictions, 100 terrains); the frame differs, and the executable keeps
// a flag word for the result it returns from each exit, and merges the
// kinds' `|= 1` with an `|= 0` of its own (a ternary or a helper returning
// the kind both score lower). One `place` for both tables' loops,
// declared at the top (0.854); the frame is still 4 bytes larger
// (the executable shares the place's slot with a later index); lever dd
// does not apply (both copy the 16-byte graphic with one movups).
// 0.864 with the graphics' check written out (lever ss). The flag
// word is already this build's too (the executable's -0x74, set where each
// failure's result is copied out); lever ah does not apply: a lambda around
// the first read (0.864) or the whole body (0.081) stays a call of its own,
// which the executable does not have; the count as a one-element array
// (lever ag) changes nothing.
// 0.887 with the graphics' loop as a while (lever cb, loopwhile).
// The count of the restrictions and of the terrains (shorts), the two
// tables of the restrictions' places the data file kept (read and dropped),
// then for each restriction each terrain's accessibility and its passing
// graphics. Each restriction's kinds of ground are those of the terrains it
// can use, logged by name.
Result BaseWorld::readTerrainRestrictions(Stream *stream)
{
    int restrictionCount = 0;
    int place;
    RESULT_CHECK(stream->Read(&restrictionCount, 2));
    RESULT_CHECK(stream->Read(&m_terrainCount, 2));
    if ((short)restrictionCount > 0 && (short)m_terrainCount > 0) {
        m_terrainRestrictions.resize((short)restrictionCount);
        m_terrainPassGraphics.resize((short)restrictionCount);
        for (short i = 0; i < (short)restrictionCount; i++) {
            place = 0;
            RESULT_CHECK(stream->Read(&place, 4));
        }
        for (int i = 0; i < (short)restrictionCount; i++) {
            place = 0;
            RESULT_CHECK(stream->Read(&place, 4));
        }
        for (int i = 0; i < (short)restrictionCount; i++) {
            m_terrainRestrictions[i].resize((short)m_terrainCount);
            for (int j = 0; j < (short)m_terrainCount; j++)
                RESULT_CHECK(m_terrainRestrictions[i][j].read(stream));
            m_terrainPassGraphics[i].resize((short)m_terrainCount);
            int j = 0;
            while (j < (short)m_terrainCount) {
                TerrainPassGraphic graphic;
                Result checked = (stream->Read(&graphic, 16));
                if (checked.failure)
                    return checked;
                checked.inspected = true;
                m_terrainPassGraphics[i][j] = graphic;
                j++;
            }
        }
        if (g_syncLogger->FUN_0076bc60(0))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 0, "Terrain Restriction IDs:"); // :718
        m_terrainRestrictionKinds.resize(m_terrainRestrictions.size());
        for (int i = 0; (unsigned int)i < m_terrainRestrictions.size(); i++) {
            int kinds = 0;
            std::vector<TerrainAccessibility> &accessibility = m_terrainRestrictions[i];
            for (unsigned int j = 0; j < accessibility.size(); j++) {
                if (accessibility[j].m_value > 0.0f) {
                    int flags = g_terrains[(unsigned char)j].pointer->m_flags;
                    if (flags != 0) {
                        if (!(flags & 7)) {
                            if (flags & 0x18)
                                kinds |= 2;
                            else if (flags & 0x20)
                                kinds |= 4;
                        } else {
                            kinds |= 1;
                        }
                    }
                }
            }
            m_terrainRestrictionKinds[i] = kinds;
            if (g_syncLogger->FUN_0076bc60(0)) {
                const char *name = localizedText(g_terrains[(unsigned char)i].pointer->m_name);
                g_syncLogger->FUN_00729070(__FILE__, __LINE__, 0, "    [%d]%s=%d", +i, +name, +kinds); // :751
            }
        }
    }
    return Result("", 0);
}

// 0x7385e0
void BaseWorld::stopSounds()
{
    for (const ref_ptr<RefCounted> &sound : m_sounds)
        static_cast<RGE_Sound *>(sound.pointer)->stop();
}

// 0x738610
void BaseWorld::applyScenarioPlayerIndexes()
{
    for (unsigned int i = 1; i < m_players.size(); i++) {
        if (i < m_scenarioPlayerIndexes.size()) {
            std::shared_ptr<WorldPlayer> player = m_players[i];
            player->setScenarioPlayerIndex(m_scenarioPlayerIndexes[i]);
        }
    }
    m_scenarioPlayerIndexes.clear();
}

// 0x738720, 0x72a6e0 (lambda)
// In tools/greedy/ehstates.py --summary: 20 states each, none diverge; 7 executable slots split
// (slotmap.py); the first divergence is a frame slot, not a state: the
// frame's sharing, as noted below.
// The world's turn. The comm handler's cycle gives the milliseconds of the
// turn (-1: the time that has passed, 100 at most; 0: no turn); the world's
// time moves on by them at the game's speed (not while the game is held,
// unless the cycle gave them). A recording writes the time and where the
// view is; a replay reads the time back, and the view the recorded player
// had. Then each player's turn in order (the groups of units it owns, its
// slot 26), with the gates of the players that let it through (its own,
// an ally's both ways) opened for its pathing meanwhile; the players' lists,
// with the random numbers kept as they were; the turn's random number; the
// AI log (with the option that keeps it, every thirty seconds); the chat
// lines a recording keeps ("@#"), and those a replay shows.
// The executable's call of the view player at 0x738f8d is the inline's copy
// kept out of line (0x6866b0, getViewPlayer in baseworld.h); the other two
// are expanded.
// TODO(decomp): around the players' turns the executable has two __asm
// blocks: the first saves the x87 control word (fclex, fstcw) and sets its
// precision to 64 bits and its rounding to the nearest (and 0xf0ff, or
// 0x300, fldcw), the second puts it back (fclex, fldcw). The browser has no
// x87 and cannot compile them; they are not written (the game's arithmetic
// is SSE's).
// 0.883: the executable clears the replay's chat text with an inline rep
// stosd; the byte loop that gives it here (tried) moves the frame's
// slots and scores 0.870, so the memset call stays. The rest of the gap is
// frame slots and the x87 multiplications' spill slot, layout only.
// Ifflip on an else-if chain: the replay's view record tested
// `!= 1` first (order 0.838).
// The time scale is rounded to a float before the turn's length is
// scaled (a float local, lever bn: the executable's fstp, then mulss).
// The players' count is tested `size() <= 0` (lever dk: the
// executable's sar/test).
// Order 0.848 with the AI log's first-time flag and the
// won/lost line a call per branch (the executable's push per branch
// before one call, lever u).
// The players' turn loop bound is read once (lever
// el; no player is added or removed during a turn).
// 0.897 with the AI log's minutes declared at the top
// of its block (declup2; constant-initialised, no earlier use in the block).
int BaseWorld::update(int status)
{
    Result units = checkUnits();
    if (!units) {
        g_screenStack->getTop()->popupOKDialog(units.description().c_str(), "DLC Notice",
                                               [this] { m_gameState = 1; });
        m_invalidUnits.clear();
        m_unknownUnitIds.clear();
        return m_gameState;
    }

    int startTime = m_worldTime;
    float timeScale;
    timeScale = getTimeScale();
    m_aiTimeLeft = (unsigned int)(timeScale * (float)(unsigned int)m_aiTimePerTurn);
    unsigned int before = TimeSystem::GetMilliseconds();
    unsigned int cycle = m_commands->m_comm->doInGameCycle();
    g_game->addTiming(0xe, TimeSystem::GetMilliseconds() - before);
    if ((cycle == 0 && s_fixedCycleOn == 0) || m_players.size() <= 0) {
        m_worldTimeDelta = 0;
        return m_gameState;
    }
    if (g_syncLogger->FUN_0076bc60(0x14))
        g_syncLogger->FUN_0053d540(__FILE__, 2923, 0x14, "doCycleTime: %d", cycle);
    DAT_00af46e8 = 0;

    // The clock.
    unsigned int now = TimeSystem::GetMilliseconds();
    unsigned int cycleTime = s_fixedCycleOn != 0 ? s_fixedCycleTime : cycle;
    unsigned int step = cycleTime;
    if (cycleTime == 0xffffffff) {
        step = m_oldTime != 0 ? now - m_oldTime : 0;
        if (step > 100)
            step = 100;
    }
    m_oldTime = now;
    m_oldWorldTime = m_worldTime;
    // x87: the time scale's product and the step's rounded once (fmuls,
    // fstps), then converted (x87.h).
    if (PauseRequest::isGameHeld()) {
        if (cycleTime != 0xffffffff)
            advanceWorldTime((unsigned int)(float)(getTimeScale() * (float)step), __FILE__, 2984);
    } else {
        advanceWorldTime((unsigned int)(float)(getTimeScale() * (float)step), __FILE__, 2989);
    }
    g_fpsControl->getSecondsSinceTick();

    // A chapter of the recording every ten minutes, with the option.
    if (s_replayAutoChapterSave.m_set && g_commHandler->m_commandLog.m_recording
        && (unsigned int)(m_worldTime - m_lastChapterTime) > 600000) {
        g_game->world.get()->m_commands->commandChapter();
        m_lastChapterTime = m_worldTime;
    }

    // Recording: the time passed, and where the view is.
    if (m_comm->m_commandLog.m_recording) {
        if (m_comm->m_commandLog.recordTurn(m_worldTime - m_oldWorldTime, m_worldTime) != 1) {
            if (getGameOptions()->mMultiPlayerKind == 1) {
                g_recordingFailed = 1;
            } else {
                ScreenPanel *top = g_screenStack->getTop();
                if (top != NULL)
                    top->popupOKDialog(localizedText(0x2333), NULL, std::function<void()>());
            }
            m_comm->m_commandLog.stopRecord();
        }
        WorldPlayer *viewer = getViewPlayer();
        status = m_comm->m_commandLog.recordView(viewer->m_viewX, viewer->m_viewY, WorldPlayerIndexIncludingGaia(m_localPlayerIndex));
        if (status != 1) {
            if (getGameOptions()->mMultiPlayerKind == 1) {
                g_recordingFailed = 1;
                m_comm->m_commandLog.stopRecord();
            } else {
                ScreenPanel *top = g_screenStack->getTop();
                if (top != NULL)
                    top->popupOKDialog(localizedText(0x2333), NULL, std::function<void()>());
                m_comm->m_commandLog.stopRecord();
            }
        }
    }

    // Replaying: the time comes from the record, and the view follows it.
    if (m_comm->m_commandLog.m_replaying) {
        m_oldWorldTime = startTime;
        setWorldTime(startTime + m_comm->m_commandLog.m_lastElapsed, __FILE__, 3056);
        if (status != 1) {
            if (status == 3) {
                ScreenPanel *top = g_screenStack->getTop();
                if (top != NULL) {
                    char message[500];
                    formatMessage(message, "%s - worldtime: %ld", g_game->getStringText(0x2335),
                                  (unsigned int)m_worldTime);
                    top->popupOKDialog(message, NULL, std::function<void()>());
                }
                m_comm->m_commandLog.stopReplay();
                return 4;
            }
            if (status == 2) {
                ScreenPanel *top = g_screenStack->getTop();
                if (top != NULL) {
                    char message[500];
                    formatMessage(message, "%s - worldtime: %ld", g_game->getStringText(0x2336),
                                  (unsigned int)m_worldTime);
                    top->popupOKDialog(message, NULL, std::function<void()>());
                }
                m_comm->m_commandLog.stopReplay();
                return 4;
            }
            if (status == 0) {
                m_comm->m_commandLog.stopReplay();
                return 4;
            }
            if (status != 4) {
                ScreenPanel *top = g_screenStack->getTop();
                if (top != NULL)
                    top->popupOKDialog(localizedText(0x2334), NULL, std::function<void()>());
                m_comm->m_commandLog.stopReplay();
                return 4;
            }
        }
        m_commands->followCommand(-1, -1, -1.0f, -1.0f);
        float x;
        float y;
        int unk;
        int record = m_comm->m_commandLog.getView(&x, &y, &unk);
        if (record != 1) {
            if (record == 2) {
                ScreenPanel *top = g_screenStack->getTop();
                if (top != NULL) {
                    char message[500];
                    formatMessage(message, "%s - worldtime: %ld", g_game->getStringText(0x2336),
                                  (unsigned int)m_worldTime);
                    top->popupOKDialog(message, NULL, std::function<void()>());
                }
                m_comm->m_commandLog.stopReplay();
                return 4;
            } else if (record == 0) {
                m_comm->m_commandLog.stopReplay();
                return 4;
            }
        } else {
            if (m_comm->m_commandLog.m_viewLock != 0 && m_localPlayerIndex == m_comm->m_commandLog.m_recordedPlayerIndex)
                getViewPlayer()->setViewPosition(x, y, 1);
        }
    }

    m_worldTimeDelta = m_worldTime - m_oldWorldTime;
    if (g_outOfSync != 0 && m_worldTimeDelta != 0) {
        String name("aoeworld-at-%08d.txt", (unsigned int)m_worldTime);
        writeWorldDump(name.cString());
    }
    if (g_syncLogger->unk_0x44 > 0)
        g_syncLogger->FUN_0076dca0(1, "baseworld update", __FILE__, 3159);
    debug_srand(__FILE__, 3161, m_randomNumber);
    if (g_syncLogger->FUN_0076bc60(3))
        g_syncLogger->FUN_0053cfe0(__FILE__, 3198, 3, "pturn=%d", unk_0x100[0]);
    m_particleSystem->update();

    // Where the sounds are heard from, how far one carries on this map at
    // this size of the screen, and the turn in seconds.
    m_soundListenerX = getViewPlayer()->m_viewX;
    m_soundListenerY = getViewPlayer()->m_viewY;
    ui::Position size = g_game->draw_system->getSize();
    m_soundPanScale = (float)m_map->m_tileHalfWidth * 2000.0f / (float)size.x;
    m_worldTimeDeltaSeconds = (float)(unsigned int)m_worldTimeDelta / 1000.0f;
    m_commands->executeReceived();
    g_worldTurnCount++;
    mergeUnitGroups();

    // The players whose gates are open for the player whose turn it is.
    int gatesOpen[9] = {};
    for (unsigned int index = 0, indexCount = m_players.size(); index < indexCount; index++) {
        if (g_syncLogger->FUN_0076bc60(3))
            g_syncLogger->FUN_0056b100(__FILE__, 3255, 3, "UpdatePlayer=%d", (unsigned long)index);
        unk_0x100[index + 1] += m_worldTimeDelta;
        m_commands->clearAIOrders();
        WorldPlayer *player = m_players[index].get();
        if (player->m_index != 0) {
            for (unsigned int other = 1; other < m_players.size(); other++) {
                if (gatesOpen[other] == 0
                    && (index == other
                        || (m_players[index]->isAlly(WorldPlayerIndexIncludingGaia(other))
                            && m_players[other]->isAlly(WorldPlayerIndexIncludingGaia(index))))) {
                    m_players[other]->openGatesForPathing(WorldPlayerIndexIncludingGaia(index));
                    gatesOpen[other] = 1;
                }
            }
        }

        // The groups of units the player owns.
        for (BUnitGroup *group = m_unitGroups->m_next; group != m_unitGroups;) {
            BUnitGroup *next = group->m_next;
            if (group->m_owner == (int)index) {
                if (group->update() == 0) {
                    m_unitGroupCount--;
                    group->m_next->m_previous = group->m_previous;
                    group->m_previous->m_next = group->m_next;
                    delete group;
                } else {
                    group->finishStep();
                }
            }
            group = next;
        }

        m_players[index]->update();

        if (player->m_index != 0) {
            for (unsigned int other = 1; other < m_players.size(); other++) {
                if (gatesOpen[other] != 0
                    && (index == m_players.size() - 1
                        || !m_players[index + 1]->isAlly(WorldPlayerIndexIncludingGaia(other))
                        || !m_players[other]->isAlly(WorldPlayerIndexIncludingGaia(index + 1)))) {
                    m_players[other]->closeGatesForPathing(WorldPlayerIndexIncludingGaia(index));
                    gatesOpen[other] = 0;
                }
            }
        }
        m_commands->flushAIOrders();
        m_players[index]->m_exploredTiles.clear();
    }

    for (unsigned int index = 0; index < m_players.size(); index++) {
        if (m_players[index] != nullptr)
            m_players[index]->m_buildingVisibility->update();
    }
    // What follows draws no random numbers that count: the generator is put
    // back afterwards.
    int seed = debug_rand(__FILE__, 3356);
    for (unsigned int index = 0; index < m_players.size(); index++) {
        if (m_players[index] != nullptr)
            m_players[index]->m_dopplegangerObjects->updateObjects();
    }
    for (unsigned int index = 0; index < m_players.size(); index++) {
        if (m_players[index] != nullptr)
            m_players[index]->m_buildingTiles->update();
    }
    debug_srand(__FILE__, 3383, seed);

    unk_0x100[unk_0x100[0] + 1] = 0;
    unk_0x100[0]++;
    if (unk_0x100[0] >= (int)m_players.size())
        unk_0x100[0] = 0;
    checkGameOver();
    m_randomNumber = debug_rand(__FILE__, 3422);
    g_syncLogger->FUN_0076dca0(0, "baseworld update", __FILE__, 3423);
    m_commands->m_comm->setTurnRandomNumber(m_randomNumber);

    // The AI log: every thirty seconds of the world's time.
    if (s_aiLogOn == 1 && m_gameState != 1) {
        if ((unsigned int)(m_worldTime - s_aiLogTime) > 30000 || s_aiLogTime == 0) {
            long minutes = 0;
            if (g_aiStatusLog == NULL) {
                PlayerProfiles *profiles = g_playerProfileManager->m_profiles.pointer;
                char path[256];
                formatText(path, "AILog\\%s.log", profiles->m_profiles[profiles->m_current].pointer->m_name);
                g_aiStatusLog = openLogFile(path, "a");
                if (g_aiStatusLog == NULL)
                    return m_gameState;
            }
            long seconds = (unsigned int)m_worldTime / 1000;
            long hours = 0;
            if (seconds > 59) {
                minutes = seconds / 60;
                seconds -= minutes * 60;
                if (minutes > 59) {
                    hours = minutes / 60;
                    minutes -= hours * 60;
                }
            }
            if (s_aiLogTime == 0)
                writeAILog(g_aiStatusLog, 1);
            else
                fprintf(g_aiStatusLog, "\nStatus Log at GameTime %02ld:%02ld:%02ld:\n", hours, minutes, seconds);
            for (unsigned int index = 1; index < m_players.size(); index++) {
                if (m_players[index] != nullptr)
                    s_aiLogTime == 0 ? m_players[index]->writeAILog(g_aiStatusLog, 1) : m_players[index]->writeAILog(g_aiStatusLog, 0);
            }
            s_aiLogTime = m_worldTime + 1;
        }
    }
    if (m_gameState == 1 && s_aiLogOn == 1 && g_aiStatusLog != NULL) {
        fprintf(g_aiStatusLog, "GAME OVER!\n");
        for (unsigned int index = 1; index < m_players.size(); index++) {
            if (m_players[index] != nullptr)
                if (m_players[index]->m_gameStatus == 1)
                    fprintf(g_aiStatusLog, "  Player #%d Won.\n", index);
                else
                    fprintf(g_aiStatusLog, "  Player #%d Lost.\n", index);
        }
        fclose(g_aiStatusLog);
        g_aiStatusLog = NULL;
    }

    // The chat: a recording keeps the new lines that start "@#"; a replay
    // shows the lines it reads.
    if (m_comm->m_commandLog.m_recording) {
        int last = g_chat->GetLineCount();
        if (last != g_lastRecordedChatLine) {
            if (last < g_lastRecordedChatLine) {
                // The numbers have started again from 0.
                for (int line = g_lastRecordedChatLine + 1; line <= g_chat->GetMaxLines(); line++) {
                    char *text = g_chat->GetLine(line);
                    if (text != NULL && text[0] == '@' && text[1] == '#')
                        m_comm->m_commandLog.recordChat(text, -1);
                }
                g_lastRecordedChatLine = -1;
            }
            for (int line = g_lastRecordedChatLine + 1; line <= last; line++) {
                char *text = g_chat->GetLine(line);
                if (text != NULL && text[0] == '@' && text[1] == '#')
                    m_comm->m_commandLog.recordChat(text, -1);
            }
            g_lastRecordedChatLine = last;
        }
        return m_gameState;
    }
    if (m_comm->m_commandLog.m_replaying) {
        for (;;) {
            CommPlayerIndexIncludingGaia from = g_nullCommPlayerIndexIncludingGaia;
            memset(s_replayChatText, 0, sizeof(s_replayChatText));
            int record = m_comm->m_commandLog.getChat(s_replayChatText, &from);
            if (record == 1) {
                g_chat->addMessage(NULL, s_replayChatText, from, 0, 1, 0);
                continue;
            }
            if (record == 4)
                return m_gameState;
            if (record == 2) {
                ScreenPanel *top = g_screenStack->getTop();
                if (top != NULL) {
                    char message[500];
                    formatText(message, "%s - worldtime: %ld", g_game->getStringText(0x2336), (unsigned int)m_worldTime);
                    top->popupOKDialog(message, NULL, std::function<void()>());
                }
                break;
            }
            if (record == 0)
                break;
        }
        m_comm->m_commandLog.stopReplay();
        return 4;
    }
    return m_gameState;
}

// 0x739b30
// Exact with the last unit held in a one-element array (lever ag,
// arr3). Without it, 0.925: registers and frame slots only (the executable keeps the other
// group in its frame and the last unit in a register, this build the
// reverse); the calls, their arguments, the tests and the stores are the
// same, in order. Like the executable, this build calls String's
// formatting constructor out of line for the first message and expands it
// for the second.
void BaseWorld::mergeUnitGroups()
{
    for (BUnitGroup *group = m_unitGroups->m_next; group != m_unitGroups; group = group->m_next) {
        if (group->m_isInFormation != 0 || group->m_unitCount <= 0)
            continue;
        int *numbers = group->m_differentiatorGroups;
        for (int i = 0; i < group->m_differentiatorGroupCount; i++) {
            int number = numbers[i];
            if (number == -1 || number == group->m_number)
                continue;
            BUnitGroup *other = getUnitGroup(number);
            if (other == NULL || other->m_isInFormation == 1) {
                group->removeMergeGroup(number);
                continue;
            }
            if (m_players[group->m_owner]->m_breakAutoFormationsBySpeed == 1) {
                float difference = (float)fabs(group->m_maxVelocityForward - other->m_maxVelocityForward);
                if (difference > g_groupSpeedTolerance)
                    continue;
            }
            Vector3 offset = *(Vector3 *)group->getPosition() - *(Vector3 *)other->getPosition();
            offset.y = 0.0f;
            float distance = (float)sqrt(offset.x * offset.x + offset.y * offset.y + offset.z * offset.z);
            if (!(distance < 3.0f))
                continue;
            if (group->m_unitCount + other->m_unitCount <= 60) {
                int last[1] = {-1};
                while (other->m_unitCount > 0) {
                    int unit = other->m_units[0];
                    group->addUnit(unit, -1, false);
                    if (unit == last[0] && last[0] != -1) {
                        String message("*** Infinite loop created by %s! Breaking out 'gracefully'. Can that "
                                       "player repro his drag selection --> order steps",
                                       m_players[group->m_owner]->getName(0).cString());
                        g_log->log(__FILEW__, __LINE__, "Main", true, message.cString()); // :5738
                        break;
                    }
                    last[0] = unit;
                }
                group->chooseFormation();
            } else {
                String message("*** Infinite loop created by %s averted by new code preventing merging two groups "
                               "that exceed max group size of 60. Can that player repro his drag selection --> "
                               "order steps",
                               m_players[group->m_owner]->getName(0).cString());
                g_log->log(__FILEW__, __LINE__, "Main", true, message.cString()); // :5751
            }
        }
    }
}

// 0x739e90
// 0.929 (the player's kind volatile, which keeps it
// in the frame byte the executable stores and tests; a one-byte array
// does not): the stores, tests and calls follow the executable's in order;
// the executable indexes the sight table (+0xa0) by the player's number
// where this build steps a pointer (layout only).
void BaseWorld::updatePlayerVisibility()
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        m_players[i]->m_exploredBits = 0;
        m_players[i]->m_visibleBits = 0;
        m_players[i]->m_indirectSightBits = 0;
        for (int k = 0; k < 9; k++)
            m_players[i]->m_indirectSightVia[k] = 0;
        WorldPlayer *player = m_players[i].get();
        for (unsigned int j = 0; j < 9; j++) {
            if (i == j) {
                player->m_sharesSight[j] = 1;
                m_players[i]->m_visibleBits = (1 << i) | 0x400;
                m_players[i]->m_exploredBits = (1 << (i + 16)) | 0x4000000;
                volatile unsigned char kind = m_players[i]->m_gameStatus;
                if (kind == 2 || kind == 1) {
                    m_players[i]->m_visibleBits |= 0x1000;
                    m_players[i]->m_exploredBits |= 0x10000000;
                }
            } else {
                player->m_sharesSight[j] = 0;
            }
        }
    }
    for (unsigned int i = 1; i < m_players.size(); i++) {
        if (m_players[i]->m_alliedLOSEnable == 1) {
            for (unsigned int j = 1; j < m_players.size(); j++) {
                if (j != i && m_players[i]->m_relations[j] == 0 && m_players[j]->m_relations[i] == 0) {
                    m_players[i]->m_sharesSight[j] = 1;
                    m_players[i]->m_visibleBits |= 1 << j;
                    m_players[i]->m_exploredBits |= 1 << (j + 16);
                }
            }
        }
        if (m_players[i]->m_attributes[183] != 0.0f) {
            for (unsigned int j = 1; j < m_players.size(); j++) {
                m_players[i]->m_visibleBits |= 1 << j;
                m_players[i]->m_exploredBits |= 1 << (j + 16);
            }
        }
        if (m_players[i]->m_attributeCount > 0xd1 && m_players[i]->m_attributes[209] > 0.0f) {
            for (unsigned int j = 1; j < m_players.size(); j++) {
                WorldPlayer *player = m_players[i].get();
                if (player->m_relations[j] == 0 && m_players[j]->m_relations[i] == 0)
                    continue;
                if (player->m_tcFlared.at(j))
                    continue;
                for (int n = 0; n < m_players[j]->m_objects->m_count;) {
                    RGE_Static_Object *centre = m_players[j]->m_objects->findNth(0x6d, ++n);
                    if (centre == NULL)
                        break;
                    m_players[i]->createObject(0x2b9, centre->m_x, centre->m_y, centre->m_z, 0);
                    m_players[i]->m_tcFlared.at(j) = true;
                }
            }
        }
    }
    for (unsigned int i = 0; i < m_players.size(); i++) {
        for (unsigned int j = 1; j < m_players.size(); j++) {
            if (j == i || m_players[i]->m_sharesSight[j] != 0)
                continue;
            for (unsigned int k = 1; k < m_players.size(); k++) {
                if (m_players[i]->m_sharesSight[k] == 0 && m_players[k]->m_sharesSight[j] == 1
                    && m_players[k]->m_sharesSight[i] == 1) {
                    m_players[i]->m_indirectSightBits |= 1 << j;
                    m_players[i]->m_indirectSightVia[j] |= 1 << k;
                }
            }
        }
    }
    RGE_Diamond_Map *map = (RGE_Diamond_Map *)g_game->getMapView();
    if (map != NULL)
        map->redrawAll();
}

// 0x73a4b0
void BaseWorld::spendAITime(unsigned int time)
{
    if ((unsigned int)m_aiTimeLeft < time)
        m_aiTimeLeft = 0;
    else
        m_aiTimeLeft -= time;
}

// 0x73a4e0
void BaseWorld::recordInvalidUnit(int masterId)
{
    if (m_allowedUnits.size() == 0) {
        ref_ptr<const DlcOptions> options = getGameOptions()->mrefDlcOptions;
        m_allowedUnits = options.pointer->getUnits();
    }
    std::vector<ref_ptr<DlcPackageUnit>>::iterator allowed =
        std::lower_bound(m_allowedUnits.begin(), m_allowedUnits.end(), masterId,
                         [](const ref_ptr<DlcPackageUnit> &unit, int id) { return unit.pointer->m_unit->m_id < id; });
    if (allowed != m_allowedUnits.end() && masterId == allowed->pointer->m_unit->m_id)
        return;
    std::vector<ref_ptr<DlcPackage>> packages =
        const_cast<GameDataSet *>(m_dlcOptions.pointer->m_dataSet.pointer)->GetPackages(1);
    for (const ref_ptr<DlcPackage> &package : packages) {
        for (DlcPackageUnit *unit = package.pointer->m_units.GetFirst(); unit != NULL;
             unit = package.pointer->m_units.GetNext(unit)) {
            if (unit->m_unit->m_id == masterId) {
                m_invalidUnits.insert(ref_ptr<DlcPackageUnit>(unit));
                return;
            }
        }
    }
    m_unknownUnitIds.push_back(masterId);
}
