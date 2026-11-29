// tact_shep.cpp: TRIBE_Action_Shepherd (tribeactions.h; the file's name is
// provisional). Reconstructed whole.

#include "game/ai/actions/tribeactions.h"

#include <math.h>

#include "game/ai/actions/act_list.h"
#include "game/ai/actions/rgeactions.h"
#include "game/ai/unitaimodule.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/world/worldplayerbase.h"
#include "map.h"
#include "masterobject.h"
#include "m_s_obj.h"
#include "move_obj.h"
#include "obj_list.h"
#include "rgesound.h"
#include "stat_obj.h"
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

// Inlined at each caller in the executable.
__forceinline int TRIBE_Action_Shepherd::dropSiteOfHeld()
{
    int site = -1;
    switch (m_object->m_heldAttribute) {
    case 0:
        site = 0x44;
        break;
    case 1:
        site = 0x232;
        break;
    case 2:
    case 3:
    case 0x38:
        site = 0x248;
        break;
    }
    return site;
}

// 0x4c2ae0
TRIBE_Action_Shepherd::TRIBE_Action_Shepherd(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target)
    : RGE_Action(unit, 1)
{
    m_actionType = 0x95;
    m_task = task;
    setTarget(target);
    if (target != NULL) {
        m_targetX = target->m_x;
        m_targetY = target->m_y;
        m_targetZ = target->m_z;
    }
    if (m_object->getUnitAI() != NULL) {
        m_object->getUnitAI()->setOrder(0x2dc, 1);
        m_object->getUnitAI()->setCurrentAction(0x278);
    }
}

// 0x4c2bb0
// The action's read's result is copied onto itself (a copy, then the
// assignment).
TRIBE_Action_Shepherd::TRIBE_Action_Shepherd(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    *result = Result(*result);
    if (result->failure == NULL) {
        m_actionType = 0x95;
        if (m_object->getUnitAI() != NULL) {
            m_object->getUnitAI()->setOrder(0x2dc, 1);
            m_object->getUnitAI()->setCurrentAction(0x278);
        }
    }
}

// 0x4c2ce0, 0x4c2d70 (deleting)
TRIBE_Action_Shepherd::~TRIBE_Action_Shepherd()
{
    dropHeld(1);
    if (m_object->getUnitAI() != NULL)
        m_object->notify(m_object->m_id, m_object->m_id, 0x1fa, 0x278, 0, 0);
}

