// tact_gth.cpp: TRIBE_Action_Gather (tribeactions.h): a villager's looting
// (the task's gather type 1: the target's owner robbed of what the master's
// looting table says) or a unit's taking from an object (type 0), then the
// way to a drop site. Reconstructed.

#include "game/ai/actions/tribeactions.h"

#include "game/ai/actions/act_list.h"
#include "game/ai/actions/rgeactions.h"
#include "game/ai/unitaimodule.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/world/worldplayerbase.h"
#include "comb_obj.h"
#include "m_s_obj.h"
#include "masterobject.h"
#include "move_obj.h"
#include "obj_list.h"
#include "rgesound.h"
#include "stat_obj.h"
#include "t_b_obj.h"
#include "t_c_obj.h"
#include "task.h"
#include "tmasterobject.h"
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

// The master of the drop site for what a unit holds (the executable has it
// in place at each use: a function, even inline, stays a call here): a mill
// for food (0), a lumber camp for wood (1), a mining camp for stone and gold
// (2, 3) and 0x38; -1 for anything else.
#define DROP_SITE_MASTER(site, attribute) \
    int site = -1;                        \
    switch (attribute) {                  \
    case 0:                               \
        site = 0x44;                      \
        break;                            \
    case 1:                               \
        site = 0x232;                     \
        break;                            \
    case 2:                               \
    case 3:                               \
    case 0x38:                            \
        site = 0x248;                     \
        break;                            \
    }

// 0x4b82a0
TRIBE_Action_Gather::TRIBE_Action_Gather(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target)
    : RGE_Action(unit, 1)
{
    m_actionType = 0x7a;
    m_task = task;
    setTarget(target);
    if (target != NULL) {
        m_targetX = target->m_x;
        m_targetY = target->m_y;
        m_targetZ = target->m_z;
        m_targetMasterId = target->m_master->m_id;
    }
    if (m_task->m_gatherType == 1 && m_object->getUnitAI() != NULL) {
        m_object->getUnitAI()->setOrder(0x2db, 1);
        m_object->getUnitAI()->setCurrentAction(0x277);
    }
}

// 0x4b8380
// The action's read's result is copied onto itself (a copy, then the
// assignment).
TRIBE_Action_Gather::TRIBE_Action_Gather(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    *result = Result(*result);
    if (result->failure == NULL) {
        m_actionType = 0x7a;
        *result = stream->Read(&m_targetMasterId, 4);
    }
}

// 0x4b8510, 0x4b85a0 (deleting)
TRIBE_Action_Gather::~TRIBE_Action_Gather()
{
    dropHeld(1);
    if (m_task->m_gatherType == 1 && m_object->getUnitAI() != NULL)
        m_object->notify(m_object->m_id, m_object->m_id, 0x1fa, 0x277, 0, 0);
}

// 0x4b85d0
// What the unit holds let go (slot 35: none, 0), unless the unit holds
// nothing to lose (an amount above 0 is needed to keep it): 0x39 is always
// kept; with `always` clear, a target of the type 0 task that gives what it
// holds keeps it too (a pile's, attribute 0xc: while its counter of it is
// above 0).
void TRIBE_Action_Gather::dropHeld(int always)
{
    RGE_Static_Object *unit = m_object;
    if (unit->m_heldAmount <= 0.0f) {
        unit->setHeldAttributeAndAmount(-1, 0.0f);
        return;
    }
    short held = unit->m_heldAttribute;
    if (held != 0x39) {
        RGE_Static_Object *target;
        if (always == 0 && (target = m_target) != NULL && m_task->m_gatherType == 0) {
            if (target->m_heldAttribute == 0xc) {
                short counter = (short)static_cast<TRIBE_Combat_Object *>(target)->getCounterIndex(held);
                if (counter != -1 && static_cast<TRIBE_Combat_Object *>(target)->m_counters[counter] > 0)
                    return;
                unit = m_object;
            }
            else if (held == target->m_heldAttribute) {
                return;
            }
        }
        unit->setHeldAttributeAndAmount(-1, 0.0f);
    }
}

