// tact_cnv.cpp: TRIBE_Action_Convert (tribeactions.h; the executable passes
// this file's path to its random draw). Reconstructed whole (its load is the
// base's plus the stream constructor's reads).

#include "game/ai/actions/tribeactions.h"

#include <math.h>

#include "game/ai/actions/act_list.h"
#include "game/ai/actions/rgeactions.h"
#include "game/ai/unitaimodule.h"
#include "game/basegame.h"
#include "game/game.h"
#include "game/world/worldplayerbase.h"
#include "m_s_obj.h"
#include "masterobject.h"
#include "move_obj.h"
#include "rgesound.h"
#include "stat_obj.h"
#include "task.h"
#include "tmasterobject.h"
#include "engine/serialize/stream.h"
#include "Decomp/Placeholders.h"
#include "game/baseworld.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// 0x4b5920
TRIBE_Action_Convert::TRIBE_Action_Convert(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z)
    : RGE_Action(unit, 1)
{
    m_targetX = x;
    m_targetY = y;
    m_actionType = 0x68;
    m_range = 1.0f;
    m_elapsed = -1.0f;
    m_converterHeld = 0;
    unk_0x4d = 0;
    unk_0x50 = 0.0f;
    m_lastTargetX = 0.0f;
    m_lastTargetY = 0.0f;
    m_lastTargetId = -1;
    m_task = task;
    m_targetZ = z;
    m_ownTarget = 0;
}

// 0x4b59e0
TRIBE_Action_Convert::TRIBE_Action_Convert(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target)
    : RGE_Action(unit, 1)
{
    m_actionType = 0x68;
    m_range = 1.0f;
    m_elapsed = -1.0f;
    m_converterHeld = 0;
    unk_0x4d = 0;
    unk_0x50 = 0.0f;
    m_lastTargetX = 0.0f;
    m_lastTargetY = 0.0f;
    m_lastTargetId = -1;
    m_task = task;
    setTarget(target);
    if (target != NULL) {
        m_targetX = target->m_x;
        m_targetY = target->m_y;
        m_targetZ = target->m_z;
        m_lastTargetX = m_targetX;
        m_lastTargetY = m_targetY;
    }
    m_ownTarget = 0;
}

// 0x4b5ac0
TRIBE_Action_Convert::TRIBE_Action_Convert(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    m_range = 1.0f;
    m_elapsed = -1.0f;
    m_converterHeld = 0;
    unk_0x4d = 0;
    unk_0x50 = 0.0f;
    m_lastTargetX = 0.0f;
    m_lastTargetY = 0.0f;
    m_lastTargetId = -1;
    if (!*result)
        return;
    m_actionType = 0x68;
    *result = stream->Read(&m_ownTarget, 1);
    if (result->failure)
        return;
    *result = stream->Read(&m_range, 4);
    if (result->failure)
        return;
    if (g_readVersion >= 9.53f) {
        *result = stream->Read(&m_elapsed, 4);
        if (result->failure)
            return;
    }
    if (g_readVersion >= 9.54f) {
        *result = stream->Read(&m_converterHeld, 1);
        if (result->failure)
            return;
        *result = stream->Read(&unk_0x4d, 1);
        if (result->failure)
            return;
        *result = stream->Read(&unk_0x50, 4);
        if (result->failure)
            return;
    }
    if (g_readVersion >= 10.33f) {
        *result = stream->Read(&m_lastTargetX, 4);
        if (result->failure)
            return;
        *result = stream->Read(&m_lastTargetY, 4);
        if (result->failure)
            return;
        *result = stream->Read(&m_lastTargetId, 4);
    }
}

// 0x4b5de0, 0x4b5e40 (deleting)
TRIBE_Action_Convert::~TRIBE_Action_Convert()
{
    releaseConverter();
}

