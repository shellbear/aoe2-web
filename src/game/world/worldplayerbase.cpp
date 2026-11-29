// worldplayerbase.cpp: see worldplayerbase.h.
//
// Written: the constructor and the destructor, the lists' constructor and
// destructor, the civilization, the view and the selection's setters, and
// the small functions the world's new game calls, the effects' commands on
// the player (slots 32 to 34 and 36, 0x750590), an attribute set (slot 24),
// what it sees of the map made anew (0x751360), the relations (0x755130) and the
// victory conditions (slot 75), and the reading of a saved player (its
// stream constructor 0x74a830, slot 23, afterLoad, the masters, the
// markers' reader 0x73a710). The file's other slots are not reconstructed
// yet.

// game/world.h first, as game/world.cpp does: game/baseworld.h includes
// Placeholders.h, which includes game/world.h before BaseWorld is complete.
#include "game/world.h"
#include "game/world/worldplayerbase.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <string>
#include <vector>

#include "game/baseworld.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/comm/commhandler/commplayer.h"
#include "game/dlc/civilization.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "map.h"
#include "tvw_main.h"
#include "m_s_obj.h"
#include "stat_obj.h"
#include "obj_list.h"
#include "tmasterobject.h"
#include "comb_obj.h"
#include "command.h"
#include "rgesound.h"
#include "victoryconditions.h"
#include "engine/serialize/streamserializer.h"
#include "libraryinstances.h"

// The executable destroys the commanding players' list (getCommPlayers) through
// the vector's _Tidy kept out of line (0x43c4c0).
LIBRARY_INSTANCE(void std::vector<CommPlayer *>::_Tidy())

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

// A read of a load: its result is the load's, and a failure ends it. A
// plain block, not do { } while (0): the compiler weighs a loop's body as
// hot and expands Result's assignment and destructor at many more reads
// than the executable, which expands them at the first few.
#define LOAD_CHECK(expression)                 \
    {                                          \
        *result = (expression);                \
        if (result->failure)                   \
            return;                            \
    }
// The same read with its failure in the else: the compiler then puts the
// failure's return out of line (tools/greedy/elsegreedy.py
// --macro=LOAD_CHECK). No site of this file gains from it.
#define LOAD_CHECK_ELSE(expression)            \
    {                                          \
        *result = (expression);                \
        if (!result->failure)                  \
            ;                                  \
        else                                   \
            return;                            \
    }


// An array read through its reader, each element in turn (the relations'
// unitDiplomacy, int[9]: the instances below; game/campaign/basescenario.cpp
// has the same template).
template <class T, unsigned int N>
Result SRead(const char *file, int line, const char *expression, Stream *stream, T (*values)[N])
{
    Result result = PassOn(StreamSerializer<T[N]>::Read(stream, values));
    return result;
}

// Defined here: the objects slot 39 hands out (0xaf4e40), as many as a
// selection holds.
RGE_Static_Object *g_foundSelectedObjects[0x3c];

// A copy byte by byte as an indexed loop (inline: the executable expands it,
// the source addressed by its distance from the target; lever ch).
static inline void copyBytesIndexed(void *to, const void *from, unsigned int size)
{
    char *target = static_cast<char *>(to);
    const char *source = static_cast<const char *>(from);
    for (unsigned int i = 0; i < size; i++)
        target[i] = source[i];
}

// 0x749fc0
// The relations' read and write (int[9], "& unitDiplomacy"), from their
// templates (above, engine/serialize/streamserializer.h).
template
Result SRead<int, 9>(const char *file, int line, const char *expression, Stream *stream, int (*values)[9]);

// 0x74a080
template
Result SWrite<int, 9>(const char *file, int line, const char *expression, Stream *stream, int (*values)[9]);

// 0x74a7c0
TileList::TileList(unsigned int capacity)
{
    m_pairs = new TileListEntry[capacity];
    char *bytes = reinterpret_cast<char *>(m_pairs);
    for (unsigned int i = 0; i < capacity * sizeof(TileListEntry); i++)
        bytes[i] = 0;
    m_capacity = capacity;
    m_count = 0;
    m_addedCount = 0;
    m_shrinkOnClear = 0;
    unk_0x10 = 0;
}

// 0x74a830
// The load of what save (0x751f80) wrote, each part between the same
// markers. Older saved games: before 11.62 no places of the view; the
// counts of objects of each master 750 (850 from 11.51, 900 from 11.65,
// 950 from 11.95, 1200 from 12.32, 1400 from 12.5); the formations' last
// from 10.81, the view's scroll from 10.51 (before it only +0x144
// cleared), the AI's settings from 11.45 (the walls' and livestock's from
// 12.2, the build help and targeting from 12.36), the name's kind from
// 12.45, the selection from 11.72. Attributes the save lacks (it had
// fewer) are made as many as the first civilization's, 0xbd and 0xbe set
// to 1 and 0xbf to 20. A flags byte with its second bit makes +0x37 and
// clears +0x36 (TODO(decomp): the save writes +0x37 * 2 | +0x36).
// LOAD_CHECK a plain block; the gap
// understood: every read, marker, version test and store
// matches the executable's in order and size. The gap is the compiler's:
// the executable expands Result's assignment and destruction at the first
// seven reads and calls them out of line (0x45bac0, 0x42bab0) from the
// second marker on, where this build expands them for longer; the frame's
// slots differ with it; the four bytes at +0x1a58 are stored with the
// initialisers there (a union here, one int for the other constructor)
// (layout only, two attempts). setCivilization's argument is a class
// built in place. 0.943, the
// selection's ids read into a one-element array (the executable keeps it
// in the frame's top word, lever s).
// Tried: lever es (LOAD_CHECK's assignment through a member
// pointer from the fifth, eighth or eleventh read): 0.943 unchanged.
WorldPlayerBase::WorldPlayerBase(Result *result, Stream *stream, BaseWorld *world, WorldPlayerIndexIncludingGaia index)
    : m_type(-1), m_nameMode(0), m_masterObjectCount(0), m_masterObjects(NULL), m_objects(NULL), m_sleepingObjects(NULL),
      m_dopplegangerObjects(NULL), m_victoryConditions(NULL), m_visibleMap(NULL), m_buildingVisibility(NULL), m_exploredTiles(0x200),
      m_mapChangedTiles(0x200), m_visibleResources(NULL), m_viewStack(NULL), m_easiestReactionPercentage(100),
      m_easierReactionPercentage(100), m_localTargetingMode(-1), m_targetingFactorScalar(100),
      m_pathingAttemptCapValue(6), m_pathingDelayCapValue(10), m_pathingAttempts(0), m_highestPopulation(0)
{
    m_taskUngroupedSoldiersFlag = 1;
    m_mayAttackWalls = false;
    m_livestockOnlyToTC = false;
    m_disableBuildHelp = false;
    m_index = index.m_value;
    m_world = world;
    m_pathingAttemptCapValue = DAT_00aad424;
    m_startX = -1;
    m_startY = -1;
    m_basePriority = 0;
    memset(m_sharesSight, 0, sizeof m_sharesSight);
    m_buildingTiles = new BuildingTileList(this, 100);
    m_buildingVisibility = new BuildingVisibilityList(this);

    LOAD_CHECK(readPlayerMarker(stream, "PlayerMarker1", 9.28f, g_writeMarker1));
    m_relations.resize(m_world->m_players.end() - m_world->m_players.begin(), 0);
    for (unsigned char &relation : m_relations)
        LOAD_CHECK(PassOn(stream->Read(&relation, 1)));
    LOAD_CHECK(SRead("", 0, "& unitDiplomacy", stream, &m_unitDiplomacy));
    LOAD_CHECK(stream->Read(&m_alliedLOSEnable, 4));
    LOAD_CHECK(stream->Read(&m_alliedVictory, 1));
    LOAD_CHECK(m_name.ReadShortLengthIncludesNullTerminator(stream));
    LOAD_CHECK(readPlayerMarker(stream, "PlayerMarker2", 9.28f, g_writeMarker2));
    LOAD_CHECK(stream->Read(&m_attributeCount, 4));
    LOAD_CHECK(readPlayerMarker(stream, "PlayerMarker3", 9.28f, g_writeMarker3));
    if (m_attributeCount > 0) {
        int capacity = m_world->m_masterPlayers[0]->m_attributeCount;
        m_attributes = static_cast<float *>(calloc((std::max)(m_attributeCount, capacity), sizeof(float)));
        LOAD_CHECK(stream->Read(m_attributes, m_attributeCount * 4));
        if (m_attributeCount <= 0xbd)
            m_attributes[0xbd] = 1.0f;
        if (m_attributeCount <= 0xbe)
            m_attributes[0xbe] = 1.0f;
        if (m_attributeCount <= 0xbf)
            m_attributes[0xbf] = 20.0f;
        if (capacity > m_attributeCount)
            m_attributeCount = capacity;
        m_highestPopulation = m_attributes[11];
    } else {
        m_attributes = NULL;
    }
    LOAD_CHECK(readPlayerMarker(stream, "PlayerMarker1", 9.28f, g_writeMarker1));
    LOAD_CHECK(stream->Read(&m_viewX, 4));
    LOAD_CHECK(stream->Read(&m_viewY, 4));
    m_viewStack = new ViewPlace[10];
    if (g_readVersion >= 11.62f) {
        LOAD_CHECK(stream->Read(&m_viewStackSize, 4));
        if (m_viewStackSize >= 1 && m_viewStackSize <= 10) {
            for (int i = 0; i < m_viewStackSize; i++) {
                LOAD_CHECK(stream->Read(&m_viewStack[i].x, 4));
                LOAD_CHECK(stream->Read(&m_viewStack[i].y, 4));
            }
        }
    } else {
        m_viewStackSize = 0;
    }
    LOAD_CHECK(stream->Read(&m_mapX, 2));
    LOAD_CHECK(stream->Read(&m_mapY, 2));
    LOAD_CHECK(stream->Read(&m_culture, 1));
    int civilizationId;
    // Read as an unsigned byte (the executable calls the <unsigned char, int>
    // instance 0x613d00; callscan).
    LOAD_CHECK(ReadWithTypeConversion<unsigned char>("", 0, "& civId", stream, &civilizationId));
    setCivilization(g_civilizations.Find(civilizationId));
    LOAD_CHECK(stream->Read(&m_gameStatus, 1));
    LOAD_CHECK(stream->Read(&m_hasResigned, 1));
    m_hasDropped = m_hasResigned >> 1 & 1;
    if (m_hasDropped)
        m_hasResigned = 0;
    LOAD_CHECK(readPlayerMarker(stream, "PlayerMarker1", 9.28f, g_writeMarker1));
    unsigned char colorId;
    LOAD_CHECK(SRead("", 0, "& colorTableId", stream, &colorId));
    setColor(colorId);
    LOAD_CHECK(readPlayerMarker(stream, "PlayerMarker1", 9.28f, g_writeMarker1));
    LOAD_CHECK(stream->Read(&m_pathingAttemptCapValue, 4));
    LOAD_CHECK(stream->Read(&m_pathingDelayCapValue, 4));
    if (g_readVersion >= 12.5f) {
        LOAD_CHECK(stream->Read(m_masterCounts, 0xaf0));
        LOAD_CHECK(stream->Read(m_classCounts, 200));
        LOAD_CHECK(stream->Read(m_finishedMasterCounts, 0xaf0));
        LOAD_CHECK(stream->Read(m_finishedClassCounts, 200));
    } else if (g_readVersion >= 12.32f) {
        LOAD_CHECK(stream->Read(m_masterCounts, 0x960));
        LOAD_CHECK(stream->Read(m_classCounts, 200));
        LOAD_CHECK(stream->Read(m_finishedMasterCounts, 0x960));
        LOAD_CHECK(stream->Read(m_finishedClassCounts, 200));
    } else if (g_readVersion >= 11.95f) {
        LOAD_CHECK(stream->Read(m_masterCounts, 0x76c));
        LOAD_CHECK(stream->Read(m_classCounts, 200));
        LOAD_CHECK(stream->Read(m_finishedMasterCounts, 0x76c));
        LOAD_CHECK(stream->Read(m_finishedClassCounts, 200));
    } else if (g_readVersion >= 11.65f) {
        LOAD_CHECK(stream->Read(m_masterCounts, 0x708));
        LOAD_CHECK(stream->Read(m_classCounts, 200));
        LOAD_CHECK(stream->Read(m_finishedMasterCounts, 0x708));
        LOAD_CHECK(stream->Read(m_finishedClassCounts, 200));
    } else if (g_readVersion >= 11.51f) {
        LOAD_CHECK(stream->Read(m_masterCounts, 0x6a4));
        LOAD_CHECK(stream->Read(m_classCounts, 200));
        LOAD_CHECK(stream->Read(m_finishedMasterCounts, 0x6a4));
        LOAD_CHECK(stream->Read(m_finishedClassCounts, 200));
    } else {
        LOAD_CHECK(stream->Read(m_masterCounts, 0x5dc));
        LOAD_CHECK(stream->Read(m_classCounts, 200));
        LOAD_CHECK(stream->Read(m_finishedMasterCounts, 0x5dc));
        LOAD_CHECK(stream->Read(m_finishedClassCounts, 200));
    }
    LOAD_CHECK(stream->Read(&m_unitCount, 2));
    LOAD_CHECK(stream->Read(&m_buildingCount, 2));
    LOAD_CHECK(stream->Read(&m_finishedUnitCount, 2));
    LOAD_CHECK(stream->Read(&m_finishedBuildingCount, 2));
    LOAD_CHECK(stream->Read(&m_lineRatio, 4));
    LOAD_CHECK(stream->Read(&m_columnRatio, 4));
    LOAD_CHECK(stream->Read(&m_minColumnDistance, 4));
    LOAD_CHECK(stream->Read(&m_columnToLineDistance, 4));
    LOAD_CHECK(stream->Read(&m_autoFormations, 4));
    LOAD_CHECK(stream->Read(&m_formationInfluenceDistance, 4));
    if (g_readVersion >= 10.81f) {
        LOAD_CHECK(stream->Read(&m_breakAutoFormationsBySpeed, 4));
    } else
        m_breakAutoFormationsBySpeed = 0;
    LOAD_CHECK(stream->Read(m_pendingDebit, 0x10));
    LOAD_CHECK(stream->Read(m_escrow, 0x10));
    LOAD_CHECK(stream->Read(m_escrowPercentage, 0x10));
    if (g_readVersion >= 10.51f) {
        LOAD_CHECK(stream->Read(&m_scrollVectorX, 4));
        LOAD_CHECK(stream->Read(&m_scrollVectorY, 4));
        LOAD_CHECK(stream->Read(&m_scrollTargetX, 4));
        LOAD_CHECK(stream->Read(&m_scrollTargetY, 4));
        LOAD_CHECK(stream->Read(&m_scrollStartX, 4));
        LOAD_CHECK(stream->Read(&m_scrollStartY, 4));
        LOAD_CHECK(stream->Read(&m_scrollTotalDistance, 4));
        LOAD_CHECK(stream->Read(&m_scrollTraveled, 4));
    } else {
        m_scrollTotalDistance = 0.0f;
    }
    if (g_readVersion >= 11.45f) {
        LOAD_CHECK(stream->Read(&m_easiestReactionPercentage, 4));
        LOAD_CHECK(stream->Read(&m_easierReactionPercentage, 4));
        LOAD_CHECK(stream->Read(&m_taskUngroupedSoldiersFlag, 1));
        if (g_readVersion >= 12.2f) {
            LOAD_CHECK(stream->Read(&m_mayAttackWalls, 1));
            LOAD_CHECK(stream->Read(&m_livestockOnlyToTC, 1));
        }
    }
    if (g_readVersion >= 12.36f) {
        LOAD_CHECK(SRead("", 0, "&disable_build_help", stream, &m_disableBuildHelp));
        LOAD_CHECK(SRead("", 0, "&local_targeting_mode", stream, &m_localTargetingMode));
        LOAD_CHECK(SRead("", 0, "&targeting_factor_scalar", stream, &m_targetingFactorScalar));
    }
    if (g_readVersion >= 12.45f)
        LOAD_CHECK(SRead("", 0, "&mNameMode", stream, &m_nameMode));
    clearSelection();
    if (g_readVersion >= 11.72f) {
        LOAD_CHECK(stream->Read(&m_selectionCount, 4));
        if (m_selectionCount > 0) {
            // Ids until afterLoad makes them objects again.
            int id[1] = {0};
            LOAD_CHECK(stream->Read(id, 4));
            m_selectedObject = reinterpret_cast<RGE_Static_Object *>(static_cast<size_t>(id[0]));
            LOAD_CHECK(stream->Read(&m_selectionAbilities, 4));
            for (int i = 0; i < m_selectionCount; i++) {
                LOAD_CHECK(stream->Read(id, 4));
                m_selection[i] = reinterpret_cast<RGE_Static_Object *>(static_cast<size_t>(id[0]));
            }
        }
    }
    LOAD_CHECK(readPlayerMarker(stream, "PlayerMarker1", 9.28f, g_writeMarker1));
    m_checksumsMade = false;
    m_stateChecksum = 0;
    m_placeChecksum = 0;
    unk_0x1a78 = 0;
}

