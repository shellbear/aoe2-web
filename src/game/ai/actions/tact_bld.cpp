// tact_bld.cpp: TRIBE_Action_Build (tribeactions.h; the file's name is provisional). Partly reconstructed: the constructors, the destructor,
// the building found, slots 7, 10, 12, 13, 21 and 23, and what a drop
// site's builder gathers next (0x4b3540, 0x4b3700); not yet slot 5 (the
// save).

#include "game/ai/actions/tribeactions.h"

#include <stdlib.h>

#include "Decomp/Placeholders.h"

#include "game/ai/actions/rgeactions.h"
#include "game/ai/actions/act_list.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/world/worldplayer.h"
#include "game/world/worldplayerbase.h"
#include "actn_obj.h"
#include "m_s_obj.h"
#include "map.h"
#include "masterobject.h"
#include "rgesound.h"
#include "stat_obj.h"
#include "t_b_obj.h"
#include "task.h"
#include "tmasterobject.h"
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

// 0x4b3270
TRIBE_Action_Build::TRIBE_Action_Build(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z)
    : RGE_Action(unit, 1)
{
    m_targetX = x;
    m_targetY = y;
    m_actionType = 0x65;
    m_task = task;
    m_targetZ = z;
    m_counted = 0;
}

// 0x4b3300
TRIBE_Action_Build::TRIBE_Action_Build(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target)
    : RGE_Action(unit, 1)
{
    m_actionType = 0x65;
    m_task = task;
    m_counted = 0;
    if (target != NULL && unit->m_owner->m_index == target->m_owner->m_index) {
        setTarget(target);
        m_targetX = target->m_x;
        m_targetY = target->m_y;
        m_targetZ = target->m_z;
    }
}

// 0x4b33b0
TRIBE_Action_Build::TRIBE_Action_Build(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    if (*result) {
        m_actionType = 0x65;
        if (g_readVersion >= 10.47f)
            *result = stream->Read(&m_counted, 4);
        else
            m_counted = 0;
    }
}

// 0x4b34a0, 0x4b3510 (deleting)
TRIBE_Action_Build::~TRIBE_Action_Build()
{
    if (m_counted != 0) {
        TRIBE_Building_Object *building = getBuilding();
        if (building != NULL)
            building->m_builderCount--;
        m_counted = 0;
    }
}

// 0x4b3540
// A flood fill over a grid of `width` by `height` tiles from (x, y) (the
// grid's corner at the map's originX, originY): every tile reached is
// marked 1, and the fill goes on to the four neighbours of each that can be
// stood on in the map of regions. The first call checks the place and the
// map (none: NULL), makes the grid when none is given (a row of `height`
// for each column) and clears it. The grid.
char **TRIBE_Action_Build::markReachable(int x, int y, int width, int height, int originX, int originY,
                                         TerrainRegionMap *map, char **cells, bool first)
{
    if (first) {
        if (x < 0 || y < 0 || x >= width || y >= height || map == NULL)
            return NULL;
        if (cells == NULL) {
            cells = new char *[width];
            for (int i = 0; i < width; i++)
                cells[i] = new char[height];
        }
        for (int i = 0; i < width; i++) {
            for (int j = 0; j < height; j++)
                cells[i][j] = 0;
        }
    }
    cells[x][y] = 1;
    if (!map->isTileBlocked(originX + x, originY + y)) {
        if (x > 0 && cells[x - 1][y] == 0)
            markReachable(x - 1, y, width, height, originX, originY, map, cells, false);
        if (x + 1 < width && cells[x + 1][y] == 0)
            markReachable(x + 1, y, width, height, originX, originY, map, cells, false);
        if (y > 0 && cells[x][y - 1] == 0)
            markReachable(x, y - 1, width, height, originX, originY, map, cells, false);
        if (y + 1 < height && cells[x][y + 1] == 0)
            markReachable(x, y + 1, width, height, originX, originY, map, cells, false);
    }
    return cells;
}