// 0x4c2da0
// The unit made to hold nothing (slot 35), at once when it holds no amount.
// Otherwise kept for attribute 0x39; and, when not `always`, kept while its
// target holds the same, or (a target holding 0xc) has its counter of what
// the unit holds above 0.
void TRIBE_Action_Shepherd::dropHeld(int always)
{
    RGE_Static_Object *unit = m_object;
    if (m_object->m_heldAmount <= 0.0f) {
        unit->setHeldAttributeAndAmount(-1, 0.0f);
        return;
    }
    short held = unit->m_heldAttribute;
    if (held == 0x39)
        return;
    if (always == 0) {
        RGE_Static_Object *target = m_target;
        if (target != NULL) {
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
    }
    unit->setHeldAttributeAndAmount(-1, 0.0f);
}

// 0x4c2e40
// What the unit holds dropped when its target doesn't hold the same. Made
// first with a target: a drop site of its own for what it holds, while it
// holds anything: there (8), the target the second one; else to the target
// (4). Stopped (3) otherwise.
void TRIBE_Action_Shepherd::onMadeFirst(unsigned char first)
{
    dropHeld(0);
    if (first && m_target != NULL) {
        RGE_Static_Object *target = m_target;
        RGE_Static_Object *unit = m_object;
        int site = dropSiteOfHeld();
        int master;
        if (target->m_owner == unit->m_owner
            && ((master = target->m_master->m_id) == 0x6d || master == site)
            && unit->m_heldAmount > 0.0f) {
            setTarget2(target);
            setTarget(NULL);
            m_targetX = -1.0f;
            m_targetY = -1.0f;
            m_targetZ = -1.0f;
            setState(8);
            return;
        }
        setState(4);
        return;
    }
    setState(3);
}

// 0x4c2f60
// The carrying sprites of a class 4 unit (a villager) holding anything: the
// world's by the unit's master (0x250, else the other's). NULL otherwise.
RGE_Sprite *TRIBE_Action_Shepherd::getCarryingSprite()
{
    RGE_Static_Object *unit = m_object;
    if (unit->m_heldAmount > 0.0f && unit->m_master->m_objectClass == 4) {
        if (unit->m_master->m_id == 0x250)
            return g_baseGame->world->m_sprites[0x641].pointer;
        return g_baseGame->world->m_sprites[0x7a6].pointer;
    }
    return NULL;
}

// 0x4c2fb0
RGE_Sprite *TRIBE_Action_Shepherd::getMoveSprite()
{
    RGE_Sprite *sprite = getCarryingSprite();
    if (sprite == NULL)
        sprite = static_cast<RGE_Master_Moving_Object *>(m_object->m_master)->m_walkingSprite;
    return sprite;
}

// 0x4c2fd0
RGE_Sprite *TRIBE_Action_Shepherd::getIdleSprite()
{
    RGE_Sprite *sprite = getCarryingSprite();
    if (sprite == NULL)
        sprite = m_object->m_master->m_standingSprite;
    return sprite;
}

// 0x4c2ff0
// Every herdable animal (class 0x3a) on a tile the unit's player sees within
// the unit's sight, in columns, offered to takeAnimal.
// 0.935: the calls, tests and loops in order; the executable keeps the loops'
// numbers in other frame slots and loads the sight's sum otherwise (layout
// only).
void TRIBE_Action_Shepherd::takeAnimalsInSight()
{
    RGE_Static_Object *unit = m_object;
    float sight = unit->m_master->m_lineOfSight;
    int left = (int)(unit->m_x - sight);
    RGE_Map *map = unit->m_owner->m_world->m_map;
    int right = (int)(sight + unit->m_x);
    int bottom = (int)(unit->m_y + sight);
    int top = (int)(unit->m_y - sight);
    if (top < 0)
        top = 0;
    if (right >= map->m_width)
        right = map->m_width - 1;
    if (bottom >= map->m_height)
        bottom = map->m_height - 1;
    if (left < 0)
        left = 0;
    for (int x = left; x <= right; x++) {
        for (int y = top; y <= bottom; y++) {
            if (m_object->m_owner->m_visibleMap->get_visible(x, y) == 0xf) {
                RGE_Tile *tile = &map->m_tileRows[y][x];
                for (int i = 0; i < tile->m_objectCount; i++) {
                    RGE_Static_Object *other = tile->m_objectArray[i];
                    if (other->m_master->m_objectClass == 0x3a)
                        takeAnimal(other);
                }
            }
        }
    }
}

// 0x4c3130
// A new place or target: a drop site of its own for what it holds, while it
// holds anything, there (8), unless going there already; anything else, to
// the place (0xf). 1.
int TRIBE_Action_Shepherd::offerTarget(RGE_Static_Object *target, float x, float y, float z)
{
    int site = dropSiteOfHeld();
    int master;
    if (target == NULL || target->m_owner != m_object->m_owner
        || ((master = target->m_master->m_id) != 0x6d && master != site) || !(m_object->m_heldAmount > 0.0f)) {
        m_targetX = x;
        m_targetY = y;
        m_targetZ = z;
        setTarget(NULL);
        setState(0xf);
    }
    else if (target != m_target2 || m_state != 8) {
        setTarget(NULL);
        m_targetX = -1.0f;
        m_targetY = -1.0f;
        m_targetZ = -1.0f;
        setTarget2(target);
        setState(8);
        return 1;
    }
    return 1;
}

// 0x4c3260
// The sub-actions dropped and the state kept, then what it starts. 1, 13,
// 14 (done, failed): no timer, standing. 2 (given up): standing, the targets
// and the place let go. 3 (stopped): the timer -10 for the update's notice,
// standing. 4: to the target, within the task's range. 6: the moving sprite.
// 7: what it holds dropped unless the target's, the proceeding sprite, the
// task's sound. 8: nothing held: an empty target that is no use (slot 86) let
// go, stopped (3); else the nearest drop site for it as the second target and
// to it; none: the notice 0x203, given up. 11, 15: to the place. 0xca: the
// timer 2. A move not made: failed (0xd); from state 8, given up (2).
void TRIBE_Action_Shepherd::setState(unsigned char state)
{
    m_subActions->removeAll();
    m_state = state;
    RGE_Action *move;
    switch (state) {
    case 1:
    case 0xd:
    case 0xe:
        m_timer = 0.0f;
        m_object->new_sprite(getIdleSprite());
        return;
    case 2:
        m_timer = 0.0f;
        m_object->new_sprite(getIdleSprite());
        setTarget(NULL);
        setTarget2(NULL);
        m_targetX = -1.0f;
        m_targetY = -1.0f;
        m_targetZ = -1.0f;
        return;
    case 3:
        m_timer = -10.0f;
        m_object->new_sprite(getIdleSprite());
        return;
    case 4: {
        RGE_Static_Object *target = m_target;
        m_timer = 0.0f;
        if (target == NULL) {
            setState(0xd);
            return;
        }
        m_targetX = target->m_x;
        m_targetY = target->m_y;
        m_targetZ = target->m_z;
        move = new RGE_Action_Move_To(m_object, m_target, m_task->m_workRange, getMoveSprite());
        break;
    }
    case 6:
        m_timer = 0.0f;
        m_object->new_sprite(getMoveSprite());
        return;
    case 7:
        m_timer = 0.0f;
        dropHeld(0);
        m_object->new_sprite(m_task->m_proceedingSprite);
        if (m_task->m_gatherSound != NULL)
            m_task->m_gatherSound->play(1, 0, 0, -1, -1);
        return;
    case 8: {
        RGE_Static_Object *unit = m_object;
        if (!(unit->m_heldAmount > 0.0f)) {
            RGE_Static_Object *target = m_target;
            if (target != NULL && target->m_heldAmount <= 0.0f && !unit->vfunc_86(target->m_master->m_id))
                setTarget(NULL);
            setState(3);
            return;
        }
        setTarget2(unit->m_owner->m_objects->findObject(0x6d, dropSiteOfHeld(), unit->m_x, unit->m_y, 1, 2, NULL));
        if (m_target2 == NULL) {
            RGE_Static_Object *self = m_object;
            self->notify(self->m_id, self->m_id, 0x203, 0x278, 0, 0);
            setState(2);
            return;
        }
        move = new RGE_Action_Move_To(m_object, m_target2, m_task->m_workRange, getMoveSprite());
        if (move == NULL) {
            setState(2);
            return;
        }
        move->setSubActionValue(1);
        m_subActions->addAction(move);
        return;
    }
    case 0xb:
    case 0xf:
        m_timer = 0.0f;
        move = new RGE_Action_Move_To(m_object, m_targetX, m_targetY, m_targetZ, m_task->m_workRange,
                                      getMoveSprite());
        break;
    case 0xca:
        m_timer = 2.0f;
        return;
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

// 0x4c37c0
// An animal offered: while it belongs to a player (not Gaia, index 0) with a
// unit of class 'F' other than herdable animals on a tile that player sees
// within the unit's sight of the animal, nothing. Otherwise it changes hands
// to the unit's player, and a computer's unit sends it (slot 43) to the
// second target, the nearest drop site found when there is none.
void TRIBE_Action_Shepherd::takeAnimal(RGE_Static_Object *animal)
{
    RGE_Static_Object *unit = m_object;
    float sight = unit->m_master->m_lineOfSight;
    int left = (int)(animal->m_x - sight);
    RGE_Map *map = unit->m_owner->m_world->m_map;
    int right = (int)(sight + animal->m_x);
    int top = (int)(animal->m_y - sight);
    int bottom = (int)(sight + animal->m_y);
    if (top < 0)
        top = 0;
    if (right >= map->m_width)
        right = map->m_width - 1;
    if (bottom >= map->m_height)
        bottom = map->m_height - 1;
    if (animal->m_owner->m_index != 0) {
        if (left < 0)
            left = 0;
        for (int x = left; x <= right; x++) {
            for (int y = top; y <= bottom; y++) {
                if (animal->m_owner->m_visibleMap->get_visible(x, y) == 0xf) {
                    RGE_Tile *tile = &map->m_tileRows[y][x];
                    int count = tile->m_objectCount;
                    for (int i = 0; i < count; i++) {
                        RGE_Static_Object *other = tile->m_objectArray[i];
                        RGE_Master_Static_Object *master = other->m_master;
                        if (master->m_masterType == 'F' && other->m_owner == animal->m_owner && master->m_objectClass != 0x3a)
                            return;
                    }
                }
            }
        }
        unit = m_object;
    }
    animal->changeOwner(unit->m_owner);
    if (m_object->m_owner->isComputer() != 0) {
        RGE_Static_Object *site = m_target2;
        if (site == NULL) {
            RGE_Static_Object *self = m_object;
            setTarget2(self->m_owner->m_objects->findObject(0x6d, dropSiteOfHeld(), self->m_x, self->m_y, 1, 2, NULL));
            site = m_target2;
            if (site == NULL)
                return;
        }
        animal->moveTo(NULL, site->m_x, site->m_y, site->m_z);
    }
}

// 0x4c3a40
// The targets let go once gone, and the first once carried by another. By
// state: 1 done. 3 (stopped): every 10 s the notice 0x202 with the task's
// object. 4 (to the target): another player's that moved out of the player's
// sight let go, then by the move: there, at it (6); stuck, a computer's unit
// failed (0xd), another stopped; stopped, the target let go, to the place
// (0xb). 6: turned toward it, it takes (0xca) what holds anything or is a
// use of the unit; else let go, stopped. 0xca: no target, to a drop site (8)
// while it holds anything, else stopped; else the animals in sight taken;
// the target its own, taking (7). 7: another's, 0xca; further than a tile,
// to it (4); the task's rate taken from the target (all of it under the
// game's option +0x5d8), by the player's multiplier, up to what the unit
// carries (the master's +0x84) else to a drop site (8) unless that option;
// the target gone with nothing (slot 30); within half a unit of full, or the
// target empty and of no use, to a drop site. 8: after a pause, again; by
// the move: there, its sound, what it holds rounded and given to the player
// (the AI told), nothing held, then back to the target (the second let go),
// to the place (0xb, for a task that searches), or done (a computer's) or
// given up; 3 s of pause otherwise. 11, 15: to the place: there, stopped
// (11), done or given up (15); stuck, failed or stopped; stopped, again. 13
// (failed): the notice 0x1f9, done or given up, 3.
char TRIBE_Action_Shepherd::update()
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
    case 1:
        return 1;
    case 3:
        if (m_timer < 0.0) {
            RGE_Static_Object *unit = m_object;
            m_timer = unit->m_owner->m_world->m_worldTimeDeltaSeconds + m_timer;
            if (m_timer > 0.0) {
                m_timer = -10.0f;
                unit->notify(unit->m_id, unit->m_id, 0x202, 0x278, m_task->m_objectId, 0);
                return 0;
            }
        }
        return 0;
    case 4: {
        RGE_Static_Object *target = m_target;
        if (target != NULL && target->m_owner != m_object->m_owner
            && (target->m_x != m_targetX || target->m_y != m_targetY)
            && m_object->m_owner->m_visibleMap->get_visible((int)target->m_x, (int)target->m_y) != 0xf) {
            setTarget(NULL);
            setState(4);
        }
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 2:
            setState(6);
            return 0;
        case 3:
            if (m_object->m_owner->isComputer() == 1)
                setState(0xd);
            else
                setState(3);
            return 0;
        case 4:
        case 5:
            setTarget(NULL);
            setState(0xb);
            return 0;
        }
        return 0;
    }
    case 6: {
        if (m_target == NULL) {
            setState(3);
            return 0;
        }
        if (!static_cast<RGE_Moving_Object *>(m_object)->turnToward(m_target, 0.0f, 0.0f))
            return 0;
        RGE_Static_Object *target = m_target;
        if (target->m_heldAmount <= 0.0f && !m_object->vfunc_86(target->m_master->m_id)) {
            setTarget(NULL);
            setState(3);
            return 0;
        }
        setState(0xca);
        return 0;
    }
    case 7: {
        RGE_Static_Object *target = m_target;
        RGE_Static_Object *unit = m_object;
        if (target == NULL) {
            if (unit->m_heldAmount > 0.0f)
                setState(8);
            else
                setState(3);
            return 0;
        }
        if (target->m_owner != unit->m_owner) {
            setState(0xca);
            return 0;
        }
        float dx = target->m_x - unit->m_x;
        if (dx > 1.0f || dx < -1.0f)
            goto toTarget;
        float dy = target->m_y - unit->m_y;
        if (dy > 1.0f || dy < -1.0f)
            goto toTarget;
        RGE_Master_Static_Object *master = unit->m_master;
        RGE_Task *task = m_task;
        float taken = g_baseGame->instant_work != 0
                          ? target->m_heldAmount
                          : task->m_workValue1 * static_cast<RGE_Master_Action_Object *>(master)->m_workRate
                                * unit->m_owner->m_world->m_worldTimeDeltaSeconds;
        taken = target->m_heldAmount < taken ? target->m_heldAmount : taken;
        float multiplier = 1.0f;
        if (task->m_resourceMultiplier != -1) {
            multiplier = unit->m_owner->m_attributes[task->m_resourceMultiplier];
            master = unit->m_master;
        }
        float gained = multiplier * taken;
        float capacity = (float)master->m_attributeMaxAmount * multiplier;
        if (unit->m_heldAmount + gained > capacity) {
            if (g_game->instant_work == 0)
                goto toSite;
            float over = unit->m_heldAmount + gained - capacity;
            gained = gained - over;
            taken = taken - over / multiplier;
        }
        target->setHeldAmount(-taken, 1, 0);
        m_object->m_heldAttribute = m_target->m_heldAttribute;
        if (m_target->m_heldAmount <= 0.0f)
            m_target->kill();
        m_object->setHeldAmount(gained, 1, 0);
        float left = fabsf(m_object->m_heldAmount - capacity);
        if (!(0.5 > left)) {
            if (!(m_target->m_heldAmount <= 0.0f))
                return 0;
            if (m_object->vfunc_86(m_target->m_master->m_id))
                return 0;
        }
        goto toSite;
    }
    case 8: {
        if (m_timer < 0.0) {
            m_timer = m_object->m_owner->m_world->m_worldTimeDeltaSeconds + m_timer;
            if (m_timer > 0.0) {
                m_timer = 0.0f;
                setState(8);
            }
            return 0;
        }
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 2:
            break;
        case 3:
        case 4:
        case 5:
            m_timer = -3.0f;
            static_cast<RGE_Moving_Object *>(m_object)->clearCurrentSpeed();
            return 0;
        default:
            return 0;
        }
        if (m_target2 == NULL) {
            setState(8);
            return 0;
        }
        // The distance rounded to a float before the double compare, as
        // the executable stores it.
        float distance;
        distance = m_object->distance_squared_to(m_target2);
        if (distance > 1.0) {
            m_timer = -3.0f;
            static_cast<RGE_Moving_Object *>(m_object)->clearCurrentSpeed();
            return 0;
        }
        if (m_task->m_depositSound != NULL)
            m_task->m_depositSound->play(1, 0, 0, -1, -1);
        m_object->m_heldAmount = (float)(int)(m_object->m_heldAmount + 0.5f);
        RGE_Static_Object *unit = m_object;
        unit->m_owner->setAttribute(unit->m_heldAttribute, unit->m_heldAmount, 1);
        unit = m_object;
        unit->m_owner->resourceDroppedOff(unit->m_id, unit->m_heldAttribute, (int)unit->m_heldAmount);
        m_object->setHeldAttributeAndAmount(-1, 0.0f);
        if (m_target != NULL) {
            setTarget2(NULL);
            setState(4);
            return 0;
        }
        if (m_targetX != -1.0f && m_targetY != -1.0f && m_task->m_autoSearchTargets != 0) {
            setState(0xb);
            return 0;
        }
        if (m_object->m_owner->isComputer() == 1)
            setState(1);
        else
            setState(2);
        return 0;
    }
    case 0xb:
    case 0xf:
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 2:
        case 5:
            if (m_state == 0xb) {
                setState(3);
                return 0;
            }
            if (m_object->m_owner->isComputer() == 1)
                setState(1);
            else
                setState(2);
            return 0;
        case 3:
            if (m_object->m_owner->isComputer() == 1)
                setState(0xd);
            else
                setState(3);
            return 0;
        case 4:
            setTarget(NULL);
            if (m_state == 0xb)
                setState(0xb);
            else
                setState(0xf);
            return 0;
        }
        return 0;
    case 0xd: {
        RGE_Static_Object *unit = m_object;
        unit->notify(unit->m_id, unit->m_id, 0x1f9, 0x278, 0, 0);
        if (m_object->m_owner->isComputer() == 1)
            setState(1);
        else
            setState(2);
        return 3;
    }
    case 0xca:
        if (m_target == NULL) {
            if (m_object->m_heldAmount > 0.0f)
                setState(8);
            else
                setState(3);
            return 0;
        }
        takeAnimalsInSight();
        if (m_target->m_owner == m_object->m_owner)
            setState(7);
        return 0;
    }
    return 0;
