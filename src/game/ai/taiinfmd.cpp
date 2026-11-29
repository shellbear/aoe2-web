// taiinfmd.cpp: the game's information AI (taiinfmd.h).
//
// Original path: game/ai/taiinfmd.cpp (source anchor 0x4ffac0; the file runs
// from 0x4fa130 to 0x514ae0). Partly reconstructed: the constructor of a new
// game and the destructor, addTrackedType, setMainAI, the walls' plan
// (setWall), what the first pass sets (startGame), and the update (slot 12)
// with what it runs: the objects of the tiles explored seen, the fog's
// fraction, the intruders in the town; the load (0x4fa130), next to the
// save (0x50a4f0); what the destructor writes: the learnt game
// (saveLearnInfo) and the profile (saveProfile), and the learnt game read
// back (loadLearnInfo).
// Written since: what it remembers of the objects it sees
// (rememberObject, its type counts), the resources' lists (addResource),
// the nearest food the tactical AI's hunters ask for and the resources it
// passes over; the resource for a gatherer (findGatherTarget) and the
// nearest entry found again, the groups of object types the scripts name
// (getGroupFirstType, getGroupNextType), the boats, the explorers' tile;
// the objects near a tile counted, the trade place of a trader, the relic
// for a monk; the last of a group the player may make, the buildings to
// research and train at, the gates' places and the walls' lines and
// share built (the AI's facts); the wall rings' progress (the tactical
// AI's step 18), the nearest monastery; the dock place (findDockPlace)
// with the docks' zones and distance and the beach test it asks.
//
// Not written here (the compiler's):
//   0x500810               RgeStream's deleting destructor (its slot 1)
//   0x500890               the deleting destructor
// RgeStream's inline constructor and destructor and ManagedArray's
// constructor with a step are claimed where they lie (0x4fa0b0,
// 0x500560, 0x511ed0).

#include "game/ai/taiinfmd.h"

#include "ucs2utf8.h"
#include "keptoutofline.h"
#include "x87.h"

#include <algorithm>
#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "engine/core/strformat.h"
#include "game/ai/aibldmd.h"
#include "game/ai/aiconmd.h"
#include "game/ai/taimdmd.h"
#include "game/ai/taiscript.h"
#include "game/ai/unitaimodule.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "game/settings/playerprofile.h"
#include "game/settings/playerprofilemanager.h"
#include "game/settings/playerprofiles.h"
#include "game/world.h"
#include "game/world/worldplayer.h"
#include "game/world/worldplayerbase.h"
#include "m_s_obj.h"
#include "map.h"
#include "masterobject.h"
#include "obstructionmanager.h"
#include "obj_list.h"
#include "stat_obj.h"
#include "t_b_obj.h"
#include "tcommand.h"
#include "techtree.h"
#include "terrain.h"
#include "tmasterobject.h"
#include "zonemap.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/rgefile.h"
#include "engine/filesystem/rgestream.h"
#include "engine/serialize/stream.h"
#include "engine/serialize/streamserializer.h"

// A bit of a group's flags (+0x1f0) by its number: the executable shifts
// the word and tests its low bit, which an inline taking the number gives
// (lever cf).
static inline bool groupFlag(unsigned int flags, int bit)
{
    return (flags >> bit & 1) != 0;
}

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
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
// plain block, not do { } while (0): the compiler weighs the block's code as
// a loop's, and inlines more of Result's assignment and destruction than
// the executable does (as a block the load 0x4fa130's expansions match
// at 125 of 136 reads, against 80). An else after one needs braces.
#define LOAD_CHECK(expression)                 \
    {                                          \
        *result = (expression);                \
        if (result->failure)                   \
            return;                            \
    }

// A list of ids (a ManagedArray) the save wrote (its count, its values)
// read back: each id added unless it is there.
#define LOAD_LIST(list)                                    \
    {                                                      \
        int count;                                         \
        LOAD_CHECK(stream->Read(&count, 4));               \
        for (int j = 0; j < count; j++) {                  \
            int id;                                        \
            LOAD_CHECK(stream->Read(&id, 4));              \
            if (!(list).containsValue(id))                 \
                (list).append(id);                         \
        }                                                  \
    }

// The lesser of two (the operands evaluated again, as the macro of the
// Windows headers does).
#define LESSER(a, b) (((a) < (b)) ? (a) : (b))

// 0x4151a0 (static initialiser 167)
// The placement map (0xaddcb8, 480 by 480 tiles of 0): the value of each
// tile for a building's place, findBuildingPlace's score (255: none). Its
// static initialiser is the 167th (0x4151a0).
InfluenceMap g_placementMap(480, 480, 0);

// 0x4151d0 (static initialiser 168)
// The threat map (0xaddce0, 50 by 50 tiles; the 168th static
// initialiser, 0x4151d0): around a target, the lines of sight of a player's objects the
// AI knows (makeThreatMap).
InfluenceMap g_threatMap(50, 50, 0);

// 0x415180 (static initialiser 169)
// The attack map (0xaddd08, 50 by 50 tiles; the 169th, 0x415180): around a
// target, the places its player attacked a player (makeAttackMap).
InfluenceMap g_attackMap(50, 50, 0);

// A text of 0x1000 characters at most formatted into a buffer, the
// arguments taken by value (each made where the text is formatted; inline).
static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0)
{
    FormatArgument *arguments[] = {&a0};
    return FormatToBuffer(buffer, 0x1000, format, 1, arguments);
}

static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0, FormatArgument a1,
                                      FormatArgument a2)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2};
    return FormatToBuffer(buffer, 0x1000, format, 3, arguments);
}

// A read's result handed on as the load's: counted as inspected and copied
// (PassOn, expanded here as the executable does at two reads; inline).
static __forceinline Result passOnCopy(Result result)
{
    result.inspected = true;
    return result;
}

// A result looked at and let go (inline).
static inline void ignoreResult(const Result &result)
{
    result.inspected = true;
}

// 0x43a3d0 (the linker's one empty body of one argument)
void TribeInformationAIModule::buildFailed(int)
{
}

// 0x4fa090
template
void CopyText<256>(char (&buffer)[256], const char *text, unsigned int count);

// 0x4fa0b0
// RgeStream's inline constructor (rgestream.h), kept out of line here:
// saveLearnInfo and the profile's reads and writes call it.
KEPT_OUT_OF_LINE_CALLED(RgeStream::RgeStream);

// 0x4fa130
// The load (the main decision AI's load constructor builds it), the
// save's (0x50a4f0) reads in its order. Older saved games: to 11.95 40
// goals; to 10.99 an object's entry (+0xa20) whole in 0x2c bytes, to 12.0
// its tile in three bytes, to 11.18 without +0x30 (0); to 12.0 a
// building's place in 8 bytes and an entry of +0x2120 in 0x18; before
// 10.7 no walls (all 0), before 11.22 a wall's +0x0 1, before 11.2
// without its +0x8 to +0x1c, before 11.34 without its remaining length
// and a line's +0x10, before 11.29 without +0x20 and +0x24 and a line's
// +0x14, before 10.78 without a line's +0x0 and +0x8 (a wall's share
// done and lines on land then made from its lines); the object counts
// 750, 850, 900, 950 or 1200 long before 11.51, 11.65, 11.95, 12.34 and
// 12.5; before 10.78 four pairs of 8 bytes after the walls' places and
// before 11.25 0x200 bytes after the text, both read and let go; before
// 10.91 the resources' lists 0x14 bytes an entry at once, to 10.9 their
// +0x1c -1 and to 12.0 their tile in a byte each; before 11.95 four of
// +0x2320 and +0x2340 (the rest 0xff and -1); before 10.9 the texts at
// +0x2494, +0x249d 0, before 10.94 +0x24a8 to +0x24b4 and before 10.95
// +0x24b8 0; to 10.99 no type counts (the count of sightings made at
// random below the world's time, and counted again), 102, 120 or 135 a
// player before 11.51, 12.33 and 12.35 (then their number read, 157 at
// most), before 11.09 and 11.21 without +0x3860...; to 11.07 and 11.09
// the times of the fog check and the food search made at random below
// the world's time; before 11.16 no attacks, before 11.17 an attack's
// +0x18 10 and its place its object's.
// Quirks kept: to 11.09 the food search's time made at random is stored
// in the fog check's (+0x38c0); to 12.0 a resource's tile reads two
// bytes into one, both x and y; an old +0x2120 entry gives its byte 6 to
// both +0x8 and +0xc.
// The attacks' loop is a `while` loop (0.816; 0.811 as a `for`).
// The resources' tile test is as the executable has it, the old form
// first (`< 12.0f`), so a version that is not a number reads the new one.
// Same 0.811 (LOAD_CHECK a plain block:
// the compiler's choice of reads whose result it expands now matches at 132
// of 137), understood: the calls (every read, marker, debug_rand and
// its line, new, addTrackedType, the influence map's load,
// countSightings) match the executable's in number, and the reads'
// sizes, the stores and the version tests' branches in order (each
// branch laid out as the executable has it). The gap is the frame: the
// executable gives each read's temporary result its own slot (three slots
// where this build reuses one: the frame's offsets differ throughout);
// strcpy_s's template is called out of
// line there (0x485fb0, as in the new game's constructor); and the two
// reads of the sightings' time and the type counts' number go through a
// copy of the result (0x430920, with destruction flags) that
// `Result(...)` here does not make (layout only, two attempts). The attack
// node's base constructor is expanded as the executable
// has it (__forceinline, taiinfmd.h). The tests read
// &result->failure from a register as the executable's do.
// Lever es checked: this build calls Result's assignment
// out of line (0x45bac0) at every read where the executable does; the
// five reads where they differ are the reverse (the executable expands
// it, with shared_ptr's and the vector's assignment called, where this
// build calls it): not a lever es site.
// With frame offsets normalised it is about 0.92; the rest
// is register choice. The executable keeps &result->failure in edi from the
// first read on (each test `cmp [edi], 0`, edi the assignment's `this`)
// and the stream in a frame slot; this build keeps the stream in edi and
// tests [esi + 0xc]. It also spills the constants 12.34f and 11.95f to the
// frame at their first use and compares later tests with those slots. Tried,
// no gain: the test as `failure != nullptr` (0.773), `failure.get()`
// (0.814), on the assignment's result (0.782), the two versions as local
// floats (0.816, folded). Layout only.
// Causes from the first divergence on: (1) the frame is 0xc
// larger and the executable keeps the result and the stream in frame slots
// besides edi (-0x2b8, -0x2a4) with a flags word (-0x2e4) cleared in the
// prologue: the two copied reads (the sightings' count, the type counts'
// number) hand the read's result to a copy kept out of line (0x430920),
// both temporaries under flags. Tried: PassOn (called, 0.816), a
// __forceinline helper taking a const reference (0.808), the same taking
// the result by value (0.819, order 0.672 to 0.710: kept, passOnCopy). Still
// open: the executable default-constructs the copy's slot (-0x290, EH state
// 0xe) before the read is called and flags the read's temporary too. (2)
// &result->failure in edi, register choice (above).
// LOAD_CHECK_ELSE (the success in the `if`) tried at each of
// the 124 checks (elsegreedy.py --macro=LOAD_CHECK): none moves the score;
// slotmap.py's 25 `split` slots are the read temporaries' packing (above).
TribeInformationAIModule::TribeInformationAIModule(int player, Result *result, Stream *stream)
    : InformationAIModule(0, player), m_mainAI(NULL), m_explorationMap(480, 480, 0xff), m_learningEnabled(0), m_forestTiles(0), m_noForageNear(0),
      m_bushNearTown(0), m_goldNearTown(0), m_stoneNearTown(0), m_forestSeen(0)
{
    CopyText(m_profileName, "profiles\\default.uh");
    LOAD_CHECK(readMarker(stream, "AiMarker2", 12.34f, DAT_00aad348));
    LOAD_CHECK(stream->Read(&m_doctrine, 4));
    LOAD_CHECK(stream->Read(&m_randomNumber, 4));
    int goalCount = 40;
    if (g_readVersion >= 11.95f)
        goalCount = 0x200;
    for (int i = 0; i < goalCount; i++)
        LOAD_CHECK(stream->Read(&m_goals[i], 4));
    for (int player = 0; player < 8; player++) {
        for (int resource = 0; resource < 4; resource++) {
            LOAD_CHECK(stream->Read(&m_tributeReceived[player][resource], 4));
            LOAD_CHECK(stream->Read(&m_tributeMemory[player][resource], 4));
        }
    }

    m_trackedTypes = new int *[4];
    m_trackedTypeCounts = new int[4];
    for (int kind = 0; kind < 4; kind++) {
        m_trackedTypeCounts[kind] = 0;
        m_trackedTypes[kind] = NULL;
    }
    for (int i = 0; i < 11; i++)
        m_learnedCategoryCounts[i] = 0;
    for (int i = 0; i < 4; i++) {
        m_nearestResourceDistances[i] = -1;
        m_nearestResourceIds[i] = -1;
    }
    for (int i = 4; i < 8; i++) {
        m_nearestResourceDistances[i] = 0xff;
        m_nearestResourceIds[i] = -1;
    }

    LOAD_CHECK(readMarker(stream, "AiMarker1", 12.34f, DAT_00aad344));
    for (int kind = 0; kind < 4; kind++) {
        int count;
        LOAD_CHECK(stream->Read(&count, 4));
        for (int i = 0; i < count; i++) {
            int type;
            LOAD_CHECK(stream->Read(&type, 4));
            addTrackedType(kind, type);
        }
    }
    LOAD_CHECK(stream->Read(&m_mapWidth, 4));
    LOAD_CHECK(stream->Read(&m_mapHeight, 4));
    LOAD_CHECK(stream->Read(&unk_0xa18, 4));
    LOAD_CHECK(stream->Read(&m_knownObjectRoom, 4));
    LOAD_CHECK(readMarker(stream, "AiMarker1", 12.34f, DAT_00aad344));

    m_knownObjects = new TribeInformationEntry34[m_knownObjectRoom];
    if (m_knownObjects == NULL)
        return;
    for (int i = 0; i < m_knownObjectRoom; i++) {
        if (g_readVersion > 10.99f) {
            LOAD_CHECK(stream->Read(&m_knownObjects[i].m_id, 4));
            LOAD_CHECK(stream->Read(&m_knownObjects[i].m_masterId, 2));
            LOAD_CHECK(stream->Read(&m_knownObjects[i].m_masterClass, 2));
            if (g_readVersion < 12.0f) {
                unsigned char tile[3];
                LOAD_CHECK(stream->Read(&tile[0], 1));
                LOAD_CHECK(stream->Read(&tile[1], 1));
                LOAD_CHECK(stream->Read(&tile[2], 1));
                m_knownObjects[i].m_tile.x = tile[0];
                m_knownObjects[i].m_tile.y = tile[1];
                m_knownObjects[i].m_tile.z = tile[2];
            } else {
                TribeInformationTile tile;
                LOAD_CHECK(stream->Read(&tile.x, 4));
                LOAD_CHECK(stream->Read(&tile.y, 4));
                LOAD_CHECK(stream->Read(&tile.z, 4));
                m_knownObjects[i].m_tile.x = tile.x;
                m_knownObjects[i].m_tile.y = tile.y;
                m_knownObjects[i].m_tile.z = tile.z;
            }
            LOAD_CHECK(stream->Read(&m_knownObjects[i].m_ownerIndex, 1));
            LOAD_CHECK(stream->Read(&m_knownObjects[i].m_hitPoints, 2));
            LOAD_CHECK(stream->Read(&m_knownObjects[i].unk_0x18, 4));
            LOAD_CHECK(stream->Read(&m_knownObjects[i].unk_0x1c, 1));
            LOAD_CHECK(stream->Read(&m_knownObjects[i].m_attack, 4));
            LOAD_CHECK(stream->Read(&m_knownObjects[i].m_reloadTime, 4));
            LOAD_CHECK(stream->Read(&m_knownObjects[i].m_maxRange, 4));
            LOAD_CHECK(stream->Read(&m_knownObjects[i].m_seenTime, 4));
            if (g_readVersion > 11.18f) {
                LOAD_CHECK(stream->Read(&m_knownObjects[i].m_isCarrying, 4));
            } else {
                m_knownObjects[i].m_isCarrying = 0;
            }
        } else {
            LOAD_CHECK(stream->Read(&m_knownObjects[i], 0x2c));
        }
    }

    LOAD_CHECK(readMarker(stream, "AiMarker1", 12.34f, DAT_00aad344));
    LOAD_CHECK(stream->Read(&m_buildingPlaceRoom, 4));
    m_buildingPlaces = new TribeInformationEntry10[m_buildingPlaceRoom];
    if (m_buildingPlaces == NULL)
        return;
    for (int i = 0; i < m_buildingPlaceRoom; i++) {
        if (g_readVersion >= 12.0f) {
            LOAD_CHECK(stream->Read(&m_buildingPlaces[i], 0x10));
        } else {
            // The place as it was: the type, the state and the tile in two
            // bytes.
            struct {
                int type;
                char state;
                unsigned char x;
                unsigned char y;
            } old;
            LOAD_CHECK(stream->Read(&old, 8));
            m_buildingPlaces[i].m_type = old.type;
            m_buildingPlaces[i].m_state = old.state;
            m_buildingPlaces[i].m_x = old.x;
            m_buildingPlaces[i].m_y = old.y;
        }
    }

    LOAD_CHECK(readMarker(stream, "AiMarker1", 12.34f, DAT_00aad344));
    m_wallRingIndex = 0;
    if (g_readVersion >= 10.7f) {
        for (int i = 0; i < 2; i++) {
            TribeInformationWall *wall = &m_walls[i];
            if (g_readVersion >= 11.22f) {
                LOAD_CHECK(stream->Read(&wall->m_placementEnabled, 4));
            } else {
                wall->m_placementEnabled = 1;
            }
            int count;
            LOAD_CHECK(stream->Read(&count, 4));
            wall->m_count = count;
            if (count < 1)
                wall->m_placementEnabled = 0;
            if (g_readVersion >= 11.2f) {
                LOAD_CHECK(stream->Read(&wall->m_gateCount, 4));
                LOAD_CHECK(stream->Read(&wall->m_percentDone, 4));
                LOAD_CHECK(stream->Read(&wall->m_totalLength, 4));
                if (g_readVersion >= 11.34f) {
                    LOAD_CHECK(stream->Read(&wall->m_remainingLength, 4));
                } else {
                    wall->m_remainingLength = 0;
                }
                LOAD_CHECK(stream->Read(&wall->m_buildableLength, 4));
            } else {
                wall->m_gateCount = 0;
                wall->m_percentDone = 0;
                wall->m_totalLength = 0;
                wall->m_remainingLength = 0;
                wall->m_buildableLength = 0;
            }
            if (g_readVersion >= 11.29f) {
                LOAD_CHECK(stream->Read(&wall->m_nextLineIndex, 4));
                LOAD_CHECK(stream->Read(&wall->unk_0x24, 4));
            } else {
                wall->m_nextLineIndex = 0;
                wall->unk_0x24 = 0;
            }
            if (count < 1) {
                wall->m_lines = NULL;
            } else {
                wall->m_lines = new TribeInformationWallLine[count];
                for (int j = 0; j < count; j++) {
                    TribeInformationWallLine *line = &wall->m_lines[j];
                    if (g_readVersion >= 10.78f)
                        LOAD_CHECK(stream->Read(&line->m_inWater, 4));
                    LOAD_CHECK(stream->Read(&line->unk_0x4, 4));
                    if (g_readVersion >= 10.78f)
                        LOAD_CHECK(stream->Read(&line->m_gateCount, 4));
                    LOAD_CHECK(stream->Read(&line->m_length, 4));
                    if (g_readVersion >= 11.34f) {
                        LOAD_CHECK(stream->Read(&line->m_remaining, 4));
                    } else {
                        line->m_remaining = 0;
                    }
                    if (g_readVersion >= 11.29f) {
                        LOAD_CHECK(stream->Read(&line->m_buildableLength, 4));
                    } else {
                        line->m_buildableLength = 0;
                    }
                    LOAD_CHECK(stream->Read(&line->m_startX, 8));
                    LOAD_CHECK(stream->Read(&line->m_endX, 8));
                    // The totals were read above and the lines' parts are
                    // added to them again, so they double at each load (a
                    // save of a reload shows it): the executable's adds
                    // too (checked), kept.
                    wall->m_gateCount += line->m_gateCount;
                    wall->m_totalLength += line->m_length;
                    wall->m_remainingLength += line->m_remaining;
                    wall->m_buildableLength += line->m_buildableLength;
                }
                wall->m_percentDone = 100 - (wall->m_buildableLength + wall->m_remainingLength) * 100 / wall->m_totalLength;
            }
            wall->m_longLines = 0;
            for (int j = 0; j < wall->m_count; j++) {
                if (wall->m_lines[j].m_length > 3 && wall->m_lines[j].m_inWater == 0)
                    wall->m_longLines++;
            }
        }
    } else {
        for (int i = 0; i < 2; i++) {
            m_walls[i].m_placementEnabled = 0;
            m_walls[i].m_count = 0;
            m_walls[i].m_gateCount = 0;
            m_walls[i].m_longLines = 0;
            m_walls[i].m_percentDone = 0;
            m_walls[i].m_totalLength = 0;
            m_walls[i].m_remainingLength = 0;
            m_walls[i].m_buildableLength = 0;
            m_walls[i].m_nextLineIndex = 0;
            m_walls[i].unk_0x24 = 0;
            m_walls[i].m_lines = NULL;
        }
    }

    LOAD_CHECK(readMarker(stream, "AiMarker1", 12.34f, DAT_00aad344));
    LOAD_CHECK(stream->Read(&m_threatRoom, 4));
    m_threats = new TribeInformationEntry28[m_threatRoom];
    if (m_threats == NULL)
        return;
    {
        int i = 0;
        while (i < m_threatRoom) {
            if (g_readVersion >= 12.0f) {
                LOAD_CHECK(stream->Read(&m_threats[i], 0x28));
            } else {
                // The entry as it was (0x18 bytes).
                struct {
                    int unk_0x0;
                    char unk_0x4;
                    char unk_0x5;
                    unsigned char unk_0x6;
                    unsigned char unk_0x7;
                    unsigned char unk_0x8;
                    unsigned char unk_0x9;
                    unsigned char unk_0xa;
                    short unk_0xc;
                    unsigned char unk_0xe;
                    int unk_0x10;
                    int unk_0x14;
                } old;
                LOAD_CHECK(stream->Read(&old, 0x18));
                m_threats[i].unk_0x1a = old.unk_0xc;
                m_threats[i].m_attackingPlayer = old.unk_0x9;
                m_threats[i].unk_0x0 = old.unk_0x0;
                // TODO(decomp): byte 6 goes to both +0x8 and +0xc (byte 5 to
                // neither).
                m_threats[i].m_left = old.unk_0x6;
                m_threats[i].m_top = old.unk_0x6;
                m_threats[i].m_right = old.unk_0x7;
                m_threats[i].m_bottom = old.unk_0x8;
                m_threats[i].unk_0x24 = old.unk_0x14;
                m_threats[i].unk_0x1c = old.unk_0xe;
                m_threats[i].m_attackedPlayer = old.unk_0xa;
                m_threats[i].m_time = old.unk_0x10;
                m_threats[i].unk_0x4 = old.unk_0x4;
            }
            i++;
        }
    }
    LOAD_LIST(m_seenObjects);
    LOAD_LIST(m_seenUnits);
    LOAD_LIST(m_seenArtifacts);
    LOAD_LIST(m_objectsToDefend);
    LOAD_LIST(m_playerBuildings);
    LOAD_LIST(m_playerObjects);

    LOAD_CHECK(readMarker(stream, "AiMarker1", 12.34f, DAT_00aad344));
    int objectCounts;
    if (g_readVersion >= 12.5f)
        objectCounts = 0x578;
    else if (g_readVersion >= 12.34f)
        objectCounts = 0x4b0;
    else if (g_readVersion > 11.95f)
        objectCounts = 0x3b6;
    else if (g_readVersion > 11.65f)
        objectCounts = 0x384;
    else if (g_readVersion > 11.51f)
        objectCounts = 0x352;
    else
        objectCounts = 0x2ee;
    int i;
    for (i = 0; i < objectCounts; i++)
        LOAD_CHECK(stream->Read(&m_objectCounts[i], 4));
    for (; i < 0x578; i++)
        m_objectCounts[i] = 0;

    LOAD_CHECK(readMarker(stream, "AiMarker1", 12.34f, DAT_00aad344));
    LOAD_CHECK(stream->Read(&m_playerBuildingCount, 4));
    LOAD_CHECK(m_explorationMap.load(stream));
    LOAD_CHECK(stream->Read(&m_lastWallPlaces[0], 8));
    LOAD_CHECK(stream->Read(&m_lastWallPlaces[2], 8));
    if (g_readVersion < 10.78f) {
        int unused;
        LOAD_CHECK(stream->Read(&unused, 4));
        for (int j = 0; j < 4; j++) {
            int pair[2];
            LOAD_CHECK(stream->Read(pair, 8));
            LOAD_CHECK(stream->Read(pair, 8));
        }
    }
    LOAD_CHECK(stream->Read(&m_learningEnabled, 4));
    int length;
    LOAD_CHECK(stream->Read(&length, 4));
    LOAD_CHECK(stream->Read(m_learnFile, length));
    m_learnFile[length] = 0;
    if (g_readVersion < 11.25f) {
        char unused[0x200];
        LOAD_CHECK(stream->Read(unused, sizeof(unused)));
    }
    LOAD_CHECK(stream->Read(m_regionCounts, sizeof(m_regionCounts)));

    LOAD_CHECK(readMarker(stream, "AiMarker1", 12.34f, DAT_00aad344));
    LOAD_CHECK(stream->Read(m_resourceRooms, sizeof(m_resourceRooms)));
    LOAD_CHECK(stream->Read(m_resourceCounts, sizeof(m_resourceCounts)));
    for (int kind = 0; kind < 4; kind++) {
        if (m_resourceRooms[kind] == 0) {
            m_resources[kind] = NULL;
            continue;
        }
        m_resources[kind] = new TribeInformationResource[m_resourceRooms[kind]];
        if (g_readVersion < 10.91f)
            LOAD_CHECK(stream->Read(m_resources[kind], m_resourceRooms[kind] * 0x14));
        for (int j = 0; j < m_resourceRooms[kind]; j++) {
            TribeInformationResource *resource = &m_resources[kind][j];
            if (g_readVersion > 10.9f) {
                LOAD_CHECK(stream->Read(&resource->m_id, 4));
                if (g_readVersion < 12.0f) {
                    // TODO(decomp): both bytes are read into one: x and y are
                    // the second.
                    unsigned char tile;
                    LOAD_CHECK(stream->Read(&tile, 1));
                    LOAD_CHECK(stream->Read(&tile, 1));
                    resource->m_x = tile;
                    resource->m_y = tile;
                } else {
                    LOAD_CHECK(stream->Read(&resource->m_x, 4));
                    LOAD_CHECK(stream->Read(&resource->m_y, 4));
                }
                LOAD_CHECK(stream->Read(&resource->m_timesChosen, 1));
                LOAD_CHECK(stream->Read(&resource->m_doubledDistance, 4));
                LOAD_CHECK(stream->Read(&resource->m_skipTurns, 1));
                LOAD_CHECK(stream->Read(&resource->m_isGone, 1));
                LOAD_CHECK(stream->Read(&resource->m_distance, 1));
                LOAD_CHECK(stream->Read(&resource->m_kind, 1));
                LOAD_CHECK(stream->Read(&resource->m_dropSiteId, 4));
                LOAD_CHECK(stream->Read(&resource->m_avoidTime, 4));
            } else {
                resource->m_avoidTime = -1;
            }
        }
    }

    LOAD_CHECK(readMarker(stream, "AiMarker1", 12.34f, DAT_00aad344));
    char unused[0x40];
    LOAD_CHECK(stream->Read(unused, sizeof(unused)));
    if (g_readVersion >= 11.95f) {
        LOAD_CHECK(stream->Read(m_nearestResourceDistances, sizeof(m_nearestResourceDistances)));
        LOAD_CHECK(stream->Read(m_nearestResourceIds, sizeof(m_nearestResourceIds)));
    } else {
        LOAD_CHECK(stream->Read(m_nearestResourceDistances, 0x10));
        LOAD_CHECK(stream->Read(m_nearestResourceIds, 0x10));
        for (int j = 4; j < 8; j++) {
            m_nearestResourceDistances[j] = 0xff;
            m_nearestResourceIds[j] = -1;
        }
    }
    LOAD_CHECK(stream->Read(&m_forestTiles, 4));
    if (g_readVersion >= 10.9f) {
        LOAD_CHECK(stream->Read(m_monkTargetPlayers, 9));
        LOAD_CHECK(stream->Read(m_wonderTargetPlayers, 9));
    } else {
        memset(m_monkTargetPlayers, 0, sizeof(m_monkTargetPlayers));
        memset(m_wonderTargetPlayers, 0, sizeof(m_wonderTargetPlayers));
    }
    if (g_readVersion >= 10.94f) {
        LOAD_CHECK(stream->Read(&m_noForageNear, 4));
        LOAD_CHECK(stream->Read(&m_bushNearTown, 4));
        LOAD_CHECK(stream->Read(&m_goldNearTown, 4));
        LOAD_CHECK(stream->Read(&m_stoneNearTown, 4));
    } else {
        m_noForageNear = 0;
        m_bushNearTown = 0;
        m_goldNearTown = 0;
        m_stoneNearTown = 0;
    }
    if (g_readVersion >= 10.95f) {
        LOAD_CHECK(stream->Read(&m_forestSeen, 4));
    } else {
        m_forestSeen = 0;
    }

    unsigned long time = g_baseGame->world->m_worldTime;
    LOAD_CHECK(readMarker(stream, "AiMarker1", 12.34f, DAT_00aad344));
    if (g_readVersion > 10.99f) {
        *result = passOnCopy(stream->Read(&m_lastSightingsCount, 4));
        if (result->failure)
            return;
        int typeCount = 0;
        if (g_readVersion >= 12.35f) {
            *result = passOnCopy(stream->Read(&typeCount, 4));
            if (result->failure)
                return;
            if (typeCount > 0x9d) {
                *result = Result(0, "", 0, "To many player unit count items: %d", typeCount);
                return;
            }
        } else if (g_readVersion >= 12.33f) {
            typeCount = 0x87;
        } else {
            typeCount = 0x66;
            if (g_readVersion > 11.51f)
                typeCount = 0x78;
        }
        for (int player = 0; player < 8; player++) {
            for (int j = 0; j < 0x9d; j++)
                m_typeCounts[player * 0x9d + j] = 0;
            LOAD_CHECK(stream->Read(&m_typeCounts[player * 0x9d], typeCount * 4));
        }
        if (g_readVersion >= 11.09f) {
            LOAD_CHECK(stream->Read(&m_knownCounts[0], 0x20));
            if (g_readVersion >= 11.21f)
                LOAD_CHECK(stream->Read(&m_knownCounts[8], 0x20));
            LOAD_CHECK(stream->Read(&m_knownCounts[16], 0x20));
        }
    } else {
        m_lastSightingsCount = time - LESSER(time, (unsigned long)debug_rand(__FILE__, 1384) * 150000 / 0x7fff);
        countSightings(player, 0xffffffff);
    }
    if (g_readVersion > 11.07f) {
        LOAD_CHECK(stream->Read(&m_lastFogCheck, 4));
    } else {
        m_lastFogCheck = time - LESSER(time, (unsigned long)debug_rand(__FILE__, 1394) * 60000 / 0x7fff);
    }
    if (g_readVersion > 11.09f) {
        LOAD_CHECK(stream->Read(&m_lastFoodSearch, 4));
    } else {
        m_lastFogCheck = time - LESSER(time, (unsigned long)debug_rand(__FILE__, 1403) * 7500 / 0x7fff);
    }
    m_nextIntruderCheck = time - LESSER(time, (unsigned long)debug_rand(__FILE__, 1406) * 7500 / 0x7fff);

    LOAD_CHECK(readMarker(stream, "AiMarker1", 12.34f, DAT_00aad344));
    m_firstAttack = &m_attacks;
    m_lastAttack = &m_attacks;
    if (g_readVersion >= 11.16f) {
        int attacks = 0;
        LOAD_CHECK(stream->Read(&attacks, 4));
        for (int j = 0; j < attacks; j++) {
            TribeInformationAttack *node = new TribeInformationAttack;
            if (node == NULL)
                continue;
            LOAD_CHECK(stream->Read(&node->m_id, 4));
            LOAD_CHECK(stream->Read(&node->m_x, 0xc));
            LOAD_CHECK(stream->Read(&node->m_attackerId, 4));
            LOAD_CHECK(stream->Read(&node->m_attackerPlayer, 4));
            LOAD_CHECK(stream->Read(&node->m_time, 4));
            if (g_readVersion >= 11.17f) {
                LOAD_CHECK(stream->Read(&node->m_attackerRange, 4));
                LOAD_CHECK(stream->Read(&node->m_attackerX, 0xc));
            } else {
                *(Vector3 *)&node->m_attackerX = *(Vector3 *)&node->m_x;
                node->m_attackerRange = 10;
            }
            node->m_next = &m_attacks;
            node->m_previous = m_lastAttack;
            ((TribeInformationAttack *)m_lastAttack)->m_next = node;
            m_lastAttack = node;
        }
    }
    *result = readMarker(stream, "AiMarker3", 12.34f, DAT_00aad34c);
}

