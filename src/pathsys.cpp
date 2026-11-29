// pathsys.cpp: the pathing system (PathingSystem, by RTTI: the global at
// 0xafda20, declared in game/baseworld.h; the path is the one its checks
// pass, 0x8005e0, 0x8007f0), and what a random map's script tells the
// computer players (RandomMapInfo, 0xdd9f88). Partly reconstructed: the
// pathing system's construction, destruction and set-up (0x7ffb10 to
// 0x7ffc40, 0x801990), its search over the tiles (findPath, 0x8007f0) with
// its costs, heap and way back into a path (0x7ffc80 to 0x7ffd70, 0x8005b0,
// 0x801a20, 0x801e90), the reset the world's new game asks for and the
// setters it calls, the players' starts, and the vectors' operators
// (0x803040 to 0x803250), the angle between two (0x803360), distances to a line and a segment (0x803420,
// 0x8034d0) and squared distance (0x8035c0) the world and the patrols need,
// the pocket positions the AI is told (0x802480 to 0x802550, 0x802f40), and
// whether an object can reach a place (canReachPlace, 0x801aa0: the moving
// objects' slots 113 and 114) with the short way it asks the obstruction
// manager's pathfinder for (0x8005e0), and whether an object can reach
// another (canReach, 0x8000d0: the tactical AI's gatherers) or a point
// (canReachPoint, 0x8003a0: the tactical AI's builders), and the world
// players' index's members findScoutPlace calls out of line (0x802260 to
// 0x802390), and the copies of the vectors' and the world's inline members
// it calls (0x802280, 0x8023b0, 0x8023f0, 0x802ed0 and 0x802ef0, claimed
// from their classes' headers); everything else is not.
//
// The setters at 0x461000 and 0x46b500 lie in other files' code: the
// linker kept one copy of each of these two setters and of identical ones
// of other classes (an int at +0x0, a bool at +0x4).

#include "game/baseworld.h"

#include <math.h>

#include "keptoutofline.h"

#include "game/ai/aiexpert.h"
#include "game/ai/managedarray.h"
#include "game/ai/taimdmd.h"
#include "game/game.h"
#include "game/world.h"
#include "game/world/worldplayer.h"
#include "group.h"
#include "m_s_obj.h"
#include "map.h"
#include "move_obj.h"
#include "mshortpather.h"
#include "obstructionmanager.h"
#include "stat_obj.h"
#include "terrain.h"

// Pi as a float (0x9b4120); the sums of it are made as the code runs.
static const float PI = 3.1415927f;

static bool isAngleBefore(float angle, float other);

// How many tiles findPath looks at, in hundredths of the distance (0xaad420,
// in .data: 2500; the game's start sets 5000, 7500 or 2500, game.cpp; -1
// for no limit but the 20000).
int g_pathSearchLimit = 2500;

// 0x461000
void RandomMapInfo::setAiMapType(int value)
{
    m_aiMapType = value;
}

// 0x46b500
void RandomMapInfo::setNomadStyle(bool value)
{
    m_nomadStyle = value;
}

// The cost of each number of diagonal steps (0xafd2a0): a step's 16 by the
// square root of 2, rounded; the constructor works them out.
static int s_diagonalCosts[480];

// 0x425ce0 (static initialiser 523)
// 480 x 480, no map or world yet.
PathingSystem g_pathingSystem(480, 480, 0, NULL, NULL);

// 0x425d10 (static initialiser 524)
// What a random map's script tells the computer players (0xdd9f88).
RandomMapInfo g_randomMapInfo;

// 0x7ffb10
PathingSystem::PathingSystem(int width, int height, int unk, RGE_Map *map, BaseWorld *world)
{
    unk_0x2db630 = unk;
    m_width = -1;
    m_height = -1;
    m_heapCount = 0;
    m_expanded = 0;
    m_map = NULL;
    m_world = NULL;
    initialize(width, height, map, world);
    m_waterPassable = false;
    for (int i = 0; i < 480; i++)
        s_diagonalCosts[i] = (int)((float)i * 1.4142f * 16.0f + 0.5f);
}

// 0x7ffc40, 0x7ffc50 (deleting)
PathingSystem::~PathingSystem()
{
}

// 0x7ffc80
// The cost of the steps between two tiles: diagonal ones as many as the
// smaller of the distances (by the table, the count's low byte), straight
// ones 16 each for the rest.
// TODO(decomp): the executable's function is inline assembly (an __asm
// block that saves ebx, ecx and edx itself and swaps with xchg); the browser
// cannot compile it, so it is written here as the C it does, which the
// compiler makes other instructions of (layout of a block no source
// compiles to).
static int stepCost(int x1, int y1, int x2, int y2)
{
    int dx = x2 < x1 ? x1 - x2 : x2 - x1;
    int dy = y2 < y1 ? y1 - y2 : y2 - y1;
    int diagonal;
    int straight;
    if (dx >= dy) {
        diagonal = dy;
        straight = dx - dy;
    } else {
        diagonal = dx;
        straight = dy - dx;
    }
    return s_diagonalCosts[diagonal & 0xff] + straight * 16;
}

// 0x7ffcd0
// The distance between two tiles.
static float distanceBetween(int x1, int y1, int x2, int y2)
{
    return (float)sqrt((double)(float)((y2 - y1) * (y2 - y1) + (x2 - x1) * (x2 - x1)));
}

// 0x7ffd10
// The estimate of the cost from a tile to another (the search's goal): as
// stepCost, the diagonal steps no more than 479.
// TODO(decomp): inline assembly in the executable as stepCost is (the same
// block with the clamp); written as the C it does.
static int heuristicCost(int x1, int y1, int x2, int y2)
{
    int dx = x2 < x1 ? x1 - x2 : x2 - x1;
    int dy = y2 < y1 ? y1 - y2 : y2 - y1;
    int diagonal;
    int straight;
    if (dx < dy) {
        diagonal = dx;
        straight = dy - dx;
    } else {
        diagonal = dy;
        straight = dx - dy;
    }
    if (diagonal >= 480)
        diagonal = 479;
    return s_diagonalCosts[diagonal] + straight * 16;
}

