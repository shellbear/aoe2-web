// tact_cap.cpp: TRIBE_Action_Capture (tribeactions.h; the file's name is
// provisional). Reconstructed whole (its load is the base's): a unit goes to
// an object, takes it up and carries it to one of its owner's town centres
// (master 0x6d), where it puts it down as that owner's.

#include "game/ai/actions/tribeactions.h"

#include "game/ai/actions/act_list.h"
#include "game/ai/actions/rgeactions.h"
#include "game/ai/unitaimodule.h"
#include "game/baseworld.h"
#include "game/world/worldplayerbase.h"
#include "aspritelist.h"
#include "m_s_obj.h"
#include "masterobject.h"
#include "move_obj.h"
#include "obj_list.h"
#include "stat_obj.h"
#include "t_b_obj.h"
#include "engine/render/sprite.h"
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

// 0x4b4ce0
TRIBE_Action_Capture::TRIBE_Action_Capture(RGE_Static_Object *unit, RGE_Static_Object *target) : RGE_Action(unit, 1)
{
    m_actionType = 0x87;
    setTarget(target);
}

// 0x4b4d50
TRIBE_Action_Capture::TRIBE_Action_Capture(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    m_actionType = 0x87;
}

// 0x4b4dc0, 0x4b4e10 (deleting)
TRIBE_Action_Capture::~TRIBE_Action_Capture()
{
}

// 0x4b4e40
// A unit that carries (held attribute 0x39): what it carries put down round
// it, the first told to go to a town centre of its owner's (master 0x6d) or
// any built one of group 3; if it could not be put down, each carried one,
// from the last, out of the unit and let go (slots 58 and 29). Either way the
// held attribute given up (slot 35).
void TRIBE_Action_Capture::dropCarried()
{
    RGE_Static_Object *unit = m_object;
    if (unit->m_heldAttribute == 0x39) {
        RGE_Static_Object *first;
        if (unit->m_carried != NULL && unit->m_carried->m_count > 0)
            first = unit->m_carried->m_objects[0];
        else
            first = NULL;
        if (unit->unloadCarried(-1)) {
            if (first != NULL) {
                RGE_Static_Object *place = first->m_owner->m_objects->findObject(0x6d, -1.0f, -1.0f, 0, 0, NULL);
                if (place == NULL)
                    place = first->m_owner->m_objects->findByGroup(3, -1.0f, -1.0f, 0, 2, NULL);
                if (place != NULL) {
                    first->vfunc_83(1);
                    first->interactWith(NULL, place->m_x, place->m_y, 0.0f);
                }
            }
        } else if (m_object->m_carried != NULL && m_object->m_carried->m_count > 0) {
            for (int i = m_object->m_carried->m_count - 1; i >= 0; i--) {
                RGE_Static_Object *carried = m_object->m_carried->m_objects[i];
                carried->leaveCarrier();
                carried->flagForDeletion();
            }
        }
    }
    m_object->setHeldAttributeAndAmount(-1, 0.0f);
}