// 0x4b8670
// Made: what it holds dropped unless kept; holding 0x39, failed (0xd). First
// with a target: its own drop site for what it holds, while holding some,
// is the second target, to it (8); any other target: to it (4). Otherwise
// stopped (3).
void TRIBE_Action_Gather::onMadeFirst(unsigned char first)
{
    dropHeld(0);
    RGE_Static_Object *unit = m_object;
    if (unit->m_heldAttribute == 0x39) {
        setState(0xd);
        return;
    }
    RGE_Static_Object *target;
    if (first && (target = m_target) != NULL) {
        RGE_Static_Object *building = target;
        if (target->m_master->m_masterType == 'P' && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
            building = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding;
        DROP_SITE_MASTER(dropSite, unit->m_heldAttribute)
        if (target->m_owner == unit->m_owner) {
            int master = building->m_master->m_id;
            if ((master == 0x6d || master == dropSite) && unit->m_heldAmount > 0.0f) {
                setTarget2(target);
                setTarget(NULL);
                m_targetX = -1.0f;
                m_targetY = -1.0f;
                m_targetZ = -1.0f;
                setState(8);
                return;
            }
        }
        setState(4);
        return;
    }
    setState(3);
}

// 0x4b87c0
// A villager's sprite for what it carries, NULL for none: a civilian with
// some held (class 4), by the attribute, the men's (masters 0x53, 0x7b, 0x7c,
// 0x7a, 0x103, 0x78, 0x38, 0x243, 0x250, 0x76, 0x9c) or the women's.
RGE_Sprite *TRIBE_Action_Gather::getCarryingSprite()
{
    RGE_Static_Object *unit = m_object;
    if (unit->m_heldAmount > 0.0f && unit->m_master->m_objectClass == 4) {
        short master = unit->m_master->m_id;
        if (master == 0x53 || master == 0x7b || master == 0x7c || master == 0x7a || master == 0x103 || master == 0x78
            || master == 0x38 || master == 0x243 || master == 0x250 || master == 0x76 || master == 0x9c) {
            switch (unit->m_heldAttribute) {
            case 0:
                return g_game->world->m_sprites[0x641].pointer;
            case 1:
                return g_game->world->m_sprites[0x643].pointer;
            case 2:
                return g_game->world->m_sprites[0x645].pointer;
            case 3:
                return g_game->world->m_sprites[0x8a2].pointer;
            case 0x38:
                return g_game->world->m_sprites[0x79e].pointer;
            }
        }
        else {
            switch (unit->m_heldAttribute) {
            case 0:
                return g_game->world->m_sprites[0x7a6].pointer;
            case 1:
                return g_game->world->m_sprites[0x7a8].pointer;
            case 2:
                return g_game->world->m_sprites[0x7a3].pointer;
            case 3:
                return g_game->world->m_sprites[0x8a3].pointer;
            case 0x38:
                return g_game->world->m_sprites[0x7a5].pointer;
            }
        }
    }
    return NULL;
}

// 0x4b8a40
// The carrying sprite, else the master's walking one.
RGE_Sprite *TRIBE_Action_Gather::getMoveSprite()
{
    RGE_Sprite *sprite = getCarryingSprite();
    if (sprite == NULL)
        sprite = static_cast<RGE_Master_Moving_Object *>(m_object->m_master)->m_walkingSprite;
    return sprite;
}

// 0x4b8a60
// The carrying sprite, else the master's standing one.
RGE_Sprite *TRIBE_Action_Gather::getIdleSprite()
{
    RGE_Sprite *sprite = getCarryingSprite();
    if (sprite == NULL)
        sprite = m_object->m_master->m_standingSprite;
    return sprite;
}

// The linker kept one body for this and the saves of the same form
// (0x4a9460, act_entr.cpp's RGE_Action_Enter::save): the action's, then +0x40.
Result TRIBE_Action_Gather::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action::save(stream));
    RESULT_CHECK(stream->Write(&m_targetMasterId, 4));
    return Result();
}

