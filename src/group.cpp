// group.cpp: see group.h. Written: the group's constructor and its lists'
// constructors, a unit added and taken out (0x7d7f50, 0x7e4650) with the
// room, the formation categories and the lists of units by category they
// need, its formation chosen from its units' (0x7d90a0), the groups it may
// merge with (0x7e4600, 0x7e8cd0), the orders the commands give it (an
// attack 0x7dab30, an order at a target 0x7dad40, a move 0x7db2a0, its
// units sent each on its own 0x7daee0 with its leader 0x7dd350) with what
// they need (the units sent first, the transports regrouped, the stance,
// the formation set and cleared), and its formation (BFormation): made,
// deleted and grown, built for a formation (0x7eb740) as its units stand
// (0x7dc890) or as a line or a column (0x7dbdb0, with its lines and the
// cutting of a category into lines), and put about the group along the
// places it passed (0x7e9670, 0x7e9ae0, 0x7dd480), in the order of their
// addresses; in front of them, the units of an order cut into groups
// (UnitGrouping, command.h: the tactical AI's grouping, 0x7d5d50, and its
// lists), and the units given their places (0x7d85f0, 0x7d87c0, with
// the nearest unit 0x7da360); the save of a group (slot 38) and of its
// parts, and their loads (slot 39 and the old load);
// everything else is not (the box and the other shapes).

#include "group.h"

#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <array>

#include "Decomp/Placeholders.h"
#include "temporaryaddress.h"
#include "x87.h"
#include "command.h"
#include "game/ai/managedarray.h"
#include "game/ai/taitacmd.h"
#include "game/ai/unitaimodule.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/world/worldplayer.h"
#include "game/world/worldplayerbase.h"
#include "engine/core/log.h"
#include "engine/localization/localizationmanager.h"
#include "engine/strings/strings.h"
#include "actn_obj.h"
#include "m_s_obj.h"
#include "engine/serialize/stream.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }
#include "map.h"
#include "move_obj.h"
#include "obstructionmanager.h"
#include "scrollspeedscale.h"
#include "tmasterobject.h"
#include "stat_obj.h"
#include "t_b_obj.h"

// How far a unit of a loose formation (+0xcc at 0) may be from its place
// (static_init_519, 0x425aa0: 5 times 3).
// The address of a temporary (a unit's place passed to findShortPath):
// the compiler guards a temporary's address with no stack cookie, as it
// does a local's.
template <class T>
static inline T *addressOf(const T &value)
{
    return const_cast<T *>(&value);
}

// A bit of a group's flags (+0xfc) by its number: the executable shifts
// the word and tests its low bit, which an inline taking the number gives
// (a test of the bit's mask in place does not).
static inline bool groupFlag(unsigned int flags, int bit)
{
    return (flags >> bit & 1) != 0;
}

// 0x425a10 (static initialiser 516)
// A scale of the scroll speed (0xaf5ac8), which nothing here reads: the
// scale's functions lie in this code's unit (0x7d4920), so most likely the
// original header's static (scrollspeedscale.h).
static ScrollSpeedScale s_scrollSpeed;

// 0x425a20 (static initialiser 518)
// The units of the last order cut into groups (command.h).
UnitGrouping g_unitGrouping;

// 0x425aa0 (static initialiser 519)
static float g_formationLooseDistance = 5.0f * 3.0f;

// The transport ships of a group regroupTransports takes out and adds
// again (0xafbc58, and their number 0xafbe88).
static int s_transports[140];
static int s_transportCount;

// The point a path gives as its last with fewer than two (0xafd184, path.cpp's
// data): (0, 0, 0).
static Vector3 s_noEnd;

// How many places of each master a category's lines have had
// (createColumnLine; 0xafc398).
static int s_placedOfType[50];

// The units already given a place by assignUnitsFromLine (0xafc460) and
// by assignUnits (0xafc578): 70 each, as many as a group holds.
static int s_takenFromLine[70];
static int s_takenUnits[70];
// The units in the middle of a group (movePositionToFrontUsingCentroid; 0xafcb48).
static int s_middleUnits[70];

// context.cpp's name, for the sync log (placeAttackersAroundGroup).
static const char s_contextFile[] =
    "c:\\users\\jakes_workstation\\documents\\projects\\age_of_empires_2_de\\phoenix\\age2hd_archive_5.7_"
    "with_hotfix\\aoc\\source\\context.cpp";

// The two objects a unit's path to its place about a target leaves out:
// the unit and the target (0xafce90).
static int s_pathIgnored[2];

// 0x425a40 (static initialiser 517)
// The places about the object a group attacks (0xaf62e0, 512 of
// them; 0xaf5ad8 their number): a ring about its edges (buildRing), x and the
// third word set (the height left as it was).
static Vector3 s_ring[512];
int g_ringCount;
// The objects a ring's places may stand on (placeAttackers: the units, the
// target and a gate's two halves; 0xafb600, 255 of them).
static int s_ringIgnored[255];
// The units of sortByDistance (0xafbe90, and their number 0xafbe8c), and
// the copy of them it takes from (0xafcc60).
static int s_sortedUnits[70];
static int s_sortedCount;
static int s_unitsToSort[70];

// The group's debug drawing (0xafba20; nothing sets it): its way drawn
// into the obstruction manager's debug lines by the update.
static int s_debugDraw;
// The group whose debug lines are drawn (0xaad430), -1 for any.
static int s_debugGroup = -1;
// The units of the group being updated (copyUnitIds; 0xafba24 their
// number, 0xafba28 their ids): the searches for what stands in a unit's way leave
// them out.
static int s_unitCount;
static int s_unitIds[70];
// The unit the update is working on (0xab1b24, -1 for none; written, never
// read).
static int g_updatingUnitId = -1;
// Palette entries (src/Decomp/Data.cpp): the debug lines' colours; and the
// colour of a bar's edges (view.cpp), the group's paths'.
extern unsigned char g_paletteLightGray;
extern unsigned char g_paletteRed;
extern unsigned char g_paletteGreen;
extern unsigned char g_paletteYellow;
extern unsigned char g_shadowColor;

// The units of an order cut into groups (UnitGrouping, command.h): its
// functions lie at 0x7d4a80 to 0x7d6fa0, in front of this file's.

// How near in speed two units (or groups, game/baseworld.cpp's merging)
// must be to be grouped for a player that breaks its formations by speed
// (0xab1b20; defined here, the first file that needed its value).
float g_groupSpeedTolerance = 0.2f;

// The linker's one copy of identical code (0x543fc0, Vector3's
// constructor) is what the group's constructor calls.
BAttackPlan::BAttackPlan()
{
    m_count = 0;
    m_room = 0;
    m_places = 0;
}

// The linker's one copy of identical code (0x452310).
void BAttackPlan::clear()
{
    m_count = 0;
}

// 0x7d49a0
UnitGrouping::UnitGrouping()
{
    clear();
}

// 0x7d49b0
BAttackPlan::~BAttackPlan()
{
    if (m_places != NULL) {
        delete[] m_places;
        m_places = NULL;
    }
    m_room = 0;
    m_count = 0;
}

// 0x7d49e0
UnitGrouping::~UnitGrouping()
{
    clear();
}

// 0x7d49f0
int BAttackPlan::add(int unitId, int targetId, int unk8, int unk24, const Vector3 *position, const Vector3 *offset)
{
    if (m_count >= m_room) {
        if (m_room == 0 && resize(5) == 0)
            return 0;
        if (resize(m_room * 2) == 0)
            return 0;
    }
    Vector3 placeOffset = *offset;
    Vector3 placePosition = *position;
    BAttackPlace &place = m_places[m_count];
    place.m_offset = placeOffset;
    place.m_position = placePosition;
    place.m_unitId = unitId;
    place.m_targetId = targetId;
    place.unk_0x8 = unk8;
    place.unk_0x24 = unk24;
    m_count++;
    return 1;
}

// 0x7d4a80
int UnitGrouping::addGroup(int *units, int count)
{
    if (m_groupCount < 60 && count <= 60) {
        for (int i = 0; i < count; i++)
            m_groups[m_groupCount][i] = units[i];
        m_groupSizes[m_groupCount] = count;
        m_groupCount++;
        return 1;
    }
    return 0;
}

// 0x7d4af0
int UnitGrouping::addAlone(int unit)
{
    if (m_aloneCount >= 60)
        return 0;
    m_alone[m_aloneCount] = unit;
    m_aloneCount++;
    return 1;
}

// 0x7d4b20
// 0.957 (the range's floor as std::max, lever
// o): the places, tests and calls follow the executable's in order; the
// ring's count is a global with external linkage, as there, so its first store
// of 0 is kept (0.902 while it was static and the store dropped); the frame
// and the ring's indexing differ (layout only).
// The places along the edges of a box (two corners, the height not read)
// about an object, a spacing apart and a range out (none below 0): along
// the first edge from the first corner, then up the second, back along the
// third and down the fourth, 512 at most; turned by a matrix and moved by
// an offset when asked; then those a unit (NULL for none) cannot stand on
// (slot 77, a list of objects ignored) taken out.
static void buildRing(const Vector3 *low, const Vector3 *high, float spacing, float range,
                      RGE_Static_Object *unit, int *ignored, int ignoredCount, BMatrix *matrix, Vector3 offset,
                      int transform)
{
    float half = spacing / 2.0f;
    g_ringCount = 0;
    float margin = (std::max)(range, 0.0f);
    s_ring[0].x = low->x - half - margin;
    s_ring[0].z = low->z - half - margin;
    int count = 1;
    do {
        s_ring[count].x = s_ring[count - 1].x + spacing;
        s_ring[count].z = low->z - half - margin;
        count++;
        if (s_ring[count - 1].x + half > high->x + margin)
            break;
    } while (count < 512);
    if (count < 512) {
        do {
            s_ring[count].x = high->x + half + margin;
            s_ring[count].z = s_ring[count - 1].z + spacing;
            count++;
            if (s_ring[count - 1].z + half + margin > high->z + margin)
                break;
        } while (count < 512);
        if (count < 512) {
            do {
                s_ring[count].x = s_ring[count - 1].x - spacing;
                s_ring[count].z = high->z + half + margin;
                count++;
                if (s_ring[count - 1].x - half < low->x - margin)
                    break;
            } while (count < 512);
            if (count < 512) {
                do {
                    if (s_ring[count - 1].z - half - spacing < low->z - margin)
                        break;
                    s_ring[count].z = s_ring[count - 1].z - spacing;
                    s_ring[count].x = low->x - half - margin;
                    count++;
                } while (count < 512);
            }
        }
    }
    g_ringCount = count;
    if (transform == 1) {
        for (int i = 0; i < g_ringCount; i++) {
            s_ring[i] = matrix->transform(s_ring[i]);
            s_ring[i].x = offset.x + s_ring[i].x;
            s_ring[i].y = offset.y + s_ring[i].y;
            s_ring[i].z = s_ring[i].z + offset.z;
        }
    }
    if (unit != NULL) {
        int i = 0;
        while (i < g_ringCount) {
            if (unit->canStandAt(s_ring[i].x, s_ring[i].z, ignored, ignoredCount) == 0) {
                for (int j = i + 1; j < g_ringCount; j++)
                    s_ring[j - 1] = s_ring[j];
                g_ringCount--;
            } else {
                i++;
            }
        }
    }
}

// 0x7d4e10
// The index of the ring's place nearest a point, -1 for none.
static int nearestRingPlace(const Vector3 *point)
{
    float best = FLT_MAX;
    int index = -1;
    for (int i = 0; i < g_ringCount; i++) {
        Vector3 toPlace = *point - s_ring[i];
        float distance = toPlace.length();
        if (distance < best) {
            best = distance;
            index = i;
        }
    }
    return index;
}

// 0x7d4ef0
int BAttackPlan::hasObject(int id)
{
    for (int i = 0; i < m_count; i++) {
        if (m_places[i].m_unitId == id || m_places[i].m_targetId == id)
            return 1;
    }
    return 0;
}

// 0x7d4f30
// 0.944, the placed count and the sorted count held in
// one-element arrays (lever ag).
// As placeAttackers, about a group in formation: its box (its formation's
// width, +0x14, across and depth, +0x18, back, its spacing apart, about its
// place's origin) turned as the group faces (from (1, 0, 0), or (-1, 0, 0)
// for a formation facing back) and put at its place; the place where the
// group comes from is not turned or moved into that box, and its walk back
// along the path has no stop for a path that does not move it
// (TODO(decomp): as the executable has it). The places' objects are the
// target group's number.
// The target's formation read from it at
// each use (lever m): the calls, their arguments, the tests and the stores are the
// executable's in order; the frame differs (slots, and the order the
// box's bounds are worked out in registers). Layout only.
void GroupAttackPlanner::placeAttackersAroundGroup(BUnitGroup *group, BUnitGroup *target, BAttackPlan *places,
                                            UnitPath *path, float range)
{
    places->clear();
    if (group == NULL || target == NULL || group->m_formation == NULL || target->m_formation == NULL ||
        group == target)
        return;
    RGE_Static_Object *first = g_game->world->getObject(group->m_units[0]);
    float spacing = target->m_desiredSpacing;
    Vector3 low(spacing / 2.0f - (float)target->m_formation->m_depth * spacing, 0.0f,
                (-(float)target->m_formation->m_width / 2.0f) * spacing);
    Vector3 high(spacing / 2.0f, 0.0f, ((float)target->m_formation->m_width / 2.0f) * spacing);

    // Where the group comes from.
    Vector3 from;
    if (path == NULL) {
        from = *reinterpret_cast<Vector3 *>(group->getPosition());
    } else {
        int last = path->m_pointCount;
        Vector3 *points = static_cast<Vector3 *>(path->m_points);
        from = points[last - 1];
        while (from.x >= low.x && from.x <= high.x && from.z >= low.z && from.z <= high.z) {
            if (points[last - 1].x > points[last - 2].x)
                from.x -= 1.0f;
            else if (points[last - 2].x > points[last - 1].x)
                from.x += 1.0f;
            if (points[last - 1].z > points[last - 2].z)
                from.z -= 1.0f;
            else if (points[last - 2].z > points[last - 1].z)
                from.z += 1.0f;
        }
    }

    // The objects the places may stand on: both groups' units.
    const unsigned char *source = reinterpret_cast<const unsigned char *>(group->m_units);
    unsigned char *copy = reinterpret_cast<unsigned char *>(s_ringIgnored);
    for (unsigned int i = 0; i < (unsigned int)(group->m_unitCount * 4); i++)
        copy[i] = source[i];
    for (int i = 0; i < target->m_unitCount; i++)
        s_ringIgnored[group->m_unitCount + i] = target->m_units[i];

    // The box turned as the target group faces.
    static Vector3 s_ahead(1.0f, 0.0f, 0.0f);
    s_ahead.x = 1.0f;
    if (target->m_formation->m_reversed != 0)
        s_ahead.x = -1.0f;
    static Vector3 s_up(0.0f, 1.0f, 0.0f);
    float angle = target->calculateYawAngle(s_ahead, *target->getForward(), FLT_MAX, 0, s_contextFile, 1519);
    BMatrix rotation;
    rotation.setRotation(angle, s_up);
    int targetCount = target->m_unitCount;
    float groupSpacing = group->m_desiredSpacing;
    int groupCount = group->m_unitCount;
    buildRing(&low, &high, groupSpacing, range, first, s_ringIgnored, groupCount + targetCount, &rotation,
              *reinterpret_cast<Vector3 *>(target->getPosition()), 1);
    int index = nearestRingPlace(&from);
    index -= group->m_unitCount / 2;
    if (index < 0)
        index += g_ringCount;

    int *ids = group->m_units;
    int placed[1];
    for (placed[0] = 0; placed[0] < group->m_unitCount; placed[0]++) {
        if (placed[0] >= g_ringCount)
            break;
        places->add(-1, target->m_number, 0, 0, &s_ring[index],
                    addressOf(s_ring[index] - *reinterpret_cast<Vector3 *>(target->getPosition())));
        index++;
        if (index >= g_ringCount)
            index = 0;
    }
    BAttackPlace *list = places->m_places;
    group->sortByDistance(ids, group->m_unitCount);
    int sortedCount[1] = {s_sortedCount};
    for (int i = 0; i < sortedCount[0]; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(s_sortedUnits[i]);
        if (unit == NULL)
            continue;
        int best = -1;
        float bestDistance = FLT_MAX;
        for (int j = 0; j < placed[0]; j++) {
            if (list[j].m_unitId != -1)
                continue;
            Vector3 toPlace = unit->getPositionVector() - list[j].m_position;
            toPlace.y = 0.0f;
            if (toPlace.length() < bestDistance) {
                best = j;
                bestDistance = toPlace.length();
            }
        }
        if (best > -1 && best < places->m_count)
            list[best].m_unitId = unit->m_id;
    }

    // The units left over.
    if (placed[0] < group->m_unitCount) {
        for (int i = 0; i < group->m_unitCount; i++) {
            if (places->hasObject(ids[i]) == 1)
                continue;
            Vector3 none(0.0f, 0.0f, 0.0f);
            places->add(ids[i], target->m_number, 0, 0, reinterpret_cast<Vector3 *>(target->getPosition()), &none);
        }
    }
}

// 0x7d5620
// The units are given the places of a ring about the target's edges
// (buildRing, the group's spacing apart and the range out, those the first
// unit can stand on), from the one nearest where the group comes from (the
// group's place for the whole group without a path, else from its path's
// end back along its last stretch to the target's edges; the units' mean
// place for some) less half the units, each place to the nearest unit
// (sortByDistance) that has none yet; units left over (or all when the
// ratio placed, always 0, is not below 0.75) are given the target's place.
// The executable expands memcpy_s in place (the SDK's inline one); this
// compiler calls it.
void GroupAttackPlanner::placeAttackers(BUnitGroup *group, int *ids, int count, RGE_Static_Object *target,
                                 BAttackPlan *places, UnitPath *path, float range)
{
    RGE_Static_Object *first;
    if (group == NULL || ids == NULL || count <= 0 || target == NULL ||
        (first = g_game->world->getObject(ids[0])) == NULL)
        return;
    float ratio = 0.0f / (float)count;
    places->clear();

    // The target's box, a gate's (class 39) made larger by 1 across.
    RGE_Master_Static_Object *master = target->m_master;
    Vector3 low(target->m_x - master->m_radiusX, 0.0f, target->m_y - master->m_radiusY);
    Vector3 high(target->m_x + master->m_radiusX, 0.0f, target->m_y + master->m_radiusY);
    if (master->m_objectClass == 39) {
        if (master->m_radiusX == 0.5f) {
            low.z -= 1.0f;
            high.z += 1.0f;
        } else if (master->m_radiusY == 0.5f) {
            low.x -= 1.0f;
            high.x += 1.0f;
        } else {
            low.x -= 1.0f;
            high.x += 1.0f;
            low.z -= 1.0f;
            high.z += 1.0f;
        }
    }

    // Where the group comes from.
    Vector3 from(0.0f, 0.0f, 0.0f);
    if (count == group->m_unitCount) {
        if (path == NULL) {
            from = *reinterpret_cast<Vector3 *>(group->getPosition());
        } else {
            int last = path->m_pointCount;
            Vector3 *points = static_cast<Vector3 *>(path->m_points);
            from = points[last - 1];
            while (from.x >= low.x && from.x <= high.x && from.z >= low.z && from.z <= high.z) {
                int same = 0;
                if (points[last - 1].x > points[last - 2].x)
                    from.x -= 1.0f;
                else if (points[last - 2].x > points[last - 1].x)
                    from.x += 1.0f;
                else
                    same = 1;
                if (points[last - 1].z > points[last - 2].z)
                    from.z -= 1.0f;
                else if (points[last - 2].z > points[last - 1].z)
                    from.z += 1.0f;
                else
                    same++;
                if (same == 2)
                    break;
            }
        }
    } else {
        int found = 0;
        for (int i = 0; i < count; i++) {
            RGE_Static_Object *unit = g_game->world->getObject(ids[i]);
            if (unit != NULL) {
                from += unit->getPositionVector();
                found++;
            }
        }
        float units = (float)found;
        from.x /= units;
        from.y = 0.0f / units;
        from.z /= units;
    }

    // The objects the places may stand on.
    memcpy_s(s_ringIgnored, sizeof(s_ringIgnored), ids, count * 4);
    s_ringIgnored[count] = target->m_id;
    int ignoredCount = count + 1;
    if (target->m_master->m_objectClass == 39) {
        if (target->getAnnexId(0) != -1)
            s_ringIgnored[ignoredCount++] = target->getAnnexId(0);
        if (target->getAnnexId(1) != -1)
            s_ringIgnored[ignoredCount++] = target->getAnnexId(1);
    }
    BMatrix rotation;
    rotation.setIdentity();
    buildRing(&low, &high, group->m_desiredSpacing, range, first, s_ringIgnored, ignoredCount, &rotation,
              Vector3(), 0);
    int start = nearestRingPlace(&from) - count / 2;
    if (start < 0)
        start += g_ringCount;

    int placed = 0;
    if (ratio < 0.75f) {
        int index = start;
        if (index < 0)
            index = 0;
        for (; placed < count; placed++) {
            if (placed >= g_ringCount)
                break;
            places->add(-1, target->m_id, 0, 0, &s_ring[index], addressOf(s_ring[index] - target->getPositionVector()));
            index++;
            if (index >= g_ringCount)
                index = 0;
        }
        BAttackPlace *list = places->m_places;
        group->sortByDistance(ids, count);
        int sortedCount = s_sortedCount;
        for (int i = 0; i < sortedCount; i++) {
            RGE_Static_Object *unit = g_game->world->getObject(s_sortedUnits[i]);
            if (unit == NULL)
                continue;
            int best = -1;
            float bestDistance = FLT_MAX;
            for (int j = 0; j < placed; j++) {
                if (list[j].m_unitId != -1)
                    continue;
                Vector3 toPlace = unit->getPositionVector() - list[j].m_position;
                toPlace.y = 0.0f;
                if (toPlace.length() < bestDistance) {
                    best = j;
                    bestDistance = toPlace.length();
                }
            }
            if (best > -1 && best < places->m_count)
                list[best].m_unitId = unit->m_id;
        }
    }

    // The units left over.
    if (placed < count) {
        for (int i = 0; i < count; i++) {
            if (places->hasObject(ids[i]) == 1)
                continue;
            Vector3 none(0.0f, 0.0f, 0.0f);
            places->add(ids[i], target->m_id, 0, 0, addressOf(target->getPositionVector()), &none);
        }
    }
}

// 0x7d5cd0
int *UnitGrouping::getGroup(int group)
{
    if (group >= 0 && group < m_groupCount)
        return m_groups[group];
    return NULL;
}

// 0x7d5d00
int UnitGrouping::getGroupSize(int group)
{
    if (group >= 0 && group < m_groupCount)
        return m_groupSizes[group];
    return 0;
}

// 0x7d5d30
// (Still under its placeholder name: its callers are the command files.)
int UnitGrouping::getAloneUnit(int index)
{
    if (index >= 0 && index < m_aloneCount)
        return m_alone[index];
    return -1;
}

// 0x7d5d50
// 0.958: the executable calls ManagedArray<int>::operator[] out of line
// (0x4d87d0) where this build expands it (layout only).
void UnitGrouping::groupUnits(ManagedArray<int> *units, int count, float range, bool fastOnly,
                             TribeTacticalAIModule *ai)
{
    clear();
    if (units->m_count <= 0)
        return;
    RGE_Static_Object *first = g_game->world->getObject((*units)[0]);
    if (first == NULL || first->m_owner == NULL)
        return;
    m_player = first->m_owner->m_index;
    int left = 0;
    int ids[60];
    for (int i = 0; i < units->m_count; i++) {
        if (i >= 60)
            break;
        RGE_Static_Object *unit = g_game->world->getObject((*units)[i]);
        int id;
        if (unit == NULL)
            id = -1;
        else if (fastOnly == 1 && !ai->isFastUnit(unit))
            id = -1;
        else {
            id = (*units)[i];
            left++;
        }
        ids[i] = id;
    }
    if (left <= 0)
        return;
    do {
        // The unit with the most others near it (on the ground, in its
        // zone) leads.
        int bestCount = 0;
        int bestIndex = -1;
        int bestId = -1;
        int bestZone = -1;
        for (int i = 0; i < units->m_count; i++) {
            if (i >= 60)
                break;
            if (ids[i] == -1)
                continue;
            RGE_Static_Object *unit = g_game->world->getObject(ids[i]);
            int nearby = 1;
            for (int j = 0; j < units->m_count; j++) {
                if (j >= 60)
                    break;
                if (ids[j] == -1 || ids[j] == unit->m_id)
                    continue;
                RGE_Static_Object *other = g_game->world->getObject(ids[j]);
                Vector3 offset = unit->getPositionVector() - other->getPositionVector();
                offset.y = 0.0f;
                if (offset.length() > range)
                    continue;
                if (unit->getZone((int)other->m_x, (int)other->m_y) == unit->getOwnZone())
                    nearby++;
            }
            if (nearby > bestCount) {
                bestIndex = i;
                bestId = unit->m_id;
                bestCount = nearby;
                bestZone = (unsigned short)unit->getOwnZone();
            }
        }
        if (bestId == -1)
            return;
        int group[60];
        group[0] = bestId;
        int size = 1;
        ids[bestIndex] = -1;
        RGE_Static_Object *leader = g_game->world->getObject(bestId);
        for (int j = 0; j < units->m_count; j++) {
            if (j >= 60)
                break;
            if (ids[j] == -1 || ids[j] == bestId)
                continue;
            RGE_Static_Object *other = g_game->world->getObject(ids[j]);
            Vector3 offset = leader->getPositionVector() - other->getPositionVector();
            offset.y = 0.0f;
            if (offset.length() > range)
                continue;
            if ((unsigned short)other->getOwnZone() == bestZone) {
                ids[j] = -1;
                group[size] = other->m_id;
                size++;
            }
        }
        addGroup(group, size);
        left -= size;
    } while (left > units->m_count - count && left > 0);
}

// 0x7d61e0
// The units of a player's order (60 at most; those that no longer exist
// left out) cut into groups. A unit of a group that keeps its own (+0xf4
// at 1) brings the whole group, and its other units are left out; a unit
// of another group brings the units of the list in it. Without automatic
// formations the rest are each alone. With them, villagers, trade and
// fishing units and the like (classes 4, 0x3a, 0x15, 0x35, 0x36, 0x3d) and
// the units already within their line of sight (no less than the player's
// least column distance) of the target, or of the place (x, y) without
// one, go alone, unless `anyDistance`; then again and again the unit with
// the most others of its kind (villager-like or not, the same trait 2,
// and with automatic formations broken by speed, near in speed) within
// the player's formation distance on the ground leads a group of those,
// or goes alone, until none is left.
// TODO(decomp): in the leader's loop a missing leader is replaced by the
// next unit found, as the executable does (the leader always exists).
void UnitGrouping::groupOrderedUnits(int *units, int count, RGE_Static_Object *target, float x, float y,
                                    int anyDistance)
{
    clear();
    if (units == NULL || count <= 0)
        return;
    RGE_Static_Object *first = g_game->world->getObject(units[0]);
    if (first == NULL)
        return;
    WorldPlayerBase *player = first->m_owner;
    if (player == NULL)
        return;
    m_player = player->m_index;
    int unitCount = Min(count, 60);
    int ids[60];
    int group[60];
    for (int i = 0; i < unitCount; i++)
        ids[i] = g_game->world->getObject(units[i]) == NULL ? -1 : units[i];
    for (int i = 0; i < unitCount; i++) {
        int id = ids[i];
        if (id == -1)
            continue;
        RGE_Static_Object *unit = g_game->world->getObject(id);
        if (unit == NULL || unit->m_unitGroupId == -1)
            continue;
        BUnitGroup *unitGroup = g_game->world->getUnitGroup(unit->m_unitGroupId);
        if (unitGroup == NULL)
            continue;
        if (unitGroup->m_isInFormation == 1) {
            addGroup(unitGroup->m_units, unitGroup->m_unitCount);
            for (int j = 0; j < unitCount; j++) {
                if (ids[j] == -1)
                    continue;
                RGE_Static_Object *other = g_game->world->getObject(ids[j]);
                if (other == NULL)
                    continue;
                BUnitGroup *otherGroup = g_game->world->getUnitGroup(other->m_unitGroupId);
                if (otherGroup != NULL && otherGroup->m_number == unitGroup->m_number)
                    ids[j] = -1;
            }
        } else {
            group[0] = id;
            int size = 1;
            ids[i] = -1;
            for (int j = 0; j < unitCount; j++) {
                int otherId = ids[j];
                if (otherId != -1 && unitGroup->hasUnit(otherId)) {
                    group[size] = otherId;
                    size++;
                    ids[j] = -1;
                }
            }
            if (size > 1)
                addGroup(group, size);
            else
                addAlone(group[0]);
        }
    }
    if (player->m_autoFormations == 0) {
        for (int i = 0; i < unitCount; i++) {
            if (ids[i] != -1)
                addAlone(ids[i]);
        }
        return;
    }
    for (int i = 0; i < unitCount; i++) {
        if (ids[i] == -1)
            continue;
        RGE_Static_Object *unit = g_game->world->getObject(ids[i]);
        if (unit == NULL
            || (unit->m_master->m_objectClass != 4 && unit->m_master->m_objectClass != 0x3a
                && unit->m_master->m_objectClass != 0x15 && unit->m_master->m_objectClass != 0x35
                && unit->m_master->m_objectClass != 0x36 && unit->m_master->m_objectClass != 0x3d)) {
            if (anyDistance != 0)
                continue;
            float range = unit->m_master->m_lineOfSight > (float)player->m_minColumnDistance
                              ? unit->m_master->m_lineOfSight
                              : (float)player->m_minColumnDistance;
            if (target != NULL) {
                if (!(unit->distance_squared_to(target) <= range * range))
                    continue;
            } else {
                if (x == -1.0f)
                    continue;
                unit->getPositionVector();
                float dx = (float)fabs(x - unit->m_x);
                float dy = (float)fabs(y - unit->m_y);
                dx -= unit->m_master->m_radiusX;
                dy -= unit->m_master->m_radiusY;
                float edgeX = 0.0f > dx ? 0.0f : dx;
                float edgeY = 0.0f > dy ? 0.0f : dy;
                if (!(edgeX * edgeX + edgeY * edgeY <= range * range))
                    continue;
            }
        }
        if (addAlone(unit->m_id) == 1)
            ids[i] = -1;
    }
    int remaining = 0;
    for (int i = 0; i < unitCount; i++) {
        if (ids[i] != -1)
            remaining++;
    }
    while (remaining > 0) {
        int bestIndex = -1;
        int bestId = -1;
        int bestCount = 0;
        for (int i = 0; i < unitCount; i++) {
            if (ids[i] == -1)
                continue;
            RGE_Static_Object *unit = g_game->world->getObject(ids[i]);
            if (unit == NULL)
                continue;
            int nearby = 1;
            for (int j = 0; j < unitCount; j++) {
                if (ids[j] == -1 || ids[j] == unit->m_id)
                    continue;
                RGE_Static_Object *other = g_game->world->getObject(ids[j]);
                if (other == NULL)
                    continue;
                short unitClass = unit->m_master->m_objectClass;
                if ((unitClass == 4 || unitClass == 0x3a || unitClass == 0x15 || unitClass == 0x3d)
                    && other->m_master->m_objectClass != 4 && other->m_master->m_objectClass != 0x3a
                    && other->m_master->m_objectClass != 0x15 && other->m_master->m_objectClass != 0x3d)
                    continue;
                if (unitClass != 4 && unitClass != 0x3a && unitClass != 0x15 && unitClass != 0x3d
                    && (other->m_master->m_objectClass == 4 || other->m_master->m_objectClass == 0x3a
                        || other->m_master->m_objectClass == 0x15 || other->m_master->m_objectClass == 0x3d))
                    continue;
                if (((other->m_master->m_traits ^ unit->m_master->m_traits) & 2) != 0)
                    continue;
                if (player->m_breakAutoFormationsBySpeed == 1) {
                    float difference = unit->getSpeed();
                    difference = (float)fabs(difference - other->getSpeed());
                    if (difference > g_groupSpeedTolerance)
                        continue;
                }
                Vector3 offset = unit->getPositionVector() - other->getPositionVector();
                offset.y = 0.0f;
                if (offset.length() > player->m_formationInfluenceDistance)
                    continue;
                nearby++;
            }
            if (nearby > bestCount) {
                bestIndex = i;
                bestId = unit->m_id;
                bestCount = nearby;
            }
        }
        if (bestId == -1)
            return;
        ids[bestIndex] = -1;
        group[0] = bestId;
        int size = 1;
        RGE_Static_Object *leader = g_game->world->getObject(bestId);
        for (int j = 0; j < unitCount; j++) {
            if (ids[j] == -1 || ids[j] == bestId)
                continue;
            RGE_Static_Object *other = g_game->world->getObject(ids[j]);
            if (other == NULL)
                continue;
            if (leader == NULL) {
                leader = other;
                continue;
            }
            short leaderClass = leader->m_master->m_objectClass;
            if ((leaderClass == 4 || leaderClass == 0x3a || leaderClass == 0x15 || leaderClass == 0x3d)
                && other->m_master->m_objectClass != 4 && other->m_master->m_objectClass != 0x3a
                && other->m_master->m_objectClass != 0x15 && other->m_master->m_objectClass != 0x3d)
                continue;
            if (leaderClass != 4 && leaderClass != 0x3a && leaderClass != 0x15 && leaderClass != 0x3d
                && (other->m_master->m_objectClass == 4 || other->m_master->m_objectClass == 0x3a
                    || other->m_master->m_objectClass == 0x15 || other->m_master->m_objectClass == 0x3d))
                continue;
            if (((other->m_master->m_traits ^ leader->m_master->m_traits) & 2) != 0)
                continue;
            if (player->m_breakAutoFormationsBySpeed == 1) {
                float difference = leader->getSpeed();
                difference = (float)fabs(difference - other->getSpeed());
                if (difference > g_groupSpeedTolerance)
                    continue;
            }
            Vector3 offset = leader->getPositionVector() - other->getPositionVector();
            offset.y = 0.0f;
            if (offset.length() > player->m_formationInfluenceDistance)
                continue;
            ids[j] = -1;
            group[size] = other->m_id;
            size++;
        }
        if (size > 1) {
            addGroup(group, size);
            remaining -= size;
        } else {
            addAlone(bestId);
            remaining--;
        }
    }
}

