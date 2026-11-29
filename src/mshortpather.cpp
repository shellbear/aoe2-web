// mshortpather.cpp: MShortPather (mshortpather.h), a pathfinder (for short
// paths, by its name). Partly reconstructed: its command-line options (the
// category "MShortPather", its one option and the function that adds the
// category, which Engine::create calls twentieth), and the search the short
// way between two places takes (pathsys.cpp's findShortPath, 0x8005e0).
//
// Original path: not known (provisional). The file lies among the files
// directly under the source tree, between motion.cpp and path.cpp, and runs
// from 0x7f6de0 to 0x7fd480. It starts with a constructor (0x7f6de0, which
// counts the instances in 0xafd0d0), where the order of decorated names starts
// over after motion.cpp's last function (0x7f6c60): two constructors
// (0x7f6de0, 0x7f6e60), two destructors (0x7f6ef0, which frees the buffer the
// instances share when the last one goes, and 0x7f6f60), then the methods from
// 0x7f6ff0. At 0x7fd480 constructors start the next file, path.cpp or one in
// front of it (the third of them, 0x7fd510, counts its instances in 0xafd180,
// the first word after this file's data). Its static initialisers are 521
// and 522 (0x425ac0, 0x425b80), and its data runs from 0xafd0c8 (the shared
// buffer, its size and the count of instances) to 0xafd180, the category
// (0xafd0d4) and its option (0xafd110) among them.
//
// The adder's name is ours. It lies among the methods, after 0x7fb090 (which
// makes an object with the constructor 0x7f6de0) and in front of 0x7fb160:
// 40 of the file's functions lie in front of it and 24 after it, and none of
// their names is known.
// The name takes the form all the adders take: in BaseWorld's and World's
// files the adder sorts between the methods init_sprites and loadDatFile
// (game/baseworld.cpp), where no name starting "add" can.
//
// Written here besides: the two classes' constructors and destructors
// (0x7f6de0 to 0x7f6f60) and the pathfinder's clear (0x7f70c0) and init
// (0x7f9160), which the obstruction manager's setup reaches, and what clear
// calls last (0x7fa560, 0x7fa750; the array's out-of-line setSize, 0x7fc570,
// comes from its inline definition); the search (findPath, 0x7f7460) with
// its nodes (0x7f97c0, 0x7fa430, 0x7fb1d0), bounds (0x7f90e0, 0x7f9660),
// ignored objects (0x7f94a0, 0x7f9720), found obstructions (0x7f9340),
// paths (0x7fa3b0, 0x7fa3f0), the straight way (0x7fab10) and the
// polygon's helpers (0x7f8780, 0x7f8810, 0x7f8990, 0x7fa310, 0x7fa390,
// 0x7fafb0, 0x7fafd0, 0x7fb160, 0x7fc660); the polygons' build (0x7f9f10)
// with the rectangles of tiles and objects (0x7f96b0, 0x7f9b70, 0x7f9d80,
// 0x7fb940, 0x7fbab0), the polygons' array (0x7f9400, 0x7fb090) and the
// polygon's rectangles, hull and tests (0x7f6ff0, 0x7f71f0, 0x7f8ae0,
// 0x7f8b30, 0x7f9050, 0x7fa630).
//
// For the search besides: the path made of its nodes (makePath, 0x7fa200),
// the bounds grown (0x7fa8a0) and the ways out along a polygon's
// rectangles (findWaysOut, 0x7fb220) with the polygon's tests toward the
// four directions (0x7fb8e0, 0x7fbc70 to 0x7fc4c0).
//
// Not reconstructed yet: everything else from 0x7f6de0 to 0x7fd480.

#include "mshortpather.h"

#include <algorithm>
#include <float.h>
#include <math.h>
#include <stddef.h>
#include <string.h>

#include "engine/core/commandline.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/world.h"
#include "m_s_obj.h"
#include "map.h"
#include "obstructionmanager.h"
#include "stat_obj.h"

// 0xafd0c8: the buffer the first class's objects share, its size and their
// count.
ShortPathPoint *g_hullPoints;
int g_hullPointCapacity;
int g_shortPathPolygonCount;

// 0x425ac0 (static initialiser 521)
// The option LOGPATH. Nothing in this build reads it: only its static
// initialiser writes its m_set. The names are ours; they sort as the static
// initialisers' addresses do (the compiler emits a file's initialisers,
// ??__E<name>, in the order of their names).
static CommandLineCategory s_commandLineOptions("MShortPather");   // 0xafd0d4
// 0x425b80 (static initialiser 522)
static FlagCommandLineHandler s_logPath(&s_commandLineOptions, "LOGPATH", "???");   // 0xafd110

// The size of a float, its sign bit cleared where it is kept (the
// executable masks the stored value; no call to fabs).
static inline float absolute(float value)
{
    *(unsigned int *)&value &= 0x7fffffff;
    return value;
}

static bool intersectSegments(const ShortPathSegment *a, const ShortPathSegment *b, ShortPathPoint *at);

// 0x9e2528: the sixteen directions round a place that findWaysOut starts
// from inside a rectangle (the four axes, the four diagonals, then the
// eight between), and 0x9e25a8: its four directions (toward smaller y,
// larger y, smaller x, larger x).
// TODO(decomp): the twelfth direction repeats the eleventh (0.92388,
// -0.38268) where (0.38268, -0.92388) would complete the ring; kept.
static const ShortPathPoint s_escapeDirections[16] = {
    {0.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, -1.0f}, {-1.0f, 0.0f},
    {0.70710677f, 0.70710677f}, {0.70710677f, -0.70710677f}, {-0.70710677f, -0.70710677f},
    {-0.70710677f, 0.70710677f}, {0.38268343f, 0.92387950f}, {0.92387950f, 0.38268343f},
    {0.92387950f, -0.38268343f}, {0.92387950f, -0.38268343f}, {-0.38268343f, -0.92387950f},
    {-0.92387950f, -0.38268343f}, {-0.92387950f, 0.38268343f}, {-0.38268343f, 0.92387950f},
};
static const ShortPathPoint s_directions[4] = {{0.0f, -1.0f}, {0.0f, 1.0f}, {-1.0f, 0.0f}, {1.0f, 0.0f}};

// A copy byte by byte as an indexed loop (inline: the executable expands it,
// the source addressed by its distance from the target; lever ch).
static inline void copyBytesIndexed(void *to, const void *from, unsigned int size)
{
    char *target = static_cast<char *>(to);
    const char *source = static_cast<const char *>(from);
    for (unsigned int i = 0; i < size; i++)
        target[i] = source[i];
}

// 0x7f6de0
ShortPathPolygon::ShortPathPolygon()
{
    m_count = 0;
    m_capacity = 0x20;
    m_vertices = (ShortPathPoint *)new char[0x100];
    m_marks = new int[m_capacity];
    m_maxY = 0.0f;
    m_maxX = 0.0f;
    m_minY = 0.0f;
    m_minX = 0.0f;
    m_rectCount = 0;
    m_rectCapacity = 8;
    m_rects = (ShortPathRect *)new char[0xa0];
    g_shortPathPolygonCount++;
}

// 0x7f6e60
ShortPathFinder::ShortPathFinder(RGE_Obstruction_Manager *manager)
{
    init();
    m_manager = manager;
}

// 0x7f6ef0
ShortPathPolygon::~ShortPathPolygon()
{
    if (m_rects != NULL)
        delete[] (char *)m_rects;
    if (m_vertices != NULL)
        delete[] (char *)m_vertices;
    if (m_marks != NULL)
        delete[] m_marks;
    if (--g_shortPathPolygonCount == 0) {
        if (g_hullPoints != NULL) {
            delete[] (char *)g_hullPoints;
            g_hullPoints = NULL;
        }
        g_hullPointCapacity = 0;
    }
}

// 0x7f6f60
ShortPathFinder::~ShortPathFinder()
{
    clear();
    init();
}

// 0x7f6ff0
// 0.988 with the copy through copyBytesIndexed (lever
// ch); the rest is registers only.
bool ShortPathPolygon::addRect(const ShortPathRect *rect, char unique)
{
    if (unique == 1 && m_rects != NULL) {
        for (int i = 0; i < m_rectCount; i++) {
            if (m_rects[i].id == rect->id)
                return false;
        }
    }
    ShortPathRect *rects;
    if (m_rectCount < m_rectCapacity) {
        rects = m_rects;
    } else {
        m_rectCapacity += 16;
        rects = new ShortPathRect[m_rectCapacity];
        if (m_rects != NULL) {
            copyBytesIndexed(rects, m_rects, m_rectCount * (int)sizeof(ShortPathRect));
            delete[] m_rects;
        }
        m_rects = rects;
    }
    rects[m_rectCount] = *rect;
    m_rectCount++;
    return true;
}

// 0x7f70c0
void ShortPathFinder::clear()
{
    for (int i = 0; i < m_polygonsMade; i++) {
        if (m_polygons[i] != NULL)
            delete m_polygons[i];
    }
    m_polygonCount = 0;
    m_polygonsMade = 0;
    if (m_polygons != NULL)
        delete[] m_polygons;
    m_polygons = NULL;
    if (m_found != NULL)
        delete[] m_found;
    if (unk_0x98 != NULL)
        delete[] (char *)unk_0x98;
    if (m_fromPaths != NULL) {
        delete[] m_fromPaths;
        m_fromPaths = NULL;
    }
    if (m_toPaths != NULL) {
        delete[] m_toPaths;
        m_toPaths = NULL;
    }
    if (m_ignored != NULL) {
        delete[] m_ignored;
        m_ignored = NULL;
        m_ignoring = 0;
        m_ignoredCount = 0;
        m_ignoredCapacity = 0;
    }
    deleteAllNodes();
}

// 0x7f71f0
int ShortPathPolygon::relation(float *min, float *max, char *outside)
{
    if (outside == NULL)
        return 0;
    float left = min[0];
    float top = min[1];
    float right = max[0];
    float bottom = max[1];
    if (!(left > m_maxX || top > m_maxY || m_minX > right || m_minY > bottom)) {
        outside[0] = 1;
        outside[1] = 1;
        outside[2] = 1;
        outside[3] = 1;
        int inside = 0;
        if (contains(left, top)) {
            inside = 1;
            outside[0] = 0;
        }
        if (contains(right, top)) {
            inside++;
            outside[1] = 0;
        }
        if (contains(right, bottom)) {
            inside++;
            outside[2] = 0;
        }
        if (contains(left, bottom)) {
            inside++;
            outside[3] = 0;
        }
        if (inside == 4)
            return 3;
        if (inside != 0)
            return 2;
        for (int i = 0; i < m_count; i++) {
            if (left <= m_vertices[i].x && m_vertices[i].x <= right && top <= m_vertices[i].y &&
                m_vertices[i].y <= bottom)
                return 1;
        }
        float from[2];
        float to[2];
        float hit[2];
        int edge;
        from[0] = left;
        from[1] = top;
        to[0] = right;
        to[1] = top;
        if (findCrossing(1, (ShortPathNode *)from, to, hit, &edge))
            return 1;
        from[0] = right;
        from[1] = bottom;
        if (findCrossing(1, (ShortPathNode *)from, to, hit, &edge))
            return 1;
        to[0] = left;
        to[1] = bottom;
        if (findCrossing(1, (ShortPathNode *)from, to, hit, &edge))
            return 1;
        from[0] = left;
        from[1] = top;
        if (findCrossing(1, (ShortPathNode *)from, to, hit, &edge))
            return 1;
    }
    return 0;
}