// Slot 11: given up (2); 1 (the linker's one body of this form, 0x4a6200,
// act_tow.cpp).
int TRIBE_Action_Gather::stop()
{
    setState(2);
    return 1;
}

// 0x4b8a80
// A new drop site or place, for what the unit holds: a drop site of its own
// while holding some, the second target (the target let go for the type 0
// task) and to it (8), unless already going there; else the place, the
// target let go for the type 0 task, to the place without searching (0xf).
// 1.
int TRIBE_Action_Gather::offerTarget(RGE_Static_Object *target, float x, float y, float z)
{
    RGE_Static_Object *building = target;
    if (target != NULL && target->m_master->m_masterType == 'P'
        && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
        building = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding;
    RGE_Static_Object *unit = m_object;
    DROP_SITE_MASTER(dropSite, unit->m_heldAttribute)
    int master;
    if (target == NULL || target->m_owner != unit->m_owner
        || ((master = building->m_master->m_id) != 0x6d && master != dropSite) || !(unit->m_heldAmount > 0.0f)) {
        m_targetX = x;
        m_targetY = y;
        m_targetZ = z;
        if (m_task->m_gatherType == 0)
            setTarget(NULL);
        setState(0xf);
    }
    else if (target != m_target2 || m_state != 8) {
        if (m_task->m_gatherType == 0) {
            setTarget(NULL);
            m_targetX = -1.0f;
            m_targetY = -1.0f;
            m_targetZ = -1.0f;
        }
        setTarget2(target);
        setState(8);
        return 1;
    }
    return 1;
}

// 0x4b8bf0
// The sub-actions dropped and the state kept, then what it starts: 1, 13,
// 14: no time, standing. 2 (given up): standing, the targets and the place
// let go. 3 (stopped): for a task that searches (type 0 and +0x28 set) the
// AI told (0x202, 0x261) and 10 s standing; else given up. 4: to the target
// within the task's range; none, failed (0xd). 6 (at it): a dead farm (0x32,
// 0x4a3, 199) out of the world stops it, else walking. 7 (working): 3 s for
// looting, the held dropped unless kept, looting's working sprite, the
// task's sound. 8: to the second target or to the nearest own town centre or
// drop site for what it holds, the AI told (0x203) for none (given up);
// nothing held: stopped, the target let go once it has nothing left and it
// isn't one the unit takes from (slot 86). 0xb and 0xf: to the place. A move
// not made: failed.
void TRIBE_Action_Gather::setState(unsigned char state)
{
    m_subActions->removeAll();
    m_state = state;
    RGE_Action *action;
    switch (state) {
    case 1:
    case 0xd:
    case 0xe:
        m_timer = 0.0f;
        break;
    case 2:
        m_timer = 0.0f;
        m_object->new_sprite(getIdleSprite());
        setTarget(NULL);
        setTarget2(NULL);
        m_targetX = -1.0f;
        m_targetY = -1.0f;
        m_targetZ = -1.0f;
        return;
    case 3: {
        if (m_task->m_gatherType != 0 || m_task->m_autoSearchTargets == 0)
            goto givenUp;
        RGE_Static_Object *unit = m_object;
        unit->notify(unit->m_id, unit->m_id, 0x202, 0x261, m_targetMasterId, 0);
        m_timer = -10.0f;
        break;
    }
    case 4: {
        RGE_Static_Object *target = m_target;
        m_timer = 0.0f;
        if (target == NULL)
            goto failed;
        m_targetX = target->m_x;
        m_targetY = target->m_y;
        m_targetZ = target->m_z;
        action = new RGE_Action_Move_To(m_object, m_target, m_task->m_workRange, getMoveSprite());
        goto made;
    }
    default:
        return;
    case 6: {
        m_timer = 0.0f;
        short master = m_target->m_master->m_id;
        if ((master == 0x32 || master == 0x4a3 || master == 199) && m_target->m_state < 2)
            goto stopped;
        m_object->new_sprite(getMoveSprite());
        return;
    }
    case 7: {
        if (m_task->m_gatherType == 1)
            m_timer = -3.0f;
        else
            m_timer = 0.0f;
        dropHeld(0);
        RGE_Task *task = m_task;
        if (task->m_gatherType == 1) {
            m_object->new_sprite(task->m_proceedingSprite);
            task = m_task;
        }
        if (task->m_gatherSound != NULL) {
            task->m_gatherSound->play(1, 0, 0, -1, -1);
            return;
        }
        return;
    }
    case 8: {
        RGE_Static_Object *unit = m_object;
        if (!(unit->m_heldAmount > 0.0f)) {
            RGE_Static_Object *target = m_target;
            if (target != NULL && target->m_heldAmount <= 0.0f && !unit->vfunc_86(target->m_master->m_id))
                setTarget(NULL);
            goto stopped;
        }
        DROP_SITE_MASTER(dropSite, unit->m_heldAttribute)
        setTarget2(unit->m_owner->m_objects->findObject(0x6d, dropSite, unit->m_x, unit->m_y, 1, 2, NULL));
        if (m_target2 == NULL) {
            unit = m_object;
            unit->notify(unit->m_id, unit->m_id, 0x203, 0x261, 0, 0);
            goto givenUp;
        }
        action = new RGE_Action_Move_To(m_object, m_target2, m_task->m_workRange, getMoveSprite());
        if (action == NULL) {
            setState(2);
            return;
        }
        goto started;
    }
    case 0xb:
    case 0xf:
        m_timer = 0.0f;
        action = new RGE_Action_Move_To(m_object, m_targetX, m_targetY, m_targetZ, m_task->m_workRange, getMoveSprite());
        goto made;
    }
    m_object->new_sprite(getIdleSprite());
    return;
stopped:
    setState(3);
    return;
givenUp:
    setState(2);
    return;
made:
    if (action == NULL) {
failed:
        setState(0xd);
        return;
    }
started:
    action->setSubActionValue(1);
    m_subActions->addAction(action);
}

// 0x4b90f0
// 0.972 (the loot's cap in the executable's minss form, `has <
// loot ? has : loot`, so a stock that is not a number takes the loot;
// three more in the executable's sense, so a value that
// is not a number goes its way: the pile's test of what the unit holds,
// `!(held > 0.0f)` (to the pick), and the two amounts taken as its minss
// forms, `amount < room ? amount : room`; the holding flag set in the
// branch; and
// two tests in the executable's sense, so a
// value that is not a number goes its way: state 6's of what the target
// holds, `!(0.0f >= held)` (taken from, 7), and state 8's of the drop
// site's distance, `!(distance > 1.0)` against a double as there (the
// deposit made; the distance in a float local first, as the executable
// rounds it to a float before widening it).
// First the targets gone from the world, dead past 6, or carried by another
// let go. 1: done. 3 (stopped): the wait counted down, then the AI told
// again (0x202, 0x261). 4 (to it): the move over, at it (6); failed, a
// computer failed (0xd), anyone else stopped; the target gone, let go, to
// the place (0xb). 6 (at it): once turned toward it, it takes (7) from one
// with something left, or looting, or a kind it takes from (slot 86); else
// let go, stopped. 7: see below. 8 (to the drop site): the 3 s wait counted
// down, then again; the move over: within a tile the deposit (the sound,
// the amount rounded to the owner, the owner told), then type 1 done, a
// target kept back to it (4), a place (searching) back to it (0xb), else
// done (computer) or given up; further off or a failed move, a 3 s wait.
// 0xb and 0xf (to the place): the move over, stopped (0xb) or done/given up
// (0xf); a failure as at 4; the target gone, let go, the move again. 0xd:
// the AI told (0x1f9, 0x261), done or given up; 3.
//
// Working (7), looting (type 1): every reload the unit strikes the target
// (slots 34, 211); once the 3 s are over 10 to 24 (a draw) of one of the
// resources the master's looting table allows and the owner has (a draw)
// taken from the owner to the unit, and to a drop site (8); nothing to take,
// given up. Type 0: as much as there is room for taken from the target's
// amount, or from its counters for a pile (attribute 0xc: the kind held, or
// a draw among those it has), and to a drop site.
// TODO(decomp): the pile's counter is read before the -1 test (+0x196 for no
// counter), as the executable does.
char TRIBE_Action_Gather::update()
{
    if (m_targetId != -1 && m_object->m_owner->m_world->getObject(m_targetId) == NULL)
        setTarget(NULL);
    if (m_target2Id != -1 && m_object->m_owner->m_world->getObject(m_target2Id) == NULL)
        setTarget2(NULL);
    if (m_target != NULL && m_target->m_state >= 7)
        setTarget(NULL);
    if (m_target2 != NULL && m_target2->m_state >= 7)
        setTarget2(NULL);
    if (m_target != NULL && m_target->m_carrier != NULL && m_target->m_carrier != m_object)
        setTarget(NULL);
    switch (m_state) {
    default:
        return 0;
    case 3: {
        if (!(m_timer < 0.0))
            return 0;
        RGE_Static_Object *unit = m_object;
        m_timer = unit->m_owner->m_world->m_worldTimeDeltaSeconds + m_timer;
        if (!(m_timer > 0.0))
            return 0;
        m_timer = -10.0f;
        unit->notify(unit->m_id, unit->m_id, 0x202, 0x261, m_targetMasterId, 0);
        return 0;
    }
    case 0xb:
    case 0xf:
        switch ((unsigned char)m_subActions->update()) {
        case 4:
            setTarget(NULL);
            if (m_state == 0xb) {
                setState(0xb);
                return 0;
            }
            setState(0xf);
            return 0;
        case 3:
            goto moveFailed;
        case 1:
        case 2:
        case 5:
            if (m_state == 0xb)
                goto stopped;
finished:
            if (m_object->m_owner->isComputer() == 1) {
                setState(1);
                return 0;
            }
            setState(2);
            return 0;
        default:
            return 0;
        }
    case 4:
        switch ((unsigned char)m_subActions->update()) {
        case 4:
        case 5:
            setTarget(NULL);
            setState(0xb);
            return 0;
        case 1:
        case 2:
            setState(6);
            return 0;
        case 3:
moveFailed:
            if (m_object->m_owner->isComputer() == 1) {
                setState(0xd);
                return 0;
            }
            setState(3);
            return 0;
        default:
            return 0;
        }
    case 1:
        return 1;
    case 6:
        if (m_target != NULL) {
            if (!static_cast<RGE_Moving_Object *>(m_object)->turnToward(m_target, 0.0f, 0.0f))
                return 0;
            if (m_task->m_gatherType != 0 || !(0.0f >= m_target->m_heldAmount)
                || m_object->vfunc_86(m_target->m_master->m_id)) {
                setState(7);
                return 0;
            }
            setTarget(NULL);
        }
        goto stopped;
    case 7:
        break;
    case 8:
        if (m_timer < 0.0) {
            m_timer = m_object->m_owner->m_world->m_worldTimeDeltaSeconds + m_timer;
            if (m_timer > 0.0) {
                m_timer = 0.0f;
                setState(8);
                return 0;
            }
            return 0;
        }
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 2:
            if (m_target2 == NULL)
                goto toDropSite;
            float distance;
            distance = m_object->distance_squared_to(m_target2);
            if (!(distance > 1.0)) {
                if (m_task->m_depositSound != NULL)
                    m_task->m_depositSound->play(1, 0, 0, -1, -1);
                m_object->m_heldAmount = (float)(int)(m_object->m_heldAmount + 0.5f);
                RGE_Static_Object *unit = m_object;
                unit->m_owner->setAttribute(unit->m_heldAttribute, unit->m_heldAmount, 1);
                unit = m_object;
                unit->m_owner->resourceDroppedOff(unit->m_id, unit->m_heldAttribute, (int)unit->m_heldAmount);
                m_object->setHeldAttributeAndAmount(-1, 0.0f);
                if (m_task->m_gatherType == 1) {
                    setState(1);
                    return 0;
                }
                if (m_target != NULL) {
                    setTarget2(NULL);
                    setState(4);
                    return 0;
                }
                if (m_targetX != -1.0f && m_targetY != -1.0f && m_task->m_autoSearchTargets != 0) {
                    setState(0xb);
                    return 0;
                }
                goto finished;
            }
        case 3:
        case 4:
        case 5:
            m_timer = -3.0f;
            static_cast<RGE_Moving_Object *>(m_object)->clearCurrentSpeed();
            return 0;
        default:
            return 0;
        }
    case 0xd: {
        RGE_Static_Object *unit = m_object;
        unit->notify(unit->m_id, unit->m_id, 0x1f9, 0x261, 0, 0);
        if (m_object->m_owner->isComputer() == 1) {
            setState(1);
            return 3;
        }
        setState(2);
        return 3;
    }
    }
    {
    RGE_Static_Object *target = m_target;
    if (target == NULL) {
        if (m_object->m_heldAmount > 0.0f) {
            setState(8);
            return 0;
        }
        setState(3);
        return 0;
    }
    short attributes[6];
    if (m_task->m_gatherType == 1) {
        RGE_Static_Object *unit = m_object;
        if (unit->isReadyToAttack()) {
            static_cast<RGE_Combat_Object *>(unit)->resetReloadTime();
            static_cast<RGE_Combat_Object *>(m_object)->launchAttackOnObject(m_target, m_object);
        }
        m_timer = m_object->m_owner->m_world->m_worldTimeDeltaSeconds + m_timer;
        if (m_timer < 0.0f)
            return 0;
        RGE_Static_Object *robbed = m_target;
        TRIBE_Master_Building_Object *master = static_cast<TRIBE_Master_Building_Object *>(robbed->m_master);
        float loot = (float)(debug_rand(__FILE__, 0x27e) % 15) + 10.0f;
        if (loot < 10.0f)
            loot = 10.0f;
        else if (loot > 25.0f)
            loot = 25.0f;
        int count = 0;
        for (int i = 0; i < 6; i++) {
            if (master->m_lootingTable[i] == 1
                && robbed->m_owner->m_attributes[static_cast<TRIBE_Combat_Object *>(robbed)->getCounterAttribute(i)] > 0.0f)
                attributes[(short)count++] = (short)static_cast<TRIBE_Combat_Object *>(robbed)->getCounterAttribute(i);
        }
        if ((short)count > 0) {
            short which = (short)(debug_rand(__FILE__, 0x28f) % (short)count);
            if (which >= (short)count)
                which = (short)count - 1;
            short attribute = attributes[which];
            if (attribute != -1) {
                float *resources = robbed->m_owner->m_attributes;
                float has = resources[attribute];
                // The executable's minss form: a stock that is
                // not a number takes the loot.
                float taken = has < loot ? has : loot;
                if (taken > 0.0f) {
                    resources[attribute] = has - taken;
                    m_object->setHeldAttributeAndAmount(attribute, taken);
                    goto toDropSite;
                }
            }
        }
        setState(2);
        return 0;
    }
    {
        RGE_Static_Object *unit = m_object;
        float held = unit->m_heldAmount;
        bool holding = false;
        unsigned short kind = target->m_heldAttribute;
        float room = (float)unit->m_master->m_attributeMaxAmount;
        float taken;
        TRIBE_Combat_Object *pile;
        short counter;
        short has;
        if (kind != 0xc) {
            float left = room;
            if (held > 0.0f) {
                holding = true;
                left = room - (float)(short)(int)held;
            }
            taken = target->m_heldAmount < left ? target->m_heldAmount : left;
            if (taken > 0.0f) {
                target->setHeldAmount(-taken, 1, 0);
                if (!holding) {
                    m_object->setHeldAttributeAndAmount((short)kind, taken);
                    goto toDropSite;
                }
                goto addHeld;
            }
            goto toDropSite;
        }
        pile = static_cast<TRIBE_Combat_Object *>(target);
        if (!(held > 0.0f) || (counter = (short)pile->getCounterIndex(unit->m_heldAttribute), pile->m_counters[counter] < 1)) {
pick:
            short count = 0;
            for (int i = 0; i < 6; i++) {
                if (pile->m_counters[i] > 0)
                    attributes[count++] = (short)i;
            }
            if (count < 1)
                goto toDropSite;
            short which = (short)(debug_rand(__FILE__, 0x2c7) % count);
            if (which >= count)
                which = count - 1;
            counter = attributes[which];
            if (counter == -1)
                goto toDropSite;
        }
        else {
            holding = true;
            room = room - (float)(short)(int)m_object->m_heldAmount;
            if (counter == -1)
                goto pick;
        }
        has = pile->m_counters[counter];
        taken = (float)has < room ? (float)has : room;
        if (taken > 0.0f) {
            pile->m_counters[counter] = has - (short)(int)taken;
            pile->setHeldAmount(-taken, 1, 0);
            pile->setFrameFromHeldAmount();
            if (!holding) {
                m_object->setHeldAttributeAndAmount((short)pile->getCounterAttribute(counter), taken);
                setState(8);
                return 0;
            }
addHeld:
            m_object->setHeldAmount(taken, 1, 0);
            setState(8);
            return 0;
        }
    }
    }
toDropSite:
    setState(8);
    return 0;
stopped:
    setState(3);
    return 0;
}