// 0x74c420
// The player's own relation is 0 and the others' 3; its +0x7c is 1 for
// itself, 0 for Gaia and 4 for the others. Its master objects are copies of
// its civilization's, its attributes a copy of the civilization's, and its
// view starts in the middle of the map.
WorldPlayerBase::WorldPlayerBase(BaseWorld *world, const WorldPlayerSettings &settings)
    : m_world(world), m_type(settings.m_type), m_nameMode(0), m_masterObjectCount(0), m_masterObjects(NULL),
      m_objects(NULL), m_sleepingObjects(NULL), m_dopplegangerObjects(NULL), m_victoryConditions(NULL), m_exploredTiles(0x200), m_mapChangedTiles(0x200),
      m_easiestReactionPercentage(100), m_easierReactionPercentage(100), m_taskUngroupedSoldiers(1),
      m_localTargetingMode(-1), m_targetingFactorScalar(100), m_pathingAttemptCapValue(6),
      m_pathingDelayCapValue(10), m_highestPopulation(0), m_name(settings.getName()), m_index(settings.m_index)
{
    setCivilization(static_cast<Civilization *>(settings.m_civilization.pointer));
    m_pathingAttemptCapValue = DAT_00aad424;
    memset(m_sharesSight, 0, sizeof m_sharesSight);
    m_lineRatio = 2;
    m_columnRatio = 2;
    m_minColumnDistance = 10;
    m_columnToLineDistance = 3;
    m_autoFormations = DAT_00aad448;
    m_formationInfluenceDistance = 7.0f;
    m_breakAutoFormationsBySpeed = 0;
    m_startX = -1;
    m_startY = -1;
    m_basePriority = 0;
    for (int i = 0; i < 4; i++) {
        m_pendingDebit[i] = 0.0f;
        m_escrow[i] = 0.0f;
        m_escrowPercentage[i] = 0.0f;
    }
    m_scrollTotalDistance = 0.0f;
    clearSelection();

    m_relations.resize(m_world->m_players.end() - m_world->m_players.begin());
    memset(m_unitDiplomacy, 0xff, sizeof m_unitDiplomacy);
    for (short i = 0; i < m_world->m_players.end() - m_world->m_players.begin(); i++) {
        if (i == m_index)
            m_relations[i] = 0;
        else
            m_relations[i] = 3;
        if (i == m_index)
            m_unitDiplomacy[i] = 1;
        else
            m_unitDiplomacy[i] = i == 0 ? 0 : 4;
    }
    m_exploredBits = 0;
    m_visibleBits = 0;
    m_indirectSightBits = 0;
    m_alliedLOSEnable = 0;
    m_alliedVictory = false;

    m_masterObjectCount = m_masterPlayer->m_masterObjectCount;
    if (m_masterObjectCount > 0) {
        m_masterObjects = static_cast<RGE_Master_Static_Object **>(calloc(m_masterObjectCount, sizeof(RGE_Master_Static_Object *)));
        for (short i = 0; i < m_masterObjectCount; i++) {
            RGE_Master_Static_Object *master = m_masterPlayer->m_masterObjects[i];
            if (master != NULL)
                m_masterObjects[i] = master->copy();
        }
    }
    m_objects = NULL;
    m_sleepingObjects = NULL;
    m_dopplegangerObjects = NULL;
    m_victoryConditions = NULL;
    m_visibleMap = NULL;
    m_buildingTiles = new BuildingTileList(this, 100);
    m_buildingVisibility = new BuildingVisibilityList(this);

    m_attributeCount = m_masterPlayer->m_attributeCount;
    if (m_attributeCount > 0) {
        m_attributes = static_cast<float *>(calloc(m_attributeCount, sizeof(float)));
        // Copied byte by byte, as the executable does.
        copyBytesIndexed(m_attributes, m_masterPlayer->m_attributes, m_attributeCount * sizeof(float));
    } else {
        m_attributes = NULL;
    }
    m_culture = m_masterPlayer->m_culture;

    m_viewStack = new ViewPlace[10];
    m_viewStackSize = -2;
    setViewPosition((float)(m_world->m_map->m_width / 2), (float)(m_world->m_map->m_height / 2), 0);
    setMapPosition(m_world->m_map->m_width / 2, m_world->m_map->m_height / 2);
    for (int i = 0; i < 0x578; i++)
        m_masterCounts[i] = 0;
    for (int i = 0; i < 100; i++)
        m_classCounts[i] = 0;
    for (int i = 0; i < 0x578; i++)
        m_finishedMasterCounts[i] = 0;
    for (int i = 0; i < 100; i++)
        m_finishedClassCounts[i] = 0;
    m_unitCount = 0;
    m_buildingCount = 0;
    m_finishedUnitCount = 0;
    m_finishedBuildingCount = 0;
    m_gameStatus = 0;
    m_hasResigned = 0;
    m_hasDropped = 0;
    m_displayColor = NULL;
    m_color = NULL;
    m_techTreeEffectId = m_masterPlayer->m_techTreeEffectId;
    m_teamBonusEffectId = m_masterPlayer->m_teamBonusEffectId;
    m_checksumsMade = false;
    m_stateChecksum = 0;
    m_placeChecksum = 0;
    unk_0x1a78 = 0;
}

// 0x74c9b0
// The pairs are let go of with delete, not delete[], as the executable does.
TileList::~TileList()
{
    if (m_pairs != NULL)
        delete m_pairs;
}

// 0x74c9d0, 0x74cba0 (deleting)
// The places of the view are let go of with delete, not delete[], as the
// executable does.
WorldPlayerBase::~WorldPlayerBase()
{
    delete m_objects;
    delete m_sleepingObjects;
    delete m_dopplegangerObjects;
    delete m_victoryConditions;
    if (m_masterObjectCount > 0) {
        for (short i = 0; i < m_masterObjectCount; i++) {
            RGE_Master_Static_Object *master = m_masterObjects[i];
            if (master != NULL && master != reinterpret_cast<RGE_Master_Static_Object *>(1))
                delete master;
        }
        free(m_masterObjects);
        m_masterObjects = NULL;
        m_masterObjectCount = 0;
    }
    delete m_visibleMap;
    delete m_buildingTiles;
    delete m_buildingVisibility;
    delete m_visibleResources;
    if (m_viewStack != NULL)
        delete m_viewStack;
    if (m_attributeCount > 0) {
        free(m_attributes);
        m_attributeCount = 0;
    }
}

// 0x74cbd0
// TODO(decomp): the comm player's place is asked and not used.
CommPlayer *&WorldPlayerBase::getFirstCommPlayerWithPlace(CommPlayer *&player)
{
    std::vector<CommPlayer *> players = getCommPlayers();
    ScenarioPlayerIndexNoGaia place = players[0]->getScenarioPlayerIndex();
    player = players[0];
    return player;
}

// 0x74cc60
// The arrays' reader and writer, kept out of line for 0x749fc0 and 0x74a080.
template
Result StreamSerializer<int[9]>::Read(Stream *stream, int (*values)[9]);

// 0x74cdf0
template
Result StreamSerializer<int[9]>::Write(Stream *stream, int (*values)[9]);

// 0x74cf80
RGE_Static_Object **WorldPlayerBase::addObject(RGE_Static_Object *object, int alive, int doppleganger)
{
    changeObjectCount(object->m_master->m_id, 1);
    changeFinishedObjectCount(object->m_master->m_id, 1);
    RGE_Player_Object_List *list;
    if (alive)
        list = m_sleepingObjects;
    else if (doppleganger)
        list = m_dopplegangerObjects;
    else
        list = m_objects;
    RGE_Static_Object **entry = list->add(object);
    m_world->addObject(object);
    return entry;
}

// 0x74cfe0
// Attribute 11 (the population) keeps its highest; a computer's escrow of a
// resource (0 to 3) grows by its percentage of a positive amount, and never
// exceeds the resource (0 for a debt).
void WorldPlayerBase::setAttribute(short attribute, float amount, char collected)
{
    if (attribute >= 0 && attribute < m_attributeCount) {
        m_attributes[attribute] += amount;
        if (attribute == 11 && m_attributes[attribute] > m_highestPopulation)
            m_highestPopulation = m_attributes[attribute];
        if (m_type == 3 && (attribute == 0 || attribute == 1 || attribute == 2 || attribute == 3)) {
            if (amount > 0.0f && m_escrowPercentage[attribute] > 0.0f)
                m_escrow[attribute] += m_escrowPercentage[attribute] * amount;
            if (m_escrow[attribute] > m_attributes[attribute]) {
                if (m_attributes[attribute] < 0.0f)
                    m_escrow[attribute] = 0.0f;
                else
                    m_escrow[attribute] = m_attributes[attribute];
            }
        }
    }
}

// 0x74d0c0
// The pairs are copied byte by byte into the new array, as the executable
// does.
void TileList::add(int x, int y)
{
    if (m_count >= (int)m_capacity) {
        unsigned int capacity = m_capacity * 2;
        TileListEntry *pairs = new TileListEntry[capacity];
        copyBytesIndexed(pairs, m_pairs, m_capacity * sizeof(TileListEntry));
        delete[] m_pairs;
        m_pairs = pairs;
        m_capacity = capacity;
    }
    m_pairs[m_count].m_x = x;
    m_pairs[m_count].m_y = y;
    m_count++;
    m_addedCount++;
}

// 0x74d150
void WorldPlayerBase::scrollViewTo(float x, float y)
{
    m_scrollStartX = m_viewX;
    m_scrollStartY = m_viewY;
    m_scrollTargetX = x;
    if (x < 0.0f) {
        m_scrollTargetX = 0.0f;
        x = 0.0f;
    }
    if ((float)m_world->m_map->m_width <= x) {
        x = (float)m_world->m_map->m_width - 0.05f;
        m_scrollTargetX = x;
    }
    m_scrollTargetY = y;
    if (y < 0.0f) {
        m_scrollTargetY = 0.0f;
        y = 0.0f;
    }
    if ((float)m_world->m_map->m_height <= y) {
        y = (float)m_world->m_map->m_height - 0.05f;
        m_scrollTargetY = y;
    }
    y = y - m_viewY;
    x = x - m_viewX;
    m_scrollVectorY = y;
    m_scrollVectorX = x;
    m_scrollTotalDistance = (float)sqrt(y * y + x * x);
    m_scrollTraveled = 0.0f;
}

// 0x74d260
int WorldPlayerBase::canAttemptPathing(int delays)
{
    if ((m_pathingDelayCapValue == -1 || delays <= m_pathingDelayCapValue) && m_pathingAttemptCapValue != -1
        && m_pathingAttempts >= m_pathingAttemptCapValue)
        return 0;
    return 1;
}

// 0x74d2a0
// 1.000: the count expected as a
// one-element array (lever ag), in a frame slot of its own as the
// executable keeps it.
bool WorldPlayerBase::alliesShareVictory(int *count)
{
    int expected[1] = {*count};
    bool result = true;
    if (m_gameStatus != 2) {
        *count = 0;
        unsigned int players = m_world->m_players.size();
        for (unsigned int i = 1; i < players; i++) {
            if (m_relations[i] == 0 && (m_world->m_players[i]->getRelationWith(this) != 0 ||
                                        !m_world->m_players[i]->m_alliedVictory)) {
                result = false;
                break;
            }
            (*count)++;
        }
    }
    if (expected[0] >= 0 && *count != expected[0])
        result = false;
    return result;
}

// 0x74d350
unsigned char WorldPlayerBase::checkVictory()
{
    int count = -1;
    if (m_gameStatus == 2 || !m_victoryConditions->isMet())
        return m_gameStatus;
    bool failed = false;
    if (m_alliedVictory) {
        for (int i = 1; i < (int)m_world->m_players.size(); i++) {
            if ((i == m_index || m_relations[i] == 0) && !m_world->m_players[i]->alliesShareVictory(&count)) {
                failed = true;
                break;
            }
        }
    }
    if (!failed) {
        bool allMet = true;
        if (m_alliedVictory) {
            for (int i = 1; i < (int)m_world->m_players.size(); i++) {
                if (m_relations[i] == 0 && !m_world->m_players[i]->hasMetVictory()) {
                    allMet = false;
                    break;
                }
            }
        }
        if (allMet) {
            setGameStatus(1);
            m_world->m_victoryKind = 2;
        }
    }
    return m_gameStatus;
}

// 0x74d470
bool WorldPlayerBase::hasMetVictory()
{
    if (m_gameStatus != 2)
        return m_victoryConditions->isMet();
    return true;
}

// 0x74d490
bool WorldPlayerBase::aboutFaceGroup(int group)
{
    m_world->m_commands->sendAboutFace(WorldPlayerIndexIncludingGaia(m_index), group);
    return true;
}

// 0x74d4c0
bool WorldPlayerBase::sendAddResource(int resource, float amount)
{
    if (resource != -1 && amount != 0.0f) {
        m_world->m_commands->addAttribute(WorldPlayerIndexIncludingGaia(m_index), (unsigned char)resource, amount);
        return true;
    }
    return false;
}