// Of findNextGatherTarget's kinds, the one kept: the fewest gatherers,
// the nearer of equals (written in three tests, the executable's order of
// them); the kind's distance is the least seen. Inline: the
// executable expands it for each kind.
static inline void considerGatherTarget(RGE_Static_Object *object, int distance, int workers, RGE_Static_Object *&best,
                                        float &bestDistance, int &bestWorkers)
{
    if (best == NULL || ((float)distance < bestDistance ? workers < bestWorkers
                         || ((float)distance < bestDistance && workers == bestWorkers) : workers < bestWorkers)) {
        best = object;
        bestWorkers = workers;
    }
    bestDistance = (float)distance < bestDistance ? (float)distance : bestDistance;
}

// 0x4b3700
// 0.906 (each kind's choice as a ternary on the distance, the
// executable's two distance tests; the same result for every input, and
// the distances are whole numbers or 90, never NaN; the tile's objects walked by a pointer and a count down, as
// the executable keeps them; each kind's
// choice written as nearer with fewer gatherers, or fewer, or nearer with as
// many, so the compiler tests the distance first and again as the executable
// does; the distances past the edges are written `x <
// 0.0f ? 0.0f : x`, the executable's maxss with 0 first: a distance that is
// not a number stays one): the calls, their arguments, the tests and the
// stores are the executable's; it places the locals in other slots and order
// (layout only).
// What a drop site's builder gathers next: of the objects alive (state 5 at
// most) on the tiles within `range` (and the site's radius) of the site
// that the builder can reach (markReachable from the builder over the
// tiles, unless its kind has no map of regions; a tile walled in on its
// four sides is skipped), the best of four kinds the site takes: food (a
// farm's site: a farm, class 0x31; a town centre's or a mill's: classes 7
// and 0x21, a farm with nobody on it, or classes 9, 10 and 0x3a in state 5),
// wood (class 0xf; a town centre or a lumber camp), and classes 0x20 and 8
// (a town centre or a mining camp). Of each kind the one with the fewest
// gatherers beside one (+0x54 less one), the nearer of equals, by the
// distance between the edges; then of the kinds, in the order classes 8,
// 0x20, food, wood, a later one when it lies nearer. NULL for none. The
// grid is let go of with `delete` for its columns, as the executable does.
// 0.921 with the wood, food and kind-20 distances
// declared just above the tile walk that first uses them (declup4;
// constant-initialised).
// woodWorkers declared before kind8 (declup swap): 0.923.
RGE_Static_Object *TRIBE_Action_Build::findNextGatherTarget(RGE_Static_Object *building, int range)
{
    int dropType;
    short id = building->m_master->m_id;
    if (id == 0x26d)
        dropType = 0x6d;
    else if (id == 0x44)
        dropType = 0x44;
    else if (id == 0x248)
        dropType = 0x248;
    else if (id == 0x232)
        dropType = 0x232;
    else if (id == 0x32 || id == 0x4a3)
        dropType = 0x32;
    else
        return NULL;
    range += (int)(building->m_master->m_radiusX + 0.5f);
    RGE_Static_Object *wood = NULL;
    RGE_Static_Object *food = NULL;
    RGE_Static_Object *kind20 = NULL;
    float kind8Distance = 90.0f;
    int maxX = (int)building->m_x + range;
    int minX = (int)building->m_x - range;
    int minY = (int)building->m_y - range;
    int maxY = range + (int)building->m_y;
    BaseWorld *world = m_object->m_owner->m_world;
    RGE_Map *map = world->m_map;
    if (minX < 0)
        minX = 0;
    if (minY < 0)
        minY = 0;
    if (maxX >= map->m_width)
        maxX = map->m_width - 1;
    if (maxY >= map->m_height)
        maxY = map->m_height - 1;
    int woodWorkers = 0;
    RGE_Static_Object *kind8 = NULL;
    int foodWorkers = 0;
    int kind20Workers = 0;
    int kind8Workers = 0;
    TerrainRegionMap *regions = world->m_regionMaps->findFor(m_object->m_master);
    int width = maxX - minX + 1;
    char **reach = markReachable((int)m_object->m_x - minX, (int)m_object->m_y - minY, width, maxY - minY + 1, minX,
                                 minY, regions, NULL, true);
    float woodDistance = 90.0f;
    float foodDistance = 90.0f;
    float kind20Distance = 90.0f;
    for (int x = minX; x <= maxX; x++) {
        for (int y = minY; y <= maxY; y++) {
            if (regions != NULL && regions->areNeighboursBlocked(x, y))
                continue;
            if (reach != NULL && reach[x - minX][y - minY] == 0)
                continue;
            RGE_Tile *tile = &map->m_tileRows[y][x];
            RGE_Static_Object **objects = tile->m_objectArray;
            for (int count = tile->m_objectCount; count != 0; count--, objects++) {
                RGE_Static_Object *object = *objects;
                unsigned char state = object->m_state;
                if (state > 5)
                    continue;
                short objectClass = object->m_master->m_objectClass;
                int kind;
                if ((FUN_004aa9c0(dropType) && objectClass == 0x31)
                    || ((dropType == 0x6d || dropType == 0x44)
                        && (objectClass == 7 || objectClass == 0x21
                            || (objectClass == 0x31 ? object->m_workerCount == 0
                                                    : (objectClass == 9 || objectClass == 10 || objectClass == 0x3a)
                                                          && state == 5)))) {
                    kind = 0;
                } else if ((dropType == 0x6d || dropType == 0x248) && (objectClass == 8 || objectClass == 0x20)) {
                    kind = (objectClass == 8) + 2;
                } else if ((dropType == 0x6d || dropType == 0x232) && objectClass == 0xf) {
                    kind = 1;
                } else {
                    continue;
                }
                float dx = object->m_x - building->m_x;
                if (dx < 0.0f)
                    dx = -dx;
                float dy = object->m_y - building->m_y;
                dx -= building->m_master->m_radiusX;
                float edgeX = dx < 0.0f ? 0.0f : dx;
                if (dy < 0.0f)
                    dy = -dy;
                dy -= building->m_master->m_radiusY;
                int workers = object->m_workerCount - 1;
                if (workers < 0)
                    workers = 0;
                int distance = (int)((dy < 0.0f ? 0.0f : dy) + edgeX);
                switch (kind) {
                case 0:
                    considerGatherTarget(object, distance, workers, food, foodDistance, foodWorkers);
                    break;
                case 3:
                    considerGatherTarget(object, distance, workers, kind8, kind8Distance, kind8Workers);
                    break;
                case 2:
                    considerGatherTarget(object, distance, workers, kind20, kind20Distance, kind20Workers);
                    break;
                case 1:
                    considerGatherTarget(object, distance, workers, wood, woodDistance, woodWorkers);
                    break;
                }
            }
        }
    }
    RGE_Static_Object *next = kind8;
    float nextDistance = kind8Distance;
    if ((next == NULL || nextDistance > kind20Distance) && kind20 != NULL) {
        next = kind20;
        nextDistance = kind20Distance;
    }
    if ((next == NULL || nextDistance > foodDistance) && food != NULL) {
        next = food;
        nextDistance = foodDistance;
    }
    if ((next == NULL || nextDistance > woodDistance) && wood != NULL)
        next = wood;
    if (reach != NULL) {
        for (int i = 0; i < width; i++)
            delete reach[i];
        delete[] reach;
    }
    return next;
}