// 0x7d6cb0
// The strength of two sides (objects by their numbers) against each other.
// For each side, the hit points of the other side's objects over the sum,
// for each pair of an object of the other side and one of this side's
// with a unit AI, of the other's attack on it (slot 73) over its slot 72,
// or, for an attack of none, a tenth of the other's hit points when its
// unit AI's slot 49 answers 1 for it: `ourValue` from the attackers'
// side (`theirs`), `theirValue` from ours. The largest float for an empty
// side or no attack at all.
// `0 >= theirCount` in the executable's operand
// order: the calls, their arguments, the tests and the sums match in
// order. 0.962, `theirSum` declared just above the second
// walk (declup4, constant-initialised), not with
// `ourSum`: the frame slots the executable keeps the second sum in
// follow.
void GroupAttackPlanner::computeStrengths(int *ours, int ourCount, int *theirs, int theirCount, float *ourValue,
                               float *theirValue)
{
    if (ours == NULL || ourCount <= 0 || theirs == NULL || 0 >= theirCount) {
        *theirValue = FLT_MAX;
        *ourValue = FLT_MAX;
        return;
    }
    float ourSum = 0.0f;
    float hitPoints = 0.0f;
    for (int i = 0; i < theirCount; i++) {
        RGE_Static_Object *other = g_game->world->getObject(theirs[i]);
        if (other == NULL)
            continue;
        hitPoints += other->m_hitPoints;
        for (int j = 0; j < ourCount; j++) {
            RGE_Static_Object *unit = g_game->world->getObject(ours[j]);
            if (unit == NULL || unit->getUnitAI() == NULL)
                continue;
            float attack = other->getDamageFrom(unit);
            if (attack <= 1e-07f) {
                if (unit->getUnitAI()->canConvert(other->m_id, 0) == 1)
                    ourSum += other->m_hitPoints / 10.0f;
            } else {
                ourSum += X87(attack) / unit->getReloadTime(); // x87: one rounding
            }
        }
    }
    *ourValue = 1e-07f > ourSum ? FLT_MAX : hitPoints / ourSum;
    hitPoints = 0.0f;
    float theirSum = 0.0f;
    for (int i = 0; i < ourCount; i++) {
        RGE_Static_Object *other = g_game->world->getObject(ours[i]);
        if (other == NULL)
            continue;
        hitPoints += other->m_hitPoints;
        for (int j = 0; j < theirCount; j++) {
            RGE_Static_Object *unit = g_game->world->getObject(theirs[j]);
            if (unit == NULL || unit->getUnitAI() == NULL)
                continue;
            float attack = other->getDamageFrom(unit);
            if (attack <= 1e-07f) {
                if (unit->getUnitAI()->canConvert(other->m_id, 0) == 1)
                    theirSum += other->m_hitPoints / 10.0f;
            } else {
                theirSum += X87(attack) / unit->getReloadTime(); // x87: one rounding
            }
        }
    }
    if (1e-07f > theirSum)
        *theirValue = FLT_MAX;
    else
        *theirValue = hitPoints / theirSum;
}

// 0x7d6fa0
void UnitGrouping::clear()
{
    m_player = -1;
    m_aloneCount = 0;
    m_groupCount = 0;
    unk_0x3a2c = 0;
}

// 0x7d6fd0
int BAttackPlan::resize(int room)
{
    if (room <= 0 || m_room >= room)
        return 0;
    BAttackPlace *places = new BAttackPlace[room];
    if (places == NULL)
        return 0;
    if (m_places != NULL) {
        for (int i = 0; i < room; i++) {
            if (i >= m_count)
                break;
            places[i] = m_places[i];
        }
        delete[] m_places;
    }
    m_places = places;
    m_room = room;
    return 1;
}

// 0x7d7140
// The log's instances for the ":5129" call below (engine/core/log.h).
template
void Loggg::Channel::log<int, const char *, float, float>(const wchar_t *file, int line, bool newLine,
                                                          const char *format, const int &, const char *const &,
                                                          const float &, const float &);

// 0x7d7250
template
void Loggg::log<int, const char *, float, float>(const wchar_t *file, int line, const char *channel, bool newLine,
                                                 const char *format, const int &, const char *const &,
                                                 const float &, const float &);

// 0x7d7280
BFormation::BFormation()
    : m_type(0), m_slotCount(0), m_slotRoom(0), m_slots(0), m_placedCount(0), m_width(0), m_depth(0),
      m_reversed(0), m_lineRoom(0), m_lineCount(0), m_lines(0), m_transformKind(0), m_lastForward(1.0f, 0.0f, 0.0f)
{
}

// 0x7d72f0
BFormationLine::BFormationLine() : m_width(0), m_depth(0), m_indices(0), m_attackRange(0.0f)
{
}

// 0x7d7310
// The queued order's constructor (group.h): its links pointing at itself.
inline BGroupQueuedOrder::BGroupQueuedOrder()
{
    m_target = -1;
    m_order = -1;
    m_value = 0.0f;
    m_position[0] = 0.0f;
    m_position[1] = 0.0f;
    m_position[2] = 0.0f;
    m_time = 0;
    m_next = this;
    m_previous = this;
}

// 0x7d7350
BStoredPositionList::BStoredPositionList() : m_count(0)
{
    m_head.m_next = &m_head;
    m_head.m_previous = &m_head;
    m_length = 0;
    m_desiredLength = 0;
}

// 0x7d7380
BStoredPosition::BStoredPosition()
{
    m_positionX = 0;
    m_positionY = 0;
    m_positionZ = 0;
    m_forwardX = 0;
    m_forwardY = 0;
    m_forwardZ = 0;
    m_upX = 0;
    m_upY = 0;
    m_upZ = 0;
    m_sideX = 0;
    m_sideY = 0;
    m_sideZ = 0;
    m_next = this;
    m_previous = this;
}

// 0x7d73e0
BGroupSpecificMove::BGroupSpecificMove()
    : m_active(0), m_pathId(-1), m_reason(-1), m_goalX(0.0f), m_goalY(0.0f), m_goalZ(0.0f), m_timer(0.0f),
      m_failures(0), m_distance(0.0f), m_lastX(0.0f), m_lastY(0.0f), m_lastZ(0.0f)
{
}

// 0x7d7440
// 0.995: the executable stores +0xfc twice (0, then 0x100); the stores
// match. Its +0x340's constructor is the linker's copy of Vector3's
// (0x543fc0), called out of line.
BUnitGroup::BUnitGroup()
    : m_number(-1), m_owner(-1), m_stance(-1), m_unitCount(0), m_unitRoom(0), m_units(0), m_specificMoves(0), m_differentiatorId(-1), m_differentiatorGroups(0), m_differentiatorGroupCount(0), m_previousFormation(0), m_formation(0), m_isInFormation(0), m_chosenFormation(0), m_groupFlags(0), m_desiredHeight(0), m_largestUnitRadius(0), m_smallestUnitRadius(0), m_desiredSpacing(0), m_smallestUnitRange(0), m_smallestRangedUnitRange(0), m_largestUnitRange(0), m_largestRangedUnitRange(0), m_totalSpacing(0),
      m_waypoints(0), m_waypointCount(0), m_waypointRoom(0), m_currentCommand(-1), m_target(), unk_0x368(0),
      m_queuedOrderCount(0), unk_0x398(0), m_secondsNotUnderAttack(0), m_secondsSinceAttacking(0), m_firstUnitCount(0),
      m_nearbyCount(0)
{
    m_next = this;
    m_previous = this;
    m_groupFlags = 0x100;
    m_queuedOrders.m_next = &m_queuedOrders;
    m_queuedOrders.m_previous = &m_queuedOrders;
    m_idleTimer = 0;
}

// 0x7d7700
BUnitTypeStatistic::BUnitTypeStatistic()
    : m_category(-1), m_unitCount(0), m_unitRoom(0), m_units(0), m_used(0), m_attackRange(0), m_desiredSpacing(0),
      m_typeCount(0)
{
    m_next = this;
    m_previous = this;
    for (int i = 0; i < 50; i++)
        m_types[i] = 0;
    for (int i = 0; i < 50; i++)
        m_typeCounts[i] = 0;
}

// 0x7d7760
BUnitTypeStatisticManager::BUnitTypeStatisticManager() : m_count(0)
{
    m_head.m_next = &m_head;
    m_head.m_previous = &m_head;
}

// 0x7d77c0
BFormation::~BFormation()
{
    if (m_slots != NULL) {
        delete[] m_slots;
        m_slots = NULL;
    }
    m_slotCount = 0;
    m_slotRoom = 0;
    m_width = 0;
    m_depth = 0;
    if (m_lines != NULL) {
        delete[] m_lines;
        m_lines = NULL;
    }
    m_lineCount = 0;
    m_lineRoom = 0;
}

// 0x7d7880 (a jump to clear)
BStoredPositionList::~BStoredPositionList() noexcept(false)
{
    clear();
}

// 0x7d7890, 0x7d7c90 (deleting)
// Each unit still of this group let go of (+0x84 -1): stopped (and its
// slot 186 told) when it moves and is idle; when the group attacked in
// formation (+0xf4 1, +0x33c set), stopped (slot 45) and sent (slot 41) at
// the object or the first unit of the group it attacked (looked up before
// the units are let go of), or at the target's place without either.
// Then its tables, formations and waypoints freed, its queued orders
// deleted, and its members' and BMotion's destructors. The times at
// +0x3a0 are not freed, as in the executable.
BUnitGroup::~BUnitGroup() noexcept(false)
{
    RGE_Static_Object *target = NULL;
    if (m_target.m_id != -1) {
        if (m_target.m_set == 1) {
            target = g_game->world->getObject(m_target.m_id);
        } else {
            BUnitGroup *targetGroup = g_game->world->getUnitGroup(m_target.m_id);
            if (targetGroup != NULL && targetGroup->m_unitCount > 0)
                target = g_game->world->getObject(targetGroup->m_units[0]);
        }
    }
    if (m_units != NULL) {
        if (g_game->world.get() != NULL) {
            for (int i = 0; i < m_unitCount; i++) {
                RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
                if (unit == NULL || unit->m_unitGroupId != m_number)
                    continue;
                unit->m_unitGroupId = -1;
                if (unit->isMoving() == 1 && isUnitIdle(m_units[i]) == 1) {
                    unit->stopMoving(__FILE__, 4111);
                    unit->setStandingSprite();
                }
                if (m_isInFormation == 1 && m_currentCommand != -1) {
                    unit->stop();
                    unit->stopMoving(__FILE__, 4119);
                    if (target != NULL)
                        unit->interactWith(target, target->m_x, target->m_y, target->m_z);
                    else
                        unit->interactWith(NULL, m_target.m_position.x, m_target.m_position.z, 0.0f);
                }
            }
        }
        delete[] m_units;
        m_units = NULL;
    }
    if (m_specificMoves != NULL) {
        delete[] m_specificMoves;
        m_specificMoves = NULL;
    }
    m_unitCount = 0;
    m_unitRoom = 0;
    if (m_differentiatorGroups != NULL) {
        delete[] m_differentiatorGroups;
        m_differentiatorGroups = NULL;
    }
    m_differentiatorGroupCount = 0;
    if (m_previousFormation != NULL) {
        delete m_previousFormation;
        m_previousFormation = NULL;
    }
    if (m_formation != NULL) {
        delete m_formation;
        m_formation = NULL;
    }
    if (m_waypoints != NULL) {
        delete[] m_waypoints;
        m_waypoints = NULL;
        m_waypointCount = 0;
        m_waypointRoom = 0;
    }
    clearQueuedOrders();
}

// 0x7d7bc0
BUnitTypeStatistic::~BUnitTypeStatistic() noexcept(false)
{
    if (m_units != NULL) {
        delete[] m_units;
        m_units = NULL;
    }
    m_unitCount = 0;
    m_unitRoom = 0;
    m_typeCount = 0;
}

// 0x7d7c00
BUnitTypeStatisticManager::~BUnitTypeStatisticManager() noexcept(false)
{
    BUnitTypeStatistic *entry = m_head.m_next;
    while (entry != &m_head) {
        BUnitTypeStatistic *next = entry->m_next;
        delete entry;
        entry = next;
    }
    m_count = 0;
}

// 0x7d7cc0
int BStoredPositionList::addPoint(BUnitGroup *unused, Vector3 *position, Vector3 *forward, Vector3 *up, Vector3 *side)
{
    BStoredPosition *entry = new BStoredPosition;
    if (entry == NULL)
        return 0;
    entry->position() = *position;
    entry->m_positionY = 0;
    entry->forward() = *forward;
    entry->up() = *up;
    entry->side() = *side;
    entry->m_previous = &m_head;
    entry->m_next = m_head.m_next;
    m_head.m_next->m_previous = entry;
    m_count++;
    m_head.m_next = entry;
    if (m_count == 1) {
        m_length = 0;
    } else {
        Vector3 offset = entry->position() - entry->m_next->position();
        m_length += offset.length();
    }
    if (m_length > m_desiredLength && m_count > 1) {
        BStoredPosition *last = m_head.m_previous;
        Vector3 offset = last->position() - last->m_previous->position();
        float length = offset.length();
        while (m_length - length > m_desiredLength) {
            if (m_count <= 1)
                break;
            BStoredPosition *previous = last->m_previous;
            if (previous == &m_head)
                break;
            last->m_next->m_previous = previous;
            last->m_previous->m_next = last->m_next;
            delete last;
            m_count--;
            m_length -= length;
            last = previous;
            offset = last->position() - last->m_previous->position();
            length = offset.length();
        }
    }
    return 1;
}

// 0x7d7f50
// The log's lines are the original's (group.cpp's, given at each call);
// this file's differ (layout only). TODO(decomp): the executable's copy of
// the log template for the unit's line (0x7d7250) lies in front of this
// file's code.
int BUnitGroup::addUnit(int unitId, int targetId, bool log)
{
    RGE_Static_Object *unit = g_game->world->getObject(unitId);
    if (unit == NULL) {
        if (log)
            g_log->log(__FILEW__, __LINE__, "Main", true, "  Adding Unit #%d: Invalid unit, failing.", unitId); // :5118
        return 0;
    }
    if (log) {
        const char *name;
        int nameId = unit->m_master->m_nameStringId;
        if (nameId == -2) {
            name = "";
        } else {
            _itoa_s(nameId, DAT_00ada368, 100, 10);
            const char *text = g_localization->GetString(DAT_00ada368);
            name = "";
            if (text != NULL)
                name = text;
        }
        g_log->log(__FILEW__, __LINE__, "Main", true, // :5129
                   "  Adding Unit #%d (%s) at %.1f,%.1f:", unitId, name, unit->m_x, unit->m_y);
    }
    if (formationCategory(unit, NULL) == -1) {
        if (log)
            g_log->log(__FILEW__, __LINE__, "Main", true, "  Invalid formation category, failing."); // :5144
        return 0;
    }
    if (hasUnit(unitId) == 1) {
        if (log)
            g_log->log(__FILEW__, __LINE__, "Main", true, "  Already in this group, failing."); // :5157
        return 1;
    }
    if (m_unitCount >= 70) {
        if (log)
            g_log->log(__FILEW__, __LINE__, "Main", true, "  No room in this group, failing."); // :5170
        return 0;
    }
    if (m_unitCount >= m_unitRoom || m_unitRoom == 0) {
        if (m_unitRoom == 0 && resize(10) == 0) {
            if (log)
                g_log->log(__FILEW__, __LINE__, "Main", true, "  Couldn't resize 1, failing."); // :5189
            return 0;
        }
        if (resize(m_unitRoom * 2) == 0) {
            if (log)
                g_log->log(__FILEW__, __LINE__, "Main", true, "  Couldn't resize 2, failing."); // :5202
            return 0;
        }
    }
    if (unit->m_unitGroupId != -1) {
        BUnitGroup *group = g_game->world->getUnitGroup(unit->m_unitGroupId);
        if (group != NULL && group->removeUnit(unit->m_id) == 1)
            unit->m_unitGroupId = -1;
    }
    unit->m_unitGroupId = m_number;
    m_units[m_unitCount] = unitId;
    m_specificMoves[m_unitCount].reset();
    m_unitCount++;
    m_unitTypes.addUnit(unitId, targetId);
    float spacing = unitSpacing(unit) * 2.0f;
    if (spacing > m_desiredSpacing)
        m_desiredSpacing = spacing;
    m_groupFlags |= 2;
    return 1;
}

// 0x7d8230
int BUnitTypeStatistic::addUnit(int unitId)
{
    RGE_Static_Object *unit = g_game->world->getObject(unitId);
    if (unit == NULL)
        return 0;
    if (m_unitCount >= m_unitRoom || m_unitRoom == 0) {
        if (m_unitRoom == 0 && resize(10) == 0)
            return 0;
        if (resize(m_unitRoom * 2) == 0)
            return 0;
    }
    float spacing = unitSpacing(unit) * 2.0f;
    if (spacing > m_desiredSpacing)
        m_desiredSpacing = spacing;
    m_units[m_unitCount] = unitId;
    m_unitCount++;
    countTypes();
    return 1;
}

// 0x7d82d0
int BUnitTypeStatisticManager::addUnit(int unitId, int targetId)
{
    RGE_Static_Object *unit = g_game->world->getObject(unitId);
    if (unit == NULL)
        return 0;
    int category = formationCategory(unit, g_game->world->getObject(targetId));
    if (category == -1)
        return 0;
    BUnitTypeStatistic *entry = find(category);
    if (entry != NULL)
        return entry->addUnit(unitId);
    entry = new BUnitTypeStatistic();
    if (entry == NULL)
        return 0;
    entry->addUnit(unitId);
    entry->m_next = &m_head;
    entry->m_previous = m_head.m_previous;
    m_head.m_previous->m_next = entry;
    m_count++;
    m_head.m_previous = entry;
    entry->m_category = category;
    return 1;
}

// 0x7d8400
int BUnitGroup::FUN_007d8400()
{
    for (int i = 0; i < m_unitCount; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
        if (unit != NULL) {
            short objectClass = unit->m_master->m_objectClass;
            if (objectClass != 4 && objectClass != 0x3a && objectClass != 0x15 && objectClass != 0x3d)
                return 0;
        }
    }
    return 1;
}

// 0x7d8470
int BFormationLine::setSize(int width, int depth)
{
    if (width > 0 && depth >= 0) {
        clear();
        m_indices = new int[width];
        if (m_indices != NULL) {
            for (int i = 0; i < width; i++)
                m_indices[i] = -1;
            m_width = width;
            m_depth = depth;
            return 1;
        }
    }
    return 0;
}

// 0x7d8560
int BUnitTypeStatistic::inRangeOf(RGE_Static_Object *target, float range, float margin)
{
    if (m_unitCount > 0 && target != NULL) {
        for (int i = 0; i < m_unitCount; i++) {
            RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
            if (unit == NULL)
                continue;
            float distance = unit->distance_to(target) - margin;
            if (distance <= range)
                return 1;
            if (distance <= target->getMaxRange())
                return 1;
        }
    }
    return 0;
}

// 0x7d85f0
// The index held in a one-element array (lever ag).
// The middle's choice written in the executable's sense
// (`odd == 0 ? ... : ...`, its cmove).
// The calls, their arguments, the tests and the stores follow the
// executable's; it keeps the middle in a frame slot (picked by cmovne) and
// the taken count in the second argument's slot (layout only; two
// attempts).
// 0.970, the next offset out picked from two named
// values in the executable's sense (`<= 0 ? down : up`, its lea/lea/cmovle,
// lever dy).
void BFormation::assignUnitsFromLine(BUnitGroup *group, BFormation *previous)
{
    if (group == NULL || previous == NULL || m_type == 1 || m_type == 4 || previous->m_type != 1)
        return;
    for (int i = 0; i < 70; i++)
        s_takenFromLine[i] = 0;
    int taken = 0;
    if (m_placedCount % m_width != 0) {
        assignUnits(group);
        return;
    }
    for (int row = 0; row < m_depth; row++) {
        int odd = m_width & 1;
        int middle = odd == 0 ? m_width / 2 + m_width * row - 1 : m_width / 2 + m_width * row;
        m_slots[middle].m_unitId =
            group->closestUnit(&m_slots[middle].m_transformPosition, m_slots[middle].m_desiredCategory,
                               m_slots[middle].m_desiredSubCategory, s_takenFromLine, taken);
        m_slots[middle].m_positionFilled = 1;
        s_takenFromLine[taken++] = m_slots[middle].m_unitId;
        // Outwards from the middle, one side then the other.
        int turns = 0;
        int offset = (odd ^ 1) * 2 - 1;
        for (int k = 1; k < m_width; k++) {
            int index[1] = {middle + offset};
            if (index[0] > (row + 1) * m_width - 1 || index[0] < m_width * row)
                break;
            m_slots[index[0]].m_unitId =
                group->closestUnit(&m_slots[index[0]].m_transformPosition, m_slots[index[0]].m_desiredCategory,
                                   m_slots[index[0]].m_desiredSubCategory, s_takenFromLine, taken);
            offset = -offset;
            turns++;
            m_slots[index[0]].m_positionFilled = 1;
            s_takenFromLine[taken++] = m_slots[index[0]].m_unitId;
            if (turns >= 2) {
                turns = 0;
                int down = offset - 1;
                int up = offset + 1;
                offset = offset <= 0 ? down : up;
            }
        }
    }
}

// 0x7d87c0
void BFormation::assignUnits(BUnitGroup *group)
{
    if (group == NULL)
        return;
    int firstId = -1;
    int firstCount = 0;
    int secondCount = 0;
    for (int i = 0; i < 70; i++)
        s_takenUnits[i] = 0;
    int taken = 0;
    float firstDistance = 0.0f;
    float secondDistance = 0.0f;
    // Twice the places given their nearest units (the height left out),
    // the second time with the first pass's first unit kept back until a
    // place is found; the shorter (in total, and no fewer units) wins.
    for (int i = 0; i < m_slotCount; i++) {
        if (m_slots[i].m_placed == 0 || m_slots[i].m_active == 0)
            continue;
        int id = group->closestUnit(&m_slots[i].m_transformPosition, m_slots[i].m_desiredCategory,
                                    m_slots[i].m_desiredSubCategory, s_takenUnits, taken);
        RGE_Static_Object *unit = g_game->world->getObject(id);
        if (id != -1 && unit != NULL) {
            Vector3 offset = m_slots[i].m_transformPosition - unit->getPositionVector();
            offset.y = 0.0f;
            firstDistance += offset.length();
            s_takenUnits[taken++] = unit->m_id;
            if (firstId == -1)
                firstId = unit->m_id;
            firstCount++;
        }
    }
    taken = 1;
    char first = 1;
    for (int i = 0; i < m_slotCount; i++) {
        if (m_slots[i].m_placed == 0 || m_slots[i].m_active == 0)
            continue;
        int id = group->closestUnit(&m_slots[i].m_transformPosition, m_slots[i].m_desiredCategory,
                                    m_slots[i].m_desiredSubCategory, s_takenUnits, taken);
        RGE_Static_Object *unit = g_game->world->getObject(id);
        if (id != -1 && unit != NULL) {
            Vector3 offset = m_slots[i].m_transformPosition - unit->getPositionVector();
            offset.y = 0.0f;
            secondDistance += offset.length();
            if (first == 1) {
                secondCount++;
                s_takenUnits[0] = unit->m_id;
                first = 0;
            } else {
                s_takenUnits[taken++] = unit->m_id;
                secondCount++;
            }
        }
    }
    if (firstDistance < secondDistance || secondCount < firstCount) {
        taken = 0;
        for (int i = 0; i < m_slotCount; i++) {
            if (m_slots[i].m_placed == 0 || m_slots[i].m_active == 0)
                continue;
            m_slots[i].m_unitId = group->closestUnit(&m_slots[i].m_transformPosition, m_slots[i].m_desiredCategory,
                                                     m_slots[i].m_desiredSubCategory, s_takenUnits, taken);
            if (m_slots[i].m_unitId != -1) {
                m_slots[i].m_positionFilled = 1;
                s_takenUnits[taken++] = m_slots[i].m_unitId;
            }
        }
    } else {
        taken = 1;
        s_takenUnits[0] = firstId;
        first = 1;
        for (int i = 0; i < m_slotCount; i++) {
            if (m_slots[i].m_placed == 0 || m_slots[i].m_active == 0)
                continue;
            m_slots[i].m_unitId = group->closestUnit(&m_slots[i].m_transformPosition, m_slots[i].m_desiredCategory,
                                                     m_slots[i].m_desiredSubCategory, s_takenUnits, taken);
            if (m_slots[i].m_unitId != -1) {
                m_slots[i].m_positionFilled = 1;
                if (first == 1) {
                    first = 0;
                    s_takenUnits[0] = m_slots[i].m_unitId;
                } else {
                    s_takenUnits[taken++] = m_slots[i].m_unitId;
                }
            }
        }
    }
}

// 0x7d8bb0
// 0.961 (the unit's place passed as the original's
// address of the returned temporary, TEMPORARY_ADDRESS, evaluated in its
// place among the arguments): the calls, their arguments, the tests and
// the stores are the executable's in order; it walks a pointer to the
// places' +0x20 where this build walks the place (layout only).
void BUnitGroup::sendUnitsToFormation(BFormation *formation, int command, int targetId, int *ids, int count)
{
    if (formation != NULL) {
        RGE_Static_Object *target = g_game->world->getObject(targetId);
        BFormationSlot *slot = formation->m_slots;
        if (slot != NULL) {
            for (int i = 0; i < formation->m_slotCount; i++, slot++) {
                RGE_Static_Object *unit;
                if (slot->m_unitId != -1 && (unit = g_game->world->getObject(slot->m_unitId)) != NULL) {
                    if (slot->m_state == 3) {
                        if (command == 9 && target != NULL)
                            unit->interactWith(target, target->m_x, target->m_y, target->m_z);
                    } else {
                        UnitPath *path = g_game->world->newPath();
                        if (path != NULL) {
                            int result = findShortPath(TEMPORARY_ADDRESS(unit->getPositionVector()), &slot->m_transformPosition,
                                                       unit->m_master->m_radiusX, 0.0f, -1, m_units, m_unitCount, NULL, 0,
                                                       path, (unsigned short)unit->m_master->m_terrainRestriction, 0,
                                                       m_owner);
                            if (result == 4 || result == 3 || result == 0 || path->numPoints() < 2) {
                                g_game->world->deletePath(path);
                                path = NULL;
                            }
                            unit->stopMoving(__FILE__, 10187);
                            if (path != NULL) {
                                if (ids != NULL && count > 0)
                                    path->setWords(ids, count);
                                unit->setGroupPath(path, m_target.m_id, 0.0f, 0);
                            }
                            if (command == 1)
                                unit->interactWith(NULL, slot->m_transformPosition.x, slot->m_transformPosition.z,
                                               slot->m_transformPosition.y);
                            else if (command == 9 && target != NULL)
                                unit->interactWith(target, target->m_x, target->m_y, target->m_z);
                        }
                    }
                }
            }
        }
    }
}