// 0x74d510
bool WorldPlayerBase::addSelectionWaypoint(float x, float y, float unk)
{
    RGE_Static_Object **units;
    short count;
    if (findSelectedObjects(&units, &count, -1, -1, -1, -1, 0, 0, 0)) {
        units[0]->playCommandSound();
        m_world->m_commands->sendGroupWaypoint(units, count, (unsigned short)x, (unsigned short)y);
        return true;
    }
    return false;
}

// 0x74d5b0
bool WorldPlayerBase::attackMoveWithSelection(unsigned char count, float *xs, float *ys)
{
    RGE_Static_Object **units;
    short unitCount;
    if (findSelectedObjects(&units, &unitCount, 4, -1, -1, -1, 0, 0, 0)) {
        units[0]->playCommandSound();
        m_world->m_commands->sendAttackMove(units, unitCount, count, xs, ys);
        return true;
    }
    return false;
}

// 0x74d650
bool WorldPlayerBase::attackMoveTargetWithSelection(RGE_Static_Object *target, unsigned char count, float *xs, float *ys)
{
    RGE_Static_Object **units;
    short unitCount;
    if (findSelectedObjects(&units, &unitCount, 4, -1, -1, -1, 0, 0, 0)) {
        units[0]->playCommandSound();
        m_world->m_commands->sendAttackMoveTarget(units, unitCount, target, count, xs, ys);
        return true;
    }
    return false;
}

// 0x74d6f0
bool WorldPlayerBase::setAutoFormations(int autoFormations)
{
    m_world->m_commands->sendAutoFormations(WorldPlayerIndexIncludingGaia(m_index), autoFormations);
    return true;
}

// 0x74d720
bool WorldPlayerBase::followWithSelection(RGE_Static_Object *target)
{
    RGE_Static_Object **units;
    short count;
    if (findSelectedObjects(&units, &count, 4, -1, -1, -1, 0, 2, 0)) {
        units[0]->playCommandSound();
        m_world->m_commands->sendFollow(units, count, target);
        return true;
    }
    return false;
}

// 0x74d7b0
bool WorldPlayerBase::setSelectionFormation(int formation)
{
    RGE_Static_Object **units;
    short count;
    if (findSelectedObjects(&units, &count, 4, -1, -1, -1, 0, 1, 0)) {
        units[0]->playCommandSound();
        m_world->m_commands->sendFormFormation(units, count, (char)m_index, formation);
        return true;
    }
    return false;
}

// 0x74d840
bool WorldPlayerBase::sendFormationParameters(int lineRatio, int columnRatio, int minColumnDistance, int columnToLineDistance,
                               float influenceDistance, unsigned char breakBySpeed)
{
    m_world->m_commands->sendFormationParameters(WorldPlayerIndexIncludingGaia(m_index), lineRatio, columnRatio,
                                               minColumnDistance, columnToLineDistance, influenceDistance,
                                               breakBySpeed);
    return true;
}

// 0x74d880
// A gift the player's attribute can pay.
bool WorldPlayerBase::giveAttribute(int toPlayer, int attribute, float amount)
{
    if (attribute != -1 && amount != 0.0f && !(amount > m_attributes[attribute])) {
        m_world->m_commands->giveAttribute(WorldPlayerIndexIncludingGaia(m_index), (char)toPlayer, (char)attribute,
                                         amount);
        return true;
    }
    return false;
}

// 0x74d8e0
bool WorldPlayerBase::guardWithSelection(RGE_Static_Object *target)
{
    RGE_Static_Object **units;
    short count;
    if (findSelectedObjects(&units, &count, 4, -1, -1, -1, 0, 2, 0)) {
        units[0]->playCommandSound();
        m_world->m_commands->sendGuard(units, count, target);
        return true;
    }
    return false;
}

// 0x74d970
bool WorldPlayerBase::lockGroupFormation(int group, int locked)
{
    m_world->m_commands->sendLockFormation(WorldPlayerIndexIncludingGaia(m_index), group, locked);
    return true;
}

// 0x74d9a0
// The first unit's master for the order (its slot 51) acknowledges it
// first (its slot 12).
bool WorldPlayerBase::orderSelection(RGE_Static_Object *target, float x, float y)
{
    RGE_Static_Object **units;
    short count;
    if (!findSelectedObjects(&units, &count, -1, -1, -1, -1, 0, 0, 0))
        return false;
    RGE_Master_Static_Object *master = units[0]->getMasterForOrder(target, x, y, 0.0f);
    if (master != NULL)
        master->playCommandSound(this);
    m_world->m_commands->commandInteract(units, count, target, x, y);
    return true;
}

// 0x74da80
// The first unit is asked its slot 48 first.
bool WorldPlayerBase::moveSelection(RGE_Static_Object *target, float x, float y)
{
    RGE_Static_Object **units;
    short count;
    if (!findSelectedObjects(&units, &count, -1, -1, -1, -1, 0, 0, 0))
        return false;
    units[0]->playMoveSound();
    m_world->m_commands->commandMove(units, count, target, x, y);
    return true;
}

// 0x74db20
bool WorldPlayerBase::vfunc_45(RGE_Static_Object *unit, RGE_Static_Object *target, float x, float y)
{
    RGE_Static_Object *units[1];
    units[0] = unit;
    m_world->m_commands->commandInteract(units, 1, target, x, y);
    return true;
}

// 0x74db80
bool WorldPlayerBase::sendSelectionToWork(RGE_Static_Object *target, float x, float y)
{
    RGE_Static_Object **units;
    short count;
    if (!findSelectedObjects(&units, &count, -1, -1, -1, -1, 0, 0, 0))
        return false;
    RGE_Master_Static_Object *master = units[0]->getMasterForOrder(target, x, y, 0.0f);
    if (master != NULL)
        master->playCommandSound(this);
    m_world->m_commands->sendWork(units, count, target, x, y);
    if (target != NULL) {
        for (int i = 0; i < count; i++)
            unitOrder(m_index, units[i]->m_id, 0x2bd, target->m_id, target->m_owner->m_index, target->m_x, target->m_y,
                      1.0f, target->m_master->m_lineOfSight / 2.0f, 0, 0, 100);
    }
    return true;
}

// 0x74dcf0
bool WorldPlayerBase::patrolWithSelection(unsigned char count, float *xs, float *ys)
{
    RGE_Static_Object **units;
    short unitCount;
    if (findSelectedObjects(&units, &unitCount, 4, -1, -1, -1, 0, 0, 0)) {
        units[0]->playCommandSound();
        m_world->m_commands->sendPatrol(units, unitCount, count, xs, ys);
        return true;
    }
    return false;
}

// 0x74dd90
bool WorldPlayerBase::sendCreateObject(short masterId, float x, float y, float z)
{
    if (masterId != -1 && m_masterObjects[masterId] != NULL) {
        m_world->m_commands->sendCreate(masterId, WorldPlayerIndexIncludingGaia(m_index), x, y, z);
        return true;
    }
    return false;
}

// 0x74de00
bool WorldPlayerBase::sendResign(CommPlayerIndexIncludingGaia player, int unk)
{
    if (m_gameStatus)
        return false;
    m_world->m_commands->sendResign(WorldPlayerIndexIncludingGaia(m_index), player, (unsigned char)unk);
    return true;
}

// 0x74de40
bool WorldPlayerBase::scoutWithSelection(float x, float y)
{
    RGE_Static_Object **units;
    short count;
    if (findSelectedObjects(&units, &count, 4, -1, -1, -1, 0, 0, 0)) {
        units[0]->playCommandSound();
        m_world->m_commands->sendScout(units, count, x, y);
        return true;
    }
    return false;
}

// 0x74dee0
bool WorldPlayerBase::stopSelection()
{
    RGE_Static_Object **list;
    short count;
    if (!findSelectedObjects(&list, &count, 3, -1, -1, -1, 0, 0, 0))
        return false;
    list[0]->playCommandSound();
    m_world->m_commands->sendStop(list, count);
    return true;
}

// 0x74df60
bool WorldPlayerBase::setSelectionStance(unsigned char stance)
{
    RGE_Static_Object **units;
    short count;
    if (findSelectedObjects(&units, &count, 4, -1, -1, 4, 0, 0, 0)) {
        units[0]->playCommandSound();
        m_world->m_commands->sendStance(units, count, stance);
        return true;
    }
    return false;
}

// 0x74dff0
bool WorldPlayerBase::wheelGroup(int group, int angle)
{
    m_world->m_commands->sendWheel(WorldPlayerIndexIncludingGaia(m_index), group, angle);
    return true;
}

// 0x74e020
int WorldPlayerBase::isComputer()
{
    return m_type == 3;
}

// 0x74e030
// Each of its objects of the master (in its two lists) becomes one of the
// new master (their slot 25), then the master itself (its slot 1), its
// objects' counts taken off around it and given back (by the master a copy
// or an object of the unit levels 2 and 10 counts as). Slot 25 is
// declared with an int for the master it takes.
// 0.93: the calls, tests and stores follow the executable's in order; the
// executable keeps the new master's offset in the argument's slot and its
// registers differ.
void WorldPlayerBase::upgradeMasterObject(short id, short newId)
{
    int from = id;
    if (from < m_masterObjectCount && newId < m_masterObjectCount && m_masterObjects[from] != NULL
        && m_masterObjects[newId] != NULL) {
        if (m_objects != NULL) {
            for (int i = 0; i < m_objects->m_count; i++) {
                RGE_Static_Object *object = m_objects->m_list[i];
                if (object->m_master == m_masterObjects[from])
                    object->upgradeTo(m_masterObjects[newId]);
            }
        }
        if (m_sleepingObjects != NULL) {
            for (int i = 0; i < m_sleepingObjects->m_count; i++) {
                RGE_Static_Object *object = m_sleepingObjects->m_list[i];
                if (object->m_master == m_masterObjects[from])
                    object->upgradeTo(m_masterObjects[newId]);
            }
        }
        RGE_Master_Static_Object *master = m_masterObjects[from];
        short counted = master->m_copyId;
        if (master->m_unitLevel == 2 || master->m_unitLevel == 10)
            counted = id;
        short count = m_masterCounts[counted];
        if (count > 0)
            changeObjectCount(from, -count);
        short finished = m_finishedMasterCounts[counted];
        if (finished > 0)
            changeFinishedObjectCount(from, -finished);
        m_masterObjects[from]->upgradeTo(m_masterObjects[newId]);
        if (count > 0)
            changeObjectCount(from, count);
        if (finished > 0)
            changeFinishedObjectCount(from, finished);
    }
}

// 0x74e1b0
void WorldPlayerBase::teamUpgradeMasterObject(short id, short newId)
{
    for (int i = 1; i < m_world->m_players.end() - m_world->m_players.begin(); i++) {
        WorldPlayer *player = m_world->m_players[i].get();
        if (player != NULL && m_relations[i] == 0 && player->getRelationWith(this) == 0)
            player->upgradeMasterObject(id, newId);
    }
}

// 0x74e230
// 0.946 with the attribute's index and the action
// checksum passed to the log's const int& as temporaries (+x, lever cc).
// The rest (the player's index and the master's id
// logged as temporaries, `+m_index`, `+masterId`): frame slots and registers only (the executable keeps the sums in
// its frame from the start and the attribute loop's counter in registers,
// its slot shared with the object); the calls, their arguments, the tests
// and the stores are the same, in order. With
// safebuffers: else this build puts a stack cookie in the frame that the
// executable does not have (lever ak).
__declspec(safebuffers) void WorldPlayerBase::makeChecksums()
{
    if (g_syncLogger->FUN_0076bc60(3)) {
        g_syncLogger->FUN_0074a5f0(__FILE__, __LINE__, 3, "Player %d(%s):", +m_index, getName(1)); // :1691
    }
    int index = m_index;
    int attributeSum = 0;
    int objectSum = 0;
    int objectCount = 0;
    m_checksumsMade = true;
    unk_0x1a78 = 0;
    m_placeChecksum = 0;
    if (g_syncLogger->FUN_0076bc60(3))
        g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 3, "  Attributes: %d", m_attributeCount); // :1725
    for (int i = 0; i < 4; ++i) {
        if (g_syncLogger->FUN_0076bc60(3))
            g_syncLogger->FUN_0074a130(__FILE__, __LINE__, 3, "    [%d]=%.3f, ", +i, m_attributes[i]); // :1728
        attributeSum += (int)m_attributes[i];
    }
    if (g_syncLogger->FUN_0076bc60(3))
        g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 3, "  Objects: %d", m_objects->m_count); // :1734
    for (int i = 0; i < m_objects->m_count; ++i) {
        RGE_Static_Object *object = m_objects->m_list[i];
        int actionChecksum = object->getActionChecksum();
        int masterId = object->m_master->m_id;
        objectSum += (int)object->m_heldAmount + object->m_state + masterId;
        if (g_syncLogger->FUN_0076bc60(3)) {
            int heldAmount = (int)object->m_heldAmount;
            g_syncLogger->FUN_0074a300(
                __FILE__, __LINE__, 3, // :1762
                "    %-8s[%d], dbid=%d, hp=%.2f, pos=%s,%s,%s, state=%d, carry=%d, actionCrc=%d",
                object->m_master->m_name, object->m_id, +masterId, object->m_hitPoints, String::fromFloat(object->m_x),
                String::fromFloat(object->m_y), String::fromFloat(object->m_z), object->m_state, heldAmount,
                +actionChecksum);
        }
        ++objectCount;
        m_placeChecksum += (int)object->m_x;
        m_placeChecksum += (int)object->m_y;
        m_placeChecksum += (int)object->m_z;
    }
    m_stateChecksum = ((index * 0x100 + objectCount) * 0x100 + objectSum) * 0x100 + attributeSum;
}

// 0x74e540
int WorldPlayerBase::getPathingAttempts()
{
    return m_pathingAttempts;
}

// 0x74e550
void TileList::clear()
{
    if (unk_0x10 != 0)
        return;
    m_count = 0;
    m_addedCount = 0;
    if (m_shrinkOnClear == 0)
        return;
    if ((int)m_capacity > 0x200) {
        delete[] m_pairs;
        m_capacity = 0x200;
        m_pairs = new TileListEntry[0x200];
        char *bytes = reinterpret_cast<char *>(m_pairs);
        unsigned int size = m_capacity * sizeof(TileListEntry);
        for (unsigned int i = 0; i < size; i++)
            bytes[i] = 0;
    }
    m_shrinkOnClear = 0;
}

// 0x74e5c0
void WorldPlayerBase::flagObjectsForDeletion()
{
    if (m_objects != NULL) {
        for (int i = m_objects->m_count - 1; i >= 0; i--)
            m_objects->m_list[i]->flagForDeletion();
    }
}

