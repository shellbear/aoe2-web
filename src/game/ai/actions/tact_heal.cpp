// tact_heal.cpp: TRIBE_Action_Heal (tribeactions.h; the file's name is
// provisional). Reconstructed whole (its save and load are the base's).

#include "game/ai/actions/tribeactions.h"

#include "game/ai/actions/act_list.h"
#include "game/ai/actions/rgeactions.h"
#include "game/baseworld.h"
#include "game/world/worldplayerbase.h"
#include "m_s_obj.h"
#include "masterobject.h"
#include "move_obj.h"
#include "rgesound.h"
#include "stat_obj.h"
#include "t_c_obj.h"
#include "task.h"
#include "engine/render/sprite.h"
#include "Decomp/Placeholders.h"
#include "engine/serialize/stream.h"

// 0x4b9bd0
TRIBE_Action_Heal::TRIBE_Action_Heal(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z)
    : RGE_Action(unit, 1)
{
    m_targetX = x;
    m_targetY = y;
    m_actionType = 0x69;
    m_task = task;
    m_targetZ = z;
}

// 0x4b9c60
TRIBE_Action_Heal::TRIBE_Action_Heal(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target)
    : RGE_Action(unit, 1)
{
    m_actionType = 0x69;
    m_task = task;
    setTarget(target);
    m_targetX = target->m_x;
    m_targetY = target->m_y;
    m_targetZ = target->m_z;
}

// 0x4b9cf0
TRIBE_Action_Heal::TRIBE_Action_Heal(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    m_actionType = 0x69;
}

// 0x4b9d60, 0x4b9dc0 (deleting)
TRIBE_Action_Heal::~TRIBE_Action_Heal()
{
    setTarget(NULL);
}

// 0x4b9df0
// Made with no target: stopped (3). A target that is not a siege weapon or
// ship (classes 2, 0x14-0x16, 0x35): to it (4); one that is stays as it is.
void TRIBE_Action_Heal::onMadeFirst(unsigned char first)
{
    if (m_target != NULL) {
        short objectClass = m_target->m_master->m_objectClass;
        if (objectClass != 0x15 && objectClass != 2 && objectClass != 0x14 && objectClass != 0x16
            && objectClass != 0x35)
            setState(4);
    } else {
        setState(3);
    }
}