// 0x4b9a20
// A new target: none, the place, the target let go for the type 0 task, to
// the place (0xf). Another (or the same when not going, at it or working: 4,
// 6, 7): the unit's own town centre or drop site for what it holds, the
// second target and to it (8), the target let go for the type 0 task; else
// the target, its place, no second target, the held dropped unless kept, to
// it (4). 1.
int TRIBE_Action_Gather::retarget(RGE_Static_Object *target, float x, float y, float z)
{
    if (target != NULL) {
        if (target != m_target || (m_state != 4 && m_state != 6 && m_state != 7)) {
            RGE_Static_Object *building = target;
            if (target->m_master->m_masterType == 'P' && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
                building = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding;
            DROP_SITE_MASTER(dropSite, m_object->m_heldAttribute)
            if (target->m_owner == m_object->m_owner) {
                int master = building->m_master->m_id;
                if (master == 0x6d || master == dropSite) {
                    if (m_task->m_gatherType == 0) {
                        m_timer = 0.0f;
                        setTarget(NULL);
                        m_targetX = -1.0f;
                        m_targetY = -1.0f;
                        m_targetZ = -1.0f;
                    }
                    setTarget2(target);
                    setState(8);
                    return 1;
                }
            }
            setTarget(target);
            m_targetX = target->m_x;
            m_targetY = target->m_y;
            m_targetZ = target->m_z;
            setTarget2(NULL);
            dropHeld(0);
            setState(4);
            return 1;
        }
    }
    else {
        m_targetX = x;
        m_targetY = y;
        m_targetZ = z;
        if (m_task->m_gatherType == 0)
            setTarget(NULL);
        setState(0xf);
    }
    return 1;
}
