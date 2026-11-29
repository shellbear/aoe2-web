// tact_drel.cpp: TRIBE_Action_Deliver_Relic (tribeactions.h; the file's name
// is provisional): a monk taking a relic to a monastery. Reconstructed.

#include "game/ai/actions/tribeactions.h"

#include "game/ai/unitaimodule.h"
#include "game/ai/actions/act_list.h"
#include "game/ai/actions/rgeactions.h"
#include "game/baseworld.h"
#include "game/world/worldplayer.h"
#include "game/world/worldplayerbase.h"
#include "m_s_obj.h"
#include "rgesound.h"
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

// 0x4be370
TRIBE_Action_Deliver_Relic::TRIBE_Action_Deliver_Relic(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target) : RGE_Action(unit, 1)
{
    m_actionType = 0x88;
    m_task = task;
    if (target != NULL) {
        setTarget(target);
        m_targetX = -1.0f;
        m_targetY = -1.0f;
        m_targetZ = -1.0f;
    }
    if (m_object->getUnitAI() != NULL) {
        m_object->getUnitAI()->setOrder(0x2db, 1);
        m_object->getUnitAI()->setCurrentAction(0x277);
    }
}

// 0x4be440
// The action's read's result is copied onto itself (a copy, then the
// assignment).
TRIBE_Action_Deliver_Relic::TRIBE_Action_Deliver_Relic(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    *result = Result(*result);
    if (result->failure == NULL) {
        m_actionType = 0x88;
        if (m_object->getUnitAI() != NULL) {
            m_object->getUnitAI()->setOrder(0x2db, 1);
            m_object->getUnitAI()->setCurrentAction(0x277);
        }
    }
}

// 0x4be570, 0x4be5f0 (deleting)
TRIBE_Action_Deliver_Relic::~TRIBE_Action_Deliver_Relic()
{
    if (m_object->getUnitAI() != NULL)
        m_object->notify(m_object->m_id, m_object->m_id, 0x1fa, 0x277, 0, 0);
}

// 0x4be690
// The action's only (Pickup_Relic's and Shepherd's slot 5 are this body).
Result TRIBE_Action_Deliver_Relic::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action::save(stream));
    return Result();
}

// Slot 11: given up (2); 1 (the linker's one body of this form, 0x4a6200,
// act_tow.cpp).
int TRIBE_Action_Deliver_Relic::stop()
{
    setState(2);
    return 1;
}

// 0x4be620
// Made: to the monastery (4).
void TRIBE_Action_Deliver_Relic::onMadeFirst(unsigned char first)
{
    setState(4);
}

// 0x4be630
RGE_Sprite *TRIBE_Action_Deliver_Relic::getMoveSprite()
{
    return m_task->m_movingSprite;
}

// 0x4be640
// Slots 12 and 13: another monastery (master 0x68) the target, to it (4), 1;
// anything else failed (0xd), 0.
int TRIBE_Action_Deliver_Relic::offerTarget(RGE_Static_Object *target, float x, float y, float z)
{
    if (target != NULL && target->m_master->m_id == 0x68) {
        if (target != m_target) {
            setTarget(target);
            setState(4);
        }
        return 1;
    }
    setState(0xd);
    return 0;
}

// Slot 13: slot 12's body.
int TRIBE_Action_Deliver_Relic::retarget(RGE_Static_Object *target, float x, float y, float z)
{
    return TRIBE_Action_Deliver_Relic::offerTarget(target, x, y, z);
}

// 0x4be7e0
// To it (4): a move to a monastery without range; none or no move: failed.
void TRIBE_Action_Deliver_Relic::setState(unsigned char state)
{
    m_subActions->removeAll();
    m_state = state;
    if (state == 4) {
        if (m_target != NULL && m_target->m_master->m_id == 0x68) {
            RGE_Action *action = new RGE_Action_Move_To(m_object, m_target, 0.0f, getMoveSprite());
            if (action != NULL) {
                action->setSubActionValue(1);
                m_subActions->addAction(action);
                return;
            }
        }
        setState(0xd);
    }
}

// 0x4be8d0
// The targets gone or dead past 6, let go. 1: done. 4: no monastery, failed;
// the half-second wait after a failed move counted down, then again; the
// move over, at it (6); failed, the wait; its target gone, let go, failed.
// 6: a monastery built: a relic (master 0x11d, Gaia's) made at the unit and
// put into it, sound 408 from the unit's place, and the unit becomes master
// 125. 0xd: the AI told (0x1f9, 0x267), given up; 3.
char TRIBE_Action_Deliver_Relic::update()
{
    if (m_targetId != -1 && m_object->m_owner->m_world->getObject(m_targetId) == NULL)
        setTarget(NULL);
    if (m_target2Id != -1 && m_object->m_owner->m_world->getObject(m_target2Id) == NULL)
        setTarget2(NULL);
    if (m_target != NULL && m_target->m_state >= 7)
        setTarget(NULL);
    if (m_target2 != NULL && m_target2->m_state >= 7)
        setTarget2(NULL);
    switch (m_state) {
    case 1:
        return 1;
    case 4:
        if (m_target == NULL || m_target->m_master->m_id != 0x68)
            goto failed;
        if (m_timer < 0.0) {
            m_timer = m_object->m_owner->m_world->m_worldTimeDeltaSeconds + m_timer;
            if (m_timer > 0.0) {
                m_timer = 0.0f;
                setState(4);
            }
            return 0;
        }
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 2:
            setState(6);
            return 0;
        case 3:
        case 4:
            m_timer = -0.5f;
            return 0;
        case 5:
            setTarget(NULL);
            goto failed;
        }
        break;
    case 6:
        if (m_target != NULL && m_target->m_state == 2) {
            RGE_Static_Object *unit = m_object;
            RGE_Static_Object *relic = unit->m_owner->m_world->m_players[0]->createObject(0x11d, unit->m_x, unit->m_y, unit->m_z, 0);
            relic->enterCarrier(m_target, 0);
            int pan;
            int volume;
            if (m_object->getSoundPlace(&pan, &volume)) {
                RGE_Sound *sound = static_cast<RGE_Sound *>(m_object->m_owner->m_world->m_sounds[408].pointer);
                if (sound != NULL)
                    sound->play(1, pan, volume, -1, -1);
            }
            m_object->changeMaster(m_object->m_owner->m_masterObjects[125]);
            return 0;
        }
        break;
    case 0xd: {
        RGE_Static_Object *unit = m_object;
        unit->notify(unit->m_id, unit->m_id, 0x1f9, 0x267, 0, 0);
        setState(2);
        return 3;
    }
    }
    return 0;
failed:
    setState(0xd);
    return 0;
}
