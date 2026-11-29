// tact_obt.cpp: TRIBE_Action_Offboard_Trade (tribeactions.h). Reconstructed
// whole; its slot 10 is the base's body of "0" (0x428c50, folded).

#include "keptoutofline.h"
#include "game/ai/actions/tribeactions.h"

#include "game/ai/actions/act_list.h"
#include "game/ai/actions/rgeactions.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/world/worldplayer.h"
#include "game/world/worldplayerbase.h"
#include "map.h"
#include "masterobject.h"
#include "m_s_obj.h"
#include "obj_list.h"
#include "stat_obj.h"
#include "task.h"
#include "engine/serialize/stream.h"
#include "Decomp/Placeholders.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// 0x4c0310
TRIBE_Action_Offboard_Trade::TRIBE_Action_Offboard_Trade(RGE_Static_Object *unit, RGE_Task *task, float x, float y,
                                                         float z)
    : RGE_Action(unit, 1)
{
    m_targetX = x;
    m_targetY = y;
    m_actionType = 0x83;
    m_task = task;
    m_targetZ = z;
    m_chosenRoute = -1;
}

// 0x4c0500 (deleting)
// The scalar deleting destructor of the compiler's destructor (implicit).
KEPT_OUT_OF_LINE_CALLED(TRIBE_Action_Offboard_Trade::~TRIBE_Action_Offboard_Trade);

// 0x4c03a0
TRIBE_Action_Offboard_Trade::TRIBE_Action_Offboard_Trade(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    if (*result) {
        m_actionType = 0x83;
        *result = stream->Read(&m_chosenRoute, 4);
        if (result->failure)
            return;
        *result = stream->Read(&m_foundRoute, 4);
    }
}

// 0x4c0560
// The unit holds gold (3) or attribute 9; anything else becomes 9, nothing of
// it.
// Made first: to the second target (8), else given up (2). Stopped (3)
// otherwise.
void TRIBE_Action_Offboard_Trade::onMadeFirst(unsigned char first)
{
    short held = m_object->m_heldAttribute;
    if (held != 9 && held != 3) {
        m_object->m_heldAttribute = 9;
        m_object->m_heldAmount = 0.0f;
    }
    if (first) {
        if (m_target2 != NULL)
            setState(8);
        else
            setState(2);
        return;
    }
    setState(3);
}

// 0x4c05c0
// The task's moving sprite, its carrying one while it holds its resource.
RGE_Sprite *TRIBE_Action_Offboard_Trade::getMoveSprite()
{
    RGE_Task *task = m_task;
    if (task->m_resourceIn != -1 && m_object->m_heldAttribute == task->m_resourceIn && (int)m_object->m_heldAmount > 0
        && task->m_carryingSprite != NULL)
        return task->m_carryingSprite;
    return task->m_movingSprite;
}

// 0x4c05f0
// A new place or target: its own of the master's first drop site, there (8)
// unless going there already; anything else, the target let go, to the place
// (0xb) well inside the map, else to its edge (4), where the trip starts. 1.
int TRIBE_Action_Offboard_Trade::offerTarget(RGE_Static_Object *target, float x, float y, float z)
{
    if (target == NULL || target->m_owner != m_object->m_owner
        || target->m_master->m_id != static_cast<RGE_Master_Action_Object *>(m_object->m_master)->m_dropSite[0]) {
        m_targetX = x;
        m_targetY = y;
        m_targetZ = z;
        setTarget(NULL);
        RGE_Map *map = m_object->m_owner->m_world->m_map;
        if (x <= 2.0f || y <= 2.0f || x >= (float)map->m_width - 2.0f || y >= (float)map->m_height - 2.0f) {
            setState(4);
        }
        else {
            setState(0xb);
            return 1;
        }
    }
    else if (target != m_target2 || m_state != 8) {
        setTarget2(target);
        setState(8);
        return 1;
    }
    return 1;
}

// 0x4c06e0
// The action's, then +0x40 and +0x44.
// TODO(decomp): the executable drops the action's result unread: a failed
// write there does not stop the save.
Result TRIBE_Action_Offboard_Trade::save(Stream *stream)
{
    RGE_Action::save(stream);
    RESULT_CHECK(stream->Write(&m_chosenRoute, 4));
    RESULT_CHECK(stream->Write(&m_foundRoute, 4));
    return Result();
}

// 0x4c08f0
// The route chosen (the player's command, 0x748d50); -1 for the player to
// draw one.
void TRIBE_Action_Offboard_Trade::setRoute(int route)
{
    m_chosenRoute = route;
}