// 0x74e5f0
void WorldPlayerBase::updateScroll()
{
    float total = m_scrollTotalDistance;
    if (!(total <= 0.0f)) {
        float traveled = m_scrollTraveled;
        float distance = traveled;
        if (traveled > total / 2.0f)
            distance = total - traveled;
        if (distance < 0.0f) {
            m_viewX = m_scrollTargetX;
            m_viewY = m_scrollTargetY;
            setMapPosition((short)m_scrollTargetX, (short)m_scrollTargetY);
            m_scrollTotalDistance = 0.0f;
            return;
        }
        traveled = m_world->m_worldTimeDeltaSeconds * total * (distance / total * 3.0f + 0.5f) + traveled;
        m_scrollTraveled = traveled;
        float part = traveled / total;
        float y = m_scrollVectorY * part + m_scrollStartY;
        float x = m_scrollVectorX * part + m_scrollStartX;
        m_viewX = x;
        m_viewY = y;
        setMapPosition((short)x, (short)y);
    }
}

// 0x74e700
// The game is told once, the first time.
void WorldPlayerBase::resign(int unk)
{
    unsigned char resigned = m_hasResigned;
    m_hasDropped = (unsigned char)unk;
    m_hasResigned = 1;
    setGameStatus(2);
    if (resigned == 0)
        g_game->notify(5, m_index, unk, 0, 0);
}

// 0x74e740
void WorldPlayerBase::modifyResource(short resource, float amount, unsigned char add)
{
    if (!add)
        setAttributeValue(resource, amount);
    else
        setAttribute(resource, amount, 0);
}

// 0x74e780
void WorldPlayerBase::teamModifyResource(short resource, float amount, unsigned char set)
{
    for (int i = 1; i < m_world->m_players.end() - m_world->m_players.begin(); i++) {
        WorldPlayer *player = m_world->m_players[i].get();
        if (player != NULL && m_relations[i] == 0 && player->getRelationWith(this) == 0)
            player->modifyResource(resource, amount, set);
    }
}

// 0x74e800
// Same calls and stores; this compiler keeps the virtual table in a saved
// register where the original loads it after the multiply (0.94).
void WorldPlayerBase::multiplyResource(short resource, float amount)
{
    setAttributeValue(resource, m_attributes[resource] * amount);
}

// 0x74e830
void WorldPlayerBase::teamMultiplyResource(short resource, float amount)
{
    for (int i = 1; i < m_world->m_players.end() - m_world->m_players.begin(); i++) {
        WorldPlayer *player = m_world->m_players[i].get();
        if (player != NULL && m_relations[i] == 0 && player->getRelationWith(this) == 0)
            player->multiplyResource(resource, amount);
    }
}

// 0x74e8b0
// 0.939 (two attempts): the calls and tests follow the executable's; it
// copies each player into a local of the frame for push_back where this
// build passes the element (with the copy, this build counts the loop's
// turns instead: layout only).
std::vector<CommPlayer *> WorldPlayerBase::getActiveCommPlayers()
{
    std::vector<CommPlayer *> players = getCommPlayers();
    std::vector<CommPlayer *> active;
    std::vector<CommPlayer *>::iterator end = players.end();
    for (std::vector<CommPlayer *>::iterator it = players.begin(); it != end; ++it) {
        if ((*it)->isPlaying())
            active.push_back(*it);
    }
    return active;
}

// 0x74e9b0
WorldPlayerCommPlayer WorldPlayerBase::getFirstCommPlayer()
{
    WorldPlayerCommPlayer first;
    std::vector<CommPlayer *> players = getCommPlayers();
    first.pointer = players[0];
    return first;
}

// 0x74ea30
// 0.862 (0.960 while the comm players' 0x5984b0 was written as filling a
// list it was given): the executable also zeroes the returned list itself
// before the call, which builds the list again (the callee is exact as a
// function that returns it); the call and its arguments are the same.
std::vector<CommPlayer *> WorldPlayerBase::getCommPlayers()
{
    return g_commPlayers.getPlayersOf(WorldPlayerIndexIncludingGaia(m_index));
}

// 0x74eb10
String WorldPlayerBase::getName(int form)
{
    std::string names;
    bool first = true;
    for (CommPlayer *player : getCommPlayers()) {
        if (!first)
            names += ", ";
        else
            first = false;
        names += player->getDisplayName(form).m_name.cString();
    }
    return String(names.c_str());
}

// 0x74eab0
// A resource's pending debit (+0x1a9c, 0 to 3; 0 for another).
float WorldPlayerBase::getPendingDebit(int resource)
{
    if (resource != 0 && resource != 1 && resource != 2 && resource != 3)
        return 0;
    return m_pendingDebit[resource];
}

// 0x74eae0
float WorldPlayerBase::getEscrow(int resource)
{
    if (resource != 0 && resource != 1 && resource != 2 && resource != 3)
        return 0.0f;
    return m_escrow[resource];
}

// 0x74ec70
bool WorldPlayerBase::getChecksums(int *first, int *second, int *third)
{
    if (!m_checksumsMade)
        makeChecksums();
    *first = m_stateChecksum;
    *second = m_placeChecksum;
    *third = unk_0x1a78;
    return true;
}

// 0x74ecb0
float WorldPlayerBase::heightOffset(float z)
{
    float offset = 0.0f;
    if (z > 0.0f)
        offset = z * 0.43301f;
    return offset;
}

// 0x74ece0
// Exact: the x's second floor written `!(x > floor)`
// first (ifflip; the same test, NaN included). Tried before that:
// two attempts at the same tests, bounds and call, the executable
// ordering the loads and conversions differently; (std::min) of
// (std::max) (the same NaN results) 0.788, the clamps in two steps 0.771,
// the bounds in locals 0.891.
float WorldPlayerBase::tileHeightOffset(float x, float y)
{
    float offset = 0.0f;
    if (m_world != NULL) {
        RGE_Map *map = m_world->m_map;
        x = (x > map->m_minX - 1.0f ? x : map->m_minX - 1.0f) > map->m_widthF - 1.0f
                ? map->m_widthF - 1.0f
                : (!(x > map->m_minX - 1.0f) ? map->m_minX - 1.0f : x);
        y = (y > map->m_minY - 1.0f ? y : map->m_minY - 1.0f) > map->m_heightF - 1.0f
                ? map->m_heightF - 1.0f
                : (y > map->m_minY - 1.0f ? y : map->m_minY - 1.0f);
        offset = (float)map->heightAt((short)x, (short)y) * 0.43301f;
    }
    return offset;
}

// 0x74edc0
bool WorldPlayerBase::getAlliedVictory()
{
    return m_alliedVictory;
}

// 0x74edd0
int WorldPlayerBase::getAttribute(short attribute, float *value)
{
    if (attribute >= 0 && attribute < m_attributeCount) {
        *value = m_attributes[attribute];
        return 1;
    }
    return 0;
}

// 0x74ee00
int WorldPlayerBase::getEntryNumber()
{
    if (m_color != NULL)
        return m_color->m_id;
    return -1;
}

// 0x74ee20
unsigned char WorldPlayerBase::isDropped()
{
    return m_hasDropped;
}

// 0x74ee30
void TileList::getPairs(TileListEntry **pairs, int *count)
{
    if (unk_0x10 != 0) {
        *pairs = NULL;
        *count = 0;
        return;
    }
    *pairs = m_pairs;
    *count = m_count;
}

// 0x74ee70
int WorldPlayerBase::getPointerCursorAndHelp(int overObject, int object, int overTile, int tileX, int tileY, int *cursor, int *text)
{
    *cursor = 0;
    *text = -2;
    return 0;
}

// 0x74ee90
int TileList::takeAddedCount()
{
    if (unk_0x10 != 0)
        return 0;
    int added = m_addedCount;
    m_addedCount = 0;
    return added;
}

// 0x74eeb0
unsigned char WorldPlayerBase::isResigned()
{
    return m_hasResigned;
}

// 0x74eec0
// The lowest selection level among the selection, 0 for none. 0.937
// (std::min, lever o): the tests and loads match;
// the executable keeps the count seen in a register (layout only).
unsigned char WorldPlayerBase::getLowestSelectLevel()
{
    unsigned char level = 0xff;
    int found = 0;
    for (int i = 0; i < 0x3c; i++) {
        if (found >= m_selectionCount)
            break;
        if (m_selection[i] != NULL) {
            found++;
            unsigned char own = m_selection[i]->m_master->m_selectLevel;
            level = (std::min)(level, own);
        }
    }
    if (level == 0xff)
        level = 0;
    return level;
}

// 0x74ef20
// TODO(decomp): a unit level of 2 is also asked as 10 (the second test),
// so that it matches nothing; kept.
bool WorldPlayerBase::findSelectedObjects(RGE_Static_Object ***list, short *count, short minLevel, short objectClass, short id,
                               short unitLevel, char anyOwner, char filter, unsigned int traits)
{
    *list = NULL;
    *count = 0;
    int found = 0;
    if (m_selectionCount == 0)
        return false;
    short level = minLevel != -1 ? minLevel : 3;
    short otherLevel = unitLevel != 2 ? unitLevel : 10;
    int seen = 0;
    for (int i = 0; i < 0x3c; i++) {
        if (seen >= m_selectionCount)
            break;
        RGE_Static_Object *object = m_selection[i];
        if (object == NULL)
            continue;
        if (object->m_state == 2 && (object->m_owner == this || anyOwner)) {
            RGE_Master_Static_Object *master = object->m_master;
            if ((master->m_selectLevel >= level || m_index == 0)
                && (objectClass == -1 || master->m_objectClass == (unsigned char)objectClass)
                && (id == -1 || master->m_id == (unsigned char)id)
                && (unitLevel == -1 || master->m_unitLevel == (unsigned char)unitLevel)
                && (otherLevel == -1 || master->m_unitLevel == (unsigned char)otherLevel) && master->m_masterType >= 0x28
                && (!filter || master->m_objectClass != 0x3a) && (filter != 2 || object->isInFormation() == 0)
                && (traits == 0 || (object->m_master->m_traits & traits) != 0)) {
                g_foundSelectedObjects[(short)found] = object;
                found++;
            }
        }
        seen++;
    }
    if ((short)found != 0) {
        *list = g_foundSelectedObjects;
        *count = (short)found;
        return true;
    }
    return false;
}
// 0x74f0c0
// Its own selected objects take the group's flag, every object of the
// player losing it first.
int WorldPlayerBase::assignSelectionToGroup(int group)
{
    if ((unsigned int)(group - 1) <= 9 && m_selectionCount != 0) {
        unsigned int flag = RGE_Static_Object::getSelectFlags(group);
        for (int i = 0; i < m_objects->m_count; i++) {
            if ((m_objects->m_list[i]->getGroups() & flag) == flag)
                ((RGE_Action_Object *)m_objects->m_list[i])->m_selectedGroups ^= flag;
        }
        int found = 0;
        for (int i = 0; i < 0x3c; i++) {
            if (found >= m_selectionCount)
                return 1;
            RGE_Static_Object *object = m_selection[i];
            if (object != NULL && object->m_owner == this && (object->m_selectionFlags & 8) == 0) {
                found++;
                ((RGE_Action_Object *)object)->m_selectedGroups = flag;
            }
        }
        return 1;
    }
    return 0;
}

// 0x74f180
bool WorldPlayerBase::hasPlayingCommPlayer()
{
    std::vector<CommPlayer *> players = getCommPlayers();
    return std::any_of(players.begin(), players.end(), [](CommPlayer *player) { return player->isPlaying(); });
}

// 0x74f220
void WorldPlayerBase::addPathingAttempt()
{
    m_pathingAttempts++;
}

// 0x74f230
// Whether isNeutral (relation 1, not isAlly's 0) holds of every other
// player of the world but Gaia.
int WorldPlayerBase::vfunc_4()
{
    for (unsigned int i = 1; i < m_world->m_players.size(); i++) {
        if ((unsigned int)m_index != i && !isNeutral(WorldPlayerIndexIncludingGaia(i)))
            return 0;
    }
    return 1;
}

// 0x74f290
bool WorldPlayerBase::isAllyOf(WorldPlayerBase *other)
{
    return isAlly(WorldPlayerIndexIncludingGaia(other->m_index));
}

// 0x74f2b0
bool WorldPlayerBase::isAlly(WorldPlayerIndexIncludingGaia other)
{
    if ((unsigned int)m_index != other.m_value) {
        if (other.m_value == 0 ||
            other.m_value >= (unsigned int)(m_world->m_players.end() - m_world->m_players.begin()) ||
            m_relations[other.m_value] != 0)
            return false;
    }
    return true;
}

// 0x74f300
bool WorldPlayerBase::isEnemyOf(WorldPlayerBase *other)
{
    return isEnemy(WorldPlayerIndexIncludingGaia(other->m_index));
}

// 0x74f320
bool WorldPlayerBase::isEnemy(WorldPlayerIndexIncludingGaia other)
{
    if ((unsigned int)m_index != other.m_value && other.m_value != 0 &&
        other.m_value < (unsigned int)(m_world->m_players.end() - m_world->m_players.begin()) &&
        m_relations[other.m_value] == 3)
        return true;
    return false;
}

// 0x74f370
bool WorldPlayerBase::isPlaying()
{
    return m_type == 3 || m_type == 1;
}

// 0x74f390
bool WorldPlayerBase::isViewedPlayer()
{
    return m_index == m_world->m_localPlayerIndex;
}

// 0x74f3b0
int WorldPlayerBase::isMasterAvailable(int master)
{
    if (master < m_masterObjectCount) {
        RGE_Master_Static_Object *object = m_masterObjects[master];
        if (object != NULL) {
            int id = object->m_baseId;
            RGE_Master_Static_Object *base = m_masterObjects[id];
            if (base->m_masterType == 80) {
                short head = ((TRIBE_Master_Building_Object *)base)->m_headUnit;
                if (head != -1) {
                    object = m_masterObjects[head];
                    if (object == NULL)
                        return 0;
                    id = object->m_baseId;
                }
            }
            if (m_masterObjects[id] != NULL) {
                if (id == 0x26d && m_masterCounts[0x6d] == 0)
                    return 1;
                return m_masterObjects[id]->m_available;
            }
        }
    }
    return 0;
}

// 0x74f420
bool WorldPlayerBase::isNeutralOf(WorldPlayerBase *other)
{
    return isNeutral(WorldPlayerIndexIncludingGaia(other->m_index));
}

// 0x74f440
bool WorldPlayerBase::isNeutral(WorldPlayerIndexIncludingGaia other)
{
    if ((unsigned int)m_index != other.m_value && other.m_value != 0 &&
        other.m_value < (unsigned int)(m_world->m_players.end() - m_world->m_players.begin()) &&
        m_relations[other.m_value] == 1)
        return true;
    return false;
}

// 0x74f490
// The selection is searched until as many objects as are selected are seen.
int WorldPlayerBase::hasSelectedUnitLevel(unsigned char level)
{
    int seen = 0;
    for (int i = 0; i < 0x3c; i++) {
        if (seen >= m_selectionCount)
            return 0;
        if (m_selection[i] != NULL) {
            if (m_selection[i]->m_master->m_unitLevel == level)
                return 1;
            seen++;
        }
    }
    return 0;
}