// 0x4b3c70
// Made first: to the target (4) when it has one, else stopped (3); not
// first, stopped too.
void TRIBE_Action_Build::onMadeFirst(unsigned char first)
{
    if (first) {
        if (m_target != NULL)
            setState(4);
        else
            setState(3);
    }
    else {
        setState(3);
    }
}

// 0x4b3cb0
TRIBE_Building_Object *TRIBE_Action_Build::getBuilding()
{
    BaseWorld *world = g_baseGame->world.get();
    if (world != NULL && m_target != NULL) {
        RGE_Static_Object *target = m_target;
        if (world->getObject(m_targetId) == target) {
            TRIBE_Building_Object *building = static_cast<TRIBE_Building_Object *>(target);
            if (target->m_master->m_masterType == 80 && building->m_headBuilding != NULL)
                building = building->m_headBuilding;
            return building;
        }
    }
    return NULL;
}

// 0x4b3d00
// The base's (0: a new target not taken).
int TRIBE_Action_Build::offerTarget(RGE_Static_Object *target, float x, float y, float z)
{
    return RGE_Action::offerTarget(target, x, y, z);
}

// 0x4b3d40
// 0.955 with the sprite set in each branch (lever u).
// Any state: no longer counted among the building's builders, the moves
// under way given up. Done (1) or failed (0xd): standing, the owner told
// the build is over (buildFailed, 6). Given up (2): standing, the targets and
// the place let go. Stopped (3): the unit's notice 0x202 to itself,
// standing. To the target (4), or to the place (0xb), or out of the
// building's way (0xdf, a free tile around it): a move as the only
// sub-action, failed (0xd) when none is made. Coming (6): a fishing ship
// (master 0xd) lets go of anything but a dock (199); the moving sprite.
// Building (7): a building over the unit is checked first (not solid,
// +0x255: given up when it can stand there, the game's notice 0x88; out
// of its way (0xdf) or waiting a second (0xde) when the unit stands in
// it, 21 times at most); a wall's diagonal between two wall tiles given
// up; else the building's sprite (a farm's working one), its sound, and
// counted. Built (0xe0): a builder of a drop site drops off what it holds.
// 0.944: the calls, their arguments, the tests and the stores follow the
// executable's in order; the rest is frame slots (the place's numbers kept
// in other slots) and the compiler sharing the game's notice 0x88 of
// states 7 and 0xdf (layout only).
// TODO(decomp): state 7's diagonal test reads the unit's y twice, as the
// executable does.
void TRIBE_Action_Build::setState(unsigned char state)
{
    if (m_counted != 0) {
        TRIBE_Building_Object *building = getBuilding();
        if (building != NULL)
            building->m_builderCount--;
        m_counted = 0;
    }
    m_subActions->removeAll();
    m_state = state;
    RGE_Action *move;
    switch (state) {
    case 3:
        m_object->notify(m_object->m_id, m_object->m_id, 0x202, 0x25a, 0, 0);
        m_object->new_sprite(m_object->m_master->m_standingSprite);
        return;
    case 2:
        m_object->new_sprite(m_object->m_master->m_standingSprite);
        setTarget(NULL);
        setTarget2(NULL);
        m_targetX = -1.0f;
        m_targetY = -1.0f;
        m_targetZ = -1.0f;
        return;
    case 0xb:
        move = new RGE_Action_Move_To(m_object, m_targetX, m_targetY, m_targetZ, 0.0f, m_task->m_movingSprite);
        if (move == NULL) {
            setState(0xd);
            return;
        }
        move->setSubActionValue(1);
        m_subActions->addAction(move);
        return;
    case 4:
        if (m_target != NULL) {
            m_targetX = m_target->m_x;
            m_targetY = m_target->m_y;
            m_targetZ = m_target->m_z;
        }
        move = new RGE_Action_Move_To(m_object, m_target, m_task->m_workRange, m_task->m_movingSprite);
        if (move == NULL) {
            setState(0xd);
            return;
        }
        move->setSubActionValue(1);
        m_subActions->addAction(move);
        return;
    case 0xdf: {
        RGE_Static_Object *target = m_target;
        float rangeX = (float)(int)(m_object->m_master->m_radiusX + target->m_master->m_radiusX + 0.9f);
        float rangeY = (float)(int)(m_object->m_master->m_radiusY + target->m_master->m_radiusY + 0.9f);
        int x;
        int y;
        if (!static_cast<RGE_Moving_Object *>(m_object)->findFreeTileAround(
                (int)(target->m_x - rangeX), (int)(target->m_y - rangeY), (int)(target->m_x + rangeX),
                (int)(target->m_y + rangeY), &x, &y)) {
            g_game->notify(0x88, m_object->m_owner->m_index, m_target->m_master->m_id, m_object->m_id, 0);
            setState(2);
            return;
        }
        move = new RGE_Action_Move_To(m_object, (float)x + 0.5f, (float)y + 0.5f, m_object->m_z, 0.0f,
                                      m_task->m_movingSprite);
        if (move == NULL) {
            setState(0xd);
            return;
        }
        move->setSubActionValue(1);
        m_subActions->addAction(move);
        return;
    }
    case 6:
        if (m_target == NULL) {
            setState(3);
            return;
        }
        if (m_object->m_master->m_id == 0xd && m_target->m_master->m_id != 199)
            setTarget(NULL);
        m_object->new_sprite(m_task->m_movingSprite);
        return;
    case 7: {
        RGE_Static_Object *target = m_target;
        if (target == NULL) {
            setState(3);
            return;
        }
        if (static_cast<TRIBE_Building_Object *>(target)->m_isNotSolid != 0) {
            if (target->m_master->checkPlacement(target->m_owner, target->m_x, target->m_y, NULL, 0, 0, 0, 0, 1, 1,
                                          target, 1)) {
                g_game->notify(0x88, m_object->m_owner->m_index, m_target->m_master->m_id, m_object->m_id, 0);
                setState(2);
                return;
            }
            target = m_target;
            if (static_cast<TRIBE_Master_Building_Object *>(target->m_master)
                    ->checkObjectsInWay(target->m_owner, target->m_x, target->m_y, target, NULL)) {
                RGE_Action_Object *unit = static_cast<RGE_Action_Object *>(m_object);
                RGE_Master_Static_Object *master = m_target->m_master;
                float dx = unit->m_x - m_target->m_x;
                float dy = unit->m_y - m_target->m_y;
                dx = dx < 0.0f ? -dx : dx;
                dy = dy < 0.0f ? -dy : dy;
                if (master->m_radiusX > dx && master->m_radiusY > dy) {
                    setState(0xdf);
                    return;
                }
                if (unit->unk_0x15c > 20) {
                    g_game->notify(0x88, unit->m_owner->m_index, master->m_id, unit->m_id, 0);
                    setState(2);
                    static_cast<RGE_Action_Object *>(m_object)->unk_0x15c = 0;
                    return;
                }
                unit->unk_0x15c++;
                setState(0xde);
                return;
            }
        }
        int unitX = (int)m_object->m_x;
        int unitY = (int)m_object->m_y;
        target = m_target;
        int targetX = (int)target->m_x;
        int targetY = (int)target->m_y;
        RGE_Master_Static_Object *master = target->m_master;
        if ((float)(int)master->m_radiusX == master->m_radiusX && (float)(int)master->m_radiusY == master->m_radiusY) {
            if (targetY > unitY && targetX < unitX)
                targetY--;
            else if (targetY < unitY && targetX > unitX)
                targetY--;
        }
        unsigned int count[1] = {(unsigned int)(unitY - targetY)};
        int dx = unitX - targetX;
        if (abs(dx) == abs((int)count[0])) {
            int dy = (int)count[0];
            int x1 = unitX;
            int y1 = (int)m_object->m_y;
            int x2 = unitX;
            int y2 = y1;
            if (dx > 0 && dy > 0) {
                x2 = unitX - 1;
                y1 = y1 - 1;
            }
            else if (dx < 0 && dy < 0) {
                x1 = unitX + 1;
                y2 = y1 + 1;
            }
            else if (dx < 0 && dy > 0) {
                x2 = unitX + 1;
                y1 = y1 - 1;
            }
            else {
                x1 = unitX - 1;
                y2 = y1 + 1;
            }
            WorldPlayerBase *owner = m_object->m_owner;
            if (owner->m_world->findObjectOfClassAt(owner->m_index, 0x1b, x1, y1, count, 1) != -1) {
                owner = m_object->m_owner;
                if (owner->m_world->findObjectOfClassAt(owner->m_index, 0x1b, x2, y2, count, 1) != -1) {
                    setState(2);
                    return;
                }
            }
        }
        if (FUN_004aa9c0(m_target->m_master->m_id))
            m_object->new_sprite(m_task->m_workingSprite);
        else
            m_object->new_sprite(m_task->m_proceedingSprite);
        if (m_task->m_gatherSound != NULL)
            m_task->m_gatherSound->play(1, 0, 0, -1, -1);
        if (m_counted == 0) {
            TRIBE_Building_Object *building = getBuilding();
            if (building != NULL) {
                building->m_builderCount++;
                m_counted = 1;
            }
        }
        return;
    }
    case 0xe0: {
        short master = m_target->m_master->m_id;
        if (master != 0x26d && master != 0x44 && master != 0x248 && master != 0x232 && !FUN_004aa9c0(master))
            return;
        RGE_Static_Object *unit = m_object;
        if (unit->m_heldAmount > 0.0f && unit->m_heldAttribute > -1) {
            short attribute = unit->m_heldAttribute;
            if (attribute == 0xf || attribute == 0x10 || attribute == 0x11) {
                unit->m_heldAttribute = 0;
                unit = m_object;
            }
            unit->m_owner->setAttribute(unit->m_heldAttribute, unit->m_heldAmount, 1);
            unit = m_object;
            unit->m_owner->resourceDroppedOff(unit->m_id, unit->m_heldAttribute, (int)unit->m_heldAmount);
            m_object->setHeldAttributeAndAmount(-1, 0.0f);
        }
        return;
    }
    case 0xde:
        m_timer = 1.0f;
        return;
    case 1:
    case 0xd: {
        m_object->new_sprite(m_object->m_master->m_standingSprite);
        RGE_Static_Object *target = m_target;
        if (target != NULL)
            static_cast<WorldPlayer *>(m_object->m_owner)
                ->buildFailed(6, -1, 0, target->m_x, target->m_y,
                           static_cast<TRIBE_Building_Object *>(target)->m_uniqueBuildId, m_object->m_id);
        return;
    }
    }
}

