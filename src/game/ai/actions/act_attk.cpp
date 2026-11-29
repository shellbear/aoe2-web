// act_attk.cpp: RGE_Action_Attack (rgeactions.h; the file's name is
// provisional). Reconstructed but for the save (slot 5, deferred).

#include "game/ai/actions/rgeactions.h"

#include <float.h>
#include <math.h>

#include "aspritelist.h"
#include "comb_obj.h"
#include "engine/render/sprite.h"
#include "game/ai/actions/act_list.h"
#include "game/ai/unitaimodule.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/world/worldplayerbase.h"
#include "group.h"
#include "m_s_obj.h"
#include "masterobject.h"
#include "move_obj.h"
#include "stat_obj.h"
#include "t_b_obj.h"
#include "t_c_obj.h"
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

// 0x4a6520
RGE_Action_Attack::RGE_Action_Attack(RGE_Static_Object *unit, float x, float y, float z, RGE_Sprite *moveSprite,
                                     RGE_Sprite *attackSprite, RGE_Sprite *standSprite, float range, float minRange,
                                     short missileId, short frameDelay)
    : RGE_Action(unit, 1)
{
    m_actionType = 9;
    m_targetX = x;
    m_targetY = y;
    m_targetZ = z;
    m_lastTargetX = -1.0f;
    m_lastTargetY = -1.0f;
    m_lastTargetZ = -1.0f;
    m_moveSprite = moveSprite;
    m_attackSprite = attackSprite;
    m_standSprite = standSprite;
    m_range = range;
    m_minRange = minRange;
    m_missileId = missileId;
    m_frameDelay = frameDelay;
    m_needToAttack = 0;
    m_wasSameOwner = 0;
    m_indirectFire = 2;
    if (m_moveSprite == NULL) {
        RGE_Master_Moving_Object *master = (RGE_Master_Moving_Object *)m_object->m_master;
        m_moveSprite = master->m_runningSprite != NULL ? master->m_runningSprite : master->m_walkingSprite;
    }
    if (m_attackSprite == NULL)
        m_attackSprite = ((RGE_Master_Combat_Object *)m_object->m_master)->m_attackSprite;
    if (m_standSprite == NULL)
        m_standSprite = m_object->m_master->m_standingSprite;
    if (m_range == 0.0f)
        m_range = ((RGE_Master_Combat_Object *)m_object->m_master)->m_maxRange;
}