// 0x7ffd70
bool PathingSystem::buildPath(RGE_Moving_Object *object, int fromX, int fromY, UnitPath *path, int player,
                              int avoid)
{
    if (path == NULL)
        return false;
    path->m_pointCount = 0;
    path->m_creationTime = m_world->m_worldTime;
    unsigned short x = m_heap[1].x;
    unsigned short y = m_heap[1].y;
    int tileX = x;
    int tileY = y;
    unsigned char last = 0xff;
    unsigned char direction = m_directions[tileX * 480 + tileY];
    if ((direction & 0xf8) == m_generation)
        direction &= 7;
    else
        direction = 0xff;
    float height = object->m_z;
    m_nearCount = 0;
    float pointX;
    float pointY;
    for (;;) {
        pointX = (float)tileX + 0.5f;
        pointY = (float)tileY + 0.5f;
        if (fromX == tileX && fromY == tileY)
            break;
        if (direction != last && path->prependPoint(Vector3(pointX, height, pointY)) == 0)
            return false;
        if (avoid != -1) {
            int left = tileX - 1;
            int right = tileX + 1;
            if (left < 0) {
                left = 0;
                right++;
            } else if (right >= m_width) {
                left--;
                right = m_width - 1;
            }
            int top = tileY - 1;
            int bottom = tileY + 1;
            if (top < 0) {
                top = 0;
                bottom++;
            } else if (bottom >= m_height) {
                top--;
                bottom = m_height - 1;
            }
            for (int i = left; i <= right && m_nearCount < 0x80; i++) {
                for (int j = top; j <= bottom && m_nearCount < 0x80; j++) {
                    RGE_Static_Object *found = m_world->getObjectAt(player, i, j);
                    if (found != NULL) {
                        m_nearIds[m_nearCount] = found->m_id;
                        m_nearCount++;
                    }
                }
            }
        }
        switch (direction) {
        case 0:
            x++;
        case 1:
            y++;
            break;
        case 2:
            x--;
            y++;
            break;
        case 3:
            x--;
            break;
        case 4:
            x--;
        case 5:
            y--;
            break;
        case 6:
            x++;
            y--;
            break;
        case 7:
            x++;
            break;
        }
        last = direction;
        tileX = x;
        tileY = y;
        direction = m_directions[tileX * 480 + tileY];
        if ((direction & 0xf8) == m_generation)
            direction &= 7;
        else
            direction = 0xff;
    }
    if (path->prependPoint(Vector3(pointX, height, pointY)) != 0)
        return true;
    return false;
}

// The array's addUnique with its resize, both expanded where the pathing
// system adds its near ids (the header's resize is out of line).
static inline bool addNearId(ManagedArray<int> *ids, int id)
{
    for (int i = 0; i < ids->m_count; i++) {
        if (ids->m_values[i] == id)
            return false;
    }
    if (ids->m_count >= ids->m_capacity) {
        int size = ids->m_count + 1;
        int capacity = ids->m_capacity;
        if (capacity == 0)
            capacity = ids->m_growBy;
        while (capacity < size)
            capacity = capacity * 103 / 64 + 1;
        int *old = ids->m_values;
        ids->m_values = new int[capacity];
        for (int i = 0; i < ids->m_count && i < capacity; i++)
            ids->m_values[i] = old[i];
        delete[] old;
        ids->m_capacity = capacity;
    }
    ids->m_values[ids->m_count] = id;
    ids->m_count++;
    return true;
}

// 0x7fffe0
// TODO(decomp): the walk starts at m_nearIds[m_nearCount], one past the
// last found, as the executable does.
void PathingSystem::copyNearIds(ManagedArray<int> *ids)
{
    ids->m_count = 0;
    if (m_nearCount <= 0)
        return;
    for (int i = m_nearCount; i >= 0; i--)
        addNearId(ids, m_nearIds[i]);
}

// 0x8000d0
int canReach(RGE_Static_Object *object, RGE_Static_Object *target, Vector3 from, Vector3 to, float range,
             float *length, int player, int avoid, int areaCount, TerrainArea *areas, UnitPath *path)
{
    float targetRadius = 0.0f;
    RGE_Map *map = g_game->world->m_map;
    if (from.x < 0.0f || from.z < 0.0f || from.x >= (float)map->m_width || from.z >= (float)map->m_height
        || to.x < 0.0f || to.z < 0.0f || to.x >= (float)map->m_width || to.z >= (float)map->m_height)
        return 0;
    float reach;
    if (target != NULL && target->m_master->m_objectClass == 0x21)
        reach = 0.0f;
    else
        reach = range;
    TerrainRegionMap *regions = g_game->world->m_regionMaps->findFor(object->m_master);
    if (regions != NULL) {
        if (target != NULL)
            targetRadius = target->m_master->m_radiusX;
        int found;
        if (path != NULL) {
            found = regions->findPath(path, from.x, from.z, to.x, to.z, object->m_master->m_radiusX + targetRadius,
                                      reach, 0, areaCount, areas);
            if (length != NULL) {
                path->computeLength();
                *length = path->m_length;
            }
        } else {
            UnitPath way;
            found = regions->findPath(&way, from.x, from.z, to.x, to.z, object->m_master->m_radiusX + targetRadius,
                                      reach, 0, areaCount, areas);
            if (length != NULL) {
                way.computeLength();
                *length = way.m_length;
            }
        }
        if (found == 1 || found == 0)
            return 1;
        return 0;
    }
    return g_pathingSystem.findPath((int)from.x, (int)from.z, (int)to.x, (int)to.z, (RGE_Moving_Object *)object,
                                     reach, target->m_id, length, player, avoid, 0, 0);
}

// 0x8003a0
int canReachPoint(RGE_Static_Object *object, float x, float y, float toX, float toY, float range, float *length,
                  int player, int avoid, char useRegions)
{
    RGE_Map *map = g_game->world->m_map;
    if (x < 0.0f || y < 0.0f || x >= (float)map->m_width || y >= (float)map->m_height || toX < 0.0f || toY < 0.0f
        || toX >= (float)map->m_width || toY >= (float)map->m_height)
        return 0;
    float targetRadius = 0.0f;
    UnitPath way;
    TerrainRegionMap *regions = g_game->world->m_regionMaps->findFor(object->m_master);
    if (useRegions == 1 && regions != NULL) {
        int found = regions->findPath(&way, x, y, toX, toY, object->m_master->m_radiusX + targetRadius, range, 0, 0,
                                      0);
        if (found == 1 || found == 0) {
            if (length != NULL) {
                way.computeLength();
                *length = way.m_length;
            }
            return 1;
        }
        return 0;
    }
    return g_pathingSystem.findPath((int)x, (int)y, (int)toX, (int)toY, (RGE_Moving_Object *)object, range, -1,
                                    length, player, avoid, 0, 1);
}