// 0x4b5e70
// Whether the target can still be converted from here. No target while not
// coming or converting: the one last seen (its number kept), when it is in
// the unit's sight (its line of sight, squared), taken again (slot 13); 1.
// No target: 0. The target's last place kept while the unit's player sees its
// tile (0xf). Within range (squared): 1. Not seen and moved beyond the sight
// from where it was last seen: its number kept, let go, to that place (0xb);
// 3. Further than the range and moved beyond the sight: to it (4); 4. Else 5.
// TODO(decomp): the last test compares the squared distance with the range
// itself (not squared), as the executable does; while seen the moved distance
// is 0, so it never goes to 4 then.
int TRIBE_Action_Convert::checkTarget()
{
    if (m_state != 6 && m_state != 7 && m_target == NULL) {
        RGE_Static_Object *last = m_object->m_owner->m_world->getObject(m_lastTargetId);
        if (last != NULL) {
            float distance = m_object->distance_squared_to(last);
            float sight = m_object->m_master->m_lineOfSight;
            if (sight * sight > distance) {
                retarget(last, last->m_x, last->m_y, last->m_z);
                return 1;
            }
        }
    }
    if (m_target == NULL)
        return 0;
    unsigned char visibility = 0;
    if (m_object->getUnitAI() != NULL) {
        visibility = m_object->getUnitAI()->getTileVisibility(m_object->m_owner->m_visibleMap, (int)m_target->m_x,
                                                              (int)m_target->m_y);
        if (visibility == 0xf) {
            m_lastTargetX = m_target->m_x;
            m_lastTargetY = m_target->m_y;
        }
    }
    float distance = m_object->distance_squared_to(m_target);
    if (m_range * m_range >= distance)
        return 1;
    float moved = 0.0f;
    if (visibility != 0xf) {
        float offsetY = m_lastTargetY - m_target->m_y;
        float offsetX = m_lastTargetX - m_target->m_x;
        moved = (float)sqrt((double)(offsetY * offsetY + offsetX * offsetX));
        if (moved > m_object->m_master->m_lineOfSight) {
            m_targetX = m_lastTargetX;
            m_targetY = m_lastTargetY;
            m_lastTargetId = m_target->m_id;
            setTarget(NULL);
            setState(0xb);
            return 3;
        }
    }
    if (distance > m_range && moved > m_object->m_master->m_lineOfSight) {
        setState(4);
        return 4;
    }
    return 5;
}