// 0x7d8df0
// A point kept on the map (by the world's map, when there is one): below 0
// to 0, past the width or the height to the width less 0.1 (the height's
// test sets y from the width too, as the executable does).
static void clampToMap(Vector3 *point)
{
    RGE_Map *map = g_game->world->m_map;
    if (map != NULL) {
        if (point->x < 0.0f)
            point->x = 0.0f;
        if (point->z < 0.0f)
            point->z = 0.0f;
        if (point->x >= (float)map->m_width)
            point->x = (float)map->m_width - 0.1f;
        if (point->z >= (float)map->m_height)
            point->z = (float)map->m_width - 0.1f;
    }
}

// 0x7d8e80
// A line's units cut into lines: the width about the square root of the
// count (at least 1), as many lines as needed, then fewer places across
// until the lines are at least twice as long as there are of them (one
// line of all of them at the end).
static void splitLine(int count, int *width, int *depth)
{
    int across = (int)ceil(sqrt((float)count));
    if (across <= 0)
        across = 1;
    *width = count / across;
    if (*width <= 0)
        *width = 1;
    *depth = count / *width;
    if (count % *width > 0)
        (*depth)++;
    while (*width > *depth / 2) {
        (*width)--;
        if (*width <= 0) {
            *width = 1;
            *depth = count;
            return;
        }
        *depth = count / *width;
        if (count % *width > 0)
            (*depth)++;
    }
}

// 0x7d8f60
// 0.947: the executable gives each return its own epilogue (three); the
// counting, the tests and the results match (layout only).
int mostCommonFormation(RGE_Static_Object **objects, int count)
{
    int result = 2;
    if (objects == NULL || count < 1)
        return result;
    int counts[9] = {0};
    for (int i = 0; i < count; i++) {
        RGE_Static_Object *object = objects[i];
        if (object != NULL && object->getUnitAI() != NULL) {
            unsigned char formation = object->getUnitAI()->m_formationType;
            if (formation < 9)
                counts[formation]++;
        }
    }
    int most = counts[1] > counts[0];
    if (counts[2] > counts[most])
        most = 2;
    if (counts[3] > counts[most])
        most = 3;
    if (counts[4] > counts[most])
        most = 4;
    if (counts[5] > counts[most])
        most = 5;
    if (counts[6] > counts[most])
        most = 6;
    if (counts[7] > counts[most])
        most = 7;
    if (counts[8] > counts[most])
        return 8;
    if (most != 0 && most != 2 && most != 1)
        return most;
    return result;
}

// 0x7d90a0
void BUnitGroup::chooseFormation()
{
    int counts[9] = {0};
    for (int i = 0; i < m_unitCount; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
        if (unit != NULL && unit->getUnitAI() != NULL) {
            unsigned char formation = unit->getUnitAI()->m_formationType;
            if (formation < 9)
                counts[formation]++;
        }
    }
    int most = counts[1] > counts[0];
    if (counts[2] > counts[most])
        most = 2;
    if (counts[3] > counts[most])
        most = 3;
    if (counts[4] > counts[most])
        most = 4;
    if (counts[5] > counts[most])
        most = 5;
    if (counts[6] > counts[most])
        most = 6;
    if (counts[7] > counts[most])
        most = 7;
    if (counts[8] > counts[most]) {
        setFormation(8);
        return;
    }
    if (most != 0 && most != 2 && most != 1) {
        setFormation(most);
        return;
    }
    clearFormation();
    for (int i = 0; i < m_unitCount; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
        if (unit != NULL && unit->getUnitAI() != NULL)
            unit->getUnitAI()->m_formationType = 0;
    }
}

// 0x7d9240
void BUnitGroup::copyUnitIds()
{
    s_unitCount = m_unitCount;
    if (s_unitCount <= 0) {
        s_unitCount = 0;
        return;
    }
    const unsigned char *from = reinterpret_cast<const unsigned char *>(m_units);
    unsigned char *to = reinterpret_cast<unsigned char *>(s_unitIds);
    for (unsigned int i = 0; i < (unsigned int)(s_unitCount * 4); i++)
        to[i] = from[i];
    s_unitCount = m_unitCount;
}

// 0x7d92a0
// A column's units cut into lines: splitLine with the width and the depth
// the other way round.
static void splitColumn(int count, int *width, int *depth)
{
    int across = (int)ceil(sqrt((float)count));
    if (across <= 0)
        across = 1;
    *depth = count / across;
    if (*depth <= 0)
        *depth = 1;
    *width = count / *depth;
    if (count % *depth > 0)
        (*width)++;
    while (*depth > *width / 2) {
        (*depth)--;
        if (*depth <= 0) {
            *depth = 1;
            *width = count;
            return;
        }
        *width = count / *depth;
        if (count % *depth > 0)
            (*width)++;
    }
}

// 0x7d9380
// (0.993: frame slots; the bit test of +0xfc through
// groupFlag.)
void BUnitGroup::updateUnitStatistics(char all)
{
    int counted = 0;
    float slowest = 0.0f;
    int slowUnit = 0;
    m_centroid.x = 0;
    m_centroid.y = 0;
    m_centroid.z = 0;
    m_desiredHeight = 0;
    m_largestUnitRadius = 0;
    m_smallestUnitRadius = 0;
    m_smallestUnitRange = 0;
    m_smallestRangedUnitRange = 0;
    m_largestUnitRange = 0;
    m_largestRangedUnitRange = 0;
    m_desiredSpacing = 0;
    m_totalSpacing = 0;
    unk_0x398 = 0;
    m_nearbyCount = 0;
    if (m_unitCount > 0) {
        for (int i = 0; i < m_unitCount; i++) {
            RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
            if (unit == NULL || unit->getUnitAI() == NULL || unit->m_hitPoints < 1.0f ||
                unit->m_owner->m_index != m_owner) {
                if (removeUnit(m_units[i]) == 1) {
                    if (unit != NULL)
                        unit->stopMoving(__FILE__, 6250);
                    i--;
                }
                continue;
            }
            unit->getUnitAI()->findNearbyObjects(-1, m_nearbyIds, &m_nearbyCount, 70);
            if (FUN_007ddcf0() == 0 && unit->hasActionOfType(9) == 0 && (all == 1 || unit->m_owner->isComputer() == 0) &&
                m_formation != NULL) {
                int slot = m_formation->findUnit(m_units[i]);
                if (slot != -1) {
                    Vector3 offset = unit->getPositionVector() - m_formation->m_slots[slot].m_transformPosition;
                    offset.y = 0.0f;
                    if (offset.length() > 20.0f) {
                        if (removeUnit(m_units[i]) == 1) {
                            unit->stopMoving(__FILE__, 6292);
                            i--;
                        }
                        continue;
                    }
                }
            }
            counted++;
            m_centroid += unit->getPositionVector();
            float spacing = unitSpacing(unit);
            m_totalSpacing += spacing;
            if (i == 0 || spacing > m_largestUnitRadius)
                m_largestUnitRadius = spacing;
            if (i == 0 || spacing < m_smallestUnitRadius)
                m_smallestUnitRadius = spacing;
            if (i == 0 || unit->getSpeed() < slowest)
                slowest = unit->getSpeed();
            if (i == 0 || unit->getMaxRange() < m_smallestUnitRange)
                m_smallestUnitRange = unit->getMaxRange();
            if (i == 0 || unit->getMaxRange() > m_largestUnitRange)
                m_largestUnitRange = unit->getMaxRange();
            if (unit->getMaxRange() > 0.0f && (i == 0 || unit->getMaxRange() < m_smallestRangedUnitRange))
                m_smallestRangedUnitRange = unit->getMaxRange();
            // TODO(decomp): the least again, not the largest (see the header).
            if (unit->getMaxRange() > 0.0f && (i == 0 || unit->getMaxRange() < m_largestRangedUnitRange))
                m_largestRangedUnitRange = unit->getMaxRange();
            if (unit->m_selectionFlags == 1)
                unk_0x398 = 1;
            if (unit->isUnderAttack() == 1)
                slowUnit = 1;
            int action = unit->getUnitAI()->getCurrentAction();
            float *time = &m_secondsSinceAttacking[i];
            if (action == 600)
                *time = 0.0f;
            else
                *time += g_game->world->m_worldTimeDeltaSeconds;
            if (unit->m_carrier != NULL)
                unit->stopMoving(__FILE__, 6347);
        }
        if (counted > 0) {
            float count = (float)counted;
            m_centroid.x /= count;
            m_centroid.y /= count;
            m_centroid.z /= count;
            m_desiredHeight /= (float)counted;
        }
    }
    m_desiredSpacing = m_largestUnitRadius * 2.0f;
    m_totalSpacing = (m_largestUnitRadius + m_totalSpacing) * 2.0f;
    m_storedPositions.m_desiredLength = (float)m_unitCount * m_desiredSpacing;
    if (!groupFlag(m_groupFlags, 9))
        setMaxVelocity(slowest, __FILE__, 6370);
    else
        setMaxVelocity(slowest / 1.2f, __FILE__, 6368);
    if (slowUnit == 1)
        m_secondsNotUnderAttack = 0.0f;
    else
        m_secondsNotUnderAttack += g_game->world->m_worldTimeDeltaSeconds;
    int hadRanges = unk_0x368;
    unk_0x368 = 0;
    if (m_isInFormation == 1 && m_largestUnitRange > 1e-07f)
        unk_0x368 = 1;
    m_unitTypes.updateRanges();
    if (hadRanges == 1 && unk_0x368 == 0 && m_currentCommand == 9 && m_target.m_id != -1) {
        RGE_Static_Object *target = g_game->world->getObject(m_target.m_id);
        if (target != NULL)
            attackObject(target, target->m_x, target->m_y);
    }
    if (getFlag(1) == 1)
        chooseFormation();
}

// 0x7d9a30
void BUnitTypeStatistic::updateRanges()
{
    if (m_unitCount > 0) {
        m_attackRange = 0;
        float largest = 0.0f;
        for (int i = 0; i < m_unitCount; i++) {
            RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
            if (unit != NULL && unit->getMaxRange() > m_attackRange)
                m_attackRange = unit->getMaxRange();
            float spacing = unitSpacing(unit);
            if (i == 0 || spacing > largest)
                largest = spacing;
        }
        m_desiredSpacing = largest * 2.0f;
    }
}

// 0x7d9af0
void BUnitTypeStatisticManager::updateRanges()
{
    for (BUnitTypeStatistic *entry = m_head.m_next; entry != &m_head; entry = entry->m_next)
        entry->updateRanges();
}

// 0x7d9b10
// The units sent first at an object the group attacks (+0x3a8, a quarter
// of the group: 1 to 4): the first three of the masters 0x149,
// 0x14a, 0x11a and 0x22c, then the first three of the class 0x2e, for a target of
// the classes 0x18, 0x39, 0xc or 0x2f; only the latter for a target of
// the masters 7 or 6; for a target of the classes 4, 0x12, 0x2b, 0xd,
// 0x36, 0x33, 0x3b, 0x23, 0x14, 2, 0x15 or 0x3d, the units of the
// formation categories 0 to 3 in turn; none for another.
void BUnitGroup::chooseFirstUnits(RGE_Static_Object *target)
{
    m_firstUnitCount = 0;
    if (target == NULL)
        return;
    int wanted = m_unitCount > 4 ? 4 : m_unitCount / 4;
    if (wanted <= 0)
        wanted = 1;
    int masterUnits[4];
    int classUnits[4];
    int classCount = 0;
    int masterCount = 0;
    for (int i = 0; i < m_unitCount; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
        if (unit == NULL)
            continue;
        if (classCount < 3 && unit->m_master->m_objectClass == 0x2e)
            classUnits[classCount++] = unit->m_id;
        if (masterCount < 3) {
            short id = unit->m_master->m_id;
            if (id == 0x149 || id == 0x14a || id == 0x11a || id == 0x22c)
                masterUnits[masterCount++] = unit->m_id;
        }
    }
    short targetClass = target->m_master->m_objectClass;
    if (targetClass == 0x18 || targetClass == 0x39 || targetClass == 0xc || targetClass == 0x2f) {
        for (int i = 0; i < masterCount && m_firstUnitCount < wanted; i++) {
            m_firstUnits[m_firstUnitCount] = masterUnits[i];
            m_firstUnitCount++;
        }
        for (int i = 0; i < classCount && m_firstUnitCount < wanted; i++) {
            m_firstUnits[m_firstUnitCount] = classUnits[i];
            m_firstUnitCount++;
        }
        return;
    }
    short targetMaster = target->m_master->m_id;
    if (targetMaster == 7 || targetMaster == 6) {
        for (int i = 0; i < classCount && m_firstUnitCount < wanted; i++) {
            m_firstUnits[m_firstUnitCount] = classUnits[i];
            m_firstUnitCount++;
        }
        return;
    }
    if (targetClass == 4 || targetClass == 0x12 || targetClass == 0x2b || targetClass == 0xd ||
        targetClass == 0x36 || targetClass == 0x33 || targetClass == 0x3b || targetClass == 0x23 ||
        targetClass == 0x14 || targetClass == 2 || targetClass == 0x15 || targetClass == 0x3d) {
        for (int category = 0; category < 4 && m_firstUnitCount < wanted; category++) {
            BUnitTypeStatistic *entry = m_unitTypes.find(category);
            if (entry == NULL)
                continue;
            for (int i = 0; i < entry->m_unitCount && m_firstUnitCount < wanted; i++) {
                m_firstUnits[m_firstUnitCount] = entry->m_units[i];
                m_firstUnitCount++;
            }
        }
    }
}

// 0x7d9db0
void BUnitGroup::updateStance(int unused, int formation)
{
    int aggressive = 0;
    int defensive = 0;
    int standGround = 0;
    int noAttack = 0;
    for (int i = 0; i < m_unitCount; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
        if (unit == NULL || unit->getUnitAI() == NULL)
            continue;
        if (unit->getUnitAI()->m_state == 0)
            aggressive++;
        else if (unit->getUnitAI()->m_state == 1)
            defensive++;
        else if (unit->getUnitAI()->m_state == 2)
            standGround++;
        else if (unit->getUnitAI()->m_state == 3)
            noAttack++;
    }
    if (aggressive >= defensive && aggressive >= standGround && aggressive >= noAttack)
        m_stance = 0;
    else if (defensive >= standGround && defensive >= noAttack)
        m_stance = 1;
    else
        m_stance = (standGround < noAttack) + 2;
    for (int i = 0; i < m_unitCount; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
        if (unit != NULL && unit->getUnitAI() != NULL)
            unit->getUnitAI()->m_formationType = (char)formation;
    }
}

// 0x7d9f40
int BUnitGroup::canUnitGoForTarget(int unitId, int targetId)
{
    RGE_Static_Object *unit = g_game->world->getObject(unitId);
    if (unit == NULL)
        return 0;
    RGE_Static_Object *target = g_game->world->getObject(targetId);
    if ((target == NULL && targetId != -1) || canUnitsActAlone(1) == 0 || m_stance == 3)
        return 0;
    BFormation *formation = m_formation;
    if (formation != NULL) {
        int slot = formation->findUnit(unitId);
        if (slot != -1) {
            Vector3 &place = formation->m_slots[slot].m_transformPosition;
            float distance = (target != NULL ? target : unit)->distance_to_place(place.x, place.z, place.y);
            if (target != NULL) {
                if (m_stance == 2 && distance - unit->getMaxRange() > 2.5f)
                    return 0;
                if (m_stance == 1 && distance - unit->getMaxRange() > 5.0f)
                    return 0;
                if (m_stance == 0 && distance - unit->getMaxRange() > g_formationLooseDistance)
                    return 0;
            } else if (m_stance == 2) {
                if (distance > 2.5f)
                    return 0;
            } else if (m_stance == 1) {
                if (distance > 5.0f)
                    return 0;
            } else if (m_stance == 0) {
                if (distance > g_formationLooseDistance)
                    return 0;
            }
        }
    }
    return 1;
}

// 0x7da0e0
void BUnitGroup::runQueuedOrders()
{
    if (m_queuedOrderCount > 0) {
        unsigned long now = g_game->world->m_worldTime;
        BGroupQueuedOrder *order = m_queuedOrders.m_next;
        while (order != &m_queuedOrders) {
            BGroupQueuedOrder *next = order->m_next;
            if (order->m_time <= now) {
                if (order->m_order == 0x2712)
                    rotateFormation(order->m_value);
                m_queuedOrderCount--;
                order->m_next->m_previous = order->m_previous;
                order->m_previous->m_next = order->m_next;
                delete order;
            }
            order = next;
        }
    }
}

// 0x7da180
int BUnitGroup::closestUnitForSlot(const Vector3 *position, int category, int *taken, int takenCount,
                                   BFormation *formation, int depth)
{
    int closest = -1;
    float nearest = FLT_MAX;
    for (int i = 0; i < m_unitCount; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
        if (unit == NULL)
            continue;
        int unitCategory = formationCategory(unit, NULL);
        if (category != -1 && unitCategory != category)
            continue;
        if (takenCount > 0 && taken != NULL) {
            int j;
            for (j = 0; j < takenCount; j++) {
                if (taken[j] == m_units[i])
                    break;
            }
            if (j < takenCount)
                continue;
        }
        if (formation != NULL) {
            int slot = formation->findUnit(m_units[i]);
            if (slot != -1 && formation->m_slots[slot].m_depth <= depth)
                continue;
        }
        Vector3 offset = *position - unit->getPositionVector();
        if (offset.length() < nearest) {
            closest = m_units[i];
            nearest = offset.length();
        }
    }
    return closest;
}

// 0x7da360
int BUnitGroup::closestUnit(const Vector3 *position, int category, int subCategory, int *taken, int takenCount)
{
    int closest = -1;
    float nearest = FLT_MAX;
    for (int i = 0; i < m_unitCount; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
        if (unit == NULL)
            continue;
        int unitCategory = formationCategory(unit, g_game->world->getObject(m_target.m_id));
        if (category != -1 && unitCategory != category)
            continue;
        if (subCategory != -1 && unit->m_master->m_id != subCategory)
            continue;
        if (taken != NULL) {
            int j;
            for (j = 0; j < takenCount; j++) {
                if (taken[j] == m_units[i])
                    break;
            }
            if (j < takenCount)
                continue;
        }
        Vector3 offset = *position - unit->getPositionVector();
        if (offset.length() < nearest) {
            closest = m_units[i];
            nearest = offset.length();
        }
    }
    return closest;
}

// 0x7da540
int BUnitGroup::workOnTarget(RGE_Static_Object *target, float x, float y)
{
    float range = 0;
    int kind = -1;
    for (int i = 0; i < m_unitCount && kind == -1; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
        if (unit != NULL && !(unit->m_hitPoints < 1.0f))
            kind = unit->getActionTypeFor(target, x, y, 0.0f, &range);
    }
    if (FUN_007d8400() == 1) {
        if (kind == -1)
            return sendUnits(1, target, x, y, 0.0f);
        return sendUnits(kind, target, x, y, range);
    }
    int result = 0;
    if (kind == -1) {
        result = moveToPlace(target, x, y, 0.0f, 0, 1, 0);
    } else {
        switch (kind) {
        case 1:
            moveToPlace(target, x, y, 0.0f, 0, 1, 0);
        case 7:
        case 9:
        case 0x68:
        case 0x7d:
            result = attackObject(target, x, y);
            break;
        case 3:
        case 5:
        case 0xc:
        case 0x65:
        case 0x69:
        case 0x6a:
        case 0x6e:
        case 0x6f:
        case 0x84:
        case 0x88:
            result = giveGroupOrder(kind, target, x, y, range);
            break;
        }
    }
    if (result == 1)
        resetUnitMoves();
    return result;
}

// 0x7da800
int BUnitGroup::turnAbout()
{
    if (m_formation == NULL || m_isInFormation == 0)
        return 0;
    m_target.m_set = -1;
    m_target.m_id = -1;
    m_target.m_position.x = 0.0f;
    m_target.m_position.y = 0.0f;
    m_target.m_position.z = 0.0f;
    m_target.m_range = 0.0f;
    m_target.m_radius = 0.0f;
    regroupTransports(-1);
    resetWaitTimes();
    resetUnitMoves();
    if (m_unitTypes.m_count > 1) {
        queueOrder(0x2712, -1, 3.1415927f / 4.0f, Vector3(0.0f, 0.0f, 0.0f), g_game->world->m_worldTime);
        queueOrder(0x2712, -1, 3.1415927f / 4.0f, Vector3(0.0f, 0.0f, 0.0f), g_game->world->m_worldTime + 1000);
        queueOrder(0x2712, -1, 3.1415927f / 4.0f, Vector3(0.0f, 0.0f, 0.0f), g_game->world->m_worldTime + 2000);
        queueOrder(0x2712, -1, 3.1415927f / 4.0f, Vector3(0.0f, 0.0f, 0.0f), g_game->world->m_worldTime + 3000);
        return 1;
    }
    rotateAboutUp(3.1415927f);
    m_groupFlags |= 2;
    m_formation->setSlotStates(0);
    m_formation->m_reversed = m_formation->m_reversed == 0;
    return 1;
}

// 0x7daa30
// A waypoint (x, its height, y) added to the group's way, its target
// cleared, the transport ships regrouped and the units' waits reset first;
// room made when it is full (5 first, then twice as much); 0 when none
// could be.
int BUnitGroup::addWaypoint(float x, float y)
{
    m_target.m_set = -1;
    m_target.m_id = -1;
    m_target.m_position.x = 0.0f;
    m_target.m_position.y = 0.0f;
    m_target.m_position.z = 0.0f;
    m_target.m_range = 0.0f;
    m_target.m_radius = 0.0f;
    regroupTransports(-1);
    resetWaitTimes();
    if (m_waypointCount >= m_waypointRoom || m_waypointRoom == 0) {
        if (m_waypointRoom == 0 && resizeWaypoints(5) == 0)
            return 0;
        if (resizeWaypoints(m_waypointRoom * 2) == 0)
            return 0;
    }
    m_waypoints[m_waypointCount].x = x;
    m_waypoints[m_waypointCount].y = m_desiredHeight;
    m_waypoints[m_waypointCount].z = y;
    m_waypointCount++;
    return 1;
}

// 0x7dab30
// The group sent to attack an object (a building's head for an annex), at
// a place: nothing (0) when in formation it already attacks it; else out
// of formation first (setInitialPosition), the target cleared, the transport
// ships regrouped (by the target for a building), the units' waits reset;
// out of formation the units already in range leave the group to attack
// on their own, and when it stays out of formation the group keeps its
// least range and chooses the units sent first. The target kept (its
// place, the range, its radius) and the group moved there (moveToPlace):
// on 1 the command 9 (bit 3 of +0xfc cleared, bit 4 set); else the target
// cleared again.
int BUnitGroup::attackObject(RGE_Static_Object *target, float x, float y)
{
    if (target == NULL)
        return 0;
    RGE_Static_Object *object = headOf(target);
    if (m_isInFormation == 1) {
        if (m_target.m_id == object->m_id)
            return 0;
        setInitialPosition();
    }
    m_target.m_set = -1;
    m_target.m_id = -1;
    m_target.m_position.x = 0.0f;
    m_target.m_position.y = 0.0f;
    m_target.m_position.z = 0.0f;
    m_target.m_range = 0.0f;
    m_target.m_radius = 0.0f;
    float range = 0.0f;
    regroupTransports(object->m_type == 'P' ? object->m_id : -1);
    resetWaitTimes();
    if (m_isInFormation == 0) {
        releaseUnitsInRange(object);
        if (m_isInFormation == 0) {
            range = m_smallestUnitRange;
            chooseFirstUnits(object);
        }
    }
    m_target.m_id = object->m_id;
    m_target.m_set = 1;
    m_target.m_position = object->getPositionVector();
    m_target.m_range = range;
    RGE_Master_Static_Object *master = object->m_master;
    m_target.m_radius = sqrtf(master->m_radiusX * master->m_radiusX + master->m_radiusY * master->m_radiusY);
    if (moveToPlace(object, x, y, range, 0, 0, 0) == 1) {
        m_currentCommand = 9;
        m_groupFlags = (m_groupFlags & ~8) | 0x10;
        return 1;
    }
    m_target.m_set = -1;
    m_target.m_id = -1;
    m_target.m_position.x = 0.0f;
    m_target.m_position.y = 0.0f;
    m_target.m_position.z = 0.0f;
    m_target.m_range = 0.0f;
    m_target.m_radius = 0.0f;
    return 0;
}

// 0x7dad40
int BUnitGroup::giveGroupOrder(int order, RGE_Static_Object *target, float x, float y, float range)
{
    m_target.m_set = -1;
    m_target.m_id = -1;
    m_target.m_position.x = 0.0f;
    m_target.m_position.y = 0.0f;
    m_target.m_position.z = 0.0f;
    m_target.m_range = 0.0f;
    m_target.m_radius = 0.0f;
    regroupTransports(-1);
    resetWaitTimes();
    if (moveToPlace(target, x, y, range, 0, 1, 0) == 0)
        return 0;
    if (target == NULL) {
        m_target.m_set = -1;
        m_target.m_id = -1;
        m_target.m_position.x = 0.0f;
        m_target.m_position.y = 0.0f;
        m_target.m_position.z = 0.0f;
        m_target.m_range = 0.0f;
        m_target.m_radius = 0.0f;
        m_target.m_position.x = x;
        m_target.m_position.z = y;
        m_target.m_range = range;
    } else {
        m_target.m_id = target->m_id;
        m_target.m_set = 1;
        m_target.m_position = target->getPositionVector();
        m_target.m_range = range + 2.0f;
        RGE_Master_Static_Object *master = target->m_master;
        m_target.m_radius = sqrtf(master->m_radiusX * master->m_radiusX + master->m_radiusY * master->m_radiusY);
    }
    m_currentCommand = order;
    return 1;
}

// 0x7daee0
int BUnitGroup::sendUnits(int order, RGE_Static_Object *target, float x, float y, float range)
{
    m_target.m_set = -1;
    m_target.m_id = -1;
    m_target.m_position.x = 0.0f;
    m_target.m_position.y = 0.0f;
    m_target.m_position.z = 0.0f;
    m_target.m_range = 0.0f;
    m_target.m_radius = 0.0f;
    regroupTransports(-1);
    resetWaitTimes();
    findLeader();
    if (m_leader == NULL) {
        m_groupFlags |= 0x40;
        return 0;
    }
    if (target == NULL) {
        m_target.m_set = -1;
        m_target.m_id = -1;
        m_target.m_position.x = 0.0f;
        m_target.m_position.y = 0.0f;
        m_target.m_position.z = 0.0f;
        m_target.m_range = 0.0f;
        m_target.m_radius = 0.0f;
        m_target.m_position.x = x;
        m_target.m_position.z = y;
        m_target.m_range = range;
        m_target.m_radius = 0.0f;
    } else {
        m_target.m_id = target->m_id;
        m_target.m_set = 1;
        m_target.m_position = target->getPositionVector();
        m_target.m_range = range + 2.0f;
        RGE_Master_Static_Object *master = target->m_master;
        m_target.m_radius = sqrtf(master->m_radiusX * master->m_radiusX + master->m_radiusY * master->m_radiusY);
    }
    UnitPath path;
    TerrainRegionMap *regions = g_game->world->m_regionMaps->findFor(m_leader->m_master);
    if (regions != NULL) {
        // TODO(decomp): the leader's owner (+0x10) goes where the search
        // takes a word it does not read.
        regions->findPath(&path, m_leader->m_x, m_leader->m_y, x, y, m_leader->m_master->m_radiusX + m_target.m_radius,
                          range, (int)m_leader->m_owner, 0, NULL);
    } else {
        g_pathingSystem.findPath((int)m_leader->m_x, (int)m_leader->m_y, (int)x, (int)y,
                                 (RGE_Moving_Object *)m_leader, range, m_target.m_id, NULL, -1, -1, &path, 0);
    }
    for (int i = 0; i < m_unitCount; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
        if (unit != NULL) {
            UnitPath *copy = g_game->world->newPath();
            if (copy != NULL) {
                for (int j = unit != m_leader ? 1 : 0; j < path.m_pointCount; j++)
                    copy->appendPoint(*path.getPoint(j));
                if (copy->m_pointCount > 1)
                    unit->setGroupPath(copy, m_target.m_id, range, 2);
                else
                    g_game->world->deletePath(copy);
                unit->interactWith(target, x, y, 1.0f);
            }
        }
    }
    m_currentCommand = order;
    m_groupFlags |= 0x40;
    return 1;
}

// 0x7db2a0
// 0.976: the executable keeps the flags of a path in a register across the
// choice of bit 5 and the store once; the calls, tests and stores match.
int BUnitGroup::moveToPlace(RGE_Static_Object *target, float x, float y, float range, int flagged, int forgetTarget,
                             int flag20)
{
    if (forgetTarget == 1) {
        m_target.m_set = -1;
        m_target.m_id = -1;
        m_target.m_position.x = 0.0f;
        m_target.m_position.y = 0.0f;
        m_target.m_position.z = 0.0f;
        m_target.m_range = 0.0f;
        m_target.m_radius = 0.0f;
    }
    regroupTransports(-1);
    resetWaitTimes();
    if (FUN_007d8400() == 1)
        return sendUnits(1, target, x, y, range);
    if (m_maxVelocityForward < 1e-7f)
        return 0;
    UnitPath *path = g_game->world->newPath();
    if (path == NULL)
        return 0;
    path->appendPoint(m_position);
    if (m_waypointCount > 0) {
        for (int i = 0; i < m_waypointCount; i++)
            path->appendPoint(m_waypoints[i]);
        m_waypointCount = 0;
    }
    Vector3 goal(x, m_desiredHeight, y);
    path->appendPoint(goal);
    if (flagged == 0) {
        path->m_flags = (path->m_flags & ~0x21) | 2;
    } else {
        if (flag20 != 0)
            path->m_flags = path->m_flags | 0x20 | 1;
        else
            path->m_flags = (path->m_flags & ~0x20) | 1;
        Vector3 offset = m_position - goal;
        offset.y = 0.0f;
        if (offset.length() < 5.0f)
            path->m_flags &= ~2;
        else
            path->m_flags |= 2;
    }
    path->computeLength();
    m_path->reset();
    m_path->setPath(path, range, target != NULL ? target->m_id : -1);
    m_path->m_waypointLevel = 2;
    resetUnitMoves();
    for (int i = 0; i < m_unitCount; i++) {
        BaseWorld *world = g_game->world.get();
        RGE_Static_Object *unit = world->getObject(m_units[i]);
        if (unit != NULL && unit->getUnitAI() != NULL)
            unit->getUnitAI()->clearNotifies(world->m_worldTime);
    }
    m_target.m_position.x = x;
    m_currentCommand = 1;
    m_target.m_position.z = y;
    if (m_isInFormation == 0) {
        if (!getFlag(1)) {
            if ((float)g_game->world->m_players[m_owner]->m_minColumnDistance >= path->m_length) {
                buildFormation(2);
                m_groupFlags |= 0x100;
                return 1;
            }
            buildFormation(1);
        }
        m_groupFlags |= 0x100;
        return 1;
    }
    if (!getFlag(1))
        buildFormation(m_chosenFormation);
    return 1;
}