// 0x4ffac0
// 0.976: the stores, the calls and the random draws are the executable's, in
// its order. What differs is the compiler's: the executable stores the 23
// zeros of +0x20c0 one by one where this
// compiler merges them into movups, and keeps +0x2228's clearing a loop of
// twelve stores where this compiler makes a rep stos of it (two attempts:
// stores one by one, the words as floats; layout only).
TribeInformationAIModule::TribeInformationAIModule(int unused, int player)
    : InformationAIModule(unused, player), m_mainAI(NULL), m_doctrine(-1), m_randomNumber(-1), m_mapWidth(-1),
      m_mapHeight(-1), unk_0xa18(0), m_knownObjectRoom(500), m_explorationMap(480, 480, 0xff), m_buildingPlaceRoom(200), m_threatRoom(25),
      m_learningEnabled(0), m_forestTiles(0), m_noForageNear(0), m_bushNearTown(0), m_goldNearTown(0), m_stoneNearTown(0), m_forestSeen(0)
{
    CopyText(m_profileName, "profiles\\default.uh");
    for (int i = 0; i < 0x200; i++)
        m_goals[i] = -1;
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 4; j++) {
            m_tributeReceived[i][j] = 0;
            m_tributeMemory[i][j] = 0;
        }
    }
    m_trackedTypes = new int *[4];
    m_trackedTypeCounts = new int[4];
    for (int kind = 0; kind < 4; kind++) {
        m_trackedTypeCounts[kind] = 0;
        m_trackedTypes[kind] = NULL;
    }
    for (int i = 0; i < 11; i++)
        m_learnedCategoryCounts[i] = 0;
    for (int i = 0; i < 4; i++) {
        m_nearestResourceDistances[i] = -1;
        m_nearestResourceIds[i] = -1;
    }
    for (int i = 4; i < 8; i++) {
        m_nearestResourceDistances[i] = 0xff;
        m_nearestResourceIds[i] = -1;
    }

    m_knownObjects = new TribeInformationEntry34[m_knownObjectRoom];
    if (m_knownObjects != NULL) {
        for (int i = 0; i < m_knownObjectRoom; i++) {
            m_knownObjects[i].m_id = -1;
            m_knownObjects[i].m_masterId = -1;
            m_knownObjects[i].m_masterClass = -1;
            m_knownObjects[i].m_tile.x = 0;
            m_knownObjects[i].m_tile.y = 0;
            m_knownObjects[i].m_tile.z = 0;
            m_knownObjects[i].m_ownerIndex = 0;
            m_knownObjects[i].m_hitPoints = 0;
            m_knownObjects[i].unk_0x18 = 0;
            m_knownObjects[i].unk_0x1c = 0;
            m_knownObjects[i].m_attack = 0;
            m_knownObjects[i].m_reloadTime = 0;
            m_knownObjects[i].m_maxRange = 0;
            m_knownObjects[i].m_seenTime = -1;
        }
    }
    m_buildingPlaces = new TribeInformationEntry10[m_buildingPlaceRoom];
    if (m_buildingPlaces != NULL) {
        for (int i = 0; i < m_buildingPlaceRoom; i++) {
            m_buildingPlaces[i].m_type = -1;
            m_buildingPlaces[i].m_x = 0;
            m_buildingPlaces[i].m_y = 0;
            m_buildingPlaces[i].m_state = 0;
        }
    }
    m_wallRingIndex = 0;
    for (int i = 0; i < 2; i++) {
        m_walls[i].m_placementEnabled = 0;
        m_walls[i].m_count = 0;
        m_walls[i].m_gateCount = 0;
        m_walls[i].m_longLines = 0;
        m_walls[i].m_percentDone = 0;
        m_walls[i].m_totalLength = 0;
        m_walls[i].m_remainingLength = 0;
        m_walls[i].m_buildableLength = 0;
        m_walls[i].m_nextLineIndex = 0;
        m_walls[i].unk_0x24 = 0;
        m_walls[i].m_lines = NULL;
    }
    m_threats = new TribeInformationEntry28[m_threatRoom];
    if (m_threats != NULL) {
        for (int i = 0; i < m_threatRoom; i++) {
            // TODO(decomp): the executable stores the first word twice.
            m_threats[i].unk_0x0 = -1;
            m_threats[i].unk_0x0 = -1;
            m_threats[i].m_left = 0;
            m_threats[i].m_top = 0;
            m_threats[i].m_right = 0;
            m_threats[i].m_bottom = 0;
            m_threats[i].m_attackingPlayer = 0xff;
            m_threats[i].m_attackedPlayer = 0xff;
            m_threats[i].unk_0x1a = 0xff;
            m_threats[i].unk_0x1c = 0xff;
            m_threats[i].unk_0x24 = -1;
        }
    }
    for (int i = 0; i < 0x578; i++)
        m_objectCounts[i] = 0;
    m_playerBuildingCount = 0;
    for (int i = 0; i < 4; i++)
        m_lastWallPlaces[i] = -1;
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 12; j++)
            m_regionCounts[i].m_counts[j] = 0;
    }
    for (int i = 0; i < 4; i++) {
        m_resources[i] = NULL;
        m_resourceRooms[i] = 0;
        m_resourceCounts[i] = 0;
    }
    for (int i = 0; i < 9; i++)
        m_monkTargetPlayers[i] = 0;
    for (int i = 0; i < 9; i++)
        m_wonderTargetPlayers[i] = 0;
    for (int i = 0; i < 0x4e8; i++)
        m_typeCounts[i] = 0;
    for (int i = 0; i < 24; i++)
        m_knownCounts[i] = 0;
    m_lastSightingsCount = debug_rand(__FILE__, __LINE__) * 150000 / 0x7fff; // :778
    m_lastFogCheck = debug_rand(__FILE__, __LINE__) * 60000 / 0x7fff; // :779
    m_lastFoodSearch = debug_rand(__FILE__, __LINE__) * 7500 / 0x7fff; // :780
    m_nextIntruderCheck = debug_rand(__FILE__, __LINE__) * 7500 / 0x7fff; // :781
    m_firstAttack = &m_attacks;
    m_lastAttack = &m_attacks;
}

// 0x500560
// RgeStream's inline destructor (the compiler's), kept out of line here.
KEPT_OUT_OF_LINE_CALLED(RgeStream::~RgeStream);

// 0x500810 (deleting)
KEPT_OUT_OF_LINE_CALLED(RgeStream::~RgeStream);

// 0x5005c0, 0x500890 (deleting)
TribeInformationAIModule::~TribeInformationAIModule()
{
    for (int kind = 0; kind < 4; kind++)
        delete m_trackedTypes[kind];
    delete[] m_trackedTypes;
    delete[] m_trackedTypeCounts;
    ignoreResult(saveLearnInfo());
    ignoreResult(saveProfile());
    if (m_knownObjects != NULL)
        delete m_knownObjects;
    if (m_buildingPlaces != NULL)
        delete[] m_buildingPlaces;
    if (m_threats != NULL)
        delete[] m_threats;
    for (int i = 0; i < 4; i++) {
        if (m_resources[i] != NULL) {
            delete m_resources[i];
            m_resources[i] = NULL;
        }
    }
}

// 0x5008c0
bool TribeInformationAIModule::isBoar(int master)
{
    return master == 48 || master == 822 || master == 936 || master == 1139;
}

// 0x5008f0
void TribeInformationAIModule::seeObjectById(int id)
{
    seeObject(m_mainAI->getObject(id), 0);
}

// 0x500920
// 0.965: the calls, tests and stores are the executable's in its order. This
// compiler copies the end (rememberObject for a unit) into the units' branch,
// where the executable shares the lists' add and the last test (two
// attempts; layout only).
int TribeInformationAIModule::seeObject(RGE_Static_Object *object, int fromAlly)
{
    if (object == NULL || object->m_id < 0)
        return 0;
    int objectClass = object->m_master->m_objectClass;
    if (isTrackedClass(objectClass) == 0)
        return 0;
    // An annex counts as its head building; a building with +0x255 set is
    // not seen.
    if (object->m_type == 80) {
        TRIBE_Building_Object *building = (TRIBE_Building_Object *)object;
        if (building->m_headBuilding != NULL)
            building = building->m_headBuilding;
        object = building;
        if (building->m_isNotSolid != 0)
            return 0;
    }
    // An enemy's object seen first hand is told to the allied computer
    // players that are allied back, when the strategic number 194 is 1.
    BaseWorld *world = m_mainAI->m_worldPlayer->m_world;
    if (fromAlly == 0 && object->m_owner->m_index > 0 && m_mainAI->m_worldPlayer->isEnemyOf(object->m_owner)
        && (int)world->m_players.size() > 3 && m_mainAI->m_tacticalAI.getStrategicNumber(194) == 1) {
        for (unsigned int i = 1; i < world->m_players.size(); i++) {
            if (m_mainAI->m_worldPlayer->m_index == i)
                continue;
            WorldPlayer *player = world->m_players[i].get();
            if (player->isComputer() != 0 && m_mainAI->m_worldPlayer->isAlly(WorldPlayerIndexIncludingGaia(i))
                && player->isAllyOf(m_mainAI->m_worldPlayer))
                player->m_ai->m_informationAI.seeObject(object, 1);
        }
    }
    int defended = addToDefend(object);
    m_seenObjects.add(object->m_id);
    int unit = isUnitClass(objectClass);
    if (unit != 1 || isBoar(object->m_master->m_id)) {
        short master = object->m_master->m_id;
        if (master != 1029 && master != 126 && master != 812 && master != 486 && master != 1031 && master != 1137
            && master != 1135 && isResourceClass(objectClass) == 1)
            addResource(object);
        else if (isArtifactClass(objectClass) == 1)
            m_seenArtifacts.add(object->m_id);
    } else {
        m_seenUnits.add(object->m_id);
    }
    if (unit == 1 || defended == 1)
        rememberObject(object);
    return 1;
}

// 0x500b80
void TribeInformationAIModule::addObject(RGE_Static_Object *object)
{
    if (object == NULL || object->m_id < 0)
        return;
    TribeInformationEntry34 *entry = findEntry(object->m_id);
    if (entry != NULL)
        entry->m_ownerIndex = (char)object->m_owner->m_index;
    m_playerObjects.add(object->m_id);
    if (isBuilding(object) == 1) {
        m_playerBuildings.add(object->m_id);
        if (m_mainAI->getStrategicNumber(0x111) != 1)
            updateNearestFor(object->m_master->m_id);
        if (object->m_master->m_id == 50 || object->m_master->m_id == 1187)
            addResource(object);
        m_playerBuildingCount++;
    }
    m_objectCounts[object->m_master->m_id]++;
}

// 0x500c40
TribeInformationEntry34 *TribeInformationAIModule::rememberObject(int id, short master, short objectClass,
                                                                  TribeInformationTile tile, unsigned char owner,
                                                                  unsigned short hitPoints, int unk18, char unk1c,
                                                                  float totalAttack, float reloadTime, float maxRange,
                                                                  RGE_Static_Object *object)
{
    if (object == NULL)
        return NULL;
    noteIntruder(object);
    int slot = -1;
    for (int i = 0; i < m_knownObjectRoom; i++) {
        if (m_knownObjects[i].m_id == id) {
            int oldType = typeIndex(m_knownObjects[i].m_masterId, m_knownObjects[i].m_masterClass);
            int newType = typeIndex(master, objectClass);
            if (oldType != newType) {
                countType(owner, oldType, false);
                countType(owner, newType, true);
            }
            m_knownObjects[i].m_id = id;
            m_knownObjects[i].m_masterId = master;
            m_knownObjects[i].m_masterClass = objectClass;
            m_knownObjects[i].m_tile.x = tile.x;
            m_knownObjects[i].m_tile.y = tile.y;
            m_knownObjects[i].m_tile.z = tile.z;
            m_knownObjects[i].m_ownerIndex = owner;
            m_knownObjects[i].m_hitPoints = hitPoints;
            m_knownObjects[i].unk_0x18 = unk18;
            m_knownObjects[i].unk_0x1c = unk1c;
            m_knownObjects[i].m_attack = totalAttack;
            m_knownObjects[i].m_reloadTime = reloadTime;
            m_knownObjects[i].m_maxRange = maxRange;
            m_knownObjects[i].m_seenTime = g_baseGame->world->m_worldTime;
            if (object->getCarriedCount() > 0)
                m_knownObjects[i].m_isCarrying = 1;
            else
                m_knownObjects[i].m_isCarrying = 0;
            return &m_knownObjects[i];
        }
        if (m_knownObjects[i].m_id == -1 && slot == -1)
            slot = i;
    }
    // Its category counted: for the player the world names (or 0xff), an
    // object of a human player in a single player game whose command log's
    // +0x2c is 1.
    unsigned int named = (unsigned char)((World *)m_mainAI->m_worldPlayer->m_world)->m_controllingComputerPlayer;
    bool counted = m_mainAI->m_tacticalAI.getStrategicNumber(201) == 1
                   && (named == (unsigned int)m_mainAI->m_worldPlayer->m_index || named == 0xff)
                   && object->m_owner->m_index > 0 && object->m_owner->isComputer() == 0
                   && g_game->getGameOptions().pointer->mMultiPlayerKind == 0 && g_commHandler->m_commandLog.m_isMultiplayer == 1;
    if (counted) {
        int category = objectCategory(object);
        if (category != -1)
            m_learnedCategoryCounts[category]++;
    }
    if (slot == -1) {
        TribeInformationEntry34 *entries = new TribeInformationEntry34[m_knownObjectRoom * 2];
        if (entries == NULL)
            return NULL;
        int i;
        for (i = 0; i < m_knownObjectRoom; i++) {
            entries[i].m_id = m_knownObjects[i].m_id;
            entries[i].m_masterId = m_knownObjects[i].m_masterId;
            entries[i].m_masterClass = m_knownObjects[i].m_masterClass;
            entries[i].m_tile = m_knownObjects[i].m_tile;
            entries[i].m_ownerIndex = m_knownObjects[i].m_ownerIndex;
            entries[i].m_hitPoints = m_knownObjects[i].m_hitPoints;
            entries[i].unk_0x18 = m_knownObjects[i].unk_0x18;
            entries[i].unk_0x1c = m_knownObjects[i].unk_0x1c;
            entries[i].m_attack = m_knownObjects[i].m_attack;
            entries[i].m_reloadTime = m_knownObjects[i].m_reloadTime;
            entries[i].m_maxRange = m_knownObjects[i].m_maxRange;
            entries[i].m_seenTime = m_knownObjects[i].m_seenTime;
            entries[i].m_isCarrying = m_knownObjects[i].m_isCarrying;
        }
        for (; i < m_knownObjectRoom * 2; i++) {
            entries[i].m_id = -1;
            entries[i].m_masterId = -1;
            entries[i].m_masterClass = -1;
            entries[i].m_tile.x = 0;
            entries[i].m_tile.y = 0;
            entries[i].m_tile.z = 0;
            entries[i].m_ownerIndex = 0;
            entries[i].m_hitPoints = 0;
            entries[i].unk_0x18 = 0;
            entries[i].unk_0x1c = 0;
            entries[i].m_attack = 0;
            entries[i].m_reloadTime = 0;
            entries[i].m_maxRange = 0;
            entries[i].m_seenTime = -1;
            entries[i].m_isCarrying = 0;
        }
        delete[] m_knownObjects;
        m_knownObjects = entries;
        slot = m_knownObjectRoom;
        m_knownObjectRoom = slot * 2;
    }
    m_knownObjects[slot].m_id = id;
    m_knownObjects[slot].m_masterId = master;
    m_knownObjects[slot].m_masterClass = objectClass;
    m_knownObjects[slot].m_tile.x = tile.x;
    m_knownObjects[slot].m_tile.y = tile.y;
    m_knownObjects[slot].m_tile.z = tile.z;
    m_knownObjects[slot].m_ownerIndex = owner;
    m_knownObjects[slot].m_hitPoints = hitPoints;
    m_knownObjects[slot].unk_0x18 = unk18;
    m_knownObjects[slot].unk_0x1c = unk1c;
    m_knownObjects[slot].m_attack = totalAttack;
    m_knownObjects[slot].m_reloadTime = reloadTime;
    m_knownObjects[slot].m_maxRange = maxRange;
    m_knownObjects[slot].m_seenTime = g_baseGame->world->m_worldTime;
    if (object->getCarriedCount() > 0)
        m_knownObjects[slot].m_isCarrying = 1;
    else
        m_knownObjects[slot].m_isCarrying = 0;
    if (owner != m_mainAI->m_worldPlayer->m_index)
        countSighting(id);
    return &m_knownObjects[slot];
}

// 0x501230
// 0.993: the owner's index is read into a local
// first, before the slot calls, as the executable reads it.
TribeInformationEntry34 *TribeInformationAIModule::rememberObject(RGE_Static_Object *object)
{
    if (object == NULL)
        return NULL;
    TribeInformationTile tile;
    tile.x = (int)object->m_x;
    tile.y = (int)object->m_y;
    tile.z = (int)object->m_z;
    int owner = object->m_owner->m_index;
    return rememberObject(object->m_id, object->m_master->m_id, object->m_master->m_objectClass, tile,
                          owner, (unsigned short)(int)object->m_hitPoints, 0, 0,
                          object->getTotalAttack(), object->getReloadTime(), object->getMaxRange(), object);
}

// 0x5012e0
// 0.946 (the new room chosen as `room != 0 ? room
// * 2 : 100`, ifflip): the tests, stores, calls and their order are the executable's.
// The executable keeps the old list and the copied count in frame slots
// and reloads the list's length otherwise (two attempts; registers and
// frame slots only).
int TribeInformationAIModule::addResource(RGE_Static_Object *object)
{
    int kind;
    short objectClass = object->m_master->m_objectClass;
    if (objectClass == 15)
        kind = 1;
    else if (objectClass == 8)
        kind = 2;
    else {
        kind = 0;
        if (objectClass == 32)
            kind = 3;
    }
    // A boar's food is not taken to a mill.
    short master = object->m_master->m_id;
    int mills;
    if (master == 48 || master == 822 || master == 936 || master == 1139)
        mills = 0;
    else
        mills = 1;
    int room = m_resourceRooms[kind];
    int count = m_resourceCounts[kind];
    TribeInformationResource *list;
    if (count == room || (list = m_resources[kind]) == NULL) {
        int newRoom = room != 0 ? room * 2 : 100;
        list = new TribeInformationResource[newRoom];
        if (list == NULL)
            return 0;
        int i = 0;
        for (; m_resources[kind] != NULL && i < m_resourceRooms[kind]; i++) {
            list[i].m_id = m_resources[kind][i].m_id;
            list[i].m_x = m_resources[kind][i].m_x;
            list[i].m_y = m_resources[kind][i].m_y;
            list[i].m_timesChosen = m_resources[kind][i].m_timesChosen;
            list[i].m_doubledDistance = m_resources[kind][i].m_doubledDistance;
            list[i].m_skipTurns = m_resources[kind][i].m_skipTurns;
            list[i].m_isGone = m_resources[kind][i].m_isGone;
            list[i].m_distance = m_resources[kind][i].m_distance;
            list[i].m_kind = m_resources[kind][i].m_kind;
            list[i].m_dropSiteId = m_resources[kind][i].m_dropSiteId;
            list[i].m_avoidTime = m_resources[kind][i].m_avoidTime;
        }
        for (; i < newRoom; i++) {
            list[i].m_id = -1;
            list[i].m_x = 0;
            list[i].m_y = 0;
            list[i].m_timesChosen = 0;
            list[i].m_doubledDistance = 0xff;
            list[i].m_skipTurns = 0;
            list[i].m_isGone = 0;
            list[i].m_distance = 0xff;
            list[i].m_kind = -1;
            list[i].m_dropSiteId = -1;
            list[i].m_avoidTime = -1;
        }
        // TODO(decomp): the old list is let go with the sized delete of one
        // entry (0x20 bytes), as the executable does.
        if (m_resources[kind] != NULL)
            delete m_resources[kind];
        count = m_resourceCounts[kind];
        m_resourceRooms[kind] = newRoom;
        m_resources[kind] = list;
    }
    if (count < 0) {
        count = 0;
        m_resourceCounts[kind] = 0;
    }
    // An entry of its id has its distance found again.
    for (int i = 0; i < count; i++, count = m_resourceCounts[kind]) {
        if (list[i].m_id == object->m_id) {
            int dropSite = -1;
            float distance = nearestDropSite(object, 1, mills, &dropSite);
            if (distance > 255.0f)
                distance = 255.0f;
            m_resources[kind][i].m_doubledDistance = (int)distance * 2;
            m_resources[kind][i].m_dropSiteId = dropSite;
            m_resources[kind][i].m_distance = (unsigned char)(int)distance;
            if ((int)distance < m_nearestResourceDistances[kind] || m_nearestResourceDistances[kind] == -1) {
                m_nearestResourceDistances[kind] = (int)distance;
                m_nearestResourceIds[kind] = m_resources[kind][i].m_id;
            }
            return 1;
        }
    }
    list[count].m_id = object->m_id;
    int dropSite = -1;
    m_resources[kind][m_resourceCounts[kind]].m_x = (int)object->m_x;
    m_resources[kind][m_resourceCounts[kind]].m_y = (int)object->m_y;
    m_resources[kind][m_resourceCounts[kind]].m_timesChosen = 0;
    m_resources[kind][m_resourceCounts[kind]].m_skipTurns = 0;
    m_resources[kind][m_resourceCounts[kind]].m_isGone = 0;
    m_resources[kind][m_resourceCounts[kind]].m_kind = (char)kind;
    float distance = nearestDropSite(object, 1, mills, &dropSite);
    if (distance > 255.0f)
        distance = 255.0f;
    m_resources[kind][m_resourceCounts[kind]].m_distance = (unsigned char)(int)distance;
    m_resources[kind][m_resourceCounts[kind]].m_dropSiteId = dropSite;
    m_resources[kind][m_resourceCounts[kind]].m_doubledDistance = (int)distance * 2;
    m_resources[kind][m_resourceCounts[kind]].m_avoidTime = -1;
    if ((int)distance < m_nearestResourceDistances[kind] || m_nearestResourceDistances[kind] == -1) {
        m_nearestResourceDistances[kind] = (int)distance;
        m_nearestResourceIds[kind] = m_resources[kind][m_resourceCounts[kind]].m_id;
    }
    m_resourceCounts[kind]++;
    // A new berry bush, stone or gold near enough the town centre (any one
    // without a town centre).
    RGE_Static_Object *townCentre = m_mainAI->findObject(-1, 109, -1, -1, -1, -1, -1, -1, -1, -1);
    switch (kind) {
    case 0:
        if (object->m_master->m_objectClass == 7) {
            if (townCentre != NULL
                && !(object->distance_to(townCentre) < (float)m_mainAI->m_tacticalAI.getStrategicNumber(87)))
                break;
            m_bushNearTown = 1;
        }
        break;
    case 2:
        if (townCentre != NULL
            && !(object->distance_to(townCentre) < (float)m_mainAI->m_tacticalAI.getStrategicNumber(86)))
            break;
        m_stoneNearTown = 1;
        return 1;
    case 3:
        if (townCentre != NULL
            && !(object->distance_to(townCentre) < (float)m_mainAI->m_tacticalAI.getStrategicNumber(86)))
            break;
        m_goldNearTown = 1;
        return 1;
    }
    return 1;
}

// 0x501890
void TribeInformationAIModule::addTrackedType(int kind, int type)
{
    int *types = new int[m_trackedTypeCounts[kind] + 1];
    int i;
    for (i = 0; i < m_trackedTypeCounts[kind]; i++)
        types[i] = m_trackedTypes[kind][i];
    types[i] = type;
    if (m_trackedTypes[kind] != NULL)
        delete[] m_trackedTypes[kind];
    m_trackedTypes[kind] = types;
    m_trackedTypeCounts[kind]++;
}

// 0x501930
TribeInformationEntry10 *TribeInformationAIModule::findPlannedPlace(int type)
{
    for (int i = 0; i < m_buildingPlaceRoom; i++) {
        if (m_buildingPlaces[i].m_type == type && m_buildingPlaces[i].m_state == 0)
            return &m_buildingPlaces[i];
    }
    return NULL;
}

// 0x501970
void TribeInformationAIModule::fogExplored(int left, int top, int right, int bottom)
{
    TribeInformationPoint from;
    from.x = left;
    from.y = top;
    clampToMap(&from);
    TribeInformationPoint to;
    to.x = right;
    to.y = bottom;
    clampToMap(&to);
    RGE_Visible_Map *visible = m_mainAI->m_worldPlayer->m_visibleMap;
    for (int x = from.x; x <= to.x; x++) {
        for (int y = from.y; y <= to.y; y++) {
            if (m_explorationMap.getValue(x, y) != 0xff && visible->get_visible(x, y) != 15)
                m_explorationMap.setValue(x, y, 2);
        }
    }
}

// 0x501a20
void TribeInformationAIModule::countType(int player, int type, bool add)
{
    if ((unsigned int)(player - 1) <= 7 && type >= 0) {
        if (add)
            m_typeCounts[(player - 1) * 157 + type]++;
        else
            m_typeCounts[(player - 1) * 157 + type]--;
    }
}

// 0x501a70
// 0.948 (0.921 with the number chosen by the cases and
// asked once after the switch: each case asks its own number and the
// compiler merges the calls, pushing each case's constant as the executable
// does). The tests, the strategic numbers and the adds are the
// executable's; the executable places the class 42's add last (block
// layout only).
int TribeInformationAIModule::addToDefend(RGE_Static_Object *object)
{
    int objectClass = object->m_master->m_objectClass;
    int owner = object->m_owner->m_index;
    if (objectClass == 42) {
        m_objectsToDefend.addUnique(object->m_id);
        return 1;
    }
    switch (object->m_master->m_id) {
    case 45:
        if (owner != m_mainAI->m_worldPlayer->m_index)
            return 0;
        if (m_mainAI->m_tacticalAI.getStrategicNumber(70) <= 0)
            return 0;
        break;
    case 109:
        if (owner != m_mainAI->m_worldPlayer->m_index)
            return 0;
        if (m_mainAI->m_tacticalAI.getStrategicNumber(56) <= 0)
            return 0;
        break;
    case 159:
        if (m_mainAI->m_tacticalAI.getStrategicNumber(55) <= 0)
            return 0;
        break;
    default:
        switch (objectClass) {
        case 7:
            if (m_mainAI->m_tacticalAI.getStrategicNumber(52) <= 0)
                return 0;
            break;
        case 8:
            if (m_mainAI->m_tacticalAI.getStrategicNumber(51) <= 0)
                return 0;
            break;
        case 32:
            if (m_mainAI->m_tacticalAI.getStrategicNumber(50) <= 0)
                return 0;
            break;
        default:
            return 0;
        }
    }
    m_objectsToDefend.add(object->m_id);
    return 1;
}

// 0x501b80
void TribeInformationAIModule::avoidAttackedPlace(int villagerId, int attackerId, int maxProgress)
{
    if (villagerId < 0)
        return;
    RGE_Static_Object *villager = g_baseGame->world->getObject(villagerId);
    if (villager == NULL || villager->getUnitAI() == NULL)
        return;
    RGE_Static_Object *attacker = g_baseGame->world->getObject(attackerId);
    // A builder attacked by a player's unit gives up a foundation not
    // made further than the share given (-1 any), unless it is a wonder
    // (276), a wall or a gate.
    if (villager->getUnitAI()->getCurrentAction() == 0x25a && attacker != NULL && attacker->m_owner->m_index != 0) {
        RGE_Static_Object *building =
            m_mainAI->m_worldPlayer->m_world->getObject(villager->getUnitAI()->getCurrentTarget());
        if (building != NULL && building->m_state == 0) {
            TRIBE_Master_Combat_Object *master = (TRIBE_Master_Combat_Object *)building->m_master;
            int trainTime = master->m_trainTime;
            int progress;
            if (trainTime > 0)
                progress = (int)((TRIBE_Building_Object *)building)->m_buildPoints * 100 / trainTime;
            else
                progress = 0;
            if (master->m_id != 276 && master->m_objectClass != 27 && master->m_objectClass != 39
                && (maxProgress == -1 || progress <= maxProgress))
                static_cast<TRIBE_Command *>(g_baseGame->world->m_commands)->cancelBuild(building);
        }
    }
    // The resources within 6 tiles of it passed over for a while (their
    // time set), unless the attacker is a tower, a castle or a town centre
    // or the town centre is within 10 of it.
    int x = (int)villager->m_x;
    int y = (int)villager->m_y;
    if (attacker == NULL
        || (attacker->m_master->m_objectClass != 52 && attacker->m_master->m_id != 82 && attacker->m_master->m_id != 109)) {
        RGE_Static_Object *townCentre = m_mainAI->findObject(-1, 109, -1, -1, -1, -1, -1, -1, -1, -1);
        if (townCentre != NULL && !(townCentre->distance_squared_to(villager) > 10.0f * 10.0f))
            return;
    }
    for (int kind = 0; kind < 4; kind++) {
        for (int i = 0; i < m_resourceCounts[kind]; i++) {
            int dy = y - m_resources[kind][i].m_y;
            int dx = x - m_resources[kind][i].m_x;
            if (dy * dy + dx * dx <= 36)
                m_resources[kind][i].m_avoidTime = g_baseGame->world->m_worldTime;
        }
    }
}

// 0x501e80
int TribeInformationAIModule::getNearestDockDistance(int x, int y)
{
    int nearest = -1;
    for (int i = 0; i < m_playerBuildings.m_count; i++) {
        RGE_Static_Object *object = m_mainAI->getObject(m_playerBuildings[i]);
        if (object != NULL && object->m_master->m_id == 45) {
            int dx = x - (int)object->m_x;
            int dy = y - (int)object->m_y;
            // The root stored as a float, then truncated (as the
            // executable).
            float root;
            root = (float)sqrt((double)(float)(dx * dx + dy * dy));
            int distance = (int)root;
            if (distance != 0 && (nearest == -1 || distance < nearest))
                nearest = distance;
        }
    }
    return nearest;
}

// 0x501d90
void TribeInformationAIModule::refogZone(int id)
{
    RGE_Static_Object *object = m_mainAI->m_worldPlayer->m_world->getObject(id);
    if (object == NULL)
        return;
    char zone = (char)object->getOwnZone();
    RGE_Visible_Map *visible = m_mainAI->m_worldPlayer->m_visibleMap;
    for (int x = 0; x < g_baseGame->world->m_map->m_width; x++) {
        for (int y = 0; y < g_baseGame->world->m_map->m_height; y++) {
            if ((char)object->getZone(x, y) == zone && m_explorationMap.getValue(x, y) != 0xff
                && visible->get_visible(x, y) != 15)
                m_explorationMap.setValue(x, y, 2);
        }
    }
}

// 0x501f50
int TribeInformationAIModule::getNearestFoodDistance(int kind)
{
    return m_nearestResourceDistances[foodKindIndex(kind)];
}