// 0x7f7460
// tools/greedy/ehstates.py --summary: no states; 22 executable slots split
// (slotmap.py); the first divergence is a frame slot, not a state: the
// frame's sharing, as noted below.
// 0.889 with the next corner's wrap in the executable's sense
// (ifflip); the end test's !(a >= b) through a __forceinline bool helper (the
// executable makes a setae flag) changes nothing; compare.py counts one more
// call of addNode in the executable (9 sites) than in this build, where the
// source writes every call the executable makes (tail merging, not yet
// placed); the plus pass keeps nothing. The missing call is
// the odd corner's: this build shares one call of addNode between the
// backward and forward branches (choosing the node and corner first), the
// executable makes both; storing each result, or `continue` after the first,
// changes nothing (two attempts). The target's distance is stored as a float
// before the radius is taken off, as the executable rounds it (a precision
// fix, lever dc; 0.890).
// 0.888 with the previous path's wrap and the bottom's cap
// as ternaries (the executable's conditional moves). The
// bounds' bottom cap is a conditional store in the executable
// (jl over the store at 0x7f77cc), written as the `if` again: 0.890, order
// 0.740 to 0.742.
// 0.813 (two attempts): the calls, their arguments, the tests and the stores
// follow the executable's in order; it keeps the goal's y in a second frame
// slot (reloaded after the calls that take the goal), counts the paths out
// of the start's polygon down, and lays the blocks out in another order
// (its frame 0xc4 bytes, this build's 0xd4): registers and layout only.
// The lowest distance kept with (std::min) gives the executable's compare
// and branch (lever ff: 0.859).
int ShortPathFinder::findPath(float fromX, float fromY, float radius, float toX, float toY, int targetId, float range,
                          unsigned int groundKinds, UnitPath *path, char keepBounds, int player, int *others,
                          int otherCount, int mode)
{
    if (!keepBounds) {
        m_bounds[0] = -1;
        m_bounds[1] = -1;
        m_bounds[2] = -1;
        m_bounds[3] = -1;
    }
    if (path == NULL)
        return 4;
    setMapBounds(radius);
    if (!inBounds(fromX, fromY) || !inBounds(toX, toY))
        return 4;
    float from[2];
    from[0] = fromX;
    from[1] = fromY;
    float to[2];
    to[0] = toX;
    to[1] = toY;
    RGE_Static_Object *target = targetId >= 0 ? g_game->world->getObject(targetId) : NULL;
    float distance;
    if (target != NULL) {
        float dx = (float)fabs(fromX - target->m_x);
        float dy = (float)fabs(fromY - target->m_y);
        float gapX = dx - target->m_master->m_radiusX;
        float gapY = dy - target->m_master->m_radiusY;
        gapX = 0.0f > gapX ? 0.0f : gapX;
        gapY = 0.0f > gapY ? 0.0f : gapY;
        distance = gapY * gapY + gapX * gapX;
    } else {
        distance = (fromY - toY) * (fromY - toY) + (fromX - toX) * (fromX - toX);
    }
    if (distance <= (radius + range) * (radius + range))
        return 0;
    reserveFound(0x100);
    float half;
    if (radius > 0.0f)
        half = radius * 0.5f;
    else
        half = 0.0f;
    m_manager->setGrowBounds(radius > 0.0f, half);
    m_manager->unmarkTiles();
    m_manager->setIgnoredObjects(m_ignoring, m_ignored, m_ignoredCount);
    if (mode == 0 || mode == 1) {
        if (tryStraightWay(from, to, groundKinds, targetId, radius, path, player, others, otherCount)) {
            m_manager->unmarkTiles();
            m_manager->setGrowBounds(0, 0.0f);
            return 1;
        }
        if (mode == 1)
            return 3;
    }
    int steps = 0;
    int restarts = 0;
    if (!keepBounds || m_bounds[0] == -1) {
        if (fromX < toX) {
            m_bounds[0] = (int)fromX;
            m_bounds[2] = (int)toX;
        } else {
            m_bounds[0] = (int)toX;
            m_bounds[2] = (int)fromX;
        }
        if (fromY < to[1]) {
            m_bounds[1] = (int)fromY;
            m_bounds[3] = (int)to[1];
        } else {
            m_bounds[1] = (int)to[1];
            m_bounds[3] = (int)fromY;
        }
        m_bounds[0] -= 2;
        m_bounds[1] -= 2;
        m_bounds[2] += 2;
        m_bounds[3] += 2;
        if (m_bounds[0] < 0)
            m_bounds[0] = 0;
        if (m_bounds[2] >= m_manager->m_width)
            m_bounds[2] = m_manager->m_width - 1;
        if (m_bounds[1] < 0)
            m_bounds[1] = 0;
        if (m_bounds[3] >= m_manager->m_height)
            m_bounds[3] = m_manager->m_height - 1;
        keepBounds = 0;
    }
    // Without a target, the first object found standing at the goal is
    // taken for one.
    if (target == NULL) {
        m_manager->findObstructions(to[0], to[1], 0.0f, 0.0f, 0x20, &m_foundCount, m_found, m_foundCapacity, player,
                                others, otherCount);
        for (int i = 0; i < m_foundCount; i++) {
            if (m_found[i]->m_object != NULL) {
                target = m_found[i]->m_object;
                break;
            }
        }
    }
    recycleNodes(0);
    ShortPathNode *best = NULL;
    float lowest = (float)sqrt((fromY - to[1]) * (fromY - to[1]) + (fromX - to[0]) * (fromX - to[0]));
    bool reached = false;
    bool sameFound = false;
    bool toCrowded = false;
    int toPath = -1;
    float reach = radius + range;
    int fromPolygon;
    int toPolygon;
restart:
    if (steps < m_maxSteps && restarts <= 1) {
        closeAll(0);
        if (!keepBounds && restarts == 0)
            buildPolygons(groundKinds, radius, player, others, otherCount);
        ShortPathNode *start = addNode(0, 1, NULL, from, to, -1, -1, -1, 0);
        if (start == NULL) {
            m_manager->unmarkTiles();
            m_manager->setGrowBounds(0, 0.0f);
            return 4;
        }
        fromPolygon = polygonContaining(from);
        toPolygon = polygonContaining(to);
        sameFound = false;
        char sameUsable = 1;
        if (fromPolygon >= 0) {
            if (fromPolygon == toPolygon) {
                int sameCount;
                path->m_pointCount = 0;
                int found = findWaysOut(m_polygons[fromPolygon], from, to, target, radius, range, groundKinds, 0x40,
                                         0, player, path, NULL, 1, &sameCount, others, otherCount, &sameUsable);
                if (found == 0) {
                    m_manager->unmarkTiles();
                    m_manager->setGrowBounds(0, 0.0f);
                    if (target != NULL && targetId < 1)
                        return 2;
                    return 1;
                }
                if (found == 3 || !sameUsable) {
                    m_manager->unmarkTiles();
                    m_manager->setGrowBounds(0, 0.0f);
                    return 3;
                }
                if (found == 1)
                    sameFound = true;
            }
            int count = 0;
            clearFromPaths();
            char unused;
            findWaysOut(m_polygons[fromPolygon], from, NULL, NULL, radius, range, groundKinds, 0x40, 1, player,
                         m_fromPaths, NULL, 4, &count, others, otherCount, &unused);
            if (count < 1) {
                m_manager->unmarkTiles();
                m_manager->setGrowBounds(0, 0.0f);
                return 3;
            }
            closeNode(0, start);
            for (int i = 0; i < count; i++) {
                int points = m_fromPaths[i].m_pointCount;
                if (points < 2)
                    continue;
                ShortPathNode *node = start;
                int j;
                for (j = 1; j < points - 1; j++) {
                    Vector3 *point = &((Vector3 *)m_fromPaths[i].m_points)[j];
                    float place[2];
                    place[0] = point->x;
                    place[1] = point->z;
                    node = addNode(0, 0, node, place, to, fromPolygon, -1, -1, 0);
                    if (node == NULL)
                        break;
                }
                if (node != NULL) {
                    Vector3 *point = &((Vector3 *)m_fromPaths[i].m_points)[j];
                    float place[2];
                    place[0] = point->x;
                    place[1] = point->z;
                    addNode(0, 1, node, place, to, fromPolygon, -1, -1, 0);
                }
            }
        }
        // The ways out of the goal's polygon: their ends put in as its
        // corners (by the edge they leave from, the nearest first), marked
        // with the way's number.
        toCrowded = false;
        if (toPolygon >= 0) {
            clearToPaths();
            m_polygons[toPolygon]->resetMarks();
            int count = 0;
            int ranks[4];
            char unused;
            int found = findWaysOut(m_polygons[toPolygon], to, NULL, NULL, radius, range, groundKinds, 0x40, 0,
                                     player, m_toPaths, ranks, 4, &count, others, otherCount, &unused);
            if (found == 5)
                toCrowded = true;
            int order[4];
            for (int i = 0; i < count; i++)
                order[i] = i;
            float distances[4];
            if (count > 0) {
                ShortPathPolygon *polygon = m_polygons[toPolygon];
                for (int i = 0; i < count; i++) {
                    int rank = ranks[i];
                    if (rank == 0)
                        rank = polygon->m_count;
                    Vector3 *end = &((Vector3 *)m_toPaths[i].m_points)[m_toPaths[i].m_pointCount - 1];
                    float dx = end->x - polygon->m_vertices[rank - 1].x;
                    float dy = end->z - polygon->m_vertices[rank - 1].y;
                    distances[i] = dy * dy + dx * dx;
                }
                for (int i = 0; i < count; i++) {
                    for (int j = i + 1; j < count; j++) {
                        if (ranks[i] > ranks[j] || (ranks[i] == ranks[j] && distances[i] > distances[j])) {
                            int rank = ranks[i];
                            ranks[i] = ranks[j];
                            ranks[j] = rank;
                            float distance = distances[i];
                            distances[i] = distances[j];
                            int index = order[i];
                            order[i] = order[j];
                            distances[j] = distance;
                            order[j] = index;
                        }
                    }
                }
            }
            int inserted = 0;
            for (int i = 0; i < count; i++) {
                int index = order[i];
                Vector3 *end = &((Vector3 *)m_toPaths[index].m_points)[m_toPaths[index].m_pointCount - 1];
                ShortPathPoint place;
                place.x = end->x;
                place.y = end->z;
                int rank = ranks[i];
                m_polygons[toPolygon]->insertVertex(&place, rank + inserted, index);
                if (rank != 0)
                    inserted++;
            }
        }
        // The search: the open list's first node each step.
        while (true) {
            float closest = lowest;
            if (steps >= m_maxSteps)
                goto done;
            ShortPathNode *node = m_open[0].m_next;
            steps++;
            if (node == NULL)
                goto done;
            ShortPathNode *step;
            for (step = node; step != NULL; step = step->m_parent) {
                if (step->m_x < radius || step->m_x > (float)m_manager->m_width - radius || step->m_y < radius
                    || step->m_y > (float)m_manager->m_height - radius)
                    break;
            }
            if (step != NULL) {
                closeNode(0, node);
                continue;
            }
            if (node->m_x < (float)m_bounds[0] + radius || node->m_x > (float)(m_bounds[2] + 1) - radius
                || node->m_y < (float)m_bounds[1] + radius || node->m_y > (float)(m_bounds[3] + 1) - radius) {
                // Out of the area searched: it grows and the search starts
                // over.
                if (!growBounds(2, groundKinds, radius, player, others, otherCount))
                    goto done;
                restarts++;
                goto restart;
            }
            closeNode(0, node);
            if (target != NULL) {
                float distance = target->distance_to_place(node->m_x, node->m_y, 0.0f);
                if (distance - radius <= range + 0.0001f) {
                    reached = targetId >= 0;
                    best = node;
                    goto done;
                }
            } else if ((node->m_y - to[1]) * (node->m_y - to[1]) + (node->m_x - to[0]) * (node->m_x - to[0])
                       <= reach * reach + 0.0001f) {
                reached = true;
                best = node;
                goto done;
            }
            lowest = (std::min)(lowest, node->m_toGoal);
            ShortPathNode *nearest = node->m_toGoal < closest ? node : best;
            bool atVertex = node->m_vertex >= 0;
            int hitPolygon = -1;
            float hit[2];
            int hitVertex;
            if (!findHit(!atVertex, node, to, hit, &hitPolygon, &hitVertex)) {
                m_manager->markTilesOnLine(node->m_x, node->m_y, to[0], to[1], groundKinds);
                if (!m_manager->lineBlocked(node->m_x, node->m_y, to[0], to[1], 0x40, player, others, otherCount)) {
                    best = addNode(0, 0, node, to, to, -1, -1, -1, 0);
                    reached = true;
                    goto done;
                }
                if (toPolygon >= 0 && toPolygon == node->m_polygon && atVertex) {
                    ShortPathPolygon *polygon = m_polygons[toPolygon];
                    if (polygon->getMark(node->m_vertex) >= 0) {
                        toPath = polygon->getMark(node->m_vertex);
                        if (toPath < 0) {
                            best = addNode(0, 0, node, to, to, -1, -1, -1, 0);
                            reached = true;
                            goto done;
                        }
                        reached = true;
                        best = node;
                        goto done;
                    }
                }
            } else if (fromPolygon == -1 && toPolygon == -1) {
                m_manager->markTilesOnLine(node->m_x, node->m_y, hit[0], hit[1], groundKinds);
                if (m_manager->lineBlocked(node->m_x, node->m_y, hit[0], hit[1], 0x40, player, others,
                                            otherCount)) {
                    best = nearest;
                    continue;
                }
            }
            best = nearest;
            if (hitPolygon < 0)
                continue;
            if (hitPolygon == node->m_polygon && node->m_vertex >= 0)
                continue;
            // Round the polygon met both ways from the place it is met, half
            // its corners each, and the last corner of an odd count the
            // cheaper way.
            ShortPathNode *backward = addNode(0, 0, node, hit, to, hitPolygon, -1, -1, 0);
            if (backward->m_toGoal < lowest) {
                lowest = backward->m_toGoal;
                best = backward;
            }
            int vertexCount = m_polygons[hitPolygon]->m_count;
            int next = hitVertex;
            int previous = hitVertex - 1;
            int half = vertexCount / 2;
            int last = vertexCount - 1;
            previous = previous < 0 ? last : previous;
            ShortPathNode *forward = backward;
            for (; half > 0; half--) {
                if (backward != NULL)
                    backward = addNode(0, 1, backward, &m_polygons[hitPolygon]->m_vertices[previous].x, to,
                                       hitPolygon, previous, -1, 0);
                if (forward != NULL)
                    forward = addNode(0, 1, forward, &m_polygons[hitPolygon]->m_vertices[next].x, to, hitPolygon,
                                      next, -1, 0);
                previous = previous - 1 < 0 ? last : previous - 1;
                next = next + 1 >= vertexCount ? 0 : next + 1;
            }
            if (vertexCount % 2 == 1) {
                if (backward != NULL && (forward == NULL || forward->m_cost > backward->m_cost))
                    addNode(0, 1, backward, &m_polygons[hitPolygon]->m_vertices[previous].x, to, hitPolygon,
                            previous, -1, 0);
                else if (forward != NULL)
                    addNode(0, 1, forward, &m_polygons[hitPolygon]->m_vertices[next].x, to, hitPolygon, next, -1,
                            0);
            }
        }
    }
done:
    int result = 3;
    if (best != NULL || sameFound) {
        if (reached || !sameFound
            || (best != NULL
                && !((best->m_y - to[1]) * (best->m_y - to[1]) + (best->m_x - to[0]) * (best->m_x - to[0])
                     >= (((Vector3 *)path->m_points)[path->m_pointCount - 1].z - to[1])
                                * (((Vector3 *)path->m_points)[path->m_pointCount - 1].z - to[1])
                            + (((Vector3 *)path->m_points)[path->m_pointCount - 1].x - to[0])
                                  * (((Vector3 *)path->m_points)[path->m_pointCount - 1].x - to[0])))) {
            path->m_pointCount = 0;
            makePath(path, best, groundKinds, player, others, otherCount);
            if (reached) {
                result = 1;
                if (toPath < 0)
                    goto finish;
                UnitPath *way = &m_toPaths[toPath];
                for (int i = way->m_pointCount - 2; i >= 0; i--)
                    path->appendPoint(((Vector3 *)way->m_points)[i]);
                if (!toCrowded)
                    goto finish;
                // The last step dropped when obstructions other than the
                // target stand on it.
                int end = path->m_pointCount - 1;
                Vector3 *points = (Vector3 *)path->m_points;
                m_manager->markTilesOnLine(points[end].x, points[end].z, points[end - 1].x, points[end - 1].z,
                                        groundKinds);
                m_manager->findObstructions(points[end].x, points[end].z, points[end - 1].x, points[end - 1].z, 0x40,
                                        &m_foundCount, m_found, m_foundCapacity, player, others, otherCount);
                if (m_foundCount <= 1 && (m_foundCount != 1 || (int)m_found[0]->m_id == targetId))
                    goto finish;
                path->removePoint(end);
            }
        }
        Vector3 *end = &((Vector3 *)path->m_points)[path->m_pointCount - 1];
        result = 2;
        if (absolute(end->x - from[0]) < 1e-07f && absolute(end->z - from[1]) < 1e-07f) {
            path->m_pointCount = 0;
            result = 3;
        }
        if ((end->z - to[1]) * (end->z - to[1]) + (end->x - to[0]) * (end->x - to[0])
            >= (fromY - toY) * (fromY - toY) + (fromX - toX) * (fromX - toX)) {
            path->m_pointCount = 0;
            result = 3;
        }
    }
finish:
    m_manager->unmarkTiles();
    m_manager->setGrowBounds(0, 0.0f);
    return result;
}