// 0x4b6050
// The check of whether the target can be converted, and the start. Whether
// the target is the unit's owner's own is kept. A class 0x3a target: failed
// (0xd). Each refusal below is failed for a human, to the place (0xb) for a
// computer, and tells the game a notice. Town centres, monasteries and the
// like (by master or class): the notice 0x79. A unit short of faith (held
// amount below 100): failed, with the notice 0x81 for a class 0x35 unit, else
// 0x76. The range: half a tile for a building, wall or siege class target
// while the owner lacks attribute 28 above 1, else the master's. A class 0x1e
// target: failed. Refused, the notice 0x77 with why: 1 without attribute 67,
// 2 for a hero, 0 for classes 0x12, 0x2b without attribute 27, 0x3d, 0x3b and
// siege from a class 0x12 unit without attribute 87. Buildings and walls
// without attribute 28: 0x87 and 0x78. Otherwise made first with a target: to
// it (4); else stopped (3).
void TRIBE_Action_Convert::onMadeFirst(unsigned char first)
{
    RGE_Static_Object *target = m_target;
    if (target != NULL) {
        short objectClass = target->m_master->m_objectClass;
        m_ownTarget = target->m_owner == m_object->m_owner;
        if (target->m_master->m_objectClass == 0x3a) {
        failed:
            setState(0xd);
            return;
        }
        short masterId = target->m_master->m_id;
        if (masterId == 0x6d || masterId == 0x26a || masterId == 0x26b || masterId == 0x26c || masterId == 0x26d
            || objectClass == 0x1b || objectClass == 0x27 || masterId == 0x9f || masterId == 0x114 || masterId == 0x52
            || masterId == 0x68 || masterId == 0x32 || masterId == 0x4a3 || masterId == 0xc7) {
            if (m_object->m_owner->isComputer() == 1)
                setState(0xb);
            else
                setState(0xd);
            g_game->notify(0x79, m_object->m_owner->m_index, 0, 0, 0);
            return;
        }
        if (100.0f > m_object->m_heldAmount) {
            setState(0xd);
            if (m_object->m_master->m_objectClass == 0x35)
                g_game->notify(0x81, m_object->m_owner->m_index, 0, 0, 0);
            else
                g_game->notify(0x76, m_object->m_owner->m_index, 0, 0, 0);
            return;
        }
        if ((objectClass == 3 || objectClass == 0xb || objectClass == 0x34 || objectClass == 0x36 || objectClass == 0x33
             || masterId == 0x23 || masterId == 0x1a6 || masterId == 0x224)
            && 1.0f >= m_object->m_owner->m_attributes[28])
            m_range = 0.5f;
        else
            m_range = static_cast<RGE_Master_Combat_Object *>(m_object->m_master)->m_maxRange;
        if (objectClass == 0x1e)
            goto failed;
        float *attributes = m_object->m_owner->m_attributes;
        if (0.0f >= attributes[67]) {
            if (m_object->m_owner->isComputer() == 1)
                setState(0xb);
            else
                setState(0xd);
            g_game->notify(0x77, m_object->m_owner->m_index, 1, 0, 0);
            return;
        }
        target = m_target;
        RGE_Master_Static_Object *master = target->m_master;
        if ((master->m_masterType == 'F' || master->m_masterType == 'P')
            && static_cast<TRIBE_Master_Combat_Object *>(master)->m_heroMode != 0) {
            if (m_object->m_owner->isComputer() == 1) {
                setState(0xb);
                g_game->notify(0x77, m_object->m_owner->m_index, 2, 0, 0);
            } else {
                setState(0xd);
                g_game->notify(0x77, m_object->m_owner->m_index, 2, 0, 0);
            }
            return;
        }
        short targetClass = master->m_objectClass;
        if (((targetClass == 0x12 || targetClass == 0x2b) && 0.0f >= attributes[27]) || targetClass == 0x3d) {
        refused:
            if (m_object->m_owner->isComputer() == 1) {
                setState(0xb);
                g_game->notify(0x77, m_object->m_owner->m_index, 0, 0, 0);
            } else {
                setState(0xd);
                g_game->notify(0x77, m_object->m_owner->m_index, 0, 0, 0);
            }
            return;
        }
        if (targetClass == 0x36 || targetClass == 0x33 || target->m_master->m_id == 0x117
            || target->m_master->m_id == 0x21e || objectClass == 0xd) {
            if (0.0f >= attributes[28]) {
                if (m_object->m_owner->isComputer() == 1)
                    setState(0xb);
                else
                    setState(0xd);
                g_game->notify(0x87, m_object->m_owner->m_index, 0, 0, 0);
                return;
            }
        }
        if ((objectClass == 3 || objectClass == 0xb || objectClass == 0x34) && 0.0f >= attributes[28]) {
            if (m_object->m_owner->isComputer() == 1)
                setState(0xb);
            else
                setState(0xd);
            g_game->notify(0x78, m_object->m_owner->m_index, 0, 0, 0);
            return;
        }
        if (m_object->m_master->m_objectClass == 0x12 && 0.0f >= attributes[87]
            && (objectClass == 0x15 || objectClass == 2 || objectClass == 0x14 || objectClass == 0x16
                || objectClass == 0x35))
            goto refused;
        if (objectClass == 0x3b)
            goto refused;
    }
    if (first) {
        if (target != NULL)
            setState(4);
        else
            setState(3);
    } else {
        setState(3);
    }
}

// 0x4b64c0
// The target told one more monk converts it (slot 139), once; 0 with no target.
int TRIBE_Action_Convert::holdConverter()
{
    if (!m_converterHeld) {
        if (m_target == NULL)
            return 0;
        m_target->addConverter();
        m_converterHeld = 1;
    }
    return 1;
}

// 0x4b64f0
// The action's, then its own fields in their order.
Result TRIBE_Action_Convert::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action::save(stream));
    RESULT_CHECK(stream->Write(&m_ownTarget, 1));
    RESULT_CHECK(stream->Write(&m_range, 4));
    RESULT_CHECK(stream->Write(&m_elapsed, 4));
    RESULT_CHECK(stream->Write(&m_converterHeld, 1));
    RESULT_CHECK(stream->Write(&unk_0x4d, 1));
    RESULT_CHECK(stream->Write(&unk_0x50, 4));
    RESULT_CHECK(stream->Write(&m_lastTargetX, 4));
    RESULT_CHECK(stream->Write(&m_lastTargetY, 4));
    RESULT_CHECK(stream->Write(&m_lastTargetId, 4));
    return Result("", 0);
}

