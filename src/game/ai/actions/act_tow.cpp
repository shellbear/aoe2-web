// act_tow.cpp: RGE_Action_TransportOverWall (rgeactions.h; the file's name
// is provisional). Reconstructed, with the unloading over the wall (0x4a5b40).

#include "keptoutofline.h"
#include "game/ai/actions/rgeactions.h"

#include <math.h>

#include "Decomp/Placeholders.h"
#include "engine/serialize/stream.h"
#include "game/ai/actions/act_list.h"
#include "game/ai/unitaimodule.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/world/worldplayerbase.h"
#include "m_s_obj.h"
#include "map.h"
#include "masterobject.h"
#include "obj_list.h"
#include "stat_obj.h"
#include "task.h"
#include "terrain.h"

// 0x4a5970
RGE_Action_TransportOverWall::RGE_Action_TransportOverWall(RGE_Static_Object *unit, RGE_Task *task, float x, float y,
                                                           float z)
    : RGE_Action(unit, 1)
{
    m_targetX = x;
    m_targetY = y;
    m_actionType = 0xe;
    m_task = task;
    m_targetZ = z;
}

// 0x4a5a70 (deleting)
// The scalar deleting destructor of the compiler's destructor (implicit).
KEPT_OUT_OF_LINE_CALLED(RGE_Action_TransportOverWall::~RGE_Action_TransportOverWall);

// 0x4a5a00
RGE_Action_TransportOverWall::RGE_Action_TransportOverWall(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    m_actionType = 0xe;
}

// 0x4a6200
// Slot 11, asked to stop: given up (2); 1. The linker kept this one body
// for the slots 11 of the same form (RGE_Action_Gather's and
// RGE_Action_Transport's, and TRIBE's Build, Gather, Deliver_Relic,
// Pickup_Relic, Offboard_Trade, Repair, Shepherd, Trade, Unit_Transform).
int RGE_Action_TransportOverWall::stop()
{
    setState(2);
    return 1;
}

// 0x4a5ad0
void RGE_Action_TransportOverWall::unload()
{
    int zone = getTargetZone();
    RGE_Static_Object *unit = m_object;
    if (!unit->unloadCarried(zone)) {
        unit = m_object;
        unit->m_owner->notify(unit->m_id, unit->m_id, 0x207, 0x266, 0, 0);
        return;
    }
    unit = m_object;
    if (unit->m_carried != NULL && unit->m_carried->m_count > 0)
        unit->m_owner->notify(unit->m_id, unit->m_id, 0x206, 0x266, 0, 0);
}

// 0x4a5b40
// What it carries first back in its state before, its target forgotten (each
// one's unit AI). With no wall at the place: unload as ever. Within 1.5 of the
// place past its radii: each object, the first each time, into a place next
// to the point on the wall's other side (the wall's place and the unit's
// heading rounded); with no room there the game is told (notice 0x85: the
// unit's player and number, 2) and the rest stay in.
// The wall's place comes from its slot 147, a moving object's last place: the
// point adds the heading's first and last values to its first and last.
// 0.945 (each rounding of the heading stored as a float before its
// sum, as the executable does, where the x87 sum scored 0.946; the
// distance test in the executable's sense,
// `!(1.5f * 1.5f >= d)`: a distance that is not a number returns, as there;
// the score stays below the bar after two attempts): the calls, their arguments, the tests and
// the stores follow the executable's in order; it keeps its locals in other
// frame slots and registers (layout only).
void RGE_Action_TransportOverWall::unloadOverWall()
{
    RGE_Static_Object *wall = g_game->world->getObjectAt(-1, (int)m_targetX, (int)m_targetY);
    for (int i = 0; i < m_object->m_carried->m_count; i++) {
        RGE_Static_Object *object = m_object->m_carried->m_objects[i];
        if (object->getUnitAI() != NULL) {
            UnitAIModule *ai = object->getUnitAI();
            ai->setState(object->getUnitAI()->m_state);
            object->getUnitAI()->clearTarget();
        }
    }
    RGE_Static_Object *unit = m_object;
    if (wall == NULL || wall->m_master->m_objectClass != 0x1b) {
        unload();
        return;
    }
    float dx = (float)fabs(m_targetX - unit->m_x) - unit->m_master->m_radiusX;
    float dy = (float)fabs(m_targetY - unit->m_y) - unit->m_master->m_radiusY;
    // The executable's maxss (0, the distance): a distance that is not a
    // number stays one (`> 0.0f ? x : 0.0f` would make it 0).
    dx = dx < 0.0f ? 0.0f : dx;
    dy = dy < 0.0f ? 0.0f : dy;
    if (!(1.5f * 1.5f >= dy * dy + dx * dx))
        return;
    Vector3 heading = m_object->getHeading();
    Vector3 place = wall->vfunc_147();
    while (m_object->m_carried->m_count > 0) {
        // Each rounding stored as a float before the sum (lever bn): the
        // sum is a float one, not the x87's.
        float rounded;
        rounded = roundf(heading.x);
        float x = rounded + place.x;
        rounded = roundf(heading.z);
        float y = rounded + place.z;
        unit = m_object;
        RGE_Static_Object *object = unit->m_carried->m_objects[0];
        float putX;
        float putY;
        if (unit->m_master->checkPlacement(unit->m_owner, x, y, NULL, 0, 0, 1, 0, 1, 1, 0, 1)
            || !m_object->findPlaceNear(-1, &putX, &putY, object->m_master, object, x, y,
                                        m_object->m_master->m_radiusX * 1.2f, m_object->m_master->m_radiusY * 1.2f)) {
            g_game->notify(0x85, m_object->m_owner->m_index, m_object->m_id, 2, 0);
            return;
        }
        object->setLocation(x, y, 0.0f);
        object->leaveCarrier();
        object->new_location(putX, putY, m_object->m_z);
    }
}