// 0x7f8780
bool ShortPathPolygon::contains(float x, float y)
{
    bool inside = false;
    int previous = m_count - 1;
    for (int i = 0; i < m_count; i++) {
        float y1 = m_vertices[i].y;
        float y2 = m_vertices[previous].y;
        if (((y1 <= y && y < y2) || (y2 <= y && y < y1))
            && x <= (m_vertices[previous].x - m_vertices[i].x) * (y - y1) / (y2 - y1) + m_vertices[i].x)
            inside = !inside;
        previous = i;
    }
    return inside;
}

// 0x7f8810
// 0.948 with the side as a one-element array
// (lever cs, arr3 --wide): its own frame slots, as the executable has them.
// Besides: the copies, the call, the tests and the stores are the executable's
// in order; it lays the three places out in another order in its frame and
// keeps the count and the pointers in other registers (layout only).
bool ShortPathPolygon::findCrossing(char anywhere, ShortPathNode *node, float *goal, float *hit, int *edge)
{
    float nearest = 1e+11f;
    *edge = -1;
    ShortPathSegment line;
    line.start.x = node->m_x;
    line.start.y = node->m_y;
    line.end.x = goal[0];
    line.end.y = goal[1];
    for (int i = 1; i <= m_count; i++) {
        ShortPathSegment side[1];
        side[0].start = m_vertices[i - 1];
        if (i == m_count)
            side[0].end = m_vertices[0];
        else
            side[0].end = m_vertices[i];
        ShortPathPoint crossing;
        if (!intersectSegments(&line, side, &crossing))
            continue;
        if (!anywhere && absolute(crossing.x - node->m_x) < 1e-07f && absolute(crossing.y - node->m_y) < 1e-07f)
            continue;
        float distance = (crossing.y - node->m_y) * (crossing.y - node->m_y)
                         + (crossing.x - node->m_x) * (crossing.x - node->m_x);
        if (*edge < 0 || distance < nearest) {
            *edge = i;
            hit[1] = crossing.y;
            hit[0] = crossing.x;
            nearest = distance;
        }
    }
    if (*edge == m_count)
        *edge = 0;
    return *edge >= 0;
}

// 0x7f8990
// Where two lines cross, when they do between their ends (within 1e-7 of
// them). TODO(decomp): the test that they are not parallel takes the bits of
// the denominator's size as an unsigned number, so that only a denominator of
// exactly 0 fails it.
static bool intersectSegments(const ShortPathSegment *a, const ShortPathSegment *b, ShortPathPoint *at)
{
    float denominator = (a->end.x - a->start.x) * (b->end.y - b->start.y)
                        - (b->end.x - b->start.x) * (a->end.y - a->start.y);
    float alongA = (b->end.x - b->start.x) * (a->start.y - b->start.y)
                   - (a->start.x - b->start.x) * (b->end.y - b->start.y);
    if ((float)(*(unsigned int *)&denominator & 0x7fffffff) < 1e-07f)
        return false;
    float inverse = 1.0f / denominator;
    float alongB = (a->end.x - a->start.x) * (a->start.y - b->start.y)
                   - (a->start.x - b->start.x) * (a->end.y - a->start.y);
    alongA = alongA * inverse;
    alongB = inverse * alongB;
    if (alongA >= -1e-07f && 1.0f + 1e-07f >= alongA && alongB >= -1e-07f && 1.0f + 1e-07f >= alongB) {
        at->x = (a->end.x - a->start.x) * alongA + a->start.x;
        at->y = (a->end.y - a->start.y) * alongA + a->start.y;
        return true;
    }
    return false;
}

// 0x7f8ae0
bool ShortPathPolygon::absorb(ShortPathPolygon *other)
{
    for (int i = 0; i < other->m_rectCount; i++)
        addRect(&other->m_rects[i], 1);
    addPoints(other->m_vertices, other->m_count);
    return true;
}

// The direction from one place to another as a number of degrees from 0 to
// 360 that grows with the angle (from the sides' ratio, not their arc
// tangent), its quadrant from the signs' bits (inlined in addPoints).
static inline float pseudoAngle(float dx, float dy)
{
    unsigned int bitsX = *(unsigned int *)&dx & 0x7fffffff;
    float sizeX = *(float *)&bitsX;
    unsigned int bitsY = *(unsigned int *)&dy & 0x7fffffff;
    float sizeY = *(float *)&bitsY;
    float angle;
    if (sizeY + sizeX == 0.0f)
        angle = 0.0f;
    else
        angle = dy / (sizeY + sizeX);
    if ((*(unsigned int *)&dx & 0x80000000) != 0)
        angle = 2.0f - angle;
    else if ((*(unsigned int *)&dy & 0x80000000) != 0)
        angle += 4.0f;
    return angle * 90.0f;
}