// 0x4b4f60
// Made first: with no target, failed (0xd). The unit's AI told the order
// 0x2db and the action 0x277. The target one of its owner's town centres
// (or an annex of one) and the unit carrying (held attribute 0x39): it
// becomes the second target and the unit carries it there (8). Otherwise
// what it carries dropped, to the target (4).
void TRIBE_Action_Capture::onMadeFirst(unsigned char first)
{
    if (!first)
        return;
    if (m_target == NULL) {
        setState(0xd);
        return;
    }
    if (m_object->getUnitAI() != NULL) {
        m_object->getUnitAI()->setOrder(0x2db, 1);
        m_object->getUnitAI()->setCurrentAction(0x277);
    }
    RGE_Static_Object *target = m_target;
    RGE_Static_Object *head = target;
    if (target->m_master->m_masterType == 'P' && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
        head = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding;
    if (target->m_owner == m_object->m_owner && head->m_master->m_id == 0x6d && m_object->m_heldAttribute == 0x39) {
        setTarget2(target);
        setTarget(NULL);
        setState(8);
        return;
    }
    dropCarried();
    setState(4);
}

// 0x439d50 (the linker's one body for functions that return 0)
// No sprite of its own to carry with: the master's are used.
RGE_Sprite *TRIBE_Action_Capture::getOwnSprite()
{
    return NULL;
}

// 0x4b5030
// The sprite to move with: the unit's master's walking sprite.
RGE_Sprite *TRIBE_Action_Capture::getMoveSprite()
{
    RGE_Sprite *sprite = getOwnSprite();
    if (sprite == NULL)
        sprite = static_cast<RGE_Master_Moving_Object *>(m_object->m_master)->m_walkingSprite;
    return sprite;
}

// 0x4b5050
// The sprite to stand with: the unit's master's standing sprite.
RGE_Sprite *TRIBE_Action_Capture::getIdleSprite()
{
    RGE_Sprite *sprite = getOwnSprite();
    if (sprite == NULL)
        sprite = m_object->m_master->m_standingSprite;
    return sprite;
}

// 0x4b5070
// The sprite to take an object up with: the unit's master's attack sprite.
RGE_Sprite *TRIBE_Action_Capture::getTakeSprite()
{
    return static_cast<RGE_Master_Combat_Object *>(m_object->m_master)->m_attackSprite;
}

// 0x4b5080
// A new target: one of its owner's town centres (or an annex of one) while
// carrying (held attribute 0x39), it is the second target and the unit
// carries it there (8); else the target let go, to the place (0xb). 1.
int TRIBE_Action_Capture::offerTarget(RGE_Static_Object *target, float x, float y, float z)
{
    if (target != NULL) {
        RGE_Static_Object *head = target;
        if (target->m_master->m_masterType == 'P'
            && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
            head = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding;
        if (target->m_owner == m_object->m_owner && head->m_master->m_id == 0x6d
            && m_object->m_heldAttribute == 0x39) {
            setTarget(NULL);
            setTarget2(target);
            setState(8);
            return 1;
        }
    }
    setTarget(NULL);
    m_targetX = x;
    m_targetY = y;
    m_targetZ = z;
    setState(0xb);
    return 1;
}

// 0x4b5120
// The action's, passed on.
Result TRIBE_Action_Capture::save(Stream *stream)
{
    return RGE_Action::save(stream);
}

// 0x4b5180
// Any state: the moves under way given up. Done, failed, stopped (1, 0xd,
// 0xe): standing. Given up (2): standing while carrying, else failed. To the
// target (4): its place kept, a move to it within 0.2; none possible, the
// notice 0x1f9 to itself and failed. Coming (6): the moving sprite. Taking
// (7): the taking sprite. Carrying (8): the target let go; while carrying,
// the nearest built town centre of its owner's is the second target and a
// move to it within 0.2 (the timer cleared); none possible, given up. To the
// place (0xb): a move there within 0.2; none possible, given up.
void TRIBE_Action_Capture::setState(unsigned char state)
{
    m_subActions->removeAll();
    m_state = state;
    RGE_Action *move;
    switch (state) {
    case 4:
        if (m_target != NULL) {
            m_targetX = m_target->m_x;
            m_targetY = m_target->m_y;
            m_targetZ = m_target->m_z;
            move = new RGE_Action_Move_To(m_object, m_target, 0.2f, getMoveSprite());
            if (move != NULL) {
            made:
                move->setSubActionValue(1);
                m_subActions->addAction(move);
                return;
            }
        }
        if (m_object->getUnitAI() != NULL)
            m_object->notify(m_object->m_id, m_object->m_id, 0x1f9, 0x277, 0, 0);
        setState(0xd);
        return;
    case 6:
        m_object->new_sprite(getMoveSprite());
        return;
    case 7:
        m_object->new_sprite(getTakeSprite());
        return;
    case 8:
        setTarget(NULL);
        if (m_object->m_heldAttribute == 0x39) {
            setTarget2(m_object->m_owner->m_objects->findObject(0x6d, -1, m_object->m_x, m_object->m_y, 1, 2, NULL));
            if (m_target2 != NULL) {
                move = new RGE_Action_Move_To(m_object, m_target2, 0.2f, getMoveSprite());
                if (move != NULL) {
                    move->setSubActionValue(1);
                    m_subActions->addAction(move);
                    m_timer = 0.0f;
                    return;
                }
            }
        }
        break;
    case 0xb:
        move = new RGE_Action_Move_To(m_object, m_targetX, m_targetY, m_targetZ, 0.2f, getMoveSprite());
        if (move != NULL)
            goto made;
        break;
    case 2:
        if (m_object->m_heldAttribute == 0x39) {
            m_object->new_sprite(getIdleSprite());
            return;
        }
        setState(0xd);
        return;
    case 1:
    case 0xd:
    case 0xe:
        m_object->new_sprite(getIdleSprite());
        return;
    default:
        return;
    }
    setState(2);
}

// 0x4b54f0
// Told to stop: the notice 0x1f9 to itself (a unit with an AI), done (1). 1.
int TRIBE_Action_Capture::stop()
{
    if (m_object->getUnitAI() != NULL)
        m_object->notify(m_object->m_id, m_object->m_id, 0x1f9, 0x277, 0, 0);
    setState(1);
    return 1;
}

// 0x4b5530
// First: a target gone from the world, dead (state 7 up) or carried by
// another, let go; a second target gone or dead, let go. By state: done (1,
// 1). To the target (4): none, failed; the move over (1, 2), coming (6); not
// made (3 to 5), failed. Coming (6): none, failed; turned toward it, taking
// (7). Taking (7): none, failed; not carried yet, taken into the unit (slot
// 57), the held attribute 0x39 (slot 35), or failed if it would not go; once
// carried, when its sprite has run through or does not run once, carrying
// (8). Carrying (8): no town centre, the notice 0x1f9 from a unit with an AI
// and carrying again; the timer running out, carrying again; the move over
// (1, 2), what it carries put down as that centre's owner's (slot 20), the
// target let go, the held attribute given up, the notice 0x1fa, done (1); not
// made (3 to 5), three seconds on the timer and the unit's way cleared. To
// the place (0xb): the move over or not made (1 to 5), failed. Failed (0xd):
// 3. A failure's notice 0x1f9 from a unit with an AI.
char TRIBE_Action_Capture::update()
{
    if (m_targetId != -1 && m_object->m_owner->m_world->getObject(m_targetId) == NULL)
        setTarget(NULL);
    if (m_target != NULL && m_target->m_state >= 7)
        setTarget(NULL);
    if (m_target != NULL && m_target->m_carrier != NULL && m_target->m_carrier != m_object)
        setTarget(NULL);
    if (m_target2Id != -1 && m_object->m_owner->m_world->getObject(m_target2Id) == NULL)
        setTarget2(NULL);
    if (m_target2 != NULL && m_target2->m_state >= 7)
        setTarget2(NULL);
    switch (m_state) {
    case 0xb:
        if ((unsigned char)(m_subActions->update() - 1) <= 4)
            goto failed;
        return 0;
    case 4:
        if (m_target == NULL)
            goto failed;
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 2:
            setState(6);
            return 0;
        case 3:
        case 4:
        case 5:
            goto failed;
        }
        return 0;
    case 6:
        if (m_target == NULL)
            goto failed;
        if (static_cast<RGE_Moving_Object *>(m_object)->turnToward(m_target, 0.0f, 0.0f))
            setState(7);
        return 0;
    case 7:
        if (m_target == NULL)
            goto failed;
        if (m_target->m_carrier == NULL) {
            m_target->enterCarrier(m_object, 0);
            if (m_target->m_carrier != m_object)
                goto failed;
            m_object->setHeldAttributeAndAmount(0x39, 1.0f);
            return 0;
        }
        if (m_object->m_spriteList->hasLooped(m_object->m_sprite) != 1 && (m_object->m_sprite->m_sequenceType & 1))
            return 0;
        goto carry;
    case 8:
        if (m_target2 == NULL) {
            if (m_object->getUnitAI() == NULL)
                goto carry;
            m_object->notify(m_object->m_id, m_object->m_id, 0x1f9, 0x277, 0, 0);
            setState(8);
            return 0;
        }
        if (m_timer > 0.0f) {
            m_timer = m_timer - m_object->m_owner->m_world->m_worldTimeDeltaSeconds;
            if (0.0f >= m_timer)
                goto carry;
        }
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 2: {
            ObjectArray *carried = m_object->m_carried;
            if (carried == NULL || carried->m_count <= 0)
                goto failed;
            m_target = carried->m_objects[0];
            if (m_target == NULL)
                goto failed;
            if (m_object->unloadCarried(-1))
                m_target->changeOwner(m_object->m_owner);
            setTarget(NULL);
            m_object->setHeldAttributeAndAmount(-1, 0.0f);
            if (m_object->getUnitAI() != NULL)
                m_object->notify(m_object->m_id, m_object->m_id, 0x1fa, 0x277, 0, 0);
            setState(1);
            return 0;
        }
        case 3:
        case 4:
        case 5:
            m_timer = 3.0f;
            static_cast<RGE_Moving_Object *>(m_object)->clearCurrentSpeed();
            return 0;
        }
        return 0;
    case 1:
        return 1;
    case 0xd:
        return 3;
    }
    return 0;
carry:
    setState(8);
    return 0;
failed:
    if (m_object->getUnitAI() != NULL)
        m_object->notify(m_object->m_id, m_object->m_id, 0x1f9, 0x277, 0, 0);
    setState(0xd);
    return 0;
}

// 0x4b5890
// A new target: none, 0. The same one while going to it, coming or taking
// (4, 6, 7), or the second target while carrying (8): 1. Else one of its
// owner's town centres (or an annex of one) while carrying (held attribute
// 0x39): it is the second target, carrying (8); 1. Any other: 0.
int TRIBE_Action_Capture::retarget(RGE_Static_Object *target, float x, float y, float z)
{
    if (target == NULL)
        return 0;
    if ((target != m_target || (m_state != 4 && m_state != 6 && m_state != 7))
        && (target != m_target2 || m_state != 8)) {
        RGE_Static_Object *head = target;
        if (target->m_master->m_masterType == 'P'
            && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
            head = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding;
        if (target->m_owner != m_object->m_owner)
            return 0;
        if (head->m_master->m_id != 0x6d)
            return 0;
        if (m_object->m_heldAttribute != 0x39)
            return 0;
        setTarget(NULL);
        setTarget2(target);
        setState(8);
    }
    return 1;
}
