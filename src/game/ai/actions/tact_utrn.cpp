// tact_utrn.cpp: TRIBE_Action_Unit_Transform (tribeactions.h; the file's
// name is provisional): a unit walks to a town centre, goes in and becomes
// another master. Reconstructed.

#include "game/ai/actions/tribeactions.h"
#include "t_c_obj.h"
#include "obj_list.h"
#include "m_s_obj.h"
#include "game/world/worldplayerbase.h"
#include "game/baseworld.h"
#include "game/ai/actions/rgeactions.h"

#include "Decomp/Placeholders.h"
#include "game/ai/unitaimodule.h"
#include "stat_obj.h"
#include "engine/serialize/stream.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// 0x4c72b0
TRIBE_Action_Unit_Transform::TRIBE_Action_Unit_Transform(RGE_Static_Object *unit, int master) : RGE_Action(unit, 1)
{
    m_actionType = 0x86;
    m_master = master;
    if (m_object->getUnitAI() != NULL) {
        m_object->getUnitAI()->setOrder(0x2db, 1);
        m_object->getUnitAI()->setCurrentAction(0x277);
    }
}

// 0x4c7350
// The action's read's result is copied onto itself (a copy, then the
// assignment).
TRIBE_Action_Unit_Transform::TRIBE_Action_Unit_Transform(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    *result = Result(*result);
    if (result->failure == NULL) {
        m_actionType = 0x86;
        *result = stream->Read(&m_master, 4);
    }
}

// 0x4c74e0, 0x4c7560 (deleting)
TRIBE_Action_Unit_Transform::~TRIBE_Action_Unit_Transform()
{
    if (m_object->getUnitAI() != NULL)
        m_object->notify(m_object->m_id, m_object->m_id, 0x1fa, 0x277, 0, 0);
}

// The linker kept one body for this and the saves of the same form
// (0x4a9460, act_entr.cpp's RGE_Action_Enter::save): the action's, then +0x40.
Result TRIBE_Action_Unit_Transform::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action::save(stream));
    RESULT_CHECK(stream->Write(&m_master, 4));
    return Result();
}

// The linker kept one body for this and TRIBE_Action_Build's slot 7
// (0x4b3c70, tact_bld.cpp): to the target (4) when made first with one,
// else stopped (3).
void TRIBE_Action_Unit_Transform::onMadeFirst(unsigned char first)
{
    if (first) {
        if (m_target != NULL)
            setState(4);
        else
            setState(3);
    }
    else {
        setState(3);
    }
}

// The linker kept one body for this and the other slots 11 of its form
// (0x4a6200, act_tow.cpp): given up (2); 1.
int TRIBE_Action_Unit_Transform::stop()
{
    setState(2);
    return 1;
}

// 0x4c7590
// The sub-actions dropped and the state kept. 1 and 0xd: standing. 2 (given
// up): standing, the targets and the place let go. 3: the nearest town
// centre the target, and to it (4); none, given up. 4: to the target. 0xb: to
// the place. A move not made: failed (0xd).
void TRIBE_Action_Unit_Transform::setState(unsigned char state)
{
    m_subActions->removeAll();
    m_state = state;
    RGE_Action *action;
    switch (state) {
    case 1:
    case 0xd:
        m_object->new_sprite(m_object->m_master->m_standingSprite);
        return;
    default:
        return;
    case 2:
        m_object->new_sprite(m_object->m_master->m_standingSprite);
        setTarget(NULL);
        setTarget2(NULL);
        m_targetX = -1.0f;
        m_targetY = -1.0f;
        m_targetZ = -1.0f;
        return;
    case 3: {
        RGE_Static_Object *unit = m_object;
        setTarget(unit->m_owner->m_objects->findObject(0x6d, unit->m_x, unit->m_y, 1, 2, unit));
        if (m_target != NULL) {
            setState(4);
            return;
        }
        setState(2);
        return;
    }
    case 4: {
        RGE_Static_Object *target = m_target;
        if (target != NULL) {
            m_targetX = target->m_x;
            m_targetY = target->m_y;
            m_targetZ = target->m_z;
        }
        action = new RGE_Action_Move_To(m_object, m_target, 0.0f, NULL);
        break;
    }
    case 0xb:
        action = new RGE_Action_Move_To(m_object, m_targetX, m_targetY, m_targetZ, 0.0f, NULL);
        break;
    }
    if (action == NULL) {
        setState(0xd);
        return;
    }
    action->setSubActionValue(1);
    m_subActions->addAction(action);
}

// 0x4c7800
// A target gone, let go, and stopped (3) unless given up; a second target
// gone, let go. 1: done. 4: the move over, at it (6); failed, stopped; the
// target gone, let go, to the place (0xb). 6: once the town centre takes
// the unit in (its slot 56), the unit's +0x1a8 5, in (slot 57), done, and it
// becomes the master (slot 24). 0xb: the move over or failed, stopped; its
// target gone, let go, the move again. 0xd: given up; 3.
char TRIBE_Action_Unit_Transform::update()
{
    if (m_targetId != -1 && m_object->m_owner->m_world->getObject(m_targetId) == NULL) {
        setTarget(NULL);
        if (m_state != 2)
            goto stopped;
    }
    if (m_target2Id != -1 && m_object->m_owner->m_world->getObject(m_target2Id) == NULL)
        setTarget2(NULL);
    switch (m_state) {
    case 1:
        return 1;
    case 4:
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 2:
            setState(6);
            return 0;
        case 3:
            goto stopped;
        case 4:
        case 5:
            goto toPlace;
        }
        break;
    case 6:
        if (m_target == NULL)
            goto stopped;
        if (m_target->hasRoomFor(NULL)) {
            static_cast<TRIBE_Combat_Object *>(m_object)->m_raiderBuildCountdown = 5;
            m_object->enterCarrier(m_target, 0);
            setState(1);
            m_object->changeMaster(m_object->m_owner->m_masterObjects[m_master]);
            return 1;
        }
        break;
    case 0xb:
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 2:
        case 3:
        case 5:
            goto stopped;
        case 4:
            goto toPlace;
        }
        break;
    case 0xd:
        setState(2);
        return 3;
    }
    return 0;
toPlace:
    setTarget(NULL);
    setState(0xb);
    return 0;
stopped:
    setState(3);
    return 0;
}