// 0x7f8b30
// 0.897 with pseudoAngle's sizes taken from the
// float's bits in a register (the executable loads the stored float into
// a register, masks a copy and keeps the bits for the sign tests); the
// sign of x tested as `< 0` instead changes nothing. The rest: start
// corner and turn kept in other frame slots (layout only).
// 0.864 with the corners' copy through copyBytesIndexed (lever
// ch). Two attempts: the calls, the tests, the branches and the stores
// follow the executable's in order; it keeps other values in registers and
// frame slots and places the hull's two branches the other way round.
// TODO(decomp): a point given is left out only when it lies at one of the
// polygon's own corners, not at another point given; the corners are copied
// byte by byte (a loop of the executable's own).
// next declared at the top (declup top: same 0.908).
void ShortPathPolygon::addPoints(const ShortPathPoint *points, int count)
{
    int next = 0;
    int total = m_count;
    if (g_hullPointCapacity < count + total) {
        int size = count + total + 16;
        if (g_hullPoints != NULL)
            delete[] g_hullPoints;
        g_hullPoints = new ShortPathPoint[size];
        g_hullPointCapacity = size;
        total = m_count;
    }
    {
        copyBytesIndexed(g_hullPoints, m_vertices, total * (int)sizeof(ShortPathPoint));
    }
    total = m_count;
    for (const ShortPathPoint *point = points; point <= &points[count - 1]; point++) {
        int i;
        for (i = 0; i < m_count; i++) {
            if (absolute(point->x - g_hullPoints[i].x) < 1e-7f && absolute(point->y - g_hullPoints[i].y) < 1e-7f)
                break;
        }
        if (i == m_count) {
            g_hullPoints[total] = *point;
            total++;
        }
    }
    if (total > m_capacity) {
        if (m_vertices != NULL)
            delete[] m_vertices;
        if (m_marks != NULL)
            delete[] m_marks;
        int capacity = total + 16;
        m_vertices = new ShortPathPoint[capacity];
        m_marks = new int[capacity];
        m_capacity = capacity;
    }
    float startX = g_hullPoints[0].x;
    float startY = g_hullPoints[0].y;
    int index = 0;
    for (ShortPathPoint *point = g_hullPoints; point <= &g_hullPoints[total - 1]; point++, index++) {
        if (!(startY > point->y) && (point->y > startY || point->x > startX)) {
            next = index;
            startY = point->y;
            startX = point->x;
        }
    }
    ShortPathPoint *vertex = m_vertices;
    float turned = 0.0f;
    float lastAngle = 0.0f;
    m_minX = m_maxX = g_hullPoints[next].x;
    m_minY = m_maxY = g_hullPoints[next].y;
    m_count = 0;
    for (;;) {
        *vertex = g_hullPoints[next];
        m_minX = m_minX < vertex->x ? m_minX : vertex->x;
        m_minY = m_minY < vertex->y ? m_minY : vertex->y;
        m_maxX = m_maxX > vertex->x ? m_maxX : vertex->x;
        m_maxY = m_maxY > vertex->y ? m_maxY : vertex->y;
        m_count++;
        if (next < total - 1)
            g_hullPoints[next] = g_hullPoints[total - 1];
        total--;
        if (total == 0)
            return;
        float best = -1.0f;
        next = -1;
        float farthest = -1.0f;
        float vertexY = vertex->y;
        for (int i = 0; i < total; i++) {
            float x = g_hullPoints[i].x;
            float angle = pseudoAngle(x - vertex->x, g_hullPoints[i].y - vertexY);
            float relative = angle + turned;
            if (relative > 360.0f)
                relative -= 360.0f;
            if (!(best > relative)) {
                if (relative > best) {
                    best = relative;
                    lastAngle = angle;
                    next = i;
                    farthest = (vertex->x - x) * (vertex->x - x) +
                               (vertex->y - g_hullPoints[i].y) * (vertex->y - g_hullPoints[i].y);
                } else {
                    float distance = (vertex->y - g_hullPoints[i].y) * (vertex->y - g_hullPoints[i].y) +
                                     (vertex->x - x) * (vertex->x - x);
                    if (distance > farthest) {
                        lastAngle = angle;
                        farthest = distance;
                        next = i;
                    }
                }
            }
        }
        if (next < 0)
            return;
        // Back at the start: the hull is closed.
        if (m_count > 1) {
            float angle = pseudoAngle(startX - vertex->x, startY - vertex->y) + turned;
            if (angle > 360.0f)
                angle -= 360.0f;
            if (angle > best)
                return;
            if (angle == best &&
                (vertex->x - startX) * (vertex->x - startX) + (vertex->y - startY) * (vertex->y - startY) > farthest)
                return;
        }
        turned = 360.0f - lastAngle;
        vertex++;
    }
}

// 0x7f9050
bool ShortPathPolygon::setRectangle(float *min, float *max)
{
    m_count = 0;
    m_rectCount = 0;
    m_minX = min[0];
    m_minY = min[1];
    m_maxX = max[0];
    m_maxY = max[1];
    setCount(4);
    m_vertices[0].x = m_maxX;
    m_vertices[0].y = m_maxY;
    m_vertices[1].x = m_maxX;
    m_vertices[1].y = m_minY;
    m_vertices[2].x = m_minX;
    m_vertices[2].y = m_minY;
    m_vertices[3].x = m_minX;
    m_vertices[3].y = m_maxY;
    return true;
}

// 0x7f90e0
bool ShortPathFinder::inBounds(float x, float y)
{
    if (m_minX > x || x > m_maxX || m_minY > y || y > m_maxY)
        return false;
    return true;
}

// 0x7f9130
// The tiles searched forgotten (WorldPlayer::notify's "reset hulled area").
void ShortPathFinder::resetBounds()
{
    m_bounds[0] = -1;
    m_bounds[1] = -1;
    m_bounds[2] = -1;
    m_bounds[3] = -1;
}

// 0x7f9160
void ShortPathFinder::init()
{
    m_polygonCount = 0;
    m_polygonsMade = 0;
    m_polygons = NULL;
    m_foundCount = 0;
    m_foundCapacity = 0;
    m_found = NULL;
    unk_0x9c = 0;
    unk_0xa0 = 0;
    unk_0x98 = NULL;
    m_ignoring = 0;
    m_ignoredCount = 0;
    m_ignoredCapacity = 0;
    m_ignored = NULL;
    m_bounds[0] = -1;
    m_bounds[1] = -1;
    m_bounds[2] = -1;
    m_bounds[3] = -1;
    m_minY = 0.0f;
    m_minX = 0.0f;
    m_maxY = 0.0f;
    m_maxX = 0.0f;
    m_open[0].m_parent = NULL;
    m_open[0].m_previous = NULL;
    m_open[0].m_next = NULL;
    m_open[1].m_parent = NULL;
    m_open[1].m_previous = NULL;
    m_open[1].m_next = NULL;
    setMaxSteps(0x40);
    m_fromPaths = new UnitPath[4];
    m_toPaths = new UnitPath[4];
}

// 0x7f9340
// TODO(decomp): the entries are copied byte by byte (a loop of the
// executable's own, not memcpy).
void ShortPathFinder::reserveFound(int size)
{
    if (size == 0) {
        m_foundCount = 0;
        m_foundCapacity = 0;
        if (m_found != NULL)
            delete[] m_found;
        m_found = NULL;
        return;
    }
    if (size > m_foundCapacity) {
        ObstructionRecord **found = new ObstructionRecord *[size];
        if (m_found != NULL) {
            if (m_foundCount > 0) {
                char *to = (char *)found;
                char *from = (char *)m_found;
                for (int bytes = m_foundCount * 4; bytes != 0; bytes--)
                    *to++ = *from++;
            }
            delete[] m_found;
        }
        m_found = found;
        m_foundCapacity = size;
    }
}

// A run of bytes cleared one by one: the compiler makes the loop the
// executable's inline rep stosd, then rep stosb of the size's last two bits.
static inline void clearBytes(void *block, unsigned int size)
{
    unsigned char *byte = static_cast<unsigned char *>(block);
    for (unsigned int i = 0; i < size; i++)
        byte[i] = 0;
}

// 0x7f9400
void ShortPathFinder::reservePolygons(int size)
{
    if (size > m_polygonsMade) {
        int capacity = m_polygonsMade + 16;
        capacity = size > capacity ? size : capacity;
        ShortPathPolygon **polygons = new ShortPathPolygon *[capacity];
        clearBytes(polygons, capacity * sizeof(ShortPathPolygon *));
        if (m_polygons != NULL) {
            if (m_polygonCount > 0) {
                char *to = (char *)polygons;
                char *from = (char *)m_polygons;
                int bytes = m_polygonCount * (int)sizeof(ShortPathPolygon *);
                for (int i = 0; i != bytes; i++)
                    to[i] = from[i];
            }
            delete[] m_polygons;
        }
        m_polygons = polygons;
        m_polygonsMade = capacity;
    }
}

// 0x7f94a0
// 0.942: the tests, calls and stores are the executable's; the compiler picks
// other conditional moves for the flag (as RGE_Obstruction_Manager::setIgnoredObjects,
// two attempts) and keeps the first loop's count in another register.
void ShortPathFinder::setIgnored(char on, int *ids, int count, unsigned int groundKinds)
{
    char ignoring = 0;
    if (ids != NULL)
        ignoring = on;
    char active = 0;
    if (count > 0)
        active = ignoring;
    m_ignoredCount = 0;
    groundKinds ^= 0xff;
    m_ignoring = active;
    if (active) {
        for (int i = 0; i < count; i++)
            addIgnored(ids[i]);
        for (int i = 0; i < count; i++) {
            RGE_Static_Object *object = g_game->world->getObject(ids[i]);
            if (object != NULL && object->m_master != NULL && object->m_master->m_radiusX == 0.5f
                && object->m_master->m_radiusY == 0.5f && fmodf(object->m_x, 1.0f) == 0.5f
                && fmodf(object->m_y, 1.0f) == 0.5f) {
                int x = (int)floorf(object->m_x);
                int y = (int)floorf(object->m_y);
                if (m_manager->m_tileFlags[y][x] & groundKinds)
                    addIgnored(((x | 0xffff0000) << 12) | y);
            }
        }
    }
}

// 0x7f9660
void ShortPathFinder::setMapBounds(float radius)
{
    m_minX = radius;
    m_minY = radius;
    m_maxX = (float)m_manager->m_width - radius;
    m_maxY = (float)m_manager->m_height - radius;
}

// 0x7f96b0
void ShortPathFinder::addClass6Tile(int x, int y, float radius)
{
    if ((m_manager->m_tileFlags[y][x] & 0x3f00) == 0x600)
        addTileObjects(&g_game->world->m_map->m_tileRows[y][x], radius, NULL, -1, NULL, 0);
}

// 0x7f9720
// 0.990 with the copy through copyBytesIndexed (lever
// ch); the rest is registers only.
// TODO(decomp): the entries are copied byte by byte (a loop of the
// executable's own, not memcpy).
void ShortPathFinder::addIgnored(int id)
{
    int *ignored;
    if (m_ignoredCount == m_ignoredCapacity) {
        m_ignoredCapacity += 16;
        ignored = new int[m_ignoredCapacity];
        if (m_ignored != NULL) {
            copyBytesIndexed(ignored, m_ignored, m_ignoredCount * 4);
            delete[] m_ignored;
        }
        m_ignored = ignored;
    } else {
        ignored = m_ignored;
    }
    ignored[m_ignoredCount] = id;
    m_ignoredCount++;
}