// 0x4c0900
// The sub-actions dropped and the state kept, then what it starts. 2: standing,
// the targets and the place let go. 3: the notice 0x202, standing. 4: with no
// route chosen, or at least 1 of attribute 9 held, to the place; else to the
// second target (8). 6: already holding gold, to the second (8); else the
// moving sprite, the route (the chosen one, or one the player draws; none:
// stopped, 3) and its time in the timer (a drawn one's with a tenth more at
// most, random), its place kept, off the map. 8: to its own of the master's
// first drop site, the nearest found when it has none or another: the notice
// 0x203 and given up for none. 0xb: to the place. 100: back from the trip: the
// player is told of the route, at the place again, to the second (8). 0x65: at
// home: the gold given (attribute 3) and nothing held but of 9. A move not
// made: failed (0xd).
void TRIBE_Action_Offboard_Trade::setState(unsigned char state)
{
    m_subActions->removeAll();
    m_state = state;
    RGE_Action *move;
    switch (state) {
    case 2:
        m_object->new_sprite(getIdleSprite());
        setTarget(NULL);
        setTarget2(NULL);
        m_targetX = -1.0f;
        m_targetY = -1.0f;
        m_targetZ = -1.0f;
        return;
    case 3: {
        RGE_Static_Object *unit = m_object;
        unit->notify(unit->m_id, unit->m_id, 0x202, 0x267, 0, 0);
        m_object->new_sprite(getIdleSprite());
        return;
    }
    case 4:
        if (m_chosenRoute >= 0 && (m_object->m_heldAttribute != 9 || m_object->m_heldAmount < 1.0f)) {
            setState(8);
            return;
        }
        move = new RGE_Action_Move_To(m_object, m_targetX, m_targetY, m_targetZ, 0.0f, getMoveSprite());
        break;
    case 6: {
        RGE_Static_Object *unit = m_object;
        if (unit->m_heldAttribute == 3) {
            setState(8);
            return;
        }
        unit->new_sprite(getMoveSprite());
        unit = m_object;
        if (m_chosenRoute < 0) {
            m_foundRoute = static_cast<WorldPlayer *>(unit->m_owner)->pickFreeOffboardRoute(unit);
            if (m_foundRoute < 0) {
                setState(3);
                return;
            }
            m_timer = (float)static_cast<WorldPlayer *>(m_object->m_owner)->getOffboardRouteTime(m_foundRoute);
            m_timer = (float)debug_rand(__FILE__, 214) * m_timer / 32767.0f / 10.0f + m_timer;
        }
        else {
            m_timer = (float)static_cast<WorldPlayer *>(unit->m_owner)->getOffboardRouteTime(m_chosenRoute);
        }
        unit = m_object;
        m_targetX = unit->m_x;
        m_targetY = unit->m_y;
        m_targetZ = unit->m_z;
        unit->takeOffMap();
        return;
    }
    case 8:
        if (m_target2 == NULL
            || m_target2->m_master->m_id
                   != static_cast<RGE_Master_Action_Object *>(m_object->m_master)->m_dropSite[0]) {
            RGE_Static_Object *unit = m_object;
            RGE_Master_Action_Object *master = static_cast<RGE_Master_Action_Object *>(unit->m_master);
            if (master->m_dropSite[0] != -1)
                setTarget2(unit->m_owner->m_objects->findObject(master->m_dropSite[0], master->m_dropSite[1], unit->m_x,
                                                                unit->m_y, 1, 2, unit));
            else
                setTarget2(NULL);
        }
        if (m_target2 == NULL) {
            RGE_Static_Object *unit = m_object;
            unit->notify(unit->m_id, unit->m_id, 0x203, 0x267, 0, 0);
            setState(2);
            return;
        }
        move = new RGE_Action_Move_To(m_object, m_target2, 0.0f, getMoveSprite());
        break;
    case 0xb:
        move = new RGE_Action_Move_To(m_object, m_targetX, m_targetY, m_targetZ, 0.0f, getMoveSprite());
        break;
    case 100:
        if (m_chosenRoute < 0)
            static_cast<WorldPlayer *>(m_object->m_owner)->markOffboardRouteExplored(m_object, m_foundRoute);
        else
            static_cast<WorldPlayer *>(m_object->m_owner)->sellOffboardCargo(m_chosenRoute, m_object);
        m_object->new_location(m_targetX, m_targetY, m_targetZ);
        setState(8);
        return;
    case 0x65: {
        RGE_Static_Object *unit = m_object;
        if (unit->m_heldAttribute == 3) {
            unit->m_owner->setAttribute(3, unit->m_heldAmount, 1);
            m_object->m_heldAmount = 0.0f;
            unit = m_object;
        }
        unit->m_heldAttribute = 9;
        return;
    }
    default:
        return;
    }
    if (move == NULL) {
        setState(0xd);
        return;
    }
    move->setSubActionValue(1);
    m_subActions->addAction(move);
}

// 0x4c0e30
// A new target: none, to the place (0xb). The same while going to it (4, 6,
// 7): nothing. Its own of the master's first drop site: there (8). Anything
// else: the target, and to the place (4). 1. Exact (the
// target's branch first, as tact_rep.cpp's).
int TRIBE_Action_Offboard_Trade::retarget(RGE_Static_Object *target, float x, float y, float z)
{
    if (target != NULL) {
        if (target != m_target || (m_state != 4 && m_state != 6 && m_state != 7)) {
            if (target->m_owner == m_object->m_owner
                && target->m_master->m_id == static_cast<RGE_Master_Action_Object *>(m_object->m_master)->m_dropSite[0]) {
                setTarget2(target);
                setState(8);
                return 1;
            }
            setTarget(target);
            setState(4);
            return 1;
        }
    } else {
        m_targetX = x;
        m_targetY = y;
        m_targetZ = z;
        setTarget(NULL);
        setState(0xb);
    }
    return 1;
}

// The linker kept one body for this and tact_hunt.cpp's
// TRIBE_Action_Hunt::getIdleSprite (0x4bb040).
RGE_Sprite *TRIBE_Action_Offboard_Trade::getIdleSprite()
{
    RGE_Task *task = m_task;
    if (task->m_resourceIn != -1 && task->m_resourceIn == m_object->m_heldAttribute && (int)m_object->m_heldAmount > 0
        && task->m_carryingSprite != NULL)
        return task->m_carryingSprite;
    return m_object->m_master->m_standingSprite;
}

// Slot 10: nothing (the linker's one body of this form, 0x428c50). The
// executable's update does nothing: the states above never move on by it.
char TRIBE_Action_Offboard_Trade::update()
{
    return 0;
}

// Slot 11: given up (2); 1 (the linker's one body of this form, 0x4a6200,
// act_tow.cpp).
int TRIBE_Action_Offboard_Trade::stop()
{
    setState(2);
    return 1;
}