// 0x4a6660
// The target is not tested for NULL before its master is read (only units
// without a blast get here with none).
RGE_Action_Attack::RGE_Action_Attack(RGE_Static_Object *unit, RGE_Static_Object *target, RGE_Sprite *moveSprite,
                                     RGE_Sprite *attackSprite, RGE_Sprite *standSprite, float range, float minRange,
                                     short missileId, short frameDelay)
    : RGE_Action(unit, 1)
{
    m_actionType = 9;
    if (((RGE_Master_Combat_Object *)m_object->m_master)->m_blastWidth > 0.0f && target->m_master->m_masterType == 80
        && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
        target = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding;
    setTarget(target);
    if (target != NULL) {
        m_lastTargetX = target->m_x;
        m_lastTargetY = target->m_y;
        m_lastTargetZ = target->m_z;
    }
    else {
        m_lastTargetX = -1.0f;
        m_lastTargetY = -1.0f;
        m_lastTargetZ = -1.0f;
    }
    m_targetX = -1.0f;
    m_targetY = -1.0f;
    m_targetZ = -1.0f;
    m_moveSprite = moveSprite;
    m_attackSprite = attackSprite;
    m_standSprite = standSprite;
    m_range = range;
    m_minRange = minRange;
    m_missileId = missileId;
    m_frameDelay = frameDelay;
    m_needToAttack = 0;
    m_indirectFire = 0;
    if (target != NULL && target->m_owner == unit->m_owner)
        m_wasSameOwner = 1;
    else
        m_wasSameOwner = 0;
    if (m_moveSprite == NULL) {
        RGE_Master_Moving_Object *master = (RGE_Master_Moving_Object *)m_object->m_master;
        m_moveSprite = master->m_runningSprite != NULL ? master->m_runningSprite : master->m_walkingSprite;
    }
    if (m_attackSprite == NULL)
        m_attackSprite = ((RGE_Master_Combat_Object *)m_object->m_master)->m_attackSprite;
    if (m_standSprite == NULL)
        m_standSprite = m_object->m_master->m_standingSprite;
    if (m_range == 0.0f)
        m_range = ((RGE_Master_Combat_Object *)m_object->m_master)->m_maxRange;
}

// 0x4a6800
// The action's read is not looked at: the first read replaces its result.
RGE_Action_Attack::RGE_Action_Attack(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    m_actionType = 9;
    *result = stream->Read(&m_range, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_minRange, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_missileId, 2);
    if (result->failure)
        return;
    *result = stream->Read(&m_frameDelay, 2);
    if (result->failure)
        return;
    *result = stream->Read(&m_needToAttack, 1);
    if (result->failure)
        return;
    *result = stream->Read(&m_wasSameOwner, 1);
    if (result->failure)
        return;
    *result = stream->Read(&m_indirectFire, 1);
    if (result->failure)
        return;
    short number;
    *result = stream->Read(&number, 2);
    if (result->failure)
        return;
    m_moveSprite = m_object->getWorldSprite(number);
    *result = stream->Read(&number, 2);
    if (result->failure)
        return;
    m_attackSprite = m_object->getWorldSprite(number);
    *result = stream->Read(&number, 2);
    if (result->failure)
        return;
    m_standSprite = m_object->getWorldSprite(number);
    if (g_readVersion >= 9.02f) {
        *result = stream->Read(&m_lastTargetX, 4);
        if (result->failure)
            return;
        *result = stream->Read(&m_lastTargetY, 4);
        if (result->failure)
            return;
        *result = stream->Read(&m_lastTargetZ, 4);
    }
}

// 0x4a6c40, 0x4a6c90 (deleting)
RGE_Action_Attack::~RGE_Action_Attack()
{
}

// 0x4a6cc0
// The sprites it holds that were its unit's old master's (or the old task's)
// become the new master's (or the new task's).
void RGE_Action_Attack::replaceTaskSprites(RGE_Master_Static_Object *master, RGE_Task *oldTask, RGE_Task *newTask)
{
    RGE_Sprite *sprite = m_moveSprite;
    if (sprite != NULL) {
        if (oldTask != NULL && newTask != NULL && sprite == oldTask->m_movingSprite)
            m_moveSprite = newTask->m_movingSprite;
        else if (sprite == ((RGE_Master_Moving_Object *)m_object->m_master)->m_walkingSprite)
            m_moveSprite = ((RGE_Master_Moving_Object *)master)->m_walkingSprite;
    }
    sprite = m_attackSprite;
    if (sprite != NULL) {
        if (oldTask != NULL && newTask != NULL && sprite == oldTask->m_proceedingSprite)
            m_attackSprite = newTask->m_proceedingSprite;
        else if (oldTask != NULL && newTask != NULL && sprite == oldTask->m_workingSprite)
            m_attackSprite = newTask->m_workingSprite;
        else if (sprite == ((RGE_Master_Combat_Object *)m_object->m_master)->m_attackSprite)
            m_attackSprite = ((RGE_Master_Combat_Object *)master)->m_attackSprite;
    }
    sprite = m_standSprite;
    if (sprite != NULL) {
        if (oldTask != NULL && newTask != NULL) {
            if (sprite == oldTask->m_proceedingSprite) {
                m_standSprite = newTask->m_proceedingSprite;
                return;
            }
            if (sprite == oldTask->m_workingSprite) {
                m_standSprite = newTask->m_workingSprite;
                return;
            }
        }
        if (sprite == m_object->m_master->m_standingSprite)
            m_standSprite = master->m_standingSprite;
    }
}

// 0x4a6d90
void RGE_Action_Attack::attackNow()
{
    RGE_Combat_Object *unit = static_cast<RGE_Combat_Object *>(m_object);
    if (m_target != NULL) {
        unit->launchAttackOnObject(m_target, unit);
        m_needToAttack = 0;
        return;
    }
    unit->launchAttackAtPlace(m_targetX, m_targetY, m_targetZ, unit);
    m_needToAttack = 0;
}

// 0x4a6de0
// Made the first action: failed (0xd) for a unit without a unit AI or
// carried; the combat object's count at +0x18c cleared when asked; then
// to the target (4) when the unit moves and its AI may follow it, else to
// the attack (6) when it can be made or the target is in range, failed
// otherwise.
void RGE_Action_Attack::onMadeFirst(unsigned char first)
{
    if (m_object->getUnitAI() == NULL || m_object->m_carrier != NULL) {
        setState(0xd);
        return;
    }
    if (first)
        static_cast<RGE_Combat_Object *>(m_object)->m_attackCount = 0;
    int status = -1;
    int result = checkRange(&status);
    if (result == 2)
        setState(0xd);
    if (m_object->getSpeed() != 0.0f && m_object->getUnitAI()->canPursue(m_targetId) != 0) {
        setState(4);
        return;
    }
    if (result == 0) {
        if (status == 1)
            setState(6);
        else
            setState(0xd);
        return;
    }
    setState(6);
}

// 0x4a6ed0
int RGE_Action_Attack::checkRange(int *status)
{
    float distance = FLT_MAX;
    if (m_target != NULL)
        distance = m_object->distance_to(m_target);
    if (m_object->getMaxRange() <= 0.1f)
        distance -= 0.5f;
    BUnitGroup *group = m_object->m_owner->m_world->getUnitGroup(m_object->m_unitGroupId);
    if (group != NULL && group->m_isInFormation == 1 && m_target != NULL
        && group->canUnitGoForTarget(m_object->m_id, m_target->m_id) == 0
        && (distance > m_range || (m_minRange > distance && m_minRange > 0.1f)))
        return 2;
    RGE_Static_Object *target = m_target;
    if (target == NULL) {
        float x = m_targetX;
        float y;
        float z;
        if (x != -1.0f) {
            y = m_targetY;
            z = m_targetZ;
        }
        else {
            x = m_lastTargetX;
            if (x == -1.0f) {
                setState(0xd);
                return 0;
            }
            y = m_lastTargetY;
            z = m_lastTargetZ;
        }
        distance = m_object->distance_to_place(x, y, z);
        if (m_minRange > distance) {
            *status = 0;
            if (m_subActionValue == 0)
                m_object->notify(m_object->m_id, m_object->m_id, 0x1fe, -1, -1, -1);
            if (m_object->getSpeed() != 0.0f && m_object->getUnitAI()->canPursue(m_targetId) != 0)
                return 0;
            setState(0xd);
            return 0;
        }
        float reach = m_range;
        if (m_object->getMaxRange() <= 0.1f)
            reach += 0.5f;
        if (!(distance > reach))
            goto inRange;
        *status = 2;
        if (m_subActionValue == 0)
            m_object->notify(m_object->m_id, m_object->m_id, 0x1fd, 0, 0, 0);
        if (m_object->getSpeed() != 0.0f && m_object->getUnitAI()->canPursue(m_targetId) != 0) {
            setState(4);
            return 0;
        }
        setState(0xd);
        return 0;
    }
    if (target->m_owner->m_index > 0) {
        unsigned char visible = target->get_visible(m_object->m_owner);
        if (visible == 0 || (visible == 0x80 && m_target->m_master->m_fogVisibility == 0)) {
            if (m_object->getUnitAI()->m_state == 0 && m_object->getSpeed() > 0.0f
                && m_object->getUnitAI()->canPursue(m_targetId) == 1) {
                setState(5);
                return 0;
            }
            setState(0xd);
            return 0;
        }
    }
    target = m_target;
    float moved;
    if ((target->m_x == m_targetX && target->m_y == m_targetY && target->m_z == m_targetZ)
        || (!((moved = target->m_x - m_targetX) > 0.5f) && !(-0.5f > moved)
            && !((moved = target->m_y - m_targetY) > 0.5f) && !(-0.5f > moved)
            && !((moved = target->m_z - m_targetZ) > 0.5f) && !(-0.5f > moved)))
        goto inRange;
    distance = m_object->distance_to(target);
    if (m_minRange > distance) {
        *status = 0;
        if (m_subActionValue == 0)
            m_object->notify(m_object->m_id, m_object->m_id, 0x1fe, -1, -1, -1);
        if (m_object->getSpeed() != 0.0f && m_object->getUnitAI()->canPursue(m_targetId) != 0)
            return 0;
        setState(0xd);
        return 0;
    }
    {
        float reach = m_range;
        if (m_object->getMaxRange() <= 0.1f)
            reach += 0.5f;
        // An object of class 0x27 has two more parts (its slot 190); the
        // nearest of the three counts.
        if (m_target->m_master->m_objectClass == 0x27) {
            for (int i = 0; i < 2; i++) {
                RGE_Static_Object *part = g_game->world.get()->getObject(m_target->getAnnexId(i));
                if (part != NULL) {
                    float partDistance = m_object->distance_to(part);
                    distance = partDistance < distance ? partDistance : distance;
                }
            }
        }
        if (distance > reach) {
            *status = 2;
            if (m_subActionValue == 0)
                m_object->notify(m_object->m_id, m_object->m_id, 0x1fd, 0, 0, 0);
            if (m_object->getUnitAI()->m_state == 1) {
                float dx = m_target->m_x - m_object->getUnitAI()->m_stateX;
                float dy = m_target->m_y - m_object->getUnitAI()->m_stateY;
                if ((float)sqrt(dy * dy + dx * dx) >= m_object->getMaxRange() + 5.0f) {
                    setState(0xd);
                    return 0;
                }
            }
            if (m_object->getSpeed() != 0.0f && m_object->getUnitAI()->canPursue(m_targetId) != 0) {
                setState(4);
                return 0;
            }
            setState(0xd);
            return 0;
        }
        m_targetX = m_target->m_x;
        m_targetY = m_target->m_y;
        m_targetZ = m_target->m_z;
    }
inRange:
    *status = 1;
    if (static_cast<RGE_Moving_Object *>(m_object)->turnToward(m_target, m_targetX, m_targetY)
        && m_object->isReadyToAttack())
        return 1;
    return 0;
}

// 0x4a74b0
// The action's, then the ranges, the missile, the frame delay, three
// flags, the three sprites by their numbers (-1 for none) and the target's
// last place.
Result RGE_Action_Attack::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action::save(stream));
    RESULT_CHECK(stream->Write(&m_range, 4));
    RESULT_CHECK(stream->Write(&m_minRange, 4));
    RESULT_CHECK(stream->Write(&m_missileId, 2));
    RESULT_CHECK(stream->Write(&m_frameDelay, 2));
    RESULT_CHECK(stream->Write(&m_needToAttack, 1));
    RESULT_CHECK(stream->Write(&m_wasSameOwner, 1));
    RESULT_CHECK(stream->Write(&m_indirectFire, 1));
    short id;
    if (m_moveSprite == NULL)
        id = -1;
    else
        id = m_moveSprite->m_id;
    RESULT_CHECK(stream->Write(&id, 2));
    if (m_attackSprite == NULL)
        id = -1;
    else
        id = m_attackSprite->m_id;
    RESULT_CHECK(stream->Write(&id, 2));
    if (m_standSprite == NULL)
        id = -1;
    else
        id = m_standSprite->m_id;
    RESULT_CHECK(stream->Write(&id, 2));
    RESULT_CHECK(stream->Write(&m_lastTargetX, 4));
    RESULT_CHECK(stream->Write(&m_lastTargetY, 4));
    RESULT_CHECK(stream->Write(&m_lastTargetZ, 4));
    return Result("", 0);
}