// 0x74f4f0
// Stops at the count of those it has passed, not looking at the empty places.
int WorldPlayerBase::isSelected(RGE_Static_Object *object)
{
    int found = 0;
    for (int i = 0; i < 0x3c; i++) {
        if (found >= m_selectionCount)
            return 0;
        if (m_selection[i] != NULL) {
            if (m_selection[i] == object)
                return 1;
            found++;
        }
    }
    return 0;
}

// 0x74f540
// An older form of the second part than save2 (0x7514f0) writes: no
// markers, and each master by its kind byte alone; its result is not
// looked at, nor are the three lists' reads'. WorldPlayer's override
// (0x742160) reads what save2 writes.
Result WorldPlayerBase::loadObjects(Stream *infile)
{
    RESULT_CHECK(infile->Read(&m_masterObjectCount, 4));
    if (m_masterObjectCount > 0) {
        m_masterObjects = static_cast<RGE_Master_Static_Object **>(
            calloc((std::max)((int)m_masterPlayer->m_masterObjectCount, m_masterObjectCount),
                   sizeof(RGE_Master_Static_Object *)));
        // Whether each master exists (a 1 or a 0), into the places the
        // masters then take.
        RESULT_CHECK(infile->Read(m_masterObjects, m_masterObjectCount * 4));
        for (short i = 0; i < m_masterObjectCount; i++) {
            if (m_masterObjects[i] != NULL) {
                unsigned char type;
                RESULT_CHECK(infile->Read(&type, 1));
                loadMasterObject(infile, i, type, &m_world->m_sprites, &m_world->m_sounds);
            }
        }
    } else {
        m_masterObjects = NULL;
    }
    Result loaded;
    m_visibleMap = new RGE_Visible_Map(&loaded, infile, m_world);
    RESULT_CHECK(loaded);
    m_visibleResources = new VisibleResourceLists(&loaded, infile, this);
    RESULT_CHECK(loaded);
    m_objects = new RGE_Player_Object_List(0x800, 0x200);
    if (m_index == 0)
        m_sleepingObjects = new RGE_Player_Object_List(0x4000, 0x2000);
    else
        m_sleepingObjects = new RGE_Player_Object_List(0x40, 0x80);
    m_dopplegangerObjects = new RGE_Player_Object_List(0x200, 0x200);
    m_objects->read(infile, static_cast<World *>(m_world));
    m_sleepingObjects->read(infile, static_cast<World *>(m_world));
    m_dopplegangerObjects->read(infile, static_cast<World *>(m_world));
    return Result("", 0);
}

// 0x74fb20
Result WorldPlayerBase::afterLoad(Stream *infile)
{
    RESULT_CHECK(load_victory(infile, 0, 1));
    RESULT_CHECK(m_objects->rehook());
    RESULT_CHECK(m_sleepingObjects->rehook());
    RESULT_CHECK(m_dopplegangerObjects->rehook());
    int count = m_selectionCount;
    if (count > 0) {
        // The selection holds the objects' ids until here.
        int selectedId = static_cast<int>(reinterpret_cast<size_t>(m_selectedObject));
        int ids[0x3c];
        for (int i = 0; i < count; i++)
            ids[i] = static_cast<int>(reinterpret_cast<size_t>(m_selection[i]));
        clearSelection();
        for (int i = 0; i < count; i++)
            addToSelection(m_world->getObject(ids[i]), 0);
        if (m_world->getObject(selectedId) != NULL)
            m_selectedObject = m_world->getObject(selectedId);
    } else {
        clearSelection();
    }
    return Result("", 0);
}

// 0x74fe00
Result WorldPlayerBase::loadMasterObject(Stream *stream, short id, unsigned char type, MasterSprites *sprites,
                                         MasterSounds *sounds)
{
    Result result;
    if (g_readVersion >= 10.8f) {
        switch (type) {
        case 10:
            m_masterObjects[id] = new RGE_Master_Static_Object(&result, stream, m_masterPlayer->m_masterObjects,
                                                               sprites, sounds, 1);
            break;
        case 20:
            m_masterObjects[id] = new RGE_Master_Animated_Object(&result, stream, m_masterPlayer->m_masterObjects,
                                                                 sprites, sounds, 1);
            break;
        case 25:
            m_masterObjects[id] = new RGE_Master_Doppleganger_Object(&result, stream,
                                                                     m_masterPlayer->m_masterObjects, sprites,
                                                                     sounds, 1);
            break;
        case 30:
            m_masterObjects[id] = new RGE_Master_Moving_Object(&result, stream, m_masterPlayer->m_masterObjects,
                                                               sprites, sounds, 1);
            break;
        case 40:
            m_masterObjects[id] = new RGE_Master_Action_Object(&result, stream, m_masterPlayer->m_masterObjects,
                                                               sprites, sounds, 1);
            break;
        case 50:
            m_masterObjects[id] = new RGE_Master_Combat_Object(&result, stream, m_masterPlayer->m_masterObjects,
                                                               sprites, sounds, 1);
            break;
        case 60:
            m_masterObjects[id] = new RGE_Master_Missile_Object(&result, stream, m_masterPlayer->m_masterObjects,
                                                                sprites, sounds, 1);
            break;
        }
    } else {
        switch (type) {
        case 10:
            m_masterObjects[id] = new RGE_Master_Static_Object(&result, stream, sprites, sounds, 1);
            break;
        case 20:
            m_masterObjects[id] = new RGE_Master_Animated_Object(&result, stream, sprites, sounds, 1);
            break;
        case 25:
            m_masterObjects[id] = new RGE_Master_Doppleganger_Object(&result, stream, sprites, sounds, 1);
            break;
        case 30:
            m_masterObjects[id] = new RGE_Master_Moving_Object(&result, stream, sprites, sounds, 1);
            break;
        case 40:
            m_masterObjects[id] = new RGE_Master_Action_Object(&result, stream, sprites, sounds, 1);
            break;
        case 50:
            m_masterObjects[id] = new RGE_Master_Combat_Object(&result, stream, sprites, sounds, 1);
            break;
        case 60:
            m_masterObjects[id] = new RGE_Master_Missile_Object(&result, stream, sprites, sounds, 1);
            break;
        }
    }
    if (!result) {
        delete m_masterObjects[id];
        m_masterObjects[id] = NULL;
    }
    return Result("", 0);
}

// 0x750580
void WorldPlayerBase::lose()
{
    if (!m_gameStatus)
        setGameStatus(2);
}

// 0x7504a0
Result WorldPlayerBase::load_victory(Stream *infile, int mapPlayers, int withVersion)
{
    Result result;
    m_victoryConditions = new RGE_Victory_Conditions(&result, this, infile, mapPlayers, withVersion);
    return result;
}

// 0x750590
// A town centre stays as it is in the game mode 11 (the options' temporary
// is let go of before the change).
void WorldPlayerBase::enableMasterObject(short id, unsigned char enable)
{
    if (m_masterObjects[id] != NULL
        && (id != 0x26d || g_game->getGameOptions().pointer->mGameMode != 11))
        m_masterObjects[id]->setAvailable(enable);
}

// 0x750660
void WorldPlayerBase::teamEnableMasterObject(short id, unsigned char enable)
{
    for (int i = 1; i < m_world->m_players.end() - m_world->m_players.begin(); i++) {
        WorldPlayer *player = m_world->m_players[i].get();
        if (player != NULL && m_relations[i] == 0 && player->getRelationWith(this) == 0)
            player->enableMasterObject(id, enable);
    }
}

// 0x7506e0
RGE_Static_Object *WorldPlayerBase::createObject(int id, float x, float y, float z, int unk)
{
    if (id >= 0 && m_masterObjects[id] != NULL)
        return m_masterObjects[id]->make_new_obj(this, x, y, z);
    return NULL;
}

// 0x750730
RGE_Static_Object *WorldPlayerBase::placeObject(float x, float y, float z, short master, unsigned char state, float facing)
{
    RGE_Master_Static_Object *masterObject = m_masterObjects[master];
    if (masterObject == NULL)
        return NULL;
    RGE_Static_Object *object = masterObject->make_new_obj(this, x, y, z);
    if (state >= 7)
        object->flagForDeletion();
    else if (state > 2)
        object->kill();
    else
        object->setFacing(facing);
    return object;
}

// 0x7507c0
void WorldPlayerBase::teamModifyOwnMasterObjects(short id, short objectClass, float amount, unsigned char attribute)
{
    for (int i = 1; i < m_world->m_players.end() - m_world->m_players.begin(); i++) {
        WorldPlayer *player = m_world->m_players[i].get();
        if (player != NULL && m_relations[i] == 0 && player->getRelationWith(this) == 0)
            player->ModifyOwnMasterObjects(id, objectClass, amount, attribute);
    }
}

// 0x750850
void WorldPlayerBase::teamModifyOwnMasterObjectsDelta(short id, short objectClass, float amount, unsigned char attribute)
{
    for (int i = 1; i < m_world->m_players.end() - m_world->m_players.begin(); i++) {
        WorldPlayer *player = m_world->m_players[i].get();
        if (player != NULL && m_relations[i] == 0 && player->getRelationWith(this) == 0)
            player->ModifyOwnMasterObjectsDelta(id, objectClass, amount, attribute);
    }
}

// 0x7508e0
void WorldPlayerBase::teamModifyOwnMasterObjectsPercent(short id, short objectClass, float amount, unsigned char attribute)
{
    for (int i = 1; i < m_world->m_players.end() - m_world->m_players.begin(); i++) {
        WorldPlayer *player = m_world->m_players[i].get();
        if (player != NULL && m_relations[i] == 0 && player->getRelationWith(this) == 0)
            player->ModifyOwnMasterObjectsPercent(id, objectClass, amount, attribute);
    }
}

// 0x750970
// Each of its objects of the master (alive, then +0x1c's) changes before the
// master itself; by class, every master of the class in turn.
void WorldPlayerBase::ModifyOwnMasterObjects(short id, short objectClass, float amount, unsigned char attribute)
{
    if (id >= 0 && id < m_masterObjectCount) {
        if (m_masterObjects[id] != NULL) {
            if (m_objects != NULL) {
                for (int i = 0; i < m_objects->m_count; i++) {
                    RGE_Static_Object *object = m_objects->m_list[i];
                    if (object->m_master == m_masterObjects[id])
                        object->modifyAttribute(amount, attribute);
                }
            }
            if (m_sleepingObjects != NULL) {
                for (int i = 0; i < m_sleepingObjects->m_count; i++) {
                    RGE_Static_Object *object = m_sleepingObjects->m_list[i];
                    if (object->m_master == m_masterObjects[id])
                        object->modifyAttribute(amount, attribute);
                }
            }
            m_masterObjects[id]->setAttribute(amount, attribute);
        }
    } else if (objectClass >= 0) {
        for (int j = 0; j < m_masterObjectCount; j++) {
            if (m_masterObjects[j] != NULL && m_masterObjects[j]->m_objectClass == objectClass) {
                if (m_objects != NULL) {
                    for (int i = 0; i < m_objects->m_count; i++) {
                        RGE_Static_Object *object = m_objects->m_list[i];
                        if (object->m_master == m_masterObjects[j])
                            object->modifyAttribute(amount, attribute);
                    }
                }
                if (m_sleepingObjects != NULL) {
                    for (int i = 0; i < m_sleepingObjects->m_count; i++) {
                        RGE_Static_Object *object = m_sleepingObjects->m_list[i];
                        if (object->m_master == m_masterObjects[j])
                            object->modifyAttribute(amount, attribute);
                    }
                }
                m_masterObjects[j]->setAttribute(amount, attribute);
            }
        }
    }
}

// 0x750b70
// As ModifyOwnMasterObjects, the attribute raised by the amount.
void WorldPlayerBase::ModifyOwnMasterObjectsDelta(short id, short objectClass, float amount, unsigned char attribute)
{
    if (id >= 0 && id < m_masterObjectCount) {
        if (m_masterObjects[id] != NULL) {
            if (m_objects != NULL) {
                for (int i = 0; i < m_objects->m_count; i++) {
                    RGE_Static_Object *object = m_objects->m_list[i];
                    if (object->m_master == m_masterObjects[id])
                        object->modifyAttributeDelta(amount, attribute);
                }
            }
            if (m_sleepingObjects != NULL) {
                for (int i = 0; i < m_sleepingObjects->m_count; i++) {
                    RGE_Static_Object *object = m_sleepingObjects->m_list[i];
                    if (object->m_master == m_masterObjects[id])
                        object->modifyAttributeDelta(amount, attribute);
                }
            }
            m_masterObjects[id]->addAttribute(amount, attribute);
        }
    } else if (objectClass >= 0) {
        for (int j = 0; j < m_masterObjectCount; j++) {
            if (m_masterObjects[j] != NULL && m_masterObjects[j]->m_objectClass == objectClass) {
                if (m_objects != NULL) {
                    for (int i = 0; i < m_objects->m_count; i++) {
                        RGE_Static_Object *object = m_objects->m_list[i];
                        if (object->m_master == m_masterObjects[j])
                            object->modifyAttributeDelta(amount, attribute);
                    }
                }
                if (m_sleepingObjects != NULL) {
                    for (int i = 0; i < m_sleepingObjects->m_count; i++) {
                        RGE_Static_Object *object = m_sleepingObjects->m_list[i];
                        if (object->m_master == m_masterObjects[j])
                            object->modifyAttributeDelta(amount, attribute);
                    }
                }
                m_masterObjects[j]->addAttribute(amount, attribute);
            }
        }
    }
}

// 0x750d70
// As ModifyOwnMasterObjects, the attribute multiplied by the amount.
void WorldPlayerBase::ModifyOwnMasterObjectsPercent(short id, short objectClass, float amount, unsigned char attribute)
{
    if (id >= 0 && id < m_masterObjectCount) {
        if (m_masterObjects[id] != NULL) {
            if (m_objects != NULL) {
                for (int i = 0; i < m_objects->m_count; i++) {
                    RGE_Static_Object *object = m_objects->m_list[i];
                    if (object->m_master == m_masterObjects[id])
                        object->modifyAttributePercent(amount, attribute);
                }
            }
            if (m_sleepingObjects != NULL) {
                for (int i = 0; i < m_sleepingObjects->m_count; i++) {
                    RGE_Static_Object *object = m_sleepingObjects->m_list[i];
                    if (object->m_master == m_masterObjects[id])
                        object->modifyAttributePercent(amount, attribute);
                }
            }
            m_masterObjects[id]->multiplyAttribute(amount, attribute);
        }
    } else if (objectClass >= 0) {
        for (int j = 0; j < m_masterObjectCount; j++) {
            if (m_masterObjects[j] != NULL && m_masterObjects[j]->m_objectClass == objectClass) {
                if (m_objects != NULL) {
                    for (int i = 0; i < m_objects->m_count; i++) {
                        RGE_Static_Object *object = m_objects->m_list[i];
                        if (object->m_master == m_masterObjects[j])
                            object->modifyAttributePercent(amount, attribute);
                    }
                }
                if (m_sleepingObjects != NULL) {
                    for (int i = 0; i < m_sleepingObjects->m_count; i++) {
                        RGE_Static_Object *object = m_sleepingObjects->m_list[i];
                        if (object->m_master == m_masterObjects[j])
                            object->modifyAttributePercent(amount, attribute);
                    }
                }
                m_masterObjects[j]->multiplyAttribute(amount, attribute);
            }
        }
    }
}

