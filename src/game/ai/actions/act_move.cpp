// act_move.cpp: RGE_Action_Move_To (rgeactions.h). Partly reconstructed:
// the constructors, the destructor, slots 7, 10 and 23 and the range test.

#include "game/ai/actions/rgeactions.h"

#include <math.h>

#include "game/ai/unitaimodule.h"
#include "game/baseworld.h"
#include "game/world/worldplayerbase.h"
#include "masterobject.h"
#include "move_obj.h"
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

// 0x4af4b0
RGE_Action_Move_To::RGE_Action_Move_To(RGE_Static_Object *unit, float x, float y, float z, float range,
                                       RGE_Sprite *sprite)
    : RGE_Action(unit, 1)
{
    m_targetX = x;
    m_targetY = y;
    m_actionType = 1;
    m_targetZ = z;
    m_range = range;
    m_sprite = sprite;
    if (sprite == NULL) {
        RGE_Master_Moving_Object *master = (RGE_Master_Moving_Object *)m_object->m_master;
        m_sprite = master->m_walkingSprite != NULL ? master->m_walkingSprite : master->m_standingSprite;
    }
}

// 0x4af560
RGE_Action_Move_To::RGE_Action_Move_To(RGE_Static_Object *unit, RGE_Static_Object *target, float range,
                                       RGE_Sprite *sprite)
    : RGE_Action(unit, 1)
{
    m_actionType = 1;
    setTarget(target);
    if (target != NULL) {
        m_targetX = target->m_x;
        m_targetY = target->m_y;
        m_targetZ = target->m_z;
    }
    m_range = range;
    m_sprite = sprite;
    if (sprite == NULL) {
        RGE_Master_Moving_Object *master = (RGE_Master_Moving_Object *)m_object->m_master;
        m_sprite = master->m_walkingSprite != NULL ? master->m_walkingSprite : master->m_standingSprite;
    }
}

// 0x4af620
RGE_Action_Move_To::RGE_Action_Move_To(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    if (*result) {
        m_actionType = 1;
        *result = stream->Read(&m_range, 4);
    }
}

// 0x4af720, 0x4af790 (deleting)
// The unit stops moving (the original's line 138 of act_move.cpp).
RGE_Action_Move_To::~RGE_Action_Move_To()
{
    m_object->stopMoving(__FILE__, 138);
}

// 0x4af7c0
// The unit's master changed: its sprite (+0x38), when it is the old
// master's standing, walking or attack sprite, the new master's; else,
// with both tasks, the old task's moving, proceeding or working sprite
// the new task's.
void RGE_Action_Move_To::replaceTaskSprites(RGE_Master_Static_Object *master, RGE_Task *oldTask, RGE_Task *newTask)
{
    RGE_Sprite *sprite = m_sprite;
    if (sprite == NULL)
        return;
    RGE_Master_Static_Object *old = m_object->m_master;
    if (sprite == old->m_standingSprite) {
        m_sprite = master->m_standingSprite;
        return;
    }
    if (sprite == static_cast<RGE_Master_Moving_Object *>(old)->m_walkingSprite) {
        m_sprite = static_cast<RGE_Master_Moving_Object *>(master)->m_walkingSprite;
        return;
    }
    if (sprite == static_cast<RGE_Master_Combat_Object *>(old)->m_attackSprite) {
        m_sprite = static_cast<RGE_Master_Combat_Object *>(master)->m_attackSprite;
        return;
    }
    if (oldTask != NULL && newTask != NULL) {
        if (sprite == oldTask->m_movingSprite) {
            m_sprite = newTask->m_movingSprite;
            return;
        }
        if (sprite == oldTask->m_proceedingSprite) {
            m_sprite = newTask->m_proceedingSprite;
            return;
        }
        if (sprite == oldTask->m_workingSprite)
            m_sprite = newTask->m_workingSprite;
    }
}

// 0x4af860
void RGE_Action_Move_To::onMadeFirst(unsigned char unk)
{
    if (m_object->distance_to(m_target) <= 0.01f)
        setState(1);
    else if (m_object->getSpeed() == 0.0f)
        setState(0xd);
    else
        setState(3);
}

// 0x4af8e0
int RGE_Action_Move_To::isInRange()
{
    if (m_target != NULL) {
        float range = m_range;
        if (!(range * range >= m_object->distance_squared_to(m_target)))
            return 0;
    } else {
        float y = m_targetY;
        RGE_Static_Object *unit = m_object;
        float dx = (float)fabs(m_targetX - unit->m_x);
        float dy = (float)fabs(y - unit->m_y);
        float gapX = dx - unit->m_master->m_radiusX;
        if (gapX < 0.0f)
            gapX = 0.0f;
        float gapY = dy - unit->m_master->m_radiusY;
        if (gapY < 0.0f)
            gapY = 0.0f;
        if (!(m_range * m_range >= gapY * gapY + gapX * gapX))
            return 0;
    }
    return 1;
}