// 0x7f97c0
// 0.956 with `after` declared and cleared first,
// before the costs: its frame slot and the costs' move to the executable's
// (toGoal declared before cost too changes nothing; the found flag's byte
// test and one float slot still differ: layout only).
// 0.905 (two attempts): the walks, tests, calls and stores follow the
// executable's; it keeps the costs in other frame slots and shares one call
// of closeNode between the two finds (registers and layout only). The
// sorted list's branch first (ifflip): 0.910.
ShortPathNode *ShortPathFinder::addNode(int list, char sorted, ShortPathNode *parent, float *point, float *goal,
                                       int polygon, int vertex, int extra, char byPlace)
{
    ShortPathNode *after = NULL;
    float cost;
    if (parent != NULL)
        cost = parent->m_cost
               + (float)sqrt((parent->m_y - point[1]) * (parent->m_y - point[1])
                             + (parent->m_x - point[0]) * (parent->m_x - point[0]));
    else
        cost = 0.0f;
    float toGoal;
    if (goal != NULL)
        toGoal = (float)sqrt((point[1] - goal[1]) * (point[1] - goal[1]) + (point[0] - goal[0]) * (point[0] - goal[0]));
    else
        toGoal = 0.0f;
    if (sorted) {
        if (byPlace) {
            float total = toGoal + cost;
            for (ShortPathNode *node = m_open[list].m_next; node != NULL; node = node->m_next) {
                if (absolute(point[0] - node->m_x) < 1e-07f && absolute(point[1] - node->m_y) < 1e-07f) {
                    if (node->m_cost <= cost)
                        return NULL;
                    closeNode(list, node);
                    goto make;
                }
                if (after == NULL && total < node->m_cost + node->m_toGoal)
                    after = node->m_previous;
            }
            // TODO(decomp): the closed array's last node is not looked at.
            int count = m_closed[list].m_count;
            if (count > 0) {
                void **entry = m_closed[list].m_data;
                void **last = entry + count - 1;
                for (; entry != last; entry++) {
                    ShortPathNode *node = (ShortPathNode *)*entry;
                    if (absolute(point[0] - node->m_x) < 1e-07f && absolute(point[1] - node->m_y) < 1e-07f
                        && node->m_cost <= cost)
                        return NULL;
                }
            }
        } else {
            if (polygon >= 0 && vertex >= 0) {
                float total = toGoal + cost;
                for (ShortPathNode *node = m_open[list].m_next; node != NULL; node = node->m_next) {
                    if (node->m_polygon == polygon && node->m_vertex == vertex) {
                        if (node->m_cost <= cost)
                            return NULL;
                        closeNode(list, node);
                        goto make;
                    }
                    if (after == NULL && total < node->m_cost + node->m_toGoal)
                        after = node->m_previous;
                }
                for (int i = 0; i < m_closed[list].m_count; i++) {
                    ShortPathNode *node = (ShortPathNode *)m_closed[list].m_data[i];
                    if (node->m_polygon == polygon && node->m_vertex == vertex && node->m_cost <= cost)
                        return NULL;
                }
            }
        }
    }
make:
    ShortPathNode *node;
    int free = m_free.m_count;
    if (free > 0) {
        node = (ShortPathNode *)m_free.m_data[free - 1];
        m_free.setSize(free - 1, false);
    } else {
        node = new ShortPathNode;
    }
    if (node == NULL)
        return NULL;
    node->m_parent = parent;
    node->m_toGoal = toGoal;
    node->m_cost = cost;
    node->m_x = point[0];
    node->m_y = point[1];
    node->m_polygon = polygon;
    node->m_vertex = vertex;
    node->m_cameFrom = extra;
    node->m_next = NULL;
    node->m_previous = NULL;
    if (sorted) {
        if (after == NULL) {
            after = &m_open[list];
            for (ShortPathNode *next = after->m_next;
                 next != NULL && next->m_cost + next->m_toGoal < toGoal + cost; next = next->m_next)
                after = next;
        }
        node->m_next = after->m_next;
        after->m_next = node;
        node->m_previous = after;
        if (node->m_next != NULL)
            node->m_next->m_previous = node;
    } else {
        int count = m_closed[list].m_count;
        m_closed[list].setSize(count + 1, false);
        m_closed[list].m_data[count] = node;
    }
    return node;
}

// 0x7f9b70
// 0.936 with the merged polygon as a
// one-element array (lever ag, arr3 --wide).
// Besides: the calls, the tests and the stores match; the compiler places the
// new polygon's block and the merging loop's exits elsewhere (block order
// and frame slots only).
int ShortPathFinder::addRectangle(float *min, float *max)
{
    ShortPathPolygon *merged[1] = {NULL};
    int made = -1;
    int index = 0;
    char outside[4];
    ShortPathPoint corners[4];
    for (; index < m_polygonCount; index++) {
        int relation = m_polygons[index]->relation(min, max, outside);
        if (relation == 1) {
            merged[0] = m_polygons[index];
            corners[0].x = min[0];
            corners[0].y = min[1];
            corners[1].x = max[0];
            corners[1].y = min[1];
            corners[2].x = max[0];
            corners[2].y = max[1];
            corners[3].x = min[0];
            corners[3].y = max[1];
            merged[0]->addPoints(corners, 4);
            goto merge;
        }
        if (relation == 2) {
            merged[0] = m_polygons[index];
            int added = 0;
            for (int corner = 0; corner < 4; corner++) {
                if (!outside[corner])
                    continue;
                switch (corner) {
                case 0:
                    corners[added].x = min[0];
                    corners[added].y = min[1];
                    break;
                case 1:
                    corners[added].x = max[0];
                    corners[added].y = min[1];
                    break;
                case 2:
                    corners[added].x = max[0];
                    corners[added].y = max[1];
                    break;
                case 3:
                    corners[added].x = min[0];
                    corners[added].y = max[1];
                    break;
                }
                added++;
            }
            merged[0]->addPoints(corners, added);
            goto merge;
        }
        if (relation != 0)
            goto merge;
    }
    newPolygon(&made)->setRectangle(min, max);
    return made;
merge:
    while (merged[0] != NULL) {
        int i;
        for (i = 0; i < m_polygonCount; i++) {
            ShortPathPolygon *other = m_polygons[i];
            if (other != merged[0] && other != NULL && other->overlaps(merged[0])) {
                merged[0]->absorb(other);
                m_polygons[i] = m_polygons[m_polygonCount - 1];
                m_polygons[m_polygonCount - 1] = other;
                m_polygonCount--;
                if (index == m_polygonCount)
                    index = i;
                i = -1;
                break;
            }
        }
        if (i == m_polygonCount)
            merged[0] = NULL;
    }
    return index;
}

// 0x7f9d80
void ShortPathFinder::addTileObjects(RGE_Tile *tile, float radius, int *polygonIndex, int player, int *others,
                                 int otherCount)
{
    if (tile->m_objectCount == 0)
        return;
    for (int i = 0; i < tile->m_objectCount; i++) {
        RGE_Static_Object *object = tile->m_objectArray[i];
        if (object->m_master->m_radiusZ <= 0.0f)
            continue;
        if (object->passableFor(WorldPlayerIndexIncludingGaia(player)) != 0)
            continue;
        int ignoredCount = m_ignoredCount;
        int ignored;
        for (ignored = 0; ignored < ignoredCount; ignored++) {
            if (object->m_id == m_ignored[ignored])
                break;
        }
        int listed;
        for (listed = 0; listed < otherCount; listed++) {
            if (object->m_id == others[listed])
                break;
        }
        if ((ignored >= ignoredCount && object->isMoving() == 0) || listed < otherCount) {
            ShortPathRect rect;
            rect.id = object->m_id;
            float radiusX = object->m_master->m_radiusX;
            float radiusY = object->m_master->m_radiusY;
            rect.left = object->m_x - radiusX - radius;
            rect.right = object->m_x + radiusX + radius;
            rect.top = object->m_y - radiusY - radius;
            rect.bottom = object->m_y + radiusY + radius;
            int index;
            if (polygonIndex == NULL || radiusX > 0.5f || radiusY > 0.5f)
                index = addRectangle(&rect.left, &rect.right);
            else
                index = *polygonIndex;
            m_polygons[index]->addRect(&rect, 1);
        }
    }
}

// 0x7f9f10
// 0.947 (two attempts): the calls and their arguments, the tests and the
// stores are the executable's in order; registers and frame slots differ.
// Each bound computed first, then cut (`v = e; if (v < 0) v = 0;`).
// AddBorderObjects' form (ternaries, `last >= v ? v :
// last`) gives 0.946, order lower; not used.
void ShortPathFinder::buildPolygons(unsigned int groundKinds, float radius, int player, int *others, int otherCount)
{
    unsigned int blocked = groundKinds ^ 0xff;
    m_polygonCount = 0;
    int clamped = m_bounds[0];
    if (clamped < 0)
        clamped = 0;
    m_bounds[0] = clamped;
    clamped = m_bounds[1];
    if (clamped < 0)
        clamped = 0;
    m_bounds[1] = clamped;
    clamped = g_game->world->m_map->m_width - 1;
    if (m_bounds[2] <= clamped)
        clamped = m_bounds[2];
    m_bounds[2] = clamped;
    clamped = g_game->world->m_map->m_height - 1;
    if (m_bounds[3] <= clamped)
        clamped = m_bounds[3];
    m_bounds[3] = clamped;
    for (int y = m_bounds[1]; y <= m_bounds[3]; y++) {
        int x = m_bounds[0];
        int run = -1;
        for (; x <= m_bounds[2]; x++) {
            unsigned int flags = m_manager->m_tileFlags[y][x];
            if ((blocked & flags) == 0 && ((flags & 0x4000) == 0 || (flags & 0x3f00) == 0x500)) {
                if (run >= 0) {
                    ShortPathRect rect;
                    rect.left = (float)run - radius;
                    rect.top = (float)y - radius;
                    rect.right = (float)x + radius;
                    rect.bottom = (float)(y + 1) + radius;
                    int polygon = addRectangle(&rect.left, &rect.right);
                    for (; run < x; run++)
                        addTile(run, y, m_bounds[0], m_bounds[1], m_bounds[2], m_bounds[3], radius, blocked, &polygon,
                                player, others, otherCount);
                    run = -1;
                }
                addTile(x, y, m_bounds[0], m_bounds[1], m_bounds[2], m_bounds[3], radius, blocked, NULL, player,
                        others, otherCount);
            } else if (run < 0) {
                run = x;
            }
        }
        if (run >= 0) {
            ShortPathRect rect;
            rect.left = (float)run - radius;
            rect.top = (float)y - radius;
            rect.right = (float)x + radius;
            rect.bottom = (float)(y + 1) + radius;
            int polygon = addRectangle(&rect.left, &rect.right);
            for (; run < x; run++)
                addTile(run, y, m_bounds[0], m_bounds[1], m_bounds[2], m_bounds[3], radius, blocked, &polygon, player,
                        others, otherCount);
        }
    }
    addBorderObjects(radius);
}

// 0x7fa200
// 0.987 (order 0.987 with the first loop a while):
// the executable tests the node again before the second loop, which this
// build knows is not null; layout only.
void ShortPathFinder::makePath(UnitPath *path, ShortPathNode *node, unsigned int groundKinds, int player,
                           int *others, int otherCount)
{
    ShortPathNode *step = node;
    while (step != NULL) {
        if (step->m_parent == NULL || step->m_parent->m_parent == NULL)
            break;
        ShortPathNode *skipped = step->m_parent->m_parent;
        m_manager->markTilesOnLine(step->m_x, step->m_y, skipped->m_x, skipped->m_y, groundKinds);
        if (!m_manager->lineBlocked(step->m_x, step->m_y, step->m_parent->m_parent->m_x,
                                    step->m_parent->m_parent->m_y, 0x40, player, others, otherCount))
            step->m_parent = step->m_parent->m_parent;
        else
            step = step->m_parent;
    }
    for (; node != NULL; node = node->m_parent)
        path->prependPoint(Vector3(node->m_x, 0.0f, node->m_y));
}

// 0x7fa310
int ShortPathFinder::polygonContaining(float *point)
{
    for (int i = 0; i < m_polygonCount; i++) {
        if (m_polygons[i]->contains(point[0], point[1]))
            return i;
    }
    return -1;
}