// 0x501f90
int TribeInformationAIModule::findExploreTarget(int id, float x, float y, float *outX, float *outY)
{
    RGE_Visible_Map *visible = m_mainAI->m_worldPlayer->m_visibleMap;
    RGE_Static_Object *object = m_mainAI->m_worldPlayer->m_world->getObject(id);
    if (object == NULL)
        return 0;
    int civilian = isCivilian(object);
    char zone = (char)object->getOwnZone();
    int direction = debug_rand(__FILE__, 2304) % 4;
    int tileX = (int)x;
    int ring = 0;
    int pastLeft = 0;
    int pastRight = 0;
    int pastTop = 0;
    int pastBottom = 0;
    int tileY = (int)y;
    while (!pastLeft || !pastRight || !pastTop || !pastBottom) {
        ring++;
        for (int side = 0; side < 2; side++) {
            direction = (direction + 1) % 4;
            for (int step = 0; step < ring; step++) {
                switch (direction) {
                case 0:
                    tileY++;
                    break;
                case 1:
                    tileX++;
                    break;
                case 2:
                    tileY--;
                    break;
                case 3:
                    tileX--;
                    break;
                }
                if (tileX < 0) {
                    pastLeft = 1;
                    continue;
                }
                if (tileX >= m_mapWidth) {
                    pastRight = 1;
                    continue;
                }
                if (tileY < 0) {
                    pastTop = 1;
                    continue;
                }
                if (tileY >= m_mapHeight) {
                    pastBottom = 1;
                    continue;
                }
                char explored = (char)m_explorationMap.getValue(tileX, tileY);
                if (visible->get_visible(tileX, tileY) == 15)
                    continue;
                if (civilian == 1) {
                    if (explored != -1)
                        continue;
                } else if (civilian == 0 && explored != -1 && explored != 2)
                    continue;
                if (object->vfunc_78((float)tileX, (float)tileY) == 0
                    || (char)object->getZone(tileX, tileY) != zone)
                    continue;
                TilePoint tile;
                tile.m_x = tileX;
                tile.m_y = tileY;
                tile.m_z = (int)object->m_z;
                float length;
                if (object->canReachTile(tile, object->m_master->m_lineOfSight - 1.0f, -1, &length, -1, -1, 0) == 0) {
                    m_explorationMap.setValue(tileX, tileY, 1);
                    if (x != object->m_x || y != object->m_y)
                        return findExploreTarget(id, object->m_x, object->m_y, outX, outY);
                    int best = -1;
                    tileX = 0;
                    tileY = 0;
                    for (int column = 0; column < 4; column++) {
                        for (int row = 0; row < 4; row++) {
                            int score = m_regionCounts[column].m_counts[row * 3]
                                        + debug_rand(__FILE__, 2462) % 100
                                        + m_regionCounts[column].m_counts[row * 3 + 1] * 25;
                            if (best == -1 || score < best) {
                                best = score;
                                tileX = m_mapWidth * column / 4;
                                tileY = m_mapHeight * row / 4;
                            }
                        }
                    }
                    int sectorWidth = m_mapWidth / 4;
                    int bottom = m_mapHeight / 4 - 1 + tileY;
                    switch (debug_rand(__FILE__, 2479) % 4) {
                    case 1:
                        tileY = bottom;
                        break;
                    case 2:
                        tileX = tileX - 1 + sectorWidth;
                        tileY = bottom;
                        break;
                    case 3:
                        tileX = tileX - 1 + sectorWidth;
                        break;
                    }
                } else
                    m_explorationMap.setValue(tileX, tileY, 0);
                *outX = (float)tileX;
                *outY = (float)tileY;
                return 1;
            }
        }
    }
    refogZone(id);
    return 0;
}

// 0x501f70
int TribeInformationAIModule::getNearestFoodId(int kind)
{
    return m_nearestResourceIds[foodKindIndex(kind)];
}

// 0x5023e0
// The nearest to a place of the objects of +0xa9c of a class (-1 any;
// class 59 only when asked for), by the square of the distance; -1 for none.
int TribeInformationAIModule::findNearestObject(int objectClass, float x, float y)
{
    int nearest = -1;
    float nearestDistance = FLT_MAX;
    for (int i = 0; i < m_playerObjects.m_count; i++) {
        RGE_Static_Object *object = g_game->world->getObject(m_playerObjects[i]);
        if (object != NULL && (objectClass == -1 || object->m_master->m_objectClass == objectClass)
            && (objectClass == 0x3b || object->m_master->m_objectClass != 0x3b)) {
            float dx = object->m_x - x;
            float dy = object->m_y - y;
            float distance = dy * dy + dx * dx;
            if (distance < nearestDistance) {
                nearest = object->m_id;
                nearestDistance = distance;
            }
        }
    }
    return nearest;
}

// 0x5024c0
float TribeInformationAIModule::fogFraction()
{
    RGE_Map *map = g_baseGame->world->m_map;
    int width = map->m_width;
    int height = map->m_height;
    int count = 0;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int value = m_explorationMap.getValue(x, y);
            if (value == 0xff || value == 2)
                count++;
        }
    }
    return (float)count / (float)(height * width);
}

// 0x502560
int TribeInformationAIModule::objectCategory(RGE_Static_Object *object)
{
    short objectClass = object->m_master->m_objectClass;
    if (objectClass == 18 || objectClass == 43)
        return 5;
    if (objectClass == 28 || objectClass == 46)
        return 3;
    if (objectClass == 13 || objectClass == 54 || objectClass == 55)
        return 4;
    if (objectClass == 12 || objectClass == 57)
        return 2;
    if (objectClass == 35 || objectClass == 47)
        return 7;
    if (objectClass == 50)
        return 0;
    if (objectClass == 6 || objectClass == 45 || objectClass == 56)
        return 1;
    if (objectClass == 0 || objectClass == 36 || objectClass == 23 || objectClass == 26 || objectClass == 44)
        return 6;
    if (objectClass == 22 || objectClass == 53)
        return 8;
    return -1;
}

// 0x502670
void TribeInformationAIModule::enableWallPlacement(int ring)
{
    if (m_walls[ring].m_count >= 1)
        m_walls[ring].m_placementEnabled = 1;
}

// 0x502690
void TribeInformationAIModule::findThreatsAt(Vector3 place, ManagedArray<int> *threats)
{
    threats->m_count = 0;
    for (int i = 0; i < m_knownObjectRoom; i++) {
        if (!m_mainAI->m_worldPlayer->isEnemy(
                WorldPlayerIndexIncludingGaia((unsigned char)m_knownObjects[i].m_ownerIndex)))
            continue;
        RGE_Static_Object *object = m_mainAI->getObject(m_knownObjects[i].m_id);
        if (object == NULL || object->m_state > 2 || object->m_hitPoints < 1e-07f)
            continue;
        float apartX = (float)fabs((double)(place.x - object->m_x));
        float apartY = (float)fabs((double)(place.z - object->m_y));
        float dx = apartX - object->m_master->m_radiusX;
        float dy = apartY - object->m_master->m_radiusY;
        dx = 0.0f > dx ? 0.0f : dx;
        dy = 0.0f > dy ? 0.0f : dy;
        float distance = dy * dy + dx * dx;
        float range = object->getMaxRange();
        if (object->getMaxRange() * range >= distance)
            threats->add(object->m_id);
    }
}

// 0x5027f0
// The eight directions from one point to another, 0 to 7.
int TribeInformationAIModule::direction(TribeInformationPoint *from, TribeInformationPoint *to)
{
    int dx = to->x - from->x;
    int dy = to->y - from->y;
    if (dx == 0) {
        if (dy < 0)
            return 1;
        return 5;
    }
    if (dy == 0) {
        if (dx < 0)
            return 7;
        return 3;
    }
    if (dx < 0) {
        if (dy < 0)
            return 0;
        return 6;
    }
    if (dy < 0)
        return 2;
    return 4;
}

// 0x502860
float TribeInformationAIModule::nearestDropSite(RGE_Static_Object *object, int townCentres, int mills, int *dropSite)
{
    float nearest = FLT_MAX;
    *dropSite = -1;
    char zone = (char)object->getOwnZone();
    for (int i = 0; i < m_playerBuildings.m_count; i++) {
        RGE_Static_Object *building = g_baseGame->world->getObject(m_playerBuildings[i]);
        if (building == NULL)
            continue;
        short master = building->m_master->m_id;
        if (master == 109) {
            if (townCentres == 0)
                continue;
        } else if (master == 68) {
            if (mills == 0)
                continue;
        }
        short objectClass = object->m_master->m_objectClass;
        switch (objectClass) {
        case 5:
        case 31:
            if (master != 45)
                continue;
            break;
        case 7:
        case 9:
        case 10:
        case 33:
        case 49:
        case 58:
            if (master != 68 && master != 109)
                continue;
            break;
        case 8:
        case 32:
            if (master != 584 && master != 109)
                continue;
            break;
        case 15:
            if (master != 562 && master != 109)
                continue;
            break;
        default:
            continue;
        }
        if (objectClass != 33 && (char)object->getZone((int)building->m_x, (int)building->m_y) != zone)
            continue;
        float dx = building->m_x - object->m_x;
        float dy = building->m_y - object->m_y;
        float distance = dy * dy + dx * dx;
        if (distance < nearest) {
            nearest = distance;
            *dropSite = building->m_id;
        }
    }
    return (float)sqrt(nearest);
}

// Whether an id is one of a list's (inline).
static inline bool isListed(const int *list, int count, int id)
{
    for (int i = 0; i < count; i++) {
        if (list[i] == id)
            return true;
    }
    return false;
}

// 0x502a30
RGE_Static_Object *TribeInformationAIModule::findDropSite(RGE_Static_Object *villager)
{
    float nearestDistance = 1000.0f;
    RGE_Static_Object *nearest = NULL;
    char zone = (char)villager->getOwnZone();
    for (int i = 0; i < m_playerBuildings.m_count; i++) {
        RGE_Static_Object *site = m_mainAI->getObject(m_playerBuildings[i]);
        if (site == NULL || (char)villager->getZone((int)site->m_x, (int)site->m_y) != zone)
            continue;
        short master = site->m_master->m_id;
        switch (villager->m_heldAttribute) {
        case 0:
        case 15:
        case 16:
        case 17:
            if (master != 68 && master != 109)
                continue;
            break;
        case 1:
            if (master != 562 && master != 109)
                continue;
            break;
        case 2:
        case 3:
            if (master != 584 && master != 109)
                continue;
            break;
        default:
            continue;
        }
        float dy = site->m_y - villager->m_y;
        float dx = site->m_x - villager->m_x;
        float distance = (float)sqrt(dy * dy + dx * dx);
        if (nearest == NULL || distance < nearestDistance) {
            nearest = site;
            nearestDistance = distance;
        }
    }
    return nearest;
}

// 0x502ba0
// The entry with the latest time (+0x20) whose attacked player (+0x19) is
// its own, and, unless `relation` is -1, whose attacking player (+0x18) its
// player holds in that relation.
TribeInformationEntry28 *TribeInformationAIModule::findLatestThreat(int relation)
{
    unsigned int latest = 0;
    int found = -1;
    WorldPlayer *player = m_mainAI->m_player2;
    for (int i = 0; i < m_threatRoom; i++) {
        TribeInformationEntry28 *entry = &m_threats[i];
        if (entry->m_attackedPlayer == (unsigned int)player->m_index && (unsigned int)entry->m_time > latest
            && (relation == -1 || player->m_relations[entry->m_attackingPlayer] == (unsigned int)relation)) {
            latest = entry->m_time;
            found = i;
        }
    }
    if (found != -1)
        return &m_threats[found];
    return NULL;
}

// 0x502c50
// 0.954 (the root stored as a float before its truncation, as the
// executable; the unit and the chance one-element arrays,
// lever ag; and the two tiles passed by address as
// one-element arrays, lever ag; two attempts): the calls, their arguments, the tests, the random
// draw and the stores are the executable's in order; the rest is frame
// slots and registers (the compiler here keeps a score in the frame).
// TODO(decomp): the threat and attack maps' origin is the target's tile, and
// the tiles read go from the range before it to the range after it: the
// executable reads the maps' rows (and columns) before their first as well,
// whatever memory lies there.
int TribeInformationAIModule::findLandingPlace(int x, int y, TribeInformationPoint *place, int target, int range,
                                               int unit, int carrier)
{
    TribeInformationEntry34 *entry = findEntry(target);
    if (entry == NULL)
        return 0;
    RGE_Static_Object *carrierObject = m_mainAI->getObject(carrier);
    if (carrierObject == NULL)
        return 0;
    RGE_Static_Object *unitObject[1] = {m_mainAI->getObject(unit)};
    if (unitObject[0] == NULL)
        return 0;
    int shore[2];
    shore[0] = x;
    shore[1] = y;
    unitObject[0]->findZoneTileNear(x, y, shore, 2, 0, 4);
    char landZone = (char)unitObject[0]->getZone(shore[0], shore[1]);
    char waterZone = (char)carrierObject->getOwnZone();
    int threat = makeThreatMap((unsigned char)entry->m_ownerIndex, entry->m_tile.x, entry->m_tile.y);
    int attacks = makeAttackMap((unsigned char)entry->m_ownerIndex, entry->m_tile.x, entry->m_tile.y);
    TribeInformationPoint from;
    from.x = entry->m_tile.x - range;
    from.y = entry->m_tile.y - range;
    clampToMap(&from);
    TribeInformationPoint to;
    to.x = entry->m_tile.x + range;
    to.y = entry->m_tile.y + range;
    clampToMap(&to);
    TribeInformationPoint targetTile[1];
    targetTile[0].x = entry->m_tile.x;
    targetTile[0].y = entry->m_tile.y;
    clampToMap(targetTile);
    int best = -1;
    RGE_Visible_Map *visible = m_mainAI->m_worldPlayer->m_visibleMap;
    for (int tileX = from.x; tileX <= to.x; tileX++) {
        for (int tileY = from.y; tileY <= to.y; tileY++) {
            Terrain *terrain = getTerrainAt(tileX, tileY);
            if (visible->get_visible(tileX, tileY) == 0 || !terrain->isBeach()
                || (char)unitObject[0]->getZone(tileX, tileY) != landZone
                || (char)carrierObject->getZone(tileX, tileY) != waterZone)
                continue;
            TribeInformationPoint aroundFrom;
            aroundFrom.x = tileX - 2;
            aroundFrom.y = tileY - 2;
            clampToMap(&aroundFrom);
            TribeInformationPoint aroundTo;
            aroundTo.x = tileX + 2;
            aroundTo.y = tileY + 2;
            clampToMap(&aroundTo);
            int clear = 1;
            for (int aroundX = aroundFrom.x; aroundX <= aroundTo.x && clear; aroundX++) {
                for (int aroundY = aroundFrom.y; aroundY <= aroundTo.y && clear; aroundY++) {
                    if (!getTerrainAt(aroundX, aroundY)->isWater()) {
                        if (carrierObject->vfunc_78((float)aroundX, (float)aroundY) == 0)
                            clear = 0;
                    }
                }
            }
            if (!clear)
                continue;
            int dx = entry->m_tile.x - tileX;
            int dy = entry->m_tile.y - tileY;
            // The root stored as a float, then truncated (as the
            // executable).
            float root;
            root = (float)sqrt((double)(float)(dx * dx + dy * dy));
            int distance = (int)root;
            int chance[1] = {debug_rand(__FILE__, 9106) % (range * 3)};
            TribeInformationPoint tile[1];
            tile[0].x = tileX;
            tile[0].y = tileY;
            int blocked[2];
            int reached = 0;
            if (carrierObject->vfunc_121((int *)tile, (int *)targetTile, 1.0f, blocked) == 1)
                reached = range;
            if (threat > 0)
                chance[0] -= g_threatMap.getValue(tileX, tileY) * range / threat;
            if (attacks > 0)
                distance -= g_attackMap.getValue(tileX, tileY) * range / attacks;
            int score = distance + chance[0] + reached;
            if (best == -1 || best < score) {
                place->x = tileX;
                place->y = tileY;
                best = score;
            }
        }
    }
    if (best == -1)
        return 0;
    return 1;
}

// 0x503020
int TribeInformationAIModule::getResearchBuilding(int tech)
{
    RGE_Static_Object *building = m_mainAI->findAvailableBuilding(
        ((World *)m_mainAI->m_worldPlayer->m_world)->m_techTree->m_techs[tech].m_researchLocation);
    if (building == NULL)
        return -1;
    return building->m_id;
}

// 0x503060
int TribeInformationAIModule::getTrainBuilding(int type)
{
    RGE_Static_Object *building = m_mainAI->findAvailableBuilding(
        ((TRIBE_Master_Combat_Object *)m_mainAI->m_worldPlayer->m_masterObjects[type])->m_trainLocationId);
    if (building == NULL)
        return -1;
    return building->m_id;
}

// 0x5030a0
int TribeInformationAIModule::findGatherTarget(int resource, RGE_Static_Object *object, float *x, float *y, int *unk,
                                               int *excluded, int excludedCount, TacticalAIList *targets)
{
    *unk = -1;
    if (object != NULL) {
        short zone = object->getOwnZone();
        int boat = isBoat(object);
        TribeInformationResource *best = NULL;
        int bestScore = -1;
        int nearestGone = 0;
        for (int i = 0; i < m_resourceCounts[resource]; i++) {
            if (m_resources[resource][i].m_isGone == 1)
                continue;
            if (m_resources[resource][i].m_skipTurns != 0) {
                if (m_resources[resource][i].m_isGone == 0)
                    m_resources[resource][i].m_skipTurns--;
                continue;
            }
            if (m_resources[resource][i].m_avoidTime != -1
                && g_baseGame->world->m_worldTime - (unsigned int)m_resources[resource][i].m_avoidTime < 60000)
                continue;
            if (isListed(excluded, excludedCount, m_resources[resource][i].m_id))
                continue;
            RGE_Static_Object *target = g_baseGame->world->getObject(m_resources[resource][i].m_id);
            if (target == NULL) {
                m_resources[resource][i].m_isGone = 1;
                if (m_nearestResourceIds[resource] == m_resources[resource][i].m_id)
                    nearestGone = 1;
                continue;
            }
            // The strategic number of the most distance to a drop site.
            int maxDistance = -1;
            if (boat != 0) {
                maxDistance = m_mainAI->m_tacticalAI.getStrategicNumber(236);
            } else {
                switch (resource) {
                case 0:
                    if (target->m_master->m_objectClass == 9 || target->m_master->m_objectClass == 10)
                        maxDistance = m_mainAI->m_tacticalAI.getStrategicNumber(235);
                    else
                        maxDistance = m_mainAI->m_tacticalAI.getStrategicNumber(234);
                    break;
                case 1:
                    maxDistance = m_mainAI->m_tacticalAI.getStrategicNumber(233);
                    break;
                case 3:
                    maxDistance = m_mainAI->m_tacticalAI.getStrategicNumber(237);
                    break;
                case 2:
                    maxDistance = m_mainAI->m_tacticalAI.getStrategicNumber(238);
                    break;
                }
            }
            if (maxDistance != -1 && m_resources[resource][i].m_distance > maxDistance)
                continue;
            if (boat == 1) {
                if (target->m_master->m_objectClass != 5 && target->m_master->m_objectClass != 31
                    && target->m_master->m_objectClass != 33)
                    continue;
            } else if (boat == 0) {
                if (target->m_master->m_objectClass == 5 || target->m_master->m_objectClass == 31)
                    continue;
            }
            int gatherers = target->m_workerCount
                            + (targets != NULL ? targets->targetCount(m_resources[resource][i].m_id) : 0);
            short master = target->m_master->m_id;
            if (master == 50 || master == 1187) {
                // A farm: only one of its own player's, built, with no one on
                // it and not taken.
                if (target->m_owner->m_index != m_mainAI->m_worldPlayer->m_index || target->m_state != 2
                    || gatherers > 0 || m_takenFarms.containsValue(target->m_id))
                    continue;
            }
            if (resource == 1 && gatherers > 1)
                continue;
            if ((resource == 3 || resource == 2) && gatherers > 4)
                continue;
            if (target->m_master->m_objectClass == 7 && gatherers > 3)
                continue;
            if (isBoar(master) && target->m_state == 2) {
                if (m_mainAI->m_tacticalAI.getStrategicNumber(244) == 0)
                    continue;
                // TODO(decomp): the original's doing: the boar's slot 73 with the villager,
                // compared with the villager's own hit points (+0x34, 0x5033a9).
                if (target->getDamageFrom(object) >= object->m_hitPoints)
                    continue;
            }
            if (target->m_master->m_id == 65 && m_mainAI->m_tacticalAI.getStrategicNumber(244) == 2
                && target->m_state == 2)
                continue;
            if (isBoar(target->m_master->m_id) && target->m_state > 2 && gatherers > 7)
                continue;
            if (target->m_master->m_objectClass == 58) {
                if (gatherers > 3)
                    continue;
                if (m_mainAI->m_worldPlayer->m_visibleMap->get_visible((int)target->m_x, (int)target->m_y) != 15)
                    continue;
            }
            if (target->m_master->m_objectClass == 9 && gatherers > 3)
                continue;
            if (target->m_master->m_objectClass == 33 && gatherers > 2)
                continue;
            if ((target->m_master->m_objectClass == 5 || target->m_master->m_objectClass == 31 || target->m_master->m_objectClass == 33)
                && gatherers > 5)
                continue;
            int score = m_resources[resource][i].m_doubledDistance * 10;
            float dx = object->m_x - target->m_x;
            float dy = object->m_y - target->m_y;
            float distance = (float)sqrt(dy * dy + dx * dx);
            if (distance <= 2.0f)
                score -= 40;
            else if (distance > 4.0f)
                score += 40;
            // Sheep and berries first.
            int herdBonus = 0;
            if (target->m_master->m_objectClass == 58)
                herdBonus = -100;
            else if (target->m_master->m_objectClass == 7)
                herdBonus = -75;
            if (herdBonus != 0) {
                score = m_resources[resource][i].m_timesChosen / 150 + score + herdBonus;
                if (gatherers > 2)
                    score += 200;
            } else {
                if (target->m_master->m_objectClass == 33)
                    score += boat == 0 ? -50 : 50;
                else if (FUN_004aa9c0(target->m_master->m_id))
                    score -= 50;
                score += m_resources[resource][i].m_timesChosen / 50;
            }
            if ((target->m_master->m_objectClass == 9 || target->m_master->m_objectClass == 10) && target->m_state > 2
                && target->m_heldAmount > 25.0f)
                score -= 25;
            if ((best == NULL || score < bestScore)
                && ((target->m_master->m_objectClass == 33 && boat != 1)
                    || object->getZoneCopy(m_resources[resource][i].m_x, m_resources[resource][i].m_y) == zone)) {
                best = &m_resources[resource][i];
                *x = target->m_x;
                *y = target->m_y;
                bestScore = score;
            }
        }
        if (nearestGone == 1)
            findNearestEntry(resource);
        if (best != NULL) {
            best->m_timesChosen++;
            *unk = best->m_dropSiteId;
            return best->m_id;
        }
    }
    return -1;
}

// 0x503680
void TribeInformationAIModule::getObjectArea(RGE_Static_Object *object, int kind, int forKind,
                                             TribeInformationPoint *from, TribeInformationPoint *to)
{
    float radius = object->m_master->m_radiusX;
    int reach = (int)radius;
    from->x = (int)object->m_x - reach;
    from->y = (int)object->m_y - reach;
    int right = (int)object->m_x + reach;
    if (radius != (float)reach) {
        to->x = right;
        to->y = (int)object->m_y + reach;
    } else {
        to->x = right - 1;
        to->y = (int)object->m_y - 1 + reach;
    }
}

// 0x503750
int TribeInformationAIModule::getGroupFirstType(int group)
{
    if (hasPackage0()) {
        if (group == -294)
            return 1104;
        if (group == -293)
            return 1103;
    } else {
        if (group == -294)
            return 527;
        if (group == -293)
            return 529;
    }
    if (group == -292)
        return 539;
    switch (group) {
    case -399: return 117;
    case -398: return 79;
    case -299: return 4;
    case -298: return 39;
    case -297: return 7;
    case -296: return 74;
    case -295: return 93;
    case -291: return 35;
    case -290: return 280;
    case -289: return 279;
    case -288: return 329;
    case -287: return 38;
    case -286: return 448;
    case -285: return 1007;
    case -284: return 420;
    case -283: return 250;
    case -282: return 831;
    case -281: return 692;
    case -280: return 40;
    case -279: return 73;
    case -278: return 41;
    case -277: return 46;
    case -276: return 8;
    case -275: return 282;
    case -274: return 11;
    case -273: return 291;
    case -272: return 25;
    case -271: return 281;
    case -270: return 239;
    case -269: return 827;
    case -268: return 232;
    case -267: return 725;
    case -266: return 751;
    case -265: return 763;
    case -264: return 755;
    case -263: return 771;
    case -262: return 866;
    case -261: return 873;
    case -260: return 876;
    case -259: return 869;
    case -258: return 879;
    case -257: return 331;
    case -256: return 125;
    case -255: return 122;
    case -254: return 1004;
    case -253: return 1001;
    case -252: return 1013;
    case -251: return 1016;
    case -250: return 1010;
    case -249: return 1120;
    case -248: return 1129;
    case -247: return 1126;
    case -246: return 1132;
    case -245: return 1123;
    default: return -1;
    }
}

// 0x503b50
int TribeInformationAIModule::findGatePlace(int ring, int *line, float *x, float *y, int take)
{
    if ((unsigned int)ring <= 1) {
        TribeInformationWall *wall = &m_walls[ring];
        if (wall->m_placementEnabled != 0 && wall->m_count >= 1) {
            for (int i = 0; i < wall->m_count; i++) {
                TribeInformationWallLine *entry = &wall->m_lines[i];
                if (entry->unk_0x4 != -1 && entry->m_gateCount <= 0 && (entry->m_length >= 4 || wall->m_longLines <= 3)
                    && entry->m_length >= 3) {
                    *line = i;
                    *x = (float)(entry->m_startX + entry->m_endX) / 2.0f;
                    *y = (float)(entry->m_startY + entry->m_endY) / 2.0f;
                    if (take != 0) {
                        entry->m_gateCount++;
                        wall->m_gateCount++;
                    }
                    int odd = entry->m_length % 2;
                    if (entry->m_startX == entry->m_endX) {
                        *x = *x + 0.5f;
                        if (odd != 1)
                            *y = *y + 0.5f;
                        return 490;
                    }
                    if (entry->m_startY == entry->m_endY) {
                        if (odd != 1)
                            *x = *x + 0.5f;
                        *y = *y + 0.5f;
                        return 487;
                    }
                    if (entry->m_startY <= entry->m_endY) {
                        if (odd != 1) {
                            *x = *x + 0.5f;
                            *y = *y + 0.5f;
                        }
                        return 665;
                    }
                    if (odd != 1) {
                        *x = *x + 0.5f;
                        *y = *y + 0.5f;
                        return 673;
                    }
                    *x = *x + 1.0f;
                    return 673;
                }
            }
        }
    }
    return -1;
}

// 0x503d10
int TribeInformationAIModule::getGateCount(int ring)
{
    TribeInformationWall *wall = &m_walls[ring];
    if (wall->m_placementEnabled != 0 && wall->m_count >= 1)
        return wall->m_gateCount;
    return 0;
}

// 0x503d40
int TribeInformationAIModule::getGoal(int index)
{
    if ((unsigned int)index <= 0x1ff)
        return m_goals[index];
    return -1;
}

// 0x503d60
int TribeInformationAIModule::getLatestOfGroup(int group)
{
    int found = -1;
    for (int type = getGroupFirstType(group); type != -1; type = getGroupNextType(type)) {
        // The base's (0x74f3b0) as the executable calls it (callscan).
        if (m_mainAI->m_worldPlayer->WorldPlayerBase::isMasterAvailable(type))
            found = type;
    }
    return found;
}

// 0x503db0
int TribeInformationAIModule::getGroupNextType(int type)
{
    if (hasPackage0()) {
        switch (type) {
        case 6: return 1155;
        case 7: return 6;
        case 527: return 528;
        case 528: return -1;
        case 529: return 532;
        case 532: return -1;
        case 751: return 752;
        case 752: return 753;
        case 753: return -1;
        case 1103: return 529;
        case 1104: return 527;
        case 1155: return -1;
        }
    } else {
        switch (type) {
        case 6: return -1;
        case 7: return 6;
        case 527: return 528;
        case 528: return -1;
        case 529: return 532;
        case 532: return -1;
        case 751: return 753;
        case 753: return -1;
        }
    }
    switch (type) {
    case 4: return 24;
    case 8: return 530;
    case 11: return 561;
    case 21: return 442;
    case 24: return 492;
    case 25: return 554;
    case 35: return 422;
    case 38: return 283;
    case 39: return 474;
    case 40: return 553;
    case 41: return 555;
    case 42: return -1;
    case 46: return 557;
    case 73: return 559;
    case 74: return 75;
    case 75: return 77;
    case 77: return 473;
    case 79: return 234;
    case 93: return 358;
    case 117: return 155;
    case 122: return 216;
    case 125: return 286;
    case 155: return -1;
    case 207: return -1;
    case 216: return -1;
    case 232: return 534;
    case 234: return 235;
    case 235: return -1;
    case 239: return 558;
    case 250: return 533;
    case 279: return 542;
    case 280: return 550;
    case 281: return 531;
    case 282: return 556;
    case 283: return 569;
    case 286: return -1;
    case 291: return 560;
    case 329: return 330;
    case 330: return 207;
    case 331: return 42;
    case 358: return 359;
    case 359: return -1;
    case 420: return 691;
    case 422: return 548;
    case 441: return -1;
    case 442: return -1;
    case 448: return 546;
    case 473: return 567;
    case 474: return -1;
    case 492: return -1;
    case 530: return -1;
    case 531: return -1;
    case 533: return -1;
    case 534: return -1;
    case 539: return 21;
    case 542: return -1;
    case 546: return 441;
    case 548: return -1;
    case 550: return 588;
    case 553: return -1;
    case 554: return -1;
    case 555: return -1;
    case 556: return -1;
    case 557: return -1;
    case 558: return -1;
    case 559: return -1;
    case 560: return -1;
    case 561: return -1;
    case 567: return -1;
    case 569: return -1;
    case 588: return -1;
    case 691: return -1;
    case 692: return 694;
    case 694: return -1;
    case 725: return 726;
    case 726: return -1;
    case 755: return 757;
    case 757: return -1;
    case 763: return 765;
    case 765: return -1;
    case 771: return 773;
    case 773: return -1;
    case 827: return 829;
    case 829: return -1;
    case 831: return 832;
    case 832: return -1;
    case 866: return 868;
    case 868: return -1;
    case 869: return -1;
    case 873: return 875;
    case 875: return -1;
    case 876: return 878;
    case 878: return -1;
    case 879: return 881;
    case 881: return -1;
    case 1001: return 1003;
    case 1003: return -1;
    case 1004: return 1006;
    case 1006: return -1;
    case 1007: return 1009;
    case 1009: return -1;
    case 1010: return 1012;
    case 1012: return -1;
    case 1013: return 1015;
    case 1015: return -1;
    case 1016: return 1018;
    case 1018: return -1;
    case 1120: return 1122;
    case 1122: return -1;
    case 1123: return 1125;
    case 1125: return -1;
    case 1126: return 1128;
    case 1128: return -1;
    case 1129: return 1131;
    case 1131: return -1;
    case 1132: return 1134;
    case 1134: return -1;
    default: return -1;
    }
}