// 0x8005b0
unsigned char PathingSystem::getDirection(int x, int y)
{
    unsigned char direction = m_directions[x * 480 + y];
    if ((direction & 0xf8) == m_generation)
        return direction & 7;
    return 0xff;
}

// 0x8005e0
// Exact with the target's distance stored as a float before
// the radius is taken off, as the executable rounds it (it subtracted in
// x87 precision: a precision fix, lever dc).
int findShortPath(Vector3 *from, Vector3 *to, float radius, float range, int targetId, int *ignored,
                  int ignoredCount, int *others, int otherCount, UnitPath *path, int terrainRestriction,
                  int keepBounds, int player)
{
    if (targetId != -1) {
        RGE_Static_Object *target = g_game->world->getObject(targetId);
        if (target != NULL) {
            float distance = target->distance_to_place(from->x, from->z, from->y);
            if (distance - radius <= range) {
                if (path != NULL)
                    path->m_pointCount = 0;
                return 0;
            }
        }
    }
    if (path == NULL)
        return 4;
    path->m_pointCount = 0;
    if ((ignoredCount > 0 && ignored == NULL) || (otherCount > 0 && others == NULL))
        return 4;
    RGE_Map *map = g_game->world->m_map;
    if (map == NULL || from->x < 0.0f || from->z < 0.0f || from->x >= (float)map->m_width
        || from->z >= (float)map->m_height || to->x < 0.0f || to->z < 0.0f || to->x >= (float)map->m_width
        || to->z >= (float)map->m_height)
        return 4;
    path->m_creationTime = g_game->world->m_worldTime;
    unsigned int groundKinds = g_obstructionManager->getGroundKinds((short)terrainRestriction, __FILE__, 233);
    g_obstructionManager->m_pather->setIgnored(1, ignored, ignoredCount, groundKinds);
    return g_obstructionManager->m_pather->findPath(from->x, from->z, radius, to->x, to->z, targetId, range, groundKinds, path,
                                            (char)keepBounds, player, others, otherCount, 0);
}

// The ways round a tile a search does not try again, by the way the tile
// was entered (8 for one not reached this search): the three back where it
// came from (0xab1b38).
static const unsigned int s_skippedWays[9] = {0x38, 0x70, 0xe0, 0xc1, 0x83, 0x07, 0x0e, 0x1c, 0x00};

