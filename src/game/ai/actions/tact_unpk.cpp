// tact_unpk.cpp: TRIBE_Action_Unpack (tribeactions.h; the file's name is
// provisional). Reconstructed.

#include "game/ai/actions/tribeactions.h"

#include <math.h>

#include "game/game.h"
#include "game/baseworld.h"
#include "game/world/worldplayerbase.h"
#include "game/ai/actions/act_list.h"
#include "game/ai/actions/rgeactions.h"
#include "game/ai/unitaimodule.h"
#include "actn_obj.h"
#include "m_s_obj.h"
#include "masterobject.h"
#include "t_b_obj.h"
#include "stat_obj.h"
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

// 0x4c66a0
TRIBE_Action_Unpack::TRIBE_Action_Unpack(RGE_Static_Object *unit, RGE_Static_Object *target, float x, float y,
                                         int uniqueId)
    : RGE_Action(unit, 1), m_uniqueId(uniqueId)
{
    m_actionType = 0x7d;
    m_unpackStatus = 0;
    setTarget(target);
    m_targetX = x;
    m_targetY = y;
    m_range = 0.0f;
    m_timer = 0.0f;
    if (target != NULL) {
        short transform = ((TRIBE_Master_Building_Object *)m_object->m_master)->m_transformUnit;
        if (transform != -1) {
            RGE_Master_Combat_Object *master =
                (RGE_Master_Combat_Object *)m_object->m_owner->m_masterObjects[transform];
            if (master != NULL)
                m_range = master->m_maxRange - 0.1f;
        }
    }
}

// 0x4c6780
// The action's read's result is copied onto itself (a copy, then the
// assignment).
TRIBE_Action_Unpack::TRIBE_Action_Unpack(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    *result = Result(*result);
    if (result->failure)
        return;
    m_actionType = 0x7d;
    *result = stream->Read(&m_uniqueId, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_unpackStatus, 1);
    if (result->failure)
        return;
    if (g_readVersion >= 9.4f) {
        *result = stream->Read(&m_range, 4);
        if (result->failure)
            return;
    } else {
        m_range = 0.0f;
    }
    if (g_readVersion >= 10.27f)
        *result = stream->Read(&m_timer, 4);
    else
        m_timer = 0.0f;
}

// 0x4c69e0, 0x4c6a80 (deleting)
TRIBE_Action_Unpack::~TRIBE_Action_Unpack()
{
    if (g_game->world.get()->m_gameState == 0 && m_unpackStatus == 1) {
        RGE_Static_Object *unit = m_object;
        short transform = ((TRIBE_Master_Building_Object *)unit->m_master)->m_transformUnit;
        if (transform != -1) {
            RGE_Master_Static_Object *master = unit->m_owner->m_masterObjects[transform];
            if (master != NULL) {
                m_unpackStatus = 0;
                unit->changeMaster(master);
            }
        }
    }
}

// The executable's is TRIBE_Action_Pack's (at 0x4c1390), the same code,
// which the linker kept for both.
void TRIBE_Action_Unpack::getProgress(short *percent)
{
    if (m_state == 1) {
        *percent = 100;
        return;
    }
    *percent = (short)(int)(m_timer * 100.0f
        / (float)static_cast<TRIBE_Master_Combat_Object *>(m_object->m_master)->m_trainTime);
}

// 0x4c6ad0
// The action's, then the unique number, the status, the range and the
// timer again.
Result TRIBE_Action_Unpack::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action::save(stream));
    RESULT_CHECK(stream->Write(&m_uniqueId, 4));
    RESULT_CHECK(stream->Write(&m_unpackStatus, 1));
    RESULT_CHECK(stream->Write(&m_range, 4));
    RESULT_CHECK(stream->Write(&m_timer, 4));
    return Result("", 0);
}

// 0x4c6ab0
// Made first: to the place or target (0xb).
void TRIBE_Action_Unpack::onMadeFirst(unsigned char first)
{
    if (first)
        setState(0xb);
}

// 0x4c6d70
// The sub-actions dropped and the state kept. At work (6): the unit becomes
// its transformation (+0x21e), this action taken out of the unit's list and
// put back so that the change doesn't delete it; the construction graphic,
// no time spent, unpacked (+0x44 1); no such master: failed (0xd). 0xb: to the
// target or the place within the range. A move not made: failed.
void TRIBE_Action_Unpack::setState(unsigned char state)
{
    m_subActions->removeAll();
    m_state = state;
    RGE_Action *action;
    if (state == 6) {
        RGE_Static_Object *unit = m_object;
        short transform = static_cast<TRIBE_Master_Building_Object *>(unit->m_master)->m_transformUnit;
        if (transform != -1) {
            RGE_Master_Static_Object *master = unit->m_owner->m_masterObjects[transform];
            if (master != NULL) {
                RGE_Action *kept = static_cast<RGE_Action_Object *>(unit)->m_actions->takeFirst();
                m_object->changeMaster(master);
                static_cast<RGE_Action_Object *>(m_object)->m_actions->putBack(kept);
                m_object->new_sprite(static_cast<TRIBE_Master_Building_Object *>(m_object->m_master)->m_constructionGraphic);
                m_timer = 0.0f;
                m_unpackStatus = 1;
                return;
            }
        }
        goto failed;
    }
    if (state != 0xb)
        return;
    if (m_target != NULL)
        action = new RGE_Action_Move_To(m_object, m_target, m_range,
                                        static_cast<RGE_Master_Moving_Object *>(m_object->m_master)->m_walkingSprite);
    else
        action = new RGE_Action_Move_To(m_object, m_targetX, m_targetY, 0.0f, m_range,
                                        static_cast<RGE_Master_Moving_Object *>(m_object->m_master)->m_walkingSprite);
    if (action != NULL) {
        action->setSubActionValue(1);
        m_subActions->addAction(action);
        return;
    }
failed:
    setState(0xd);
}