// 0x4af9c0
void RGE_Action_Move_To::setState(unsigned char state)
{
    m_state = state;
    switch (state) {
    case 1:
    case 0xd:
    case 0xe:
        if (m_subActionValue == 0)
            m_object->new_sprite(m_object->m_master->m_standingSprite);
        break;
    case 4:
        m_object->new_sprite(m_sprite);
        update();
        return;
    }
}

// 0x4afa30
// The move's update. A target gone (or dead) ends it: 5 for an
// action under another (+0x3c), else 4 with the unit told (0x1fb). Moving
// (3) asks the unit for a path (a patrol's waypoint and flags from its unit
// AI), arriving (1) and stopping (0xd) tell the unit (0x1fa, 0x1f9) and end
// it (1, 3); while it moves (4) a target that has moved half a tile asks
// for a new path, else the unit steps on (its slot 174: 1 stuck, 2 there).
// (same 0.966: the calls, arguments and stores match in order; the executable
// loads addMove's slot before its arguments and keeps the flags in registers,
// and compares 3.0 with the distance the other way round: layout only.)
char RGE_Action_Move_To::update()
{
    if ((m_target != NULL && m_target->m_state >= 7) ||
        (m_targetId != -1 && m_object->m_owner->m_world->getObject(m_targetId) == NULL)) {
        setTarget(NULL);
        if (m_subActionValue == 1)
            return 5;
        m_object->notify(m_object->m_id, m_object->m_id, 0x1fb, 0x262, m_targetId, 0);
        return 4;
    }
    if (m_target2Id != -1 && m_object->m_owner->m_world->getObject(m_target2Id) == NULL)
        setTarget2(NULL);

    switch (m_state) {
    case 1:
        if (m_subActionValue == 0)
            m_object->notify(m_object->m_id, m_object->m_id, 0x1fa, 0x262, 0, 0);
        return 1;
    case 3: {
        if (isInRange() == 1 && m_object->getUnitAI() != NULL && m_object->getUnitAI()->getOrder() != 0x2c7 &&
            m_object->getUnitAI()->getOrder() != 0x2dd) {
            setState(1);
            return 0;
        }
        if (m_target != NULL) {
            m_targetX = m_target->m_x;
            m_targetY = m_target->m_y;
            m_targetZ = m_target->m_z;
        }
        int patrol = 0;
        int waypoint = -1;
        int linear = 0;
        if (m_object->getUnitAI() != NULL && (m_object->getUnitAI()->getOrder() == 0x2c7 ||
                                              m_object->getUnitAI()->getOrder() == 0x2dd)) {
            patrol = 1;
            if (m_object->getUnitAI()->hasPatrolPath() == 1) {
                waypoint = m_object->getUnitAI()->m_patrolWaypoint;
                linear = m_object->getUnitAI()->isPatrolPathLinear();
                m_object->getUnitAI()->clearPatrolPath();
            } else {
                float dy = m_targetY - m_object->m_y;
                float dx = m_targetX - m_object->m_x;
                linear = !(3.0f > (float)sqrt(dy * dy + dx * dx));
            }
        }
        int patrolling;
        if (m_object->getUnitAI() != NULL && m_object->getUnitAI()->getOrder() == 0x2dd) {
            patrolling = 1;
            waypoint = -1;
        } else {
            patrolling = 0;
        }
        if (static_cast<RGE_Moving_Object *>(m_object)
                ->addMove(m_target != NULL ? m_target->m_id : -1, m_targetX, m_targetY, m_targetZ, m_range, patrol,
                          linear, waypoint, patrolling) == 1) {
            setState(4);
            return 0;
        }
        setState(0xd);
        return 0;
    }
    case 4: {
        float dx, dy;
        if (m_target != NULL &&
            ((dx = m_targetX - m_target->m_x) < -0.5 || dx > 0.5 || (dy = m_targetY - m_target->m_y) < -0.5 ||
             dy > 0.5)) {
            if (m_targetMovedState == 0) {
                m_object->notify(m_object->m_id, m_object->m_id, 0x1fc, 0, 0, 0);
                if (m_object->isMoving() != 0)
                    m_object->updateMovement();
                setState(3);
                return 0;
            }
            if (m_targetMovedState == 1) {
                if (m_object->isMoving() != 0)
                    m_object->updateMovement();
                setState(3);
                return 0;
            }
        }
        int step = m_object->updateMovement();
        if (step == 1) {
            setState(0xd);
            return 0;
        }
        if (step == 2) {
            setState(1);
            return 0;
        }
        break;
    }
    case 0xd:
        if (m_subActionValue == 0)
            m_object->notify(m_object->m_id, m_object->m_id, 0x1f9, 0x262, 0, 0);
        return 3;
    }
    return 0;
}

// The linker kept one body for this and the saves of the same form
// (0x4a9460, act_entr.cpp's RGE_Action_Enter::save): the action's, then +0x40.
Result RGE_Action_Move_To::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action::save(stream));
    RESULT_CHECK(stream->Write(&m_range, 4));
    return Result();
}