// 0x8007f0
// tools/greedy/ehstates.py --summary: no states; 18 executable slots split
// (slotmap.py); the first divergence is a frame slot, not a state: the
// frame's sharing, as noted below.
// 0.882 with the object's count of ignored units
// (+0x6c) read once for its loop (lever eg on an index loop: the executable
// keeps it across the loop's calls, so the original read it once).
// 0.87 (0.94 with the frame's slots set aside): the calls, their arguments,
// the tests and the stores are the executable's in its order (two
// attempts). The executable keeps the arguments it reads most (the start,
// the object, the length, the player, the path) in frame slots of their own
// and gives each of the eight "in the way" exits (0xfe) its own load into a
// register; this build reads the arguments where they are and joins those
// exits. Layout only.
bool PathingSystem::findPath(int fromX, int fromY, int toX, int toY, RGE_Moving_Object *object, float range,
                             int targetId, float *length, int player, int avoid, UnitPath *path, char toRange)
{
    if (object == NULL) {
        if (path != NULL)
            path->m_pointCount = 0;
        if (length != NULL)
            *length = 0.0f;
        return false;
    }
    // TODO(decomp): both places are tested against the width alone (and
    // may equal it), as the executable does.
    if (fromX < 0 || fromY < 0 || fromX > m_width || fromY > m_width || toX < 0 || toY < 0 || toX > m_width
        || toY > m_width) {
        if (length != NULL)
            *length = 0.0f;
    } else {
        RGE_Static_Object *target = NULL;
        if (targetId != -1)
            target = m_world->getObject(targetId);
        int goalX = toX;
        int goalY = toY;
        int left = toX;
        int right = toX;
        int top = toY;
        int bottom = toY;
        if (target != NULL) {
            if (object->distance_squared_to(target) <= range * range)
                goto reached;
            float targetX = target->m_x;
            float targetY = target->m_y;
            goalX = (int)targetX;
            goalY = (int)targetY;
            left = (int)(targetX - target->m_master->m_radiusX);
            top = (int)(targetY - target->m_master->m_radiusY);
            right = (int)(targetX + target->m_master->m_radiusX - 0.01f);
            bottom = (int)(targetY + target->m_master->m_radiusY - 0.01f);
        }
        if (range > 1.0f && target == NULL
            && (float)((toX - fromX) * (toX - fromX) + (toY - fromY) * (toY - fromY)) < range * range) {
        reached:
            if (length != NULL)
                *length = 0.0f;
            if (path != NULL)
                path->m_pointCount = 0;
            return true;
        }
        if (object->getSpeed() != 0.0f || object->m_master->m_id == 0x2a) {
            unsigned int groundMask =
                g_obstructionManager->getGroundKinds(object->m_master->m_terrainRestriction, __FILE__, 820) ^ 0xff;
            unsigned int crossMask =
                (g_obstructionManager->getGroundKinds(object->m_master->m_terrainRestriction, __FILE__, 823) ^ 0xff) | 0x4000;
            m_nearCount = 0;
            int ignored[255];
            ignored[0] = object->m_id;
            int ignoredCount = 1;
            if (target != NULL) {
                ignored[1] = target->m_id;
                ignoredCount = 2;
            }
            if (object->m_unitGroupId == -1) {
                for (int i = 0, iCount = object->m_pathingGroupSize; i < iCount; i++) {
                    if (ignoredCount >= 0xff)
                        break;
                    RGE_Static_Object *other = m_world->getObject(object->m_pathingGroup[i]);
                    if (other != NULL && other->m_id != object->m_id
                        && (other->vfunc_84() == 1 || other->isMoving() == 1)) {
                        ignored[ignoredCount] = other->m_id;
                        ignoredCount++;
                    }
                }
            }
            if (object->m_unitGroupId != -1) {
                BUnitGroup *group = m_world->getUnitGroup(object->m_unitGroupId);
                if (group != NULL) {
                    int count = group->m_unitCount;
                    int *ids = group->m_units;
                    for (int i = 0; i < count; i++) {
                        if (ignoredCount >= 0xff)
                            break;
                        int id = ids[i];
                        if (id != object->m_id) {
                            ignored[ignoredCount] = id;
                            ignoredCount++;
                        }
                    }
                }
            }
            if (m_generation >= 0xf0) {
                m_generation = 0;
                for (int i = 0; i < 0xe100; i++)
                    m_directionWords[i] = -1;
            } else {
                m_generation += 8;
            }
            m_heapCount = 1;
            m_expanded = 0;
            int best = heuristicCost(fromX, fromY, toX, toY);
            int steps = 0;
            m_costs[fromX * 480 + fromY] = best;
            m_heap[1].cost = best;
            unsigned short bestX = (unsigned short)fromX;
            unsigned short bestY = (unsigned short)fromY;
            m_heap[1].x = (unsigned short)fromX;
            m_heap[1].y = (unsigned short)fromY;
            m_heap[0].cost = -2000000000;
            float distance = distanceBetween(fromX, fromY, toX, toY);
            int limit = (int)distance * g_pathSearchLimit / 100;
            if (object->m_owner->isComputer() == 1)
                limit = (int)distance * 25;
            while (m_heapCount > 0) {
                if ((g_pathSearchLimit != -1 && steps > limit) || steps > 20000)
                    break;
                int x = m_heap[1].x;
                int y = m_heap[1].y;
                int nx = x;
                int ny = y;
                int cost = stepCost(x, y, toX, toY);
                char arrived = 0;
                float remaining = distanceBetween(x, y, toX, toY);
                if (target == NULL) {
                    if (toRange != 0)
                        arrived = remaining - range < 1e-7f;
                    else
                        arrived = remaining < 1.0f;
                } else {
                    float apart = object->distance_to(target);
                    if (apart - range < 1e-7f)
                        arrived = 1;
                    else if (remaining < 1.0f)
                        arrived = 1;
                }
                if ((x >= left && x <= right && y >= top && y <= bottom) || arrived) {
                    if (path != NULL && !buildPath(object, fromX, fromY, path, player, avoid)) {
                        path->m_pointCount = 0;
                        return false;
                    }
                    if (length != NULL)
                        *length = (float)m_costs[x * 480 + y];
                    return true;
                }
                if (cost < best) {
                    bestX = m_heap[1].x;
                    bestY = m_heap[1].y;
                    best = cost;
                }
                m_expanded++;
                // The heap's first taken off: its last put first and moved
                // down.
                m_heap[1].x = m_heap[m_heapCount].x;
                m_heap[1].y = m_heap[m_heapCount].y;
                m_heap[1].cost = m_heap[m_heapCount].cost;
                m_heapCount--;
                unsigned short movedX = m_heap[1].x;
                unsigned short movedY = m_heap[1].y;
                int movedCost = m_heap[1].cost;
                int at = 1;
                while (at < m_heapCount / 2) {
                    int child = at * 2;
                    if (child < m_heapCount && m_heap[child].cost > m_heap[child + 1].cost)
                        child++;
                    if (movedCost < m_heap[child].cost)
                        break;
                    m_heap[at] = m_heap[child];
                    at = child;
                }
                if (at != 1) {
                    m_heap[at].x = movedX;
                    m_heap[at].y = movedY;
                    m_heap[at].cost = movedCost;
                }
                // The eight tiles round it, from the one before it in x and
                // y the way round.
                int index = x * 480 + y;
                unsigned int way = 1;
                for (int direction = 0; direction < 8; direction++, way <<= 1) {
                    switch (direction) {
                    case 0:
                        nx--;
                        ny--;
                        break;
                    case 1:
                    case 2:
                        nx++;
                        break;
                    case 3:
                    case 4:
                        ny++;
                        break;
                    case 5:
                    case 6:
                        nx--;
                        break;
                    case 7:
                        ny--;
                        break;
                    }
                    unsigned char entered = m_directions[index];
                    int from;
                    if ((entered & 0xf8) == m_generation)
                        from = entered & 7;
                    else
                        from = 8;
                    if ((s_skippedWays[from] & way) != 0 || nx < 0 || ny < 0 || nx >= m_width || ny >= m_height
                        || (nx == fromX && ny == fromY))
                        continue;
                    int step = stepCost(x, y, nx, ny);
                    int newCost = m_costs[index] - heuristicCost(x, y, toX, toY) + heuristicCost(nx, ny, toX, toY)
                                  + step;
                    unsigned char seen = getDirection(nx, ny);
                    if (seen < 8 && m_costs[nx * 480 + ny] <= newCost)
                        continue;
                    unsigned int **tiles = g_obstructionManager->m_tileFlags;
                    if ((tiles[ny][nx] & groundMask) == 0) {
                        // A diagonal step needs the two tiles it passes
                        // between open too.
                        switch (direction) {
                        case 0:
                            if ((tiles[ny][nx + 1] & groundMask) == 0 && (tiles[ny + 1][nx] & groundMask) == 0)
                                goto open;
                            break;
                        case 2:
                            if ((tiles[ny + 1][nx] & groundMask) == 0 && (tiles[ny][nx - 1] & groundMask) == 0)
                                goto open;
                            break;
                        case 4:
                            if ((tiles[ny][nx - 1] & groundMask) == 0 && (tiles[ny - 1][nx] & groundMask) == 0)
                                goto open;
                            break;
                        case 6:
                            if ((tiles[ny - 1][nx] & groundMask) == 0 && (tiles[ny][nx + 1] & groundMask) == 0)
                                goto open;
                            break;
                        default:
                            goto open;
                        }
                    }
                    if (!m_waterPassable)
                        continue;
                    if (!getTerrainAt(nx, ny)->isWater())
                        continue;
                open:
                    {
                        char atGoal = 0;
                        if ((nx == goalX && ny == goalY) || (nx >= left && nx <= right && ny >= top && ny <= bottom))
                            atGoal = 1;
                        int passage = 1;
                        unsigned int flags = g_obstructionManager->m_tileFlags[ny][nx];
                        if ((flags & crossMask) != 0) {
                            if ((flags & 0x3f00) == 0x500) {
                                // A gate's tile (its player in the high
                                // word): passed when its owner is an ally and
                                // the gate standing there lets its owner by.
                                if (!object->m_owner->isAlly(WorldPlayerIndexIncludingGaia(flags >> 16)))
                                    goto blocked;
                                if ((m_map->m_tileRows[ny][nx].unk_0xf & 0x60) == 0)
                                    goto blocked;
                                int originX;
                                int originY;
                                if (!m_map->footprintOrigin(nx, ny, &originX, &originY))
                                    goto blocked;
                                RGE_Tile *origin = &m_map->m_tileRows[originY][originX];
                                for (int i = 0; i < origin->m_objectCount; i++) {
                                    RGE_Static_Object *standing = origin->m_objectArray[i];
                                    if (standing->m_master->m_objectClass == 0x27) {
                                        if (standing->passableFor(
                                                WorldPlayerIndexIncludingGaia(object->m_owner->m_index)) == 1)
                                            goto passable;
                                        break;
                                    }
                                }
                                passage = 0xfe;
                                goto decided;
                            }
                            if (atGoal == 0 || (atGoal == 1 && target == NULL))
                                goto blocked;
                        }
                    passable:
                        switch (direction) {
                        case 0:
                            if ((g_obstructionManager->m_tileFlags[ny][nx + 1] & crossMask) != 0)
                                goto blocked;
                            if ((g_obstructionManager->m_tileFlags[ny + 1][nx] & crossMask) != 0) {
                                passage = 0xfe;
                                goto decided;
                            }
                            break;
                        case 2:
                            if ((g_obstructionManager->m_tileFlags[ny + 1][nx] & crossMask) != 0)
                                goto blocked;
                            if ((g_obstructionManager->m_tileFlags[ny][nx - 1] & crossMask) != 0) {
                                passage = 0xfe;
                                goto decided;
                            }
                            break;
                        case 4:
                            if ((g_obstructionManager->m_tileFlags[ny][nx - 1] & crossMask) != 0)
                                goto blocked;
                            if ((g_obstructionManager->m_tileFlags[ny - 1][nx] & crossMask) != 0) {
                                passage = 0xfe;
                                goto decided;
                            }
                            break;
                        case 6:
                            if ((g_obstructionManager->m_tileFlags[ny - 1][nx] & crossMask) != 0
                                || (g_obstructionManager->m_tileFlags[ny][nx + 1] & crossMask) != 0)
                                goto blocked;
                            break;
                        }
                        if (isOccupied(nx, ny, ignored, ignoredCount) == 1)
                            goto blocked;
                        switch (direction) {
                        case 0:
                            if (isOccupied(nx + 1, ny, ignored, ignoredCount) == 1)
                                goto blocked;
                            if (isOccupied(nx, ny + 1, ignored, ignoredCount) == 1)
                                goto blocked;
                            break;
                        case 2:
                            if (isOccupied(nx, ny + 1, ignored, ignoredCount) == 1)
                                goto blocked;
                            if (isOccupied(nx - 1, ny, ignored, ignoredCount) == 1) {
                                passage = 0xfe;
                                goto decided;
                            }
                            break;
                        case 4:
                            if (isOccupied(nx - 1, ny, ignored, ignoredCount) == 1)
                                goto blocked;
                            if (isOccupied(nx, ny - 1, ignored, ignoredCount) == 1)
                                goto blocked;
                            break;
                        case 6:
                            if (isOccupied(nx, ny - 1, ignored, ignoredCount) == 1)
                                goto blocked;
                            if (isOccupied(nx + 1, ny, ignored, ignoredCount) == 1)
                                goto blocked;
                            break;
                        }
                        goto decided;
                    blocked:
                        passage = 0xfe;
                    decided:
                        if (passage == 0xfe && (!m_waterPassable || m_map->m_tileRows[ny][nx].m_objectCount != 0)) {
                            // In the way: passed only when asked to, with
                            // none of the player's objects next to it.
                            if (avoid == -1)
                                continue;
                            bool crowded = false;
                            for (int i = nx - 1 < 0 ? 0 : nx - 1; i <= nx + 1; i++) {
                                if (i >= m_width || crowded)
                                    break;
                                for (int j = ny - 1 < 0 ? 0 : ny - 1; j <= ny + 1; j++) {
                                    if (j >= m_height || crowded)
                                        break;
                                    if (m_world->getObjectAt(player, i, j) != NULL)
                                        crowded = true;
                                }
                            }
                            if (crowded == true)
                                continue;
                        }
                        // A turn costs one more.
                        if (direction != getDirection(x, y))
                            newCost++;
                        int stored = 0;
                        if (atGoal != 1)
                            stored = newCost;
                        if (seen >= 8 || stored < m_costs[nx * 480 + ny]) {
                            m_costs[nx * 480 + ny] = stored;
                            m_directions[nx * 480 + ny] = (unsigned char)(direction & 7 | m_generation);
                            m_heapCount++;
                            m_heap[m_heapCount].x = (unsigned short)nx;
                            m_heap[m_heapCount].y = (unsigned short)ny;
                            m_heap[m_heapCount].cost = stored;
                            siftUp(m_heapCount);
                            if (atGoal == 1) {
                                if (path != NULL && !buildPath(object, fromX, fromY, path, player, avoid)) {
                                    path->m_pointCount = 0;
                                    return false;
                                }
                                if (length != NULL)
                                    *length = (float)m_costs[x * 480 + y];
                                return true;
                            }
                        }
                    }
                }
                steps++;
            }
            // None found: the nearest tile put on the heap, the way to it
            // into the path; still false.
            m_heapCount++;
            m_heap[m_heapCount].x = bestX;
            m_heap[m_heapCount].y = bestY;
            m_heap[m_heapCount].cost = 0;
            siftUp(m_heapCount);
            if (path != NULL && !buildPath(object, fromX, fromY, path, player, avoid)) {
                path->m_pointCount = 0;
                return false;
            }
            if (length != NULL)
                *length = (float)best;
            return false;
        }
        if (length != NULL)
            *length = 0.0f;
    }
    if (path != NULL)
        path->m_pointCount = 0;
    return false;
}