// 0x4c6f40
// A target with no number forgotten; one gone, or dead (its state above 2),
// let go. 1 and 0xd: 1. At work (6): the time spent grows by the turn and
// the master's work rate (1000 with the game's +0x5d8); at its training
// time the standing sprite, its annexes made at their places, each with the
// unit as its head and its hit points, 2 in +0x44, done, and told to attack
// a target it has (order 0x2bc; the height passed the target's y, kept). 0xb:
// the move under way (0) or failed (3): at work when within the range of the
// target or the place, a failed one with no target at once; else failed (0xd)
// once the move has failed. The move over: at work. Its target gone: let go,
// the move again.
// 0.902: the same calls, tests and stores in order; the executable keeps
// `this` and the move's result in frame slots (layout only).
char TRIBE_Action_Unpack::update()
{
    if (m_target != NULL && m_targetId == -1)
        m_target = NULL;
    if (m_targetId != -1
        && (m_object->m_owner->m_world->getObject(m_targetId) == NULL || (m_target != NULL && m_target->m_state >= 3)))
        setTarget(NULL);
    switch (m_state) {
    case 0xb: {
        unsigned char moved = m_subActions->update();
        switch (moved) {
        case 4:
            setTarget(NULL);
            setState(0xb);
            return 0;
        case 0:
        case 3:
            if (m_target != NULL) {
                float range = m_range;
                float distance = m_object->distance_squared_to(m_target);
                if (!(range * range >= distance))
                    goto tooFar;
            }
            else if (moved != 3) {
                RGE_Static_Object *unit = m_object;
                float y = m_targetY;
                float dx = (float)fabs(m_targetX - unit->m_x);
                float dy = (float)fabs(y - unit->m_y);
                RGE_Master_Static_Object *master = unit->m_master;
                dx = dx - master->m_radiusX;
                dy = dy - master->m_radiusY;
                float offX = 0.0f > dx ? 0.0f : dx;
                float offY = 0.0f > dy ? 0.0f : dy;
                if (!(m_range * m_range >= offY * offY + offX * offX))
                    goto tooFar;
            }
        case 1:
        case 2:
            setState(6);
            return 0;
        tooFar:
            if (moved == 3)
                setState(0xd);
            return 0;
        default:
            return 0;
        }
    }
    case 6: {
        RGE_Static_Object *unit = m_object;
        float work;
        if (g_game->instant_work != 0)
            work = 1000.0f;
        else
            work = unit->m_owner->m_world->m_worldTimeDeltaSeconds * static_cast<RGE_Master_Action_Object *>(unit->m_master)->m_workRate;
        m_timer = m_timer + work;
        if (!(m_timer >= (float)static_cast<TRIBE_Master_Combat_Object *>(unit->m_master)->m_trainTime))
            return 0;
        unit->new_sprite(unit->m_master->m_standingSprite);
        TRIBE_Master_Building_Object *master = static_cast<TRIBE_Master_Building_Object *>(m_object->m_master);
        for (int i = 0; i < 4; i++) {
            if (master->m_annexUnits[i] != -1) {
                TRIBE_Building_Object *building = static_cast<TRIBE_Building_Object *>(m_object);
                building->m_annexes[i] = static_cast<TRIBE_Building_Object *>(
                    building->m_owner->m_masterObjects[master->m_annexUnits[i]]->make_new_obj(
                        building->m_owner, building->m_x + master->m_annexMisplacementX[i],
                        master->m_annexMisplacementY[i] + building->m_y, building->m_z));
                if (static_cast<TRIBE_Building_Object *>(m_object)->m_annexes[i] != NULL) {
                    static_cast<TRIBE_Building_Object *>(m_object)->m_annexes[i]->m_headBuilding =
                        static_cast<TRIBE_Building_Object *>(m_object);
                    static_cast<TRIBE_Building_Object *>(m_object)->m_annexes[i]->m_hitPoints = m_object->m_hitPoints;
                }
            }
        }
        m_unpackStatus = 2;
        setState(1);
        if (m_target != NULL) {
            UnitAIModule *ai = m_object->getUnitAI();
            RGE_Static_Object *target = m_target;
            int targetPlayer = target->m_owner->m_index;
            int player = m_object->m_owner->m_index;
            ai->order(player, 0x2bc, target->m_id, targetPlayer, target->m_x, target->m_y, target->m_y,
                      m_object->getMaxRange(), 0, 1, 0x32);
        }
        return 1;
    }
    case 1:
    case 0xd:
        return 1;
    }
    return 0;
}

// One body with RGE_Action_Attack's slot 11 (0x4a7d80, act_attk.cpp).
int TRIBE_Action_Unpack::stop()
{
    setState(1);
    return 1;
}