// 0x4b9e30
// Any state: the moves under way given up. Given up (2): standing. Stopped
// (3): the notice 0x202, standing. To the target (4): its place kept, a move
// to it within the owner's heal range (attribute 90, 0.1 for 0). Coming (6):
// its place kept, the moving sprite. Healing (7): the proceeding sprite, or
// the sprite 0x1cac for a unit whose standing sprite is 0x1caa, and the
// task's sound. To the place (0xb): a move there. A move not made: failed
// (0xd).
void TRIBE_Action_Heal::setState(unsigned char state)
{
    m_subActions->removeAll();
    m_state = state;
    RGE_Action *move;
    switch (state) {
    case 3:
        m_object->notify(m_object->m_id, m_object->m_id, 0x202, 0x25b, 0, 0);
    case 2:
        m_object->new_sprite(m_object->m_master->m_standingSprite);
        return;
    case 0xb:
        move = new RGE_Action_Move_To(m_object, m_targetX, m_targetY, m_targetZ, 0.0f, m_task->m_movingSprite);
        break;
    case 4: {
        float range = 0.1f;
        m_targetX = m_target->m_x;
        m_targetY = m_target->m_y;
        m_targetZ = m_target->m_z;
        float healRange = m_object->m_owner->m_attributes[90];
        if (healRange != 0.0f)
            range = healRange;
        move = new RGE_Action_Move_To(m_object, m_target, range, m_task->m_movingSprite);
        break;
    }
    case 6:
        m_targetX = m_target->m_x;
        m_targetY = m_target->m_y;
        m_targetZ = m_target->m_z;
        m_object->new_sprite(m_task->m_movingSprite);
        return;
    case 7: {
        RGE_Sprite *standing = m_object->m_master->m_standingSprite;
        if (standing != NULL && standing->m_id == 0x1caa)
            m_object->new_sprite(m_object->m_owner->m_world->m_sprites[0x1cac].pointer);
        else
            m_object->new_sprite(m_task->m_proceedingSprite);
        if (m_task->m_gatherSound != NULL)
            m_task->m_gatherSound->play(1, 0, 0, -1, -1);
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

// 0x4ba0d0
// A new target: the healers' count of the old one down, of the new one up
// (each while it is in the world).
void TRIBE_Action_Heal::setTarget(RGE_Static_Object *target)
{
    if (m_object->m_owner->m_world->getObject(m_targetId) != NULL && m_target != NULL)
        static_cast<TRIBE_Combat_Object *>(m_target)->m_healerCount--;
    RGE_Action::setTarget(target);
    if (m_object->m_owner->m_world->getObject(m_targetId) != NULL && m_target != NULL)
        static_cast<TRIBE_Combat_Object *>(m_target)->m_healerCount++;
}

// 0x4ba130
// First: a target gone from the world or from play (its state not 2, below
// half a hit point), let go and stopped (3); a second target gone, let go;
// a target no longer the owner's ally's, done (1) with the notice 0x1fb; 4.
// By state: done (1, 1). To it (4): the move over (1, 2), coming (6); failed
// (3), 0xd; its target gone (4, 5), let go, to the place (0xb). Coming (6):
// turned toward it, healing (7). Healing (7): a target that moved and is out
// of reach (more than the owner's heal range and more than 0.5), stopped;
// else its new place kept and the unit turned toward it. A target that is
// not carried: the unit's work (its master's work rate, the task's, the
// world's turn) shared among more healers (each one more adds half), times
// the owner's heal rate (attribute 89) above 0, as hit points (slot 38):
// full (1), stopped; not healed (2), the notice 0x1fb, given up (2). To the
// place (0xb): the move over (1, 2, 5), stopped; failed (3), 0xd; its target
// gone (4), let go, to the place again. Failed (0xd): the notice 0x1f9,
// given up (2); 3.
char TRIBE_Action_Heal::update()
{
    if (m_targetId != -1 && m_object->m_owner->m_world->getObject(m_targetId) == NULL)
        goto letGo;
    if (m_target2Id != -1 && m_object->m_owner->m_world->getObject(m_target2Id) == NULL)
        setTarget2(NULL);
    {
        RGE_Static_Object *target = m_target;
        if (target != NULL) {
            if (target->m_state != 2 || 0.5f > target->m_hitPoints)
                goto letGo;
            if (!m_object->m_owner->isAllyOf(target->m_owner)) {
                setState(1);
                m_object->notify(m_object->m_id, m_object->m_id, 0x1fb, 0x25b, 0, 0);
                return 4;
            }
        }
    }
    switch (m_state) {
    case 0xb:
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 2:
        case 5:
            goto stopped;
        case 3:
            goto failed;
        case 4:
            goto toPlace;
        }
        break;
    case 4:
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 2:
            setState(6);
            return 0;
        case 3:
        failed:
            setState(0xd);
            return 0;
        case 4:
        case 5:
        toPlace:
            setTarget(NULL);
            setState(0xb);
            return 0;
        }
        break;
    case 6:
        if (m_target == NULL)
            goto stopped;
        if (static_cast<RGE_Moving_Object *>(m_object)->turnToward(m_target, 0.0f, 0.0f))
            setState(7);
        return 0;
    case 7: {
        RGE_Static_Object *target = m_target;
        if (target == NULL)
            goto stopped;
        if (target->m_x != m_targetX || m_targetY != target->m_y) {
            float distance = m_object->distance_to(target);
            float range = 0.1f;
            float healRange = m_object->m_owner->m_attributes[90];
            if (healRange != 0.0f)
                range = healRange;
            if (distance > range && distance > 0.5)
                goto stopped;
            m_targetX = m_target->m_x;
            m_targetY = m_target->m_y;
            m_targetZ = m_target->m_z;
            static_cast<RGE_Moving_Object *>(m_object)->turnToward(m_target, 0.0f, 0.0f);
            target = m_target;
        }
        if (target->m_carrier != NULL)
            goto stopped;
        float work = static_cast<RGE_Master_Action_Object *>(m_object->m_master)->m_workRate * m_task->m_workValue1
                     * m_object->m_owner->m_world->m_worldTimeDeltaSeconds;
        float healers = (float)static_cast<TRIBE_Combat_Object *>(target)->m_healerCount;
        if (healers > 1.0f)
            work = work * (((healers - 1.0f) * 0.5f + 1.0f) / healers);
        float healRate = m_object->m_owner->m_attributes[89];
        if (healRate > 0.0f)
            work = work * healRate;
        unsigned char result = target->addHitPoints(work);
        if (result == 1)
            goto stopped;
        if (result == 2) {
            m_object->notify(m_object->m_id, m_object->m_id, 0x1fb, 0x25b, 0, 0);
            setState(2);
        }
        return 0;
    }
    case 1:
        return 1;
    case 0xd:
        m_object->notify(m_object->m_id, m_object->m_id, 0x1f9, 0x25b, 0, 0);
        setState(2);
        return 3;
    }
    return 0;
letGo:
    setTarget(NULL);
stopped:
    setState(3);
    return 0;
}

// 0x4ba4b0
// A new target: none, 0; another object (or the same one while not going to
// it, coming or healing, 4, 6 and 7), its place, and the start again (slot
// 7). 1.
int TRIBE_Action_Heal::retarget(RGE_Static_Object *target, float x, float y, float z)
{
    if (target != NULL) {
        if (target != m_target || (m_state != 4 && m_state != 6 && m_state != 7)) {
            setTarget(target);
            m_targetX = target->m_x;
            m_targetY = target->m_y;
            m_targetZ = target->m_z;
            onMadeFirst(1);
        }
        return 1;
    }
    return 0;
}