// 0x801990
bool PathingSystem::initialize(int width, int height, RGE_Map *map, BaseWorld *world)
{
    m_map = map;
    m_world = world;
    if (map != NULL) {
        m_width = map->m_width;
        m_height = map->m_height;
    } else {
        m_width = width;
        m_height = height;
    }
    for (int i = 0; i < 0xe100; i++)
        m_directionWords[i] = -1;
    for (int i = 0; i < 0x38400; i++)
        m_costs[i] = -1;
    for (int i = 0; i < 0x70802; i++)
        m_heapWords[i] = -1;
    m_heapCount = 0;
    m_expanded = 0;
    m_generation = 0xf0;
    m_nearCount = 0;
    return true;
}

// 0x801a20
// Exact with the height's test in the executable's sense
// (`0 >= height` passes over it; a height that is not a number counts as
// occupying, as there, where `0 < height` would not).
bool PathingSystem::isOccupied(int x, int y, int *ignored, int ignoredCount)
{
    RGE_Tile *tile = &m_map->m_tileRows[y][x];
    for (int i = 0; i < tile->m_objectCount; i++) {
        RGE_Static_Object *object = tile->m_objectArray[i];
        if (!(0.0f >= object->m_master->m_radiusZ)) {
            int j;
            for (j = 0; j < ignoredCount; j++) {
                if (object->m_id == ignored[j])
                    break;
            }
            if (j >= ignoredCount)
                return true;
        }
    }
    return false;
}