// 0x7fa390
void ShortPathPolygon::resetMarks()
{
    for (int i = 0; i < m_count; i++)
        m_marks[i] = -1;
}

// 0x7fa3b0
void ShortPathFinder::clearToPaths()
{
    for (int i = 0; i < 4; i++)
        m_toPaths[i].m_pointCount = 0;
}

// 0x7fa3f0
void ShortPathFinder::clearFromPaths()
{
    for (int i = 0; i < 4; i++)
        m_fromPaths[i].m_pointCount = 0;
}

// 0x7fa430
// 0.931 with the array's append (mshortpather.h) in
// the executable's form: the capacity read once into a local that is
// floored, doubled and passed to new[], the tests `size > capacity`,
// `count >= capacity`, and the copied count as `kept = size; if (kept >=
// m_count) kept = m_count;`. The walk, the growth's tests and the stores are
// the executable's; it keeps the new count (count + 1) in a frame slot and
// stores it once at the join, where this build keeps the old count and
// works the new one out again on each path (layout only).
void ShortPathFinder::closeAll(int list)
{
    for (ShortPathNode *node = m_open[list].m_next; node != NULL; node = node->m_next)
        m_closed[list].append(node);
    m_open[list].m_next = NULL;
    for (int i = 0; i < m_closed[list].m_count; i++) {
        ((ShortPathNode *)m_closed[list].m_data[i])->m_polygon = -1;
        ((ShortPathNode *)m_closed[list].m_data[i])->m_vertex = -1;
    }
}

// 0x7fa560
void ShortPathFinder::deleteAllNodes()
{
    recycleNodes(0);
    recycleNodes(1);
    for (int i = 0; i < m_free.m_count; i++)
        delete (ShortPathNode *)m_free.m_data[i];
    m_free.setSize(0, false);
}

// 0x7fa630
// TODO(decomp): the edges tried run from each corner to the one before it,
// the first to the last; the edge from the last corner to the one before
// it is never tried (kept).
bool ShortPathPolygon::overlaps(ShortPathPolygon *other)
{
    if (!(other->m_minX > m_maxX || other->m_minY > m_maxY || m_minX > other->m_maxX || m_minY > other->m_maxY)) {
        for (int i = 0; i < other->m_count; i++) {
            if (contains(other->m_vertices[i].x, other->m_vertices[i].y))
                return true;
        }
        for (int i = 0; i < m_count; i++) {
            if (other->contains(m_vertices[i].x, m_vertices[i].y))
                return true;
        }
        float hit[2];
        int edge;
        int previous = m_count - 1;
        for (int i = 0; i < m_count - 1; i++) {
            if (other->findCrossing(1, (ShortPathNode *)&m_vertices[i], &m_vertices[previous].x, hit, &edge))
                return true;
            previous = i;
        }
    }
    return false;
}

// 0x7fa750
// 0.931 with the byte copy through copyBytesIndexed (lever
// ch). The lists' walk, the growth's tests, the copies and the calls
// follow the executable's; it keeps the new count in a frame slot and stores
// it from one place, where this build recomputes it (registers and layout
// only).
// TODO(decomp): the array's entries are copied byte by byte (a loop of the
// executable's own, not memcpy).
void ShortPathFinder::recycleNodes(int list)
{
    ShortPathNodeArray &nodes = m_free;
    for (ShortPathNode *node = m_open[list].m_next; node != NULL; node = node->m_next)
        nodes.append(node);
    m_open[list].m_next = NULL;
    int count = m_closed[list].m_count;
    if (count != 0) {
        int start = m_free.m_count;
        nodes.setSize(start + count, false);
        copyBytesIndexed(&nodes.m_data[start], m_closed[list].m_data, count * 4);
        m_closed[list].setSize(0, false);
    }
}

// 0x7fa8a0
// 0.983 with the bounds as in addBorderObjects:
// the four computed and cut in the executable's order, the caps
// `last >= v ? v : last` (its cmovge); the same values.
// The top's floor as a ternary (`top < 0 ? 0 :
// top`); the note below is about a 0.867 form.
// 0.867 (two attempts): the calls and their arguments, the tests and the
// stores are the executable's in order; the clamps take other registers
// and conditional moves and the bounds other frame slots (layout only, as
// in addBorderObjects).
bool ShortPathFinder::growBounds(int unused, unsigned int groundKinds, float radius, int player, int *others,
                             int otherCount)
{
    int left = m_bounds[0] - 2;
    left = left < 0 ? 0 : left;
    int top = m_bounds[1] - 2;
    top = top < 0 ? 0 : top;
    int right = m_bounds[2] + 2;
    int bottom = m_bounds[3] + 2;
    RGE_Map *map = g_game->world->m_map;
    int lastX = map->m_width - 1;
    lastX = lastX >= right ? right : lastX;
    int lastY = map->m_height - 1;
    lastY = lastY >= bottom ? bottom : lastY;
    if ((lastY - top) * (lastX - left) > 100)
        return false;
    groundKinds ^= 0xff;
    for (int y = top; y <= lastY; y++) {
        for (int x = left; x < m_bounds[0]; x++)
            addTile(x, y, left, top, lastX, lastY, radius, groundKinds, NULL, player, others, otherCount);
        for (int x = m_bounds[2] + 1; x <= lastX; x++)
            addTile(x, y, left, top, lastX, lastY, radius, groundKinds, NULL, player, others, otherCount);
    }
    for (int y = top; y < m_bounds[1]; y++) {
        for (int x = m_bounds[0]; x <= m_bounds[2]; x++)
            addTile(x, y, left, top, lastX, lastY, radius, groundKinds, NULL, player, others, otherCount);
    }
    for (int y = m_bounds[3] + 1; y <= lastY; y++) {
        for (int x = m_bounds[0]; x <= m_bounds[2]; x++)
            addTile(x, y, left, top, lastX, lastY, radius, groundKinds, NULL, player, others, otherCount);
    }
    m_bounds[0] = left;
    m_bounds[2] = lastX;
    m_bounds[1] = top;
    m_bounds[3] = lastY;
    addBorderObjects(radius);
    return true;
}

// 0x7fab10
bool ShortPathFinder::tryStraightWay(float *from, float *to, unsigned int groundKinds, int targetId, float radius,
                                 UnitPath *path, int player, int *others, int otherCount)
{
    m_manager->markTilesOnLine(from[0], from[1], to[0], to[1], groundKinds);
    m_manager->findObstructions(from[0], from[1], to[0], to[1], 0x40, &m_foundCount, m_found, m_foundCapacity,
                                player, others, otherCount);
    int found = m_foundCount;
    if (found == 0 || (found == 1 && targetId >= 0 && (int)m_found[0]->m_id == targetId)) {
        path->appendPoint(Vector3(from[0], 0.0f, from[1]));
        path->appendPoint(Vector3(to[0], 0.0f, to[1]));
        return true;
    }
    // One obstruction in the way, or two of which one is an object's (the
    // other not, as the map's edges and the tiles are) when there is no
    // target: the way round the object's.
    int index = found != 1 ? -1 : 0;
    if (found == 2 && targetId == -1) {
        if (m_found[0]->m_id == (unsigned int)-1) {
            index = found - 1;
            goto round;
        }
        if (m_found[1]->m_id == (unsigned int)-1) {
            index = 0;
            goto round;
        }
    }
    if (found != 1)
        return false;
round:
    ObstructionRecord *record = m_found[index];
    float right = record->m_bounds[record->m_side[2]];
    float left = record->m_bounds[record->m_side[0]];
    float centreX = (right + left) * 0.5f;
    float halfWidth = (right - left) * 0.5f;
    float centreY = (record->m_bounds[record->m_side[3]] + record->m_bounds[record->m_side[1]]) * 0.5f;
    float dx = from[0] - to[0];
    float dy = from[1] - to[1];
    float lengthSquared = dy * dy + dx * dx;
    if (lengthSquared > 0.0f) {
        float length = (float)sqrt(lengthSquared);
        dx = (1.0f / length) * dx;
        dy = (1.0f / length) * dy;
    }
    float aside = (halfWidth + radius) * 1.4142135f;
    for (int side = 0; side < 2; side++) {
        float x;
        float y;
        if (side == 0) {
            x = aside * -dy + centreX;
            y = aside * dx + centreY;
        } else {
            x = centreX - aside * -dy;
            y = centreY - aside * dx;
        }
        if (!inBounds(x, y))
            continue;
        m_manager->markTilesOnLine(from[0], from[1], x, y, groundKinds);
        m_manager->findObstructions(from[0], from[1], x, y, 0x40, &m_foundCount, m_found, m_foundCapacity, player,
                                    others, otherCount);
        if (m_foundCount != 0)
            continue;
        m_manager->markTilesOnLine(x, y, to[0], to[1], groundKinds);
        m_manager->findObstructions(x, y, to[0], to[1], 0x40, &m_foundCount, m_found, m_foundCapacity, player,
                                    others, otherCount);
        if (m_foundCount == 0 || (m_foundCount == 1 && targetId >= 0 && (int)m_found[0]->m_id == targetId)) {
            path->appendPoint(Vector3(from[0], 0.0f, from[1]));
            path->appendPoint(Vector3(x, 0.0f, y));
            path->appendPoint(Vector3(to[0], 0.0f, to[1]));
            return true;
        }
    }
    return false;
}

// 0x7fafb0
int ShortPathPolygon::getMark(int index)
{
    if (index >= 0 && index < m_count)
        return m_marks[index];
    return -1;
}

// 0x7fafd0
bool ShortPathFinder::findHit(char flag, ShortPathNode *node, float *goal, float *hit, int *polygon, int *vertex)
{
    float nearest = FLT_MAX;
    bool found = false;
    for (int i = 0; i < m_polygonCount; i++) {
        ShortPathPoint point;
        int at;
        if (m_polygons[i]->findCrossing(flag, node, goal, &point.x, &at)) {
            found = true;
            float distance = (point.y - node->m_y) * (point.y - node->m_y) + (point.x - node->m_x) * (point.x - node->m_x);
            if (distance < nearest) {
                hit[0] = point.x;
                hit[1] = point.y;
                *polygon = i;
                *vertex = at;
                nearest = distance;
            }
        }
    }
    return found;
}

// The setter of +0x10: see mshortpather.h (at 0x5aefd0, folded).
void ShortPathFinder::setMaxSteps(int value)
{
    m_maxSteps = value;
}

// 0x7fb090
ShortPathPolygon *ShortPathFinder::newPolygon(int *index)
{
    reservePolygons(m_polygonCount + 1);
    int count = m_polygonCount;
    *index = count;
    if (m_polygons[count] == NULL)
        m_polygons[*index] = new ShortPathPolygon();
    m_polygonCount++;
    return m_polygons[*index];
}

// 0x7fb140
void installShortPatherOptions(CommandLine *commandLine)
{
    commandLine->addCategory(&s_commandLineOptions);
}

// 0x7fb160
void ShortPathPolygon::insertVertex(const ShortPathPoint *point, int index, int mark)
{
    setCount(m_count + 1);
    int i = m_count - 1;
    if (index == 0)
        index = i;
    while (i > index) {
        m_vertices[i] = m_vertices[i - 1];
        m_marks[i] = m_marks[i - 1];
        i--;
    }
    m_vertices[index] = *point;
    m_marks[index] = mark;
}