// 0x750f70
// The population's room (4) is 500 for Gaia's kind of player (1) and never
// below the game's limit for the others; a computer's escrow of a resource
// (0 to 3) follows its percentage of a positive amount, and never exceeds the
// resource (0 for a debt).
void WorldPlayerBase::setAttributeValue(short attribute, float value)
{
    if (attribute >= 0 && attribute < m_attributeCount) {
        m_attributes[attribute] = value;
        if (attribute == 4) {
            if (m_type == 1) {
                m_attributes[4] = 500.0f;
            } else if (value < (float)g_game->getGameOptions().pointer->mPopulationLimit) {
                m_attributes[4] = (float)g_game->getGameOptions().pointer->mPopulationLimit;
            }
        }
        if (m_type == 3 && (attribute == 0 || attribute == 1 || attribute == 2 || attribute == 3)) {
            if (value > 0.0f && m_escrowPercentage[attribute] > 0.0f)
                m_escrow[attribute] = m_escrowPercentage[attribute] * value;
            if (m_escrow[attribute] > m_attributes[attribute]) {
                if (m_attributes[attribute] < 0.0f)
                    m_escrow[attribute] = 0.0f;
                else
                    m_escrow[attribute] = m_attributes[attribute];
            }
        }
    }
}

// 0x751120
void WorldPlayerBase::createVictoryConditions()
{
    m_victoryConditions = new RGE_Victory_Conditions(this);
}

// 0x7511b0
int WorldPlayerBase::popViewPosition()
{
    if (m_viewStackSize <= 0)
        return 0;
    int top = m_viewStackSize - 1;
    m_viewStackSize = top;
    m_viewX = m_viewStack[top].x;
    m_viewY = m_viewStack[top].y;
    return 1;
}

// 0x7511f0
// The order passed on to the unit's AI, when the unit is there, has one
// and is the player's.
void WorldPlayerBase::aiOrder(int issuer, int unit, int order, int target, int targetPlayer, float x, float y, float z,
                              float range, int isImmediate, int atFront, int priority)
{
    RGE_Static_Object *object = m_world->getObject(unit);
    if (object != NULL && object->getUnitAI() != NULL && object->m_owner->m_index == m_index)
        object->getUnitAI()->order(issuer, order, target, targetPlayer, x, y, z, range, isImmediate, atFront, priority);
}

// 0x751280
void WorldPlayerBase::addWaypoints(int object, unsigned short (*waypoints)[3], int count)
{
    RGE_Static_Object *found = m_world->getObject(object);
    if (found != NULL) {
        for (int i = 0; i < count; i++)
            found->addWaypoint((float)waypoints[i][0], (float)waypoints[i][1], (float)waypoints[i][2]);
    }
}

// 0x751300
unsigned char WorldPlayerBase::getRelationWith(WorldPlayerBase *other)
{
    return getRelation(WorldPlayerIndexIncludingGaia(other->m_index));
}

// 0x751320
unsigned char WorldPlayerBase::getRelation(WorldPlayerIndexIncludingGaia other)
{
    return m_relations[other.m_value];
}

// 0x751330
void WorldPlayerBase::releaseEscrow(int resource)
{
    if (resource == 0 || resource == 1 || resource == 2 || resource == 3)
        m_escrow[resource] = 0.0f;
}

// 0x751360
void WorldPlayerBase::remakeVisibleMap()
{
    if (m_visibleMap != NULL)
        delete m_visibleMap;
    m_visibleMap = new RGE_Visible_Map(m_world->m_map, this);
}

// 0x751420
void WorldPlayerBase::removeObject(RGE_Static_Object *object, int alive, int doppleganger, RGE_Static_Object **entry)
{
    changeObjectCount(object->m_master->m_id, -1);
    changeFinishedObjectCount(object->m_master->m_id, -1);
    RGE_Player_Object_List *list;
    if (alive)
        list = m_sleepingObjects;
    else if (doppleganger)
        list = m_dopplegangerObjects;
    else
        list = m_objects;
    list->remove(object, entry);
    m_world->removeObject(object->m_id);
}

// 0x751480
void WorldPlayerBase::clearSelection()
{
    m_groups[0] = -1;
    m_groups[1] = -1;
    m_groups[2] = -1;
    m_groups[3] = -1;
    m_groups[4] = -1;
    m_groups[5] = -1;
    m_groups[6] = -1;
    m_selectionCount = 0;
    m_selectedObject = NULL;
    for (int i = 0; i < 0x3c; i++)
        m_selection[i] = NULL;
    for (int i = 0; i < 0x7f; i++)
        unk_0x258[i] = 0;
}

// 0x7514f0
// Its marker checked success-if, failure-else
// (elsegreedy.py); also scenario_postload and postsave.
// Two of the marker checks (the others do not move it or drop it) written RESULT_CHECK_ELSE (the success in the
// `if`, the failure in the `else`, out of line at the end: elsegreedy.py).
// The player's second part of a saved game (the Definitive Edition's
// save2): which of its master objects it has (a 1 or a 0 for each), each
// one's small save between markers, then what it sees, its unit lists and
// its three lists of objects.
Result WorldPlayerBase::save2(Stream *outfile)
{
    RESULT_CHECK_ELSE(writePlayerMarker(outfile, "WriteMarker1", g_writeMarker1));
    RESULT_CHECK(outfile->Write(&m_masterObjectCount, 4));
    if (m_masterObjectCount > 0) {
        std::vector<int> exists;
        exists.reserve(m_masterObjectCount);
        for (int i = 0; i < m_masterObjectCount; i++)
            exists.push_back(m_masterObjects[i] != NULL ? 1 : 0);
        RESULT_CHECK(outfile->Write(exists.data(), exists.size() * 4));
        RESULT_CHECK_ELSE(writePlayerMarker(outfile, "WriteMarker1", g_writeMarker1));
        for (short i = 0; i < m_masterObjectCount; i++) {
            if (m_masterObjects[i] != NULL) {
                RESULT_CHECK(writePlayerMarker(outfile, "WriteMarker2", g_writeMarker2));
                RESULT_CHECK(m_masterObjects[i]->small_save(outfile));
                RESULT_CHECK(writePlayerMarker(outfile, "WriteMarker3", g_writeMarker3));
            }
        }
    }
    RESULT_CHECK_ELSE(writePlayerMarker(outfile, "WriteMarker1", g_writeMarker1));
    RESULT_CHECK(m_visibleMap->save(outfile));
    RESULT_CHECK(m_visibleResources->save(outfile));
    RESULT_CHECK_ELSE(writePlayerMarker(outfile, "WriteMarker1", g_writeMarker1));
    RESULT_CHECK(m_objects->save(outfile));
    RESULT_CHECK(writePlayerMarker(outfile, "WriteMarker1", g_writeMarker1));
    RESULT_CHECK(m_sleepingObjects->save(outfile));
    RESULT_CHECK(writePlayerMarker(outfile, "WriteMarker1", g_writeMarker1));
    RESULT_CHECK(m_dopplegangerObjects->save(outfile));
    RESULT_CHECK(writePlayerMarker(outfile, "WriteMarker1", g_writeMarker1));
    return Result("", 0);
}

// 0x73a710 (its address lies in front of WorldPlayer's code; the name is
// ours, the text "readMarker" the original's)
Result readPlayerMarker(Stream *stream, const char *name, float sinceVersion, unsigned char marker)
{
    if (sinceVersion > g_readVersion)
        return Result("", 0);
    unsigned char read;
    RESULT_CHECK(SRead("", 0, "&readMarker", stream, &read));
    if (read != marker)
        return Result(0, "", 0, "%s Read marker failed %d != %d", name, (int)read, (int)marker);
    return Result("", 0);
}

// 0x73a890 (its address lies in front of WorldPlayer's code; the name is
// ours, the text "writeMarker" the original's)
Result writePlayerMarker(Stream *outfile, const char *name, unsigned char marker)
{
    RESULT_CHECK(SWrite("", 0, "writeMarker", outfile, &marker));
    return Result("", 0);
}

// 0x751f80
// The player's own part of a saved game (the Definitive Edition's save):
// its kind, its relations and unit diplomacy, its name, its attributes, the
// view and its places, its civilization, its counts of objects, the AI's
// settings, the formations, the escrow, the view's scroll and the
// selection (each object by its number, -1 for an empty place), with the
// markers a load checks between the parts. Each relation is written under
// the name "r", the executable's text (strscan; not "*itr").
Result WorldPlayerBase::save(Stream *outfile)
{
    RESULT_CHECK(SWriteWithTypeConversion<char>("", 0, "getType()", outfile, &m_type));
    RESULT_CHECK(writePlayerMarker(outfile, "WriteMarker1", g_writeMarker1));
    for (unsigned char *relation = m_relations.data(); relation != m_relations.data() + m_relations.size(); relation++)
        RESULT_CHECK(SWrite("", 0, "r", outfile, relation));
    RESULT_CHECK(SWrite("", 0, "unitDiplomacy", outfile, &m_unitDiplomacy));
    RESULT_CHECK(outfile->Write(&m_alliedLOSEnable, 4));
    RESULT_CHECK(outfile->Write(&m_alliedVictory, 1));
    RESULT_CHECK(m_name.WriteShortLengthIncludesNullTerminator(outfile));
    RESULT_CHECK(writePlayerMarker(outfile, "WriteMarker2", g_writeMarker2));
    RESULT_CHECK(outfile->Write(&m_attributeCount, 4));
    RESULT_CHECK(writePlayerMarker(outfile, "WriteMarker3", g_writeMarker3));
    if (m_attributeCount > 0)
        RESULT_CHECK(outfile->Write(m_attributes, m_attributeCount * 4));
    RESULT_CHECK(writePlayerMarker(outfile, "WriteMarker1", g_writeMarker1));
    RESULT_CHECK(outfile->Write(&m_viewX, 4));
    RESULT_CHECK(outfile->Write(&m_viewY, 4));
    RESULT_CHECK(outfile->Write(&m_viewStackSize, 4));
    for (int i = 0; i < m_viewStackSize; i++) {
        RESULT_CHECK(outfile->Write(&m_viewStack[i].x, 4));
        RESULT_CHECK(outfile->Write(&m_viewStack[i].y, 4));
    }
    RESULT_CHECK(outfile->Write(&m_mapX, 2));
    RESULT_CHECK(outfile->Write(&m_mapY, 2));
    RESULT_CHECK(outfile->Write(&m_culture, 1));
    int civilizationId = m_civilization.pointer->m_id;
    RESULT_CHECK(SWriteWithTypeConversion<char>("", 0, "getCivilization()->getId()", outfile, &civilizationId));
    RESULT_CHECK(outfile->Write(&m_gameStatus, 1));
    unsigned char flags = m_hasDropped * 2 | m_hasResigned;
    RESULT_CHECK(outfile->Write(&flags, 1));
    RESULT_CHECK(writePlayerMarker(outfile, "WriteMarker1", g_writeMarker1));
    unsigned char colorId;
    if (m_color == NULL)
        colorId = 0;
    else
        colorId = static_cast<unsigned char>(m_color->m_id);
    RESULT_CHECK(outfile->Write(&colorId, 1));
    RESULT_CHECK(writePlayerMarker(outfile, "WriteMarker1", g_writeMarker1));
    RESULT_CHECK(outfile->Write(&m_pathingAttemptCapValue, 4));
    RESULT_CHECK(outfile->Write(&m_pathingDelayCapValue, 4));
    RESULT_CHECK(outfile->Write(m_masterCounts, 0xaf0));
    RESULT_CHECK(outfile->Write(m_classCounts, 200));
    RESULT_CHECK(outfile->Write(m_finishedMasterCounts, 0xaf0));
    RESULT_CHECK(outfile->Write(m_finishedClassCounts, 200));
    RESULT_CHECK(outfile->Write(&m_unitCount, 2));
    RESULT_CHECK(outfile->Write(&m_buildingCount, 2));
    RESULT_CHECK(outfile->Write(&m_finishedUnitCount, 2));
    RESULT_CHECK(outfile->Write(&m_finishedBuildingCount, 2));
    RESULT_CHECK(outfile->Write(&m_lineRatio, 4));
    RESULT_CHECK(outfile->Write(&m_columnRatio, 4));
    RESULT_CHECK(outfile->Write(&m_minColumnDistance, 4));
    RESULT_CHECK(outfile->Write(&m_columnToLineDistance, 4));
    RESULT_CHECK(outfile->Write(&m_autoFormations, 4));
    RESULT_CHECK(outfile->Write(&m_formationInfluenceDistance, 4));
    RESULT_CHECK(outfile->Write(&m_breakAutoFormationsBySpeed, 4));
    RESULT_CHECK(outfile->Write(m_pendingDebit, 0x10));
    RESULT_CHECK(outfile->Write(m_escrow, 0x10));
    RESULT_CHECK(outfile->Write(m_escrowPercentage, 0x10));
    RESULT_CHECK(outfile->Write(&m_scrollVectorX, 4));
    RESULT_CHECK(outfile->Write(&m_scrollVectorY, 4));
    RESULT_CHECK(outfile->Write(&m_scrollTargetX, 4));
    RESULT_CHECK(outfile->Write(&m_scrollTargetY, 4));
    RESULT_CHECK(outfile->Write(&m_scrollStartX, 4));
    RESULT_CHECK(outfile->Write(&m_scrollStartY, 4));
    RESULT_CHECK(outfile->Write(&m_scrollTotalDistance, 4));
    RESULT_CHECK(outfile->Write(&m_scrollTraveled, 4));
    RESULT_CHECK(outfile->Write(&m_easiestReactionPercentage, 4));
    RESULT_CHECK(outfile->Write(&m_easierReactionPercentage, 4));
    RESULT_CHECK(outfile->Write(&m_taskUngroupedSoldiersFlag, 1));
    RESULT_CHECK(outfile->Write(&m_mayAttackWalls, 1));
    RESULT_CHECK(outfile->Write(&m_livestockOnlyToTC, 1));
    RESULT_CHECK(outfile->Write(&m_disableBuildHelp, 1));
    RESULT_CHECK(outfile->Write(&m_localTargetingMode, 4));
    RESULT_CHECK(outfile->Write(&m_targetingFactorScalar, 4));
    RESULT_CHECK(outfile->Write(&m_nameMode, 4));
    RESULT_CHECK(outfile->Write(&m_selectionCount, 4));
    if (m_selectionCount > 0) {
        RESULT_CHECK(outfile->Write(&m_selectedObject->m_id, 4));
        RESULT_CHECK(outfile->Write(&m_selectionAbilities, 4));
        for (int i = 0; i < m_selectionCount; i++) {
            if (m_selection[i] != NULL) {
                RESULT_CHECK(outfile->Write(&m_selection[i]->m_id, 4));
            } else {
                int none = -1;
                RESULT_CHECK(outfile->Write(&none, 4));
            }
        }
    }
    RESULT_CHECK(writePlayerMarker(outfile, "WriteMarker1", g_writeMarker1));
    return Result("", 0);
}