// 0x4b4610
// Another target: no longer counted among the old one's builders.
void TRIBE_Action_Build::setTarget(RGE_Static_Object *target)
{
    if (target != m_target && m_counted != 0) {
        TRIBE_Building_Object *building = getBuilding();
        if (building != NULL)
            building->m_builderCount--;
        m_counted = 0;
    }
    RGE_Action::setTarget(target);
}

// 0x4b4650
// A target gone from the world let go (stopped, 3, unless given up). A
// target with a state (not 0), unless built (0xe0) or going to it (4): in
// state 1 or 2 (or for master 0x26d or class 0x27 with its +0x250 at its
// master's train time or more) built (0xe0); otherwise to it again (4) and
// let go. Then by the state: the move to the target or the place, the
// waits, the building's work at the unit's master's work rate (the task's,
// the world's time step, the owner's attribute 195, held to 1.2 for the
// master 0x114, and a third more for each other builder: 1000 when the
// game builds at once, +0x5d8), and the drop site's builder's next work.
char TRIBE_Action_Build::update()
{
    if (m_targetId != -1 && m_object->m_owner->m_world->getObject(m_targetId) == NULL) {
        setTarget(NULL);
        if (m_state != 2) {
            setState(3);
            return 0;
        }
    }
    if (m_target2Id != -1 && m_object->m_owner->m_world->getObject(m_target2Id) == NULL)
        setTarget2(NULL);
    RGE_Static_Object *target = m_target;
    if (target != NULL && target->m_state != 0 && m_state != 0xe0 && m_state != 4) {
        RGE_Master_Static_Object *master = target->m_master;
        unsigned char targetState = target->m_state;
        if ((master->m_id != 0x26d && master->m_objectClass != 0x27 && targetState > 2)
            || ((master->m_id == 0x26d || master->m_objectClass == 0x27) && targetState > 2
                && (float)static_cast<TRIBE_Master_Combat_Object *>(master)->m_trainTime
                       > static_cast<TRIBE_Building_Object *>(target)->m_buildPoints)) {
            setState(4);
            setTarget(NULL);
        }
        else {
            setState(0xe0);
        }
    }
    switch (m_state) {
    case 0xe0:
        if (m_target != NULL && m_object->m_owner->isComputer() == 0) {
            RGE_Static_Object *building = m_target;
            short master = building->m_master->m_id;
            if ((FUN_004aa9c0(master) || master == 199) && building->m_workerCount == 1) {
                static_cast<RGE_Action_Object *>(m_object)
                    ->startTaskFor(building, building->m_x, building->m_y, building->m_z, 1, -1);
                return 0;
            }
            RGE_Static_Object *next = findNextGatherTarget(building, 4);
            if (next != NULL) {
                static_cast<RGE_Action_Object *>(m_object)->startTaskFor(next, next->m_x, next->m_y, next->m_z, 1, -1);
                return 0;
            }
            setTarget(NULL);
        }
        setState(3);
        return 0;
    case 4:
    case 0xdf:
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 2:
            if (m_state == 0xdf)
                setState(4);
            else
                setState(6);
            return 0;
        case 3:
            setState(3);
            return 0;
        case 4:
        case 5:
            setTarget(NULL);
            setState(0xb);
            return 0;
        }
        return 0;
    case 0xb:
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 2:
        case 3:
        case 5:
            setState(3);
            return 0;
        case 4:
            setTarget(NULL);
            setState(0xb);
            return 0;
        }
        return 0;
    case 6:
        if (static_cast<RGE_Moving_Object *>(m_object)->turnToward(m_target, 0.0f, 0.0f))
            setState(7);
        return 0;
    case 7: {
        RGE_Static_Object *building = m_target;
        if (m_timer < 0.0 && building != NULL && building->m_state == 2
            && (building->m_heldAttribute == 0x10 || building->m_heldAttribute == 0x11)
            && building->m_heldAmount > 0.0f) {
            m_object->clearNumbers();
            m_object->vfunc_83(1);
            building = m_target;
            setTarget(NULL);
            setState(1);
            m_object->interactWith(building, building->m_x, building->m_y, 0.0f);
            return 0;
        }
        float work;
        if (g_game->instant_work != 0) {
            work = 1000.0f;
        }
        else {
            WorldPlayerBase *owner = m_object->m_owner;
            work = static_cast<RGE_Master_Action_Object *>(m_object->m_master)->m_workRate * m_task->m_workValue1 * owner->m_world->m_worldTimeDeltaSeconds;
            float rate = owner->m_attributes[195];
            if (building != NULL && building->m_master->m_id == 0x114)
                rate = rate > 1.2f ? 1.2f : rate;
            if (rate > 0.0f)
                work = work * rate;
            if (building != NULL) {
                float builders = (float)getBuilding()->m_builderCount;
                if (builders > 1.0f)
                    work = ((builders - 1.0f) * 0.33f + 1.0f) / builders * work;
            }
        }
        if ((m_target == NULL || static_cast<TRIBE_Building_Object *>(m_target)->addBuildWork(work))
            && m_target->m_hitPoints > 0.0f) {
            setState(0xe0);
            return 0;
        }
        return 0;
    }
    case 2:
        setState(0xd);
        return 0;
    case 0xde:
        m_timer = m_timer - m_object->m_owner->m_world->m_worldTimeDeltaSeconds;
        if (m_timer <= 0.0f) {
            m_timer = 0.0f;
            setState(7);
            return 0;
        }
        return 0;
    case 1:
        return 1;
    case 0xd:
        m_object->notify(m_object->m_id, m_object->m_id, 0x1f9, 0x25a, 0, 0);
        setState(2);
        return 3;
    }
    return 0;
}

// 0x4b4c50
// An object of another player, or none: to its place (0xb) with the target
// let go; one of the same player's: to it (4) unless already going to it
// or at work on it (4, 6). 1.
int TRIBE_Action_Build::retarget(RGE_Static_Object *target, float x, float y, float z)
{
    if (target == NULL || target->m_owner->m_index != m_object->m_owner->m_index) {
        m_targetX = x;
        m_targetY = y;
        m_targetZ = z;
        setTarget(NULL);
        setState(0xb);
    }
    else if (target != m_target || (m_state != 4 && m_state != 6)) {
        setTarget(target);
        setState(4);
        return 1;
    }
    return 1;
}

// The linker kept one body for this and the saves of the same form
// (0x4a9460, act_entr.cpp's RGE_Action_Enter::save): the action's, then +0x40.
Result TRIBE_Action_Build::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action::save(stream));
    RESULT_CHECK(stream->Write(&m_counted, 4));
    return Result();
}

// Slot 11: given up (2); 1 (the linker's one body of this form, 0x4a6200,
// act_tow.cpp).
int TRIBE_Action_Build::stop()
{
    setState(2);
    return 1;
}