// 0x4a79e0
// 1, 0xd, 0xe: standing; 2: no indirect fire; 4, 5, 0xb: a move to the
// target (4), its last place within range (5) or at it (0xb), else to the
// place, else done; 6: done without a target or place, else the attack
// (7) when it can be made (the reload time reset), failed (0xd) when its
// group does not let it, else the attack (no missile) or standing sprite;
// 7: the attack sprite, the attack to be made.
void RGE_Action_Attack::setState(unsigned char state)
{
    m_subActions->removeAll();
    m_state = state;
    switch (state) {
    case 1:
    case 0xd:
    case 0xe:
        m_object->new_sprite(m_standSprite);
        return;
    case 2:
        m_indirectFire = 0;
        return;
    case 4:
    case 5:
    case 0xb: {
        if (m_indirectFire == 2)
            m_indirectFire = 1;
        RGE_Action_Move_To *move;
        if (state == 5)
            move = new RGE_Action_Move_To(m_object, m_lastTargetX, m_lastTargetY, m_lastTargetZ, m_range,
                                          m_moveSprite);
        else if (state == 0xb)
            move = new RGE_Action_Move_To(m_object, m_lastTargetX, m_lastTargetY, m_lastTargetZ, 0.0f,
                                          m_moveSprite);
        else if (m_target != NULL)
            move = new RGE_Action_Move_To(m_object, m_target, m_range, m_moveSprite);
        else if (m_targetX != -1.0f)
            move = new RGE_Action_Move_To(m_object, m_targetX, m_targetY, m_targetZ, m_range, m_moveSprite);
        else if (m_lastTargetX != -1.0f)
            move = new RGE_Action_Move_To(m_object, m_lastTargetX, m_lastTargetY, m_lastTargetZ, m_range,
                                          m_moveSprite);
        else
            move = NULL;
        if (move != NULL) {
            move->setSubActionValue(1);
            move->m_targetMovedState = m_targetMovedState;
            m_subActions->addAction(move);
            m_timer = 0.0f;
            return;
        }
        if (m_subActionValue == 0)
            m_object->notify(m_object->m_id, m_object->m_id, 0x1f9, 600, 0, 0);
        setState(1);
        return;
    }
    case 6: {
        if (m_target == NULL && m_targetX == -1.0f) {
            if (m_subActionValue == 0)
                m_object->notify(m_object->m_id, m_object->m_id, 0x1fa, 600, 0, 0);
            setState(1);
            return;
        }
        if (m_indirectFire != 0 && m_target != NULL)
            m_indirectFire = 0;
        int status;
        int result = checkRange(&status);
        if (result == 1) {
            static_cast<RGE_Combat_Object *>(m_object)->resetReloadTime();
            setState(7);
            return;
        }
        if (result == 2) {
            setState(0xd);
            return;
        }
        if (m_missileId == -1)
            m_object->new_sprite(m_attackSprite);
        else
            m_object->new_sprite(m_standSprite);
        return;
    }
    case 7:
        m_object->new_sprite(m_attackSprite);
        m_needToAttack = 1;
        return;
    }
}

