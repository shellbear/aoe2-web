// act_tran.cpp: RGE_Action_Transport (rgeactions.h; the file's name is
// provisional). Reconstructed.

#include "game/ai/actions/rgeactions.h"

#include <math.h>

#include "Decomp/Placeholders.h"
#include "engine/serialize/stream.h"
#include "game/ai/actions/act_list.h"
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

// 0x4b1bf0
RGE_Action_Transport::RGE_Action_Transport(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z)
    : RGE_Action(unit, 1)
{
    m_targetX = x;
    m_targetY = y;
    m_actionType = 0xc;
    m_task = task;
    m_targetZ = z;
}

// The compiler's in the executable (0x4a5a70 deleting, folded); written out
// of line for the browser's virtual table.
RGE_Action_Transport::~RGE_Action_Transport()
{
}

// 0x4b1c80
RGE_Action_Transport::RGE_Action_Transport(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    m_actionType = 0xc;
}

// Slot 11: given up (2); 1 (the linker's one body of this form, 0x4a6200,
// act_tow.cpp).
int RGE_Action_Transport::stop()
{
    setState(2);
    return 1;
}

// The linker kept RGE_Action_TransportOverWall's identical bodies for the
// next four (0x4a5ad0, 0x4a5eb0, 0x4a5f10, 0x4a6210; act_tow.cpp).
void RGE_Action_Transport::unload()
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

int RGE_Action_Transport::offerTarget(RGE_Static_Object *target, float x, float y, float z)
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

int RGE_Action_Transport::canUnloadHere()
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

int RGE_Action_Transport::getTargetZone()
{
    if (m_targetX != -1.0f)
        return (unsigned short)m_object->getZone((int)m_targetX, (int)m_targetY);
    return -1;
}

// 0x4b1cf0
// Made first at a place on the map: to it (0xb). Otherwise given up (2).
void RGE_Action_Transport::onMadeFirst(unsigned char first)
{
    if (first) {
        if (0.0f > m_targetX || 0.0f > m_targetY) {
            setState(2);
            return;
        }
        setState(0xb);
        return;
    }
    setState(2);
}

// 0x4b1d30
// The sub-actions dropped and the state kept. 2: standing. 4 and 0xb: the
// place moved to the last point it can stand on on the way there, when its
// terrain has a map of regions; a move to within 0.3 of the place with the
// task's moving sprite, or the master's walking one without a task. No move:
// given up.
// 0.993 (the state's tests as the executable's
// switch, lever an, and the regions of the game's world, read through
// g_game as the executable does, not through the object's owner).
void RGE_Action_Transport::setState(unsigned char state)
{
    m_subActions->removeAll();
    m_state = state;
    switch (state) {
    case 2:
        m_object->new_sprite(m_object->m_master->m_standingSprite);
        return;
    case 4:
    case 0xb:
        break;
    default:
        return;
    }
    TerrainRegionMap *regions = g_game->world.get()->m_regionMaps->findFor(m_object->m_master);
    float x = m_targetX;
    float y = m_targetY;
    if (regions != NULL && regions->lastStandablePoint(m_object->m_x, m_object->m_y, x, y, &x, &y)) {
        m_targetX = x;
        m_targetY = y;
    }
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

// 0x4b1f40
// 1: done. 4: the move over, at it (6). 6: no land of the place's zone within
// 2: the AI told (0x207, 0x266), given up. Carrying: put down when it can
// (slot 24), given up; else a place that isn't water: told, given up. 0xb: the
// move over, given up. 0xd: the AI told (0x1f9, 0x266), given up; 3.
// 0.913: the same calls, tests and stores; the compiler places the blocks
// and keeps `this` in another register (layout only).
char RGE_Action_Transport::update()
{
    switch (m_state) {
    case 1:
        return 1;
    default:
        return 0;
    case 4:
        if ((unsigned char)(m_subActions->update() - 1) > 4)
            return 0;
        setState(6);
        return 0;
    case 6: {
        int zone = getTargetZone();
        if (zone != -1 && m_object->zoneWithinRange((unsigned char)zone, 2.0f) == 0)
            goto failed;
        if (m_object->m_carried != NULL && m_object->m_carried->m_count > 0) {
            if (canUnloadHere() != 0) {
                unload();
                setState(2);
                return 0;
            }
            if (m_targetX == -1.0f)
                goto failed;
            if (!getTerrainAt(m_targetX, m_targetY)->isWater()) {
failed:
                RGE_Static_Object *unit = m_object;
                unit->m_owner->notify(unit->m_id, unit->m_id, 0x207, 0x266, 0, 0);
                setState(2);
                return 0;
            }
        }
        break;
    }
    case 0xb:
        if ((unsigned char)(m_subActions->update() - 1) > 4)
            return 0;
        break;
    case 0xd: {
        RGE_Static_Object *unit = m_object;
        unit->notify(unit->m_id, unit->m_id, 0x1f9, 0x266, 0, 0);
        setState(2);
        return 3;
    }
    }
    setState(2);
    return 0;
}

// 0x4b20b0
// A new place (+0x1c 1): within 2 of it, in a zone within 2: there, at it (6).
// Otherwise a place on the map: to it (0xb), or to it then at it (4) when the
// target is the unit itself. 1.
int RGE_Action_Transport::retarget(RGE_Static_Object *target, float x, float y, float z)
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
    if (unit->zoneWithinRange((unsigned char)zone, 2.0f) == 1 && offY * offY + offX * offX <= 4.0f) {
        m_targetX = x;
        m_targetY = y;
        m_targetZ = z;
        setState(6);
        return 1;
    }
    if (x >= 0.0 && y >= 0.0) {
        m_targetX = x;
        m_targetY = y;
        m_targetZ = z;
        if (target != m_object) {
            setState(0xb);
            return 1;
        }
        // Moving there (4; push 4 at 0x4b21f8), not at it (6):
        // with 6 a ship the AI sent to unload far away put its units down
        // where it stood (w-islands-small-1v3hard-sync1's first drift, turn
        // 20478).
        setState(4);
    }
    return 1;
}