// The objects canReachPlace has the short pather ignore (0xdd9054): the
// object and the target it goes for (the target kept from the last call
// without one).
static int s_reachIgnoredIds[2];

// 0x801aa0
int canReachPlace(RGE_Moving_Object *object, int targetId, Vector3 from, Vector3 to, float range, float *length,
                  int unk_0x30, int unk_0x34, char useRegions, int unk_0x3c, int unk_0x40)
{
    RGE_Map *map = g_game->world->m_map;
    if (from.x < 0.0f || from.z < 0.0 || from.x >= (float)map->m_width || from.z >= (float)map->m_height
        || to.x < 0.0f || to.z < 0.0 || to.x >= (float)map->m_width || to.z >= (float)map->m_height)
        return 0;
    RGE_Static_Object *target = NULL;
    if (targetId != -1)
        target = g_game->world->getObject(targetId);
    UnitPath path;
    int result;
    int wide = 0;
    if (target != NULL && (target->m_master->m_id == 0x2d || target->m_master->m_objectClass == 0x21))
        wide = 1;
    TerrainRegionMap *regions = g_game->world->m_regionMaps->findFor(object->m_master);
    if (useRegions == 1 && regions != NULL) {
        float targetRadius = 0.0f;
        if (target != NULL)
            targetRadius = target->m_master->m_radiusX;
        float reach = range;
        if (wide == 1)
            reach += 3.0f;
        int found = regions->findPath(&path, from.x, from.z, to.x, to.z,
                                                object->m_master->m_radiusX + targetRadius, reach, 0, 0, NULL);
        if (found != 1 && found != 0) {
            result = 0;
            return result;
        }
    }
    Vector3 offset(to.x - from.x, 0.0f, to.z - from.z);
    if (offset.length() <= 10.0f) {
        s_reachIgnoredIds[0] = object->m_id;
        if (targetId != -1)
            s_reachIgnoredIds[1] = targetId;
        path.m_pointCount = 0;
        int found = findShortPath(&from, &to, object->m_master->m_radiusX, range, targetId, s_reachIgnoredIds,
                                 (targetId != -1) + 1, 0, 0, &path, (unsigned short)object->m_master->m_terrainRestriction,
                                 unk_0x40, object->m_owner->m_index);
        if (found == 0 || found == 1) {
            if (length != NULL) {
                path.computeLength();
                *length = path.m_length;
            }
            return 1;
        }
    }
    if (target != NULL) {
        if (object->distance_squared_to(target) < 1.0f)
            return 0;
    } else {
        float y = to.z;
        float x = (float)fabs(to.x - object->m_x);
        float dy = (float)fabs(y - object->m_y) - object->m_master->m_radiusY;
        float dx = x - object->m_master->m_radiusX;
        dx = 0.0f > dx ? 0.0f : dx;
        dy = 0.0f > dy ? 0.0f : dy;
        if (dy * dy + dx * dx < 1.0f)
            return 0;
    }
    return g_pathingSystem.findPath((int)from.x, (int)from.z, (int)to.x, (int)to.z, object, range, targetId,
                                     length, unk_0x30, unk_0x34, 0, unk_0x3c);
}

// 0x801e90
void PathingSystem::siftUp(int index)
{
    if (index > 0) {
        unsigned short x = m_heap[index].x;
        unsigned short y = m_heap[index].y;
        int parent = index / 2;
        int cost = m_heap[index].cost;
        int at = index;
        while (cost <= m_heap[parent].cost) {
            m_heap[at] = m_heap[parent];
            at /= 2;
            parent /= 2;
        }
        if (at != index) {
            m_heap[at].x = x;
            m_heap[at].y = y;
            m_heap[at].cost = cost;
        }
    }
}

// 0x802260
// The world players' index's members (engine/reflect/pending.h) that
// findScoutPlace (0x8028e0, built unoptimised) calls out of line: its copy,
// its constructor of a number and its comparisons (0x802390 is folded with
// the other instances' >=).
template
TypedIndex<WorldPlayerIndexPhantomType, unsigned int, 9, 0xffffffff>::TypedIndex(const TypedIndex &other);

// 0x802270
template
TypedIndex<WorldPlayerIndexPhantomType, unsigned int, 9, 0xffffffff>::TypedIndex(unsigned int value);

// 0x802280
// Vector3's constructor of three floats (baseworld.h), the copy the compiler
// kept out of line for findScoutPlace, built unoptimised.
KEPT_OUT_OF_LINE_CALLED(Vector3::Vector3);

// 0x8022b0
// No player has a start yet; the rest as a new game leaves it (reset).
RandomMapInfo::RandomMapInfo()
{
    for (int i = 0; i < 8; i++) {
        m_playerStarts[i][0] = 0.0f;
        m_playerStarts[i][1] = 0.0f;
        m_playerStarts[i][2] = 0.0f;
    }
    reset();
}

// 0x802370
template
bool TypedIndex<WorldPlayerIndexPhantomType, unsigned int, 9, 0xffffffff>::operator==(const TypedIndex &other) const;

// 0x802390
template
bool TypedIndex<WorldPlayerIndexPhantomType, unsigned int, 9, 0xffffffff>::operator>=(const TypedIndex &other) const;

// 0x8023b0
// Vector3's inline operators (baseworld.h), the copies findScoutPlace calls
// out of line: *= and += (0x8023f0).
KEPT_OUT_OF_LINE(Vector3::operator*=);

// 0x8023f0
KEPT_OUT_OF_LINE(Vector3::operator+=);