// 0x7fb1d0
void ShortPathFinder::closeNode(int list, ShortPathNode *node)
{
    ShortPathNode *previous = node->m_previous;
    previous->m_next = node->m_next;
    if (node->m_next != NULL)
        node->m_next->m_previous = previous;
    int count = m_closed[list].m_count;
    m_closed[list].setSize(count + 1, false);
    m_closed[list].m_data[count] = node;
}

// 0x7fb220
// 0.927 with `nearest` declared and cleared first (its frame
// slot; tools: scratch declup.py).
// 0.926: the calls, their arguments, the tests and the stores follow the
// executable's in order; the locals take other frame slots and two blocks
// (the nodes added toward a goal, the end) lie in another order (layout
// only). The lowest distance kept with (std::min) and the nearest node
// chosen `>= ? nearest : step` give the executable's branches (lever ff,
// 0.926). The nearest node chosen as
// `before > toGoal ? step : nearest`, the executable's compare (comiss
// before, toGoal; cmovbe), which keeps the nearest on a NaN where the
// other form takes the step (a behaviour fix, cmpscan): 0.924, a load scheduled
// otherwise.
int ShortPathFinder::findWaysOut(ShortPathPolygon *polygon, float *from, float *to, RGE_Static_Object *target, float radius,
                             float range, unsigned int groundKinds, int maxSteps, char nudge, int player,
                             UnitPath *paths, int *ranks, int maxPaths, int *count, int *others, int otherCount,
                             char *leftRects)
{
    ShortPathNode *nearest = NULL;
    *count = 0;
    *leftRects = 0;
    if (polygon == NULL || from == NULL || paths == NULL)
        return 6;
    int steps = 0;
    recycleNodes(1);
    float lowest;
    if (to != NULL)
        lowest = (float)sqrt((from[1] - to[1]) * (from[1] - to[1]) + (from[0] - to[0]) * (from[0] - to[0]));
    else
        lowest = 0.0f;
    ShortPathNode *node = addNode(1, 1, NULL, from, to, -1, -1, -1, 0);
    if (node == NULL)
        return 6;
    float place[2];
    char inside = polygon->inRect(from);
    if (inside) {
        // From inside a rectangle: the places two radii away round it.
        closeNode(1, node);
        float spread = radius * 2.0f;
        char any = 0;
        for (int i = 0; i < 16; i++) {
            place[0] = s_escapeDirections[i].x * spread + from[0];
            place[1] = s_escapeDirections[i].y * spread + from[1];
            if (!polygon->inRect(place)) {
                addNode(1, 1, node, place, to, -1, -1, -1, 0);
                any = 1;
            }
        }
        if (!any)
            return 3;
    }
    ShortPathNode *found = NULL;
    float best = lowest;
    float before;
    while (before = best, steps < maxSteps && *count < maxPaths) {
        ShortPathNode *step = m_open[1].m_next;
        steps++;
        if (step == NULL)
            break;
        closeNode(1, step);
        if (step->m_x < radius || step->m_x > (float)m_manager->m_width - radius || step->m_y < radius
            || step->m_y > (float)m_manager->m_height - radius)
            continue;
        if (step->m_x < (float)m_bounds[0] + radius || step->m_x > (float)(m_bounds[2] + 1) - radius
            || step->m_y < (float)m_bounds[1] + radius || step->m_y > (float)(m_bounds[3] + 1) - radius)
            break;
        if (target != NULL) {
            float distance = target->distance_to_place(step->m_x, step->m_y, 0.0f);
            if (distance - radius <= range + 0.0001f) {
                found = step;
                break;
            }
        } else if (to != NULL) {
            if ((step->m_y - to[1]) * (step->m_y - to[1]) + (step->m_x - to[0]) * (step->m_x - to[0])
                <= (radius + range) * (radius + range) + 0.0001f) {
                found = step;
                break;
            }
        }
        if (to != NULL) {
            best = (std::min)(best, step->m_toGoal);
            nearest = before > step->m_toGoal ? step : nearest;
            m_manager->markTilesOnLine(step->m_x, step->m_y, to[0], to[1], groundKinds);
            if (!m_manager->lineBlocked(step->m_x, step->m_y, to[0], to[1], 0x40, player, others, otherCount)) {
                found = addNode(1, 0, step, to, to, -1, -1, 1, 0);
                break;
            }
        }
        for (int direction = 0; direction < 4; direction++) {
            // Not back the way it came, nor into the face it stands on.
            int came = step->m_cameFrom;
            if (came == direction)
                continue;
            if (came == 0) {
                if (direction == 1)
                    continue;
            } else if (came == 1) {
                if (direction == 0)
                    continue;
            } else if (came == 2) {
                if (direction == 3)
                    continue;
            } else if (came == 3) {
                if (direction == 2)
                    continue;
            }
            int face = step->m_vertex;
            if (face == 0) {
                if (direction == 0)
                    continue;
            } else if (face == 1) {
                if (direction == 2)
                    continue;
            } else if (face == 2) {
                if (direction == 1)
                    continue;
            } else if (face == 3) {
                if (direction == 3)
                    continue;
            }
            int rect;
            int side;
            if (polygon->rectToward(&step->m_x, direction, step->m_polygon, place, &rect, &side) == 0) {
                *leftRects = 1;
                if (!polygon->edgeToward(&step->m_x, direction, place, &side))
                    continue;
                if (to != NULL) {
                    addNode(1, 1, step, place, to, -1, side, direction, 1);
                    continue;
                }
            } else {
                addNode(1, 1, step, place, to, rect, side, direction, 1);
                continue;
            }
            if (*count >= maxPaths)
                continue;
            if (nudge) {
                place[0] = s_directions[direction].x * 0.001f + place[0];
                place[1] = s_directions[direction].y * 0.001f + place[1];
            }
            ShortPathNode *end = addNode(1, 0, step, place, NULL, -1, -1, -1, 0);
            // A way to a place another way ends at already replaces it only
            // when cheaper.
            int total = *count;
            int i;
            for (i = 0; i < total; i++) {
                Vector3 *last = &((Vector3 *)paths[i].m_points)[paths[i].m_pointCount - 1];
                if (absolute(end->m_x - last->x) < 0.01f && absolute(end->m_y - last->z) < 0.01f) {
                    if (end->m_cost > paths[i].m_length)
                        goto nextDirection;
                    break;
                }
            }
            if (i == total)
                *count = total + 1;
            else
                paths[i].m_pointCount = 0;
            makePath(&paths[i], end, groundKinds, player, others, otherCount);
            paths[i].m_length = end->m_cost;
            if (ranks != NULL)
                ranks[i] = side;
        nextDirection:;
        }
    }
    if (to != NULL) {
        ShortPathNode *end = found == NULL ? nearest : found;
        if (end != NULL) {
            makePath(paths, end, groundKinds, player, others, otherCount);
            return found == NULL;
        }
    } else if (*count > 0) {
        return (inside != 0) + 4;
    }
    return 2;
}

// 0x7fb8e0
// Exact with the walk kept at each rectangle's top
// (+0x4), as the executable keeps it, the left read at -1.
char ShortPathPolygon::inRect(float *point)
{
    int i = 0;
    if (m_rectCount > 0) {
        float *top = &m_rects[0].top;
        float x = point[0];
        do {
            if (x > top[-1] && top[1] > x && point[1] > top[0] && top[2] > point[1])
                return true;
            i++;
            top += sizeof(ShortPathRect) / sizeof(float);
        } while (i < m_rectCount);
    }
    return false;
}

// 0x7fb940
// 0.967 with each bound computed first, then cut
// (the floors `v < 0 ? 0 : v`, the caps from the map's last column and row
// `last >= v ? v : last`, its cmovge operands' order); the same values.
// 0.905: the loops and calls match; the clamps written as conditionals on
// the sums still take other registers (layout only).
// The three bounds' ternaries in the executable's
// sense (ifflip).
void ShortPathFinder::addBorderObjects(float radius)
{
    int left = m_bounds[0] - 2;
    left = left < 0 ? 0 : left;
    int top = m_bounds[1] - 2;
    top = top < 0 ? 0 : top;
    int toX = m_bounds[2] + 2;
    int toY = m_bounds[3] + 2;
    RGE_Map *map = g_game->world->m_map;
    int lastX = map->m_width - 1;
    lastX = lastX >= toX ? toX : lastX;
    int lastY = map->m_height - 1;
    lastY = lastY >= toY ? toY : lastY;
    for (int y = top; y <= lastY; y++) {
        for (int x = left; x < m_bounds[0]; x++)
            addClass6Tile(x, y, radius);
        for (int x = m_bounds[2] + 1; x <= lastX; x++)
            addClass6Tile(x, y, radius);
    }
    for (int y = top; y < m_bounds[1]; y++) {
        for (int x = m_bounds[0]; x <= m_bounds[2]; x++)
            addClass6Tile(x, y, radius);
    }
    for (int y = m_bounds[3] + 1; y <= lastY; y++) {
        for (int x = m_bounds[0]; x <= m_bounds[2]; x++)
            addClass6Tile(x, y, radius);
    }
}

// 0x7fbab0
void ShortPathFinder::addTile(int x, int y, int left, int top, int right, int bottom, float radius,
                          unsigned int blocked, int *polygonIndex, int player, int *others, int otherCount)
{
    if ((m_manager->m_tileFlags[y][x] & blocked) != 0) {
        int id = ((x | 0xffff0000) << 12) | y;
        int i;
        for (i = 0; i < m_ignoredCount; i++) {
            if (m_ignored[i] == id)
                break;
        }
        if (i == m_ignoredCount) {
            ShortPathRect rect;
            rect.left = (float)x - radius;
            rect.top = (float)y - radius;
            rect.right = (float)(x + 1) + radius;
            rect.bottom = (float)(y + 1) + radius;
            rect.id = id;
            int index;
            if (polygonIndex == NULL)
                index = addRectangle(&rect.left, &rect.right);
            else
                index = *polygonIndex;
            m_polygons[index]->addRect(&rect, 1);
        }
    }
    RGE_Tile *tile = &g_game->world->m_map->m_tileRows[y][x];
    addTileObjects(tile, radius, polygonIndex, player, others, otherCount);
    int originX;
    int originY;
    if ((tile->unk_0xf & 0x60) != 0 && g_game->world->m_map->footprintOrigin(x, y, &originX, &originY) &&
        (originX < left || originX > right || originY < top || originY > bottom))
        addTileObjects(&g_game->world->m_map->m_tileRows[originY][originX], radius, polygonIndex, player, others,
                       otherCount);
}

// 0x7fbc70
bool ShortPathPolygon::edgeToward(float *point, int direction, float *hit, int *edge)
{
    bool found = false;
    switch (direction) {
    case 0:
        return edgeTowardLowY(point, hit, edge);
    case 1:
        return edgeTowardHighY(point, hit, edge);
    case 2:
        return edgeTowardLowX(point, hit, edge);
    case 3:
        found = edgeTowardHighX(point, hit, edge);
    }
    return found;
}