// 0x4a7d50
// A new target clears the combat object's count at +0x18c.
void RGE_Action_Attack::setTarget(RGE_Static_Object *target)
{
    if (target != m_target)
        static_cast<RGE_Combat_Object *>(m_object)->m_attackCount = 0;
    RGE_Action::setTarget(target);
}

// 0x4a7d80
// Slot 11: stopping it: state 1 (done). One body with the unpacking's.
int RGE_Action_Attack::stop()
{
    setState(1);
    return 1;
}

// 0x4a7d90
// Its update: the time on; targets gone from the world let go. A target
// still alive (or a fish 0xf below state 6 for the masters 0x24c and
// 0x2a) that moved: its place kept, and the unit follows it (4) when it
// is seen while waiting at its last place (5, 0xb); not seen while going
// to it, the unit goes to its last place (5) for a player with an order
// (failed, 0xd, otherwise). A target that died (or is gone): forgotten
// (the unit AI's too, but for Gaia's target of a class 4 unit), then for a
// human player's moving unit not held by its AI or group, to its last
// place (5); done otherwise. A target that turned allied, or carried, ends
// the attack (with a notice 0x1fb, 600). Then by the state.
char RGE_Action_Attack::update()
{
    m_timer = m_object->m_owner->m_world->m_worldTimeDeltaSeconds + m_timer;
    if (m_target != NULL && m_targetId == -1)
        m_target = NULL;
    if (m_target2 != NULL && m_target2Id == -1)
        m_target2 = NULL;
    BUnitGroup *group = m_object->m_owner->m_world->getUnitGroup(m_object->m_unitGroupId);
    RGE_Static_Object *target;
    if (m_targetId != -1) {
        if (m_target != NULL) {
            if (m_object->m_owner->m_world->getObject(m_targetId) != NULL) {
                target = m_target;
                if (target == NULL || target->m_state < 3
                    || (target->m_master->m_objectClass == 0xf
                        && (m_object->m_master->m_id == 0x24c || m_object->m_master->m_id == 0x2a)
                        && target->m_state <= 5)) {
                    if (target->m_x == m_lastTargetX && target->m_y == m_lastTargetY)
                        goto targetKept;
                    m_lastTargetX = target->m_x;
                    m_lastTargetY = target->m_y;
                    m_lastTargetZ = target->m_z;
                    unsigned char visible = target->get_visible(m_object->m_owner);
                    if (visible == 0xf || (visible == 0x80 && m_target->m_master->m_fogVisibility != 0)) {
                        if (m_state == 5 || m_state == 0xb) {
                            setState(4);
                            return 0;
                        }
                        goto targetKept;
                    }
                    if (m_state != 4 && m_state != 5)
                        goto targetKept;
                    if (m_object->m_owner->m_index == 0)
                        goto failed;
                    if (m_object->getUnitAI() != NULL && m_object->getUnitAI()->getOrder() == -1)
                        goto failed;
                    if (m_state == 5)
                        goto targetKept;
                    setState(5);
                    return 0;
                }
            }
            if (m_target != NULL && m_object->m_owner->m_world->getObject(m_targetId) == NULL)
                setTarget(NULL);
        }
        if (m_object->getUnitAI() != NULL
            && (m_target == NULL || m_target->m_owner->m_index != 0 || m_object->m_master->m_objectClass != 4))
            m_object->getUnitAI()->clearTarget();
        setTarget(NULL);
        m_targetX = -1.0f;
        m_targetY = -1.0f;
        m_targetZ = -1.0f;
        WorldPlayerBase *owner = m_object->m_owner;
        if (owner->m_index != 0 && owner->isComputer() == 0
            && (m_object->getUnitAI() == NULL || m_object->getUnitAI()->getOrder() != -1)
            && m_object->getUnitAI()->m_state == 0 && m_object->getSpeed() > 0.0f
            && m_object->m_master->m_objectClass != 4 && (group == NULL || group->m_isInFormation == 0)) {
            setState(5);
            return 5;
        }
        if (m_subActionValue == 0)
            m_object->notify(m_object->m_id, m_object->m_id, 0x1fa, 600, 0, 0);
        setState(1);
        return 5;
    }
targetKept:
    if (m_target2Id != -1 && m_object->m_owner->m_world->getObject(m_target2Id) == NULL)
        setTarget2(NULL);
    target = m_target;
    if (target != NULL && m_object->m_owner->m_index != 0
        && ((m_wasSameOwner == 0 && target->m_master->m_objectClass == 0x3a) || target->m_master->m_objectClass != 0x3a)
        && m_object->m_owner->isAlly(WorldPlayerIndexIncludingGaia(target->m_owner->m_index))) {
        setState(1);
        if (m_subActionValue == 0) {
            m_object->notify(m_object->m_id, m_object->m_id, 0x1fb, 600, m_targetId, 0);
            return 1;
        }
        return 1;
    }
    if (m_target != NULL && m_target->m_carrier != NULL) {
        WorldPlayerBase *owner = m_object->m_owner;
        if (owner->m_index != 0 && owner->isComputer() == 0
            && (m_object->getUnitAI() == NULL || m_object->getUnitAI()->getOrder() != -1)) {
            setTarget(NULL);
            m_targetX = -1.0f;
            m_targetY = -1.0f;
            m_targetZ = -1.0f;
            if (m_object->getUnitAI() != NULL)
                m_object->getUnitAI()->clearTarget();
            setState(5);
            return 0;
        }
        setState(1);
        goto targetLost;
    }
    switch (m_state) {
    case 1:
        return 1;
    case 2:
        if (m_object->m_spriteList->hasLooped(m_object->m_sprite) != 1)
            return 0;
        setTarget(NULL);
        if (m_subActionValue == 0)
            m_object->notify(m_object->m_id, m_object->m_id, 0x1fa, 600, 0, 0);
        setState(1);
        if (m_subActionValue == 1)
            return 5;
        return 2;
    case 4:
    case 5:
    case 0xb:
        switch ((unsigned char)m_subActions->update()) {
        case 0:
            if (m_target == NULL)
                return 0;
            if (!((float)fabs(m_range) > 1e-07f))
                return 0;
            {
                float range = m_range;
                if (!(range * range >= m_object->distance_squared_to(m_target)))
                    return 0;
            }
            setState(6);
            return 0;
        case 1:
        case 2: {
            if (m_state != 5 && m_state != 0xb) {
                setState(6);
                return 0;
            }
            if (m_target == NULL) {
                if (m_subActionValue == 0)
                    m_object->notify(m_object->m_id, m_object->m_id, 0x1fa, 600, 0, 0);
                setState(1);
                return 1;
            }
            unsigned char visible = m_target->get_visible(m_object->m_owner);
            if (visible != 0 && (visible != 0x80 || m_target->m_master->m_fogVisibility != 0)) {
                setState(6);
                return 0;
            }
            if (m_state == 5 && m_object->m_owner->m_index != 0 && !(1.0f > m_range)
                && m_object->m_owner->isComputer() == 0) {
                setState(0xb);
                return 0;
            }
            goto failed;
        }
        case 3:
            goto stopped;
        case 4:
            setState(0xe);
            goto targetLost;
        }
        return 0;
    case 6: {
        int status;
        int result = checkRange(&status);
        if (result == 2) {
            setState(0xd);
            return 0;
        }
        if (result != 1)
            return 0;
        if (m_target != NULL && m_object->m_master->m_masterType == 0x46 && m_object->getUnitAI()->m_isAutoAttack
            && !static_cast<TRIBE_Combat_Object *>(m_object)->blastSparesAllies(m_target)) {
            m_object->notify(m_object->m_id, m_object->m_id, 0x1fa, 600, 0, 0);
            setState(1);
            return 0;
        }
        static_cast<RGE_Combat_Object *>(m_object)->resetReloadTime();
        setState(7);
        return 0;
    }
    case 7: {
        if (m_needToAttack == 0 && m_object->isReadyToAttack() == 1) {
            if (m_target == NULL && m_indirectFire == 0) {
                setState(2);
                return 0;
            }
            static_cast<RGE_Combat_Object *>(m_object)->resetReloadTime();
            setState(6);
            if (m_state == 0xd || m_state == 4 || m_state == 5)
                return 0;
            setState(7);
        }
        RGE_Static_Object *unit = m_object;
        if (m_needToAttack == 0) {
            if (unit->m_spriteList->hasLooped(unit->m_sprite) != 1 && (m_object->m_sprite->m_sequenceType & 1))
                return 0;
            if (m_target != NULL || m_indirectFire != 0) {
                setState(6);
                return 0;
            }
            setState(2);
            return 0;
        }
        if (unit->m_master->m_objectClass == 0x33 && unit->m_owner->isComputer()) {
            attackNow();
            return 1;
        }
        unit = m_object;
        unsigned short frame;
        if (static_cast<RGE_Master_Combat_Object *>(unit->m_master)->m_projectileId == -1) {
            if (unit->m_master->m_id == 0x1b8)
                goto attack;
            frame = (unsigned short)(int)((float)unit->m_sprite->m_frameCount * 0.5f);
        }
        else {
            frame = m_frameDelay;
        }
        if (frame != 0 && !unit->m_spriteList->passedFrame(unit->m_sprite, frame))
            return 0;
    attack:
        attackNow();
        return 0;
    }
    case 0xd:
        m_object->notify(m_object->m_id, m_object->m_id, 0x1f9, 600, 0, 0);
        return 3;
    }
    return 0;

targetLost:
    if (m_subActionValue == 0)
        m_object->notify(m_object->m_id, m_object->m_id, 0x1fb, 600, m_targetId, 0);
    return 4;

failed:
    setTarget(NULL);
stopped:
    setState(0xd);
    if (m_subActionValue == 0)
        m_object->notify(m_object->m_id, m_object->m_id, 0x1f9, 600, 0, 0);
    return 3;
}

// 0x4a8650
// Told of a target (an annex's head building for a unit with a blast):
// already attacking it, 1; taken when the unit moves and its AI may follow
// it, or when it is in range; then to it (4), 1. 0 otherwise.
int RGE_Action_Attack::retarget(RGE_Static_Object *target, float x, float y, float z)
{
    if (target == NULL)
        return 0;
    if (((RGE_Master_Combat_Object *)m_object->m_master)->m_blastWidth > 0.0f && target->m_master->m_masterType == 80
        && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
        target = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding;
    if (target == m_target) {
        unsigned char state = m_state;
        if (state == 4 || state == 5 || state == 0xb || state == 6 || state == 7)
            return 1;
    }
    if (m_object->getSpeed() == 0.0f || m_object->getUnitAI()->canPursue(target->m_id) == 0) {
        float distance = m_object->distance_to(target);
        float reach = m_range;
        if (m_object->getMaxRange() <= 0.1f)
            reach += 0.5f;
        if (distance > reach)
            return 0;
    }
    m_indirectFire = 0;
    setTarget(target);
    m_lastTargetX = target->m_x;
    m_lastTargetY = target->m_y;
    m_lastTargetZ = target->m_z;
    setState(4);
    return 1;
}