toSite:
    setState(8);
    return 0;
toTarget:
    setState(4);
    return 0;
}

// 0x4c42c0
// A new target: none, to the place (0xf). The same while going to it, at it
// or taking it (4, 6, 7): nothing. A drop site of its own for what it holds:
// there (8). Anything else: its place, the second target let go, what it
// holds dropped unless the same, to it (4). 1. Same 1.0
// (the target's branch first, as tact_rep.cpp's).
int TRIBE_Action_Shepherd::retarget(RGE_Static_Object *target, float x, float y, float z)
{
    if (target != NULL) {
        if (target != m_target || (m_state != 4 && m_state != 6 && m_state != 7)) {
            int site = dropSiteOfHeld();
            int master;
            if (target->m_owner == m_object->m_owner && ((master = target->m_master->m_id) == 0x6d || master == site)) {
                m_timer = 0.0f;
                setTarget(NULL);
                m_targetX = -1.0f;
                m_targetY = -1.0f;
                m_targetZ = -1.0f;
                setTarget2(target);
                setState(8);
                return 1;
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
    } else {
        m_targetX = x;
        m_targetY = y;
        m_targetZ = z;
        setTarget(NULL);
        setState(0xf);
    }
    return 1;
}

// The linker kept one body for this and the saves of the action's only
// (0x4be690, tact_drel.cpp's TRIBE_Action_Deliver_Relic::save).
Result TRIBE_Action_Shepherd::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action::save(stream));
    return Result();
}

// Slot 11: given up (2); 1 (the linker's one body of this form, 0x4a6200,
// act_tow.cpp).
int TRIBE_Action_Shepherd::stop()
{
    setState(2);
    return 1;
}