// 0x7db640
// Stops: the command and the target cleared (clearCommand), the transport
// ships regrouped and the waits reset; out of formation, each unit's move
// reset and every unit let go of (removeAllUnits). 1.
int BUnitGroup::stopUnits()
{
    clearCommand();
    regroupTransports(-1);
    resetWaitTimes();
    if (m_isInFormation == 0) {
        resetUnitMoves();
        removeAllUnits();
    }
    return 1;
}

// 0x7db680
// In formation, the formation turned about its up by an angle (radians):
// the target cleared, the transport ships regrouped, the waits reset, each
// unit's move reset and the places passed forgotten, then the turn (bit 1
// of +0xfc) and every place's state 0. 0 out of formation.
int BUnitGroup::rotateFormation(float angle)
{
    if (m_formation != NULL && m_isInFormation != 0) {
        m_target.m_set = -1;
        m_target.m_id = -1;
        m_target.m_position.x = 0.0f;
        m_target.m_position.y = 0.0f;
        m_target.m_position.z = 0.0f;
        m_target.m_range = 0.0f;
        m_target.m_radius = 0.0f;
        regroupTransports(-1);
        resetWaitTimes();
        resetUnitMoves();
        m_storedPositions.clear();
        rotateAboutUp(angle);
        m_groupFlags |= 2;
        m_formation->setSlotStates(0);
        return 1;
    }
    return 0;
}

// 0x7db740
// 0.923: the executable keeps the group in another register first
// (layout only).
int BUnitGroup::isComputerPlayer()
{
    return g_game->world->m_players[m_owner]->isComputer();
}

// 0x7db770
int BUnitGroup::hasUnit(int unitId)
{
    return unitIndex(unitId) != -1;
}

// 0x7db790
int formationCategory(RGE_Static_Object *unit, RGE_Static_Object *target)
{
    if (unit == NULL)
        return -1;
    if (unit->m_master->m_masterType == 70 &&
        static_cast<TRIBE_Master_Combat_Object *>(unit->m_master)->m_heroMode > 0)
        return 3;
    if (target != NULL && unit->m_master->m_objectClass == 13 && unit->m_owner->isComputer() == 0 &&
        (unit->m_master->m_id == 0x23 || unit->m_master->m_id == 0x1a6 || unit->m_master->m_id == 0x224) &&
        target->m_type == 80)
        return 0;
    short id = unit->m_master->m_id;
    if (id == 0x20f || id == 0x210 || id == 0x450)
        return 0;
    if (id == 0x211 || id == 0x214 || id == 0x44f)
        return 1;
    if (id == 0x1a4 || id == 0x2b3)
        return 3;
    switch (unit->m_master->m_objectClass) {
    case 0:
    case 0x16:
    case 0x17:
    case 0x1a:
    case 0x24:
    case 0x2c:
    case 0x37:
        return 2;
    case 1:
    case 2:
    case 4:
    case 0xd:
    case 0x11:
    case 0x12:
    case 0x13:
    case 0x14:
    case 0x15:
    case 0x23:
    case 0x2b:
    case 0x33:
    case 0x36:
    case 0x3a:
    case 0x3b:
    case 0x3d:
        return 3;
    case 6:
    case 0x19:
    case 0x1c:
    case 0x2d:
    case 0x2e:
    case 0x32:
    case 0x38:
        return 1;
    case 0xc:
    case 0x18:
    case 0x2f:
    case 0x39:
        return 0;
    default:
        return -1;
    }
}

// The tables countTypes works in (0xafc9b8 and 0xafca80, one behind the
// other).
static int s_types[50];
static int s_typeCounts[50];

// 0x7db8f0
void BUnitTypeStatistic::countTypes()
{
    for (int i = 0; i < 50; i++)
        s_typeCounts[i] = 0;
    int types = 0;
    for (int i = 0; i < m_unitCount; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
        if (unit == NULL)
            continue;
        int j;
        for (j = 0; j < types; j++) {
            if (s_types[j] == unit->m_master->m_id)
                break;
        }
        if (j < types) {
            s_typeCounts[j]++;
        } else {
            // TODO(decomp): a fifty-first master is written past s_types
            // (into s_typeCounts[0]) before the loop stops, as in the
            // executable.
            s_types[types] = unit->m_master->m_id;
            s_typeCounts[types] = 1;
            types++;
            if (types > 50)
                break;
        }
    }
    memcpy_s(m_types, sizeof(m_types), s_types, sizeof(s_types));
    memcpy_s(m_typeCounts, sizeof(m_typeCounts), s_typeCounts, sizeof(s_typeCounts));
    m_typeCount = types;
}

// 0x425a70 (static initialiser 520)
// The places createPerimeter lays out for a category (0xafc0c8, sixty; the
// executable's table has no initializer of its own).
static Vector3 s_perimeter[60];

// 0x7db9e0
int BFormation::createPerimeter(BUnitGroup *group)
{
    if (group == NULL || group->m_unitCount <= 0)
        return 0;
    float spacing = group->m_desiredSpacing;
    Vector3 low;
    Vector3 high;
    float minX = -spacing / 2.0f;
    float minZ = -spacing / 2.0f;
    float maxX = spacing / 2.0f;
    float maxZ = spacing / 2.0f;
    for (int i = 0; i < m_slotRoom; i++)
        m_slots[i].m_active = 0;
    m_slotCount = 0;
    // The categories from 3 down to 0, each about the ones before.
    for (int category = 3; category >= 0; category--) {
        BUnitTypeStatistic *entry = group->m_unitTypes.find(category);
        if (entry == NULL || entry->m_unitCount <= 0)
            continue;
        if (entry->m_unitCount + m_slotCount > m_slotRoom && resize(entry->m_unitCount + m_slotCount) == 0)
            continue;
        if (m_slotCount == 0) {
            if (entry->m_unitCount == 1) {
                s_perimeter[0].x = 0.0f;
                s_perimeter[0].y = 0.0f;
                s_perimeter[0].z = 0.0f;
                minZ = 0.0f;
                minX = 0.0f;
                maxZ = 0.0f;
                maxX = 0.0f;
            } else {
                spacing = group->m_desiredSpacing;
                low.x = -spacing / 2.0f;
                low.z = -spacing / 2.0f;
                high.x = spacing / 2.0f;
                high.z = spacing / 2.0f;
                placeOnPerimeter(group, entry->m_unitCount, s_perimeter, 60, &low, &high, spacing);
                minZ = low.z;
                minX = low.x;
                maxZ = high.z;
                maxX = high.x;
            }
        } else {
            spacing = group->m_desiredSpacing;
            low.x = minX - spacing;
            low.z = minZ - spacing;
            high.x = spacing + maxX;
            high.z = spacing + maxZ;
            placeOnPerimeter(group, entry->m_unitCount, s_perimeter, 60, &low, &high, spacing);
            minZ = low.z;
            minX = low.x;
            maxZ = high.z;
            maxX = high.x;
        }
        int k;
        for (k = 0; k < entry->m_unitCount; k++) {
            int slot = m_slotCount + k;
            m_slots[slot].m_unitId = -1;
            m_slots[slot].m_offset = s_perimeter[k];
            m_slots[slot].m_desiredTransformPosition.x = 0.0f;
            m_slots[slot].m_desiredTransformPosition.y = 0.0f;
            m_slots[slot].m_desiredTransformPosition.z = 0.0f;
            m_slots[slot].m_transformPosition.x = 0.0f;
            m_slots[slot].m_transformPosition.y = 0.0f;
            m_slots[slot].m_transformPosition.z = 0.0f;
            m_slots[slot].m_time = g_game->world->m_worldTime;
            m_slots[slot].m_state = 0;
            m_slots[slot].m_depth = 0;
            m_slots[slot].m_positionFilled = 0;
            m_slots[slot].m_active = 1;
            m_slots[slot].m_desiredCategory = category;
            m_slots[slot].m_desiredSubCategory = -1;
        }
        m_slotCount += entry->m_unitCount;
    }
    m_lineCount = 0;
    m_type = 4;
    m_transformKind = 1;
    m_width = (int)(maxX - minX);
    // TODO(decomp): the original's doing: one conversion of maxX - minX stored as
    // the width and the depth (0x7dbd50, 0x7dbd53).
    m_depth = (int)(maxX - minX);
    moveBehind(0.0f);
    createLines(group);
    int turned = 0;
    transform(group, &turned, 0);
    if (turned == 0) {
        clearSlots();
        assignUnits(group);
    }
    return 1;
}

// 0x7dbdb0
// The categories and the flank held in one-element
// arrays (lever ag).
// The calls (16 each), the tests and the stores follow the
// executable's; it keeps the counters and the category's entry in other
// frame slots and registers, stores the type in each branch and keeps the
// flank's two stores apart (layout only; two attempts). The
// widths' test in the executable's sense (a NaN length splits).
// Both if/else pairs written with the executable's
// fall-through first (`columnRatio != -1` splits by line; the wide enough
// case first, a NaN length still splits).
// 0.923, `slot` declared first (declup; constant-initialised,
// no earlier use of the name): the rest as above.
int BFormation::createColumnLine(BUnitGroup *group, int columnRatio, int lineRatio, BFormation *previous, int staggered,
                                 int flanked)
{
    int slot = 0;
    if (group == NULL || group->m_unitCount <= 0)
        return 0;
    if (columnRatio <= 0 && lineRatio <= 0)
        return 0;
    int categories[1] = {0};
    int widest = -1;
    float centre = 0.0f;
    int width[4] = {0, 0, 0, 0};
    BUnitTypeStatisticManager *stats = &group->m_unitTypes;
    int depth[4] = {0, 0, 0, 0};
    float widestLength = 0.0f;
    for (int c = 0; c < 4; c++) {
        BUnitTypeStatistic *entry = stats->find(c);
        if (entry != NULL && entry->m_unitCount > 0) {
            categories[0]++;
            if (columnRatio != -1)
                splitLine(entry->m_unitCount, &width[c], &depth[c]);
            else
                splitColumn(entry->m_unitCount, &width[c], &depth[c]);
            if (widest == -1 || (float)width[c] * entry->m_desiredSpacing > widestLength) {
                widestLength = (float)width[c] * entry->m_desiredSpacing;
                widest = c;
            }
        }
    }
    if (widest != -1 && categories[0] > 1) {
        for (int c = 0; c < 4; c++) {
            if (c == widest)
                continue;
            BUnitTypeStatistic *entry = stats->find(c);
            if (entry == NULL || entry->m_unitCount <= 0)
                continue;
            float length = (float)entry->m_unitCount * entry->m_desiredSpacing;
            if (widestLength >= length) {
                width[c] = entry->m_unitCount;
                depth[c] = 1;
            } else {
                depth[c] = (int)ceil(length / widestLength);
                if (depth[c] <= 0)
                    depth[c] = 1;
                width[c] = entry->m_unitCount / depth[c];
                if (entry->m_unitCount % depth[c] > 0)
                    width[c]++;
                while (width[c] * depth[c] - entry->m_unitCount > width[c] && depth[c] > 1)
                    depth[c]--;
            }
        }
    }
    int maxWidth = 0;
    int lines = 0;
    for (int c = 0; c < 4; c++) {
        if (width[c] > maxWidth)
            maxWidth = width[c];
        lines += depth[c];
    }
    if (lines * maxWidth > m_slotRoom && resize(lines * maxWidth) == 0)
        return 0;
    if (lines > m_lineRoom && resizeLines(lines) == 0)
        return 0;
    for (int i = 0; i < m_slotRoom; i++)
        m_slots[i].m_active = 0;
    m_slotCount = 0;
    if (columnRatio != -1)
        m_type = 1;
    else if (flanked == 1)
        m_type = 8;
    else
        m_type = staggered == 1 ? 7 : 2;
    m_transformKind = 0;
    m_width = maxWidth;
    m_depth = lines;
    m_lineCount = lines;
    int line = 0;
    float distanceBack = centre;
    float lastSpacing = centre;
    for (int c = 0; c < 4; c++) {
        BUnitTypeStatistic *entry = stats->find(c);
        if (entry == NULL || entry->m_typeCount <= 0)
            continue;
        Vector3 back(0.0f, 0.0f, -1.0f);
        for (int i = 0; i < 50; i++)
            s_placedOfType[i] = 0;
        Vector3 origin;
        int type = entry->m_typeCount != 1 ? 0 : -1;
        Vector3 step = back * entry->m_desiredSpacing;
        if (staggered == 1) {
            step.x = step.x * 2.0f;
            step.y = step.y * 2.0f;
            step.z = step.z * 2.0f;
        }
        if (distanceBack > 1e-7f && lastSpacing > 1e-7f && entry->m_desiredSpacing > lastSpacing)
            distanceBack += entry->m_desiredSpacing - lastSpacing;
        for (int row = 0; row < depth[c]; row++) {
            int count = width[c];
            if (depth[c] > 1 && row == depth[c] - 1)
                count = entry->m_unitCount - width[c] * (depth[c] - 1);
            Vector3 position = step * (float)(count / 2) + origin;
            if (staggered == 1) {
                if ((line & 1) == 0)
                    position -= step / 4.0f;
                else
                    position += step / 4.0f;
            } else if ((count & 1) == 0) {
                position -= step / 2.0f;
            }
            m_lines[line].clear();
            m_lines[line].setSize(count, line);
            m_lines[line].m_distanceBack = distanceBack;
            for (int k = 0; k < count; k++) {
                m_slots[slot].m_unitId = -1;
                m_slots[slot].m_offset = position;
                if (flanked == 1) {
                    float flank[1] = {5.0f / 2.0f - (5.0f - 3.0f) / 2.0f * (float)line / (float)lines};
                    if (centre > m_slots[slot].m_offset.z)
                        m_slots[slot].m_offset.z = m_slots[slot].m_offset.z - flank[0];
                    else
                        m_slots[slot].m_offset.z = flank[0] + m_slots[slot].m_offset.z;
                }
                m_slots[slot].m_desiredTransformPosition.x = 0.0f;
                m_slots[slot].m_desiredTransformPosition.y = 0.0f;
                m_slots[slot].m_desiredTransformPosition.z = 0.0f;
                m_slots[slot].m_transformPosition.x = 0.0f;
                m_slots[slot].m_transformPosition.y = 0.0f;
                m_slots[slot].m_transformPosition.z = 0.0f;
                m_slots[slot].m_time = g_game->world->m_worldTime;
                m_slots[slot].m_state = 0;
                m_slots[slot].m_depth = line;
                m_slots[slot].m_positionFilled = 0;
                m_slots[slot].m_active = 1;
                m_slots[slot].m_desiredCategory = c;
                m_slots[slot].m_desiredSubCategory = type > -1 ? entry->m_types[type] : -1;
                m_lines[line].setIndex(k, slot);
                position.x = position.x - step.x;
                slot++;
                position.y = position.y - step.y;
                position.z = position.z - step.z;
                if (type > -1) {
                    s_placedOfType[type]++;
                    if (entry->m_typeCount != 2 || k < count - 1)
                        type++;
                    if (type >= entry->m_typeCount)
                        type = 0;
                    if (s_placedOfType[type] >= entry->m_typeCounts[type]) {
                        int first = type;
                        type++;
                        if (type >= entry->m_typeCount)
                            type = 0;
                        while (type != first) {
                            if (s_placedOfType[type] < entry->m_typeCounts[type])
                                break;
                            type++;
                            if (type >= entry->m_typeCount)
                                type = 0;
                        }
                        if (type == first)
                            type = -1;
                    }
                }
            }
            m_slotCount += count;
            line++;
            lastSpacing = entry->m_desiredSpacing;
            if (staggered != 0)
                lastSpacing = lastSpacing * 2.0f;
            distanceBack = lastSpacing + distanceBack;
        }
    }
    int mode = 0;
    if ((m_type == 2 || m_type == 8 || m_type == 7) && previous->m_type == 1)
        mode = 1;
    int turned = 0;
    transform(group, &turned, mode);
    if (turned == 0) {
        clearSlots();
        if (m_placedCount > 0 && previous != NULL && mode == 1) {
            assignUnitsFromLine(group, previous);
            return 1;
        }
        assignUnits(group);
    }
    return 1;
}

// 0x7dc5c0
void BUnitGroup::createAttackFormation(BAttackPlan *places)
{
    if (places == NULL)
        return;
    if (m_previousFormation != NULL)
        delete m_previousFormation;
    m_previousFormation = m_formation;
    m_formation = new BFormation();
    if (m_formation == NULL) {
        if (m_previousFormation != NULL)
            delete m_previousFormation;
        m_previousFormation = NULL;
        return;
    }
    m_formation->createFromPlaces(this, places, m_previousFormation);
}

// 0x7dc6c0
// 0.916, the unit held in a one-element array (lever ag).
// As the executable, but for the loop's pointer (the executable's
// points at the place's +0xc) and a frame slot. Layout only.
int BFormation::createFromPlaces(BUnitGroup *group, BAttackPlan *places, BFormation *previous)
{
    if (group == NULL || group->m_unitCount <= 0 || places == NULL)
        return 0;
    if (places->m_count > m_slotRoom && resize(places->m_count) == 0)
        return 0;
    for (int i = 0; i < m_slotRoom; i++)
        m_slots[i].m_active = 0;
    m_slotCount = 0;
    m_width = -1;
    m_depth = -1;
    m_type = 6;
    m_lineCount = 0;
    m_transformKind = 2;
    int i;
    for (i = 0; i < places->m_count; i++) {
        BAttackPlace *place = &places->m_places[i];
        RGE_Static_Object *unit[1] = {g_game->world->getObject(place->m_unitId)};
        if (unit[0] == NULL)
            continue;
        m_slots[i].m_unitId = place->m_unitId;
        m_slots[i].m_offset = place->m_offset;
        m_slots[i].m_desiredTransformPosition = place->m_position;
        m_slots[i].m_transformPosition = place->m_position;
        m_slots[i].m_placed = 1;
        m_slots[i].m_time = g_game->world->m_worldTime;
        m_slots[i].m_state = 0;
        m_slots[i].m_depth = place->unk_0x24;
        m_slots[i].m_positionFilled = 1;
        m_slots[i].m_active = 1;
        m_slots[i].m_desiredCategory = formationCategory(unit[0], NULL);
        m_slots[i].m_desiredSubCategory = -1;
    }
    m_slotCount = places->m_count;
    int turned = 0;
    transform(group, &turned, 0);
    return 1;
}

// 0x7dc890
int BFormation::createFromUnits(BUnitGroup *group)
{
    if (group == NULL || group->m_unitCount <= 0)
        return 0;
    if (group->m_unitCount > m_slotRoom && resize(group->m_unitCount) == 0)
        return 0;
    for (int i = 0; i < m_slotRoom; i++)
        m_slots[i].m_active = 0;
    m_slotCount = 0;
    m_width = -1;
    m_depth = -1;
    m_type = 0;
    m_lineCount = 0;
    m_transformKind = 3;
    int *units = group->m_units;
    for (int i = 0; i < group->m_unitCount; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(units[i]);
        if (unit != NULL) {
            m_slots[i].m_unitId = units[i];
            m_slots[i].m_offset = unit->getPositionVector() - *(Vector3 *)group->getPosition();
            m_slots[i].m_desiredTransformPosition = unit->getPositionVector();
            m_slots[i].m_transformPosition = unit->getPositionVector();
            m_slots[i].m_placed = 1;
            m_slots[i].m_time = g_game->world->m_worldTime;
            m_slots[i].m_state = 0;
            m_slots[i].m_depth = 0;
            m_slots[i].m_positionFilled = 1;
            m_slots[i].m_active = 1;
            m_slots[i].m_desiredCategory = formationCategory(unit, NULL);
            m_slots[i].m_desiredSubCategory = -1;
        }
    }
    m_slotCount = group->m_unitCount;
    clampOffsets(5.0f);
    if (group->m_isInFormation == 1)
        group->m_groupFlags &= ~0x100;
    return 1;
}

// 0x7dcaa0
int BFormation::createLines(BUnitGroup *group)
{
    int lineSlots[70][70];
    float lineX[70];
    int lineSizes[70];
    int lines = 0;
    for (int i = 0; i < m_slotCount; i++) {
        int j;
        for (j = 0; j < lines; j++) {
            if (fabs(lineX[j] - m_slots[i].m_offset.x) < 1e-7f) {
                lineSlots[j][lineSizes[j]] = i;
                lineSizes[j]++;
                break;
            }
        }
        if (j < lines)
            continue;
        lineSizes[lines] = 1;
        lineX[lines] = m_slots[i].m_offset.x;
        lineSlots[lines][0] = i;
        lines++;
    }
    if (lines > m_lineRoom && resizeLines(lines) == 0)
        return 0;
    m_lineCount = lines;
    for (int line = 0; line < m_lineCount; line++) {
        m_lines[line].clear();
        m_lines[line].setSize(lineSizes[line], line);
        for (int k = 0; k < lineSizes[line]; k++)
            m_lines[line].setIndex(k, lineSlots[line][k]);
    }
    return 1;
}

// 0x7dcc40
// 0.945: the calls, the tests and the stores follow the executable's; the
// counters sit in other frame slots and -1 for no category comes from a
// register (layout only; two attempts).
int BFormation::createBox(BUnitGroup *group, BFormation *previous)
{
    if (group == NULL || group->m_unitCount <= 0)
        return 0;
    // As many lines as it takes for lines of 1, 2, 3... units to hold them.
    int side = 0;
    int left = group->m_unitCount;
    int length = 1;
    do {
        left -= length;
        side++;
        length++;
    } while (left > 0);
    if (side * side > m_slotRoom && resize(side * side) == 0)
        return 0;
    if (side > m_lineRoom && resizeLines(side) == 0)
        return 0;
    for (int i = 0; i < m_slotRoom; i++)
        m_slots[i].m_active = 0;
    m_slotCount = 0;
    m_type = 3;
    m_transformKind = 0;
    m_width = side;
    m_depth = side;
    m_lineCount = side;
    int slot = 0;
    int used = 0;
    BUnitTypeStatistic *entry = NULL;
    for (int line = 0; line < m_lineCount; line++) {
        int count = line + 1;
        if (m_lineCount > 1 && line == m_lineCount - 1)
            count = group->m_unitCount - slot;
        m_lines[line].clear();
        m_lines[line].setSize(count, line);
        Vector3 origin;
        Vector3 back(0.0f, 0.0f, -1.0f);
        Vector3 step = back * group->m_desiredSpacing;
        Vector3 position = step * (float)(count / 2) + origin;
        if ((count & 1) == 0)
            position -= step / 2.0f;
        for (int k = 0; k < count; k++) {
            // The categories' units in turn, 0 to 3.
            if (entry == NULL || used >= entry->m_unitCount) {
                int category = 0;
                used = 0;
                if (entry != NULL) {
                    category = entry->m_category + 1;
                    entry = NULL;
                }
                while (category < 4 &&
                       ((entry = group->m_unitTypes.find(category)) == NULL || entry->m_unitCount <= 0)) {
                    category++;
                    entry = NULL;
                }
            }
            m_slots[slot].m_unitId = -1;
            m_slots[slot].m_offset = position;
            m_slots[slot].m_desiredTransformPosition.x = 0.0f;
            m_slots[slot].m_desiredTransformPosition.y = 0.0f;
            m_slots[slot].m_desiredTransformPosition.z = 0.0f;
            m_slots[slot].m_transformPosition.x = 0.0f;
            m_slots[slot].m_transformPosition.y = 0.0f;
            m_slots[slot].m_transformPosition.z = 0.0f;
            m_slots[slot].m_time = g_game->world->m_worldTime;
            m_slots[slot].m_state = 0;
            m_slots[slot].m_depth = line;
            m_slots[slot].m_positionFilled = 0;
            m_slots[slot].m_active = 1;
            if (entry != NULL)
                m_slots[slot].m_desiredCategory = entry->m_category;
            else
                m_slots[slot].m_desiredCategory = -1;
            m_slots[slot].m_desiredSubCategory = -1;
            m_lines[line].setIndex(k, slot);
            used++;
            slot++;
            position.x = position.x - step.x;
            position.y = position.y - step.y;
            position.z = position.z - step.z;
        }
    }
    m_slotCount = group->m_unitCount;
    int turned = 0;
    transform(group, &turned, 0);
    if (turned == 0) {
        clearSlots();
        assignUnits(group);
    }
    return 1;
}

// 0x7dd020
int BFormation::createFromUnitsBehind(BUnitGroup *group)
{
    if (group == NULL || group->m_unitCount <= 0)
        return 0;
    if (group->m_unitCount > m_slotRoom && resize(group->m_unitCount) == 0)
        return 0;
    for (int i = 0; i < m_slotRoom; i++)
        m_slots[i].m_active = 0;
    m_slotCount = 0;
    m_width = -1;
    m_depth = -1;
    m_type = 5;
    m_lineCount = 0;
    m_transformKind = 1;
    int *units = group->m_units;
    for (int i = 0; i < group->m_unitCount; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(units[i]);
        if (unit != NULL) {
            m_slots[i].m_unitId = units[i];
            m_slots[i].m_offset = unit->getPositionVector() - *(Vector3 *)group->getPosition();
            m_slots[i].m_desiredTransformPosition = unit->getPositionVector();
            m_slots[i].m_transformPosition = unit->getPositionVector();
            m_slots[i].m_placed = 1;
            m_slots[i].m_time = g_game->world->m_worldTime;
            m_slots[i].m_state = 0;
            m_slots[i].m_depth = 0;
            m_slots[i].m_positionFilled = 1;
            m_slots[i].m_active = 1;
            m_slots[i].m_desiredCategory = formationCategory(unit, NULL);
            m_slots[i].m_desiredSubCategory = -1;
        }
    }
    m_slotCount = group->m_unitCount;
    moveBehind(0.5f);
    clampOffsets(5.0f);
    return 1;
}

// The units refillSlots gave places in its pass (0xafc690, 200 of
// them; 0xafc9b0 their number).
static int s_refilledUnits[200];
static int s_refilledCount;

// 0x7dd230
void BFormation::refillSlots(BUnitGroup *group)
{
    if (group == NULL)
        return;
    s_refilledCount = 0;
    for (int i = 0; i < m_slotCount; i++) {
        if (m_slots[i].m_active == 0)
            continue;
        RGE_Static_Object *unit = g_game->world->getObject(m_slots[i].m_unitId);
        if (m_slots[i].m_unitId != -1 && unit != NULL && unit->m_hitPoints >= 1.0f)
            continue;
        int unitId = group->closestUnitForSlot(&m_slots[i].m_transformPosition, m_slots[i].m_desiredCategory,
                                               s_refilledUnits, s_refilledCount, this, m_slots[i].m_depth);
        if (unitId == -1) {
            m_slots[i].m_unitId = -1;
            m_slots[i].m_positionFilled = 0;
        } else {
            int held = findUnit(unitId);
            if (held != -1) {
                m_slots[held].m_unitId = -1;
                m_slots[held].m_positionFilled = 0;
            }
            m_slots[i].m_unitId = unitId;
            m_slots[i].m_positionFilled = 1;
            s_refilledUnits[s_refilledCount++] = m_slots[i].m_unitId;
        }
    }
}

// 0x7dd350
void BUnitGroup::findLeader()
{
    float nearest = FLT_MAX;
    m_leader = NULL;
    for (int i = 0; i < m_unitCount; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
        if (unit != NULL) {
            Vector3 offset = unit->getPositionVector() - m_position;
            if (offset.length() < nearest) {
                m_leader = unit;
                nearest = offset.length();
            }
        }
    }
}

// 0x7dd480
// TODO(decomp): the walk goes on while the segment's length passes
// fabs(length) >= 0 (only a NaN stops it), as in the executable.
int BStoredPositionList::pointAlong(BUnitGroup *unused, float distance, Vector3 *position, Vector3 *forward, Vector3 *side)
{
    position->x = 0.0f;
    position->y = 0.0f;
    position->z = 0.0f;
    forward->x = 0.0f;
    forward->y = 0.0f;
    forward->z = 0.0f;
    side->x = 0.0f;
    side->y = 0.0f;
    side->z = 0.0f;
    if (m_count <= 1)
        return 0;
    BStoredPosition *entry = m_head.m_next;
    Vector3 segment = entry->m_next->position() - entry->position();
    segment.y = 0.0f;
    float length = segment.length();
    float travelled = 0.0f;
    while (fabs(length) >= 0.0f) {
        if (travelled + length >= distance) {
            if (distance > 0.0f) {
                *position = segment;
                float t = (distance - travelled) / length;
                position->x = t * position->x;
                position->y = position->y * t;
                position->z = position->z * t;
                position->x = position->x + entry->position().x;
                position->y = entry->position().y + position->y;
                position->z = entry->position().z + position->z;
            } else {
                *position = entry->position();
            }
            *forward = entry->forward() + entry->m_previous->forward();
            forward->x /= 2.0f;
            forward->y /= 2.0f;
            forward->z /= 2.0f;
            float forwardLength = forward->length();
            forward->x /= forwardLength;
            forward->y /= forwardLength;
            forward->z /= forwardLength;
            *side = entry->side() + entry->m_previous->side();
            side->x /= 2.0f;
            side->y /= 2.0f;
            side->z /= 2.0f;
            float sideLength = side->length();
            side->x /= sideLength;
            side->y /= sideLength;
            side->z /= sideLength;
            return 1;
        }
        travelled += length;
        entry = entry->m_next;
        if (entry->m_next == &m_head)
            break;
        segment = entry->m_next->position() - entry->position();
        segment.y = 0.0f;
        length = segment.length();
    }
    return 0;
}

// 0x7dd8a0
int BUnitGroup::formationType()
{
    if (m_formation != NULL)
        return m_formation->m_type;
    return -1;
}

// 0x7dd8c0
int BUnitGroup::testFlag(int bit)
{
    return ((&m_groupFlags)[bit / 32] & (1 << (bit & 0x1f))) != 0;
}

// 0x7dd900
int BFormationLine::getIndex(int position)
{
    if (position >= 0 && position < m_width && m_indices != NULL)
        return m_indices[position];
    return -1;
}