// 0x802710
void RandomMapInfo::defineAiSymbols(AIExpert *ai)
{
    if (ai == NULL)
        return;
    switch (m_aiMapType) {
    case 9:
        ai->defineSymbol("ARABIA-MAP");
        break;
    case 10:
        ai->defineSymbol("ARCHIPELAGO-MAP");
        break;
    case 11:
        ai->defineSymbol("BALTIC-MAP");
        break;
    case 12:
        ai->defineSymbol("BLACK-FOREST-MAP");
        break;
    case 13:
        ai->defineSymbol("COASTAL-MAP");
        break;
    case 14:
        ai->defineSymbol("CONTINENTAL-MAP");
        break;
    case 15:
        ai->defineSymbol("CRATER-LAKE-MAP");
        break;
    case 16:
        ai->defineSymbol("FORTRESS-MAP");
        break;
    case 17:
        ai->defineSymbol("GOLD-RUSH-MAP");
        break;
    case 18:
        ai->defineSymbol("HIGHLAND-MAP");
        break;
    case 19:
        ai->defineSymbol("ISLANDS-MAP");
        break;
    case 20:
        ai->defineSymbol("MEDITERRANEAN-MAP");
        break;
    case 21:
        ai->defineSymbol("MIGRATION-MAP");
        break;
    case 22:
        ai->defineSymbol("RIVERS-MAP");
        break;
    case 23:
        ai->defineSymbol("TEAM-ISLANDS-MAP");
        break;
    case 25:
        ai->defineSymbol("SCANDINAVIA-MAP");
        break;
    case 26:
        ai->defineSymbol("MONGOLIA-MAP");
        break;
    case 27:
        ai->defineSymbol("YUCATAN-MAP");
        break;
    case 28:
        ai->defineSymbol("SALT-MARSH-MAP");
        break;
    case 29:
        ai->defineSymbol("ARENA-MAP");
        break;
    case 31:
        ai->defineSymbol("OASIS-MAP");
        break;
    case 32:
        ai->defineSymbol("GHOST-LAKE-MAP");
        break;
    case 33:
        ai->defineSymbol("NOMAD-MAP");
        break;
    case 59:
        ai->defineSymbol("CUSTOM-MAP");
        break;
    }
    if (m_nomadStyle)
        ai->defineSymbol("UP-NOMAD-STYLE");
    if (m_michiStyle)
        ai->defineSymbol("UP-MICHI-STYLE");
    if (m_extraStyle)
        ai->defineSymbol("UP-EXTRA-STYLE");
    if (m_teamTogether)
        ai->defineSymbol("TEAM-TOGETHER");
}

// 0x802480
// The angle of a point from a centre, in radians from 0 to two pi; along an
// axis exactly 0, pi, pi / 2 (y below the centre) or 3 pi / 2.
static float angleFrom(int centreX, int centreY, const Vector3 &point)
{
    int dx = (int)(point.x - (float)centreX);
    int dy = (int)(point.y - (float)centreY);
    if (dy == 0) {
        if (dx < 0)
            return PI;
        return 0.0f;
    }
    if (dx == 0) {
        if (dy < 0)
            return PI / 2.0f;
        return 3.0f * PI / 2.0f;
    }
    float angle = atan2((float)dy, (float)dx);
    if (angle < 0.0f)
        angle += 2.0f * PI;
    return angle;
}

// 0x802550
// 0.916: the tests, calls and stores are the executable's in its order; this
// build walks angles[i] with a pointer where the executable indexes it, and
// keeps the loop's count in another frame slot (two attempts; layout only).
void RandomMapInfo::definePocketPositions(World *world, AIExpert *ai)
{
    if (m_randomizePositions)
        return;
    int centreX = world->m_map->m_width / 2;
    int centreY = world->m_map->m_height / 2;
    float angles[8];
    for (int i = 0; i < m_highestStartPlayer; i++)
        angles[i] = angleFrom(centreX, centreY, *reinterpret_cast<Vector3 *>(m_playerStarts[i]));
    for (int i = 0; i < m_highestStartPlayer; i++) {
        int index = i + 1;
        if (index >= (int)world->m_players.size())
            return;
        WorldPlayer *player = world->m_players[index].get();
        if (player == NULL)
            continue;
        bool before = false;
        bool after = false;
        for (int j = 1; j <= m_highestStartPlayer; j++) {
            if (j != index && player->isAlly(WorldPlayerIndexIncludingGaia(j))) {
                if (before || isAngleBefore(angles[j - 1], angles[i]))
                    before = true;
                if (after || !isAngleBefore(angles[j - 1], angles[i]))
                    after = true;
            }
        }
        bool pocket = before && after;
        m_inPocket[i] = pocket;
        if (pocket && player->isComputer() && player->m_ai != NULL)
            ai->definePlayerSymbol(player->m_ai->m_strategyAI.m_expertPlayer, "UP-POCKET-POSITION");
    }
}

// The executable's code of the next function is not optimised (its locals
// in the frame, every inline function it uses called out of line: the
// players' indices' and the vectors' operators, 0x802260 to 0x8023f0, the
// float overloads of fabs, sin and cos, 0x802430, 0x7f1a30 and 0x7f1820):
// built so here too.
#pragma optimize("", off)
// 0x8028e0
void RandomMapInfo::findScoutPlace(World *world, WorldPlayerIndexIncludingGaia player, float *x, float *y)
{
    Vector3 centre((float)(world->m_map->m_width / 2), (float)(world->m_map->m_height / 2), 0.0f);
    int allies = 0;
    Vector3 middle;
    for (int i = 0; i < m_highestStartPlayer; i++) {
        WorldPlayerIndexIncludingGaia index(i + 1);
        if (index >= world->getPlayerEnd())
            return;
        WorldPlayer *other = world->getPlayer(index);
        if (other == NULL)
            continue;
        if (index == player || other->isAlly(player)) {
            middle += *reinterpret_cast<Vector3 *>(m_playerStarts[i]);
            allies++;
        }
    }
    middle *= 1.0f / (float)allies;
    int counted = 0;
    float spread = 0.0f;
    float middleAngle = angleFrom((int)centre.x, (int)centre.y, middle);
    for (int i = 0; i < m_highestStartPlayer; i++) {
        WorldPlayerIndexIncludingGaia index(i + 1);
        if (index >= world->getPlayerEnd())
            return;
        WorldPlayer *other = world->getPlayer(index);
        if (other == NULL)
            continue;
        if (index == player || (other->isAlly(player) && !m_inPocket[i])) {
            counted++;
            float angle = angleFrom((int)centre.x, (int)centre.y, *reinterpret_cast<Vector3 *>(m_playerStarts[i]));
            spread += fabs(angle - middleAngle);
        }
    }
    spread = spread / (float)counted;
    Vector3 away = -(centre - middle);
    float awayAngle = angleFrom((int)centre.x, (int)centre.y, centre - away);
    float first = awayAngle + spread;
    if (first > 2.0f * PI)
        first = first - 2.0f * PI;
    else if (first < 0.0f)
        first = 2.0f * PI - first;
    float second = awayAngle - spread;
    if (second > 2.0f * PI)
        second = second - 2.0f * PI;
    else if (second < 0.0f)
        second = 2.0f * PI - second;
    Vector3 place1(away.length() * cos(first) + centre.x, away.length() * sin(first) + centre.y, 0.0f);
    Vector3 place2(away.length() * cos(second) + centre.x, away.length() * sin(second) + centre.y, 0.0f);
    if ((*reinterpret_cast<Vector3 *>(m_playerStarts[player.raw() - 1]) - place1).length()
        < (*reinterpret_cast<Vector3 *>(m_playerStarts[player.raw() - 1]) - place2).length()) {
        *x = place1.x;
        *y = place1.y;
    } else {
        *x = place2.x;
        *y = place2.y;
    }
}
#pragma optimize("", on)