// 0x504780
// The group of types (the scripts' negative numbers, -399 to -245) an
// object type belongs to, -1 for none (getGroupFirstType's groups, the
// other way).
int TribeInformationAIModule::getTypeGroup(int type)
{
    switch (type) {
    case 117:
    case 155:
        return -399;
    case 79:
    case 234:
    case 235:
        return -398;
    case 4:
    case 24:
    case 492:
        return -299;
    case 39:
    case 474:
        return -298;
    case 6:
    case 7:
    case 1155:
        return -297;
    case 74:
    case 75:
    case 77:
    case 473:
    case 567:
        return -296;
    case 93:
    case 358:
    case 359:
        return -295;
    case 527:
    case 528:
    case 1104:
        return -294;
    case 529:
    case 532:
    case 1103:
        return -293;
    case 21:
    case 442:
    case 539:
        return -292;
    case 35:
    case 422:
    case 548:
        return -291;
    case 280:
    case 550:
    case 588:
        return -290;
    case 279:
    case 542:
        return -289;
    case 207:
    case 329:
    case 330:
        return -288;
    case 38:
    case 283:
    case 569:
        return -287;
    case 441:
    case 448:
    case 546:
        return -286;
    case 420:
    case 691:
        return -284;
    case 250:
    case 533:
        return -283;
    case 831:
    case 832:
        return -282;
    case 692:
    case 694:
        return -281;
    case 40:
    case 553:
        return -280;
    case 73:
    case 559:
        return -279;
    case 41:
    case 555:
        return -278;
    case 46:
    case 557:
        return -277;
    case 8:
    case 530:
        return -276;
    case 282:
    case 556:
        return -275;
    case 11:
    case 561:
        return -274;
    case 291:
    case 560:
        return -273;
    case 25:
    case 554:
        return -272;
    case 281:
    case 531:
        return -271;
    case 239:
    case 558:
        return -270;
    case 827:
    case 829:
        return -269;
    case 232:
    case 534:
        return -268;
    case 725:
    case 726:
        return -267;
    case 751:
    case 752:
    case 753:
        return -266;
    case 763:
    case 765:
        return -265;
    case 755:
    case 757:
        return -264;
    case 771:
    case 773:
        return -263;
    case 866:
    case 868:
        return -262;
    case 873:
    case 875:
        return -261;
    case 876:
    case 878:
        return -260;
    case 869:
    case 871:
        return -259;
    case 879:
    case 881:
        return -258;
    case 42:
    case 331:
        return -257;
    case 125:
    case 286:
        return -256;
    case 122:
    case 216:
        return -255;
    case 1004:
    case 1006:
        return -254;
    case 1001:
    case 1003:
        return -253;
    case 1013:
    case 1015:
        return -252;
    case 1016:
    case 1018:
        return -251;
    case 1010:
    case 1012:
        return -250;
    case 1120:
    case 1122:
        return -249;
    case 1129:
    case 1131:
        return -248;
    case 1126:
    case 1128:
        return -247;
    case 1132:
    case 1134:
        return -246;
    case 1123:
    case 1125:
        return -245;
    default:
        return -1;
    }
}

// 0x504f80
int TribeInformationAIModule::getWallPercentDone(int ring)
{
    TribeInformationWall *wall = &m_walls[ring];
    if (wall->m_placementEnabled != 0 && wall->m_count >= 1)
        return wall->m_percentDone;
    return 100;
}

// 0x504fb0
int TribeInformationAIModule::getWallRemainingPercent(int ring)
{
    TribeInformationWall *wall = &m_walls[ring];
    if (wall->m_placementEnabled != 0 && wall->m_count >= 1)
        return wall->m_remainingLength * 100 / wall->m_totalLength;
    return 0;
}

// 0x504ff0
int TribeInformationAIModule::getKnownBuildingCount(int player)
{
    return m_knownCounts[8 + player - 1];
}

// 0x505010
int TribeInformationAIModule::getKnownNonWallBuildingCount(int player)
{
    return m_knownCounts[player - 1];
}

// 0x505030
int TribeInformationAIModule::getKnownUnitCount(int player)
{
    return m_knownCounts[16 + player - 1];
}

// 0x505050
// TODO(decomp): the test lets type 157 through, which reads the next
// player's first count (or +0x3860 for player 8), as the executable does.
int TribeInformationAIModule::getTypeCount(int player, unsigned int type)
{
    if ((unsigned int)(player - 1) <= 7 && type <= 157)
        return m_typeCounts[(player - 1) * 157 + type];
    return -1;
}

// 0x505090
int TribeInformationAIModule::getKnownMasterCount(int player, int type)
{
    return getTypeCount(player, typeIndex((short)type, -1));
}

// 0x5050c0
int TribeInformationAIModule::countGroup255(WorldPlayer *player)
{
    if (player == NULL)
        return 0;
    int type = getGroupFirstType(-255);
    int next = getGroupNextType(type);
    int count = aiObjectCount(player, type);
    return aiObjectCount(player, next) + count;
}

// 0x505110
TribeInformationWallLine *TribeInformationAIModule::findWallLineToBuild(int ring)
{
    if ((unsigned int)ring <= 1) {
        TribeInformationWall *wall = &m_walls[ring];
        if (wall->m_placementEnabled != 0 && wall->m_count >= 1) {
            for (int i = 0; i < wall->m_count; i++) {
                TribeInformationWallLine *entry = &wall->m_lines[i];
                if (entry->m_remaining <= 0 && entry->m_buildableLength >= 1)
                    return entry;
            }
        }
    }
    return NULL;
}

// 0x505160
int TribeInformationAIModule::getWallLengthToBuild(int ring)
{
    TribeInformationWall *wall = &m_walls[ring];
    if (wall->m_placementEnabled != 0 && wall->m_count >= 1)
        return wall->m_remainingLength + wall->m_buildableLength;
    return 0;
}

// 0x5051a0
int TribeInformationAIModule::typeIndex(short master, short objectClass)
{
    if (master == 83 || objectClass == 4)
        return 101;
    if (master == 487 || objectClass == 39)
        return 10;
    switch (master) {
    case 87:
        return 0;
    case 12:
        return 1;
    case 103:
        return 2;
    case 236:
        return 3;
    case 82:
        return 4;
    case 104:
        return 5;
    case 45:
        return 6;
    case 50:
        return 7;
    case 199:
        return 8;
    case 155:
        return 9;
    case 487:
        return 10;
    case 234:
        return 11;
    case 70:
        return 12;
    case 235:
        return 13;
    case 562:
        return 14;
    case 84:
        return 15;
    case 68:
        return 16;
    case 584:
        return 17;
    case 598:
        return 18;
    case 72:
        return 19;
    case 49:
        return 20;
    case 101:
        return 21;
    case 117:
        return 22;
    case 109:
        return 23;
    case 209:
        return 24;
    case 79:
        return 25;
    case 276:
        return 26;
    case 492:
        return 27;
    case 4:
        return 28;
    case 39:
        return 29;
    case 24:
        return 30;
    case 6:
        return 31;
    case 5:
        return 32;
    case 474:
        return 33;
    case 7:
        return 34;
    case 567:
        return 35;
    case 77:
        return 36;
    case 75:
        return 37;
    case 74:
        return 38;
    case 358:
        return 39;
    case 93:
        return 40;
    case 473:
        return 41;
    case 692:
        return 42;
    case 40:
        return 43;
    case 73:
        return 44;
    case 694:
        return 45;
    case 553:
        return 46;
    case 559:
        return 47;
    case 555:
        return 48;
    case 557:
        return 49;
    case 530:
        return 50;
    case 556:
        return 51;
    case 561:
        return 52;
    case 560:
        return 53;
    case 554:
        return 54;
    case 531:
        return 55;
    case 558:
        return 56;
    case 534:
        return 57;
    case 41:
        return 58;
    case 46:
        return 59;
    case 8:
        return 60;
    case 282:
        return 61;
    case 11:
        return 62;
    case 291:
        return 63;
    case 25:
        return 64;
    case 281:
        return 65;
    case 42:
    case 331:
        return 66;
    case 239:
        return 67;
    case 232:
        return 68;
    case 125:
        return 69;
    case 420:
        return 70;
    case 527:
        return 71;
    case 691:
        return 72;
    case 533:
        return 73;
    case 532:
        return 74;
    case 529:
        return 75;
    case 13:
        return 76;
    case 442:
        return 77;
    case 539:
        return 78;
    case 528:
        return 79;
    case 250:
        return 80;
    case 17:
        return 81;
    case 545:
        return 82;
    case 21:
        return 83;
    case 128:
        return 84;
    case 35:
        return 85;
    case 36:
        return 86;
    case 422:
        return 87;
    case 542:
        return 88;
    case 280:
        return 89;
    case 550:
        return 90;
    case 279:
        return 91;
    case 588:
        return 92;
    case 548:
        return 93;
    case 329:
        return 94;
    case 283:
        return 95;
    case 330:
        return 96;
    case 38:
        return 97;
    case 546:
        return 98;
    case 569:
        return 99;
    case 448:
        return 100;
    case 441:
        return 102;
    case 359:
        return 103;
    case 440:
        return 104;
    case 725:
        return 105;
    case 726:
        return 106;
    case 751:
        return 107;
    case 752:
        return 108;
    case 763:
        return 109;
    case 765:
        return 110;
    case 755:
        return 111;
    case 757:
        return 112;
    case 771:
        return 113;
    case 773:
        return 114;
    case 775:
        return 115;
    case 827:
        return 116;
    case 829:
        return 117;
    case 831:
        return 118;
    case 832:
        return 119;
    case 1104:
        return 120;
    case 887:
        return 121;
    case 207:
        return 122;
    case 185:
        return 123;
    case 882:
        return 124;
    case 879:
        return 125;
    case 881:
        return 126;
    case 873:
        return 127;
    case 875:
        return 128;
    case 866:
        return 129;
    case 868:
        return 130;
    case 869:
        return 131;
    case 871:
        return 132;
    case 876:
        return 133;
    case 878:
        return 134;
    case 753:
        return 135;
    case 1103:
        return 136;
    case 1018:
        return 137;
    case 1016:
        return 138;
    case 1015:
        return 139;
    case 1010:
        return 140;
    case 1012:
        return 141;
    case 1007:
        return 142;
    case 1009:
        return 143;
    case 1004:
        return 144;
    case 1006:
        return 145;
    case 1120:
        return 146;
    case 1122:
        return 147;
    case 1129:
        return 148;
    case 1131:
        return 149;
    case 1126:
        return 150;
    case 1128:
        return 151;
    case 1132:
        return 152;
    case 1134:
        return 153;
    case 1123:
        return 154;
    case 1125:
        return 155;
    case 1155:
        return 156;
    }
    return -1;
}

// 0x505d30
bool TribeInformationAIModule::hasPackage0()
{
    return g_game->getGameOptions().pointer->getDlcOptions().pointer->m_dataSet.pointer->hasCompatiblePackage(0);
}

// 0x505dd0
int TribeInformationAIModule::areaRadius(int count)
{
    if (count <= 1)
        return 2;
    return count * count;
}

// 0x505df0
int TribeInformationAIModule::isNextToBeach(int x, int y)
{
    RGE_Map *map = m_mainAI->m_player2->m_world->m_map;
    int column = x;
    int row = y;
    for (int side = 0; side < 8; side++) {
        switch (side) {
        case 0:
            column = x - 1;
            row = y - 1;
            break;
        case 1:
        case 2:
            column++;
            break;
        case 3:
        case 4:
            row++;
            break;
        case 5:
        case 6:
            column--;
            break;
        case 7:
            row--;
            break;
        }
        if (column >= 0 && row >= 0 && column <= map->m_width - 1 && row <= map->m_height - 1
            && g_terrains[map->m_tileRows[row][column].m_terrain].pointer->isBeach())
            return 1;
    }
    return 0;
}

// 0x505ec0
bool TribeInformationAIModule::isThreatened(RGE_Static_Object *object, float leastRange)
{
    for (int i = 0; i < m_mainAI->m_informationAI.m_knownObjectRoom; i++) {
        RGE_Static_Object *other = m_mainAI->getObject(m_mainAI->m_informationAI.m_knownObjects[i].m_id);
        if (other == NULL)
            continue;
        float range = object->getMaxRange();
        if (range < leastRange)
            range = object->m_master->m_lineOfSight;
        if (object->distance_squared_to(other) > range * range)
            continue;
        short objectClass = other->m_master->m_objectClass;
        if (objectClass == 0 || objectClass == 6 || objectClass == 12 || objectClass == 13 || objectClass == 18
            || objectClass == 43 || objectClass == 22 || objectClass == 23 || objectClass == 24 || objectClass == 26
            || objectClass == 28 || objectClass == 35 || objectClass == 36 || objectClass == 44 || objectClass == 45
            || objectClass == 46 || objectClass == 47 || objectClass == 50 || objectClass == 51 || objectClass == 54
            || objectClass == 20 || objectClass == 55)
            return true;
    }
    return false;
}

// 0x506030
// Whether an object it knows (+0xa20) of another player than its own, in
// a zone, is of one of a list of classes (the main AI's choice of a dock,
// the strategic number 281 at 1).
bool TribeInformationAIModule::hasOtherInZone(unsigned short zone, ManagedArray<int> *classes)
{
    for (int i = 0; i < m_knownObjectRoom; i++) {
        RGE_Static_Object *object = m_mainAI->getObject(m_knownObjects[i].m_id);
        if (object != NULL && object->m_owner->m_index != m_mainAI->m_worldPlayer->m_index
            && object->getOwnZone() == zone) {
            for (int j = 0; j < classes->m_count; j++) {
                if (classes->m_values[j] == object->m_master->m_objectClass)
                    return true;
            }
        }
    }
    return false;
}

// 0x5060f0
int TribeInformationAIModule::foodKindIndex(int kind)
{
    switch (kind) {
    case 0:
        return 6;
    case 1:
        return 4;
    case 2:
        return 5;
    default:
        return 0;
    }
}

// 0x506120
int TribeInformationAIModule::isArtifactClass(int objectClass)
{
    if (objectClass == 1 || objectClass == 42 || objectClass == 30)
        return 1;
    return 0;
}

// 0x506150
int TribeInformationAIModule::isTrackedClass(int objectClass)
{
    if (isUnitClass(objectClass) != 0 || isResourceClass(objectClass) != 0 || isArtifactClass(objectClass) != 0)
        return 1;
    return 0;
}

// 0x506190
int TribeInformationAIModule::isResourceClass(int objectClass)
{
    switch (objectClass) {
    case 5:
    case 7:
    case 8:
    case 9:
    case 10:
    case 15:
    case 29:
    case 31:
    case 32:
    case 33:
    case 49:
    case 58:
        return 1;
    default:
        return 0;
    }
}

// 0x506200
int TribeInformationAIModule::isUnitClass(int objectClass)
{
    if (objectClass == 0 || objectClass == 3 || objectClass == 4 || objectClass == 24 || objectClass == 21
        || objectClass == 6 || objectClass == 25 || objectClass == 17 || objectClass == 26 || objectClass == 12
        || objectClass == 35 || objectClass == 23 || objectClass == 36 || objectClass == 28 || objectClass == 18
        || objectClass == 13 || objectClass == 2 || objectClass == 20 || objectClass == 27 || objectClass == 22
        || objectClass == 44 || objectClass == 46 || objectClass == 43 || objectClass == 45 || objectClass == 47
        || objectClass == 50 || objectClass == 51 || objectClass == 53 || objectClass == 54 || objectClass == 55
        || objectClass == 57 || objectClass == 56 || objectClass == 52 || objectClass == 49 || objectClass == 59
        || objectClass == 10)
        return 1;
    return 0;
}

// 0x506300
void TribeInformationAIModule::countSighting(int id)
{
    RGE_Static_Object *object = g_baseGame->world->getObject(id);
    if (object == NULL)
        return;
    int type = typeIndex(object->m_master->m_id, object->m_master->m_objectClass);
    if (type < 0)
        return;
    countType(object->m_owner->m_index, type, true);
    int owner = object->m_owner->m_index;
    if (isBuilding(object) != 0) {
        m_knownCounts[8 + owner - 1]++;
        if (isGate(object) == 0 && isWall(object) == 0)
            m_knownCounts[object->m_owner->m_index - 1]++;
    } else {
        m_knownCounts[16 + owner - 1]++;
    }
}

// 0x5063b0
// 0.958 (the inner area's test in the executable's operand
// order): the compiler here puts some locals in other frame slots, expands
// strncpy_s<256> (the executable calls its instance, 0x4fa090) and loads
// the objects' places before converting them.
BaseItem *TribeInformationAIModule::findBuildingPlace(BuildItem *item, int villager, int type, float size, char *name,
                                                      int innerRadius, int outerRadius, int x, int y, int *plan,
                                                      unsigned int start)
{
    TribePlacementSearch *search = (TribePlacementSearch *)plan;
    if (m_mainAI->m_tacticalAI.m_villagers.m_count <= 0)
        goto stop;
    {
        int homeId = m_mainAI->m_tacticalAI.m_villagers[0];
        if (homeId < 0)
            goto stop;
        RGE_Static_Object *home = g_baseGame->world.get()->getObject(homeId);
        if (home == NULL)
            goto stop;

        int placeType;
        float placeSize;
        char placeName[0x100];
        if (search->m_searching == 0)
            search->m_map.m_stage = 0;
        if (search->m_searching == 1) {
            placeType = search->m_type;
            placeSize = search->m_size;
            CopyText(placeName, search->m_name, 0xff);
        } else if (item != NULL) {
            placeType = item->getTypeId();
            float width = item->getWidth();
            CopyText(placeName, item->getName(), 0xff);
            placeSize = width;
        } else {
            placeType = type;
            placeSize = size;
            CopyText(placeName, name, 0xff);
        }
        int intSize = (int)placeSize;
        int sizeOdd = intSize % 2;
        int leastScore = intSize * intSize * 60;
        RGE_Master_Static_Object *master = m_mainAI->m_worldPlayer->m_masterObjects[placeType];
        if (master == NULL)
            goto stop;
        int kind = placementKind(placeType);
        if (kind == -1)
            goto stop;
        if (placeType == 109 && m_mainAI->m_tacticalAI.getStrategicNumber(266) != 0) {
            int other = Min(Max(m_mainAI->m_tacticalAI.getStrategicNumber(266), 0), 899);
            int otherKind = placementKind(other);
            if (otherKind != -1)
                kind = otherKind;
        }
        int mode = 0;
        if (item != NULL)
            mode = item->m_isForward;

        if (search->m_searching == 0) {
            search->m_player = -1;
            RGE_Static_Object *townCentre = m_mainAI->findObject(-1, 109, -1, -1, -1, -1, -1, -1, -1, -1);
            RGE_Static_Object *builder = m_mainAI->getObject(villager);
            int centreX;
            int centreY;
            if (townCentre != NULL) {
                centreX = (int)townCentre->m_x;
                centreY = (int)townCentre->m_y;
            } else if (builder != NULL) {
                centreX = (int)builder->m_x;
                centreY = (int)builder->m_y;
            } else {
                centreX = (int)home->m_x;
                centreY = (int)home->m_y;
            }
            if (mode == 0) {
                if (item == NULL && search->m_searching != 1) {
                    search->m_centre.x = x;
                    search->m_centre.y = y;
                } else {
                    search->m_centre.x = centreX;
                    search->m_centre.y = centreY;
                }
                if (townCentre != NULL)
                    search->m_zone = (unsigned short)townCentre->getOwnZone();
                else
                    search->m_zone = (unsigned short)home->getOwnZone();
            } else if (mode == 2) {
                // Near the nearest building of the player to fight that
                // is not too near its town.
                search->m_player = m_mainAI->m_tacticalAI.m_placementPlayer;
                if (search->m_player < 0)
                    goto stop;
                RGE_Static_Object *nearest = NULL;
                float nearestDistance = FLT_MAX;
                for (int i = 0; i < m_knownObjectRoom; i++) {
                    if (m_knownObjects[i].m_id == -1 || (unsigned char)m_knownObjects[i].m_ownerIndex != search->m_player)
                        continue;
                    RGE_Static_Object *object = m_mainAI->getObject(m_knownObjects[i].m_id);
                    if (object == NULL || object->m_state > 2)
                        continue;
                    float dx = object->m_x - (float)centreX;
                    float dy = object->m_y - (float)centreY;
                    float distance = dy * dy + dx * dx;
                    int range = m_mainAI->m_tacticalAI.m_placementDistance;
                    if ((float)(range * range) > distance
                        || object->m_master->m_id != m_mainAI->m_tacticalAI.m_placementObject)
                        continue;
                    if (nearestDistance > distance) {
                        nearestDistance = distance;
                        nearest = object;
                    }
                }
                float targetX;
                float targetY;
                if (nearest != NULL) {
                    targetX = nearest->m_x;
                    targetY = nearest->m_y;
                } else {
                    targetX = (float)(m_mainAI->m_informationAI.getMapWidth() / 2);
                    targetY = (float)(m_mainAI->m_informationAI.getMapHeight() / 2);
                }
                int fromX = centreX;
                int fromY = centreY;
                if (m_mainAI->getStrategicNumber(270) == 1) {
                    fromX = m_mainAI->m_informationAI.getMapWidth() / 2;
                    fromY = m_mainAI->m_informationAI.getMapHeight() / 2;
                }
                if (nearest == NULL) {
                    search->m_centre.x = (int)targetX;
                    search->m_centre.y = (int)targetY;
                } else {
                    search->m_zone = (unsigned short)nearest->getOwnZone();
                    if (townCentre != NULL && (unsigned short)townCentre->getOwnZone() == search->m_zone) {
                        float dx = targetX - (float)fromX;
                        float dy = targetY - (float)fromY;
                        float distance = (float)sqrt(dy * dy + dx * dx);
                        search->m_centre.x = (int)(targetX - 15.0f / distance * dx);
                        search->m_centre.y = (int)(targetY - 15.0f / distance * dy);
                    }
                }
            } else {
                // Near the nearest building of the player to fight (its
                // town centre first), 30 tiles from the town at least.
                search->m_player = m_mainAI->m_diplomacyAI.chooseEnemyByNumbers();
                if (search->m_player < 0)
                    goto stop;
                RGE_Static_Object *nearest = NULL;
                float nearestDistance = FLT_MAX;
                for (int i = 0; i < m_knownObjectRoom; i++) {
                    if (m_knownObjects[i].m_id == -1 || (unsigned char)m_knownObjects[i].m_ownerIndex != search->m_player)
                        continue;
                    RGE_Static_Object *object = m_mainAI->getObject(m_knownObjects[i].m_id);
                    if (object == NULL || object->m_state > 2 || isBuilding(object) == 0)
                        continue;
                    float dx = object->m_x - (float)centreX;
                    float dy = object->m_y - (float)centreY;
                    float distance = dy * dy + dx * dx;
                    if (900.0f > distance)
                        continue;
                    if (object->m_master->m_id == 109) {
                        nearest = object;
                        break;
                    }
                    if (nearestDistance > distance) {
                        nearestDistance = distance;
                        nearest = object;
                    }
                }
                if (nearest == NULL)
                    goto stop;
                search->m_zone = (unsigned short)nearest->getOwnZone();
                if (townCentre != NULL && (unsigned short)townCentre->getOwnZone() == search->m_zone) {
                    float dx = nearest->m_x - (float)centreX;
                    float dy = nearest->m_y - (float)centreY;
                    float distance = (float)sqrt(dy * dy + dx * dx);
                    search->m_centre.x = (int)(nearest->m_x - 15.0f / distance * dx);
                    search->m_centre.y = (int)(nearest->m_y - 15.0f / distance * dy);
                } else {
                    search->m_centre.x = (int)nearest->m_x;
                    search->m_centre.y = (int)nearest->m_y;
                }
            }

            if (item == NULL && search->m_searching != 1) {
                search->m_zone = (unsigned short)home->getZone(x, y);
            } else if (mode == 0) {
                switch (kind) {
                case 1:
                case 11:
                    innerRadius = 7;
                    outerRadius = m_mainAI->m_tacticalAI.getStrategicNumber(86);
                    break;
                case 2:
                    innerRadius = 4;
                    outerRadius = m_mainAI->m_tacticalAI.getStrategicNumber(87);
                    break;
                case 3:
                case 4:
                    innerRadius = m_mainAI->m_tacticalAI.getStrategicNumber(73);
                    outerRadius = m_mainAI->m_tacticalAI.getStrategicNumber(74);
                    break;
                case 9:
                    innerRadius = 1;
                    outerRadius = m_mainAI->m_tacticalAI.getStrategicNumber(74);
                    break;
                case 12:
                    innerRadius = m_mainAI->m_tacticalAI.getStrategicNumber(74);
                    outerRadius = m_mainAI->m_tacticalAI.getStrategicNumber(74) * 2;
                    break;
                default:
                    innerRadius = 4;
                    outerRadius = m_mainAI->m_tacticalAI.getStrategicNumber(74);
                    break;
                }
            } else {
                innerRadius = 0;
                outerRadius = m_mainAI->m_tacticalAI.getStrategicNumber(268);
            }
            if (innerRadius >= outerRadius)
                goto stop;
            search->m_areaStart.x = search->m_centre.x - outerRadius;
            search->m_areaStart.y = search->m_centre.y - outerRadius;
            clampToMap(&search->m_areaStart);
            search->m_areaEnd.x = search->m_centre.x + outerRadius;
            search->m_areaEnd.y = search->m_centre.y + outerRadius;
            clampToMap(&search->m_areaEnd);
            search->m_innerStart.x = search->m_centre.x - innerRadius;
            search->m_innerStart.y = search->m_centre.y - innerRadius;
            clampToMap(&search->m_innerStart);
            search->m_innerEnd.x = search->m_centre.x + innerRadius;
            search->m_innerEnd.y = search->m_centre.y + innerRadius;
            clampToMap(&search->m_innerEnd);
        }

        TribeInformationEntry10 *planned;
        if (item != NULL && search->m_searching == 0 && (planned = findPlannedPlace(placeType)) != NULL) {
            if (kind == 4) {
                m_lastWallPlaces[2] = m_lastWallPlaces[0];
                m_lastWallPlaces[3] = m_lastWallPlaces[1];
                m_lastWallPlaces[0] = planned->m_x;
                m_lastWallPlaces[1] = planned->m_y;
            }
            ConstructionItem *place;
            if (sizeOdd == 1)
                place = new ConstructionItem((float)planned->m_x + 0.5f, (float)planned->m_y + 0.5f, 1.0f,
                                             placeSize, placeSize, 1.0f, placeType, placeName);
            else
                place = new ConstructionItem((float)planned->m_x, (float)planned->m_y, 1.0f, placeSize,
                                             placeSize, 1.0f, placeType, placeName);
            planned->m_state = 1;
            search->m_searching = 0;
            return place;
        }

        unsigned int allowance = m_mainAI->m_worldPlayer->m_world->getAITimeLeft();
        int offset;
        int bestX;
        int bestY;
        int bestScore;
        int column;
        if (search->m_searching == 0) {
            int range = m_mainAI->m_tacticalAI.getStrategicNumber(168);
            if (range > 0)
                offset = debug_rand(__FILE__, 5459) % range;
            else
                offset = 0;
            bestX = -1;
            bestY = -1;
            bestScore = -1;
            column = search->m_areaStart.x;
        } else {
            offset = search->m_offset;
            bestX = search->m_bestX;
            bestY = search->m_bestY;
            bestScore = search->m_bestScore;
            column = search->m_x;
        }
        if (search->m_map.m_stage != 8) {
            TribeInformationPoint from;
            from.x = search->m_areaStart.x - 2;
            from.y = search->m_areaStart.y - 2;
            clampToMap(&from);
            TribeInformationPoint to;
            to.x = search->m_areaEnd.x + 2;
            to.y = search->m_areaEnd.y + 2;
            clampToMap(&to);
            if (makePlacementMap(kind, placeType, &search->m_centre, &from, &to, mode, start, allowance,
                                 &search->m_map) == 0) {
                search->m_type = placeType;
                CopyText(search->m_name, placeName, 0xff);
                search->m_villager = villager;
                search->m_bestX = bestX;
                search->m_bestY = bestY;
                search->m_bestScore = bestScore;
                search->m_offset = offset;
                search->m_size = placeSize;
                search->m_searching = 1;
                search->m_x = column;
                search->m_item = item;
                return NULL;
            }
        }

        int skipInner = 0;
        if (kind == 4 || kind == 3 || kind == 12)
            skipInner = 1;
        int firstColumn = 1;
        for (; column <= search->m_areaEnd.x; column++) {
            if (firstColumn != 0)
                firstColumn = 0;
            else if (m_mainAI->m_worldPlayer->m_world->getTime() - start >= allowance) {
                search->m_type = placeType;
                CopyText(search->m_name, placeName, 0xff);
                search->m_villager = villager;
                search->m_bestX = bestX;
                search->m_bestY = bestY;
                search->m_bestScore = bestScore;
                search->m_x = column;
                search->m_offset = offset;
                search->m_size = placeSize;
                search->m_searching = 1;
                search->m_item = item;
                return NULL;
            }
            for (int row = search->m_areaStart.y; row <= search->m_areaEnd.y; row++) {
                if (skipInner == 1 && search->m_innerStart.x <= column && column <= search->m_innerEnd.x
                    && search->m_innerStart.y <= row && row <= search->m_innerEnd.y)
                    continue;
                // The tiles under the building (with a tile of room for
                // most kinds).
                int half = intSize / 2;
                int room = m_mainAI->getStrategicNumber(272) != 1;
                TribeInformationPoint from;
                TribeInformationPoint to;
                if (sizeOdd == 1) {
                    switch (kind) {
                    case 1:
                    case 2:
                    case 11:
                        from.x = column - room - half;
                        from.y = row - room - half;
                        to.x = column + half + room;
                        to.y = row + half + room;
                        break;
                    case 4:
                    case 6:
                    case 8:
                    case 12:
                        from.x = column - half;
                        from.y = row - half;
                        to.x = column + half;
                        to.y = row + half;
                        break;
                    default:
                        from.x = column - half - 1;
                        from.y = row - half - 1;
                        to.x = column + 1 + half;
                        to.y = row + 1 + half;
                        break;
                    }
                } else {
                    switch (kind) {
                    case 1:
                    case 2:
                    case 11:
                        from.x = column - room - half;
                        from.y = row - room - half;
                        to.x = column + half;
                        to.y = row + half;
                        break;
                    case 4:
                    case 6:
                    case 8:
                    case 12:
                        from.x = column - half;
                        from.y = row - half;
                        to.x = column - 1 + half;
                        to.y = row - 1 + half;
                        break;
                    default:
                        from.x = column - half - 1;
                        from.y = row - half - 1;
                        to.x = column + half;
                        to.y = row + half;
                        break;
                    }
                }
                if (clampToMap(&from) == 1 || clampToMap(&to) == 1)
                    continue;
                int score = 0;
                int blocked = 0;
                for (int tileX = from.x; tileX <= to.x && blocked == 0; tileX++) {
                    for (int tileY = from.y; tileY <= to.y && blocked == 0; tileY++) {
                        int value = g_placementMap.getValue(tileX, tileY);
                        if (value == 0xff)
                            blocked = 1;
                        else
                            score += value;
                    }
                }
                if (blocked == 1)
                    continue;

                if (kind == 4) {
                    // A wall: better in line with the last one, along the
                    // side of the town it lies on.
                    TribeInformationPoint here;
                    here.x = column;
                    here.y = row;
                    TribeInformationPoint *last = (TribeInformationPoint *)&m_lastWallPlaces[0];
                    int lastX = last->x;
                    if (lastX != -1 && isNextTo(last, &here, 0) == 0)
                        score /= 2;
                    int way = direction(last, &here);
                    if (way % 2 == 1)
                        score *= 3;
                    if (direction((TribeInformationPoint *)&m_lastWallPlaces[2], last) == way)
                        score *= 3;
                    int acrossX = abs(lastX - search->m_centre.x);
                    int acrossY = abs(m_lastWallPlaces[1] - search->m_centre.y);
                    if (acrossX > acrossY) {
                        if (way == 1 || way == 5)
                            score *= 3;
                    } else if (acrossX < acrossY) {
                        if (way == 3 || way == 7)
                            score *= 3;
                    }
                } else {
                    int planned = 0;
                    if (kind == 1 || kind == 2 || kind == 11) {
                        int range = m_mainAI->getStrategicNumber(248);
                        if (range > 0)
                            range++;
                        else
                            range = 10;
                        planned = isPlannedNear(placeType, column, row, range);
                    } else if (kind != 6 && kind != 10 && kind != 8) {
                        planned = isPlannedNear(placeType, column, row, intSize);
                    }
                    if (planned == 1)
                        score /= 10;
                    if (kind == 1 || kind == 2 || kind == 11) {
                        int dx = column - search->m_centre.x;
                        int dy = row - search->m_centre.y;
                        float distance = (float)sqrt((float)(dy * dy + dx * dx));
                        int beyond = (int)distance - 10;
                        if (beyond > 0) {
                            int lowered = score - beyond / 5;
                            if (lowered > leastScore)
                                score = lowered;
                        }
                    }
                }

                bool nearer = false;
                if (bestScore == score) {
                    float dx = (float)(search->m_centre.x - column);
                    float bestDx = (float)(search->m_centre.x - bestX);
                    float dy = (float)(search->m_centre.y - row);
                    float bestDy = (float)(search->m_centre.y - bestY);
                    float closer = (dy * dy + dx * dx) - (bestDy * bestDy + bestDx * bestDx);
                    if (closer > -2.0f && 2.0f > closer)
                        nearer = debug_rand(__FILE__, 5877) % 2 != 0;
                    else if (closer < 0.0f)
                        nearer = true;
                }
                if ((bestScore == -1 || bestScore < score || (bestScore == score && nearer))
                    && isPlannedTaken(placeType, column, row) == 0) {
                    char clearance;
                    if ((kind == 1 || kind == 2 || kind == 11) && m_mainAI->getStrategicNumber(272) >= 1)
                        clearance = 0;
                    else
                        clearance = 1;
                    int obstacle = -1;
                    if (master->checkPlacement(m_mainAI->m_worldPlayer, (float)column + 0.5f, (float)row + 0.5f, &obstacle,
                                        1, 1, 1, clearance, 1, 1, NULL, 0)
                        == 0) {
                        bestX = column;
                        bestY = row;
                        bestScore = score;
                    }
                }
            }
        }

        if (bestScore == -1) {
            if (kind == 4) {
                m_lastWallPlaces[2] = m_lastWallPlaces[0];
                m_lastWallPlaces[3] = m_lastWallPlaces[1];
                m_lastWallPlaces[0] = -1;
                m_lastWallPlaces[1] = -1;
            }
            goto stop;
        }
        if (kind == 4) {
            m_lastWallPlaces[2] = m_lastWallPlaces[0];
            m_lastWallPlaces[3] = m_lastWallPlaces[1];
            m_lastWallPlaces[0] = bestX;
            m_lastWallPlaces[1] = bestY;
        }
        if (item == NULL && search->m_searching != 1) {
            setBuildingPlace(placeType, bestX, bestY, 0);
            search->m_searching = 0;
            // TODO(decomp): 1 for a place only noted, as the executable
            // returns it.
            return (BaseItem *)1;
        }
        ConstructionItem *place;
        if (sizeOdd == 1)
            place = new ConstructionItem((float)bestX + 0.5f, (float)bestY + 0.5f, 1.0f, placeSize, placeSize, 1.0f,
                                         placeType, placeName);
        else
            place = new ConstructionItem((float)bestX, (float)bestY, 1.0f, placeSize, placeSize, 1.0f, placeType,
                                         placeName);
        search->m_searching = 0;
        return place;
    }
stop:
    search->m_searching = 0;
    return NULL;
}