// 0x753530
// The player's information once every player has written its part: its
// victory conditions' save.
Result WorldPlayerBase::save_info(Stream *outfile)
{
    {
        const Result checked = m_victoryConditions->save(outfile);
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    return Result("", 0);
}

// 0x753690
// 0.969 (the relation a one-byte array, under the
// cookie as the executable keeps it, and the allied victory's byte declared
// outside its test, so that the compiler gives it a slot of its own where
// it shared the relation's).
// Versions up to 1.05 keep this with the player: its name (kept only when it
// has none), its view, whether it wins with its allies, its attributes, its
// relations (dropped unless a playing comm player has a team above 1) and
// its victory conditions, made anew. The later versions' is slot 22.
Result WorldPlayerBase::scenario_load(Stream *infile, float version, bool runningScenarioEditor)
{
    if (version <= 1.05) {
        String newName;
        RESULT_CHECK(newName.ReadShortLengthIncludesNullTerminator(infile));
        if (m_name.Length() == 0)
            m_name = newName;
        RESULT_CHECK(infile->Read(&m_viewX, 4));
        RESULT_CHECK(infile->Read(&m_viewY, 4));
        RESULT_CHECK(infile->Read(&m_mapX, 2));
        RESULT_CHECK(infile->Read(&m_mapY, 2));
        BOOL teams = FALSE;
        if (!runningScenarioEditor) {
            std::vector<CommPlayer *> players = getCommPlayers();
            for (CommPlayer *player : players) {
                if (player->isPlaying() && player->getTeam() > 1) {
                    teams = TRUE;
                    break;
                }
            }
        }
        bool alliedVictory;
        if (version > 1.0) {
            RESULT_CHECK(infile->Read(&alliedVictory, 1));
            if (!teams)
                m_alliedVictory = alliedVictory;
        }
        m_alliedLOSEnable = 0;
        if (m_attributeCount > 0)
            RESULT_CHECK(infile->Read(m_attributes, 0x74));
        m_unitDiplomacy[0] = 0;
        short count;
        RESULT_CHECK(infile->Read(&count, 2));
        for (short i = 0; i < count; i++) {
            unsigned char relation[1];
            RESULT_CHECK(infile->Read(relation, 1));
            if (teams) {
                WorldPlayer *player = m_world->getPlayerByScenarioIndex(WorldPlayerIndexIncludingGaia((int)i));
                if (player != NULL) {
                    int index = player->m_index;
                    m_relations[index] = relation[0];
                    if (this == player)
                        m_unitDiplomacy[index] = 1;
                    else if (relation[0] == 0)
                        m_unitDiplomacy[index] = 2;
                    else
                        m_unitDiplomacy[index] = (relation[0] != 1) + 3;
                }
            }
        }
        if (version > 1.08)
            RESULT_CHECK(SRead("", 0, "& unitDiplomacy", infile, &m_unitDiplomacy));
        if (m_victoryConditions != NULL)
            delete m_victoryConditions;
        RESULT_CHECK(load_victory(infile, 1, 0));
        }
        return Result("", 0);
    }

// 0x753c00
// 0.789 with the teams' flag and the places' count as
// one-element arrays (lever ag, arr3 --wide).
// The victory's version test in the executable's sense,
// the scenario's flag as an int, the allied
// victory's byte a bool, `version >= 1.08` as the executable's compare, and
// the teams' loop by iterator: the reads, calls and stores match; frame
// slots (the two results' slots the other way round) and failure paths
// differ. A copy of the count for the loops changes nothing.
// Tried: scenario_load's lever (the allied victory's byte declared
// outside its test: 0.734) and the name in a block of its own (0.638); the
// executable keeps the two bytes under its first result, the name and the
// first check's result below them.
// The test of 1.13 is the executable's single-precision one (comiss;
// in double, 1.13f falls short and the colour goes unread in a browser).
// What slot 21 writes: the name (kept only when it has none), the view,
// whether it wins with its allies, then its attributes up to version 1.06,
// its relations and unit diplomacy (dropped when a playing comm player of a
// game not in the editor's mode has a team above 1 and the scenario lets
// teams be changed), from 1.13 its colour (not Gaia's), and its victory
// conditions, made anew.
Result WorldPlayerBase::scenario_postload(Stream *infile, TribeScenario *scenario, float version)
{
    String newName;
    RESULT_CHECK_ELSE(newName.ReadShortLengthIncludesNullTerminator(infile));
    if (m_name.Length() == 0)
        m_name = newName;
    RESULT_CHECK(infile->Read(&m_viewX, 4));
    RESULT_CHECK(infile->Read(&m_viewY, 4));
    RESULT_CHECK(infile->Read(&m_mapX, 2));
    RESULT_CHECK(infile->Read(&m_mapY, 2));
    int canChangeTeams = true;
    BOOL teams[1] = {FALSE};
    if (g_game->world.get() != NULL)
        canChangeTeams = scenario->m_playersChooseTeams;
    if (g_game->prog_mode.pointer->m_mode != 4 && canChangeTeams) {
        std::vector<CommPlayer *> players = getActiveCommPlayers();
        for (std::vector<CommPlayer *>::iterator it = players.begin(); it != players.end(); ++it) {
            if ((*it)->getTeam() > 1)
                teams[0] = TRUE;
        }
    }
    if (version > 1.0) {
        bool alliedVictory;
        RESULT_CHECK(infile->Read(&alliedVictory, 1));
        if (!teams[0])
            m_alliedVictory = alliedVictory;
    }
    if (version <= 1.06 && m_attributeCount > 0)
        RESULT_CHECK(infile->Read(m_attributes, 0x74));
    unsigned int scenarioPlayerCount[1] = {0xffffffff};
    RESULT_CHECK(ReadWithTypeConversion<short>("", 0, "& scenarioPlayerCount", infile, scenarioPlayerCount));
    for (unsigned int i = 0; i < scenarioPlayerCount[0]; i++) {
        unsigned char relation;
        RESULT_CHECK(infile->Read(&relation, 1));
        if (!teams[0]) {
            WorldPlayer *player = m_world->getPlayerByScenarioIndex(WorldPlayerIndexIncludingGaia(i));
            if (player != NULL) {
                int index = player->m_index;
                m_relations[index] = relation;
                if (player->m_index == 0)
                    m_unitDiplomacy[index] = 0;
                else if (player->isViewedPlayer())
                    m_unitDiplomacy[index] = 1;
                else if (relation == 0)
                    m_unitDiplomacy[index] = 2;
                else
                    m_unitDiplomacy[index] = (relation != 1) + 3;
            }
        }
    }
    if (version >= 1.08) {
        int tempDiplomacy[9];
        RESULT_CHECK(SRead("", 0, "& temp_unitDiplomacy", infile, &tempDiplomacy));
        if (!teams[0]) {
            for (unsigned int i = 0; i < scenarioPlayerCount[0]; i++) {
                WorldPlayer *player = m_world->getPlayerByScenarioIndex(WorldPlayerIndexIncludingGaia(i));
                if (player != NULL)
                    m_unitDiplomacy[player->m_index] = tempDiplomacy[i];
            }
        }
    }
    if (version >= 1.13f) {
        int colorTableId;
        RESULT_CHECK(SRead("", 0, "&color_table_id", infile, &colorTableId));
        if (m_index != 0)
            setColor(colorTableId);
    }
    if (m_victoryConditions != NULL)
        delete m_victoryConditions;
    if (version >= 1.09)
        RESULT_CHECK(load_victory(infile, 1, 1))
    else
        RESULT_CHECK(load_victory(infile, 1, 0));
    return Result("", 0);
}

// 0x754300
// What slot 22 reads.
Result WorldPlayerBase::scenario_postsave(Stream *outfile)
{
    RESULT_CHECK_ELSE(m_name.WriteShortLengthIncludesNullTerminator(outfile));
    RESULT_CHECK(outfile->Write(&m_viewX, 4));
    RESULT_CHECK(outfile->Write(&m_viewY, 4));
    RESULT_CHECK(outfile->Write(&m_mapX, 2));
    RESULT_CHECK(outfile->Write(&m_mapY, 2));
    RESULT_CHECK(outfile->Write(&m_alliedVictory, 1));
    short numPlayers = (short)(m_world->m_players.end() - m_world->m_players.begin());
    RESULT_CHECK(SWrite("", 0, "getWorld()->getNumPlayers()", outfile, &numPlayers));
    for (unsigned char *relation = m_relations.data(); relation != m_relations.data() + m_relations.size(); relation++)
        RESULT_CHECK(SWrite("", 0, "r", outfile, relation));
    RESULT_CHECK(SWrite("", 0, "unitDiplomacy", outfile, &m_unitDiplomacy));
    int colorTableId = getEntryNumber();
    RESULT_CHECK(outfile->Write(&colorTableId, 4));
    RESULT_CHECK(m_victoryConditions->save(outfile));
    return Result("", 0);
}

// 0x754770 (the linker's one body of a success of one argument)
Result WorldPlayerBase::scenario_save(Stream *outfile)
{
    return Result("", 0);
}

// 0x7547f0
// The objects of the group added to the selection (emptied first when it is
// another's or of another level); one in a carrier is only taken when none
// else could be.
int WorldPlayerBase::selectGroup(int group)
{
    if ((unsigned int)(group - 1) > 9)
        return 0;
    RGE_Static_Object *carrier = NULL;
    int added = 0;
    int first = 1;
    unsigned int flag = RGE_Static_Object::getSelectFlags(group);
    for (int i = 0; i < m_objects->m_count; i++) {
        RGE_Static_Object *object = m_objects->m_list[i];
        if ((flag & object->getGroups()) != 0) {
            if (object->m_carrier != NULL) {
                if (carrier == NULL)
                    carrier = object->m_carrier;
            } else if (first) {
                if (m_selectedObject != NULL &&
                    (m_selectedObject->m_owner != this || getLowestSelectLevel() != object->m_master->m_selectLevel))
                    deselectAll();
                if (addToSelection(object, 1) != 0) {
                    added++;
                    first = 0;
                }
            } else {
                if (addToSelection(object, 0) != 0)
                    added++;
            }
        }
    }
    if ((added == 0 && carrier != NULL && addToSelection(carrier, 1) == 0) || first)
        return 0;
    return 1;
}

// 0x754910
int WorldPlayerBase::selectObject(RGE_Static_Object *object, int changed)
{
    if (object == NULL)
        return 0;
    if (!(object->m_selectionFlags & 1)) {
        if (!addToSelection(object, changed))
            return 0;
        if (object->m_owner == this) {
            int number = object->getNextGroup(0);
            unsigned int flags = RGE_Static_Object::getSelectFlags(number);
            int group = -1;
            if (object->isInFormation() != 0)
                group = object->m_unitGroupId;
            if (number > 20 || group != -1) {
                for (int i = 0; i < m_objects->m_count; i++) {
                    RGE_Static_Object *other = m_objects->m_list[i];
                    if (other != object && !(other->m_selectionFlags & 1) && other->m_state <= 2
                        && ((number != 0 && (other->getGroups() & flags) == flags)
                            || (group != -1 && other->m_unitGroupId == group))
                        && !addToSelection(other, 0))
                        break;
                }
            }
            m_selectedObject = object;
        }
    }
    return 1;
}

// 0x754a20
int WorldPlayerBase::addToSelection(RGE_Static_Object *object, int changed)
{
    if (object == NULL)
        return 0;
    g_recentTargetId = -1;
    g_pointerOnTarget = 0;
    short id = object->m_master->m_id;
    if (id != 0x2d && id != 0x54 && m_world->m_map->m_fogFlag && m_visibleMap->get_visible((int)object->m_x, (int)object->m_y) != 15
        && (object->m_master->m_masterType < 50 || ((RGE_Combat_Object *)object)->m_multiUnifiedPoints == 0
            || (((RGE_Combat_Object *)object)->m_visibility & g_viewVisibleMask) == 0))
        return 0;
    if (object->m_selectionFlags & 1) {
        if (object->m_selectionFlags & 8) {
            object->m_selectionFlags = 1;
            if (changed && object->m_state <= 2 && object->m_master->m_selectionSound != NULL) {
                WorldPlayerBase *owner = object->m_owner;
                if (owner == this || owner->m_index == 0)
                    object->m_master->m_selectionSound->play(1, 0, 0, owner->m_civilization.pointer->m_id,
                                                             owner->m_culture);
            }
        }
        return 1;
    }
    if (m_selectionCount >= 0x3c)
        return 0;
    m_selection[m_selectionCount] = object;
    m_selectionCount++;
    m_selectedObject = object;
    object->m_selectionFlags = 1;
    if (changed && object->m_state <= 2 && object->m_master->m_selectionSound != NULL) {
        WorldPlayerBase *owner = object->m_owner;
        if (owner == this || owner->m_index == 0)
            object->m_master->m_selectionSound->play(1, 0, 0, owner->m_civilization.pointer->m_id, owner->m_culture);
    }
    if (object->isInFormation() != 0) {
        int group = object->m_unitGroupId;
        if (group != -1) {
            for (int i = 0; i < m_objects->m_count; i++) {
                if (m_selectionCount >= 0x3c)
                    break;
                RGE_Static_Object *other = m_objects->m_list[i];
                if (other != NULL && other != object && !(other->m_selectionFlags & 1) && other->isInFormation() != 0
                    && other->m_unitGroupId == group) {
                    m_selection[m_selectionCount] = other;
                    m_selectionCount++;
                    other->m_selectionFlags = 1;
                }
            }
        }
    }
    return 1;
}

// 0x754c20
void WorldPlayerBase::sendAddWaypoints(int object, unsigned short (*waypoints)[3], int count)
{
    m_world->m_commands->sendAddWaypoints(WorldPlayerIndexIncludingGaia(m_index), object, waypoints, count);
}

// 0x754c50
bool WorldPlayerBase::vfunc_11(RGE_Static_Object *unit, RGE_Static_Object *target, float x, float y)
{
    RGE_Static_Object *units[1];
    units[0] = unit;
    m_world->m_commands->commandInteract(units, 1, target, x, y);
    return true;
}

// 0x754cb0
void WorldPlayerBase::unitOrder(int player, int unit, int kind, int target, int targetPlayer, float x, float y,
                                float z, float range, int isImmediate, int atFront, int priority)
{
    m_world->m_commands->queueAIOrder(player, player, unit, kind, target, (char)targetPlayer, x, y, z,
                                    range, (char)isImmediate, (char)atFront, (char)priority);
}

// 0x754d10
// 0.945: the same two stores; the executable reads the argument twice where
// this build keeps it in a register (layout only; the argument a class of
// its own, as the callers build it).
void WorldPlayerBase::setCivilization(CivilizationArgument civilization)
{
    m_civilization = civilization.pointer;
    m_masterPlayer = reinterpret_cast<RGE_Master_Player *>(m_world->m_masterPlayers[civilization.pointer->m_id]);
}

// 0x754d60
// The percentage kept to 0..100. Exact: the value
// taken first, then cut.
void WorldPlayerBase::setEscrowPercentage(int resource, int percent)
{
    if (resource == 0 || resource == 1 || resource == 2 || resource == 3) {
        int kept = percent;
        if (kept < 0)
            kept = 0;
        if (kept > 100)
            kept = 100;
        m_escrowPercentage[resource] = (float)kept / 100.0f;
    }
}

// 0x754db0
// Exact: the executable destroys the list through
// the vector's _Tidy kept out of line (0x43c4c0, LIBRARY_INSTANCE above).
void WorldPlayerBase::setScenarioPlayerIndex(ScenarioPlayerIndexNoGaia index)
{
    for (CommPlayer *player : getCommPlayers())
        player->setScenarioPlayerIndex(index);
}

// 0x754e50
void WorldPlayerBase::setAlliedVictory(unsigned char value)
{
    *(unsigned char *)&m_alliedVictory = value;
}

// 0x754e60
void WorldPlayerBase::setColor(int index)
{
    m_color = m_world->m_colorTables[index].pointer;
    updateDisplayColor();
}

// 0x754e90
void WorldPlayerBase::updateDisplayColor()
{
    m_displayColor = m_color;
    if (m_index != 0 && g_registryOptions->getNumberOption(8) == 0 && g_game->prog_mode.pointer->m_mode != 4) {
        BaseWorld *world = m_world;
        if (g_nullWorldPlayerIndex.m_value != world->m_localPlayerIndex) {
            WorldPlayer *viewed = world->m_players[world->m_localPlayerIndex].get();
            if (viewed != NULL) {
                unsigned char relation = viewed->m_relations[m_index];
                if (isViewedPlayer()) {
                    m_displayColor = world->m_colorTables[0].pointer;
                    return;
                }
                if (relation == 0) {
                    m_displayColor = world->m_colorTables[3].pointer;
                    return;
                }
                if (relation == 1) {
                    m_displayColor = world->m_colorTables[6].pointer;
                    return;
                }
                if (relation == 3)
                    m_displayColor = world->m_colorTables[1].pointer;
            }
        }
    }
}

// 0x754f70
// A new state (+0x35) taken unless it is the one it has, or the player is
// held (+0x36) and it is not 2. Out (2) and not held: the game's notice 6
// for the player; each comm player that plays it marked out in the game
// (+0x750 by its number) and, with +0x37, in +0x759 too; when it is this
// computer's player in a game of kind 1, the map flag set and the fog of
// war taken off.
void WorldPlayerBase::setGameStatus(int state)
{
    if ((unsigned char)state != m_gameStatus && (m_hasResigned == 0 || (unsigned char)state == 2)) {
        m_gameStatus = (unsigned char)state;
        if ((unsigned char)state == 2 && m_hasResigned == 0) {
            g_game->notify(6, m_index, 0, 0, 0);
            std::vector<CommPlayer *> commPlayers = getCommPlayers();
            for (CommPlayer *commPlayer : commPlayers) {
                int number = commPlayer->m_index.m_value + 1;
                g_game->player_resigned[number] = 1;
                if (m_hasDropped)
                    g_game->player_dropped[number] = 1;
                bool local = g_game->getGameOptions().pointer->mMultiPlayerKind == 1
                             && CommHandler::get()->getLocalPlayerNumber().m_value == (unsigned int)number;
                if (local) {
                    g_game->setMapVisible(1);
                    g_game->setFogOfWar(0);
                }
            }
        }
    }
}

// 0x755100
void WorldPlayerBase::setMapPosition(short x, short y)
{
    m_mapX = x;
    m_mapY = y;
}

// 0x755120
void WorldPlayerBase::seeAll()
{
    m_visibleMap->see_all();
}

// 0x755130
// 0.820, addressing only: the executable computes the entry's offset in
// +0x7c once (0x7c + 4 * other) and stores through it in each branch, and
// keeps `other` in a register for the objects' calls; the stores, their
// values, the test order and the calls are the same (a pointer to the entry
// and a store of `other` itself for Gaia both score lower).
void WorldPlayerBase::setRelation(WorldPlayerIndexIncludingGaia other, unsigned char relation)
{
    m_relations[other.m_value] = relation;
    if (other.m_value == 0)
        m_unitDiplomacy[other.m_value] = 0;
    else if (m_index == (int)other.m_value)
        m_unitDiplomacy[other.m_value] = 1;
    else if (relation == 0)
        m_unitDiplomacy[other.m_value] = 2;
    else
        m_unitDiplomacy[other.m_value] = (relation != 1) + 3;
    for (int i = 0; i < m_objects->m_count; i++)
        m_objects->m_list[i]->onRelationChanged(other.m_value, relation);
}

// 0x7551c0
// The places move down one with a byte-by-byte copy, as the executable does.
// The comm handler's +0xa24 (the watching player's view lock) is its command
// log's m_viewLock: through the member (the browser's
// CommHandler lies 4 bytes later there, so the raw offset missed it).
void WorldPlayerBase::setViewPosition(float x, float y, int force)
{
    if (m_world->isWatching() && g_commHandler->m_commandLog.m_viewLock != 0 &&
        force == 0 && m_world->m_gameState == 0)
        return;

    if (x < 0.0f)
        x = 0.0f;
    else if (m_world->m_map->m_widthF - 1.0f < x)
        x = m_world->m_map->m_widthF - 1.0f;
    if (y < 0.0f)
        y = 0.0f;
    else if (m_world->m_map->m_heightF - 1.0f < y)
        y = m_world->m_map->m_heightF - 1.0f;

    float deltaX = x - m_viewX;
    float deltaY = y - m_viewY;
    if (deltaX < -3.0f || deltaX > 3.0f || deltaY < -3.0f || deltaY > 3.0f) {
        if (m_viewStackSize == 10) {
            char *place = reinterpret_cast<char *>(m_viewStack);
            for (int i = 9 * sizeof(ViewPlace); i != 0; i--) {
                *place = place[sizeof(ViewPlace)];
                place++;
            }
            m_viewStackSize--;
        }
        if (m_viewStackSize >= 0) {
            m_viewStack[m_viewStackSize].x = m_viewX;
            m_viewStack[m_viewStackSize].y = m_viewY;
        }
        m_viewStackSize++;
        if (g_game->getMainView() != 0) {
            TRIBE_Main_View *view = dynamic_cast<TRIBE_Main_View *>(reinterpret_cast<Panel *>(g_game->getMainView()));
            if (view != NULL && view->m_visible != 0)
                view->stopSmoothScroll();
        }
    }
    m_viewX = x;
    m_viewY = y;
}

// 0x755370
void WorldPlayerBase::ungroupSelection()
{
    int found = 0;
    for (int i = 0; i < 0x3c; i++) {
        if (found >= m_selectionCount)
            return;
        if (m_selection[i] != NULL) {
            found++;
            m_selection[i]->vfunc_193(0);
        }
    }
}

// 0x7553c0
unsigned char WorldPlayerBase::getSelectionUnitLevel()
{
    unsigned char level = 0;
    int seen = 0;
    for (int i = 0; i < 0x3c; i++) {
        if (seen >= m_selectionCount)
            break;
        if (RGE_Static_Object *object = m_selection[i]) {
            if (seen != 0 && object->m_master->m_unitLevel != level)
                return 0;
            seen++;
            level = object->m_master->m_unitLevel;
        }
    }
    return level;
}

// 0x755430
void WorldPlayerBase::clearGroups()
{
    m_groups[0] = -1;
    m_groups[1] = -1;
    m_groups[2] = -1;
    m_groups[3] = -1;
}

// 0x755450
// Each selected object is told it is not (its +0x3a) until as many as were
// selected are found.
void WorldPlayerBase::deselectAll()
{
    if (m_selectionCount > 0) {
        m_selectedObject = NULL;
        int found = 0;
        for (int i = 0; i < 0x3c; i++) {
            if (found >= m_selectionCount)
                break;
            if (m_selection[i] != NULL) {
                m_selection[i]->m_selectionFlags = 0;
                found++;
                m_selection[i] = NULL;
            }
        }
        m_selectionCount = 0;
    }
}

// 0x7554a0
// The ones after it move down; when it was the object in front, the nearest
// selected before it (or itself, moved) takes its place.
void WorldPlayerBase::removeSelection(short index)
{
    RGE_Static_Object *object = m_selection[index];
    if (object == NULL)
        return;
    g_recentTargetId = 0;
    m_selection[index]->m_selectionFlags = 0;
    m_selection[index] = NULL;
    m_selectionCount--;
    int i = index;
    for (; i < m_selectionCount; i++)
        m_selection[i] = m_selection[i + 1];
    m_selection[i] = NULL;
    if (m_selectedObject == object) {
        m_selectedObject = NULL;
        for (int j = index; j >= 0; j--) {
            if (m_selection[j] != NULL) {
                m_selectedObject = m_selection[j];
                return;
            }
        }
    }
}

// 0x755540
// Looked for among as many as are selected.
void WorldPlayerBase::removeFromSelection(RGE_Static_Object *object)
{
    if (m_selectionCount > 0) {
        int found = 0;
        for (int i = 0; i < 0x3c; i++) {
            if (found >= m_selectionCount)
                break;
            if (m_selection[i] != NULL) {
                if (m_selection[i] == object) {
                    removeSelection(i);
                    return;
                }
                found++;
            }
        }
    }
}

// 0x755590
void WorldPlayerBase::update()
{
    updateScroll();
    // The turn's pathing attempts are cleared BEFORE the
    // objects update (the executable stores 0 at +0x1a6c between loading
    // m_objects and the call). Cleared after it, the count the units used
    // was gone when the player's groups (updated before this, in
    // BaseWorld's turn) looked at it next turn, so a group found attempts
    // the original had not and moved a turn early: hd-5.8.aoe2record's
    // first drift (turn 15000; objects parted at turn 14761). Same score
    // (1.000), the order 0.96 was the only sign.
    m_pathingAttempts = 0;
    m_objects->updateObjects();
    checkSelection();
    if (m_victoryConditions->update() == 1)
        setGameStatus(2);
    m_checksumsMade = false;
    if (m_visibleResources != NULL)
        m_visibleResources->addObjectsOnTiles(&m_exploredTiles);
}

// 0x7555f0
void WorldPlayerBase::changeFinishedObjectCount(unsigned int masterId, short delta)
{
    if (masterId <= 0x577) {
        RGE_Master_Static_Object *master = m_masterObjects[masterId];
        if (master != NULL) {
            if (master->m_unitLevel != 2 && master->m_unitLevel != 10)
                masterId = master->m_copyId;
            RGE_Master_Static_Object *counted = m_masterObjects[masterId];
            if (counted != NULL && masterId <= 0x577) {
                int countClass = 1;
                if (counted->m_masterType == 80) {
                    TRIBE_Master_Building_Object *building = static_cast<TRIBE_Master_Building_Object *>(counted);
                    if (building->m_stackUnitId != -1) {
                        masterId = building->m_stackUnitId;
                        if (m_masterObjects[masterId] == NULL)
                            return;
                        if ((int)masterId < 0 || (int)masterId >= 0x578)
                            return;
                    }
                    if (building->m_headUnit != -1 && building->m_annexUnits[0] == -1)
                        countClass = 0;
                }
                m_finishedMasterCounts[masterId] += delta;
                unsigned int objectClass = m_masterObjects[masterId]->m_objectClass;
                if (objectClass <= 99 && countClass) {
                    m_finishedClassCounts[objectClass] += delta;
                    RGE_Master_Static_Object *object = m_masterObjects[masterId];
                    if (object->m_masterType >= 70 && objectClass != 0x1b && objectClass != 0x27) {
                        short location = static_cast<TRIBE_Master_Combat_Object *>(object)->m_trainLocationId;
                        if (location == 0x76) {
                            m_finishedBuildingCount += delta;
                            return;
                        }
                        if (location != -1)
                            m_finishedUnitCount += delta;
                    }
                }
            }
        }
    }
}

// 0x755710
void WorldPlayerBase::updateDopplegangers()
{
    m_dopplegangerObjects->updateObjects();
    m_buildingTiles->update();
}

// 0x755730
void WorldPlayerBase::changeObjectCount(unsigned int masterId, short delta)
{
    if (masterId <= 0x577) {
        RGE_Master_Static_Object *master = m_masterObjects[masterId];
        if (master != NULL) {
            if (master->m_unitLevel != 2 && master->m_unitLevel != 10)
                masterId = master->m_copyId;
            RGE_Master_Static_Object *counted = m_masterObjects[masterId];
            if (counted != NULL && masterId <= 0x577) {
                int countClass = 1;
                if (counted->m_masterType == 80) {
                    TRIBE_Master_Building_Object *building = static_cast<TRIBE_Master_Building_Object *>(counted);
                    if (building->m_stackUnitId != -1) {
                        masterId = building->m_stackUnitId;
                        if (m_masterObjects[masterId] == NULL)
                            return;
                        if ((int)masterId < 0 || (int)masterId >= 0x578)
                            return;
                    }
                    if (building->m_headUnit != -1 && building->m_annexUnits[0] == -1)
                        countClass = 0;
                }
                m_masterCounts[masterId] += delta;
                unsigned int objectClass = m_masterObjects[masterId]->m_objectClass;
                if (objectClass <= 99 && countClass) {
                    m_classCounts[objectClass] += delta;
                    RGE_Master_Static_Object *object = m_masterObjects[masterId];
                    if (object->m_masterType >= 70 && objectClass != 0x1b && objectClass != 0x27) {
                        short location = static_cast<TRIBE_Master_Combat_Object *>(object)->m_trainLocationId;
                        if (location == 0x76) {
                            m_buildingCount += delta;
                            return;
                        }
                        if (location != -1)
                            m_unitCount += delta;
                    }
                }
            }
        }
    }
}

// 0x7558a0
void WorldPlayerBase::win()
{
    if (!m_gameStatus)
        setGameStatus(1);
}

// 0x7558b0
void WorldPlayerBase::winWithAllies()
{
    win();
    unsigned int count = m_world->m_players.size();
    for (unsigned int i = 1; i < count; i++) {
        if ((unsigned int)m_index == i)
            continue;
        if (m_alliedVictory && getRelation(WorldPlayerIndexIncludingGaia(i)) == 0) {
            WorldPlayer *other = m_world->m_players[i].get();
            if (other->getRelation(WorldPlayerIndexIncludingGaia(m_index)) == 0 && other->m_alliedVictory) {
                other->win();
                continue;
            }
        }
        m_world->m_players[i]->lose();
    }
}

// 0x755850
void WorldPlayerBase::checkSelection()
{
    short found = 0;
    for (short i = 0; i < 0x3c; i++) {
        if (found >= m_selectionCount)
            return;
        RGE_Static_Object *object = m_selection[i];
        if (object != NULL) {
            if (object->m_state < 7 && object->m_carrier == NULL)
                found++;
            else
                removeSelection(i);
        }
    }
}