// 0x7fbce0
// This and the three after it: 0.974 with
// the gap worked out once for the compare and the store. The same tests
// and stores; the executable gives each branch of the smaller and larger
// of a pair its own moves (both stores in each branch of an if/else 0.85,
// the declarations swapped no change: layout only).
// The two tests that skip an edge written `!(x >= point[1])`
// as the executable's (comiss x, point; jb): a NaN skips the edge, as
// edgeTowardHighX's does (a behaviour fix, cmpscan).
bool ShortPathPolygon::edgeTowardHighY(float *point, float *hit, int *edge)
{
    bool found = false;
    float nearest = FLT_MAX;
    hit[0] = point[0];
    for (int i = 0, previous = m_count - 1; i < m_count; previous = i, i++) {
        float x = m_vertices[i].x;
        float previousX = m_vertices[previous].x;
        float lowX = previousX;
        float highX = x;
        if (previousX > x) {
            lowX = x;
            highX = previousX;
        }
        if (lowX > point[0] || point[0] > highX)
            continue;
        float y = m_vertices[i].y;
        float previousY = m_vertices[previous].y;
        float lowY = previousY;
        float highY = y;
        if (previousY > y) {
            lowY = y;
            highY = previousY;
        }
        if (point[1] > highY)
            continue;
        float across = previousX - x;
        float at;
        if ((float)(*(unsigned int *)&across & 0x7fffffff) < 1e-07f) {
            if (lowY >= point[1]) {
                at = lowY;
            } else {
                if (!(highY >= point[1]))
                    continue;
                at = point[1];
            }
        } else {
            at = (point[0] - x) / across * (previousY - y) + y;
            if (!(at >= point[1]))
                continue;
        }
        float gap = at - point[1];
        if (gap < nearest) {
            nearest = gap;
            found = true;
            *edge = i;
            hit[1] = at;
        }
    }
    return found;
}

// 0x7fbe30
// TODO(decomp): it sets hit[0] to the place's x first (where the others set
// the coordinate they keep) and never sets hit[1], which keeps what the
// caller had there; kept as the executable has it.
bool ShortPathPolygon::edgeTowardLowX(float *point, float *hit, int *edge)
{
    bool found = false;
    float nearest = FLT_MAX;
    hit[0] = point[0];
    for (int i = 0, previous = m_count - 1; i < m_count; previous = i, i++) {
        float y = m_vertices[i].y;
        float previousY = m_vertices[previous].y;
        float lowY = previousY;
        float highY = y;
        if (previousY > y) {
            lowY = y;
            highY = previousY;
        }
        if (lowY > point[1] || point[1] > highY)
            continue;
        float x = m_vertices[i].x;
        float previousX = m_vertices[previous].x;
        float lowX = previousX;
        float highX = x;
        if (previousX > x) {
            lowX = x;
            highX = previousX;
        }
        if (point[0] < lowX)
            continue;
        float across = previousY - y;
        float at;
        if ((float)(*(unsigned int *)&across & 0x7fffffff) < 1e-07f) {
            if (highX <= point[0]) {
                at = highX;
            } else {
                if (!(point[0] >= lowX))
                    continue;
                at = point[0];
            }
        } else {
            at = (point[1] - y) / across * (previousX - x) + x;
            if (!(point[0] >= at))
                continue;
        }
        float gap = point[0] - at;
        if (gap < nearest) {
            nearest = gap;
            found = true;
            *edge = i;
            hit[0] = at;
        }
    }
    return found;
}

// 0x7fbf80
// 0.944 (two attempts): the tests and stores follow the executable's in order;
// its comparisons take the other operand order and it keeps another value in a
// register (layout only).
bool ShortPathPolygon::edgeTowardHighX(float *point, float *hit, int *edge)
{
    bool found = false;
    float nearest = FLT_MAX;
    hit[1] = point[1];
    for (int i = 0, previous = m_count - 1; i < m_count; previous = i, i++) {
        float y = m_vertices[i].y;
        float previousY = m_vertices[previous].y;
        float lowY = previousY;
        float highY = y;
        if (previousY > y) {
            lowY = y;
            highY = previousY;
        }
        if (lowY > point[1] || point[1] > highY)
            continue;
        float x = m_vertices[i].x;
        float previousX = m_vertices[previous].x;
        float lowX = previousX;
        float highX = x;
        if (previousX > x) {
            lowX = x;
            highX = previousX;
        }
        if (point[0] > highX)
            continue;
        float across = previousY - y;
        float at;
        if ((float)(*(unsigned int *)&across & 0x7fffffff) < 1e-07f) {
            if (lowX >= point[0]) {
                at = lowX;
            } else {
                if (!(highX >= point[0]))
                    continue;
                at = point[0];
            }
        } else {
            at = (point[1] - y) / across * (previousX - x) + x;
            if (!(at >= point[0]))
                continue;
        }
        float gap = at - point[0];
        if (gap < nearest) {
            nearest = gap;
            found = true;
            *edge = i;
            hit[0] = at;
        }
    }
    return found;
}

// 0x7fc0d0
// 0.939: as edgeTowardHighX, its mirror: the comparisons' operand order and
// registers (layout only).
bool ShortPathPolygon::edgeTowardLowY(float *point, float *hit, int *edge)
{
    bool found = false;
    float nearest = FLT_MAX;
    hit[0] = point[0];
    for (int i = 0, previous = m_count - 1; i < m_count; previous = i, i++) {
        float x = m_vertices[i].x;
        float previousX = m_vertices[previous].x;
        float lowX = previousX;
        float highX = x;
        if (previousX > x) {
            lowX = x;
            highX = previousX;
        }
        if (lowX > point[0] || point[0] > highX)
            continue;
        float y = m_vertices[i].y;
        float previousY = m_vertices[previous].y;
        float lowY = previousY;
        float highY = y;
        if (previousY > y) {
            lowY = y;
            highY = previousY;
        }
        if (point[1] < lowY)
            continue;
        float across = previousX - x;
        float at;
        if ((float)(*(unsigned int *)&across & 0x7fffffff) < 1e-07f) {
            if (highY <= point[1]) {
                at = highY;
            } else {
                if (!(point[1] >= lowY))
                    continue;
                at = point[1];
            }
        } else {
            at = (point[0] - x) / across * (previousY - y) + y;
            if (!(point[1] >= at))
                continue;
        }
        float gap = point[1] - at;
        if (gap < nearest) {
            nearest = gap;
            found = true;
            *edge = i;
            hit[1] = at;
        }
    }
    return found;
}

// 0x7fc220
bool ShortPathPolygon::rectToward(float *point, int direction, int current, float *hit, int *rect, int *face)
{
    switch (direction) {
    case 0:
        return rectTowardLowY(point, current, hit, rect, face);
    case 1:
        return rectTowardHighY(point, current, hit, rect, face);
    case 2:
        return rectTowardLowX(point, current, hit, rect, face);
    case 3:
        return rectTowardHighX(point, current, hit, rect, face);
    default:
        return false;
    }
}

// 0x7fc2b0
// This and the three after it: exact
// with the side's test kept as a bool (the executable's seta/setae into a
// byte) and the gap worked out once for the compare and the store. Each
// face's second test is in the executable's sense, a NaN
// skipping the rectangle.
bool ShortPathPolygon::rectTowardHighY(float *point, int current, float *hit, int *rect, int *face)
{
    float nearest = FLT_MAX;
    bool found = false;
    hit[0] = point[0];
    ShortPathRect *each = m_rects;
    for (int i = 0; i < m_rectCount; i++, each++) {
        if (each->left > point[0] || point[0] > each->right)
            continue;
        float y = point[1];
        float at = each->top;
        int side;
        bool closer = i == current ? y < at : y <= at;
        if (closer) {
            side = 2;
        } else {
            at = each->bottom;
            if (!(at > y))
                continue;
            side = 0;
        }
        float gap = at - y;
        if (gap < nearest) {
            *rect = i;
            *face = side;
            hit[1] = at;
            nearest = gap;
            found = true;
        }
    }
    return found;
}

// 0x7fc360
bool ShortPathPolygon::rectTowardLowX(float *point, int current, float *hit, int *rect, int *face)
{
    float nearest = FLT_MAX;
    bool found = false;
    hit[1] = point[1];
    ShortPathRect *each = m_rects;
    for (int i = 0; i < m_rectCount; i++, each++) {
        if (each->top > point[1] || point[1] > each->bottom)
            continue;
        float x = point[0];
        float at = each->right;
        int side;
        bool closer = i == current ? at < x : at <= x;
        if (closer) {
            side = 1;
        } else {
            at = each->left;
            if (!(x > at))
                continue;
            side = 3;
        }
        float gap = x - at;
        if (gap < nearest) {
            *rect = i;
            *face = side;
            hit[0] = at;
            nearest = gap;
            found = true;
        }
    }
    return found;
}

// 0x7fc410
bool ShortPathPolygon::rectTowardHighX(float *point, int current, float *hit, int *rect, int *face)
{
    float nearest = FLT_MAX;
    bool found = false;
    hit[1] = point[1];
    ShortPathRect *each = m_rects;
    for (int i = 0; i < m_rectCount; i++, each++) {
        if (each->top > point[1] || point[1] > each->bottom)
            continue;
        float x = point[0];
        float at = each->left;
        int side;
        bool closer = i == current ? x < at : x <= at;
        if (closer) {
            side = 3;
        } else {
            at = each->right;
            if (!(at > x))
                continue;
            side = 1;
        }
        float gap = at - x;
        if (gap < nearest) {
            *rect = i;
            *face = side;
            hit[0] = at;
            nearest = gap;
            found = true;
        }
    }
    return found;
}

// 0x7fc4c0
bool ShortPathPolygon::rectTowardLowY(float *point, int current, float *hit, int *rect, int *face)
{
    float nearest = FLT_MAX;
    bool found = false;
    hit[0] = point[0];
    ShortPathRect *each = m_rects;
    for (int i = 0; i < m_rectCount; i++, each++) {
        if (each->left > point[0] || point[0] > each->right)
            continue;
        float y = point[1];
        float at = each->bottom;
        int side;
        bool closer = i == current ? at < y : at <= y;
        if (closer) {
            side = 0;
        } else {
            at = each->top;
            if (!(y > at))
                continue;
            side = 2;
        }
        float gap = y - at;
        if (gap < nearest) {
            *rect = i;
            *face = side;
            hit[1] = at;
            nearest = gap;
            found = true;
        }
    }
    return found;
}

// 0x7fc570
// ShortPathNodeArray::setSize (mshortpather.h): the copy the executable keeps
// out of line; it expands the others.
inline bool ShortPathNodeArray::setSize(int size, bool exact)
{
    if (size > m_capacity || exact) {
        if (exact && size <= 0) {
            if (m_data != NULL) {
                delete[] m_data;
                m_data = NULL;
            }
            m_capacity = 0;
            m_count = 0;
            return true;
        }
        if (exact) {
            m_capacity = size;
        } else {
            if (m_capacity <= 0)
                m_capacity = 1;
            if (m_capacity < size) {
                int capacity = m_capacity;
                do
                    capacity *= 2;
                while (capacity < size);
                m_capacity = capacity;
            }
        }
    void **data = new void *[m_capacity];
        if (data == NULL)
            return false;
        int kept = size < m_count ? size : m_count;
        if (m_data != NULL) {
            for (int i = 0; i < kept; i++)
                data[i] = m_data[i];
            delete[] m_data;
        }
        m_data = data;
    }
    m_count = size;
    return true;
}

// 0x7fc660
// Exact: the two byte loops through copyBytesIndexed
// (lever ch).
// TODO(decomp): the corners and marks are copied byte by byte (a loop of
// the executable's own, not memcpy), as many as the new count.
void ShortPathPolygon::setCount(int count)
{
    m_count = count;
    if (count > m_capacity) {
        m_capacity += 16;
        ShortPathPoint *vertices = new ShortPathPoint[m_capacity];
        int *marks = new int[m_capacity];
        if (m_vertices != NULL) {
            copyBytesIndexed(vertices, m_vertices, m_count * 8);
            delete[] m_vertices;
        }
        m_vertices = vertices;
        if (m_marks != NULL) {
            copyBytesIndexed(marks, m_marks, m_count * 4);
            delete[] m_marks;
        }
        m_marks = marks;
    }
}