// 0x7dd940
int BFormation::findUnit(int unitId)
{
    for (int i = 0; i < m_slotCount; i++) {
        if (m_slots[i].m_unitId == unitId)
            return i;
    }
    return -1;
}

// 0x7dd970
Vector3 BUnitGroup::unitMoveGoal(int unitId)
{
    int index = unitIndex(unitId);
    if (index == -1)
        return Vector3(0.0f, 0.0f, 0.0f);
    return m_specificMoves[index].goal();
}

// 0x7dd9d0
int BUnitGroup::unitMoveReason(int unitId)
{
    int index = unitIndex(unitId);
    if (index == -1)
        return -1;
    return m_specificMoves[index].m_reason;
}

// 0x7dda20
int BUnitGroup::unitIndex(int unitId)
{
    for (int i = 0; i < m_unitCount; i++) {
        if (m_units[i] == unitId)
            return i;
    }
    return -1;
}

// 0x7dda60
int BUnitTypeStatistic::unitIndex(int unitId)
{
    for (int i = 0; i < m_unitCount; i++) {
        if (m_units[i] == unitId)
            return i;
    }
    return -1;
}

// 0x7dda90
BUnitTypeStatistic *BUnitTypeStatisticManager::find(int category)
{
    for (BUnitTypeStatistic *entry = m_head.m_next; entry != &m_head; entry = entry->m_next) {
        if (entry->m_category == category)
            return entry;
    }
    return NULL;
}

// 0x7ddac0
// The entry of a unit's formation category (by its number; NULL for none).
BUnitTypeStatistic *BUnitTypeStatisticManager::findUnitEntry(int unitId)
{
    RGE_Static_Object *unit = g_game->world->getObject(unitId);
    if (unit != NULL) {
        int category = formationCategory(unit, NULL);
        if (category != -1)
            return find(category);
    }
    return NULL;
}

// 0x7ddb10
// 0.862, the best range held in a one-element array (lever
// ag).
// The tests and the
// result are the executable's; it keeps the best range and entry of the
// step before in registers and picks the entry with a conditional move
// (layout only). Tried: the two tests written apart against the best
// before the step: 0.710; as ternaries, std::max: 0.70-0.79;
// the best first, then the entry against the best before the
// step (the executable's order), with `if` 0.710, with std::max 0.794.
BUnitTypeStatistic *BUnitTypeStatisticManager::largestRange(int includeUsed)
{
    float best[1] = {-1.0f};
    BUnitTypeStatistic *found = NULL;
    for (BUnitTypeStatistic *entry = m_head.m_next; entry != &m_head; entry = entry->m_next) {
        if (entry->m_used == 1 && includeUsed == 0)
            continue;
        if (entry->m_attackRange > best[0]) {
            found = entry;
        }
        if (entry->m_attackRange > best[0])
            best[0] = entry->m_attackRange;
    }
    return found;
}

// 0x7ddb90
int BUnitGroup::unitMoveActive(int unitId)
{
    int index = unitIndex(unitId);
    if (index == -1)
        return 0;
    return m_specificMoves[index].m_active;
}

// 0x7ddbc0
int BUnitGroup::isUnitInPlace(int unitId)
{
    BFormation *formation = m_formation;
    if (formation != NULL) {
        int slot = formation->findUnit(unitId);
        if (slot != -1 && formation->m_slots != NULL && formation->m_slots[slot].m_state == 3)
            return 1;
    }
    return 0;
}

// 0x7ddc00
void BUnitGroup::countMoveFailure(int index)
{
    if (index != -1)
        m_specificMoves[index].m_failures++;
}

// 0x7ddc20
// Exact: the flag's test through groupFlag,
// which shifts +0xfc and tests bit 0 as the executable does.
int BUnitGroup::canUnitsActAlone(int kind)
{
    if (groupFlag(m_groupFlags, 5))
        return 1;
    if (m_currentCommand == 1 && FUN_007ddcf0() == 1)
        return 1;
    if (isMoving() != 1 && isPathPending() != 1) {
        if (m_currentCommand == -1)
            return 1;
        if (kind != 0) {
            if (kind != 1)
                return 1;
            if (m_currentCommand == 9)
                return 1;
        }
    }
    return 0;
}

// 0x7ddc90
int BUnitGroup::isFirstUnit(int unitId)
{
    for (int i = 0; i < m_firstUnitCount; i++) {
        if (m_firstUnits[i] == unitId)
            return 1;
    }
    return 0;
}

// 0x7ddcf0
int BUnitGroup::FUN_007ddcf0()
{
    UnitPath *path = getCurrentPath();
    if (path != NULL && (path->m_flags & 1) != 0)
        return 1;
    return 0;
}

// 0x7ddd10
// Whether a unit (its id) is idle: its action in state 0 to 3, 13 or 14
// and its unit AI (when it has one) carrying out no action (-1).
int BUnitGroup::isUnitIdle(int unitId)
{
    RGE_Static_Object *unit = g_game->world->getObject(unitId);
    if (unit != NULL) {
        int state = unit->getActionState();
        if (state == 0 || state == 1 || state == 2 || state == 13 || state == 3 || state == 14) {
            if (unit->getUnitAI() != NULL && unit->getUnitAI()->getCurrentAction() != -1)
                return 0;
            return 1;
        }
    }
    return 0;
}

// 0x7ddd90
// The load: what save (0x7e5bc0) writes, by the version read. Its type,
// its places (room made for their count) field by field: the fields
// saves of 9.74 to 10.1 had (two words), of 9.75 to 10.11 (a word and a
// vector) and of 9.75 to 9.97 (a word) read and dropped; the desired
// place from 9.76, filled from 9.78, the category and active from 9.86
// (else -1 and 0), a word of 9.97 to 10.1 dropped, the sub-category from
// 10.75 (else -1). Then +0x10 to +0x18, reversed from 9.81; from 9.88 the
// lines (their room, then each); before 9.96 the transform kind 0 and
// the lines' count +0x18; else the kind from 10.03 (a word dropped
// before), the count; a word dropped at 10.13 exactly; the last way faced
// from 10.58.
Result BFormation::load(Stream *stream)
{
    RESULT_CHECK(stream->Read(&m_type, 4));
    RESULT_CHECK(stream->Read(&m_slotCount, 4));
    if (m_slotCount > 0) {
        if (!resize(m_slotCount))
            return Result("", 0, "Failed to resize slots");
        for (int i = 0; i < m_slotCount; i++) {
            RESULT_CHECK(stream->Read(&m_slots[i].m_unitId, 4));
            RESULT_CHECK(stream->Read(&m_slots[i].m_offset, 0xc));
            RESULT_CHECK(stream->Read(&m_slots[i].m_transformPosition, 0xc));
            RESULT_CHECK(stream->Read(&m_slots[i].m_time, 4));
            RESULT_CHECK(stream->Read(&m_slots[i].m_state, 4));
            RESULT_CHECK(stream->Read(&m_slots[i].m_depth, 4));
            if (g_readVersion >= 9.74f && g_readVersion <= 10.1f) {
                int unused;
                RESULT_CHECK(stream->Read(&unused, 4));
                RESULT_CHECK(stream->Read(&unused, 4));
            }
            if (g_readVersion >= 9.75f) {
                if (g_readVersion < 10.11f) {
                    int unused;
                    RESULT_CHECK(stream->Read(&unused, 4));
                    Vector3 unusedVector;
                    RESULT_CHECK(stream->Read(&unusedVector, 0xc));
                }
                if (g_readVersion < 9.97f) {
                    int unused;
                    RESULT_CHECK(stream->Read(&unused, 4));
                }
            }
            if (g_readVersion >= 9.76f) {
                RESULT_CHECK(stream->Read(&m_slots[i].m_desiredTransformPosition, 0xc));
            } else {
                m_slots[i].m_desiredTransformPosition.x = 0.0f;
                m_slots[i].m_desiredTransformPosition.y = 0.0f;
                m_slots[i].m_desiredTransformPosition.z = 0.0f;
            }
            if (g_readVersion >= 9.78f) {
                RESULT_CHECK(stream->Read(&m_slots[i].m_positionFilled, 4));
            } else {
                m_slots[i].m_positionFilled = 0;
            }
            if (g_readVersion >= 9.86f) {
                RESULT_CHECK(stream->Read(&m_slots[i].m_desiredCategory, 4));
                RESULT_CHECK(stream->Read(&m_slots[i].m_active, 4));
            } else {
                m_slots[i].m_desiredCategory = -1;
                m_slots[i].m_active = 0;
            }
            if (g_readVersion >= 9.97f && g_readVersion <= 10.1f) {
                int unused;
                RESULT_CHECK(stream->Read(&unused, 4));
            }
            if (g_readVersion >= 10.75f) {
                RESULT_CHECK(stream->Read(&m_slots[i].m_desiredSubCategory, 4));
            } else {
                m_slots[i].m_desiredSubCategory = -1;
            }
        }
    }
    RESULT_CHECK(stream->Read(&m_placedCount, 4));
    RESULT_CHECK(stream->Read(&m_width, 4));
    RESULT_CHECK(stream->Read(&m_depth, 4));
    if (g_readVersion >= 9.81f) {
        RESULT_CHECK(stream->Read(&m_reversed, 4));
    } else {
        m_reversed = 0;
    }
    if (g_readVersion >= 9.88f) {
        int lineRoom;
        RESULT_CHECK(stream->Read(&lineRoom, 4));
        if (lineRoom > 0) {
            if (!resizeLines(lineRoom))
                return Result("", 0, "Failed to resize lines");
            for (int i = 0; i < lineRoom; i++)
                RESULT_CHECK(m_lines[i].load(stream));
        }
    }
    if (g_readVersion >= 9.96f) {
        if (g_readVersion < 10.03f) {
            int unused;
            RESULT_CHECK(stream->Read(&unused, 4));
            m_transformKind = 0;
        } else {
            RESULT_CHECK(stream->Read(&m_transformKind, 4));
        }
        RESULT_CHECK(stream->Read(&m_lineCount, 4));
    } else {
        m_transformKind = 0;
        m_lineCount = m_depth;
    }
    if (g_readVersion == 10.13f) {
        int unused;
        RESULT_CHECK(stream->Read(&unused, 4));
    }
    if (g_readVersion >= 10.58f)
        RESULT_CHECK(stream->Read(&m_lastForward, 0xc));
    return Result("", 0);
}

// 0x7ded60
// The load: what save (0x7e67a0) writes. Room for the width read (256 for
// none) at the depth read, the indices (the width read of them), the
// attack range from 10.01 and the distance back from 10.75 (else 0).
Result BFormationLine::load(Stream *stream)
{
    int width;
    RESULT_CHECK(stream->Read(&width, 4));
    int depth;
    RESULT_CHECK(stream->Read(&depth, 4));
    if (!setSize(width > 0 ? width : 0x100, depth))
        return Result("", 0, "Failed to allocate line");
    RESULT_CHECK(stream->Read(m_indices, width * 4));
    if (g_readVersion >= 10.01f) {
        RESULT_CHECK(stream->Read(&m_attackRange, 4));
    } else {
        m_attackRange = 0.0f;
    }
    if (g_readVersion >= 10.75f) {
        RESULT_CHECK(stream->Read(&m_distanceBack, 4));
    } else {
        m_distanceBack = 0.0f;
    }
    return Result("", 0);
}

// 0x7df030
// The load: what save (0x7e6a20) writes. Emptied, then the count and each
// place passed added at the end (in the order saved), the length and the
// length wanted. TODO(decomp): an entry whose read fails is not deleted
// (left out of the list), as the executable does.
// Same 0.98, understood: the executable expands the entry's constructor
// (its copy at 0x7d7380) here where this build calls it; the reads, the
// links and the stores match.
Result BStoredPositionList::load(Stream *stream)
{
    clear();
    RESULT_CHECK(stream->Read(&m_count, 4));
    for (int i = 0; i < m_count; i++) {
        BStoredPosition *point = new BStoredPosition;
        if (point != NULL) {
            RESULT_CHECK(stream->Read(&point->m_positionX, 0xc));
            RESULT_CHECK(stream->Read(&point->m_forwardX, 0xc));
            RESULT_CHECK(stream->Read(&point->m_upX, 0xc));
            RESULT_CHECK(stream->Read(&point->m_sideX, 0xc));
            point->m_next = &m_head;
            point->m_previous = m_head.m_previous;
            m_head.m_previous->m_next = point;
            m_head.m_previous = point;
        }
    }
    RESULT_CHECK(stream->Read(&m_length, 4));
    RESULT_CHECK(stream->Read(&m_desiredLength, 4));
    return Result();
}

// 0x7df610
// The load: what save (0x7e6ec0) writes; the range and radius from 9.94
// (else left as they are).
Result BGroupTarget::load(Stream *stream)
{
    RESULT_CHECK(stream->Read(&m_id, 4));
    RESULT_CHECK(stream->Read(&m_set, 4));
    RESULT_CHECK(stream->Read(&m_position, 0xc));
    if (g_readVersion >= 9.94f) {
        RESULT_CHECK(stream->Read(&m_range, 4));
        RESULT_CHECK(stream->Read(&m_radius, 4));
    }
    return Result("", 0);
}

// 0x7df8c0
// Slot 39, the load: what save (slot 38, 0x7e7140) writes, by the version
// read. BMotion's from 9.8; before 9.73 the old load (oldLoad) instead of
// the rest. Its number, player, +0xcc from 10.14 (else -1), its units
// (room made for their count): each one's id, and from 10.11 its move
// (the goal from 10.59, the timer from 10.6, the failures from 11.06,
// the distance from 11.26, the last place from 11.27; else 0) and its
// waiting time from 11.37 (else FLT_MAX); each formation (a flag, then
// a new one loaded); +0xf4 from 10.16 (else 0), +0xf8 from 10.17 (else
// 2), a word of 9.79 to 10.12 dropped, +0xfc to +0x11c, +0x120 from 10.18,
// +0x124 and +0x128 from 10.71 (else 0); the places passed, the
// categories, the waypoints (room made for their count), +0x33c, the
// target after 9.93 (else a word dropped), the attack places (nothing),
// +0x368 from 10.18; from 10.12 the idle timer and the queued orders,
// each added at the end (before, the timer reset and none); +0xe0 from
// 10.68 (else -1; the next number given to groups made past it), +0x39c
// from 10.74, the groups it may merge with from 10.75, the spacing from
// 10.76, the units sent first from 11.3 (else none).
Result BUnitGroup::load(Stream *stream)
{
    if (g_readVersion >= 9.8f)
        RESULT_CHECK(BMotion::load(stream));
    if (g_readVersion < 9.73f) {
        RESULT_CHECK(oldLoad(stream));
        return Result();
    }
    RESULT_CHECK(stream->Read(&m_number, 4));
    RESULT_CHECK(stream->Read(&m_owner, 4));
    if (g_readVersion >= 10.14f) {
        RESULT_CHECK(stream->Read(&m_stance, 4));
    } else {
        m_stance = -1;
    }
    RESULT_CHECK(stream->Read(&m_unitCount, 4));
    if (m_unitCount > 0) {
        if (!resize(m_unitCount))
            return Result("", 0, "Failed to resize units");
        for (int i = 0; i < m_unitCount; i++) {
            RESULT_CHECK(stream->Read(&m_units[i], 4));
            if (g_readVersion >= 10.11f) {
                RESULT_CHECK(stream->Read(&m_specificMoves[i].m_active, 4));
                RESULT_CHECK(stream->Read(&m_specificMoves[i].m_pathId, 4));
                RESULT_CHECK(stream->Read(&m_specificMoves[i].m_reason, 4));
                if (g_readVersion >= 10.59f) {
                    RESULT_CHECK(stream->Read(&m_specificMoves[i].m_goalX, 0xc));
                } else {
                    BGroupSpecificMove *move = &m_specificMoves[i];
                    move->m_goalX = 0.0f;
                    move->m_goalY = 0.0f;
                    move->m_goalZ = 0.0f;
                }
                if (g_readVersion >= 10.6f) {
                    RESULT_CHECK(stream->Read(&m_specificMoves[i].m_timer, 4));
                } else {
                    m_specificMoves[i].m_timer = 0.0f;
                }
                if (g_readVersion >= 11.06f) {
                    RESULT_CHECK(stream->Read(&m_specificMoves[i].m_failures, 4));
                } else {
                    m_specificMoves[i].m_failures = 0;
                }
                if (g_readVersion >= 11.26f) {
                    RESULT_CHECK(stream->Read(&m_specificMoves[i].m_distance, 4));
                } else {
                    m_specificMoves[i].m_distance = 0.0f;
                }
                BGroupSpecificMove *move = &m_specificMoves[i];
                if (g_readVersion >= 11.27f) {
                    RESULT_CHECK(stream->Read(&move->m_lastX, 0xc));
                } else {
                    move->m_lastX = 0.0f;
                    move->m_lastY = 0.0f;
                    move->m_lastZ = 0.0f;
                }
                if (g_readVersion >= 11.37f) {
                    RESULT_CHECK(stream->Read(&m_secondsSinceAttacking[i], 4));
                } else {
                    m_secondsSinceAttacking[i] = FLT_MAX;
                }
            }
        }
    }
    int present;
    RESULT_CHECK(stream->Read(&present, 4));
    if (present == 1) {
        m_previousFormation = new BFormation;
        RESULT_CHECK(m_previousFormation->load(stream));
    }
    RESULT_CHECK(stream->Read(&present, 4));
    if (present == 1) {
        m_formation = new BFormation;
        RESULT_CHECK(m_formation->load(stream));
    }
    if (g_readVersion >= 10.16f) {
        RESULT_CHECK(stream->Read(&m_isInFormation, 4));
    } else {
        m_isInFormation = 0;
    }
    if (g_readVersion >= 10.17f) {
        RESULT_CHECK(stream->Read(&m_chosenFormation, 4));
    } else {
        m_chosenFormation = 2;
    }
    if (g_readVersion >= 9.79f && g_readVersion <= 10.12f)
        RESULT_CHECK(stream->Read(&present, 4));
    RESULT_CHECK(stream->Read(&m_groupFlags, 4));
    RESULT_CHECK(stream->Read(&m_centroid, 0xc));
    RESULT_CHECK(stream->Read(&m_desiredHeight, 4));
    RESULT_CHECK(stream->Read(&m_largestUnitRadius, 4));
    RESULT_CHECK(stream->Read(&m_smallestUnitRadius, 4));
    RESULT_CHECK(stream->Read(&m_desiredSpacing, 4));
    RESULT_CHECK(stream->Read(&m_smallestUnitRange, 4));
    if (g_readVersion >= 10.18f) {
        RESULT_CHECK(stream->Read(&m_smallestRangedUnitRange, 4));
    } else {
        m_smallestRangedUnitRange = 0.0f;
    }
    if (g_readVersion >= 10.71f) {
        RESULT_CHECK(stream->Read(&m_largestUnitRange, 4));
        RESULT_CHECK(stream->Read(&m_largestRangedUnitRange, 4));
    } else {
        m_largestUnitRange = 0.0f;
        m_largestRangedUnitRange = 0.0f;
    }
    RESULT_CHECK(m_storedPositions.load(stream));
    RESULT_CHECK(m_unitTypes.load(stream));
    RESULT_CHECK(stream->Read(&m_waypointCount, 4));
    if (m_waypointCount > 0) {
        if (!resizeWaypoints(m_waypointCount))
            return Result("", 0, "failed to resize Waypoints");
        for (int i = 0; i < m_waypointCount; i++)
            RESULT_CHECK(stream->Read(&m_waypoints[i], 0xc));
    }
    RESULT_CHECK(stream->Read(&m_currentCommand, 4));
    if (g_readVersion <= 9.93f) {
        int unused;
        RESULT_CHECK(stream->Read(&unused, 4));
    } else {
        RESULT_CHECK(m_target.load(stream));
    }
    RESULT_CHECK(m_attackPlaces.load(stream));
    if (g_readVersion >= 10.18f) {
        RESULT_CHECK(stream->Read(&unk_0x368, 4));
    } else {
        unk_0x368 = 0;
    }
    if (g_readVersion >= 10.12f) {
        RESULT_CHECK(stream->Read(&m_idleTimer, 4));
        RESULT_CHECK(stream->Read(&m_queuedOrderCount, 4));
        for (int i = 0; i < m_queuedOrderCount; i++) {
            BGroupQueuedOrder *order = new BGroupQueuedOrder;
            if (order != NULL) {
                RESULT_CHECK(stream->Read(&order->m_order, 4));
                RESULT_CHECK(stream->Read(&order->m_target, 4));
                RESULT_CHECK(stream->Read(&order->m_value, 4));
                RESULT_CHECK(stream->Read(order->m_position, 0xc));
                RESULT_CHECK(stream->Read(&order->m_time, 4));
                order->m_next = &m_queuedOrders;
                order->m_previous = m_queuedOrders.m_previous;
                m_queuedOrders.m_previous->m_next = order;
                m_queuedOrders.m_previous = order;
            }
        }
    } else {
        resetIdleTimer();
        m_queuedOrderCount = 0;
    }
    if (g_readVersion >= 10.68f) {
        RESULT_CHECK(stream->Read(&m_differentiatorId, 4));
        if (g_nextDifferentiatorId < m_differentiatorId)
            g_nextDifferentiatorId = m_differentiatorId + 1;
    } else {
        m_differentiatorId = -1;
    }
    if (g_readVersion >= 10.74f) {
        RESULT_CHECK(stream->Read(&m_secondsNotUnderAttack, 4));
    } else {
        m_secondsNotUnderAttack = 0.0f;
    }
    if (g_readVersion >= 10.75f) {
        RESULT_CHECK(stream->Read(&m_differentiatorGroupCount, 4));
        if (m_differentiatorGroupCount > 0) {
            m_differentiatorGroups = new int[m_differentiatorGroupCount];
            if (m_differentiatorGroups == NULL) {
                m_differentiatorGroupCount = 0;
            } else {
                RESULT_CHECK(stream->Read(m_differentiatorGroups, m_differentiatorGroupCount << 2));
            }
        }
    } else {
        m_differentiatorGroupCount = 0;
    }
    if (g_readVersion >= 10.76f) {
        RESULT_CHECK(stream->Read(&m_totalSpacing, 4));
    } else {
        m_totalSpacing = 0.0f;
    }
    if (g_readVersion >= 11.3f) {
        RESULT_CHECK(stream->Read(&m_firstUnitCount, 4));
        if (m_firstUnitCount > 0)
            RESULT_CHECK(stream->Read(m_firstUnits, m_firstUnitCount << 2));
    } else {
        m_firstUnitCount = 0;
    }
    return Result("", 0);
}

// 0x7e1050
// The load: what save (0x7e84c0) writes: its category, its units (room made
// for their count), +0x18, the attack range from 10.71 (else 0); from 10.75
// the spacing, the masters' count and the two tables (else 0.5, none).
// Same 0.977, understood: the executable calls the success's constructor
// out of line (0x4327c0) where this build expands it; the reads, the tests
// and the stores match.
Result BUnitTypeStatistic::load(Stream *stream)
{
    RESULT_CHECK(stream->Read(&m_category, 4));
    RESULT_CHECK(stream->Read(&m_unitCount, 4));
    if (m_unitCount > 0) {
        if (!resize(m_unitCount))
            return Result("", 0, "Failed to resize unit array");
        for (int i = 0; i < m_unitCount; i++)
            RESULT_CHECK(stream->Read(&m_units[i], 4));
    }
    RESULT_CHECK(stream->Read(&m_used, 4));
    if (g_readVersion >= 10.71f) {
        RESULT_CHECK(stream->Read(&m_attackRange, 4));
    } else {
        m_attackRange = 0.0f;
    }
    if (g_readVersion >= 10.75f) {
        RESULT_CHECK(stream->Read(&m_desiredSpacing, 4));
        RESULT_CHECK(stream->Read(&m_typeCount, 4));
        RESULT_CHECK(stream->Read(m_types, sizeof(m_types)));
        RESULT_CHECK(stream->Read(m_typeCounts, sizeof(m_typeCounts)));
    } else {
        m_desiredSpacing = 0.5f;
        m_typeCount = 0;
        for (int i = 0; i < 50; i++)
            m_types[i] = 0;
        for (int i = 0; i < 50; i++)
            m_typeCounts[i] = 0;
    }
    return Result("", 0);
}

// 0x7e1490
// The load: what save (0x7e89d0) writes: the count, then each entry made,
// added at the end and loaded; a failure before 9.88.
Result BUnitTypeStatisticManager::load(Stream *stream)
{
    if (g_readVersion < 9.88f)
        return Result("", 0, "BUnitTypeStatisticManager Invalid version");
    RESULT_CHECK(stream->Read(&m_count, 4));
    for (int i = 0; i < m_count; i++) {
        BUnitTypeStatistic *entry = new BUnitTypeStatistic;
        entry->m_next = &m_head;
        entry->m_previous = m_head.m_previous;
        m_head.m_previous->m_next = entry;
        m_head.m_previous = entry;
        RESULT_CHECK(entry->load(stream));
    }
    return Result();
}

// 0x7e16f0
void BUnitGroup::setFormation(int formation)
{
    if (formation == 2 || formation == 1) {
        clearFormation();
        return;
    }
    m_chosenFormation = formation;
    buildFormation(formation);
    updateStance(1, formation);
}

// 0x7e1730
float unitSpacing(RGE_Static_Object *unit)
{
    if (unit == NULL)
        return 0.5f;
    RGE_Master_Static_Object *master = unit->m_master;
    if ((master->m_traits & 2) == 0) {
        switch (master->m_objectClass) {
        case 0xc:
        case 0x18:
        case 0x24:
        case 0x2f:
        case 0x39:
            return master->m_radiusX * 1.25f;
        }
        if (master->m_objectClass == 0xd && (master->m_id == 0x23 || master->m_id == 0x1a6 || master->m_id == 0x224))
            return master->m_radiusX * 1.25f;
        return master->m_radiusX;
    }
    switch (master->m_id) {
    case 0xd:
    case 0xfa:
    case 0x20f:
    case 0x210:
    case 0x215:
    case 0x450:
        return master->m_radiusX * 0.75f;
    case 0x21b:
        if (master->m_copyId == 0x21b)
            return master->m_radiusX * 0.75f;
        break;
    }
    return master->m_radiusX * 1.75f;
}

// 0x7e1860
// 0.943, the chosen unit held in a one-element array
// (lever ag).
// The middle unit's choice written
// as `middleCount != 1 ? -1 : ...`.
// The calls, their arguments, the tests and the stores are the
// executable's in order; the frame's slots differ (layout only).
void BUnitGroup::movePositionToFrontUsingCentroid(float distance)
{
    int middleCount = 0;
    Vector3 ahead = m_startDirection;
    ahead.x = ahead.x * distance + m_position.x;
    ahead.y = ahead.y * distance + m_position.y;
    ahead.z = ahead.z * distance + m_position.z;
    float sumX = 0.0f;
    float sumY = 0.0f;
    float sumZ = 0.0f;
    for (int i = 0; i < m_unitCount; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
        if (unit != NULL) {
            const Vector3 &position = unit->getPositionVector();
            sumX = position.x + sumX;
            sumY = position.y + sumY;
            sumZ = position.z + sumZ;
        }
    }
    float count = (float)m_unitCount;
    Vector3 center;
    center.x = sumX / count;
    center.y = sumY / count;
    center.z = sumZ / count;
    if (!getFlag(1))
        center = m_position;
    if (m_chosenFormation == 8 && m_leader != NULL && m_leader->canStandAt(center.x, center.z, m_units, m_unitCount) == 1) {
        setPosition(center);
        return;
    }

    // The units in the middle (across the way the group faces: along z
    // when it faces along x) and the unit nearest the point ahead.
    bool acrossZ = true;
    if ((float)fabs(m_startDirection.z) > (float)fabs(m_startDirection.x))
        acrossZ = false;
    int nearestId = -1;
    float middleSide = FLT_MAX;
    float nearest = FLT_MAX;
    for (int i = 0; i < m_unitCount; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
        if (unit == NULL)
            continue;
        float side;
        if (acrossZ == true)
            side = unit->getPositionVector().z - center.z;
        else
            side = unit->getPositionVector().x - center.x;
        if ((float)fabs(side) < m_desiredSpacing / 2.0f)
            s_middleUnits[middleCount++] = unit->m_id;
        Vector3 offset = unit->getPositionVector() - ahead;
        offset.y = 0.0f;
        if (offset.length() < nearest) {
            nearestId = unit->m_id;
            nearest = offset.length();
        }
    }

    // Of the units in the middle, the one nearest the point ahead.
    int chosenId = middleCount != 1 ? -1 : s_middleUnits[0];
    float nearestMiddle = FLT_MAX;
    for (int i = 0; i < middleCount; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(s_middleUnits[i]);
        if (unit == NULL)
            continue;
        Vector3 offset = unit->getPositionVector() - ahead;
        offset.y = 0.0f;
        if (offset.length() < nearestMiddle) {
            chosenId = s_middleUnits[i];
            float length = offset.length();
            middleSide = (float)sqrt((unit->getPositionVector().z - center.z) * (unit->getPositionVector().z - center.z) +
                                     (unit->getPositionVector().x - center.x) * (unit->getPositionVector().x - center.x));
            nearestMiddle = length;
        }
    }

    RGE_Static_Object *chosen[1] = {g_game->world->getObject(chosenId)};
    if (chosen[0] != NULL) {
        Vector3 offset = chosen[0]->getPositionVector() - ahead;
        offset.y = 0.0f;
        float length = offset.length();
        if (middleCount != 0 || !(middleSide > chosen[0]->m_master->m_radiusX * 2.0f) || !(length > nearest))
            goto place;
    }
    chosenId = nearestId;
    chosen[0] = g_game->world->getObject(nearestId);
place:
    if (chosenId != -1 && chosen[0] != NULL) {
        m_storedPositions.clear();
        setPosition(chosen[0]->getPositionVector());
    }
}

// 0x7e1ef0
void BUnitGroup::movePositionToFront(float distance)
{
    int nearestId = -1;
    Vector3 ahead = m_startDirection;
    ahead.x = ahead.x * distance + m_position.x;
    ahead.y = ahead.y * distance + m_position.y;
    ahead.z = ahead.z * distance + m_position.z;
    float nearest = FLT_MAX;
    for (int i = 0; i < m_unitCount; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
        if (unit != NULL) {
            Vector3 offset = unit->getPositionVector() - ahead;
            offset.y = 0.0f;
            if (offset.length() < nearest) {
                nearestId = m_units[i];
                nearest = offset.length();
            }
        }
    }
    RGE_Static_Object *unit = g_game->world->getObject(nearestId);
    if (unit != NULL) {
        Vector3 position = unit->getPositionVector();
        m_storedPositions.clear();
        setPosition(position);
    }
}