// 0x4b68d0
// Any state: the moves under way given up. Done, failed, ended (1, 0xd, 0xe):
// the target told of one fewer monk, standing, and the unit's slot 155. Given
// up (2): the same, standing. Stopped (3): the same, the notice 0x202,
// standing. To the target (4): its place kept, a move to it within the range
// that goes on after its target moved (2). Coming (6): the moving sprite; a
// class 0x35 unit holds the target (0xd if it cannot). Converting (7): the
// attack sprite, the task's sound, a flare (object 0x70) at the unit for the
// target's owner unless Gaia's, the reload time on the timer, a negative
// elapsed time cleared. To the place (0xb): the target told, a move there
// within the range. A move not made: failed (0xd).
void TRIBE_Action_Convert::setState(unsigned char state)
{
    m_subActions->removeAll();
    m_state = state;
    RGE_Action *move;
    switch (state) {
    case 3:
        releaseConverter();
        m_object->notify(m_object->m_id, m_object->m_id, 0x202, 0x25c, 0, 0);
        m_object->new_sprite(m_object->m_master->m_standingSprite);
        return;
    case 2:
        releaseConverter();
        m_object->new_sprite(m_object->m_master->m_standingSprite);
        return;
    case 0xb:
        releaseConverter();
        move = new RGE_Action_Move_To(m_object, m_targetX, m_targetY, m_targetZ, m_range, m_task->m_movingSprite);
        if (move == NULL)
            goto failed;
        move->setSubActionValue(1);
        m_subActions->addAction(move);
        return;
    case 4:
        m_targetX = m_target->m_x;
        m_targetY = m_target->m_y;
        m_targetZ = m_target->m_z;
        move = new RGE_Action_Move_To(m_object, m_target, m_range, m_task->m_movingSprite);
        if (move == NULL)
            goto failed;
        move->setSubActionValue(1);
        move->m_targetMovedState = 2;
        m_subActions->addAction(move);
        return;
    case 6:
        m_object->new_sprite(m_task->m_movingSprite);
        if (m_object->m_master->m_objectClass == 0x35 && !holdConverter()) {
        failed:
            setState(0xd);
            return;
        }
        return;
    case 7:
        m_object->new_sprite(static_cast<RGE_Master_Combat_Object *>(m_object->m_master)->m_attackSprite);
        if (m_task->m_gatherSound != NULL)
            m_task->m_gatherSound->play(1, 0, 0, -1, -1);
        if (m_target != NULL && m_target->m_owner->m_index > 0)
            m_target->m_owner->createObject(0x70, m_object->m_x, m_object->m_y, m_object->m_z, 0);
        m_timer = static_cast<RGE_Master_Combat_Object *>(m_object->m_master)->m_reloadTime;
        if (0.0f > m_elapsed) {
            m_elapsed = 0.0f;
            return;
        }
        return;
    case 1:
    case 0xd:
    case 0xe:
        releaseConverter();
        m_object->new_sprite(m_object->m_master->m_standingSprite);
        m_object->stopAndResetPath();
        return;
    }
}

// 0x4b6c20
// The target told of one fewer monk (slot 140), once.
void TRIBE_Action_Convert::releaseConverter()
{
    if (m_converterHeld) {
        m_converterHeld = 0;
        if (m_target != NULL)
            m_target->removeConverter();
    }
}