// 0x4a5e70
// Made first at a place on the map: to it (4). Otherwise given up (2).
void RGE_Action_TransportOverWall::onMadeFirst(unsigned char first)
{
    if (first) {
        if (0.0f > m_targetX || 0.0f > m_targetY) {
            setState(2);
            return;
        }
        setState(4);
        return;
    }
    setState(2);
}

// 0x4a5eb0
// A new place (+0x1c cleared, not as a target's number): to it (0xb), the
// action's sprite the master's walking one, else standing, when it has none.
// 1. RGE_Action_Transport's slot 12 is this body.
int RGE_Action_TransportOverWall::offerTarget(RGE_Static_Object *target, float x, float y, float z)
{
    m_targetX = x;
    m_targetY = y;
    m_target2Id = 0;
    m_targetZ = z;
    setState(0xb);
    if (m_sprite == NULL) {
        RGE_Sprite *sprite = static_cast<RGE_Master_Moving_Object *>(m_object->m_master)->m_walkingSprite;
        if (sprite == NULL)
            sprite = m_object->m_master->m_standingSprite;
        m_sprite = sprite;
    }
    return 1;
}

// 0x4a5f10
int RGE_Action_TransportOverWall::canUnloadHere()
{
    if (m_task != NULL && m_task->m_terrainId == -1)
        return 1;
    RGE_Static_Object *unit = m_object;
    float radiusX = unit->m_master->m_radiusX;
    float radiusY = unit->m_master->m_radiusY;
    RGE_Map *map = unit->m_owner->m_world->m_map;
    int left = (int)(unit->m_x - radiusX - 2.0f);
    int right = (int)(radiusX + unit->m_x + 2.0f);
    if (left < 0)
        left = 0;
    if (right >= map->m_width)
        right = map->m_width - 1;
    int top = (int)(unit->m_y - radiusY - 2.0f);
    int bottom = (int)(radiusY + unit->m_y + 2.0f);
    if (top < 0)
        top = 0;
    if (bottom >= map->m_height)
        bottom = map->m_height - 1;
    int zone = getTargetZone();
    if (m_targetX != -1.0f)
        zone = (unsigned short)m_object->getZone((int)m_targetX, (int)m_targetY);
    for (int y = top; y <= bottom; y++) {
        for (int x = left; x <= right; x++) {
            if (zone == -1) {
                if (getTerrainAt(x, y)->isShore())
                    return 1;
            }
            else if ((unsigned short)m_object->getZone(x, y) == zone) {
                return 1;
            }
        }
    }
    return 0;
}