// 0x7e20b0
// 0.913, the calculateNewPosition slot's place returned by value, the
// heading's address as TEMPORARY_ADDRESS, the placed flag and the path held
// in one-element arrays (lever ag).
// A unit standing on its place (and the slot in state 3) forgets its
// failures. A unit that failed more than ten times stops and waits (its
// move: reason 2, a second); one not idle stops (unless it works on its
// own or is a building, its type 4, 5 or 11). Once the place's time is
// past: placed there when the group stands (state 2, its new location and
// way), then state 3. Else the way checked for what stands in it: none, the
// unit turned and moved a step towards its place (slots 176, 177, 167,
// 181), its state whether the step reaches it (waypointReached), and its
// speed (the group's, its own when 5 or more away, a fifth more within 5,
// less within 3); something in it, a short path to the place (or to a
// place one to four steps short of it, or to the group's place, else the
// grid's path) given to the unit (reason 0, 3 seconds), its failures
// counted. The unit AI's place set to the slot's.
// 0.902: the calls, their arguments, the tests and the stores are the
// executable's in order. What differs: the unit's place passed by address
// (addressOf) is taken before the other arguments where the executable
// takes it last (the original's `&unit->getPositionVector()`, which the
// browser's compiler refuses), and the frame's slots.
// Precision, behaviour: within 3 of its place the executable
// subtracts the second getSpeed() straight from x87 (fsubr) and adds the
// third the same way (fadd), unrounded (getSpeed returns its product
// unrounded); rounding the second to a float first is subss. The
// difference held in a named float (`extra`) gives the executable's fsubr
// and fstp: the same instructions, the frame's slots aside (0.913 either way).
// TODO(decomp): in the browser every getSpeed() is a float already (wasm
// has no x87): there the unrounded products cannot be kept.
void BUnitGroup::moveUnitToSlot(int unitId, int index, BFormationSlot *slot)
{
    RGE_Static_Object *unit = g_game->world->getObject(unitId);
    if (unit == NULL || unit->getUnitAI() == NULL)
        return;
    Vector3 *target = &slot->m_transformPosition;
    Vector3 toSlot = *target - unit->getPositionVector();
    toSlot.y = 0.0f;
    float distance = toSlot.length();
    if (distance <= 1e-7f && slot->m_state == 3) {
        clearMoveFailures(index);
    } else {
        if (m_specificMoves[index].m_failures > 10) {
            setUnitMove(unit->m_id, -1, 2, unit->getPositionVector(), 1.0f, 0.0f);
            unit->stopMoving(__FILE__, 8596);
            m_groupFlags |= 0x200;
            return;
        }
        int idle = isUnitIdle(unitId);
        if (idle == 1) {
            if (slot->m_state == 3 && (isMoving() == 1 || isPathPending() == 1))
                slot->m_state = 0;
        } else if (idle == 0) {
            if (unit->hasActionOfType(1) == 0 && unit->getActionState() != 4 && unit->getActionState() != 5 && unit->getActionState() != 11 &&
                unit->isMoving() == 1) {
                unit->stopMoving(__FILE__, 8625);
                clearMoveFailures(index);
                return;
            }
            clearMoveFailures(index);
            return;
        }
        if ((unsigned long)slot->m_time < g_game->world->m_worldTime) {
            if (slot->m_state == 1) {
                slot->m_state = 2;
                unit->stopMoving(__FILE__, 8646);
            }
            int placed[1] = {0};
            if (slot->m_state == 2) {
                if (isMoving() == 0) {
                    unit->new_location(slot->m_transformPosition.x, slot->m_transformPosition.z, slot->m_transformPosition.y);
                    unit->faceAlong(&m_startDirection, &m_startUp);
                    placed[0] = 1;
                }
                slot->m_state = 3;
            } else if (slot->m_state != 3) {
                goto move;
            }
            unit->setStandingSprite();
            if (placed[0] == 1)
                unit->faceAlong(&m_startDirection, &m_startUp);
            clearMoveFailures(index);
            return;
        }

    move:
        findObstructionsBetween(unit, addressOf(unit->getPositionVector()), target, s_unitIds, s_unitCount, 1, 1.0f);
        if (g_foundObstructionCount > 0) {
            UnitPath *current = getCurrentPath();
            if (current != NULL) {
                // TODO(decomp): both worked out and not read.
                Vector3 fromEnd = *current->getPoint(current->numPoints() - 1) - *target;
                Vector3 toEnd = *current->getPoint(current->numPoints() - 1) - unit->getPositionVector();
            }
            UnitPath *path[1] = {g_game->world->newPath()};
            if (path[0] != NULL) {
                int result = 3;
                if (unit->canStandAt(target->x, slot->m_transformPosition.z, m_units, m_unitCount) == 1)
                    result = findShortPath(addressOf(unit->getPositionVector()), target, unit->m_master->m_radiusX, 0.0f,
                                           -1, m_units, m_unitCount, NULL, 0, path[0],
                                           (unsigned short)unit->m_master->m_terrainRestriction, 0, m_owner);
                Vector3 goal = *target;
                if (result != 1) {
                    // Places one to four steps short of the place, along
                    // the way to it (the group's way while it moves).
                    Vector3 forward;
                    if (isMoving() == 0 && isPathPending() == 0)
                        forward = *target - unit->getPositionVector();
                    else
                        forward = m_startDirection;
                    forward.y = 0.0f;
                    forward.normalize();
                    for (int step = 1; step < 5; step++) {
                        if (result == 1)
                            break;
                        goal = unit->getPositionVector() + forward * (float)step;
                        if (unit->canStandAt(goal.x, goal.z, m_units, m_unitCount) != 0) {
                            path[0]->m_pointCount = 0;
                            result = findShortPath(addressOf(unit->getPositionVector()), &goal, unit->m_master->m_radiusX,
                                                   0.0f, -1, m_units, m_unitCount, NULL, 0, path[0],
                                                   (unsigned short)unit->m_master->m_terrainRestriction, 0, m_owner);
                        }
                    }
                    if (result != 1) {
                        if (result != 2) {
                            goal = m_position;
                            if (unit->canStandAt(goal.x, goal.z, m_units, m_unitCount) == 1) {
                                path[0]->m_pointCount = 0;
                                result = findShortPath(addressOf(unit->getPositionVector()), &goal,
                                                       unit->m_master->m_radiusX, 0.0f, -1, m_units, m_unitCount, NULL, 0,
                                                       path[0], (unsigned short)unit->m_master->m_terrainRestriction, 0,
                                                       m_owner);
                            }
                        }
                        if (result != 1 && result != 2) {
                            path[0]->m_pointCount = 0;
                            g_pathingSystem.findPath((int)unit->getPositionVector().x, (int)unit->getPositionVector().z,
                                                     (int)target->x, (int)slot->m_transformPosition.z,
                                                     static_cast<RGE_Moving_Object *>(unit), 0.0f, -1, NULL, -1, -1,
                                                     path[0], 0);
                            if (path[0]->m_pointCount <= 2)
                                goto failed;
                            goal = *path[0]->getPoint(path[0]->m_pointCount - 1);
                        }
                    }
                }
                if (isMoving() == 0 && isPathPending() == 0) {
                    // A path that ends further from the place than the unit
                    // stands: dropped, the unit stopped where it is.
                    Vector3 endToSlot = *target - *path[0]->getPoint(path[0]->m_pointCount - 1);
                    endToSlot.y = 0.0f;
                    if (endToSlot.length() > distance) {
                        unit->stopMoving(__FILE__, 8885);
                        unit->setStandingSprite();
                        clearMoveFailures(index);
                        g_game->world->deletePath(path[0]);
                        slot->m_state = 3;
                        return;
                    }
                }
                if (unit->addCurrentPath(path[0], -1, 0.0f, 0) == 1) {
                    setUnitMove(unit->m_id, path[0]->number(), 0, goal, 3.0f, 3.0f);
                    goto moved;
                }
            }
        failed:
            g_game->world->deletePath(path[0]);
        moved:
            slot->m_state = 0;
            unit->stopMoving(__FILE__, 8931);
            countMoveFailure(index);
            return;
        }

        // Nothing in the way: a step towards the place.
        Vector3 orientation(0.0f, 0.0f, 0.0f);
        unit->calculateOrientation(addressOf(unit->getPositionVector()), target, &orientation);
        int limitedYawAngle = 0;
        float seconds = g_game->world->getWorldTimeDeltaSeconds();
        if ((unit->m_master->m_traits & 2) != 0)
            seconds = seconds * 100.0f;
        float yaw = unit->calculateYawAngle(TEMPORARY_ADDRESS(unit->getHeading()), &orientation, seconds, &limitedYawAngle, __FILE__,
                                    8969);
        unit->turnByYaw(yaw);
        Vector3 newPosition = unit->calculateNewPosition(&orientation, g_game->world->getWorldTimeDeltaSeconds());
        slot->m_state = waypointReached(target, addressOf(unit->getPositionVector()), &newPosition, this);
        if (slot->m_state == 2) {
            unit->stopMoving(__FILE__, 9006);
            unit->setStandingSprite();
        } else if (unit->m_master->m_radiusX >= distance) {
            unit->setVelocityZ(m_maxVelocityForward, __FILE__, 9018);
            unit->setWalkingSprite();
        } else {
            m_groupFlags |= 0x200;
            if (distance < 5.0f) {
                float speed;
                if (distance < 3.0f) {
                    float extra = unit->getSpeed() * 1.2f - unit->getSpeed();
                    speed = unit->getSpeed() + extra * distance / 3.0f;
                } else
                    speed = unit->getSpeed() * 1.2f;
                unit->setVelocityZ(speed, __FILE__, 9054);
                if (unit->setRunningSprite() == 0)
                    unit->setWalkingSprite();
            } else {
                unit->setVelocityZ(unit->getSpeed(), __FILE__, 9075);
                unit->setWalkingSprite();
                m_groupFlags |= 0x200;
            }
        }
    }
    UnitAIModule *ai = unit->getUnitAI();
    ai->m_stateY = slot->m_transformPosition.z;
    ai->m_stateX = slot->m_transformPosition.x;
}

// 0x7e2c00
void Vector3::normalize()
{
    float length = (float)sqrt(x * x + y * y + z * z);
    x /= length;
    y /= length;
    z /= length;
}

// 0x7e2c80
void BUnitGroup::onUnitDamaged(int unitId, int unk1, int attacker, int unk2, int unk3)
{
    if (m_isInFormation != 0 && unk1 == 0 && canUnitsActAlone(0) != 0) {
        RGE_Static_Object *attackerObject = g_game->world->getObject(attacker);
        if (attackerObject != NULL) {
            for (int i = 0; i < m_unitCount; i++) {
                if (isUnitIdle(m_units[i]) != 0 && canUnitGoForTarget(m_units[i], attackerObject->m_id) != 0) {
                    RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
                    if (unit != NULL &&
                        unit->canReachObject(attackerObject->m_id, unit->getMaxRange(), NULL, -1, -1, 0) != 0) {
                        unit->stopMoving(__FILE__, __LINE__); // :8222
                        unit->interactWith(attackerObject, attackerObject->m_x, attackerObject->m_y,
                                       attackerObject->m_z);
                    }
                }
            }
        }
    }
}

// 0x7e2dc0
// The load of a group saved before 9.73 (load, before 9.73): its number,
// its player from 9.69 (else -1), a word and two counts, the entries of
// each count read and dropped (a word, a vector, three words and from 9.7
// a fourth), +0xfc to +0x118, from 9.68 +0x11c and two words dropped, and
// the places passed. The units themselves are not read.
Result BUnitGroup::oldLoad(Stream *stream)
{
    RESULT_CHECK(stream->Read(&m_number, 4));
    if (g_readVersion >= 9.69f) {
        RESULT_CHECK(stream->Read(&m_owner, 4));
    } else {
        m_owner = -1;
    }
    int unused;
    RESULT_CHECK(stream->Read(&unused, 4));
    int count;
    RESULT_CHECK(stream->Read(&count, 4));
    int otherCount;
    RESULT_CHECK(stream->Read(&otherCount, 4));
    Vector3 unusedVector;
    int unused2;
    for (int i = 0; i < count; i++) {
        RESULT_CHECK(stream->Read(&unused, 4));
        RESULT_CHECK(stream->Read(&unusedVector, 0xc));
        RESULT_CHECK(stream->Read(&unused, 4));
        RESULT_CHECK(stream->Read(&unused2, 4));
        RESULT_CHECK(stream->Read(&unused, 4));
        if (g_readVersion >= 9.7f)
            RESULT_CHECK(stream->Read(&unused, 4));
    }
    for (int i = 0; i < otherCount; i++) {
        RESULT_CHECK(stream->Read(&unused, 4));
        RESULT_CHECK(stream->Read(&unusedVector, 0xc));
        RESULT_CHECK(stream->Read(&unused, 4));
        RESULT_CHECK(stream->Read(&unused2, 4));
        RESULT_CHECK(stream->Read(&unused, 4));
        if (g_readVersion >= 9.7f)
            RESULT_CHECK(stream->Read(&unused, 4));
    }
    RESULT_CHECK(stream->Read(&m_groupFlags, 4));
    RESULT_CHECK(stream->Read(&m_centroid, 0xc));
    RESULT_CHECK(stream->Read(&m_desiredHeight, 4));
    RESULT_CHECK(stream->Read(&m_largestUnitRadius, 4));
    RESULT_CHECK(stream->Read(&m_smallestUnitRadius, 4));
    RESULT_CHECK(stream->Read(&m_desiredSpacing, 4));
    if (g_readVersion >= 9.68f) {
        RESULT_CHECK(stream->Read(&m_smallestUnitRange, 4));
        RESULT_CHECK(stream->Read(&unused, 4));
        RESULT_CHECK(stream->Read(&unused, 4));
    }
    RESULT_CHECK(m_storedPositions.load(stream));
    return Result("", 0);
}

// 0x7e3980
// 0.943: the calls, their arguments, the tests and the stores are the
// executable's in order; it walks a pointer to the places' +0x1c where
// this build walks the place and keeps the index in another frame slot
// (layout only).
void BUnitGroup::sendUnitsToSlots()
{
    BFormation *formation = m_formation;
    if (formation != NULL && formation->m_slots != NULL) {
        BFormationSlot *slot = formation->m_slots;
        for (int i = 0; i < formation->m_slotCount; i++, slot++) {
            int unitId = slot->m_unitId;
            if (formation->findUnit(unitId) != -1) {
                RGE_Static_Object *unit = g_game->world->getObject(unitId);
                if (unit != NULL) {
                    UnitPath *path = g_game->world->newPath();
                    if (path != NULL) {
                        int result = findShortPath(addressOf(unit->getPositionVector()), &slot->m_transformPosition, unit->m_master->m_radiusX,
                                                   0.0f, -1, m_units, m_unitCount, NULL, 0, path,
                                                   (unsigned short)unit->m_master->m_terrainRestriction, 0,
                                                   m_owner);
                        if (result == 4 || result == 3 || result == 0 || path->numPoints() < 2) {
                            g_game->world->deletePath(path);
                        } else if (unit->addCurrentPath(path, -1, 0.0f, 0) == 1) {
                            setUnitMove(unit->m_id, path->number(), 1, slot->m_transformPosition, 0.0f, 0.0f);
                        }
                    }
                }
            }
            formation = m_formation;
        }
    }
}

// 0x7e3b00
int BFormation::placeOnPerimeter(BUnitGroup *group, int count, Vector3 *points, int room, Vector3 *low, Vector3 *high,
                                 float spacing)
{
    if (count > room || points == NULL || count <= 0)
        return 0;
    float length = (float)count * spacing;
    float width = high->x - low->x;
    float perimeter = width * 4.0f;
    float step = perimeter / (float)count;
    if (length > perimeter) {
        // The box grown about its middle until the units fit round it.
        float grow = length / 4.0f - width;
        low->x = low->x - grow / 2.0f;
        low->z = low->z - grow / 2.0f;
        high->x = grow / 2.0f + high->x;
        high->z = grow / 2.0f + high->z;
        step = length / (float)count;
    }
    switch (count) {
    case 1:
        points[0].x = high->x;
        points[0].z = (low->z + high->z) / 2.0f;
        return 1;
    case 2:
        points[0].x = high->x;
        points[0].z = (low->z + high->z) / 2.0f;
        points[1].x = low->x;
        points[1].z = (low->z + high->z) / 2.0f;
        return 1;
    case 3:
        points[0].x = high->x;
        points[0].z = low->z;
        points[1].x = high->x;
        points[1].z = high->z;
        points[2].x = low->x;
        points[2].z = (low->z + high->z) / 2.0f;
        return 1;
    case 4:
        points[0].x = high->x;
        points[0].z = low->z;
        points[1].x = high->x;
        points[1].z = high->z;
        points[2].x = low->x;
        points[2].z = low->z;
        points[3].x = low->x;
        points[3].z = high->z;
        return 1;
    case 5:
        points[0].x = high->x;
        points[0].z = low->z;
        points[1].x = high->x;
        points[1].z = (low->z + high->z) / 2.0f;
        points[2].x = high->x;
        points[2].z = high->z;
        points[3].x = low->x;
        points[3].z = low->z;
        points[4].x = low->x;
        points[4].z = high->z;
        return 1;
    case 6:
        points[0].x = high->x;
        points[0].z = low->z;
        points[1].x = high->x;
        points[1].z = (low->z + high->z) / 2.0f;
        points[2].x = high->x;
        points[2].z = high->z;
        points[3].x = low->x;
        points[3].z = low->z;
        points[4].x = low->x;
        points[4].z = (low->z + high->z) / 2.0f;
        points[5].x = low->x;
        points[5].z = high->z;
        return 1;
    case 7:
        points[0].x = high->x;
        points[0].z = low->z;
        points[1].x = high->x;
        points[1].z = (low->z + high->z) / 2.0f;
        points[2].x = high->x;
        points[2].z = high->z;
        points[3].x = (low->x + high->x) / 2.0f;
        points[3].z = low->z;
        points[4].x = (low->x + high->x) / 2.0f;
        points[4].z = high->z;
        points[5].x = low->x;
        points[5].z = low->z;
        points[6].x = low->x;
        points[6].z = high->z;
        return 1;
    case 8:
        points[0].x = high->x;
        points[0].z = low->z;
        points[1].x = high->x;
        points[1].z = (low->z + high->z) / 2.0f;
        points[2].x = high->x;
        points[2].z = high->z;
        points[3].x = (low->x + high->x) / 2.0f;
        points[3].z = low->z;
        points[4].x = (low->x + high->x) / 2.0f;
        points[4].z = high->z;
        points[5].x = low->x;
        points[5].z = low->z;
        points[6].x = low->x;
        points[6].z = (low->z + high->z) / 2.0f;
        points[7].x = low->x;
        points[7].z = high->z;
        return 1;
    }
    // More: a step apart round the box from its front corner, side by
    // side (front, one end, back, the other end), the rest on the first.
    int side = 0;
    float corner = 0.0f;
    points[0].x = high->x;
    points[0].z = low->z;
    Vector3 *point = &points[1];
    for (int i = 1; i < count; i++, point++) {
        switch (side) {
        case 0:
            if (point[-1].z + step >= high->z) {
                // TODO(decomp): the corner's x is worked out from the high z,
                // as in the executable.
                side = 1;
                corner = high->z - (step - (high->z - point[-1].z));
                point->x = high->z - (step - (high->z - point[-1].z));
                point->z = high->z;
            } else {
                point->x = high->x;
                point->z = point[-1].z + step;
            }
            break;
        case 1:
            if (low->x >= point[-1].x - step) {
                side = 2;
                point->z = high->z - (step - (point[-1].x - low->x));
                point->x = low->x;
            } else {
                point->x = point[-1].x - step;
                point->z = high->z;
            }
            break;
        case 2:
            if (low->z >= point[-1].z - step) {
                point->x = corner;
                side = 3;
                point->z = low->z;
            } else {
                point->x = low->x;
                point->z = point[-1].z - step;
            }
            break;
        case 3:
            // TODO(decomp): this side tests and steps x against the low x
            // and ends at the high x, as in the executable.
            if (low->x >= point[-1].x - step) {
                side = 4;
                point->x = high->x;
                point->z = low->z;
            } else {
                point->x = point[-1].x - step;
                point->z = low->z;
            }
            break;
        default:
            *point = points[0];
            break;
        }
    }
    return 1;
}

// 0x7e4060
void BFormation::moveBehind(float margin)
{
    float front = 0.0f;
    for (int i = 0; i < m_slotCount; i++) {
        if (m_slots[i].m_offset.x > front)
            front = m_slots[i].m_offset.x;
    }
    for (int i = 0; i < m_slotCount; i++)
        m_slots[i].m_offset.x = m_slots[i].m_offset.x - (front + margin);
}

// 0x7e4130
// 0.967: the executable zeroes the new entry first (the /sdl clearing of a
// `new`, and the place's x again) before the constructor's stores; this
// source's entry gets the constructor's stores only. The stores, the links
// and the count match. `new BGroupQueuedOrder()` the same (this
// compiler drops the clearing the constructor's stores cover).
int BUnitGroup::queueOrder(int order, int target, float value, const Vector3 &position, unsigned long time)
{
    BGroupQueuedOrder *entry = new BGroupQueuedOrder;
    if (entry == NULL)
        return 0;
    entry->m_order = order;
    entry->m_target = target;
    entry->m_value = value;
    *reinterpret_cast<Vector3 *>(entry->m_position) = position;
    entry->m_time = time;
    entry->m_next = &m_queuedOrders;
    entry->m_previous = m_queuedOrders.m_previous;
    m_queuedOrders.m_previous->m_next = entry;
    m_queuedOrderCount++;
    m_queuedOrders.m_previous = entry;
    return 1;
}

// 0x7e4250
// The transport ships of a human player in the group (class 13, masters
// 0x23, 0x1a6 and 0x224) taken out and added again for a target (an
// object's number, -1 for none), so that they change category; not when
// the first one's category already fits (0 without a target, 3 with one).
void BUnitGroup::regroupTransports(int targetId)
{
    s_transportCount = 0;
    if (m_unitCount <= 0)
        return;
    for (int i = 0; i < m_unitCount; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
        if (unit != NULL && unit->m_master->m_objectClass == 0xd) {
            short id = unit->m_master->m_id;
            if (id == 0x23 || id == 0x1a6 || id == 0x224) {
                s_transports[s_transportCount] = unit->m_id;
                s_transportCount++;
            }
        }
    }
    if (s_transportCount == 0)
        return;
    BUnitTypeStatistic *entry = m_unitTypes.findUnitEntry(s_transports[0]);
    if (entry != NULL) {
        if (entry->m_category == 0) {
            if (targetId != -1)
                return;
        } else if (entry->m_category == 3 && targetId == -1) {
            return;
        }
    }
    for (int i = 0; i < s_transportCount; i++) {
        removeUnit(s_transports[i]);
        addUnit(s_transports[i], targetId, false);
    }
}

// 0x7e4350
void BStoredPositionList::clear()
{
    BStoredPosition *entry = m_head.m_next;
    while (entry != &m_head) {
        BStoredPosition *next = entry->m_next;
        delete entry;
        entry = next;
    }
    m_head.m_next = &m_head;
    m_head.m_previous = &m_head;
    m_count = 0;
}

// 0x7e4390
void BUnitGroup::clearQueuedOrders()
{
    BGroupQueuedOrder *order = m_queuedOrders.m_next;
    while (order != &m_queuedOrders) {
        BGroupQueuedOrder *next = order->m_next;
        delete order;
        order = next;
    }
    m_queuedOrderCount = 0;
}

// 0x7e43d0
// Every unit let go of: one still of this group taken out of it (+0x84 -1)
// and, when it moves and is idle (isUnitIdle), stopped and its slot 186
// told; each taken out of its category's entry, its id -1 and its move
// reset. No units then, and bits 1 and 5 of +0xfc set.
void BUnitGroup::removeAllUnits()
{
    for (int i = 0; i < m_unitCount; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
        if (unit != NULL && unit->m_unitGroupId == m_number) {
            unit->m_unitGroupId = -1;
            if (unit->isMoving() == 1 && isUnitIdle(m_units[i]) == 1) {
                unit->stopMoving(__FILE__, 5312);
                unit->setStandingSprite();
            }
        }
        m_unitTypes.removeUnit(this, m_units[i]);
        m_units[i] = -1;
        m_specificMoves[i].reset();
    }
    m_unitCount = 0;
    m_groupFlags |= 0x22;
}

// 0x7e4520
// The units already within their range of a target (their slot 75,
// squared, against the square of the distance) taken out of the group and
// sent at it on their own (slot 41).
// TODO(decomp): a unit that is gone does not move the index on, as in the
// executable (the same number is looked up again).
void BUnitGroup::releaseUnitsInRange(RGE_Static_Object *target)
{
    if (target == NULL)
        return;
    int i = 0;
    while (i < m_unitCount) {
        RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
        if (unit == NULL)
            continue;
        float distance = unit->distance_squared_to(target);
        float range = unit->getMaxRange();
        if (unit->getMaxRange() * range >= distance) {
            removeUnit(m_units[i]);
            unit->interactWith(target, target->m_x, target->m_y, target->m_z);
        } else {
            i++;
        }
    }
}

// 0x7e4600
int BUnitGroup::removeMergeGroup(int number)
{
    for (int i = 0; i < m_differentiatorGroupCount; i++) {
        if (m_differentiatorGroups[i] == number) {
            m_differentiatorGroups[i] = -1;
            return 1;
        }
    }
    return 0;
}

// 0x7e4650
int BUnitGroup::removeUnit(int unitId)
{
    int index = unitIndex(unitId);
    if (index == -1)
        return 0;
    RGE_Static_Object *unit = g_game->world->getObject(unitId);
    if (unit != NULL && unit->m_unitGroupId == m_number) {
        unit->stopAndResetPath();
        unit->m_unitGroupId = -1;
    }
    for (; index < m_unitCount - 1; index++) {
        m_units[index] = m_units[index + 1];
        m_specificMoves[index] = m_specificMoves[index + 1];
    }
    m_units[m_unitCount - 1] = -1;
    m_specificMoves[m_unitCount - 1].reset();
    m_unitCount--;
    m_unitTypes.removeUnit(this, unitId);
    m_groupFlags |= 2;
    return 1;
}

// 0x7e47b0
int BUnitTypeStatistic::removeUnit(BUnitGroup *group, int unitId)
{
    int index = unitIndex(unitId);
    if (index == -1)
        return 0;
    for (; index < m_unitCount - 1; index++)
        m_units[index] = m_units[index + 1];
    m_units[index] = -1;
    m_unitCount--;
    countTypes();
    return 1;
}

// 0x7e4810
int BUnitTypeStatisticManager::removeUnit(BUnitGroup *group, int unitId)
{
    RGE_Static_Object *unit = g_game->world->getObject(unitId);
    if (unit == NULL) {
        for (BUnitTypeStatistic *entry = m_head.m_next; entry != &m_head; entry = entry->m_next) {
            if (entry->removeUnit(group, unitId) == 1)
                return 1;
        }
        return 0;
    }
    int category = formationCategory(unit, NULL);
    if (category == -1)
        return 0;
    BUnitTypeStatistic *entry = find(category);
    if (entry == NULL)
        return 0;
    return entry->removeUnit(group, unitId);
}

// 0x7e48a0
// 0.917, the colour held in a one-element array (lever
// ag).
// The debug drawing's lines for a group (3 the outline instead): for each
// active, filled place not in state 3 whose unit is there, a line from the
// unit to its own move's goal (with the way of its path first) when it has
// one, else to its place; then, but in mode 2, a cross at the place in the
// place's colour (255 down). In mode 1 the group's paths too.
// 0.896: the calls, their arguments and the tests are the executable's; it
// keeps the path's index in memory and the colour in a register across the
// loop (the debug drawing only; registers and slots, two attempts).
void BFormation::drawDebug(BUnitGroup *group)
{
    if (s_debugDraw == 0)
        return;
    if (s_debugDraw == 3) {
        drawOutline(group);
        return;
    }
    int color[1];
    int i;
    for (i = 0, color[0] = 0xff; i < m_slotCount; i++, color[0]--) {
        if (m_slots[i].m_active == 0 || m_slots[i].m_positionFilled == 0 || m_slots[i].m_state == 3)
            continue;
        RGE_Static_Object *unit = g_game->world->getObject(m_slots[i].m_unitId);
        if (unit == NULL)
            continue;
        if (group->unitMoveActive(unit->m_id) == 1) {
            PathData *path = unit->getCurrentPath();
            if (path != NULL && path->m_path != NULL && path->m_waypointLevel == 0) {
                for (int k = 1; k < path->m_path->m_pointCount; k++) {
                    unsigned char wayColor = g_paletteYellow;
                    g_obstructionManager->addMapDebugLine(path->m_path->getPoint(k - 1)->x, path->m_path->getPoint(k - 1)->z,
                                               path->m_path->getPoint(k)->x, path->m_path->getPoint(k)->z, wayColor,
                                               3);
                }
            }
            Vector3 goal = group->unitMoveGoal(unit->m_id);
            g_obstructionManager->addMapDebugLine(unit->getPositionVector().x, unit->getPositionVector().z, goal.x, goal.z,
                                       g_paletteRed, 3);
        } else {
            g_obstructionManager->addMapDebugLine(unit->getPositionVector().x, unit->getPositionVector().z,
                                       m_slots[i].m_transformPosition.x, m_slots[i].m_transformPosition.z,
                                       g_paletteLightGray, 3);
        }
        if (s_debugDraw != 2) {
            g_obstructionManager->addMapDebugLine(m_slots[i].m_transformPosition.x - 0.15f, m_slots[i].m_transformPosition.z,
                                       m_slots[i].m_transformPosition.x + 0.15f, m_slots[i].m_transformPosition.z,
                                       color[0], 3);
            g_obstructionManager->addMapDebugLine(m_slots[i].m_transformPosition.x, m_slots[i].m_transformPosition.z - 0.15f,
                                       m_slots[i].m_transformPosition.x, m_slots[i].m_transformPosition.z + 0.15f,
                                       color[0], 3);
        }
    }
    if (s_debugDraw == 1) {
        for (PathData *path = group->m_path; path != NULL; path = path->m_next) {
            if (path->m_path != NULL && path->m_waypointLevel == 0) {
                for (int k = 1; k < path->m_path->m_pointCount; k++) {
                    g_obstructionManager->addMapDebugLine(path->m_path->getPoint(k - 1)->x, path->m_path->getPoint(k - 1)->z,
                                               path->m_path->getPoint(k)->x, path->m_path->getPoint(k)->z,
                                               g_shadowColor, 3);
                }
            }
        }
    }
}