// 0x4b6c40
// First: a target gone from the world, let go and stopped (3); a second
// target gone, let go. A target now the unit's owner's ally's: the unit's
// faith emptied (slot 35, attribute 0x22) while going to or converting it,
// unless that owner has attribute 193 above 0; done (1), the notice 0x1fb; 4.
// A target out of play (its state not 2) or carried: let go, stopped. Then
// the target's check (checkTarget, its result not used). By state: done (1,
// 1). To it (4): the move over (1, 2), coming (6); failed (3), coming if in
// range, else failed (0xd); its target gone (4, 5), let go, to the place
// (0xb). Coming (6): turned toward it, converting (7); at the conversion's
// start (nothing elapsed) the game's notice 0x89 and the target told of the
// attacker (the notice 500 by slot 93). Converting (7): each turn the same
// notice to the target (500), the time elapsed on, the timer down; when it
// runs out a flare for the target's owner and a random draw: percent 0 to
// 100, times the sum (when above 0) of 3 for siege or a unit of level 2 or 10
// (unless the converter is class 0x35), 8 for what BaseGame's 0x5415a0 names,
// and the target owner's attribute 77. Below the minimum time elapsed (the
// target owner's attribute 178, the unit owner's 176, the task's value, or
// the attributes 180 for classes 3, 0x34) it never converts (-1000); at the
// maximum (179, 177, the task's second value, or 181) always (1000); between,
// when the draw is within the chance (the master's accuracy, or attribute
// 182). Converted: the notice 0x7b with the time, the target told, the
// target's owner loses it (attribute 0x9a counts, 0x62 down by its cost,
// which is not left below 0), the target taken (slot 20) or killed (slot 30)
// when its owner's attribute 192 is above 0; the unit's owner gains (0x29,
// 0xaa by the cost), faith emptied, stopped (3).
// TODO(decomp): setState(4) follows setState(3) after a conversion, as in the
// executable; the conversion's target is then the owner's and the next update
// ends the action at the ally test. To the place (0xb): the move over (1, 2,
// 5), stopped; failed, 0xd; its target gone, let go, to the place. Failed
// (0xd): the notice 0x1f9, given up (2); 3.
char TRIBE_Action_Convert::update()
{
    if (m_targetId != -1 && m_object->m_owner->m_world->getObject(m_targetId) == NULL)
        goto letGo;
    if (m_target2Id != -1 && m_object->m_owner->m_world->getObject(m_target2Id) == NULL)
        setTarget2(NULL);
    if (m_target != NULL && m_object->m_owner->isAllyOf(m_target->m_owner) == 1) {
        if ((m_state == 7 || m_state == 6 || m_state == 4) && 0.0f >= m_target->m_owner->m_attributes[193])
            m_object->setHeldAttributeAndAmount(0x22, 0.0f);
        setState(1);
        m_object->notify(m_object->m_id, m_object->m_id, 0x1fb, 0x25c, 0, 0);
        return 4;
    }
    if (m_target != NULL && (m_target->m_state != 2 || m_target->m_carrier != NULL))
        goto letGo;
    checkTarget();
    switch (m_state) {
    case 0xb:
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 2:
        case 5:
            goto stopped;
        case 3:
            setState(0xd);
            return 0;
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
            if (m_range >= m_object->distance_to(m_target)) {
                setState(6);
                return 0;
            }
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
        if (static_cast<RGE_Moving_Object *>(m_object)->turnToward(m_target, 0.0f, 0.0f)) {
            setState(7);
            if (0.0f >= m_elapsed) {
                g_game->notify(0x89, m_object->m_owner->m_index, m_target->m_owner->m_index, m_target->m_id,
                                 m_object->m_id);
                m_target->notify(m_object->m_id, m_target->m_id, 500, m_object->m_id, (int)m_target->m_hitPoints,
                                   m_target->m_master->m_hitPoints);
                return 0;
            }
        }
        break;
    case 7: {
        if (m_target == NULL)
            goto stopped;
        m_target->notify(m_object->m_id, m_target->m_id, 500, m_object->m_id, (int)m_target->m_hitPoints,
                           m_target->m_master->m_hitPoints);
        m_elapsed = m_object->m_owner->m_world->m_worldTimeDeltaSeconds + m_elapsed;
        m_timer = m_timer - m_object->m_owner->m_world->m_worldTimeDeltaSeconds;
        if (0.0f >= m_timer) {
            if (m_target != NULL && m_target->m_owner->m_index > 0)
                m_target->m_owner->createObject(0x70, m_object->m_x, m_object->m_y, m_object->m_z, 0);
            int roll = debug_rand(__FILE__, __LINE__) * 100 / 0x7fff; // :764
            float bonus = 0.0f;
            if (m_object->m_master->m_objectClass != 0x35) {
                RGE_Master_Static_Object *master = m_target->m_master;
                short objectClass = master->m_objectClass;
                if (objectClass == 2 || objectClass == 0x14 || objectClass == 0x15 || objectClass == 0x16
                    || objectClass == 0x35 || master->m_unitLevel == 2 || master->m_unitLevel == 10)
                    bonus += 3.0f;
            }
            if (g_game->isConversionResistant(m_target->m_master->m_id))
                bonus += 8.0f;
            RGE_Static_Object *target = m_target;
            float ownerBonus = target->m_owner->m_attributes[77];
            if (ownerBonus != 0.0f)
                bonus += ownerBonus;
            if (bonus > 0.0f)
                roll = (int)((float)roll * bonus);
            int chance;
            float minimum;
            float maximum;
            short targetClass = target->m_master->m_objectClass;
            if (targetClass == 3 || targetClass == 0x34) {
                float *attributes = m_object->m_owner->m_attributes;
                chance = (int)attributes[182];
                minimum = attributes[180];
                maximum = attributes[181];
            } else {
                chance = static_cast<RGE_Master_Combat_Object *>(m_object->m_master)->m_accuracyPercent;
                minimum = m_task->m_workValue1;
                maximum = m_task->m_workValue2;
            }
            WorldPlayerBase *owner = m_object->m_owner;
            WorldPlayerBase *targetOwner = target->m_owner;
            float *ownerAttributes = owner->m_attributes;
            float *targetAttributes = targetOwner->m_attributes;
            float elapsed = m_elapsed;
            if (targetAttributes[178] + ownerAttributes[176] + minimum > elapsed)
                chance = -1000;
            else if (elapsed >= targetAttributes[179] + ownerAttributes[177] + maximum)
                chance = 1000;
            if (roll <= chance) {
                target = m_target;
                g_game->notify(0x7b, owner->m_index, target->m_owner->m_index, target->m_id, (int)(elapsed * 100.0f));
                releaseConverter();
                int cost = 0;
                TRIBE_Master_Combat_Object *master = static_cast<TRIBE_Master_Combat_Object *>(m_target->m_master);
                if (master != NULL) {
                    if (master->m_resourceCosts[0].type >= 0 && (char)master->m_resourceCosts[0].paid == 1)
                        cost = master->m_resourceCosts[0].amount;
                    if (master->m_resourceCosts[1].type >= 0 && (char)master->m_resourceCosts[1].paid == 1)
                        cost += master->m_resourceCosts[1].amount;
                    if (master->m_resourceCosts[2].type >= 0 && (char)master->m_resourceCosts[2].paid == 1)
                        cost += master->m_resourceCosts[2].amount;
                }
                m_target->m_owner->setAttribute(0x9a, 1.0f, 0);
                m_target->m_owner->setAttribute(0x62, (float)-cost, 0);
                if (0.0f > m_target->m_owner->m_attributes[98])
                    m_target->m_owner->setAttributeValue(0x62, 0.0f);
                if (m_target->m_owner->m_attributes[192] > 0.0f)
                    m_target->kill();
                else
                    m_target->changeOwner(m_object->m_owner);
                m_object->m_owner->setAttribute(0x29, 1.0f, 0);
                m_object->m_owner->setAttribute(0xaa, (float)cost, 0);
                m_object->setHeldAttributeAndAmount(0x22, 0.0f);
                setState(3);
            }
            setState(4);
            return 0;
        }
        break;
    }
    case 1:
        return 1;
    case 0xd:
        m_object->notify(m_object->m_id, m_object->m_id, 0x1f9, 0x25c, 0, 0);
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

// 0x4b7300
// A new target: none, 0; another object (or the same one while not going to
// it, coming or converting, 4, 6 and 7), its place kept also as its last
// seen, no last number, and the start again (slot 7). 1.
int TRIBE_Action_Convert::retarget(RGE_Static_Object *target, float x, float y, float z)
{
    if (target != NULL) {
        if (target != m_target || (m_state != 4 && m_state != 6 && m_state != 7)) {
            setTarget(target);
            float targetX = target->m_x;
            m_targetX = targetX;
            float targetY = target->m_y;
            m_targetY = targetY;
            m_targetZ = target->m_z;
            m_lastTargetX = targetX;
            m_lastTargetY = targetY;
            m_lastTargetId = -1;
            onMadeFirst(1);
        }
        return 1;
    }
    return 0;
}
