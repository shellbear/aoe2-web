// tact_prel.cpp: TRIBE_Action_Pickup_Relic (tribeactions.h; the file's name
// is provisional): a monk picking a relic up. Reconstructed.

#include "game/ai/actions/tribeactions.h"

#include "game/ai/unitaimodule.h"
#include "game/ai/actions/act_list.h"
#include "game/ai/actions/rgeactions.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "game/world/worldplayer.h"
#include "game/world/worldplayerbase.h"
#include "m_s_obj.h"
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

// 0x4bfb70
TRIBE_Action_Pickup_Relic::TRIBE_Action_Pickup_Relic(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target) : RGE_Action(unit, 1)
{
    m_actionType = 0x84;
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

// 0x4bfc40
// The action's read's result is copied onto itself (a copy, then the
// assignment).
TRIBE_Action_Pickup_Relic::TRIBE_Action_Pickup_Relic(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    *result = Result(*result);
    if (result->failure == NULL) {
        m_actionType = 0x84;
        if (m_object->getUnitAI() != NULL) {
            m_object->getUnitAI()->setOrder(0x2db, 1);
            m_object->getUnitAI()->setCurrentAction(0x277);
        }
    }
}

// 0x4bfd70, 0x4bfdf0 (deleting)
TRIBE_Action_Pickup_Relic::~TRIBE_Action_Pickup_Relic()
{
    if (m_object->getUnitAI() != NULL)
        m_object->notify(m_object->m_id, m_object->m_id, 0x1fa, 0x277, 0, 0);
}

// The linker kept one body for this and the saves of the action's only
// (0x4be690, tact_drel.cpp's TRIBE_Action_Deliver_Relic::save).
Result TRIBE_Action_Pickup_Relic::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action::save(stream));
    return Result();
}

// Slot 11: given up (2); 1 (the linker's one body of this form, 0x4a6200,
// act_tow.cpp).
int TRIBE_Action_Pickup_Relic::stop()
{
    setState(2);
    return 1;
}

// Slot 7: to the relic (4): TRIBE_Action_Deliver_Relic's body (0x4be620).
void TRIBE_Action_Pickup_Relic::onMadeFirst(unsigned char first)
{
    setState(4);
}

// 0x4bfe20
// Slots 12 and 13: another relic (class 0x2a) the target, to it (4); anything
// else failed (0xd). 1.
int TRIBE_Action_Pickup_Relic::offerTarget(RGE_Static_Object *target, float x, float y, float z)
{
    if (target == NULL || target->m_master->m_objectClass != 0x2a) {
        setState(0xd);
    }
    else if (target != m_target) {
        setTarget(target);
        setState(4);
        return 1;
    }
    return 1;
}

// Slot 13: slot 12's body.
int TRIBE_Action_Pickup_Relic::retarget(RGE_Static_Object *target, float x, float y, float z)
{
    return TRIBE_Action_Pickup_Relic::offerTarget(target, x, y, z);
}

// 0x4bfe70
// To it (4): a move to a relic without range, with the task's moving sprite
// (TRIBE_Action_Deliver_Relic's getter, 0x4be630); none or no move: failed.
void TRIBE_Action_Pickup_Relic::setState(unsigned char state)
{
    m_subActions->removeAll();
    m_state = state;
    if (state == 4) {
        if (m_target != NULL && m_target->m_master->m_objectClass == 0x2a) {
            RGE_Action *action = new RGE_Action_Move_To(
                m_object, m_target, 0.0f, reinterpret_cast<TRIBE_Action_Deliver_Relic *>(this)->getMoveSprite());
            if (action != NULL) {
                action->setSubActionValue(1);
                m_subActions->addAction(action);
                return;
            }
        }
        setState(0xd);
    }
}

// 0x4bff60
// 0.997 with the game told in each branch, its own
// constant (lever u).
// The targets gone or dead past 6, let go. 1: done. 4: no relic, failed; the
// half-second wait after a failed move counted down, then again; the move
// over, at it (6); failed, the wait; its target gone, let go, failed. 6: the
// relic within a quarter of a tile: hidden from the players in the game mode
// 10, taken off the map (slot 29) and let go, the game told (0x98 in the mode
// 10, else 0x8c); and master 0x11d's relic turns the unit into master 286
// (hidden from its owner in the mode 10). Out of reach: failed. 0xd: the AI
// told (0x1f9, 0x267), given up; 3.
char TRIBE_Action_Pickup_Relic::update()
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
    case 4:
        if (m_target == NULL || m_target->m_master->m_objectClass != 0x2a)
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
        case 3:
        case 4:
            m_timer = -0.5f;
            return 0;
        case 5:
            setTarget(NULL);
            goto failed;
        case 1:
        case 2:
            setState(6);
            return 0;
        }
        break;
    case 6: {
        RGE_Static_Object *target = m_target;
        if (target == NULL)
            return 0;
        short master = target->m_master->m_id;
        if (m_object->withinRangeOf(target, 0.25f)) {
            if (g_game->getGameOptions().pointer->mGameMode == 10) {
                short players = (short)g_game->world->m_players.size();
                for (short i = 1; i < players; i++)
                    m_target->unexploreTerrain(g_game->world->m_players[i].get(), 0, -1, 0);
            }
            m_target->flagForDeletion();
            setTarget(NULL);
            int mode = g_game->getGameOptions().pointer->mGameMode;
            if (mode == 10)
                g_baseGame->notify(0x98, m_object->m_owner->m_index, m_object->m_id, 0, 0);
            else
                g_baseGame->notify(0x8c, m_object->m_owner->m_index, m_object->m_id, 0, 0);
            if (master == 0x11d) {
                if (g_game->getGameOptions().pointer->mGameMode == 10)
                    m_object->unexploreTerrain(m_object->m_owner, 0, -1, 0);
                m_object->changeMaster(m_object->m_owner->m_masterObjects[286]);
                return 1;
            }
            return 0;
        }
        goto failed;
    }
    case 1:
        return 1;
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