// 0x7e4cc0
void BUnitGroup::drawDebug()
{
    if ((s_debugGroup == -1 || s_debugGroup == m_number) && s_debugDraw != 0 && m_unitCount > 0 && m_formation != NULL) {
        g_obstructionManager->clearDebugLines(3);
        m_formation->drawDebug(this);
        if (s_debugDraw != 3) {
            Vector3 forward = m_startDirection;
            g_obstructionManager->addMapDebugLine(m_position.x, m_position.z, m_position.x + forward.x, m_position.z + forward.z,
                                       0xfe, 3);
        }
    }
}

// 0x7e4d90
// 0.836, `outlineCount` declared just above its first
// use (declup4, constant-initialised; not used between).
// The debug drawing's outline of the formation (mode 3): along each line
// the place of each unit where the way to the next one turns (more than
// 1e-7 radians from the turn before; the first always), and the last one;
// then the outline drawn through the first line's points, the last point
// of each line between, the last line's points backwards and the first
// point of each line back up (the last line's again), closed.
// The counts a std::array cleared by fill,
// which /GS leaves out of the cookie's buffers, as the executable does:
// the calls, the tests and the stores are the executable's; it keeps the
// counts at the frame's very bottom and copies the first line with rep
// movs (memcpy: 0.734), and keeps its scalars in other slots (layout).
// Tried: the copy as __movsd 0.806, as memcpy 0.805 (the frame moves
// 0x118 bytes down); the loop kept.
void BFormation::drawOutline(BUnitGroup *group)
{
    Vector3 outline[70];
    Vector3 points[70][70];
    Vector3 forward(1.0f, 0.0f, 0.0f);
    std::array<int, 70> counts;
    counts.fill(0);
    for (int line = 0; line < m_lineCount; line++) {
        float previous = 0.0f;
        for (int k = 0; k < m_lines[line].m_width - 1; k++) {
            RGE_Static_Object *unit = g_game->world->getObject(m_slots[m_lines[line].getIndex(k)].m_unitId);
            if (unit == NULL)
                continue;
            RGE_Static_Object *next = g_game->world->getObject(m_slots[m_lines[line].getIndex(k + 1)].m_unitId);
            if (next == NULL)
                continue;
            Vector3 way = next->getPositionVector() - unit->getPositionVector();
            float angle = group->calculateYawAngle(forward, way, FLT_MAX, 0, __FILE__, __LINE__); // :2682
            if (k == 0) {
                points[line][counts[line]] = unit->getPositionVector();
                previous = angle;
            } else {
                float turn = previous - angle;
                previous = angle;
                turn = (float)fabs(turn);
                if (!(turn > 1e-07f))
                    continue;
                points[line][counts[line]] = unit->getPositionVector();
            }
            counts[line]++;
        }
        RGE_Static_Object *last =
            g_game->world->getObject(m_slots[m_lines[line].getIndex(m_lines[line].m_width - 1)].m_unitId);
        if (last != NULL) {
            points[line][counts[line]] = last->getPositionVector();
            counts[line]++;
        }
    }
    int outlineCount = 0;
    if (counts[0] > 0) {
        outlineCount = counts[0];
        for (int k = 0; k < counts[0]; k++)
            outline[k] = points[0][k];
    }
    int lastLine = m_lineCount - 1;
    for (int line = 1; line < lastLine; line++)
        outline[outlineCount++] = points[line][counts[line] - 1];
    if (m_lineCount != 0) {
        for (int k = counts[m_lineCount - 1] - 1; k >= 0; k--)
            outline[outlineCount++] = points[m_lineCount - 1][k];
    }
    for (int line = lastLine; line >= 1; line--)
        outline[outlineCount++] = points[line][0];
    for (int i = 0; i < outlineCount; i++) {
        if (i < outlineCount - 1)
            g_obstructionManager->addMapDebugLine(outline[i].x, outline[i].z, outline[i + 1].x, outline[i + 1].z, 0xff, 3);
        else
            g_obstructionManager->addMapDebugLine(outline[i].x, outline[i].z, outline[0].x, outline[0].z, 0xff, 3);
    }
}

// 0x7e52b0
void BFormationLine::clear()
{
    if (m_indices != NULL) {
        delete[] m_indices;
        m_indices = NULL;
    }
    m_width = 0;
    m_depth = 0;
    m_attackRange = 0.0f;
}

// 0x7e52e0
// A unit's move cleared, as the constructor leaves it.
inline void BGroupSpecificMove::reset()
{
    m_active = 0;
    m_pathId = -1;
    m_reason = -1;
    m_goalX = 0.0f;
    m_goalY = 0.0f;
    m_goalZ = 0.0f;
    m_timer = 0.0f;
    m_failures = 0;
    m_distance = 0.0f;
    m_lastX = 0.0f;
    m_lastY = 0.0f;
    m_lastZ = 0.0f;
}

// 0x7e5340
void BGroupTarget::clear()
{
    m_set = -1;
    m_id = -1;
    m_position.x = 0.0f;
    m_position.y = 0.0f;
    m_position.z = 0.0f;
    m_range = 0.0f;
    m_radius = 0.0f;
}

// 0x7e5380
void BUnitGroup::resetIdleTimer()
{
    m_idleTimer = (unsigned int)debug_rand(__FILE__, __LINE__) % 750; // :10400
}

// 0x7e53b0
// Every unit's waiting time (+0x3a0) back to the largest float.
void BUnitGroup::resetWaitTimes()
{
    for (int i = 0; i < m_unitCount; i++)
        m_secondsSinceAttacking[i] = FLT_MAX;
}

// 0x7e53e0
// TODO(decomp): the places past the old room are left as they are (only
// those up to it are set to -1), as in the executable.
int BUnitTypeStatistic::resize(int room)
{
    if (room <= 0 || m_unitRoom >= room)
        return 0;
    int *units = new int[room];
    if (units == NULL)
        return 0;
    int i = 0;
    if (m_units != NULL) {
        for (; i < room; i++) {
            if (i >= m_unitCount)
                break;
            units[i] = m_units[i];
        }
        delete[] m_units;
    }
    for (; i < room && i < m_unitRoom; i++)
        units[i] = -1;
    m_unitRoom = room;
    m_units = units;
    return 1;
}

// 0x7e5480
int BFormation::resizeLines(int room)
{
    if (room > 0 && m_lineRoom < room) {
        BFormationLine *lines = new BFormationLine[room];
        if (lines != NULL) {
            if (m_lines != NULL)
                delete[] m_lines;
            m_lines = lines;
            m_lineRoom = room;
            return 1;
        }
    }
    return 0;
}

// 0x7e5590
// The places are copied member by member up to +0x40 (+0x44 is not).
int BFormation::resize(int room)
{
    if (room > 0 && m_slotRoom < room) {
        BFormationSlot *slots = new BFormationSlot[room];
        if (slots != NULL) {
            if (m_slots != NULL) {
                for (int i = 0; i < room; i++) {
                    if (i >= m_slotCount)
                        break;
                    BFormationSlot &from = m_slots[i];
                    slots[i].m_unitId = from.m_unitId;
                    slots[i].m_offset = from.m_offset;
                    slots[i].m_desiredTransformPosition = from.m_desiredTransformPosition;
                    slots[i].m_transformPosition = from.m_transformPosition;
                    slots[i].m_time = from.m_time;
                    slots[i].m_state = from.m_state;
                    slots[i].m_depth = from.m_depth;
                    slots[i].m_positionFilled = from.m_positionFilled;
                    slots[i].m_desiredCategory = from.m_desiredCategory;
                    slots[i].m_desiredSubCategory = from.m_desiredSubCategory;
                    slots[i].m_active = from.m_active;
                }
                delete[] m_slots;
            }
            m_slots = slots;
            m_slotRoom = room;
            return 1;
        }
    }
    return 0;
}

// 0x7e5790
// 0.972: the executable makes the moves through the compiler's vector
// constructor iterator (0x426460, given 0x7d73e0); this build calls the
// constructor in a loop of its own (two attempts: the constructor in the
// class and the compiler's from the members' initialisers are further off).
// The allocations, copies and stores match.
int BUnitGroup::resize(int room)
{
    if (room > 0 && m_unitRoom < room) {
        int *units = new int[room];
        if (units != NULL) {
            BGroupSpecificMove *moves = new BGroupSpecificMove[room];
            if (moves == NULL) {
                delete[] units;
                return 0;
            }
            float *times = new float[room];
            if (times == NULL) {
                delete[] units;
                delete[] moves;
                return 0;
            }
            if (m_units != NULL) {
                int i;
                for (i = 0; i < room; i++) {
                    if (i >= m_unitCount)
                        break;
                    units[i] = m_units[i];
                    moves[i] = m_specificMoves[i];
                    times[i] = m_secondsSinceAttacking[i];
                }
                for (; i < room; i++) {
                    units[i] = -1;
                    moves[i].reset();
                    times[i] = FLT_MAX;
                }
                delete[] m_units;
                delete[] m_specificMoves;
                delete[] m_secondsSinceAttacking;
            } else {
                for (int i = 0; i < room; i++) {
                    units[i] = -1;
                    moves[i].reset();
                    times[i] = FLT_MAX;
                }
            }
            m_units = units;
            m_specificMoves = moves;
            m_secondsSinceAttacking = times;
            m_unitRoom = room;
            return 1;
        }
    }
    return 0;
}

// A copy byte by byte (inline: the executable expands it; comb_obj.cpp and
// techtreelayout.cpp have the same).
static inline void copyBytes(void *to, const void *from, unsigned int size)
{
    char *target = static_cast<char *>(to);
    const char *source = static_cast<const char *>(from);
    for (unsigned int i = 0; i < size; i++)
        target[i] = source[i];
}

// 0x7e5a70
// Room for that many waypoints (more than now), the old ones copied; 0 when
// not made.
int BUnitGroup::resizeWaypoints(int room)
{
    if (room > 0 && m_waypointRoom < room) {
        Vector3 *waypoints = new Vector3[room];
        if (waypoints != NULL) {
            if (m_waypoints != NULL) {
                for (int i = 0; i < room; i++) {
                    if (i >= m_waypointCount)
                        break;
                    waypoints[i] = m_waypoints[i];
                }
                delete[] m_waypoints;
            }
            m_waypoints = waypoints;
            m_waypointRoom = room;
            return 1;
        }
    }
    return 0;
}

