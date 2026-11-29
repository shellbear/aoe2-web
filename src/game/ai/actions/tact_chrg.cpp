// tact_chrg.cpp: TRIBE_Action_Charge (tribeactions.h; the file's name is
// provisional): a run at the target, then a hit. Reconstructed.

#include "game/ai/actions/tribeactions.h"
#include "game/world/worldplayerbase.h"
#include "game/baseworld.h"
#include "game/ai/actions/rgeactions.h"
#include "stat_obj.h"
#include "tmasterobject.h"
#include "m_s_obj.h"
#include "masterobject.h"
#include "comb_obj.h"
#include "move_obj.h"
#include "rgesound.h"

#include "Decomp/Placeholders.h"
#include "engine/serialize/stream.h"

// 0x4b7370
TRIBE_Action_Charge::TRIBE_Action_Charge(RGE_Static_Object *unit, RGE_Static_Object *target) : RGE_Action(unit, 1)
{
    m_actionType = 0x85;
    if (target != NULL) {
        setTarget(target);
        m_targetX = -1.0f;
        m_targetY = -1.0f;
        m_targetZ = -1.0f;
    }
}

// 0x4b7400
TRIBE_Action_Charge::TRIBE_Action_Charge(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    m_actionType = 0x85;
}

// The compiler's in the executable (0x4a5a70 deleting, folded); written out
// of line for the browser's virtual table.
TRIBE_Action_Charge::~TRIBE_Action_Charge()
{
}

// The linker kept one body for this and TRIBE_Action_Artifact's save
// (0x4b2c60, tact_art.cpp): the action's only.
Result TRIBE_Action_Charge::save(Stream *stream)
{
    Result result = RGE_Action::save(stream);
    if (result.failure)
        return result;
    result.inspected = true;
    return Result();
}

// 0x4b7470
// Made: to the target (4), failed (0xd) with none (the argument isn't read).
void TRIBE_Action_Charge::onMadeFirst(unsigned char first)
{
    if (m_target != NULL) {
        setState(4);
        return;
    }
    setState(0xd);
}

// 0x4b7490
// The master's special graphic, else its walking sprite.
RGE_Sprite *TRIBE_Action_Charge::getChargeSprite()
{
    TRIBE_Master_Combat_Object *master = static_cast<TRIBE_Master_Combat_Object *>(m_object->m_master);
    int sprite = master->m_specialGraphic;
    if (sprite >= 0)
        return m_object->m_owner->m_world->m_sprites[sprite].pointer;
    return master->m_walkingSprite;
}

// 0x4b74c0
RGE_Sprite *TRIBE_Action_Charge::getWalkSprite()
{
    return static_cast<RGE_Master_Moving_Object *>(m_object->m_master)->m_walkingSprite;
}

// 0x4b74d0
// The sub-actions dropped and the state kept. 4: walking to within 2 of the
// target. 100: charging onto it (the special graphic, no range). 6: the
// charge's hit (slot 211), done, and the unit's slot 44 told of the target.
// A move not made: failed (0xd).
void TRIBE_Action_Charge::setState(unsigned char state)
{
    m_subActions->removeAll();
    m_state = state;
    RGE_Action *action;
    if (state == 4) {
        action = new RGE_Action_Move_To(m_object, m_target, 2.0f, getWalkSprite());
    }
    else if (state == 6) {
        static_cast<RGE_Combat_Object *>(m_object)->launchAttackOnObject(m_target, m_object);
        setState(1);
        RGE_Static_Object *target = m_target;
        m_object->workOn(target, target->m_x, target->m_y, target->m_z);
        return;
    }
    else if (state == 100) {
        action = new RGE_Action_Move_To(m_object, m_target, 0.0f, getChargeSprite());
    }
    else {
        return;
    }
    if (action == NULL) {
        setState(0xd);
        return;
    }
    action->setSubActionValue(1);
    m_subActions->addAction(action);
}

// 0x4b7660
// The target gone or dead past 6, let go. 1: done. 0xd: failed (3). 4 and
// 100: the half-second wait after a failed move counted down, then the state
// again (failed with no target); the move over: on to the charge (100), or
// the hit (6) from a charge; failed or gone, the wait; the target gone, let
// go, failed.
char TRIBE_Action_Charge::update()
{
    if (m_targetId != -1 && m_object->m_owner->m_world->getObject(m_targetId) == NULL)
        setTarget(NULL);
    if (m_target != NULL && m_target->m_state >= 7)
        setTarget(NULL);
    switch (m_state) {
    case 4:
        if (m_timer < 0.0) {
            m_timer = m_object->m_owner->m_world->m_worldTimeDeltaSeconds + m_timer;
            if (m_timer > 0.0) {
                m_timer = 0.0f;
                if (m_target != NULL) {
                    setState(4);
                    return 0;
                }
                setState(0xd);
                return 0;
            }
        }
        else {
            switch ((unsigned char)m_subActions->update()) {
            case 3:
            case 4:
                m_timer = -0.5f;
                return 0;
            case 1:
            case 2:
                setState(100);
                return 0;
            case 5:
                goto lost;
            }
        }
        break;
    case 100:
        if (m_timer < 0.0) {
            m_timer = m_object->m_owner->m_world->m_worldTimeDeltaSeconds + m_timer;
            if (m_timer > 0.0) {
                m_timer = 0.0f;
                if (m_target != NULL) {
                    setState(100);
                    return 0;
                }
                setState(0xd);
                return 0;
            }
        }
        else {
            switch ((unsigned char)m_subActions->update()) {
            case 3:
            case 4:
                m_timer = -0.5f;
                return 0;
            case 5:
            lost:
                setTarget(NULL);
                setState(0xd);
                return 0;
            case 1:
            case 2:
                setState(6);
                return 0;
            }
        }
        break;
    case 1:
        return 1;
    case 0xd:
        return 3;
    }
    return 0;
}