// 0x4a6060
// The sub-actions dropped and the state kept. 2: standing. 4 and 0xb: a move
// to within 0.3 of the place with the task's moving sprite, or the master's
// walking one without a task. No move: given up.
void RGE_Action_TransportOverWall::setState(unsigned char state)
{
    m_subActions->removeAll();
    m_state = state;
    if (state == 2) {
        m_object->new_sprite(m_object->m_master->m_standingSprite);
        return;
    }
    if (state != 4 && state != 0xb)
        return;
    RGE_Action *action;
    if (m_task == NULL)
        action = new RGE_Action_Move_To(m_object, m_targetX, m_targetY, m_targetZ, 0.3f,
                                        static_cast<RGE_Master_Moving_Object *>(m_object->m_master)->m_walkingSprite);
    else
        action = new RGE_Action_Move_To(m_object, m_targetX, m_targetY, m_targetZ, 0.3f, m_task->m_movingSprite);
    if (action == NULL) {
        setState(2);
        return;
    }
    action->setSubActionValue(1);
    m_subActions->addAction(action);
}

// 0x4a6210
int RGE_Action_TransportOverWall::getTargetZone()
{
    if (m_targetX != -1.0f)
        return (unsigned short)m_object->getZone((int)m_targetX, (int)m_targetY);
    return -1;
}

// 0x4a6240
// 1: done. 2 (given up, waiting): each second, with a wall (class 0x1b) at
// the place and something carried (slot 138), over it. 4: the move over,
// at it (6). 6: carrying: put down or over the wall when it can (slot 24),
// else the AI told (0x207, 700); given up. 0xb: the move over, given up. 0xd:
// the AI told (0x1f9, 0x266), given up; 3.
char RGE_Action_TransportOverWall::update()
{
    switch (m_state) {
    case 1:
        return 1;
    case 2:
        m_timer = m_timer - m_object->m_owner->m_world->m_worldTimeDeltaSeconds;
        if (m_timer <= 0.0f) {
            m_timer = 1.0f;
            RGE_Static_Object *wall = g_game->world->getObjectAt(-1, (int)m_targetX, (int)m_targetY);
            if (wall != NULL && wall->m_master->m_objectClass == 0x1b && m_object != NULL && m_object->getCarriedCount() > 0) {
                unloadOverWall();
                return 0;
            }
        }
        break;
    case 4:
        if ((unsigned char)(m_subActions->update() - 1) < 5) {
            setState(6);
            return 0;
        }
        break;
    case 6:
        if (m_object->m_carried != NULL && m_object->m_carried->m_count > 0) {
            if (canUnloadHere() == 0) {
                RGE_Static_Object *unit = m_object;
                unit->m_owner->notify(unit->m_id, unit->m_id, 0x207, 700, 0, 0);
                setState(2);
                return 0;
            }
            unloadOverWall();
            setState(2);
            return 0;
        }
        setState(2);
        break;
    case 0xb:
        if ((unsigned char)(m_subActions->update() - 1) > 4)
            return 0;
        setState(2);
        break;
    case 0xd: {
        RGE_Static_Object *unit = m_object;
        unit->notify(unit->m_id, unit->m_id, 0x1f9, 0x266, 0, 0);
        setState(2);
        return 3;
    }
    }
    return 0;
}

// 0x4a63e0
// A new place (+0x1c 1): within a quarter of a tile of it, in a zone within
// 2: there, at it (6). Otherwise a place on the map, to it (4) unless the
// target is the unit itself. 1.
// 0.960 (the three float tests in the executable's
// sense, so a distance or place that is not a number goes the way it does
// there): the same calls, tests and stores; the squares are made before the
// zone call in the executable, after it here (layout only).
int RGE_Action_TransportOverWall::retarget(RGE_Static_Object *target, float x, float y, float z)
{
    m_target2Id = 1;
    short zone = m_object->getZone((int)x, (int)y);
    RGE_Static_Object *unit = m_object;
    float dx = (float)fabs(x - unit->m_x);
    float dy = (float)fabs(y - unit->m_y);
    dx = dx - unit->m_master->m_radiusX;
    float offX = 0.0f > dx ? 0.0f : dx;
    dy = dy - unit->m_master->m_radiusY;
    float offY = 0.0f > dy ? 0.0f : dy;
    if (unit->zoneWithinRange((unsigned char)zone, 2.0f) != 1 || !(0.25f >= offY * offY + offX * offX)) {
        if (!(x >= 0.0))
            return 1;
        if (!(y >= 0.0))
            return 1;
        m_targetX = x;
        m_targetY = y;
        m_targetZ = z;
        if (target == m_object)
            return 1;
    }
    else {
        m_targetX = x;
        m_targetY = y;
        m_targetZ = z;
        setState(6);
        return 1;
    }
    setState(4);
    return 1;
}