// 0x507cb0
// 0.938: the tests, stores and the frees are the executable's in its order;
// the compiler here keeps the ring's address in a frame slot for the last
// store and loads a segment's end once more (two attempts; layout only).
void TribeInformationAIModule::setWall(int ring, TerrainWall *wall)
{
    if ((unsigned int)ring > 1)
        return;
    m_walls[ring].m_placementEnabled = 0;
    m_walls[ring].m_count = 0;
    m_walls[ring].m_gateCount = 0;
    m_walls[ring].m_longLines = 0;
    m_walls[ring].m_percentDone = 0;
    m_walls[ring].m_totalLength = 0;
    m_walls[ring].m_remainingLength = 0;
    m_walls[ring].m_buildableLength = 0;
    m_walls[ring].m_nextLineIndex = 0;
    m_walls[ring].unk_0x24 = 0;
    m_walls[ring].m_lines = NULL;
    int count = wall->m_count;
    if (count < 1)
        return;
    m_walls[ring].m_count = count;
    m_walls[ring].m_lines = new TribeInformationWallLine[count];
    TerrainWallSegment *segment = wall->m_segments;
    for (int i = 0; i < count; i++) {
        if (segment == NULL)
            break;
        TribeInformationWallLine *line = &m_walls[ring].m_lines[i];
        line->m_inWater = segment->m_onLand == false;
        line->unk_0x4 = -1;
        line->m_gateCount = 0;
        int length = segment->m_length;
        line->m_length = length;
        line->m_remaining = length;
        line->m_buildableLength = 0;
        m_walls[ring].m_totalLength += length;
        if (line->m_length > 3 && line->m_inWater == 0)
            m_walls[ring].m_longLines++;
        if (segment->m_startX <= segment->m_endX) {
            line->m_startX = segment->m_startX;
            line->m_startY = segment->m_startY;
            line->m_endX = segment->m_endX;
            line->m_endY = segment->m_endY;
        } else {
            line->m_startX = segment->m_endX;
            line->m_startY = segment->m_endY;
            line->m_endX = segment->m_startX;
            line->m_endY = segment->m_startY;
        }
        TerrainWallSegment *next = segment->m_next;
        delete segment;
        segment = next;
    }
    wall->m_segments = NULL;
    m_walls[ring].m_remainingLength = m_walls[ring].m_totalLength;
    m_walls[ring].m_buildableLength = 0;
    m_walls[ring].m_percentDone = 100 - m_walls[ring].m_remainingLength * 100 / m_walls[ring].m_totalLength;
}

// 0x507e60
int TribeInformationAIModule::startGame()
{
    RGE_Map *map = m_mainAI->m_worldPlayer->m_world->m_map;
    m_mapWidth = map->m_width;
    m_mapHeight = map->m_height;
    PlayerProfiles *profiles = g_playerProfileManager->m_profiles.pointer;
    formatText(m_profileName, "profiles\\%s.uh", profiles->m_profiles[profiles->m_current].pointer->m_name);
    return 1;
}

// 0x507ef0
int TribeInformationAIModule::isPlannedTaken(int type, int x, int y)
{
    for (int i = 0; i < m_buildingPlaceRoom; i++) {
        if (m_buildingPlaces[i].m_type == type && m_buildingPlaces[i].m_state == 2 && m_buildingPlaces[i].m_x == x
            && m_buildingPlaces[i].m_y == y)
            return 1;
    }
    return 0;
}

// 0x507f50
int TribeInformationAIModule::isBoat(RGE_Static_Object *object)
{
    short objectClass = object->m_master->m_objectClass;
    if (objectClass == 21 || objectClass == 2 || objectClass == 20 || objectClass == 22 || objectClass == 53
        || object->m_master->m_id == 199)
        return 1;
    return 0;
}

// 0x507fa0
int TribeInformationAIModule::isBuilding(RGE_Static_Object *object)
{
    switch (object->m_master->m_objectClass) {
    case 3:
    case 27:
    case 39:
    case 49:
    case 52:
    case 60:
        return 1;
    default:
        return 0;
    }
}

// 0x508020
int TribeInformationAIModule::isCivilian(RGE_Static_Object *object)
{
    return object->m_master->m_objectClass == 4;
}

// 0x508040
int TribeInformationAIModule::isGate(RGE_Static_Object *object)
{
    return object->m_master->m_objectClass == 39;
}

// 0x508060
int TribeInformationAIModule::isNextTo(TribeInformationPoint *first, TribeInformationPoint *second, int diagonal)
{
    int distance = (second->y - first->y) * (second->y - first->y) + (second->x - first->x) * (second->x - first->x);
    if (diagonal == 0) {
        if (distance > 1)
            return 0;
    } else if (diagonal == 1) {
        if (distance > 2)
            return 0;
    }
    return 1;
}

// 0x5080a0
int TribeInformationAIModule::isWall(RGE_Static_Object *object)
{
    return object->m_master->m_objectClass == 27;
}

// 0x5080c0
// The same object last seen (its entry's +0x2c the greatest; the last of
// equal times), NULL for none (the number 281 at 2).
TribeInformationEntry34 *TribeInformationAIModule::findLastSeenInZone(unsigned short zone, ManagedArray<int> *classes)
{
    unsigned int lastTime = 0;
    TribeInformationEntry34 *last = NULL;
    for (int i = 0; i < m_knownObjectRoom; i++) {
        TribeInformationEntry34 *entry = &m_knownObjects[i];
        RGE_Static_Object *object = m_mainAI->getObject(entry->m_id);
        if (object != NULL && object->m_owner->m_index != m_mainAI->m_worldPlayer->m_index
            && object->getOwnZone() == zone) {
            for (int j = 0; j < classes->m_count; j++) {
                if (classes->m_values[j] == object->m_master->m_objectClass) {
                    if ((unsigned int)entry->m_seenTime >= lastTime) {
                        lastTime = entry->m_seenTime;
                        last = entry;
                    }
                    break;
                }
            }
        }
    }
    return last;
}

// 0x5081a0
// What saveLearnInfo wrote read back, from the file of the scenario's name,
// the current profile's name and the player's index (or the default one
// for no scenario), its name kept at +0x2128. A file that cannot be opened
// is no failure. Each +0x2120 entry goes through recordAttack, each +0xa20
// one through rememberObject (and its id into +0xa38), each id of the
// lists at +0xa4c and +0xa60 added unless there.
// TODO(decomp): the +0xa20 entries are read 0x34 bytes at a time where
// saveLearnInfo writes 0x30 (field by field, the last 4 bytes of the
// object's entry not written): a file the save wrote is read out of step.
// The resource lists are allocated anew (the old ones are not freed) for
// the room read, even none.
// 0.890: the calls, reads, tests and stores match in order; the executable
// keeps one more copy of the result's address in its frame (stored once,
// never read), so every slot is 4 bytes off (layout only, two attempts).
Result TribeInformationAIModule::loadLearnInfo(const char *scenarioName)
{
    int index = m_mainAI->m_worldPlayer->m_index;
    if (scenarioName == NULL) {
        formatText(m_learnFile, "profiles\\default.%d", index);
    } else {
        PlayerProfiles *profiles = g_playerProfileManager->m_profiles.pointer;
        formatText(m_learnFile, "profiles\\%s%s.%d", scenarioName,
                   profiles->m_profiles[profiles->m_current].pointer->m_name, index);
    }
    ref_ptr<RgeFile> file;
    Result opened = RgeFile::openRead(&file, FilePath((StoragePoint)0, String(m_learnFile)));
    if (opened) {
        RgeStream stream(file, 0);
        Stream *pS = &stream;
        RESULT_CHECK(pS->Read(&m_mapWidth, 4));
        RESULT_CHECK(pS->Read(&m_mapHeight, 4));
        int count;
        RESULT_CHECK(pS->Read(&count, 4));
        for (int i = 0; i < count; i++) {
            TribeInformationEntry28 attack;
            RESULT_CHECK(pS->Read(&attack, sizeof(attack)));
            recordAttack(attack.unk_0x4, attack.m_left, attack.m_top, attack.m_right, attack.m_bottom,
                         attack.m_attackingPlayer, attack.m_attackedPlayer, attack.unk_0x1a, attack.unk_0x1c, attack.m_time,
                         attack.unk_0x24);
        }
        RESULT_CHECK(pS->Read(&count, 4));
        for (int i = 0; i < count; i++) {
            TribeInformationEntry34 seen;
            RESULT_CHECK(pS->Read(&seen, sizeof(seen)));
            rememberObject(seen.m_id, seen.m_masterId, seen.m_masterClass, seen.m_tile, seen.m_ownerIndex, seen.m_hitPoints,
                           seen.unk_0x18, seen.unk_0x1c, seen.m_attack, seen.m_reloadTime, seen.m_maxRange, NULL);
            m_seenUnits.add(seen.m_id);
        }
        for (int kind = 0; kind < 4; kind++) {
            RESULT_CHECK(pS->Read(&m_resourceRooms[kind], 4));
            RESULT_CHECK(pS->Read(&m_resourceCounts[kind], 4));
            m_resources[kind] = new TribeInformationResource[m_resourceRooms[kind]];
            RESULT_CHECK(pS->Read(m_resources[kind], m_resourceRooms[kind] * sizeof(TribeInformationResource)));
        }
        int value;
        RESULT_CHECK(pS->Read(&count, 4));
        for (int i = 0; i < count; i++) {
            RESULT_CHECK(pS->Read(&value, 4));
            m_seenArtifacts.addUnique(value);
        }
        RESULT_CHECK(pS->Read(&count, 4));
        for (int i = 0; i < count; i++) {
            RESULT_CHECK(pS->Read(&value, 4));
            m_objectsToDefend.addUnique(value);
        }
    }
    return Result();
}

// 0x509120
void TribeInformationAIModule::exploreWholeMap()
{
    RGE_Map *map = m_mainAI->m_worldPlayer->m_world->m_map;
    for (int x = 0; x < m_mapWidth; x++) {
        for (int y = 0; y < m_mapHeight; y++) {
            unsigned char terrain = map->m_tileRows[y][x].m_terrain;
            if (m_mapWidth != -1) {
                int column = x * 4 / m_mapWidth;
                int row = y * 4 / m_mapHeight;
                m_regionCounts[column].m_counts[row * 3]++;
            }
            m_explorationMap.setValue(x, y, 0);
            RGE_Tile *tile = &map->m_tileRows[y][x];
            int trees = 0;
            for (int j = 0; j < tile->m_objectCount; j++) {
                RGE_Static_Object *object = tile->m_objectArray[j];
                int objectClass = object->m_master->m_objectClass;
                if (isTrackedClass(objectClass) == 1)
                    seeObject(object, 0);
                if (objectClass == 15)
                    trees++;
            }
            if (trees > 0
                && (terrain == 10 || terrain == 19 || terrain == 13 || terrain == 20 || terrain == 21 || terrain == 18
                    || terrain == 17 || terrain == 48 || terrain == 49 || terrain == 50 || terrain == 55
                    || terrain == 56)) {
                m_forestTiles++;
            }
        }
    }
}

// 0x5092e0
int TribeInformationAIModule::clampToMap(TribeInformationPoint *point)
{
    int clamped = 0;
    if (point->x < 0) {
        point->x = 0;
        clamped = 1;
    } else if (point->x >= m_mapWidth) {
        point->x = m_mapWidth - 1;
        clamped = 1;
    }
    if (point->y < 0) {
        point->y = 0;
        return 1;
    }
    if (point->y >= m_mapHeight) {
        point->y = m_mapHeight - 1;
        clamped = 1;
    }
    return clamped;
}

// 0x509340
int TribeInformationAIModule::getMapWidth()
{
    if (m_mapWidth == -1)
        m_mapWidth = m_mainAI->m_player2->m_world->m_map->m_width;
    return m_mapWidth;
}

// 0x509370
int TribeInformationAIModule::getMapHeight()
{
    if (m_mapHeight == -1)
        m_mapHeight = m_mainAI->m_player2->m_world->m_map->m_height;
    return m_mapHeight;
}

// 0x5093a0
int TribeInformationAIModule::countDocksInZone(int zone, RGE_Zone_Map *zoneMap)
{
    int count = 0;
    for (int i = 0; i < m_playerBuildings.m_count; i++) {
        RGE_Static_Object *object = m_mainAI->getObject(m_playerBuildings[i]);
        if (object != NULL && object->m_master->m_id == 45
            && (unsigned char)zoneMap->getZone((int)object->m_x, (int)object->m_y) == zone)
            count++;
    }
    return count;
}

// 0x509430
int TribeInformationAIModule::countObjects(int ownerIndex, int player)
{
    int count = 0;
    for (int i = 0; i < m_knownObjectRoom; i++) {
        if (m_knownObjects[i].m_id != -1) {
            RGE_Static_Object *object = m_mainAI->m_player2->m_world->getObject(m_knownObjects[i].m_id);
            if (object != NULL && object->m_owner->m_index == player
                && (ownerIndex == -1 || ownerIndex == (unsigned char)m_knownObjects[i].m_ownerIndex))
                count++;
        }
    }
    return count;
}

// 0x5094c0
// The radius is squared in place before the loop (with the
// owner's test the executable's way round, exact).
int TribeInformationAIModule::countNear(unsigned int owner, int x, int y, int radius)
{
    int count = 0;
    radius *= radius;
    for (int i = 0; i < m_knownObjectRoom; i++) {
        unsigned int entryOwner = (unsigned char)m_knownObjects[i].m_ownerIndex;
        if (owner != (unsigned int)-1) {
            if (entryOwner != owner)
                continue;
        } else if (!m_mainAI->m_worldPlayer->isEnemy(WorldPlayerIndexIncludingGaia(entryOwner))) {
            continue;
        }
        int dx = m_knownObjects[i].m_tile.x - x;
        int dy = m_knownObjects[i].m_tile.y - y;
        if (dy * dy + dx * dx <= radius)
            count++;
    }
    return count;
}

// 0x509570
TribeInformationEntry34 *TribeInformationAIModule::findEntry(int id)
{
    if (id != -1) {
        for (int i = 0; i < m_knownObjectRoom; i++) {
            if (m_knownObjects[i].m_id == id)
                return &m_knownObjects[i];
        }
    }
    return NULL;
}

// 0x5095b0
TribeInformationEntry34 *TribeInformationAIModule::findTradePlace(int id)
{
    RGE_Static_Object *trader = m_mainAI->getObject(id);
    if (trader == NULL)
        return NULL;
    TribeInformationEntry34 *best = NULL;
    int bestDistance = 1000;
    short master = 84;
    if (trader->m_master->m_objectClass != 19)
        master = 45;
    int wanted = m_mainAI->m_tacticalAI.getStrategicNumber(259) * m_mainAI->m_tacticalAI.getStrategicNumber(259);
    for (int i = 0; i < m_knownObjectRoom; i++) {
        if (m_knownObjects[i].m_id == -1)
            continue;
        unsigned char owner = (unsigned char)m_knownObjects[i].m_ownerIndex;
        if (owner == m_mainAI->m_worldPlayer->m_index
            || m_mainAI->m_worldPlayer->getRelation(WorldPlayerIndexIncludingGaia(owner)) == 3
            || m_knownObjects[i].m_masterId != master)
            continue;
        RGE_Static_Object *place = m_mainAI->getObject(m_knownObjects[i].m_id);
        if (place == NULL)
            continue;
        RGE_Static_Object *own = m_mainAI->m_worldPlayer->m_objects->findObject(place->m_master->m_id, place->m_x,
                                                                                place->m_y, 1, 2, trader);
        if (own == NULL)
            continue;
        RGE_Master_Action_Object *traderMaster = static_cast<RGE_Master_Action_Object *>(trader->m_master);
        if (0.1f > own->getTravelCost(place->m_x, place->m_y, traderMaster->m_workRate, traderMaster->m_speed))
            continue;
        TribeInformationEntry34 *entry = &m_knownObjects[i];
        int dy = entry->m_tile.y - (int)trader->m_y;
        int dx = entry->m_tile.x - (int)trader->m_x;
        int distance = dx * dx + dy * dy;
        if (best == NULL || abs(distance - wanted) < abs(bestDistance - wanted)) {
            best = entry;
            bestDistance = distance;
        }
    }
    return best;
}

// 0x5097e0
// 0.969: the calls, their arguments, the random draw, the tests and the
// stores are the executable's in order; the zones' dock counts are filled
// byte by byte through a pointer taken first (the executable's rep stosd; a
// memset call scored 0.897); what is left is the scheduling of the first
// loads, layout only.
ConstructionItem *TribeInformationAIModule::findDockPlace(BuildItem *item, float x, float y)
{
    int largestZone = -1;
    WorldPlayer *player = m_mainAI->m_worldPlayer;
    float nearestScore = -1.0f;
    RGE_Visible_Map *seen = m_mainAI->m_player2->m_visibleMap;
    unsigned char zoneDocks[256];
    unsigned char *fill = zoneDocks;
    for (int i = 0; i < 256; i++)
        fill[i] = 0xff;
    int nearestX = -1;
    int nearestY = -1;
    float bestScore = FLT_MAX;
    int bestX = -1;
    int bestY = -1;
    RGE_Zone_Map *zoneMap = m_mainAI->m_player2->m_world->m_map->m_mapZones->getZoneMap(
        player->m_world->m_terrainRestrictions[player->m_masterObjects[17]->m_terrainRestriction], false, NULL);
    int slack = debug_rand(__FILE__, 3343) % 50;
    for (int i = 1; i < seen->m_width - 2; i++) {
        for (int j = 1; j < seen->m_height - 2; j++) {
            if (seen->get_visible(i, j) == 0 || i <= 0 || j <= 0 || i >= seen->m_width - 1
                || j >= seen->m_height - 1)
                continue;
            Terrain *terrain = getTerrainAt(i, j);
            if (!terrain->isWaterShallow() && !terrain->isWalkableShallows())
                continue;
            unsigned char zone = (unsigned char)zoneMap->getZone(i, j);
            int zoneSize = zoneMap->getTileCount(zone);
            if (zoneSize < m_mainAI->m_tacticalAI.getStrategicNumber(112) || isNextToBeach(i, j) == 0
                || m_mainAI->m_constructionAI.findItemInList2((float)i + 0.5f, (float)j + 0.5f) != NULL)
                continue;
            unsigned char docks = zoneDocks[zone];
            float score = ((float)j - y) * ((float)j - y) + ((float)i - x) * ((float)i - x);
            if (docks == 0xff) {
                docks = (unsigned char)countDocksInZone(zone, zoneMap);
                zoneDocks[zone] = docks;
            }
            if (docks != 0)
                score = (float)(docks * 1000) + score;
            if (zoneSize > largestZone && docks == 0)
                largestZone = zoneSize;
            int dockDistance = getNearestDockDistance(i, j);
            if (dockDistance != -1)
                score += (float)(100000 / dockDistance);
            if (zoneSize == largestZone && score < bestScore) {
                bestX = i;
                bestY = j;
                bestScore = score;
            }
            if (nearestX == -1 || score < (float)slack + nearestScore) {
                nearestX = i;
                nearestY = j;
                nearestScore = score;
            }
        }
    }
    if (bestX == -1) {
        bestX = nearestX;
        bestY = nearestY;
    }
    if (bestX != -1)
        return new ConstructionItem((float)bestX + 0.5f, (float)bestY + 0.5f, 0.0f, item->getWidth(),
                                    item->getHeight(), item->getUnk0x64(), item->getTypeId(), item->getName());
    return NULL;
}

// 0x509ca0
int TribeInformationAIModule::placementKind(int type)
{
    switch (type) {
    case 584:
        return 1;
    case 68:
        return 2;
    case 79:
    case 234:
    case 235:
    case 236:
        return 3;
    case 72:
    case 117:
    case 155:
        return 4;
    case 276:
        return 6;
    case 45:
        return 7;
    case 50:
    case 1187:
        return 8;
    case 109:
        return 9;
    case 70:
        return 10;
    case 562:
        return 11;
    case 598:
        return 12;
    }
    return 5;
}

// 0x509e60
void TribeInformationAIModule::countSightings(int player, unsigned int since)
{
    for (int i = 0; i < 0x4e8; i++)
        m_typeCounts[i] = 0;
    for (int i = 0; i < 24; i++)
        m_knownCounts[i] = 0;
    for (int i = 0; i < m_knownObjectRoom; i++) {
        TribeInformationEntry34 *entry = &m_knownObjects[i];
        if (entry->m_id == -1 || (unsigned char)entry->m_ownerIndex == player)
            continue;
        if (since != 0xffffffff && (unsigned int)entry->m_seenTime < since)
            continue;
        countSighting(entry->m_id);
    }
}

// 0x509f00
void TribeInformationAIModule::findResourcesNearTown()
{
    RGE_Static_Object *townCentre = m_mainAI->findObject(-1, 109, -1, -1, -1, -1, -1, -1, -1, -1);
    if (m_bushNearTown == 0) {
        for (int i = 0; i < m_resourceCounts[0]; i++) {
            if (m_resources[0][i].m_isGone == 1 || m_resources[0][i].m_skipTurns != 0)
                continue;
            RGE_Static_Object *object = g_baseGame->world->getObject(m_resources[0][i].m_id);
            if (object == NULL || object->m_master->m_objectClass != 7)
                continue;
            if (townCentre != NULL
                && !(object->distance_to(townCentre) < (float)m_mainAI->m_tacticalAI.getStrategicNumber(87)))
                continue;
            m_bushNearTown = 1;
            break;
        }
    }
    if (m_stoneNearTown == 0) {
        for (int i = 0; i < m_resourceCounts[2]; i++) {
            if (m_resources[2][i].m_isGone == 1 || m_resources[2][i].m_skipTurns != 0)
                continue;
            RGE_Static_Object *object = g_baseGame->world->getObject(m_resources[2][i].m_id);
            if (object == NULL)
                continue;
            if (townCentre != NULL
                && !(object->distance_to(townCentre) < (float)m_mainAI->m_tacticalAI.getStrategicNumber(86)))
                continue;
            m_stoneNearTown = 1;
            break;
        }
    }
    if (m_goldNearTown == 0) {
        for (int i = 0; i < m_resourceCounts[3]; i++) {
            if (m_resources[3][i].m_isGone == 1 || m_resources[3][i].m_skipTurns != 0)
                continue;
            RGE_Static_Object *object = g_baseGame->world->getObject(m_resources[3][i].m_id);
            if (object == NULL)
                continue;
            if (townCentre != NULL
                && !(object->distance_to(townCentre) < (float)m_mainAI->m_tacticalAI.getStrategicNumber(86)))
                continue;
            m_goldNearTown = 1;
            break;
        }
    }
}

// 0x50a110
TribeInformationEntry34 *TribeInformationAIModule::findRelic(int id)
{
    RGE_Static_Object *monk = m_mainAI->m_worldPlayer->m_world->getObject(id);
    if (monk == NULL)
        return NULL;
    int bestScore = -1;
    RGE_Visible_Map *visible = m_mainAI->m_worldPlayer->m_visibleMap;
    TribeInformationEntry34 *best = NULL;
    for (int i = 0; i < m_knownObjectRoom; i++) {
        if (m_knownObjects[i].m_masterClass != 42)
            continue;
        RGE_Static_Object *relic = m_mainAI->getObject(m_knownObjects[i].m_id);
        if (relic == NULL || relic->m_state > 2)
            continue;
        int x = (int)relic->m_x;
        int y = (int)relic->m_y;
        if (visible->get_visible(x, y) == 0 || relic->m_carrier != NULL)
            continue;
        m_knownObjects[i].m_tile.x = (int)relic->m_x;
        m_knownObjects[i].m_tile.y = (int)relic->m_y;
        m_knownObjects[i].m_tile.z = (int)relic->m_z;
        int enemies = countNear((unsigned int)-1, x, y, 5);
        int score = (int)monk->distance_to(relic) * (enemies + 1);
        if (best != NULL && score >= bestScore)
            continue;
        if ((char)monk->getOwnZone() == (char)monk->getZone((int)relic->m_x, (int)relic->m_y)
            && !m_mainAI->m_tacticalAI.isRelicTargeted(relic->m_id)) {
            best = &m_knownObjects[i];
            bestScore = score;
        }
    }
    return best;
}

// 0x50a2c0
// up-remaining-boar-amount: the food left in the nearest boar (the
// nearest food of kind 2) once it is dead (its state 3 or more), when the
// nearest of the player's objects of the group 4 (in the state 2) has it
// for its target (slot 55); -1 otherwise.
int TribeInformationAIModule::getRemainingBoarAmount()
{
    RGE_Static_Object *boar = m_mainAI->getObject(getNearestFoodId(2));
    if (boar != NULL && boar->m_state >= 3) {
        RGE_Static_Object *hunter = m_mainAI->m_player2->m_objects->findByGroup(4, boar->m_x, boar->m_y, 1, 2, NULL);
        if (hunter != NULL && hunter->getActionTarget() == boar)
            return (int)boar->m_heldAmount;
    }
    return -1;
}

// 0x50a340
void TribeInformationAIModule::updateBuildingPlace(int master, int x, int y, char state)
{
    for (int i = 0; i < m_buildingPlaceRoom; i++) {
        if (m_buildingPlaces[i].m_type == master && m_buildingPlaces[i].m_x == x && m_buildingPlaces[i].m_y == y) {
            if (state != 3) {
                m_buildingPlaces[i].m_state = state;
                return;
            }
            m_buildingPlaces[i].m_type = -1;
            m_buildingPlaces[i].m_x = 0;
            m_buildingPlaces[i].m_y = 0;
            m_buildingPlaces[i].m_state = 3;
            return;
        }
    }
}

// 0x50a3f0
void TribeInformationAIModule::removeObject(int id)
{
    m_playerBuildings.removeValue(id);
    m_playerObjects.removeValue(id);
    RGE_Static_Object *object = m_mainAI->getObject(id);
    if (object != NULL) {
        TribeInformationEntry34 *entry = findEntry(id);
        if (entry != NULL)
            entry->m_ownerIndex = (char)object->m_owner->m_index;
        updateNearestFor(object->m_master->m_id);
        m_objectCounts[object->m_master->m_id]--;
        if (isBuilding(object) == 1)
            m_playerBuildingCount--;
    }
}

// 0x50a480
int TribeInformationAIModule::farResourceKind()
{
    if (m_nearestResourceDistances[3] != -1 && m_nearestResourceDistances[3] > m_mainAI->m_tacticalAI.getStrategicNumber(166))
        return 3;
    if (m_nearestResourceDistances[2] != -1 && m_nearestResourceDistances[2] > m_mainAI->m_tacticalAI.getStrategicNumber(165))
        return 2;
    return -1;
}