// 0x802ed0
// BaseWorld's inline getPlayer and Vector3's length (0x802ef0; baseworld.h),
// the copies findScoutPlace calls out of line.
KEPT_OUT_OF_LINE(BaseWorld::getPlayer);

// 0x802ef0
KEPT_OUT_OF_LINE(Vector3::length);

// 0x802f40
// Whether an angle comes before another going round: the smaller of two
// less than half a turn apart, else the larger.
static bool isAngleBefore(float angle, float other)
{
    if (fabs(angle - other) < PI)
        return angle < other;
    return angle > other;
}

// 0x802fa0
void RandomMapInfo::reset()
{
    setAiMapType(0);
    setNomadStyle(false);
    setMichiStyle(false);
    setExtraStyle(false);
    m_teamTogether = false;
    m_randomizePositions = true;
    m_nomadResources = false;
    m_highestStartPlayer = 0;
    for (int i = 0; i < 8; i++)
        m_inPocket[i] = false;
}

// 0x802fe0
void RandomMapInfo::setExtraStyle(bool value)
{
    m_extraStyle = value;
}

// 0x802ff0
void RandomMapInfo::setMichiStyle(bool value)
{
    m_michiStyle = value;
}

// 0x803000
void RandomMapInfo::setPlayerStart(int player, int x, int y)
{
    if (player != 0) {
        m_playerStarts[player - 1][0] = (float)x;
        m_playerStarts[player - 1][1] = (float)y;
        m_highestStartPlayer = player > m_highestStartPlayer ? player : m_highestStartPlayer;
    }
}

// The vectors' operators return a copy of this (0xdda000).
static Vector3 s_vectorResult;

// 0x803040
Vector3 operator*(float scale, const Vector3 &vector)
{
    s_vectorResult.x = vector.x * scale;
    s_vectorResult.y = vector.y * scale;
    s_vectorResult.z = vector.z * scale;
    return s_vectorResult;
}

// 0x8030a0
Vector3 Vector3::cross(const Vector3 &other) const
{
    s_vectorResult.x = y * other.z - other.y * z;
    s_vectorResult.y = other.x * z - x * other.z;
    s_vectorResult.z = other.y * x - y * other.x;
    return s_vectorResult;
}

// 0x803130
Vector3 Vector3::operator*(float scale) const
{
    s_vectorResult.x = x * scale;
    s_vectorResult.y = y * scale;
    s_vectorResult.z = z * scale;
    return s_vectorResult;
}

// 0x803190
Vector3 Vector3::operator-(const Vector3 &other) const
{
    s_vectorResult.x = x - other.x;
    s_vectorResult.y = y - other.y;
    s_vectorResult.z = z - other.z;
    return s_vectorResult;
}

// 0x8031f0
Vector3 Vector3::operator-() const
{
    s_vectorResult.x = -x;
    s_vectorResult.y = -y;
    s_vectorResult.z = -z;
    return s_vectorResult;
}

// 0x803250
Vector3 Vector3::operator+(const Vector3 &other) const
{
    s_vectorResult.x = other.x + x;
    s_vectorResult.y = other.y + y;
    s_vectorResult.z = other.z + z;
    return s_vectorResult;
}

// 0x8032b0
Vector3 Vector3::operator/(float divisor) const
{
    s_vectorResult.x = x / divisor;
    s_vectorResult.y = y / divisor;
    s_vectorResult.z = z / divisor;
    return s_vectorResult;
}

// The executable's code of the next function is not optimised (its locals
// in the frame, the float overloads of fabs and acos called out of line:
// at 0x802430 and 0x803310): built so here too.
#pragma optimize("", off)
// 0x803360
float Vector3::angleTo(const Vector3 &other) const
{
    float dot = x * other.x + y * other.y + z * other.z;
    if (fabs(dot) < 1e-7f)
        return 1.5707964f;
    else if (dot >= 1.0f)
        return 0.0f;
    else if (dot <= -1.0f)
        return PI;
    else
        return acos(dot);
}
#pragma optimize("", on)

// 0x803420
// The length of the cross product of the way from the line's point and the
// line's direction, over the direction's length.
float Vector3::distanceToLine(const Vector3 &origin, const Vector3 &direction) const
{
    Vector3 offset = *this - origin;
    float dirY = direction.y;
    float dirZ = direction.z;
    float dirX = direction.x;
    float crossX = offset.y * dirZ - offset.z * dirY;
    float crossY = offset.z * dirX - offset.x * dirZ;
    float crossZ = offset.x * dirY - offset.y * dirX;
    return (float)sqrt((crossY * crossY + crossX * crossX + crossZ * crossZ) / (dirY * dirY + dirX * dirX + dirZ * dirZ));
}

// 0x8034d0
// The distance to the line through the two ends, and whether the point lies
// between them (it is ahead of each end looking to the other).
float Vector3::distanceToSegment(const Vector3 &start, const Vector3 &end, int *between) const
{
    Vector3 direction = end - start;
    float distance = distanceToLine(start, direction);
    Vector3 fromStart = *this - start;
    if (!(direction.x * fromStart.x + direction.y * fromStart.y + direction.z * fromStart.z < 0.0f)) {
        Vector3 fromEnd = *this - end;
        direction = -direction;
        if (!(fromEnd.x * direction.x + fromEnd.y * direction.y + fromEnd.z * direction.z < 0.0f)) {
            *between = 1;
            return distance;
        }
    }
    *between = 0;
    return distance;
}

// 0x8035c0
float Vector3::distanceSquared(const Vector3 &other) const
{
    float dx = x - other.x;
    float dy = y - other.y;
    float dz = z - other.z;
    return dy * dy + dx * dx + dz * dz;
}