// 0x7e5ba0
// The object a group attacks for a target: an annex's head building (a
// building, type 'P', with one), else the target itself.
RGE_Static_Object *BUnitGroup::headOf(RGE_Static_Object *target)
{
    if (target->m_type == 'P' && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
        return static_cast<TRIBE_Building_Object *>(target)->m_headBuilding;
    return target;
}

// 0x7e5bc0
Result BFormation::save(Stream *stream)
{
    RESULT_CHECK(stream->Write(&m_type, 4));
    RESULT_CHECK(stream->Write(&m_slotCount, 4));
    for (int i = 0; i < m_slotCount; i++) {
        BFormationSlot *slot = &m_slots[i];
        RESULT_CHECK(stream->Write(&slot->m_unitId, 4));
        RESULT_CHECK(stream->Write(&slot->m_offset, 0xc));
        RESULT_CHECK(stream->Write(&slot->m_transformPosition, 0xc));
        RESULT_CHECK(stream->Write(&slot->m_time, 4));
        RESULT_CHECK(stream->Write(&slot->m_state, 4));
        RESULT_CHECK(stream->Write(&slot->m_depth, 4));
        RESULT_CHECK(stream->Write(&slot->m_desiredTransformPosition, 0xc));
        RESULT_CHECK(stream->Write(&slot->m_positionFilled, 4));
        RESULT_CHECK(stream->Write(&slot->m_desiredCategory, 4));
        RESULT_CHECK(stream->Write(&slot->m_active, 4));
        RESULT_CHECK(stream->Write(&slot->m_desiredSubCategory, 4));
    }
    RESULT_CHECK(stream->Write(&m_placedCount, 4));
    RESULT_CHECK(stream->Write(&m_width, 4));
    RESULT_CHECK(stream->Write(&m_depth, 4));
    RESULT_CHECK(stream->Write(&m_reversed, 4));
    RESULT_CHECK(stream->Write(&m_lineRoom, 4));
    for (int i = 0; i < m_lineRoom; i++)
        RESULT_CHECK(m_lines[i].save(stream));
    RESULT_CHECK(stream->Write(&m_transformKind, 4));
    RESULT_CHECK(stream->Write(&m_lineCount, 4));
    RESULT_CHECK(stream->Write(&m_lastForward, 0xc));
    return Result("", 0);
}

// 0x7e67a0
Result BFormationLine::save(Stream *stream)
{
    RESULT_CHECK(stream->Write(&m_width, 4));
    RESULT_CHECK(stream->Write(&m_depth, 4));
    RESULT_CHECK(stream->Write(m_indices, m_width * 4));
    RESULT_CHECK(stream->Write(&m_attackRange, 4));
    RESULT_CHECK(stream->Write(&m_distanceBack, 4));
    return Result("", 0);
}

// 0x7e6a20
// Exact: the points walked by a `while` with
// the step at its end; the `for` form makes this build expand the result's
// destructor (0x42bab0) the executable calls, and merge the failures'
// paths otherwise.
Result BStoredPositionList::save(Stream *stream)
{
    RESULT_CHECK(stream->Write(&m_count, 4));
    BStoredPosition *point = m_head.m_next;
    while (point != &m_head) {
        RESULT_CHECK(stream->Write(&point->m_positionX, 0xc));
        RESULT_CHECK(stream->Write(&point->m_forwardX, 0xc));
        RESULT_CHECK(stream->Write(&point->m_upX, 0xc));
        RESULT_CHECK(stream->Write(&point->m_sideX, 0xc));
        point = point->m_next;
    }
    RESULT_CHECK(stream->Write(&m_length, 4));
    RESULT_CHECK(stream->Write(&m_desiredLength, 4));
    return Result("", 0);
}

// 0x7e6ec0
Result BGroupTarget::save(Stream *stream)
{
    RESULT_CHECK(stream->Write(&m_id, 4));
    RESULT_CHECK(stream->Write(&m_set, 4));
    RESULT_CHECK(stream->Write(&m_position, 0xc));
    RESULT_CHECK(stream->Write(&m_range, 4));
    RESULT_CHECK(stream->Write(&m_radius, 4));
    return Result("", 0);
}

// 0x7e7140
// Slot 38, the save: BMotion's, its number, player and +0xcc, its units
// (their count; each one's id, move and waiting time), each formation
// (a flag, then its save when there is one), +0xf4 to +0x128 (the centroid
// in 12 bytes), the places passed, the categories, the waypoints (their
// count, 12 bytes each), +0x33c, the target, the attack places (nothing),
// +0x368, the idle timer, the queued orders (their count, then each one's
// order, target, value, place and time), +0xe0, +0x39c, the groups it may
// merge with (their count and numbers), the spacing, the units sent first
// (their count and ids).
Result BUnitGroup::save(Stream *stream)
{
    RESULT_CHECK(BMotion::save(stream));
    RESULT_CHECK(stream->Write(&m_number, 4));
    RESULT_CHECK(stream->Write(&m_owner, 4));
    RESULT_CHECK(stream->Write(&m_stance, 4));
    RESULT_CHECK(stream->Write(&m_unitCount, 4));
    for (int i = 0; i < m_unitCount; i++) {
        RESULT_CHECK(stream->Write(&m_units[i], 4));
        BGroupSpecificMove *move = &m_specificMoves[i];
        RESULT_CHECK(stream->Write(&move->m_active, 4));
        RESULT_CHECK(stream->Write(&move->m_pathId, 4));
        RESULT_CHECK(stream->Write(&move->m_reason, 4));
        RESULT_CHECK(stream->Write(&move->m_goalX, 0xc));
        RESULT_CHECK(stream->Write(&move->m_timer, 4));
        RESULT_CHECK(stream->Write(&move->m_failures, 4));
        RESULT_CHECK(stream->Write(&move->m_distance, 4));
        RESULT_CHECK(stream->Write(&move->m_lastX, 0xc));
        RESULT_CHECK(stream->Write(&m_secondsSinceAttacking[i], 4));
    }
    int present;
    if (m_previousFormation == NULL) {
        present = 0;
        RESULT_CHECK(stream->Write(&present, 4));
    } else {
        present = 1;
        RESULT_CHECK(stream->Write(&present, 4));
        RESULT_CHECK(m_previousFormation->save(stream));
    }
    if (m_formation == NULL) {
        present = 0;
        RESULT_CHECK(stream->Write(&present, 4));
    } else {
        present = 1;
        RESULT_CHECK(stream->Write(&present, 4));
        RESULT_CHECK(m_formation->save(stream));
    }
    RESULT_CHECK(stream->Write(&m_isInFormation, 4));
    RESULT_CHECK(stream->Write(&m_chosenFormation, 4));
    RESULT_CHECK(stream->Write(&m_groupFlags, 4));
    RESULT_CHECK(stream->Write(&m_centroid, 0xc));
    RESULT_CHECK(stream->Write(&m_desiredHeight, 4));
    RESULT_CHECK(stream->Write(&m_largestUnitRadius, 4));
    RESULT_CHECK(stream->Write(&m_smallestUnitRadius, 4));
    RESULT_CHECK(stream->Write(&m_desiredSpacing, 4));
    RESULT_CHECK(stream->Write(&m_smallestUnitRange, 4));
    RESULT_CHECK(stream->Write(&m_smallestRangedUnitRange, 4));
    RESULT_CHECK(stream->Write(&m_largestUnitRange, 4));
    RESULT_CHECK(stream->Write(&m_largestRangedUnitRange, 4));
    RESULT_CHECK(m_storedPositions.save(stream));
    RESULT_CHECK(m_unitTypes.save(stream));
    RESULT_CHECK(stream->Write(&m_waypointCount, 4));
    for (int i = 0; i < m_waypointCount; i++)
        RESULT_CHECK(stream->Write(&m_waypoints[i], 0xc));
    RESULT_CHECK(stream->Write(&m_currentCommand, 4));
    RESULT_CHECK(m_target.save(stream));
    RESULT_CHECK(m_attackPlaces.save(stream));
    RESULT_CHECK(stream->Write(&unk_0x368, 4));
    RESULT_CHECK(stream->Write(&m_idleTimer, 4));
    RESULT_CHECK(stream->Write(&m_queuedOrderCount, 4));
    for (BGroupQueuedOrder *order = m_queuedOrders.m_next; order != &m_queuedOrders; order = order->m_next) {
        RESULT_CHECK(stream->Write(&order->m_order, 4));
        RESULT_CHECK(stream->Write(&order->m_target, 4));
        RESULT_CHECK(stream->Write(&order->m_value, 4));
        RESULT_CHECK(stream->Write(order->m_position, 0xc));
        RESULT_CHECK(stream->Write(&order->m_time, 4));
    }
    RESULT_CHECK(stream->Write(&m_differentiatorId, 4));
    RESULT_CHECK(stream->Write(&m_secondsNotUnderAttack, 4));
    RESULT_CHECK(stream->Write(&m_differentiatorGroupCount, 4));
    if (m_differentiatorGroupCount > 0)
        RESULT_CHECK(stream->Write(m_differentiatorGroups, m_differentiatorGroupCount << 2));
    RESULT_CHECK(stream->Write(&m_totalSpacing, 4));
    RESULT_CHECK(stream->Write(&m_firstUnitCount, 4));
    if (m_firstUnitCount > 0)
        RESULT_CHECK(stream->Write(m_firstUnits, m_firstUnitCount << 2));
    return Result("", 0);
}

// 0x7e84c0
Result BUnitTypeStatistic::save(Stream *stream)
{
    RESULT_CHECK(stream->Write(&m_category, 4));
    RESULT_CHECK(stream->Write(&m_unitCount, 4));
    for (int i = 0; i < m_unitCount; i++)
        RESULT_CHECK(stream->Write(&m_units[i], 4));
    RESULT_CHECK(stream->Write(&m_used, 4));
    RESULT_CHECK(stream->Write(&m_attackRange, 4));
    RESULT_CHECK(stream->Write(&m_desiredSpacing, 4));
    RESULT_CHECK(stream->Write(&m_typeCount, 4));
    RESULT_CHECK(stream->Write(m_types, sizeof(m_types)));
    RESULT_CHECK(stream->Write(m_typeCounts, sizeof(m_typeCounts)));
    return Result("", 0);
}

// 0x7e89d0
Result BUnitTypeStatisticManager::save(Stream *stream)
{
    RESULT_CHECK(stream->Write(&m_count, 4));
    for (BUnitTypeStatistic *entry = m_head.m_next; entry != &m_head; entry = entry->m_next)
        RESULT_CHECK(entry->save(stream));
    return Result();
}

// 0x7e8c10
void BFormation::clampOffsets(float length)
{
    for (int i = 0; i < m_slotCount; i++) {
        float current = m_slots[i].m_offset.length();
        if (length < current) {
            float scale = length / current;
            Vector3 &offset = m_slots[i].m_offset;
            offset.x = offset.x * scale;
            offset.y = offset.y * scale;
            offset.z = offset.z * scale;
        }
    }
}

// 0x7e8cd0
// Exact: copyBytes as an indexed loop, which
// the compiler walks with one pointer and the source's distance from it,
// as the executable does (comb_obj.cpp's 0x5a7770 has the same gap).
int BUnitGroup::setMergeGroups(int *groups, int count)
{
    if (m_differentiatorGroups != NULL) {
        delete[] m_differentiatorGroups;
        m_differentiatorGroups = NULL;
    }
    m_differentiatorGroupCount = 0;
    m_differentiatorGroups = new int[count];
    if (m_differentiatorGroups == NULL)
        return 0;
    copyBytes(m_differentiatorGroups, groups, count * sizeof(int));
    m_differentiatorGroupCount = count;
    return 1;
}

// 0x7e8da0
void BUnitGroup::setNumber(int number)
{
    m_number = number;
}

// 0x7e8db0
int BFormationLine::setIndex(int position, int index)
{
    if (position >= 0 && m_width > position && m_indices != NULL) {
        m_indices[position] = index;
        return 1;
    }
    return 0;
}

// 0x7e8de0
void BUnitGroup::faceMeanHeading()
{
    int count = 0;
    Vector3 heading;
    for (int i = 0; i < m_unitCount; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
        if (unit != NULL) {
            count++;
            heading += unit->getHeading();
        }
    }
    float n = (float)count;
    heading.x /= n;
    heading.y /= n;
    heading.z /= n;
    float length = heading.length();
    setOrientation(Vector3(heading.x / length, heading.y / length, heading.z / length), Vector3(0.0f, 1.0f, 0.0f),
                   1);
}

// 0x7e8f60
void BUnitGroup::setInitialPosition()
{
    float nearest = FLT_MAX;
    int nearestId = -1;
    for (int i = 0; i < m_unitCount; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
        if (unit != NULL) {
            Vector3 offset = unit->getPositionVector() - m_centroid;
            offset.y = 0.0f;
            if (offset.length() < nearest) {
                nearestId = m_units[i];
                nearest = offset.length();
            }
        }
    }
    RGE_Static_Object *unit = g_game->world->getObject(nearestId);
    if (nearestId == -1 || unit == NULL) {
        m_storedPositions.clear();
        setPosition(m_centroid);
    } else {
        m_storedPositions.clear();
        setPosition(unit->getPositionVector());
    }
    faceMeanHeading();
    m_groupFlags |= 0x400;
}

// 0x7e9140
int BUnitGroup::setUnitMove(int unitId, int pathId, int reason, Vector3 goal, float timer, float distance)
{
    int index = unitIndex(unitId);
    if (index != -1) {
        RGE_Static_Object *unit = g_game->world->getObject(unitId);
        if (unit != NULL) {
            BGroupSpecificMove *move = &m_specificMoves[index];
            if (reason == -1) {
                move->reset();
                return 1;
            }
            move->m_active = 1;
            m_specificMoves[index].m_pathId = pathId;
            m_specificMoves[index].m_reason = reason;
            *reinterpret_cast<Vector3 *>(&m_specificMoves[index].m_goalX) = goal;
            m_specificMoves[index].m_timer = timer;
            m_specificMoves[index].m_distance = distance;
            *reinterpret_cast<Vector3 *>(&m_specificMoves[index].m_lastX) = unit->getPositionVector();
            return 1;
        }
    }
    return 0;
}

// 0x7e9240
// The group's stance (+0xcc) set and, in formation, each unit's unit AI
// told it (its slot 50).
void BUnitGroup::setStance(int stance)
{
    m_stance = stance;
    if (m_isInFormation == 1) {
        for (int i = 0; i < m_unitCount; i++) {
            RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
            if (unit != NULL && unit->getUnitAI() != NULL)
                unit->getUnitAI()->setState(stance);
        }
    }
}

// 0x7e92c0
// Each place with a unit given a state (+0x2c).
void BFormation::setSlotStates(int state)
{
    for (int i = 0; i < m_slotCount; i++) {
        if (m_slots[i].m_unitId != -1)
            m_slots[i].m_state = state;
    }
}

// 0x7e92f0
void BUnitGroup::sortByDistance(int *ids, int count)
{
    const unsigned char *from = reinterpret_cast<const unsigned char *>(ids);
    unsigned char *to = reinterpret_cast<unsigned char *>(s_unitsToSort);
    for (unsigned int i = 0; i < (unsigned int)(count * 4); i++)
        to[i] = from[i];
    for (s_sortedCount = 0; s_sortedCount < count; s_sortedCount++) {
        int best = -1;
        int bestId = -1;
        float bestDistance = FLT_MAX;
        for (int i = 0; i < count; i++) {
            if (s_unitsToSort[i] == -1)
                continue;
            RGE_Static_Object *unit = g_game->world->getObject(s_unitsToSort[i]);
            if (unit == NULL)
                continue;
            Vector3 toUnit = unit->getPositionVector() - m_position;
            toUnit.y = 0.0f;
            if (toUnit.length() < bestDistance) {
                best = i;
                bestId = s_unitsToSort[i];
                bestDistance = toUnit.length();
            }
        }
        if (best >= 0)
            s_unitsToSort[best] = -1;
        s_sortedUnits[s_sortedCount] = bestId;
    }
}

// 0x7e94a0
void BUnitGroup::resetUnitMoves()
{
    for (int i = 0; i < m_unitCount; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
        if (unit != NULL) {
            unit->stop();
            unit->stopAndResetPath();
            m_specificMoves[i].reset();
        }
    }
}

// 0x7e9570
void BUnitGroup::stopUnitsLeftOut()
{
    if (m_previousFormation == NULL || m_formation == NULL)
        return;
    BFormationSlot *slot = m_previousFormation->m_slots;
    if (slot == NULL)
        return;
    for (int i = 0; i < m_previousFormation->m_slotCount; i++, slot++) {
        int unitId = slot->m_unitId;
        if (m_formation->findUnit(unitId) != -1)
            continue;
        RGE_Static_Object *unit = g_game->world->getObject(unitId);
        if (unit == NULL)
            continue;
        unit->stopMoving(__FILE__, 9862);
        unit->setStandingSprite();
    }
}

// 0x7e9610
// The command and the target cleared: it stops and lets its path go (slot
// 31), no command (+0x33c -1) and no target.
void BUnitGroup::clearCommand()
{
    stopAndClearPath();
    m_currentCommand = -1;
    m_target.m_set = -1;
    m_target.m_id = -1;
    m_target.m_position.x = 0.0f;
    m_target.m_position.y = 0.0f;
    m_target.m_position.z = 0.0f;
    m_target.m_range = 0.0f;
    m_target.m_radius = 0.0f;
}

// 0x7e9670
int BFormation::transform(BUnitGroup *group, int *turned, int mode)
{
    *turned = 0;
    if (group == NULL)
        return 0;
    if (m_slotCount == 0)
        return 1;
    Vector3 forward(1.0f, 0.0f, 0.0f);
    if (m_reversed != 0)
        forward.x = -1.0f;
    float yaw = group->calculateYawAngle(forward, *group->getForward(), g_game->world->getWorldTimeDeltaSeconds(), 0, __FILE__,
                                         __LINE__); // :2055
    float lastYaw = group->calculateYawAngle(forward, m_lastForward, g_game->world->getWorldTimeDeltaSeconds(), 0, __FILE__,
                                             __LINE__); // :2056
    int turnedAbout = 0;
    if (fabs(yaw - lastYaw) > 1.5707964f)
        turnedAbout = group->m_unitTypes.m_count <= 1;
    BMatrix rotation;
    rotation.setRotation(yaw, *group->getUp());
    m_lastForward = *group->getForward();
    for (int i = 0; i < m_slotRoom; i++)
        m_slots[i].m_placed = 0;
    m_placedCount = 0;
    if (m_transformKind == 0) {
        for (int line = 0; line < m_lineCount; line++) {
            if (m_placedCount >= m_slotRoom)
                break;
            Vector3 origin;
            Vector3 lineForward;
            Vector3 lineSide;
            float distance = 0.0f;
            if (line > 0) {
                distance = m_lines[line].m_distanceBack;
                if (!(distance > 0.0f))
                    distance = (float)line * group->m_desiredSpacing;
            }
            if (group->m_storedPositions.pointAlong(group, distance, &origin, &lineForward, &lineSide) == 0) {
                origin = *(Vector3 *)group->getPosition() - *group->getForward() * distance;
                lineForward = *group->getForward();
                lineSide = *group->getSide();
            }
            for (int j = 0; j < m_lines[line].m_width; j++)
                placeSlot(group, &rotation, &origin, m_lines[line].getIndex(j), &lineForward, &lineSide, 0);
            if (m_lines[line].m_width < 0x100)
                m_placedCount += m_lines[line].m_width;
        }
    } else if (m_transformKind == 1) {
        Vector3 origin = *(Vector3 *)group->getPosition();
        for (int i = 0; m_placedCount < m_slotRoom; i++) {
            placeSlot(group, &rotation, &origin, i, group->getForward(), group->getSide(), 1);
            m_placedCount++;
        }
    } else if (m_transformKind == 2) {
        Vector3 origin = group->m_target.m_position;
        for (int i = 0; m_placedCount < m_slotRoom; i++) {
            placeSlot(group, &rotation, &origin, i, group->getForward(), group->getSide(), 2);
            m_placedCount++;
        }
    } else if (m_transformKind == 3) {
        Vector3 origin = *(Vector3 *)group->getPosition();
        for (int i = 0; m_placedCount < m_slotRoom; i++) {
            placeSlot(group, &rotation, &origin, i, group->getForward(), group->getSide(), 3);
            m_placedCount++;
        }
    }
    if (turnedAbout == 1) {
        clearSlots();
        if (mode == 1)
            assignUnitsFromLine(group, group->m_previousFormation);
        else
            assignUnits(group);
        *turned = 1;
    }
    return 1;
}

// 0x7e9ae0
int BFormation::placeSlot(BUnitGroup *group, const BMatrix *rotation, const Vector3 *origin, int index,
                          const Vector3 *forward, const Vector3 *side, int kind)
{
    if (index < 0 || index >= m_slotCount)
        return 0;
    if (m_slots[index].m_placed == 1)
        return 0;
    Vector3 offset;
    if (kind == 2 || kind == 3)
        offset = m_slots[index].m_offset;
    else
        offset = rotation->transform(m_slots[index].m_offset);
    m_slots[index].m_desiredTransformPosition = *origin + offset;
    m_slots[index].m_transformPosition = *origin + offset;
    m_slots[index].m_placed = 1;
    m_slots[index].m_time = g_game->world->m_worldTime;
    clampToMap(&m_slots[index].m_desiredTransformPosition);
    clampToMap(&m_slots[index].m_transformPosition);
    return 1;
}

// 0x7e9c20
void BUnitGroup::clearFormation()
{
    m_isInFormation = 0;
    m_chosenFormation = 0;
    buildFormation(-1);
    updateStance(1, m_chosenFormation);
}

// 0x7e9c50
// The ids and their count are not read.
// The calls, their arguments, the tests and
// the stores are the executable's in order; the unit's place for
// findShortPath is the returned temporary's address (TEMPORARY_ADDRESS),
// taken last as the executable does. The rest is the frame and the loop's
// pointer (the executable's points at the place's +0x4).
// 0.972. A behaviour fix: the retarget time's seconds converted
// to unsigned (the runtime's __ftoui3, 0x8d4e90), not to int.
void BUnitGroup::sendUnitsToPlaces(BAttackPlan *places, int *ids, int count)
{
    if (places->m_places == NULL || places->m_count <= 0)
        return;
    BAttackPlace *place = places->m_places;
    for (int i = 0; i < places->m_count; i++, place++) {
        RGE_Static_Object *unit = g_game->world->getObject(place->m_unitId);
        if (place->m_unitId == -1 || unit == NULL)
            continue;
        RGE_Static_Object *target = g_game->world->getObject(place->m_targetId);
        if (place->m_targetId == -1 || target == NULL)
            continue;
        unit->stopMoving(__FILE__, 10013);
        UnitPath *path = g_game->world->newPath();
        if (path != NULL) {
            s_pathIgnored[0] = unit->m_id;
            s_pathIgnored[1] = target->m_id;
            int result = findShortPath(TEMPORARY_ADDRESS(unit->getPositionVector()), &place->m_position,
                                       unit->m_master->m_radiusX, 0.0f, target->m_id, s_pathIgnored, 2, NULL, 0,
                                       path, (unsigned short)unit->m_master->m_terrainRestriction, 0, m_owner);
            if (result == 1 || result == 2) {
                unit->setGroupPath(path, place->m_targetId, 0.0f, 0);
            } else {
                g_game->world->deletePath(path);
                path = NULL;
            }
        }
        removeUnit(unit->m_id);
        unit->interactWith(target, target->m_x, target->m_y, target->m_z);
        if (isFirstUnit(unit->m_id) == 1 && unit->getSpeed() > 1e-7f) {
            float distance;
            if (path != NULL) {
                path->computeLength();
                distance = path->m_length;
            } else {
                distance = unit->distance_to(target);
            }
            float seconds = distance / unit->getSpeed();
            unit->getUnitAI()->setRandomizedRetargetTimer((unsigned int)seconds * 2000);
        }
    }
}

// 0x7e9e80
// Exact. A behaviour fix: the retarget time's seconds
// converted to unsigned (__ftoui3), not to int.
void BUnitGroup::sendUnitsAtTarget(int *ids, int count, int targetId, int remove)
{
    RGE_Static_Object *target = g_game->world->getObject(targetId);
    if (targetId == -1 || target == NULL)
        return;
    for (int i = 0; i < count; i++) {
        RGE_Static_Object *unit = g_game->world->getObject(ids[i]);
        if (ids[i] == -1 || unit == NULL || unit->getUnitAI() == NULL)
            continue;
        if (remove == 1)
            removeUnit(unit->m_id);
        unit->stopMoving(__FILE__, 9957);
        unit->interactWith(target, target->m_x, target->m_y, target->m_z);
        if (isFirstUnit(unit->m_id) == 1 && unit->getSpeed() > 1e-7f) {
            float seconds = unit->distance_to(target) / unit->getSpeed();
            unit->getUnitAI()->setRandomizedRetargetTimer((unsigned int)seconds * 2000);
        }
    }
}

// 0x7e9fd0
// The index of a place is used as it comes (-1 included).
// The index in a local, the range stored
// straight from the call (lever bn), the world read before the index:
// the calls, the test and the stores are the executable's in order; it
// reads the line's range before the first call and keeps it, the loop's
// count and the formation in frame slots (layout only; reading the range
// into a local first: 0.855). Exact: the line's range read into a
// local after the unit's test and the call's result into a float local
// (lever bn), the comparison between the two.
void BFormation::updateLineRanges()
{
    for (int i = 0; i < m_lineCount; i++) {
        m_lines[i].m_attackRange = FLT_MAX;
        for (int j = 0; j < m_lines[i].m_width; j++) {
            RGE_Static_Object *unit = g_game->world->getObject(m_slots[m_lines[i].getIndex(j)].m_unitId);
            if (unit != NULL) {
                float current = m_lines[i].m_attackRange;
                float r;
                r = unit->getMaxRange();
                if (current > r) {
                    float range;
                    range = unit->getMaxRange();
                    m_lines[i].m_attackRange = range;
                }
            }
        }
    }
}

// 0x7ea0b0
// 0.965 (the flags' bits tested through groupFlag,
// a shift as the executable has it, and passed the unit's place as the
// temporary's address, TEMPORARY_ADDRESS): the calls, their arguments, the
// tests and the stores are the executable's in order. What differs: the
// frame (its slots shared otherwise: the block about the command keeps the
// executable's sharing closer).
int BUnitGroup::update()
{
    if (m_units == NULL || m_unitCount < 1)
        return 0;
    if (m_unitCount < 2 && m_isInFormation == 1)
        m_isInFormation = 0;
    if (groupFlag(m_groupFlags, 6))
        return 0;
    findLeader();
    if (m_leader == NULL)
        return 0;
    if (getFlag(1) == true && testFlag(10) == 0 && formationType() != 0)
        setInitialPosition();
    m_unitTypes.removeEmpty();
    Vector3 previousForward = m_startDirection;
    BMotion::stepMotion(m_isInFormation == 0 && testFlag(8) == 1 ? 0 : 1, this);
    if (groupFlag(m_groupFlags, 8)) {
        if (m_isInFormation == 0) {
            if (s_debugDraw != 0) {
                g_obstructionManager->clearDebugLines(6);
                Vector3 end = 3.0f * previousForward + m_position;
                g_obstructionManager->addMapDebugLine(m_position.x, m_position.z, end.x, end.z, g_paletteRed, 6);
                end = 5.0f * m_startDirection + m_position;
                g_obstructionManager->addMapDebugLine(m_position.x, m_position.z, end.x, end.z, g_paletteGreen, 6);
            }
            float angle = m_startDirection.angleTo(previousForward);
            angle = (float)fabs(angle);
            if (angle > 3.1415927f / 4.0f) {
                m_storedPositions.clear();
                movePositionToFrontUsingCentroid(100.0f);
                buildFormation(-1);
                if (m_formation != NULL) {
                    m_formation->clearSlots();
                    m_formation->assignUnits(this);
                }
            } else if (getFlag(1) == true) {
                movePositionToFrontUsingCentroid(100.0f);
            }
        } else {
            movePositionToFront(2.0f);
        }
        FUN_007f36d0();
        BMotion::stepMotion(1, this);
        if (m_formation != NULL) {
            int turned = 0;
            m_formation->transform(this, &turned, 0);
        }
        m_groupFlags &= ~0x100;
    }

    {
        int count = m_unitCount;
        updateUnitStatistics(1);
        copyUnitIds();
        if (m_formation != NULL)
            m_formation->updateLineRanges();
        int attackLostUnits = 0;
        int rebuild = 0;
        if (count != m_unitCount) {
            if (m_currentCommand == 9 && m_formation != NULL && m_formation->m_type == 6)
                attackLostUnits = 1;
            else if (m_secondsNotUnderAttack > 6.0f)
                rebuild = 1;
            else
                m_groupFlags |= 0x80;
        }
        unsigned int flags = m_groupFlags;
        if (groupFlag(flags, 7) && m_secondsNotUnderAttack > 6.0f) {
            flags &= 0xffffff7d;
            rebuild = 1;
            m_groupFlags = flags;
        }
        if (groupFlag(flags, 1) && m_secondsNotUnderAttack > 6.0f && canUnitsActAlone(0) == 1) {
            m_groupFlags &= ~2;
            rebuild = 1;
        }
        int command = m_currentCommand;
        if (command != -1) {
            if (command == 1) {
                if (updateMoveCommand(&rebuild) == 1)
                    return 0;
            } else if (command == 9) {
                if (m_isInFormation == 1)
                    updateAttackInFormation(&rebuild);
                else if (updateAttackOutOfFormation(&rebuild) == 1)
                    return 0;
            } else if (updateOtherCommand(&rebuild) == 1) {
                return 0;
            }
        }
        if (attackLostUnits == 1 && m_formation != NULL)
            m_formation->refillSlots(this);
        else if (rebuild == 1)
            buildFormation(-1);
    }
    m_groupFlags &= ~0x200;

    // Each unit with a place of the formation taken there.
    BFormation *formation = m_formation;
    BFormationSlot *slots;
    if (formation != NULL && (slots = formation->m_slots) != NULL && formation->m_slotCount > 0) {
        for (int i = 0; i < m_unitCount; i++) {
            g_updatingUnitId = m_units[i];
            RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
            if (unit == NULL)
                continue;
            int slot = m_formation->findUnit(m_units[i]);
            if (slot == -1) {
                if (unit->hasActionOfType(1) == 0 && unit->getActionState() != 4 && unit->getActionState() != 5 &&
                    unit->getActionState() != 11 && unit->isMoving() == 1)
                    unit->stopMoving(__FILE__, 4781);
                continue;
            }
            if (m_isInFormation == 1 && m_secondsSinceAttacking[i] < 5.0f)
                continue;
            if (m_specificMoves[i].m_active == 1) {
                findObstructionsBetween(unit, TEMPORARY_ADDRESS(unit->getPositionVector()), &slots[slot].m_transformPosition,
                                        m_units, m_unitCount, 1, 1.0f);
                if (g_foundObstructionCount <= 0) {
                    unit->stopAndResetPath();
                    m_specificMoves[i].reset();
                } else {
                    m_specificMoves[i].m_timer = m_specificMoves[i].m_timer - g_game->world->getWorldTimeDeltaSeconds();
                    if (!(m_specificMoves[i].m_timer <= 0.0f || m_specificMoves[i].m_distance <= 0.0f))
                        continue;
                    unit->stopAndResetPath();
                    m_specificMoves[i].reset();
                }
            }
            moveUnitToSlot(m_units[i], i, &slots[slot]);
        }
    }

    // Each unit's own move followed.
    g_updatingUnitId = -1;
    for (int i = 0; i < m_unitCount; i++) {
        if (m_specificMoves[i].m_active == 0)
            continue;
        g_updatingUnitId = m_units[i];
        RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
        if (unit == NULL)
            continue;
        if (m_specificMoves[i].m_reason == 2) {
            unit->stopMoving(__FILE__, 4882);
            unit->setStandingSprite();
            m_specificMoves[i].m_timer = m_specificMoves[i].m_timer - g_game->world->getWorldTimeDeltaSeconds();
            if (m_specificMoves[i].m_timer <= 0.0f) {
                m_specificMoves[i].reset();
                unit->stopAndResetPath();
            }
        } else if (unit->updateMovement() != 0) {
            m_specificMoves[i].reset();
        } else {
            unit->setWalkingSprite();
            Vector3 moved = unit->getPositionVector() - m_specificMoves[i].lastPosition();
            moved.y = 0.0f;
            m_specificMoves[i].m_distance = m_specificMoves[i].m_distance - moved.length();
            m_specificMoves[i].lastPosition() = unit->getPositionVector();
        }
    }
    g_updatingUnitId = -1;

    if (m_queuedOrderCount > 0)
        runQueuedOrders();
    if (canUnitsActAlone(0) != 1 || (m_idleTimer += g_game->world->m_worldTimeDelta, (unsigned int)m_idleTimer > 3000))
        resetIdleTimer();
    drawDebug();
    isComputerPlayer();
    if (m_unitCount > 0)
        return 1;
    return 0;
}

// 0x7ea990
void BUnitTypeStatisticManager::removeEmpty()
{
    BUnitTypeStatistic *entry = m_head.m_next;
    while (entry != &m_head) {
        BUnitTypeStatistic *next = entry->m_next;
        if (entry->m_unitCount <= 0) {
            entry->m_previous->m_next = next;
            entry->m_next->m_previous = entry->m_previous;
            delete entry;
            m_count--;
        }
        entry = next;
    }
}

// 0x7ea9e0
// 0.955 (the flags' bit 3 tested through groupFlag,
// a shift as the executable has it): the calls, their arguments, the tests
// and the stores are the executable's in order; it shares one call of
// moveToPlace between the moved target's and the no-places' ends and
// keeps the flat vectors' zero height out of their frame slots (layout
// only). cmpscan: the idle unit's slot test in the executable's
// sense, `1.0f >= d || range > d` around the attack (comiss 1.0, d; jae
// and comiss range, d; jbe): a NaN distance or range skips the unit as
// the executable does, where `d > 1.0f && range <= d` would attack
// (behaviour). The executable tests the flags' bits 3 and 4
// one at a time (shr, test, je twice) where this compiler merges them into
// `and 0x18; cmp 0x18`; the bits read from the member each time, and `&`
// in place of `&&`, do not change that (rule 2).
int BUnitGroup::updateAttackInFormation(int *rebuild)
{
    if (m_isInFormation == 0)
        return 1;
    RGE_Static_Object *first = g_game->world->getObject(m_units[0]);
    if (first == NULL)
        return 0;
    RGE_Static_Object *target = NULL;
    if (m_target.m_set == 1)
        target = g_game->world->getObject(m_target.m_id);
    BUnitGroup *targetGroup = NULL;
    if (m_target.m_set == 2)
        targetGroup = g_game->world->getUnitGroup(m_target.m_id);

    // The target gone.
    if ((target == NULL && m_target.m_set == 1) || (targetGroup == NULL && m_target.m_set == 2)) {
        if (m_nearbyCount > 0) {
            if (m_formation != NULL) {
                for (int i = 0; i < m_formation->m_slotCount; i++)
                    m_formation->m_slots[i].m_state = 0;
            }
            clearCommand();
        } else {
            Vector3 position = m_target.m_position;
            float range = m_target.m_range;
            clearCommand();
            moveToPlace(NULL, position.x, position.z, range, 0, 1, 0);
        }
        buildFormation(m_chosenFormation);
        *rebuild = 0;
        return 0;
    }

    // How far the target is.
    float distance = FLT_MAX;
    if (target != NULL && m_target.m_set == 1) {
        distance = target->distance_to_place(m_position.x, m_position.z, m_position.y) - m_desiredSpacing / 2.0f;
    } else if (targetGroup != NULL && m_target.m_set == 2) {
        RGE_Static_Object *unit = g_game->world->getObject(targetGroup->closestUnit(&m_position, -1, -1, NULL, 0));
        Vector3 *here = reinterpret_cast<Vector3 *>(getPosition());
        if (unit != NULL) {
            Vector3 toUnit = unit->getPositionVector() - *here;
            toUnit.y = 0.0f;
            distance = toUnit.length();
        } else {
            Vector3 toGroup = *reinterpret_cast<Vector3 *>(targetGroup->getPosition()) - *here;
            toGroup.y = 0.0f;
            distance = toGroup.length();
        }
    }
    if (unk_0x368 == 0)
        distance -= 2.0f;
    BUnitTypeStatistic *entry = m_unitTypes.largestRange(0);
    if (entry->m_attackRange >= distance && !groupFlag(m_groupFlags, 3)) {
        int inRange = entry->inRangeOf(target, entry->m_attackRange, 0.0f);
        if ((isMoving() == 1 && inRange == 1) || (isMoving() == 0 && isPathPending() == 0 && inRange == 1) ||
            unk_0x368 == 0) {
            stopAndClearPath();
            m_groupFlags |= 8;
        }
    } else if (isMoving() == 0 && distance > entry->m_attackRange) {
        if (unk_0x368 == 1 || distance > 1.0f) {
            if (target != NULL) {
                attackObject(target, target->getPositionVector().x, target->getPositionVector().z);
            } else if (targetGroup != NULL) {
                RGE_Static_Object *unit = g_game->world->getObject(targetGroup->m_units[0]);
                if (unit != NULL)
                    attackObject(unit, unit->getPositionVector().x, unit->getPositionVector().z);
            }
            return 0;
        }
        if (testFlag(3) == 0)
            m_groupFlags |= 8;
        stopAndClearPath();
    }

    // A target object that moved.
    if (!groupFlag(m_groupFlags, 3) && m_target.m_set == 1 && target != NULL) {
        Vector3 moved = target->getPositionVector() - m_target.m_position;
        float distanceMoved = (float)sqrt(moved.x * moved.x + moved.z * moved.z);
        if (distanceMoved > 0.1f) {
            unsigned char visible = target->get_visible(first->m_owner);
            if (visible == 15 || (visible == 128 && target->m_master->m_fogVisibility != 0))
                attackObject(target, target->getPositionVector().x, target->getPositionVector().z);
            else
                moveToPlace(NULL, m_target.m_position.x, m_target.m_position.z, 0.0f, 0, 1, 0);
            return 0;
        }
    }

    if (isMoving() == 1)
        *rebuild = 1;
    else if (isPathPending() == 0 && testFlag(3) == 0)
        m_groupFlags |= 8;
    unsigned int flags = m_groupFlags;
    if (groupFlag(flags, 3) && groupFlag(flags, 4)) {
        m_groupFlags = flags & ~0x10;
        GroupAttackPlanner *grouping = g_game->world->m_groupAttackPlanner;
        if (m_target.m_set == 1)
            grouping->placeAttackers(this, m_units, m_unitCount, target, &m_attackPlaces, m_path->m_path, 0.0f);
        else
            grouping->placeAttackersAroundGroup(this, targetGroup, &m_attackPlaces, m_path->m_path, 0.0f);
        if (m_attackPlaces.m_places == NULL || m_attackPlaces.m_count <= 0) {
            Vector3 position = m_target.m_position;
            clearCommand();
            moveToPlace(NULL, position.x, position.z, 0.0f, 0, 1, 0);
            return 0;
        }
        createAttackFormation(&m_attackPlaces);
        stopUnitsLeftOut();
        sendUnitsToSlots();
        *rebuild = 0;
    }

    // Each idle unit at its place or within its range sent at the target.
    BFormationSlot *slot;
    if (groupFlag(m_groupFlags, 3) && m_formation != NULL && (slot = m_formation->m_slots) != NULL) {
        for (int i = 0; i < m_formation->m_slotCount; i++, slot++) {
            RGE_Static_Object *unit = g_game->world->getObject(slot->m_unitId);
            if (unit == NULL || unit->getUnitAI() == NULL || isUnitIdle(slot->m_unitId) == 0)
                continue;
            if (unit->getUnitAI()->canAttack(target) == 0)
                continue;
            Vector3 toSlot = slot->m_transformPosition - unit->getPositionVector();
            toSlot.y = 0.0f;
            float distanceToSlot = toSlot.length();
            if (1.0f >= distanceToSlot || unit->getMaxRange() > distanceToSlot) {
                if (unit->getActionTypeIfAny() != 9 && m_target.m_set == 1 && target != NULL) {
                    unit->stopAndResetPath();
                    unit->interactWith(target, target->m_x, target->m_y, target->m_z);
                }
            }
        }
    }
    return 0;
}

// 0x7eb280
int BUnitGroup::updateAttackOutOfFormation(int *rebuild)
{
    RGE_Static_Object *first;
    if (m_isInFormation == 1 || (first = g_game->world->getObject(m_units[0])) == NULL)
        return 0;
    RGE_Static_Object *target = NULL;
    if (m_target.m_set == 1) {
        target = g_game->world->getObject(m_target.m_id);
    } else {
        BUnitGroup *group = g_game->world->getUnitGroup(m_target.m_id);
        if (group != NULL && group->m_unitCount > 0)
            target = g_game->world->getObject(group->m_units[0]);
    }
    if (target == NULL) {
        Vector3 position = m_target.m_position;
        float range = m_target.m_range;
        clearCommand();
        moveToPlace(NULL, position.x, position.z, range, 0, 1, 0);
        *rebuild = 1;
        return 0;
    }

    // Each category with a unit within its range of the target.
    GroupAttackPlanner *grouping = g_game->world->m_groupAttackPlanner;
    for (int category = 0; category < 4; category++) {
        BUnitTypeStatistic *entry = m_unitTypes.find(category);
        if (entry == NULL || entry->m_unitCount <= 0 || entry->m_attackRange <= 0.0f ||
            entry->inRangeOf(target, entry->m_attackRange, 2.0f) == 0)
            continue;
        int count = entry->m_unitCount;
        memcpy(s_transports, entry->m_units, count * 4);
        if (entry->m_attackRange >= 7.0f) {
            sendUnitsAtTarget(s_transports, count, target->m_id, 1);
        } else {
            grouping->placeAttackers(this, s_transports, count, target, &m_attackPlaces, m_path->m_path,
                                   entry->m_attackRange);
            if (m_attackPlaces.m_count <= 0)
                sendUnitsAtTarget(s_transports, count, target->m_id, 1);
            else
                sendUnitsToPlaces(&m_attackPlaces, s_transports, count);
        }
    }

    // A target followed by object that moved.
    if (m_target.m_set == 1) {
        Vector3 moved = target->getPositionVector() - m_target.m_position;
        float distance = (float)sqrt(moved.x * moved.x + moved.z * moved.z);
        if (distance > 1.0f) {
            unsigned char visible = target->get_visible(first->m_owner);
            if (visible == 15 || (visible == 128 && target->m_master->m_fogVisibility != 0))
                attackObject(target, target->getPositionVector().x, target->getPositionVector().z);
            else
                moveToPlace(NULL, m_target.m_position.x, m_target.m_position.z, 0.0f, 0, 1, 0);
            return 0;
        }
    }

    if (isMoving() == 1)
        *rebuild = 1;
    else if (isPathPending() == 0)
        m_groupFlags |= 8;
    float distance = target->distance_to_place(m_position.x, m_position.z, m_position.y);
    if (distance <= m_target.m_range) {
        stopAndClearPath();
        m_groupFlags |= 8;
    }
    unsigned int flags = m_groupFlags;
    if (!groupFlag(flags, 3) || !groupFlag(flags, 4))
        return 0;
    m_groupFlags = flags & ~0x10;
    int count = m_unitCount;
    const unsigned char *from = reinterpret_cast<const unsigned char *>(m_units);
    unsigned char *to = reinterpret_cast<unsigned char *>(s_transports);
    for (unsigned int i = 0; i < (unsigned int)(count * 4); i++)
        to[i] = from[i];
    grouping->placeAttackers(this, m_units, m_unitCount, target, &m_attackPlaces, m_path->m_path, m_target.m_range);
    if (m_attackPlaces.m_count > 0) {
        sendUnitsToPlaces(&m_attackPlaces, s_transports, count);
        return 1;
    }
    sendUnitsAtTarget(s_transports, count, target->m_id, 1);
    return 1;
}

// 0x7eb740
void BUnitGroup::buildFormation(int formation)
{
    if (m_unitCount <= 0)
        return;
    if (m_formation == NULL) {
        m_formation = new BFormation();
        if (m_formation == NULL)
            return;
    }
    int chosen = 2;
    int type = formation;
    if (formation == -1) {
        type = m_chosenFormation;
        if (type == -1 || type == 0) {
            if (m_isInFormation == 1) {
                type = m_formation->m_type;
                if (type == 6)
                    type = 2;
            } else {
                UnitPath *path = g_game->world->findPath(m_path->lastPathNumber());
                if (path != NULL || (path = m_path->m_path) != NULL) {
                    const Vector3 *end =
                        path->m_pointCount >= 2 ? &static_cast<Vector3 *>(path->m_points)[path->m_pointCount - 1] : &s_noEnd;
                    Vector3 toEnd = *end - m_position;
                    toEnd.y = 0.0f;
                    WorldPlayer *player = g_game->world->m_players[m_owner].get();
                    int lineDistance = player->m_minColumnDistance;
                    float columnDistance = (float)player->m_columnToLineDistance;
                    if (m_target.m_id != -1)
                        columnDistance = m_target.m_radius + m_target.m_range + columnDistance;
                    if (isAtPathEnd() == 1 && FUN_007ddcf0() == 0) {
                        if (m_formation->m_type == 1 && toEnd.length() < columnDistance)
                            goto chosen;
                        if (m_formation->m_type != 1 && toEnd.length() < (float)lineDistance)
                            goto chosen;
                        if (toEnd.length() > (float)lineDistance && toEnd.length() > columnDistance)
                            chosen = 1;
                    } else {
                        chosen = 1;
                    }
                }
            chosen:
                if (groupFlag(m_groupFlags, 2))
                    chosen = 2;
                type = FUN_007d8400() != 1 ? chosen : 0;
            }
        }
    }
    if (m_formation->m_type != type || formation != -1) {
        if (m_previousFormation != NULL)
            delete m_previousFormation;
        m_previousFormation = m_formation;
        m_formation = new BFormation();
        if (m_formation == NULL) {
            if (m_previousFormation != NULL)
                delete m_previousFormation;
            m_previousFormation = NULL;
            return;
        }
    }
    switch (type) {
    case 0:
        if (m_formation->m_type != 0 || m_formation->m_slotCount != m_unitCount)
            m_formation->createFromUnits(this);
        break;
    case 1:
        if (m_formation->m_type != 1 || m_formation->m_slotCount != m_unitCount) {
            m_formation->createColumnLine(this, 2, -1, m_previousFormation, 0, 0);
            return;
        }
        break;
    case 2:
        if (m_formation->m_type != 2 || m_formation->m_slotCount != m_unitCount) {
            m_formation->createColumnLine(this, -1, 2, m_previousFormation, 0, 0);
            return;
        }
        break;
    case 3:
        if (m_formation->m_type != 3 || m_formation->m_slotCount != m_unitCount) {
            m_formation->createBox(this, m_previousFormation);
            return;
        }
        break;
    case 4:
        if (m_formation->m_type != 4 || m_formation->m_slotCount != m_unitCount) {
            m_formation->createPerimeter(this);
            return;
        }
        break;
    case 5:
        if (m_formation->m_type != 5 || m_formation->m_slotCount != m_unitCount)
            m_formation->createFromUnitsBehind(this);
        break;
    case 7:
        if (m_formation->m_type != 7 || m_formation->m_slotCount != m_unitCount) {
            m_formation->createColumnLine(this, -1, 2, m_previousFormation, 1, 0);
            return;
        }
        break;
    case 8:
        if (m_formation->m_type != 8 || m_formation->m_slotCount != m_unitCount) {
            m_formation->createColumnLine(this, -1, 2, m_previousFormation, 0, 1);
            return;
        }
        break;
    }
    int turned = 0;
    m_formation->transform(this, &turned, 0);
}

// 0x7ebc50
void BUnitGroup::finishStep()
{
    if (getFlag(0) == 1)
        m_storedPositions.addPoint(this, &m_newPosition, &m_direction, &m_up, &m_side);
    int moving = getFlag(1);
    BMotion::finishStep();
    if (moving == 1 && !getFlag(1))
        m_groupFlags |= 2;
}

// 0x7ebcc0
int BUnitGroup::updateOtherCommand(int *rebuild)
{
    float distance = FLT_MAX;
    RGE_Static_Object *target = g_game->world->getObject(m_target.m_id);
    if (target != NULL)
        distance = target->distance_to_place(m_position.x, m_position.z, 0.0f);
    if (isMoving() == 1 && (target == NULL || distance > m_target.m_range)) {
        *rebuild = 1;
        return 0;
    }
    if (target != NULL) {
        for (int i = 0; i < m_unitCount; i++) {
            RGE_Static_Object *unit = g_game->world->getObject(m_units[i]);
            if (unit != NULL) {
                unit->stop();
                unit->stopAndResetPath();
                if (m_currentCommand == 0x2713)
                    static_cast<RGE_Action_Object *>(unit)->startTaskFor(target, target->m_x, target->m_y, target->m_z, 0,
                                                                      3);
                else
                    unit->interactWith(target, target->m_x, target->m_y, target->m_z);
            }
        }
    }
    m_currentCommand = -1;
    clearCommand();
    m_groupFlags &= ~4;
    return m_isInFormation == 0;
}

// 0x7ebe40
// The target's clearing is called out of line here (0x7e5340), on the
// group's m_target (see group.h).
int BUnitGroup::updateMoveCommand(int *rebuild)
{
    if ((getFlag(1) == true && m_isInFormation == 0) || isMoving() == 1) {
        *rebuild = 1;
        return 0;
    }
    if (m_pathingWaitCount == 0 && isPathPending() == 0) {
        m_currentCommand = -1;
        m_groupFlags &= ~4;
        if (m_isInFormation == 0) {
            m_groupFlags |= 0x20;
            sendUnitsToFormation(m_formation, 1, -1, m_units, m_unitCount);
            return 1;
        }
        m_target.clear();
    }
    return 0;
}

// 0x7ebf00
void BFormation::clearSlots()
{
    for (int i = 0; i < m_slotRoom; i++) {
        m_slots[i].m_unitId = -1;
        m_slots[i].m_positionFilled = 0;
    }
}

// 0x7ebf40
void BUnitGroup::clearMoveFailures(int index)
{
    if (index != -1)
        m_specificMoves[index].m_failures = 0;
}

// The attack places' save: the linker's one copy of identical code (at
// 0x754770, WorldPlayerBase's slot 19): the places are not saved.
Result BAttackPlan::save(Stream *stream)
{
    return Result();
}

// The attack places' load, the same copy of identical code as the save's
// (at 0x754770): nothing is read.
Result BAttackPlan::load(Stream *stream)
{
    return Result();
}