// 0x50a4f0
// 0.874 with three of the 13 (the first two and the one before the walls); the other ten drop it: the marker checks written RESULT_CHECK_ELSE (the success
// in the `if`, the failure in the `else`) put the failure out of line at the end,
// where the later failures cross-jump into it, as the executable has it
// (ehstates.py: our extra state pair after the first marker; elsegreedy.py).
// slotmap.py's 52 `split` slots here are the packing of Result temporaries.
// The save (called by the main decision AI's; not a slot): a marker,
// +0x108, the random number, the goals; the two tributes' tables
// interleaved (+0x910 and +0x990 by player and resource); a marker, the
// tracked types (each kind's count and types); the map's size, +0xa18 and
// the length of the table at +0xa20; a marker, that table's entries field
// by field; a marker, the table at +0x20bc (its length, 16 bytes an entry);
// a marker, the two walls (their numbers, +0xc left out, and their lines);
// a marker, the table at +0x2120 (its length, 40 bytes an entry), the six
// lists at +0xa24 to +0xa60, +0xab0 and +0xa9c (each its count and
// values); a marker, the object counts; a marker, +0x20a4, the influence
// map, the walls' places (+0x20a8, +0x20b0), +0x2124, the text at +0x2128
// (its length, its characters), the four entries at +0x2228 (0xc0 bytes);
// the room of a resource list that is not there set to 0 (a quirk kept: it
// changes the AI's state); a marker, the lists' room and lengths, every
// place of room of the four resource lists field by field; a marker, 64
// zero bytes, +0x2320, +0x2340, the forest tiles, the texts at +0x2494 and
// +0x249d (9 bytes each), +0x24a8 to +0x24b8; a marker, the count of
// sightings, the number of type counts (157, by SWrite), the type counts
// (0x13a0 bytes), +0x3860, +0x3880, +0x38a0 (32 bytes each), the times of
// the last fog check and food search; a marker, the attacks' ring (its
// count, then each one's +0x0, +0x4 (12 bytes), +0x10, +0x14, +0x28, +0x18
// and its place); a marker. 0.867 with each resource's
// fields written as m_resources[kind][i].field instead of through a pointer
// local. Understood (two
// of its loops written as `while` loops, the lever of RGE_Action_List::save): the writes, their
// sizes and order, and the stores to +0x2310 match the executable's; the
// gap is where the compiler expands a result's destruction or calls it
// out of line (0x42bab0), the merged failure paths and the frame's slots,
// and the success's constructor (0x4327c0), which the executable calls
// and this build inlines (the inlining budget). The 64 zero bytes are
// sixteen stores this compiler merges into SSE stores as the executable
// has them (`= {0}` and `= {}` make a memset call). The
// counts nearly match (the executable calls the destructor 101
// times to this build's 102, the copy 28 to 27); the +0xa38 loop's while
// form keeps ManagedArray::operator[] out of line there, where the
// executable expands it at all six lists. As a for loop it expands, but the
// budget then expands two more destructors (99 calls): 0.864, not kept. A
// second `Result("", 0)` in the file leaves the success expanded here.
// First divergence: block placement. The markers' checks
// (writeMarker, its result always at -0xa0) put the failure out of line in
// the executable, the later ones cross-jumping into the first one's tail
// (the shared_ptr's release, its copy spilled to one slot, -0x1d0, in every
// one); this build spills that copy to -0x1d8 in the first and -0x1d0 in
// the others, so the tails differ, are not merged and stay inline. A spill
// slot choice: no source form tried. Then (2) the expand/call choices above.
Result TribeInformationAIModule::save(Stream *stream)
{
    RESULT_CHECK_ELSE(writeMarker(stream, "AiMarker2", DAT_00aad348));
    RESULT_CHECK(stream->Write(&m_doctrine, 4));
    RESULT_CHECK(stream->Write(&m_randomNumber, 4));
    for (int i = 0; i < 0x200; i++)
        RESULT_CHECK(stream->Write(&m_goals[i], 4));
    for (int player = 0; player < 8; player++) {
        for (int resource = 0; resource < 4; resource++) {
            RESULT_CHECK(stream->Write(&m_tributeReceived[player][resource], 4));
            RESULT_CHECK(stream->Write(&m_tributeMemory[player][resource], 4));
        }
    }
    RESULT_CHECK_ELSE(writeMarker(stream, "AiMarker1", DAT_00aad344));
    for (int kind = 0; kind < 4; kind++) {
        int value = m_trackedTypeCounts[kind];
        RESULT_CHECK(stream->Write(&value, 4));
        for (int i = 0; i < m_trackedTypeCounts[kind]; i++) {
            value = m_trackedTypes[kind][i];
            RESULT_CHECK(stream->Write(&value, 4));
        }
    }
    RESULT_CHECK(stream->Write(&m_mapWidth, 4));
    RESULT_CHECK(stream->Write(&m_mapHeight, 4));
    RESULT_CHECK(stream->Write(&unk_0xa18, 4));
    RESULT_CHECK(stream->Write(&m_knownObjectRoom, 4));
    RESULT_CHECK(writeMarker(stream, "AiMarker1", DAT_00aad344));
    int i = 0;
    while (i < m_knownObjectRoom) {
        TribeInformationEntry34 *entry = &m_knownObjects[i];
        RESULT_CHECK(stream->Write(&entry->m_id, 4));
        RESULT_CHECK(stream->Write(&entry->m_masterId, 2));
        RESULT_CHECK(stream->Write(&entry->m_masterClass, 2));
        RESULT_CHECK(stream->Write(&entry->m_tile.x, 4));
        RESULT_CHECK(stream->Write(&entry->m_tile.y, 4));
        RESULT_CHECK(stream->Write(&entry->m_tile.z, 4));
        RESULT_CHECK(stream->Write(&entry->m_ownerIndex, 1));
        RESULT_CHECK(stream->Write(&entry->m_hitPoints, 2));
        RESULT_CHECK(stream->Write(&entry->unk_0x18, 4));
        RESULT_CHECK(stream->Write(&entry->unk_0x1c, 1));
        RESULT_CHECK(stream->Write(&entry->m_attack, 4));
        RESULT_CHECK(stream->Write(&entry->m_reloadTime, 4));
        RESULT_CHECK(stream->Write(&entry->m_maxRange, 4));
        RESULT_CHECK(stream->Write(&entry->m_seenTime, 4));
        RESULT_CHECK(stream->Write(&entry->m_isCarrying, 4));
        i++;
    }
    RESULT_CHECK(writeMarker(stream, "AiMarker1", DAT_00aad344));
    RESULT_CHECK(stream->Write(&m_buildingPlaceRoom, 4));
    for (int i = 0; i < m_buildingPlaceRoom; i++)
        RESULT_CHECK(stream->Write(&m_buildingPlaces[i], 0x10));
    RESULT_CHECK(writeMarker(stream, "AiMarker1", DAT_00aad344));
    for (int i = 0; i < 2; i++) {
        TribeInformationWall *wall = &m_walls[i];
        RESULT_CHECK(stream->Write(&wall->m_placementEnabled, 4));
        RESULT_CHECK(stream->Write(&wall->m_count, 4));
        RESULT_CHECK(stream->Write(&wall->m_gateCount, 4));
        RESULT_CHECK(stream->Write(&wall->m_percentDone, 4));
        RESULT_CHECK(stream->Write(&wall->m_totalLength, 4));
        RESULT_CHECK(stream->Write(&wall->m_remainingLength, 4));
        RESULT_CHECK(stream->Write(&wall->m_buildableLength, 4));
        RESULT_CHECK(stream->Write(&wall->m_nextLineIndex, 4));
        RESULT_CHECK(stream->Write(&wall->unk_0x24, 4));
        if (wall->m_count != 0)
            RESULT_CHECK(stream->Write(wall->m_lines, wall->m_count * sizeof(TribeInformationWallLine)));
    }
    RESULT_CHECK(writeMarker(stream, "AiMarker1", DAT_00aad344));
    RESULT_CHECK(stream->Write(&m_threatRoom, 4));
    for (int i = 0; i < m_threatRoom; i++)
        RESULT_CHECK(stream->Write(&m_threats[i], sizeof(TribeInformationEntry28)));
    int value;
    value = m_seenObjects.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < m_seenObjects.m_count; i++) {
        value = m_seenObjects[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    value = m_seenUnits.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    {
        int i = 0;
        while (i < m_seenUnits.m_count) {
            value = m_seenUnits[i];
            RESULT_CHECK(stream->Write(&value, 4));
            i++;
        }
    }
    value = m_seenArtifacts.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < m_seenArtifacts.m_count; i++) {
        value = m_seenArtifacts[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    value = m_objectsToDefend.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < m_objectsToDefend.m_count; i++) {
        value = m_objectsToDefend[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    value = m_playerBuildings.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < m_playerBuildings.m_count; i++) {
        value = m_playerBuildings[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    value = m_playerObjects.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < m_playerObjects.m_count; i++) {
        value = m_playerObjects[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    RESULT_CHECK(writeMarker(stream, "AiMarker1", DAT_00aad344));
    for (int i = 0; i < 0x578; i++)
        RESULT_CHECK(stream->Write(&m_objectCounts[i], 4));
    RESULT_CHECK(writeMarker(stream, "AiMarker1", DAT_00aad344));
    RESULT_CHECK(stream->Write(&m_playerBuildingCount, 4));
    RESULT_CHECK(m_explorationMap.save(stream));
    RESULT_CHECK(stream->Write(&m_lastWallPlaces[0], 8));
    RESULT_CHECK(stream->Write(&m_lastWallPlaces[2], 8));
    RESULT_CHECK(stream->Write(&m_learningEnabled, 4));
    value = strlen(m_learnFile);
    RESULT_CHECK(stream->Write(&value, 4));
    RESULT_CHECK(stream->Write(m_learnFile, strlen(m_learnFile)));
    RESULT_CHECK(stream->Write(m_regionCounts, sizeof(m_regionCounts)));
    for (int kind = 0; kind < 4; kind++) {
        if (m_resourceRooms[kind] != 0 && m_resources[kind] == NULL)
            m_resourceRooms[kind] = 0;
    }
    RESULT_CHECK(writeMarker(stream, "AiMarker1", DAT_00aad344));
    RESULT_CHECK(stream->Write(m_resourceRooms, sizeof(m_resourceRooms)));
    RESULT_CHECK(stream->Write(m_resourceCounts, sizeof(m_resourceCounts)));
    for (int kind = 0; kind < 4; kind++) {
        for (int i = 0; i < m_resourceRooms[kind]; i++) {
            RESULT_CHECK(stream->Write(&m_resources[kind][i].m_id, 4));
            RESULT_CHECK(stream->Write(&m_resources[kind][i].m_x, 4));
            RESULT_CHECK(stream->Write(&m_resources[kind][i].m_y, 4));
            RESULT_CHECK(stream->Write(&m_resources[kind][i].m_timesChosen, 1));
            RESULT_CHECK(stream->Write(&m_resources[kind][i].m_doubledDistance, 4));
            RESULT_CHECK(stream->Write(&m_resources[kind][i].m_skipTurns, 1));
            RESULT_CHECK(stream->Write(&m_resources[kind][i].m_isGone, 1));
            RESULT_CHECK(stream->Write(&m_resources[kind][i].m_distance, 1));
            RESULT_CHECK(stream->Write(&m_resources[kind][i].m_kind, 1));
            RESULT_CHECK(stream->Write(&m_resources[kind][i].m_dropSiteId, 4));
            RESULT_CHECK(stream->Write(&m_resources[kind][i].m_avoidTime, 4));
        }
    }
    RESULT_CHECK(writeMarker(stream, "AiMarker1", DAT_00aad344));
    int unused[16];
    unused[0] = 0; unused[1] = 0; unused[2] = 0; unused[3] = 0;
    unused[4] = 0; unused[5] = 0; unused[6] = 0; unused[7] = 0;
    unused[8] = 0; unused[9] = 0; unused[10] = 0; unused[11] = 0;
    unused[12] = 0; unused[13] = 0; unused[14] = 0; unused[15] = 0;
    RESULT_CHECK(stream->Write(unused, sizeof(unused)));
    RESULT_CHECK(stream->Write(m_nearestResourceDistances, sizeof(m_nearestResourceDistances)));
    RESULT_CHECK(stream->Write(m_nearestResourceIds, sizeof(m_nearestResourceIds)));
    RESULT_CHECK(stream->Write(&m_forestTiles, 4));
    RESULT_CHECK(stream->Write(m_monkTargetPlayers, 9));
    RESULT_CHECK(stream->Write(m_wonderTargetPlayers, 9));
    RESULT_CHECK(stream->Write(&m_noForageNear, 4));
    RESULT_CHECK(stream->Write(&m_bushNearTown, 4));
    RESULT_CHECK(stream->Write(&m_goldNearTown, 4));
    RESULT_CHECK(stream->Write(&m_stoneNearTown, 4));
    RESULT_CHECK(stream->Write(&m_forestSeen, 4));
    RESULT_CHECK(writeMarker(stream, "AiMarker1", DAT_00aad344));
    RESULT_CHECK(stream->Write(&m_lastSightingsCount, 4));
    int typeCount = 0x9d;
    RESULT_CHECK(SWrite("", 0, "UnitNumIdx", stream, &typeCount));
    RESULT_CHECK(stream->Write(m_typeCounts, sizeof(m_typeCounts)));
    RESULT_CHECK(stream->Write(&m_knownCounts[0], 0x20));
    RESULT_CHECK(stream->Write(&m_knownCounts[8], 0x20));
    RESULT_CHECK(stream->Write(&m_knownCounts[16], 0x20));
    RESULT_CHECK(stream->Write(&m_lastFogCheck, 4));
    RESULT_CHECK(stream->Write(&m_lastFoodSearch, 4));
    RESULT_CHECK_ELSE(writeMarker(stream, "AiMarker1", DAT_00aad344));
    int attacks = 0;
    for (TribeInformationEntry2c *attack = m_firstAttack; attack != &m_attacks;
         attack = ((TribeInformationAttack *)attack)->m_next)
        attacks++;
    RESULT_CHECK(stream->Write(&attacks, 4));
    for (TribeInformationEntry2c *attack = m_firstAttack; attack != &m_attacks;
         attack = ((TribeInformationAttack *)attack)->m_next) {
        RESULT_CHECK(stream->Write(&attack->m_id, 4));
        RESULT_CHECK(stream->Write(&attack->m_x, 0xc));
        RESULT_CHECK(stream->Write(&attack->m_attackerId, 4));
        RESULT_CHECK(stream->Write(&attack->m_attackerPlayer, 4));
        RESULT_CHECK(stream->Write(&attack->m_time, 4));
        RESULT_CHECK(stream->Write(&attack->m_attackerRange, 4));
        RESULT_CHECK(stream->Write(&attack->m_attackerX, 0xc));
    }
    RESULT_CHECK(writeMarker(stream, "AiMarker3", DAT_00aad34c));
    return Result("", 0);
}

// 0x50dcb0
void TribeInformationAIModule::setGoal(int index, int value)
{
    if ((unsigned int)index <= 0x1ff)
        m_goals[index] = value;
}

// 0x50dcd0
void TribeInformationAIModule::setMainAI(TribeMainDecisionAIModule *mainAI)
{
    m_mainAI = mainAI;
}

// 0x50dce0
void TribeInformationAIModule::setMonkTargetPlayer(unsigned int player, char value)
{
    if (player <= 8)
        m_monkTargetPlayers[player] = value;
}

// 0x50dd00
int TribeInformationAIModule::skipResource(int resource, int id, int turns)
{
    for (int i = 0; i < m_resourceCounts[resource]; i++) {
        if (m_resources[resource][i].m_id == id) {
            m_resources[resource][i].m_skipTurns = (char)turns;
            return 1;
        }
    }
    return 0;
}

// 0x50dd50
void TribeInformationAIModule::setLearningEnabled(int value)
{
    m_learningEnabled = value;
}

// 0x50dd60
void TribeInformationAIModule::tileExplored(int x, int y)
{
    if (x >= 0 && y >= 0 && x < m_mapWidth && y < m_mapHeight)
        m_explorationMap.setValue(x, y, 0);
}

// 0x50dda0
void TribeInformationAIModule::setWonderTargetPlayer(unsigned int player, char value)
{
    if (player <= 8)
        m_wonderTargetPlayers[player] = value;
}

// 0x50ddc0
int TribeInformationAIModule::makeAttackMap(unsigned int player, int x, int y)
{
    g_attackMap.fill(0);
    g_attackMap.setOrigin(x, y);
    for (int i = 0; i < m_threatRoom; i++) {
        if (m_threats[i].m_attackedPlayer == player
            && m_threats[i].m_attackingPlayer == (unsigned int)m_mainAI->m_worldPlayer->m_index)
            g_attackMap.raiseArea(m_threats[i].m_left, m_threats[i].m_top, m_threats[i].m_right,
                                  m_threats[i].m_bottom, 1);
    }
    return g_attackMap.maxValue();
}

// 0x50de60
// Cmpscan's one hit (the shared cap after the divisions:
// minss here, `comiss sight, 6; ja` there) checked against the raw
// instructions at 0x50ef36: both give 6 for a NaN sight (the executable
// keeps the sight only when 6 > it; minss returns its second operand, the
// 6, on a NaN), so no behaviour difference; form only.
// 0.914: the calls with their arguments, the tests
// and the stores are the executable's in order. The caps of a line of sight
// at 6 are std::min (the executable compares and branches; an `if` made a
// minss), the shared one after the divisions a test of its own; what is
// left is the values the compiler keeps in registers and the frame.
// The five caps take 6 first, (std::min)(6.0f, sight), so a
// sight that is not a number becomes 6 as the executable's `comiss sight,
// 6; ja` keeps the sight only when it is below 6 (behaviour; the other
// order kept the NaN).
// Causes of the gap, in order: (1) the resource's entry indexed
// at each use, as the executable does (a pointer taken first: 0.913),
// kept; (2) the object's y kept in a frame slot across clampToMap here,
// reloaded after the call there (the object itself spilled to a dead
// parameter's home): register allocation; (3) the farm level's test made a
// sete/inc here where the executable branches and keeps the level as a
// byte; (4) the class switch's cases laid out in another order (block
// placement). (2) to (4) not tried further.
// TODO(decomp): the resources' rectangles take the master's y radius for
// both sides but the left; the type and the centre are not read.
int TribeInformationAIModule::makePlacementMap(int kind, int type, TribeInformationPoint *centre,
                                               TribeInformationPoint *from, TribeInformationPoint *to, int mode,
                                               unsigned int start, unsigned int allowance,
                                               TribePlacementMapState *state)
{
    int mapWidth = m_mapWidth;
    int mapHeight = m_mapHeight;
    if (state->m_stage == 0) {
        // Every tile of a base value, lowered near the map's edges.
        unsigned char base;
        if (kind == 3 || kind == 12)
            base = 100;
        else
            base = 60;
        g_placementMap.fill(base);
        g_placementMap.setCeiling(0xff);
        if (kind == 3 || kind == 12 || kind == 4 || kind == 0) {
            int lastX = mapWidth - 5;
            int lastY = mapHeight - 5;
            for (int x = 0; x < mapWidth; x++) {
                for (int y = 0; y < mapHeight; y++) {
                    if (x < 5 || x > lastX || y < 5 || y > lastY)
                        g_placementMap.lowerValue(x, y, 60);
                }
            }
        }
        state->m_stage = 1;
        state->m_index = -1;
        if (m_mainAI->m_worldPlayer->m_world->getTime() - start >= allowance)
            return 0;
    }

    if (state->m_stage == 1) {
        // The resources: each one's tile 255, the tiles around raised or
        // lowered by the kind of building and the resource's class.
        if (state->m_index == -1) {
            state->m_farKind = kind == 1 ? farResourceKind() : -1;
            state->m_index = 0;
            state->m_item = 0;
        }
        for (; state->m_index < 4; state->m_item = 0, state->m_index++) {
            if (state->m_index == 1 && kind != 2 && kind != 1 && kind != 11 && kind != 9)
                continue;
            for (; state->m_item < m_resourceCounts[state->m_index]; state->m_item++) {
                if (m_resources[state->m_index][state->m_item].m_isGone == 1)
                    continue;
                RGE_Static_Object *object = m_mainAI->getObject(m_resources[state->m_index][state->m_item].m_id);
                if (object == NULL)
                    continue;
                RGE_Master_Static_Object *master = object->m_master;
                TribeInformationPoint near1;
                near1.x = (int)(object->m_x - master->m_radiusX - 0.5f);
                near1.y = (int)(object->m_y - master->m_radiusY - 0.5f);
                clampToMap(&near1);
                TribeInformationPoint near2;
                near2.x = (int)(object->m_x + master->m_radiusY + 0.5f);
                near2.y = (int)(object->m_y + master->m_radiusY + 0.5f);
                clampToMap(&near2);
                TribeInformationPoint at;
                at.x = (int)object->m_x;
                at.y = (int)object->m_y;
                clampToMap(&at);
                g_placementMap.setValue(at.x, at.y, 0xff);
                if (kind == 1) {
                    short objectClass = object->m_master->m_objectClass;
                    switch (objectClass) {
                    case 7:
                        near1.x -= 5;
                        near1.y -= 5;
                        clampToMap(&near1);
                        near2.x += 5;
                        near2.y += 5;
                        clampToMap(&near2);
                        g_placementMap.lowerArea(near1.x, near1.y, near2.x, near2.y, 0x80);
                        break;
                    case 8:
                    case 32: {
                        unsigned char level = 1;
                        if (state->m_farKind == 3) {
                            if (objectClass == 32)
                                level = 2;
                        } else if (state->m_farKind == 2 && objectClass == 8) {
                            level = 2;
                        }
                        near1.x--;
                        near1.y--;
                        clampToMap(&near1);
                        near2.x++;
                        near2.y++;
                        clampToMap(&near2);
                        g_placementMap.raiseArea(near1.x, near1.y, near2.x, near2.y, level << 3);
                        near1.x -= 3;
                        near1.y -= 3;
                        clampToMap(&near1);
                        near2.x += 3;
                        near2.y += 3;
                        clampToMap(&near2);
                        g_placementMap.raiseArea(near1.x, near1.y, near2.x, near2.y, level << 2);
                        near1.x -= 5;
                        near1.y -= 5;
                        clampToMap(&near1);
                        near2.x += 5;
                        near2.y += 5;
                        clampToMap(&near2);
                        g_placementMap.raiseArea(near1.x, near1.y, near2.x, near2.y, level * 2);
                        break;
                    }
                    case 15:
                        near1.x--;
                        near1.y--;
                        clampToMap(&near1);
                        near2.x++;
                        near2.y++;
                        clampToMap(&near2);
                        g_placementMap.lowerArea(near1.x, near1.y, near2.x, near2.y, 0x80);
                        break;
                    }
                } else if (kind == 2) {
                    int number = m_mainAI->getStrategicNumber(253);
                    switch (object->m_master->m_objectClass) {
                    case 7:
                        if (number == 0 || number == -1) {
                            near1.x--;
                            near1.y--;
                            clampToMap(&near1);
                            near2.x++;
                            near2.y++;
                            clampToMap(&near2);
                            g_placementMap.raiseArea(near1.x, near1.y, near2.x, near2.y, 15);
                            near1.x -= 2;
                            near1.y -= 2;
                            clampToMap(&near1);
                            near2.x += 2;
                            near2.y += 2;
                            clampToMap(&near2);
                            g_placementMap.raiseArea(near1.x, near1.y, near2.x, near2.y, 15);
                        } else {
                            near1.x -= 3;
                            near1.y -= 3;
                            clampToMap(&near1);
                            near2.x += 3;
                            near2.y += 3;
                            clampToMap(&near2);
                            g_placementMap.raiseArea(near1.x, near1.y, near2.x, near2.y, 5);
                        }
                        break;
                    case 8:
                    case 32:
                        near1.x -= 3;
                        near1.y -= 3;
                        clampToMap(&near1);
                        near2.x += 3;
                        near2.y += 3;
                        clampToMap(&near2);
                        g_placementMap.lowerArea(near1.x, near1.y, near2.x, near2.y, 0x80);
                        break;
                    case 9:
                    case 10:
                        if (aiFinishedObjectCount(m_mainAI->m_worldPlayer, 68) > 0) {
                            near1.x -= 5;
                            near1.y -= 5;
                            clampToMap(&near1);
                            near2.x += 5;
                            near2.y += 5;
                            clampToMap(&near2);
                            g_placementMap.raiseArea(near1.x, near1.y, near2.x, near2.y, 5);
                        }
                        if (number == 1) {
                            near1.x -= 5;
                            near1.y -= 5;
                            clampToMap(&near1);
                            near2.x += 5;
                            near2.y += 5;
                            clampToMap(&near2);
                            g_placementMap.raiseArea(near1.x, near1.y, near2.x, near2.y, 30);
                        }
                        break;
                    case 15:
                        near1.x--;
                        near1.y--;
                        clampToMap(&near1);
                        near2.x++;
                        near2.y++;
                        clampToMap(&near2);
                        g_placementMap.lowerArea(near1.x, near1.y, near2.x, near2.y, 5);
                        break;
                    case 33:
                        if (object->m_master->m_id != 126 && object->m_master->m_id != 89) {
                            near1.x -= 3;
                            near1.y -= 3;
                            clampToMap(&near1);
                            near2.x += 3;
                            near2.y += 3;
                            clampToMap(&near2);
                            g_placementMap.raiseArea(near1.x, near1.y, near2.x, near2.y, number == 2 ? 30 : 5);
                        }
                        break;
                    }
                } else {
                    short objectClass = object->m_master->m_objectClass;
                    if (kind == 11) {
                        switch (objectClass) {
                        case 7:
                            near1.x -= 5;
                            near1.y -= 5;
                            clampToMap(&near1);
                            near2.x += 5;
                            near2.y += 5;
                            clampToMap(&near2);
                            g_placementMap.lowerArea(near1.x, near1.y, near2.x, near2.y, 0x80);
                            break;
                        case 8:
                        case 32:
                            near1.x -= 3;
                            near1.y -= 3;
                            clampToMap(&near1);
                            near2.x += 3;
                            near2.y += 3;
                            clampToMap(&near2);
                            g_placementMap.lowerArea(near1.x, near1.y, near2.x, near2.y, 0x80);
                            break;
                        case 15:
                            near1.x--;
                            near1.y--;
                            clampToMap(&near1);
                            near2.x++;
                            near2.y++;
                            clampToMap(&near2);
                            g_placementMap.raiseArea(near1.x, near1.y, near2.x, near2.y, 12);
                            near1.x -= 3;
                            near1.y -= 3;
                            clampToMap(&near1);
                            near2.x += 3;
                            near2.y += 3;
                            clampToMap(&near2);
                            g_placementMap.raiseArea(near1.x, near1.y, near2.x, near2.y, 4);
                            near1.x -= 5;
                            near1.y -= 5;
                            clampToMap(&near1);
                            near2.x += 5;
                            near2.y += 5;
                            clampToMap(&near2);
                            g_placementMap.raiseArea(near1.x, near1.y, near2.x, near2.y, 1);
                            break;
                        }
                    } else {
                        if (objectClass != 15) {
                            near1.x -= 2;
                            near1.y -= 2;
                            clampToMap(&near1);
                            near2.x += 2;
                            near2.y += 2;
                            clampToMap(&near2);
                        }
                        g_placementMap.lowerArea(near1.x, near1.y, near2.x, near2.y, 5);
                    }
                }
                if (m_mainAI->m_worldPlayer->m_world->getTime() - start >= allowance) {
                    state->m_item++;
                    return 0;
                }
            }
        }
        state->m_stage = 2;
        state->m_index = from->x;
        if (m_mainAI->m_worldPlayer->m_world->getTime() - start >= allowance)
            return 0;
    }

    if (state->m_stage == 2) {
        // The terrain, a column per pass: the tiles in the way 255, the
        // tiles by the water lowered, the elevation added for some kinds;
        // then the places of the walls planned.
        RGE_Map *map = m_mainAI->m_worldPlayer->m_world->m_map;
        while (state->m_index <= to->x) {
            for (int y = from->y; y <= to->y; y++) {
                Terrain *terrain = getTerrainAt(state->m_index, y);
                // In the way: a tile of 0x4001, or of 2 too off the shallows.
                unsigned int blocking = (terrain->isWalkableShallows() == 0) * 2 + 0x4001;
                if ((g_obstructionManager->m_tileFlags[y][state->m_index] & blocking) != 0)
                    g_placementMap.setValue(state->m_index, y, 0xff);
                if (kind != 2 && kind != 3 && kind != 7 && terrain->isWater()) {
                    int x = state->m_index;
                    TribeInformationPoint near1;
                    near1.x = x - 3;
                    near1.y = y - 3;
                    TribeInformationPoint near2;
                    near2.x = x + 3;
                    near2.y = y + 3;
                    clampToMap(&near1);
                    clampToMap(&near2);
                    g_placementMap.setValue(x, y, 0xff);
                    g_placementMap.lowerArea(near1.x, near1.y, near2.x, near2.y, 10);
                }
                if ((kind == 3 && m_mainAI->getStrategicNumber(265) != 1) || kind == 0)
                    g_placementMap.raiseValue(state->m_index, y, map->m_tileRows[y][state->m_index].m_height);
            }
            unsigned int now = m_mainAI->m_worldPlayer->m_world->getTime();
            state->m_index++;
            if (now - start >= allowance)
                return 0;
        }
        for (int i = 0; i < m_threatRoom; i++) {
            if (m_threats[i].unk_0x0 == -1 || m_threats[i].m_attackedPlayer != m_mainAI->m_worldPlayer->m_index)
                continue;
            TribeInformationPoint near1;
            near1.x = m_threats[i].m_left - 4;
            near1.y = m_threats[i].m_top - 4;
            clampToMap(&near1);
            TribeInformationPoint near2;
            near2.x = m_threats[i].m_right + 4;
            near2.y = m_threats[i].m_bottom + 4;
            clampToMap(&near2);
            if (kind == 3 || kind == 4)
                g_placementMap.raiseArea(near1.x, near1.y, near2.x, near2.y, 1);
            else if ((unsigned int)(g_baseGame->world.get()->m_worldTime - m_threats[i].m_time) < 300000)
                g_placementMap.lowerArea(near1.x, near1.y, near2.x, near2.y, 16);
        }
        state->m_stage = 3;
        if (m_mainAI->m_worldPlayer->m_world->getTime() - start >= allowance)
            return 0;
    }

    if (state->m_stage == 3) {
        // The player's own buildings: their tiles 255, the tiles around by
        // the kinds of the two buildings.
        if (kind == 1 || kind == 2 || kind == 11 || kind == 12 || kind == 3 || kind == 4 || kind == 0 || kind == 5
            || kind == 6 || kind == 10 || kind == 8 || kind == 9) {
            for (int i = 0; i < m_playerBuildings.m_count; i++) {
                RGE_Static_Object *building = m_mainAI->getObject(m_playerBuildings[i]);
                if (building == NULL)
                    continue;
                int otherKind = placementKind(building->m_master->m_id);
                TribeInformationPoint first;
                TribeInformationPoint last;
                getObjectArea(building, otherKind, kind, &first, &last);
                if (otherKind == 9 && kind != 8 && kind != 6) {
                    first.x -= 3;
                    first.y -= 3;
                    last.x += 3;
                    last.y += 3;
                }
                clampToMap(&first);
                clampToMap(&last);
                int left = first.x;
                int top = first.y;
                g_placementMap.setArea(left, top, last.x, last.y, 0xff);
                if (kind == 3 || kind == 12 || kind == 0) {
                    float range;
                    if (otherKind == 3)
                        range = building->getMaxRange();
                    else
                        range = building->m_master->m_lineOfSight;
                    if (kind != 3 && kind != 12)
                        range /= 2.0f;
                    if (otherKind == 9)
                        range /= 2.0f;
                    // The executable's sense (comiss 6, range; ja past
                    // the store): a range that is not a number becomes 6.
                    if (otherKind != 3 && kind != 12 && !(range < 6.0f))
                        range = 6.0f;
                    int reach = (int)range;
                    TribeInformationPoint near1;
                    near1.x = left - reach;
                    near1.y = top - reach;
                    clampToMap(&near1);
                    TribeInformationPoint near2;
                    near2.x = last.x + reach;
                    near2.y = last.y + reach;
                    clampToMap(&near2);
                    if (kind == 0) {
                        if (otherKind == 3)
                            g_placementMap.raiseArea(near1.x, near1.y, near2.x, near2.y, 10);
                        else
                            g_placementMap.lowerArea(near1.x, near1.y, near2.x, near2.y, 10);
                    } else if (kind == 3) {
                        if (otherKind == 3) {
                            g_placementMap.lowerArea(near1.x, near1.y, near2.x, near2.y, 10);
                            range *= 0.5f;
                            g_placementMap.lowerArea((int)((float)near1.x + range), (int)((float)near1.y + range),
                                                     (int)((float)near2.x - range), (int)((float)near2.y - range), 10);
                        }
                    } else if (kind == 12) {
                        g_placementMap.lowerArea(near1.x, near1.y, near2.x, near2.y, 20);
                    } else {
                        g_placementMap.lowerArea(near1.x, near1.y, near2.x, near2.y, 10);
                    }
                } else if (kind == 1 || kind == 2 || kind == 11) {
                    float range = (std::min)(6.0f, building->m_master->m_lineOfSight);
                    if (otherKind == 9)
                        range /= 2.0f;
                    else if (otherKind == 1 || otherKind == 2 || otherKind == 11)
                        range = 5.0f;
                    int reach = (int)range;
                    TribeInformationPoint near1;
                    near1.x = left - reach;
                    near1.y = top - reach;
                    clampToMap(&near1);
                    TribeInformationPoint near2;
                    near2.x = last.x + reach;
                    near2.y = last.y + reach;
                    clampToMap(&near2);
                    g_placementMap.lowerArea(near1.x, near1.y, near2.x, near2.y, 10);
                } else if (kind == 9) {
                    float range = (std::min)(6.0f, building->m_master->m_lineOfSight);
                    if (otherKind == 1 || otherKind == 2 || otherKind == 11)
                        range = 5.0f;
                    int reach = (int)range;
                    TribeInformationPoint near1;
                    near1.x = left - reach;
                    near1.y = top - reach;
                    clampToMap(&near1);
                    TribeInformationPoint near2;
                    near2.x = last.x + reach;
                    near2.y = last.y + reach;
                    clampToMap(&near2);
                    g_placementMap.lowerArea(near1.x, near1.y, near2.x, near2.y, 10);
                } else if (kind == 5) {
                    float range = (std::min)(6.0f, building->m_master->m_lineOfSight);
                    if (otherKind == 9)
                        range /= 4.0f;
                    int reach = (int)range * 2;
                    TribeInformationPoint near1;
                    near1.x = left - reach;
                    near1.y = top - reach;
                    clampToMap(&near1);
                    TribeInformationPoint near2;
                    near2.x = last.x + reach;
                    near2.y = last.y + reach;
                    clampToMap(&near2);
                    g_placementMap.lowerArea(near1.x, near1.y, near2.x, near2.y, 60);
                } else if (kind == 8) {
                    if (otherKind == 9 || otherKind == 2 || otherKind == 8) {
                        float range = (std::min)(6.0f, building->m_master->m_lineOfSight);
                        unsigned char value = 60;
                        switch (otherKind) {
                        case 2:
                            value = 120;
                            break;
                        case 8:
                            value = 60;
                            break;
                        case 9:
                            value = 240;
                            break;
                        }
                        int reach = (int)range;
                        TribeInformationPoint near1;
                        near1.x = left - reach;
                        near1.y = top - reach;
                        clampToMap(&near1);
                        TribeInformationPoint near2;
                        near2.x = last.x + reach;
                        near2.y = last.y + reach;
                        clampToMap(&near2);
                        g_placementMap.raiseArea(near1.x, near1.y, near2.x, near2.y, value);
                        int half = reach / 2;
                        near1.x = left - half;
                        near1.y = top - half;
                        clampToMap(&near1);
                        near2.x = last.x + half;
                        near2.y = last.y + half;
                        clampToMap(&near2);
                        g_placementMap.raiseArea(near1.x, near1.y, near2.x, near2.y, value);
                        int third = reach / 3;
                        near1.x = left - third;
                        near1.y = top - third;
                        clampToMap(&near1);
                        near2.x = last.x + third;
                        near2.y = last.y + third;
                        clampToMap(&near2);
                        g_placementMap.raiseArea(near1.x, near1.y, near2.x, near2.y, value);
                    }
                } else if (kind == 6) {
                    float range = (std::min)(6.0f, building->m_master->m_lineOfSight);
                    unsigned char value = 60;
                    switch (otherKind) {
                    case 2:
                    case 8:
                    case 10:
                        value = 120;
                        break;
                    case 3:
                    case 12:
                        value = 180;
                        break;
                    case 9:
                        value = 240;
                        break;
                    }
                    int reach = (int)range;
                    TribeInformationPoint near1;
                    near1.x = left - reach;
                    near1.y = top - reach;
                    clampToMap(&near1);
                    TribeInformationPoint near2;
                    near2.x = last.x + reach;
                    near2.y = last.y + reach;
                    clampToMap(&near2);
                    g_placementMap.raiseArea(near1.x, near1.y, near2.x, near2.y, value);
                    int half = reach / 2;
                    near1.x = left - half;
                    near1.y = top - half;
                    clampToMap(&near1);
                    near2.x = last.x + half;
                    near2.y = last.y + half;
                    clampToMap(&near2);
                    g_placementMap.raiseArea(near1.x, near1.y, near2.x, near2.y, value);
                    int third = reach / 3;
                    near1.x = left - third;
                    near1.y = top - third;
                    clampToMap(&near1);
                    near2.x = last.x + third;
                    near2.y = last.y + third;
                    clampToMap(&near2);
                    g_placementMap.raiseArea(near1.x, near1.y, near2.x, near2.y, value);
                }
            }
        }
        state->m_stage = 4;
        if (m_mainAI->m_worldPlayer->m_world->getTime() - start >= allowance)
            return 0;
    }

    if (state->m_stage == 4) {
        // The buildings of the other players it knows: their tiles 255,
        // for those not allied with some room around.
        for (int i = 0; i < m_knownObjectRoom; i++) {
            int id = m_knownObjects[i].m_id;
            if (id == -1)
                continue;
            RGE_Static_Object *object = m_mainAI->getObject(id);
            if (object == NULL || object->m_state > 2 || isBuilding(object) == 0)
                continue;
            bool allied = m_mainAI->m_worldPlayer->isAlly(
                WorldPlayerIndexIncludingGaia((unsigned char)m_knownObjects[i].m_ownerIndex));
            int otherKind = placementKind(object->m_master->m_id);
            TribeInformationPoint first;
            TribeInformationPoint last;
            getObjectArea(object, otherKind, -1, &first, &last);
            if (!allied) {
                if (mode != 0) {
                    int reach = (int)object->m_master->m_lineOfSight;
                    TribeInformationPoint near1;
                    near1.x = first.x - reach - 2;
                    near1.y = first.y - reach - 2;
                    clampToMap(&near1);
                    TribeInformationPoint near2;
                    near2.x = last.x + 2 + reach;
                    near2.y = last.y + 2 + reach;
                    clampToMap(&near2);
                    g_placementMap.setArea(near1.x, near1.y, near2.x, near2.y, 0xff);
                    continue;
                }
                if (otherKind == 3 || otherKind == 9 || object->m_master->m_id == 82) {
                    float range = object->getMaxRange();
                    first.x = (int)((float)first.x - range + 0.5f);
                    first.y = (int)((float)first.y - range + 0.5f);
                    last.x = (int)((float)last.x + range + 0.5f);
                    last.y = (int)((float)last.y + range + 0.5f);
                }
            }
            g_placementMap.setArea(first.x, first.y, last.x, last.y, 0xff);
        }
        state->m_stage = 5;
        if (m_mainAI->m_worldPlayer->m_world->getTime() - start >= allowance)
            return 0;
    }

    if (state->m_stage == 5) {
        if (kind != 0) {
            // The lines of the walls planned: 255.
            for (int ring = 0; ring < 2; ring++) {
                TribeInformationWall *wall = &m_walls[ring];
                if (wall->m_placementEnabled == 0)
                    continue;
                for (int i = 0; i < wall->m_count; i++) {
                    TribeInformationWallLine *line = &wall->m_lines[i];
                    int x = line->m_startX;
                    if (x == line->m_endX || line->m_startY == line->m_endY) {
                        g_placementMap.setArea(x, line->m_startY, line->m_endX, line->m_endY, 0xff);
                        continue;
                    }
                    int y = line->m_startY;
                    int stepX = (x < line->m_endX) * 2 - 1;
                    x -= stepX;
                    int stepY = (y < line->m_endY) * 2 - 1;
                    y -= stepY;
                    do {
                        y += stepY;
                        x += stepX;
                        g_placementMap.setValue(x, y, 0xff);
                    } while (x != line->m_endX);
                }
            }
            state->m_stage = 8;
            return 1;
        }
        m_mainAI->m_tacticalAI.markOnPlacementMap(&g_placementMap);
        state->m_stage = 8;
    }
    return 1;
}

// 0x50f4b0
// 0.961 (the area's left a one-element array, lever ag;
// the corners and the value as named locals,
// the value a byte in a frame slot as the executable has it). The calls,
// their arguments, the tests and the stores are the executable's in order;
// the executable computes the corners before the virtual call and keeps the
// object and a corner in frame slots, where this compiler computes them
// after it (layout only).
int TribeInformationAIModule::makeThreatMap(unsigned int player, int x, int y)
{
    g_threatMap.fill(0);
    g_threatMap.setOrigin(x, y);
    for (int i = 0; i < m_knownObjectRoom; i++) {
        if ((unsigned char)m_knownObjects[i].m_ownerIndex == player) {
            RGE_Static_Object *object = m_mainAI->getObject(m_knownObjects[i].m_id);
            if (object != NULL) {
                int sight = (int)object->m_master->m_lineOfSight;
                int objectX = (int)object->m_x;
                int objectY = (int)object->m_y;
                int left[1] = {objectX - sight};
                int top = objectY - sight;
                int right = objectX + sight;
                int bottom = objectY + sight;
                unsigned char value = (unsigned char)((object->getTotalAttack() > 0.0f) * 4 + 1);
                g_threatMap.raiseArea(left[0], top, right, bottom, value);
            }
        }
    }
    return g_threatMap.maxValue();
}

// 0x50f5b0
int TribeInformationAIModule::recordAttackAt(char unk1, int x, int y, unsigned char player, unsigned char owner,
                                             short attackerMasterId, unsigned char objectClass, int time, int unk3)
{
    return recordAttack(unk1, x, y, x, y, player, owner, attackerMasterId, objectClass, time, unk3);
}

// 0x50f5e0
int TribeInformationAIModule::recordAttack(char unk1, int left, int top, int right, int bottom, unsigned char player,
                                           unsigned char owner, short attackerMasterId, unsigned char objectClass, int time,
                                           int unk3)
{
    if (m_mapWidth > 0 && m_mapHeight > 0) {
        // TODO(decomp): the row is found from the rectangle's left and right
        // too (over the map's height), as the executable has it.
        int column = (left + right) * 4 / m_mapWidth / 2;
        int row = (left + right) * 4 / m_mapHeight / 2;
        if (column >= 4)
            column = 3;
        if (row >= 4)
            row = 3;
        if (owner == m_mainAI->m_worldPlayer->m_index)
            m_regionCounts[column].m_counts[row * 3 + 1]++;
        else if (player == m_mainAI->m_worldPlayer->m_index)
            m_regionCounts[column].m_counts[row * 3 + 2]++;
    }
    int slot = -1;
    int i = 0;
    for (; i < m_threatRoom; i++) {
        if (m_threats[i].unk_0x0 == -1) {
            slot = i;
            break;
        }
        if (slot == -1 || (unsigned int)m_threats[slot].m_time < (unsigned int)m_threats[i].m_time)
            slot = i;
    }
    if (slot != -1) {
        m_threats[slot].unk_0x0 = i;
        m_threats[slot].unk_0x4 = unk1;
        m_threats[slot].m_left = left;
        m_threats[slot].m_top = top;
        m_threats[slot].m_right = right;
        m_threats[slot].m_bottom = bottom;
        m_threats[slot].m_attackingPlayer = player;
        m_threats[slot].m_attackedPlayer = owner;
        m_threats[slot].unk_0x1a = attackerMasterId;
        m_threats[slot].unk_0x1c = objectClass;
        m_threats[slot].m_time = time;
        m_threats[slot].unk_0x24 = unk3;
    }
    return slot;
}

// 0x50f770
void TribeInformationAIModule::setBuildingPlace(int master, int x, int y, char standing)
{
    int free = -1;
    for (int i = 0; i < m_buildingPlaceRoom; i++) {
        if (m_buildingPlaces[i].m_type == master && m_buildingPlaces[i].m_x == x && m_buildingPlaces[i].m_y == y) {
            m_buildingPlaces[i].m_state = standing;
            return;
        }
        if (free == -1 && m_buildingPlaces[i].m_type == -1)
            free = i;
    }
    if (free != -1) {
        m_buildingPlaces[free].m_type = master;
        m_buildingPlaces[free].m_x = x;
        m_buildingPlaces[free].m_y = y;
        m_buildingPlaces[free].m_state = standing;
        return;
    }
    TribeInformationEntry10 *places = new TribeInformationEntry10[m_buildingPlaceRoom * 2];
    if (places == NULL)
        return;
    int i;
    for (i = 0; i < m_buildingPlaceRoom; i++) {
        places[i].m_type = m_buildingPlaces[i].m_type;
        places[i].m_x = m_buildingPlaces[i].m_x;
        places[i].m_y = m_buildingPlaces[i].m_y;
        places[i].m_state = m_buildingPlaces[i].m_state;
    }
    // TODO(decomp): the new free entries get the flag given, not 0.
    for (; i < m_buildingPlaceRoom * 2; i++) {
        places[i].m_type = -1;
        places[i].m_x = 0;
        places[i].m_y = 0;
        places[i].m_state = standing;
    }
    delete[] m_buildingPlaces;
    m_buildingPlaces = places;
    m_buildingPlaces[m_buildingPlaceRoom].m_type = master;
    m_buildingPlaces[m_buildingPlaceRoom].m_x = x;
    m_buildingPlaces[m_buildingPlaceRoom].m_y = y;
    m_buildingPlaces[m_buildingPlaceRoom].m_state = standing;
    m_buildingPlaceRoom = m_buildingPlaceRoom * 2;
}

// 0x50f960
int TribeInformationAIModule::isExplored(int x, int y)
{
    if (x >= 0 && y >= 0 && x < m_mapWidth && y < m_mapHeight && m_explorationMap.getValue(x, y) != 0xff)
        return 1;
    return 0;
}

// 0x50f9b0
int TribeInformationAIModule::isPlannedNear(int type, int x, int y, int range)
{
    for (int i = 0; i < m_buildingPlaceRoom; i++) {
        if (m_buildingPlaces[i].m_type == type && m_buildingPlaces[i].m_state == 1 && m_buildingPlaces[i].m_x - range <= x
            && m_buildingPlaces[i].m_x + range >= x && m_buildingPlaces[i].m_y - range <= y
            && m_buildingPlaces[i].m_y + range >= y)
            return 1;
    }
    return 0;
}

// 0x50fa40
int TribeInformationAIModule::findExploreTile(int id, TribeInformationPoint *tile)
{
    RGE_Static_Object *object = m_mainAI->getObject(id);
    if (id == 0)
        return 0;
    unsigned char zone = (unsigned char)object->getOwnZone();
    TribeInformationEntry34 *best = NULL;
    int bestDistance = -1;
    for (int i = 0; i < m_knownObjectRoom; i++) {
        if (m_knownObjects[i].m_id == -1)
            continue;
        unsigned char owner = (unsigned char)m_knownObjects[i].m_ownerIndex;
        if (owner == (unsigned int)m_mainAI->m_worldPlayer->m_index || owner == 0)
            continue;
        if (isExplored(m_knownObjects[i].m_tile.x, m_knownObjects[i].m_tile.y) == 1)
            continue;
        if (object->getZone(m_knownObjects[i].m_tile.x, m_knownObjects[i].m_tile.y) != zone)
            continue;
        int distance = (int)object->distance_to_place((float)m_knownObjects[i].m_tile.x, (float)m_knownObjects[i].m_tile.y,
                                                      (float)m_knownObjects[i].m_tile.z);
        if (best == NULL || bestDistance > distance) {
            best = &m_knownObjects[i];
            bestDistance = distance;
        }
    }
    if (best == NULL)
        return 0;
    TilePoint place;
    tile->x = place.m_x = best->m_tile.x;
    tile->y = place.m_y = best->m_tile.y;
    place.m_z = (int)object->m_z;
    float length;
    if (object->canReachTile(place, object->m_master->m_lineOfSight - 1.0f, -1, &length, -1, -1, 0) == 0) {
        m_explorationMap.setValue(tile->x, tile->y, 1);
        return 0;
    }
    m_explorationMap.setValue(tile->x, tile->y, 0);
    return 1;
}

// 0x50fc30
int TribeInformationAIModule::update(int unk)
{
    // The tiles the player explored since the last pass.
    TileListEntry *tiles;
    int count;
    m_mainAI->m_worldPlayer->m_exploredTiles.getPairs(&tiles, &count);
    int added = m_mainAI->m_worldPlayer->m_exploredTiles.takeAddedCount();
    RGE_Visible_Map *visible = m_mainAI->m_worldPlayer->m_visibleMap;
    RGE_Map *map = m_mainAI->m_worldPlayer->m_world->m_map;
    if (added > 0) {
        // TODO(decomp): the count runs over the last `added` entries, the
        // pointer from the first, as the executable has it.
        for (int i = count - added; i < count; i++, tiles++) {
            int x = tiles->m_x;
            int y = tiles->m_y;
            char seen = visible->get_visible(x, y);
            unsigned char terrain = map->m_tileRows[y][x].m_terrain;
            if (m_mapWidth != -1) {
                int column = x * 4 / m_mapWidth;
                int row = y * 4 / m_mapHeight;
                m_regionCounts[column].m_counts[row * 3]++;
            }
            m_explorationMap.setValue(x, y, 0);
            RGE_Tile *tile = &map->m_tileRows[y][x];
            int trees = 0;
            for (int j = 0; j < tile->m_objectCount; j++) {
                RGE_Static_Object *object = tile->m_objectArray[j];
                if (seen == (char)0x80 && object->m_master->m_fogVisibility == 0)
                    continue;
                int objectClass = object->m_master->m_objectClass;
                if (isTrackedClass(objectClass) == 1)
                    seeObject(object, 0);
                if (objectClass == 15)
                    trees++;
            }
            if (trees > 0
                && (terrain == 10 || terrain == 19 || terrain == 13 || terrain == 20 || terrain == 21 || terrain == 18
                    || terrain == 17 || terrain == 48 || terrain == 49 || terrain == 50 || terrain == 55
                    || terrain == 56)) {
                m_forestTiles++;
                m_forestSeen = 1;
            }
        }
    }

    // Whether no forage (a berry bush or livestock) it knows lies within 8
    // of a drop site, those passed over in the last minute aside.
    m_noForageNear = 1;
    for (int i = 0; i < m_resourceCounts[0]; i++) {
        if (m_resources[0][i].m_isGone == 1 || m_resources[0][i].m_skipTurns != 0)
            continue;
        int when = m_resources[0][i].m_avoidTime;
        if (when != -1 && (unsigned int)(g_game->world->m_worldTime - when) < 60000)
            continue;
        RGE_Static_Object *object = g_game->world->getObject(m_resources[0][i].m_id);
        if (object == NULL)
            continue;
        short objectClass = object->m_master->m_objectClass;
        if (objectClass != 58 && objectClass != 7)
            continue;
        if (m_resources[0][i].m_distance <= 8)
            m_noForageNear = 0;
    }

    unsigned int time = g_game->world->m_worldTime;
    if (time - m_lastSightingsCount > 300000) {
        int player = m_mainAI->m_worldPlayer->m_index;
        countSightings(player, time < 1200000 ? 0 : time - 1200000);
        m_lastSightingsCount = time;
    }
    if (time - m_lastFoodSearch > 15000) {
        findNearestFood();
        m_lastFoodSearch = time;
    }
    if (time - m_lastFogCheck > 120000) {
        if (fogFraction() < 0.05f) {
            RGE_Map *worldMap = g_game->world->m_map;
            fogExplored(0, 0, worldMap->m_width, worldMap->m_height);
        }
        m_lastFogCheck = time;
    }
    if (time - m_nextIntruderCheck > 15000)
        findIntruders();
    return 1;
}

// 0x50ffa0
void TribeInformationAIModule::findNearestEntry(int resource)
{
    int nearest = 0x7fffffff;
    m_nearestResourceDistances[resource] = 0x7fffffff;
    m_nearestResourceIds[resource] = -1;
    for (int i = 0; i < m_resourceCounts[resource]; i++) {
        if (m_resources[resource][i].m_isGone != 1 && m_resources[resource][i].m_distance < nearest) {
            nearest = m_resources[resource][i].m_distance;
            m_nearestResourceDistances[resource] = nearest;
            m_nearestResourceIds[resource] = m_resources[resource][i].m_id;
        }
    }
    if (nearest == 0x7fffffff)
        m_nearestResourceDistances[resource] = -1;
}

// 0x510020
// 0.958: the calls, tests and stores are the executable's, in its order;
// the executable tests the count and the ring's number in memory where
// this build loads them first (registers only).
void TribeInformationAIModule::updateWallProgress()
{
    TribeInformationWall *wall = &m_walls[m_wallRingIndex];
    if (wall->m_placementEnabled == 0 || wall->m_count < 1)
        m_wallRingIndex++;
    else {
        TribeInformationWallLine *line = &wall->m_lines[wall->m_nextLineIndex];
        int counts[2];
        m_mainAI->m_constructionAI.countLineTiles(m_mainAI->m_worldPlayer->m_masterObjects[72], line->m_startX,
                                                  line->m_startY, line->m_endX, line->m_endY, counts);
        if (counts[1] > 0 && line->m_gateCount > 0) {
            line->m_gateCount--;
            wall->m_gateCount--;
        }
        wall->m_remainingLength += counts[0] - line->m_remaining;
        wall->m_buildableLength += counts[1] - line->m_buildableLength;
        line->m_remaining = counts[0];
        line->m_buildableLength = counts[1];
        wall->m_nextLineIndex++;
        wall->m_percentDone = 100 - (wall->m_buildableLength + wall->m_remainingLength) * 100 / wall->m_totalLength;
        if (wall->m_nextLineIndex < wall->m_count)
            return;
        wall->m_nextLineIndex = 0;
        m_wallRingIndex++;
    }
    if (m_wallRingIndex >= 2)
        m_wallRingIndex = 0;
}

// 0x510130
void TribeInformationAIModule::findNearest(int kind)
{
    m_nearestResourceDistances[kind] = 0x7fffffff;
    m_nearestResourceIds[kind] = -1;
    if (kind == 0) {
        m_nearestResourceDistances[6] = 0x7fffffff;
        m_nearestResourceIds[6] = -1;
        m_nearestResourceDistances[5] = 0x7fffffff;
        m_nearestResourceIds[5] = -1;
        m_nearestResourceDistances[7] = 0x7fffffff;
        m_nearestResourceIds[7] = -1;
    }
    for (int i = 0; i < m_resourceCounts[kind]; i++) {
        TribeInformationResource *resource = &m_resources[kind][i];
        if (resource->m_isGone == 1)
            continue;
        RGE_Static_Object *object = m_mainAI->getObject(resource->m_id);
        if (object == NULL)
            continue;
        int out = -1;
        float distance = nearestDropSite(object, 1, resource->m_kind != 7, &out);
        if (distance > 255.0f)
            distance = 255.0f;
        resource->m_doubledDistance = (int)distance * 2;
        resource->m_dropSiteId = out;
        resource->m_distance = (unsigned char)(int)distance;
        if (m_resources[kind][i].m_distance < m_nearestResourceDistances[kind]) {
            m_nearestResourceDistances[kind] = (unsigned char)(int)distance;
            m_nearestResourceIds[kind] = resource->m_id;
        }
        if (kind == 0) {
            short master = object->m_master->m_id;
            int food;
            if (master == 48 || master == 822 || master == 936 || master == 1139)
                food = master == 65 ? 6 : (object->m_state > 2 ? 5 : 7);
            else if (master == 65)
                food = kind + 6;
            else
                food = -1;
            if (food != -1 && resource->m_distance < m_nearestResourceDistances[food]) {
                m_nearestResourceDistances[food] = resource->m_distance;
                m_nearestResourceIds[food] = resource->m_id;
                if (food == 7 && m_nearestResourceDistances[7] < m_nearestResourceDistances[5]) {
                    m_nearestResourceDistances[5] = m_nearestResourceDistances[7];
                    m_nearestResourceIds[5] = m_nearestResourceIds[7];
                }
                if (m_nearestResourceDistances[food] < m_nearestResourceDistances[4]) {
                    m_nearestResourceDistances[4] = m_nearestResourceDistances[food];
                    m_nearestResourceIds[4] = m_nearestResourceIds[food];
                }
            }
            log("blah");
        }
    }
    if (m_nearestResourceDistances[kind] == 0x7fffffff)
        m_nearestResourceDistances[kind] = -1;
    if (kind == 0) {
        if (m_nearestResourceDistances[6] == 0x7fffffff)
            m_nearestResourceDistances[6] = -1;
        if (m_nearestResourceDistances[5] == 0x7fffffff)
            m_nearestResourceDistances[5] = -1;
        if (m_nearestResourceDistances[7] == 0x7fffffff)
            m_nearestResourceDistances[7] = -1;
    }
}

// 0x5103a0
void TribeInformationAIModule::findNearestFood()
{
    findNearest(0);
}

// 0x5103b0
void TribeInformationAIModule::updateNearestFor(int master)
{
    if (master == 109) {
        findNearest(0);
        findNearest(1);
        findNearest(3);
        findNearest(2);
        return;
    }
    if (master == 584) {
        findNearest(3);
        findNearest(2);
        return;
    }
    if (master == 68 || master == 45)
        findNearest(0);
    else if (master == 562)
        findNearest(1);
}

// 0x510430
// The file is written only when the training (+0x2124, the strategic
// number 105) is 1: the map's size, the +0x2120 entries in use (their
// count, 0x28 bytes each), the +0xa20 entries in use (their count, each
// field by field as the save writes them), each resource list's room,
// length and entries (0x20 bytes each), and the lists at +0xa4c and
// +0xa60 (each its count and values). A file that cannot be opened is
// no failure (its result is let go unlooked at).
Result TribeInformationAIModule::saveLearnInfo()
{
    if (m_learningEnabled == 1) {
        ref_ptr<RgeFile> file;
        RgeFile::openWrite(&file, FilePath((StoragePoint)0, String(m_learnFile)));
        if (file.pointer != NULL) {
            RgeStream stream(file, 0);
            Stream *pS = &stream;
            RESULT_CHECK(pS->Write(&m_mapWidth, 4));
            RESULT_CHECK(pS->Write(&m_mapHeight, 4));
            int count = 0;
            for (int i = 0; i < m_threatRoom; i++) {
                if (m_threats[i].unk_0x0 != -1)
                    count++;
            }
            RESULT_CHECK(pS->Write(&count, 4));
            for (int i = 0; i < m_threatRoom; i++) {
                if (m_threats[i].unk_0x0 != -1)
                    RESULT_CHECK(pS->Write(&m_threats[i], sizeof(TribeInformationEntry28)));
            }
            count = 0;
            for (int i = 0; i < m_knownObjectRoom; i++) {
                if (m_knownObjects[i].m_id != -1)
                    count++;
            }
            RESULT_CHECK(pS->Write(&count, 4));
            for (int i = 0; i < m_knownObjectRoom; i++) {
                if (m_knownObjects[i].m_id == -1)
                    continue;
                RESULT_CHECK(pS->Write(&m_knownObjects[i].m_id, 4));
                RESULT_CHECK(pS->Write(&m_knownObjects[i].m_masterId, 2));
                RESULT_CHECK(pS->Write(&m_knownObjects[i].m_masterClass, 2));
                RESULT_CHECK(pS->Write(&m_knownObjects[i].m_tile.x, 4));
                RESULT_CHECK(pS->Write(&m_knownObjects[i].m_tile.y, 4));
                RESULT_CHECK(pS->Write(&m_knownObjects[i].m_tile.z, 4));
                RESULT_CHECK(pS->Write(&m_knownObjects[i].m_ownerIndex, 1));
                RESULT_CHECK(pS->Write(&m_knownObjects[i].m_hitPoints, 2));
                RESULT_CHECK(pS->Write(&m_knownObjects[i].unk_0x18, 4));
                RESULT_CHECK(pS->Write(&m_knownObjects[i].unk_0x1c, 1));
                RESULT_CHECK(pS->Write(&m_knownObjects[i].m_attack, 4));
                RESULT_CHECK(pS->Write(&m_knownObjects[i].m_reloadTime, 4));
                RESULT_CHECK(pS->Write(&m_knownObjects[i].m_maxRange, 4));
                RESULT_CHECK(pS->Write(&m_knownObjects[i].m_seenTime, 4));
                RESULT_CHECK(pS->Write(&m_knownObjects[i].m_isCarrying, 4));
            }
            for (int kind = 0; kind < 4; kind++) {
                RESULT_CHECK(pS->Write(&m_resourceRooms[kind], 4));
                RESULT_CHECK(pS->Write(&m_resourceCounts[kind], 4));
                if (m_resourceRooms[kind] != 0)
                    RESULT_CHECK(pS->Write(m_resources[kind], m_resourceRooms[kind] * sizeof(TribeInformationResource)));
            }
            int value = m_seenArtifacts.m_count;
            RESULT_CHECK(pS->Write(&value, 4));
            for (int i = 0; i < m_seenArtifacts.m_count; i++) {
                value = m_seenArtifacts[i];
                RESULT_CHECK(pS->Write(&value, 4));
            }
            value = m_objectsToDefend.m_count;
            RESULT_CHECK(pS->Write(&value, 4));
            for (int i = 0; i < m_objectsToDefend.m_count; i++) {
                value = m_objectsToDefend[i];
                RESULT_CHECK(pS->Write(&value, 4));
            }
        }
    }
    return Result();
}

// 0x511bf0
// A file the profile's name names (m_profileName, a name in no storage
// point) that cannot be opened is no failure.
Result TribeInformationAIModule::saveProfile()
{
    WorldPlayer *player = m_mainAI->m_worldPlayer;
    unsigned char chooser = ((World *)player->m_world)->m_controllingComputerPlayer;
    if (chooser == player->m_index || chooser == 0xff) {
        ref_ptr<RgeFile> file;
        Result opened = RgeFile::openWrite(&file, FilePath((StoragePoint)0, String(m_profileName)));
        if (opened) {
            RgeStream stream(file, 0);
            Stream *pS = &stream;
            RESULT_CHECK(pS->Write(m_learnedCategoryCounts, sizeof(m_learnedCategoryCounts)));
        }
    }
    return Result();
}

// 0x511ed0
// ManagedArray<int>'s constructor with a step (managedarray.h), kept out of
// line here for the calls of findGroupTarget and the main decision
// AI's 0x5159f0 (declared in taimdmd.cpp); the unit AI's constructor expands
// the inline one. The step is stored first.
template <>
ManagedArray<int>::ManagedArray(int growBy)
{
    m_growBy = growBy;
    m_values = 0;
    m_count = 0;
    unk_0x8 = 0;
    m_capacity = 0;
}

// 0x511f00
inline TribeTargetEntry::TribeTargetEntry()
    : m_id(-1), m_entry(-1), m_isWall(0), m_killTime(FLT_MAX), m_danger(FLT_MAX), m_distance(FLT_MAX),
      m_sameZone(0), m_killTimeScore(0), m_dangerScore(0), m_distanceScore(0), m_zoneScore(0), m_score(0), m_name()
{
}

inline TribeTargetList::TribeTargetList()
{
    clear();
}

// 0x511f70
// TODO(decomp): a list without room first grows to 10 areas and then, as
// a full one does, to twice its room (20).
int TribeTargetList::addArea(int left, int top, int right, int bottom)
{
    if (m_areaCount >= m_areaCapacity || m_areaCapacity == 0) {
        if (m_areaCapacity == 0 && growAreas(10) == 0)
            return 0;
        if (growAreas(m_areaCapacity * 2) == 0)
            return 0;
    }
    m_areas[m_areaCount].m_x0 = left;
    m_areas[m_areaCount].m_y0 = top;
    m_areas[m_areaCount].m_x1 = right;
    m_areas[m_areaCount].m_y1 = bottom;
    m_areaCount++;
    return 1;
}

// 0x512020
void TribeTargetList::addTarget(int *members, int count, ManagedArray<int> *threats, Vector3 *centre, int zone,
                                RGE_Static_Object *object, int entry)
{
    if (members == NULL || count <= 0 || object == NULL || m_count >= 1024)
        return;
    String name(object->m_master->m_name.cString());
    int extra = name.m_Length - 9;
    if (extra > 0)
        name.ChopRight(extra + 1);
    sprintf_s(m_entries[m_count].m_name, 10, name.cString());
    m_entries[m_count].m_id = object->m_id;
    m_entries[m_count].m_entry = entry;
    if (object->m_master->m_objectClass == 27 || object->m_master->m_objectClass == 39)
        m_entries[m_count].m_isWall = 1;
    else
        m_entries[m_count].m_isWall = 0;
    short objectClass = object->m_master->m_objectClass;
    short master;
    if ((objectClass == 3 || objectClass == 49)
        && ((master = object->m_master->m_id) == 70 || master == 562 || master == 584 || master == 103
            || FUN_004aa9c0(master) || master == 209 || master == 68))
        m_entries[m_count].m_worth = 0;
    else
        m_entries[m_count].m_worth = 1;
    m_entries[m_count].m_distance = object->distance_to_place(centre->x, centre->z, 0.0f);
    if (m_entries[m_count].m_distance < m_minDistance)
        m_minDistance = m_entries[m_count].m_distance;
    if (m_entries[m_count].m_distance > m_maxDistance)
        m_maxDistance = m_entries[m_count].m_distance;
    RGE_Static_Object *first = NULL;
    float rate = 0.0f;
    for (int i = 0; i < count; i++) {
        RGE_Static_Object *member = g_game->world.get()->getObject(members[i]);
        if (member == NULL)
            continue;
        if (first == NULL)
            first = member;
        float damage = object->getDamageFrom(member);
        if (damage <= 1e-07f && member->getUnitAI()->canConvert(object->m_id, 0) == 1)
            rate += object->m_hitPoints / 10.0f;
        else
            rate += X87(damage) / member->getReloadTime(); // x87: one rounding
    }
    if (rate < 1e-07f)
        m_entries[m_count].m_killTime = FLT_MAX;
    else
        m_entries[m_count].m_killTime = object->m_hitPoints / rate;
    if (m_entries[m_count].m_killTime < m_minKillTime)
        m_minKillTime = m_entries[m_count].m_killTime;
    if (m_entries[m_count].m_killTime > m_maxKillTime)
        m_maxKillTime = m_entries[m_count].m_killTime;
    m_entries[m_count].m_danger = 0.0f;
    for (int i = 0; i < count; i++) {
        RGE_Static_Object *member = g_game->world.get()->getObject(members[i]);
        if (member == NULL)
            continue;
        float threatRate = 0.0f;
        for (int j = 0; j < threats->m_count; j++) {
            RGE_Static_Object *threat = g_game->world.get()->getObject((*threats)[j]);
            if (threat == NULL || threat->getUnitAI() == NULL)
                continue;
            float damage = member->getDamageFrom(threat);
            if (damage <= 1e-07f && threat->getUnitAI()->canConvert(member->m_id, 0) == 1)
                threatRate += member->m_hitPoints / 10.0f;
            else
                threatRate += X87(damage) / threat->getReloadTime(); // x87: one rounding
        }
        if (threats->m_count <= 0 || threatRate < 1e-07f) {
            m_entries[m_count].m_danger = FLT_MAX;
            break;
        }
        m_entries[m_count].m_danger += member->m_hitPoints / threatRate;
    }
    if (m_entries[m_count].m_danger < 1e-07f && threats->m_count <= 0)
        m_entries[m_count].m_danger = FLT_MAX;
    if (m_entries[m_count].m_danger < m_minDanger)
        m_minDanger = m_entries[m_count].m_danger;
    if (m_entries[m_count].m_danger > m_maxDanger)
        m_maxDanger = m_entries[m_count].m_danger;
    if (first != NULL && (unsigned short)first->getZone((int)object->m_x, (int)object->m_y) == zone)
        m_entries[m_count].m_sameZone = 1;
    else
        m_entries[m_count].m_sameZone = 0;
    m_count++;
}

// 0x5125a0
// same 0.971: the calls and stores after the node's set-up are the
// executable's; the executable zeroes the new node (/sdl's memset) and
// stores +0x4 and +0x1c once more before its constructor's stores (+0x14
// before +0x10), which this build's node does not (two attempts; the
// node's own type in the original is not known).
void TribeInformationAIModule::noteAttacked(int id, int attackerId)
{
    RGE_Static_Object *object = g_game->world.get()->getObject(id);
    RGE_Static_Object *attacker = g_game->world.get()->getObject(attackerId);
    if (object == NULL)
        return;
    TribeInformationAttack *node = new TribeInformationAttack;
    if (node == NULL)
        return;
    node->m_id = id;
    // The object's place as the three words from +0x4.
    *(Vector3 *)&node->m_x = object->getPositionVector();
    if (attacker != NULL) {
        node->m_attackerId = attacker->m_id;
        node->m_attackerPlayer = attacker->m_owner->m_index;
        node->m_attackerRange = (int)attacker->getMaxRange();
        if (node->m_attackerRange < 4)
            node->m_attackerRange = 4;
        *(Vector3 *)&node->m_attackerX = attacker->getPositionVector();
    } else {
        node->m_attackerId = -1;
        node->m_attackerPlayer = -1;
        node->m_attackerRange = 5;
        *(Vector3 *)&node->m_attackerX = object->getPositionVector();
    }
    node->m_time = g_game->world.get()->m_worldTime;
    node->m_next = &m_attacks;
    node->m_previous = m_lastAttack;
    *(TribeInformationEntry2c **)(m_lastAttack + 1) = node;
    m_lastAttack = node;
}

// 0x512780
// 0.911: the calls, their arguments, the tests and the stores are the
// executable's in order; only the frame slots of the class, the score and
// the best score differ (two attempts; layout only).
int TribeInformationAIModule::findIntruderBuildingTarget(RGE_Static_Object *object)
{
    if (object == NULL)
        return -1;
    float bestScore = -FLT_MAX;
    short objectClass = object->m_master->m_objectClass;
    int best = -1;
    for (int i = 0; i < m_intruderBuildings.m_count; i++) {
        RGE_Static_Object *building = m_mainAI->m_worldPlayer->m_world->getObject(m_intruderBuildings[i]);
        if (building == NULL) {
            m_intruderBuildings.remove(m_intruderBuildings[i]);
            i--;
        } else if (building->m_owner != NULL) {
            if (building->m_state <= 2 && building->m_hitPoints != 0.0f) {
                if (objectClass == 4) {
                    // A villager attacks only a tower (class 52) that
                    // shoots and that no other intruder covers.
                    if (building->m_master->m_objectClass != 52 || building->getMinRange() < 1e-07f
                        || isCovered(building->m_id))
                        continue;
                }
                float value = (float)m_mainAI->m_tacticalAI.buildingTargetValue(building->m_master->m_id);
                // x87: the distance's product and the difference rounded
                // once (fmuls, fsubrs, fstps), then the rest in SSE.
                float score = (float)(value - X87(object->distance_to(building)) * 10.0f)
                              - building->m_hitPoints * 0.2f;
                if (score > bestScore) {
                    best = building->m_id;
                    bestScore = score;
                }
            } else {
                m_intruderBuildings.removeValue(m_intruderBuildings[i]);
                i--;
            }
        }
    }
    return best;
}

// 0x5129a0
void TribeTargetList::scoreTargets(TribeInformationAIModule *informationAI)
{
    WorldPlayer *player = informationAI->m_mainAI->m_player2;
    float killTimeRange = m_maxKillTime - m_minKillTime;
    int mode = player->m_localTargetingMode;
    int factor = player->m_targetingFactorScalar;
    float dangerRange = m_maxDanger - m_minDanger;
    float distanceRange = m_maxDistance - m_minDistance;
    for (int i = 0; i < m_count; i++) {
        TribeTargetEntry *entry = &m_entries[i];
        RGE_Static_Object *object = g_game->world.get()->getObject(entry->m_id);
        if (object == NULL) {
            entry->m_score = 0.0f;
            continue;
        }
        if (entry->m_killTime < FLT_MAX) {
            // A king in regicide.
            bool king = g_game->getGameOptions().pointer->mGameMode == 1 && object->m_master->m_objectClass == 0x3b;
            if (king) {
                entry->m_score = 100.0f;
                continue;
            }
            if (informationAI->m_monkTargetPlayers[object->m_owner->m_index] == 1
                && (object->m_master->m_objectClass == 0x2b || object->m_master->m_id == 0x68)) {
                // TODO(decomp): findEntry is given the entry's index
                // (+0x4), not the object's id.
                TribeInformationEntry34 *seen = informationAI->findEntry(entry->m_entry);
                if (seen != NULL && seen->m_isCarrying == 1)
                    entry->m_score = 100.0f;
                else
                    entry->m_score = 99.9f;
                continue;
            }
            if (object->m_master->m_id == 0x68 && informationAI->m_mainAI->m_tacticalAI.getStrategicNumber(0x6a) == 1) {
                entry->m_score = 100.0f;
                continue;
            }
            if (object->m_master->m_objectClass == 0x27
                && informationAI->m_mainAI->m_tacticalAI.getStrategicNumber(0x6b) == 1) {
                entry->m_score = 100.0f;
                continue;
            }
            if (object->m_master->m_id == 0x114
                && informationAI->m_mainAI->m_tacticalAI.getStrategicNumber(0x6c) == 1) {
                entry->m_score = 100.0f;
                continue;
            }
            if (informationAI->m_wonderTargetPlayers[object->m_owner->m_index] == 1 && object->m_master->m_id == 0x114) {
                entry->m_score = 100.0f;
                continue;
            }
        }
        float scale;
        if (mode == 1)
            scale = (float)factor * 0.01f;
        else
            scale = 1.0f;
        if (killTimeRange < 1e-7f)
            entry->m_killTimeScore = scale * 25.0f;
        else
            entry->m_killTimeScore = scale * 25.0f - (entry->m_killTime - m_minKillTime) / killTimeRange * 25.0f * scale;
        // TODO(decomp): the danger's score is reckoned from the time to
        // kill (its range checked, not used), as the executable does.
        if (dangerRange < 1e-7f)
            entry->m_dangerScore = 25.0f;
        else
            entry->m_dangerScore = 25.0f - (entry->m_killTime - m_minKillTime) / killTimeRange * 25.0f;
        if (distanceRange < 1e-7f)
            entry->m_distanceScore = 25.0f;
        else
            entry->m_distanceScore = 25.0f - (entry->m_distance - m_minDistance) / distanceRange * 25.0f;
        if (entry->m_sameZone == 1)
            entry->m_zoneScore = 25.0f;
        else
            entry->m_zoneScore = 0.0f;
        entry->m_score = entry->m_killTimeScore + entry->m_dangerScore + entry->m_distanceScore + entry->m_zoneScore;
        if (mode == 2) {
            float armourScale = (float)factor * 0.01f;
            RGE_Static_Object *target = g_game->world.get()->getObject(entry->m_id);
            short armour;
            short displayed;
            if (target != NULL) {
                ((TRIBE_Combat_Object *)target)->getPierceArmor(&armour, &displayed);
                if (armour >= 100)
                    entry->m_score *= armourScale;
            }
        }
        // A wall is never a target to take first.
        if (object->m_master->m_objectClass == 0x1b && entry->m_score >= 100.0f)
            entry->m_score = 99.0f;
    }
}

// 0x512db0
void TribeInformationAIModule::noteIntruder(RGE_Static_Object *object)
{
    if (object == NULL)
        return;
    // Gaia's objects count only for its predators and boars.
    if (object->m_owner->m_index == 0) {
        short master = object->m_master->m_id;
        if (master != 1029 && master != 126 && master != 812 && master != 486 && master != 1031 && master != 1137
            && master != 1135 && master != 48 && master != 822 && master != 936 && master != 1139)
            return;
    }
    if (m_mainAI->m_worldPlayer->isAllyOf(object->m_owner))
        return;
    RGE_Static_Object *townCentre = m_mainAI->findObject(-1, 109, -1, -1, -1, -1, -1, -1, -1, -1);
    if (townCentre == NULL)
        return;
    float distance = townCentre->distance_to(object);
    if (distance > (float)m_mainAI->m_tacticalAI.getStrategicNumber(74))
        return;
    if (isBuilding(object) != 0) {
        // A building past the strategic number 250 (when it is set and
        // within the town's) counts only for the player the number 249
        // names.
        if (m_mainAI->m_tacticalAI.getStrategicNumber(250) > 0
            && m_mainAI->m_tacticalAI.getStrategicNumber(250) <= m_mainAI->m_tacticalAI.getStrategicNumber(74)
            && distance > (float)m_mainAI->m_tacticalAI.getStrategicNumber(250)) {
            int owner = object->m_owner->m_index;
            if (owner != m_mainAI->m_tacticalAI.getStrategicNumber(249))
                return;
        }
        m_intruderBuildings.add(object->m_id);
        return;
    }
    if (isCivilian(object) != 0) {
        m_intruderCivilians.add(object->m_id);
        return;
    }
    if (isBoar(object->m_master->m_id) && object->m_state <= 2) {
        m_intruderBoars.add(object->m_id);
        return;
    }
    m_intruderUnits.add(object->m_id);
}

// 0x512fd0
int TribeInformationAIModule::findNearestMonastery(float x, float y)
{
    float nearestDistance = FLT_MAX;
    int nearest = -1;
    for (int i = 0; i < m_playerBuildings.m_count; i++) {
        RGE_Static_Object *object = m_mainAI->m_worldPlayer->m_world->getObject(m_playerBuildings[i]);
        if (object != NULL && object->m_master->m_id == 104
            && !((float)object->m_master->m_hitPoints * 0.2f >= object->m_hitPoints)) {
            float distance = object->distance_to_place(x, y, 0.0f);
            if (nearest == -1 || distance < nearestDistance) {
                nearest = object->m_id;
                nearestDistance = distance;
            }
        }
    }
    return nearest;
}

// 0x5130d0
// 0.955 (the world a one-element
// array, lever cs; two attempts): the calls, their arguments, the tests, the stores
// and the returns are the executable's in order (the group's flag bit 6
// through groupFlag, lever cf). The rest is the frame's slots,
// the static's guard word, and the static array of threats: the executable
// clears it before its out-of-line constructor (0x511ed0, called here too
// as well). Both clear the whole static target list (memset
// 0x11028) and make its 1024 entries before clear() (TribeTargetList's
// constructor). Globalscan's lone vote for s_targets at
// 0xaddd28 (0x513e1c) is that entry loop's pointer, started at entry 0's
// +4 in the executable and +0xc here: the same stores to the same entries
// (from s_targets + 0x18), not another object.
TribeInformationEntry34 *TribeInformationAIModule::findGroupTarget(int player, TacticalAIGroup *group,
                                                                   unsigned int time, int *kind, int otherZone,
                                                                   int transport, int *byTransport)
{
    if (group == NULL)
        return NULL;
    int *members = group->m_members;
    if (members == NULL || group->m_memberCount <= 0) {
        group->m_flags &= ~0x40;
        return NULL;
    }
    RGE_Static_Object *leader = m_mainAI->getObject(group->getMember(0));
    if (leader == NULL) {
        group->m_flags &= ~0x40;
        return NULL;
    }
    static TribeTargetList s_targets;
    if (!groupFlag(group->m_flags, 6)) {
        int onLand = 1;
        int zone = -1;
        int monk = -1;
        Vector3 centre(0.0f, 0.0f, 0.0f);
        int allMonks = 0;
        int hasPetard = 0;
        int hasSiege = 0;
        if (describeGroup(group->m_members, group->m_memberCount, &onLand, &zone, &centre, &allMonks, &monk, &hasPetard,
                          &hasSiege)
            == 0) {
            group->m_flags &= ~0x40;
            return NULL;
        }
        RGE_Static_Object *converter = g_game->world.get()->getObject(monk);
        if (group->m_targetCount > 0) {
            for (int i = group->m_targetCount - 1; i >= 0; i--) {
                RGE_Static_Object *target = m_mainAI->getObject(group->getTarget(i));
                if (target != NULL && (unsigned short)leader->getZone((int)target->m_x, (int)target->m_y) == zone
                    && canReach(leader, target, leader->getPositionVector(), target->getPositionVector(), 0.0f, NULL,
                                -1, -1, 0, NULL, NULL)
                           == 1) {
                    *kind = 1;
                    *byTransport = 0;
                    if (i == group->m_targetCount - 1)
                        group->m_targetCount = 0;
                    group->m_flags &= ~0x40;
                    return findEntry(target->m_id);
                }
            }
        }
        s_targets.clear();
        for (int i = 0; i < m_knownObjectRoom; i++) {
            int id = m_knownObjects[i].m_id;
            if (id == -1)
                continue;
            unsigned char owner = m_knownObjects[i].m_ownerIndex;
            if ((owner != (unsigned int)player && player != -1) || owner == 0)
                continue;
            RGE_Static_Object *object = m_mainAI->getObject(id);
            if (object == NULL || object->m_owner->m_gameStatus == 2
                || m_mainAI->m_player2->isAllyOf(object->m_owner) == true || object->m_state > 2
                || object->m_hitPoints == 0.0f)
                continue;
            if (object->m_master->m_masterType != 80) {
                unsigned char seen = object->get_visible(m_mainAI->m_worldPlayer);
                if (seen == 0 || (seen == 0x80 && object->m_master->m_fogVisibility == 0) || object->isMoving() == 1)
                    continue;
            }
            if (onLand == 1) {
                if (isBoat(object) == 1 || object->m_master->m_masterType == 45)
                    continue;
            } else if (onLand == 0 && isBoat(object) == 0 && object->m_master->m_id != 45) {
                // A wall counts at sea when a tile of the leader's zone is
                // within 3 of it.
                if (object->m_master->m_objectClass != 27)
                    continue;
                bool nearZone = false;
                RGE_Map *map = g_game->world.get()->m_map;
                for (int x = (int)object->m_x - 3; x <= (int)object->m_x + 3; x++) {
                    if (nearZone)
                        break;
                    if (x < 0 || x >= map->m_width)
                        continue;
                    for (int y = (int)object->m_y - 3; y <= (int)object->m_y + 3; y++) {
                        if (y >= 0 && y < map->m_height && leader->getZone(x, y) == leader->getOwnZone()) {
                            nearZone = true;
                            break;
                        }
                    }
                }
                if (!nearZone)
                    continue;
            }
            if (otherZone == 1 && onLand == 1 && (unsigned short)object->getOwnZone() == zone)
                continue;
            if (allMonks == 1 && converter != NULL && converter->getUnitAI() != NULL
                && converter->getUnitAI()->canConvert(object->m_id, 1) == 0)
                continue;
            if (hasPetard == 1) {
                if (isBuilding(object) == 0)
                    continue;
                short master = object->m_master->m_id;
                if (master == 70 || master == 103 || FUN_004aa9c0(master) || master == 562 || master == 68
                    || master == 584 || master == 598 || master == 209)
                    continue;
            }
            if (hasSiege == 1 && isBuilding(object) == 0)
                continue;
            static ManagedArray<int> s_threats(16);
            findThreatsAt(object->getPositionVector(), &s_threats);
            s_targets.addTarget(group->m_members, group->m_memberCount, &s_threats, &centre, zone, object, i);
        }
        s_targets.scoreTargets(this);
        s_targets.sortTargets(this, 0);
        if (s_targets.m_count <= 0) {
            group->m_flags &= ~0x40;
            return NULL;
        }
        // The places attacked lately: the +0x391c list's nodes (their next
        // after their 0x2c bytes).
        for (TribeInformationEntry2c *node = m_firstAttack; node != &m_attacks;
             node = *(TribeInformationEntry2c **)(node + 1)) {
            if ((unsigned int)node->m_attackerPlayer != (unsigned int)player)
                continue;
            unsigned int now = g_game->world.get()->m_worldTime;
            if (now > 900000 && (unsigned int)node->m_time < now - 900000)
                continue;
            RGE_Static_Object *object = g_game->world.get()->getObject(node->m_attackerId);
            if (object == NULL || isBuilding(object) == 0)
                continue;
            int radius = node->m_attackerRange;
            s_targets.addArea((int)node->m_attackerX - radius, (int)node->m_attackerY - radius,
                                   (int)node->m_attackerX + radius, (int)node->m_attackerY + radius);
        }
    }
    float range = 16.0f;
    for (int i = 0; i < group->m_memberCount; i++) {
        RGE_Static_Object *member = g_game->world.get()->getObject(members[i]);
        if (member != NULL && member->getMaxRange() < range)
            range = member->getMaxRange();
    }
    int start = groupFlag(group->m_flags, 6) ? group->m_targetSearchIndex : 0;
    for (int i = start; i < s_targets.m_count; i++) {
        BaseWorld *world[1] = {m_mainAI->m_worldPlayer->m_world};
        if (i > start && world[0]->getTime() - time >= world[0]->getAITimeLeft()) {
            group->m_flags |= 0x40;
            group->m_targetSearchIndex = i;
            return NULL;
        }
        TribeTargetEntry *entry = &s_targets.m_entries[s_targets.m_order[i]];
        RGE_Static_Object *target = g_game->world.get()->getObject(entry->m_id);
        if (target == NULL)
            continue;
        group->m_path.m_pointCount = 0;
        if (canReach(leader, target, leader->getPositionVector(), target->getPositionVector(), range, NULL, -1, -1,
                     s_targets.m_areaCount, s_targets.m_areas, &group->m_path)
            == 1) {
            *kind = s_targets.m_entries[s_targets.m_order[i]].m_sameZone;
            *byTransport = 0;
            group->m_flags &= ~0x40;
            group->m_targetSearchIndex = 0;
            m_knownObjects[s_targets.m_entries[s_targets.m_order[i]].m_entry].unk_0x18++;
            return &m_knownObjects[s_targets.m_entries[s_targets.m_order[i]].m_entry];
        }
        group->m_path.m_pointCount = 0;
        int targetKind = s_targets.m_entries[s_targets.m_order[i]].m_sameZone;
        if (transport == 1
            && (targetKind == 0 || (targetKind == 1 && m_mainAI->m_tacticalAI.getStrategicNumber(241) == 0))) {
            TilePoint tile;
            tile.m_x = (int)target->m_x;
            tile.m_y = (int)target->m_y;
            tile.m_z = (int)target->m_z;
            UnitPath path;
            if (leader->canGridPathToTile(tile, range, target->m_id, NULL, -1, -1, &path) == 1) {
                *kind = s_targets.m_entries[s_targets.m_order[i]].m_sameZone;
                *byTransport = 1;
                float shoreX;
                float shoreY;
                if (*kind != 0 && leader->findWaterPointOnPath(&shoreX, &shoreY, &path) == 0
                    && canReach(leader, target, leader->getPositionVector(), target->getPositionVector(), range,
                                NULL, -1, -1, 0, NULL, &group->m_path)
                           != 0)
                    *byTransport = 0;
                group->m_flags &= ~0x40;
                group->m_targetSearchIndex = 0;
                m_knownObjects[s_targets.m_entries[s_targets.m_order[i]].m_entry].unk_0x18++;
                return &m_knownObjects[s_targets.m_entries[s_targets.m_order[i]].m_entry];
            }
        }
        ManagedArray<int> walls;
        if (s_targets.m_entries[s_targets.m_order[i]].m_sameZone == 1
            && leader->canGridPathToObject(target->m_id, range, 0, target->m_owner->m_index, 27, &walls) == 1) {
            group->m_targetCount = 0;
            for (int j = 0; j < walls.m_count; j++) {
                RGE_Static_Object *wall = m_mainAI->getObject(walls[j]);
                if (wall != NULL) {
                    seeObjectById(wall->m_id);
                    group->addTarget(wall->m_id);
                }
            }
            group->addTarget(target->m_id);
            *kind = s_targets.m_entries[s_targets.m_order[i]].m_sameZone;
            *byTransport = 0;
            group->m_flags &= ~0x40;
            group->m_targetSearchIndex = 0;
            return findEntry(group->getTarget(0));
        }
    }
    group->m_flags &= ~0x40;
    group->m_targetSearchIndex = 0;
    return NULL;
}

// 0x513f20
// The entries filled with a blank one through std::fill_n with an unsigned
// count (a counted loop from the constructor's returned `this`,
// as the executable has it; an index loop over a named blank became a copy
// into the first and rep movsd along the rest, 0.529).
void TribeTargetList::clear()
{
    m_minDanger = FLT_MAX;
    m_minKillTime = FLT_MAX;
    m_minDistance = FLT_MAX;
    m_maxDanger = -1.0f;
    m_maxKillTime = -1.0f;
    m_maxDistance = -1.0f;
    std::fill_n(m_entries, 1024u, TribeTargetEntry());
    m_count = 0;
    m_areaCount = 0;
}

// 0x513fa0
int TribeTargetList::growAreas(int size)
{
    if (size > 0 && m_areaCapacity < size) {
        TerrainArea *areas = new TerrainArea[size];
        if (areas != NULL) {
            int i = 0;
            if (m_areas != NULL) {
                for (; i < size; i++) {
                    if (i >= m_areaCount)
                        break;
                    areas[i] = m_areas[i];
                }
                delete[] m_areas;
            }
            m_areaCapacity = size;
            m_areas = areas;
            return 1;
        }
    }
    return 0;
}

// 0x514040
// Exact: the taken bits cleared by a byte
// loop, which this compiler turns into the executable's eight inline
// 16-byte stores (lever er; `= {}`, memset, loops of one or four int
// stores call memset or fall).
void TribeTargetList::sortTargets(TribeInformationAIModule *informationAI, int unused)
{
    // The entries already placed, a bit each.
    unsigned int taken[32];
    for (unsigned int i = 0; i < sizeof(taken); i++)
        ((unsigned char *)taken)[i] = 0;
    int sorted = 0;
    // First the targets to take first (a score of 100 or more), the best score first.
    while (sorted < m_count) {
        int best = -1;
        float bestScore = 0.0f;
        for (int i = 0; i < m_count; i++) {
            if ((taken[i / 32] & (1 << (i & 31))) == 0 && !(100.0f > m_entries[i].m_score)
                && (m_entries[i].m_score > bestScore || best == -1)) {
                best = i;
                bestScore = m_entries[i].m_score;
            }
        }
        if (best == -1)
            break;
        m_order[sorted] = best;
        taken[best / 32] |= 1 << (best & 31);
        sorted++;
    }
    // Then in the zone, not a wall, worth something, the best score first.
    while (sorted < m_count) {
        int best = -1;
        float bestScore = 0.0f;
        for (int i = 0; i < m_count; i++) {
            if ((taken[i / 32] & (1 << (i & 31))) == 0 && m_entries[i].m_sameZone != 0 && m_entries[i].m_isWall != 1 && m_entries[i].m_worth != 0
                && (m_entries[i].m_score > bestScore || best == -1)) {
                best = i;
                bestScore = m_entries[i].m_score;
            }
        }
        if (best == -1)
            break;
        m_order[sorted] = best;
        taken[best / 32] |= 1 << (best & 31);
        sorted++;
    }
    // Then in the zone, not a wall, worth nothing, the best score first.
    while (sorted < m_count) {
        int best = -1;
        float bestScore = 0.0f;
        for (int i = 0; i < m_count; i++) {
            if ((taken[i / 32] & (1 << (i & 31))) == 0 && m_entries[i].m_sameZone != 0 && m_entries[i].m_isWall != 1 && m_entries[i].m_worth != 1
                && (m_entries[i].m_score > bestScore || best == -1)) {
                best = i;
                bestScore = m_entries[i].m_score;
            }
        }
        if (best == -1)
            break;
        m_order[sorted] = best;
        taken[best / 32] |= 1 << (best & 31);
        sorted++;
    }
    // Then in the zone, walls worth something, the best score first.
    while (sorted < m_count) {
        int best = -1;
        float bestScore = 0.0f;
        for (int i = 0; i < m_count; i++) {
            if ((taken[i / 32] & (1 << (i & 31))) == 0 && m_entries[i].m_sameZone != 0 && m_entries[i].m_isWall != 0 && m_entries[i].m_worth != 0
                && (m_entries[i].m_score > bestScore || best == -1)) {
                best = i;
                bestScore = m_entries[i].m_score;
            }
        }
        if (best == -1)
            break;
        m_order[sorted] = best;
        taken[best / 32] |= 1 << (best & 31);
        sorted++;
    }
    // Then out of the zone, not a wall, worth something, the best score first.
    while (sorted < m_count) {
        int best = -1;
        float bestScore = 0.0f;
        for (int i = 0; i < m_count; i++) {
            if ((taken[i / 32] & (1 << (i & 31))) == 0 && m_entries[i].m_sameZone != 1 && m_entries[i].m_isWall != 1 && m_entries[i].m_worth != 0
                && (m_entries[i].m_score > bestScore || best == -1)) {
                best = i;
                bestScore = m_entries[i].m_score;
            }
        }
        if (best == -1)
            break;
        m_order[sorted] = best;
        taken[best / 32] |= 1 << (best & 31);
        sorted++;
    }
    // Then out of the zone, not a wall, worth nothing, the best score first.
    while (sorted < m_count) {
        int best = -1;
        float bestScore = 0.0f;
        for (int i = 0; i < m_count; i++) {
            if ((taken[i / 32] & (1 << (i & 31))) == 0 && m_entries[i].m_sameZone != 1 && m_entries[i].m_isWall != 1 && m_entries[i].m_worth != 1
                && (m_entries[i].m_score > bestScore || best == -1)) {
                best = i;
                bestScore = m_entries[i].m_score;
            }
        }
        if (best == -1)
            break;
        m_order[sorted] = best;
        taken[best / 32] |= 1 << (best & 31);
        sorted++;
    }
    // Then out of the zone, walls worth something, the best score first.
    while (sorted < m_count) {
        int best = -1;
        float bestScore = 0.0f;
        for (int i = 0; i < m_count; i++) {
            if ((taken[i / 32] & (1 << (i & 31))) == 0 && m_entries[i].m_sameZone != 1 && m_entries[i].m_isWall != 0 && m_entries[i].m_worth != 0
                && (m_entries[i].m_score > bestScore || best == -1)) {
                best = i;
                bestScore = m_entries[i].m_score;
            }
        }
        if (best == -1)
            break;
        m_order[sorted] = best;
        taken[best / 32] |= 1 << (best & 31);
        sorted++;
    }
}

// 0x5146b0
bool TribeInformationAIModule::isCovered(int id)
{
    RGE_Static_Object *object = m_mainAI->m_worldPlayer->m_world->getObject(id);
    if (object != NULL) {
        for (int i = 0; i < m_intruderBuildings.m_count; i++) {
            int otherId = m_intruderBuildings[i];
            if (otherId == id)
                continue;
            RGE_Static_Object *other = m_mainAI->m_worldPlayer->m_world->getObject(otherId);
            if (other != NULL && other->m_state == 2) {
                float distance = other->distance_to(object);
                if (other->getMaxRange() + 1.0f > distance)
                    return true;
            }
        }
        for (int i = 0; i < m_intruderUnits.m_count; i++) {
            int otherId = m_intruderUnits[i];
            if (otherId == id)
                continue;
            RGE_Static_Object *other = m_mainAI->m_worldPlayer->m_world->getObject(otherId);
            if (other != NULL && other->m_state == 2) {
                short otherClass = other->m_master->m_objectClass;
                if (otherClass != 4 && otherClass != 19 && otherClass != 54 && otherClass != 51) {
                    float distance = other->distance_to(object);
                    float range = other->getMaxRange();
                    float reach = 6.0f > range ? 6.0f : range;
                    if (reach + 1.0f > distance)
                        return true;
                }
            }
        }
    }
    return false;
}

// 0x514850
void TribeInformationAIModule::findIntruders()
{
    m_intruderBuildings.m_count = 0;
    m_intruderUnits.m_count = 0;
    m_intruderCivilians.m_count = 0;
    m_intruderBoars.m_count = 0;
    if (m_mainAI->findObject(-1, 109, -1, -1, -1, -1, -1, -1, -1, -1) != NULL) {
        for (int i = 0; i < m_knownObjectRoom; i++) {
            if (m_knownObjects[i].m_id == -1)
                continue;
            RGE_Static_Object *object = m_mainAI->m_worldPlayer->m_world->getObject(m_knownObjects[i].m_id);
            if (object != NULL)
                noteIntruder(object);
        }
    }
    m_nextIntruderCheck += 15000;
}

// A place added to a sum, the place read through a reference (inline): the
// place returned by value stays a temporary, without a stack cookie.
static __forceinline void addPlace(Vector3 *sum, const Vector3 &place)
{
    sum->x += place.x;
    sum->y += place.y;
    sum->z += place.z;
}

// 0x514920
// The place is added through addPlace, which leaves the frame without the
// cookie a named copy brings (lever j: 0.982, 0.836 with the copy).
int TribeInformationAIModule::describeGroup(int *members, int count, int *onLand, int *zone, Vector3 *centre,
                                            int *allMonks, int *monk, int *hasPetard, int *hasSiege)
{
    centre->x = 0.0f;
    centre->y = 0.0f;
    centre->z = 0.0f;
    *allMonks = 1;
    for (int i = 0; i < count; i++) {
        RGE_Static_Object *object = m_mainAI->getObject(members[i]);
        if (object == NULL)
            return 0;
        int objectZone = (unsigned short)object->getOwnZone();
        int boat = isBoat(object);
        if (i == 0) {
            *zone = objectZone;
            *onLand = boat == 0;
        } else {
            if (objectZone != *zone)
                return 0;
            if (boat == 1) {
                if (*onLand == 1)
                    return 0;
            } else if (boat == 0) {
                if (*onLand == 0)
                    return 0;
            }
        }
        addPlace(centre, object->getPositionVector());
        if (object->m_master->m_objectClass == 18 && *monk == -1)
            *monk = object->m_id;
        if (object->m_master->m_objectClass != 18)
            *allMonks = 0;
        if (object->m_master->m_id == 440)
            *hasPetard = 1;
        short master = object->m_master->m_id;
        if ((master == 35 || master == 422 || master == 548) && object->getCarriedCount() > 0)
            *hasSiege = 1;
    }
    centre->x /= (float)count;
    centre->y /= (float)count;
    centre->z /= (float)count;
    return 1;
}
