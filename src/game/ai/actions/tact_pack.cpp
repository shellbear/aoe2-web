// tact_pack.cpp: TRIBE_Action_Pack (tribeactions.h; the file's name is
// provisional). Reconstructed.

#include "game/ai/actions/tribeactions.h"

#include <stddef.h>

#include "game/ai/unitaimodule.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/world/worldplayerbase.h"
#include "m_s_obj.h"
#include "masterobject.h"
#include "stat_obj.h"
#include "t_b_obj.h"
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

// 0x4c0ef0
TRIBE_Action_Pack::TRIBE_Action_Pack(RGE_Static_Object *unit, int uniqueId) : RGE_Action(unit, 1), m_uniqueId(uniqueId)
{
    m_actionType = 0x7c;
    m_packStatus = 0;
    m_timer = 0.0f;
    if (m_object->getUnitAI() != NULL) {
        m_object->getUnitAI()->setOrder(0x2db, 1);
        m_object->getUnitAI()->setCurrentAction(0x277);
    }
}

// 0x4c0fa0
// The action's read's result is copied onto itself (a copy, then the
// assignment).
TRIBE_Action_Pack::TRIBE_Action_Pack(Result *result, Stream *stream, RGE_Static_Object *unit)
    : RGE_Action(result, stream, unit, 1)
{
    *result = Result(*result);
    if (result->failure)
        return;
    m_actionType = 0x7c;
    *result = stream->Read(&m_uniqueId, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_packStatus, 1);
    if (result->failure)
        return;
    if (g_readVersion >= 10.27f) {
        *result = stream->Read(&m_timer, 4);
        if (result->failure)
            return;
    } else {
        m_timer = 0.0f;
    }
    if (m_object->getUnitAI() != NULL) {
        m_object->getUnitAI()->setOrder(0x2db, 1);
        m_object->getUnitAI()->setCurrentAction(0x277);
    }
}

// 0x4c1200, 0x4c1360 (deleting)
// The unit's AI told (slot 93: 0x1fa, 0x277). An action let go packed while
// the game goes on unpacks the unit again: its standing sprite back, and its
// annexes made again where its master puts them, each with the unit as its
// head and the unit's hit points.
TRIBE_Action_Pack::~TRIBE_Action_Pack()
{
    if (m_object->getUnitAI() != NULL)
        m_object->notify(m_object->m_id, m_object->m_id, 0x1fa, 0x277, 0, 0);
    if (g_game->world.get()->m_gameState == 0 && m_packStatus == 1) {
        m_packStatus = 0;
        m_object->new_sprite(m_object->m_master->m_standingSprite);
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
    }
}

// 0x4a7d80 (folded: TRIBE_Action_Unpack's slot 11 and others' are this body)
int TRIBE_Action_Pack::stop()
{
    setState(1);
    return 1;
}

// 0x4c1390
void TRIBE_Action_Pack::getProgress(short *percent)
{
    if (m_state == 1) {
        *percent = 100;
        return;
    }
    *percent = (short)(int)(m_timer * 100.0f
        / (float)static_cast<TRIBE_Master_Combat_Object *>(m_object->m_master)->m_trainTime);
}

// 0x4c13e0
// The action's, then the unique number, the status and the timer again.
Result TRIBE_Action_Pack::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action::save(stream));
    RESULT_CHECK(stream->Write(&m_uniqueId, 4));
    RESULT_CHECK(stream->Write(&m_packStatus, 1));
    RESULT_CHECK(stream->Write(&m_timer, 4));
    return Result("", 0);
}

// Slot 7: at work (6) when made first (the linker kept TRIBE_Action_Discovery_
// Artifact's identical body, 0x4b7d30).
void TRIBE_Action_Pack::onMadeFirst(unsigned char first)
{
    if (first)
        setState(6);
}

// 0x4c1640
// At work (6): packed (+0x44 1), the construction graphic, no time spent, and
// its annexes off the map (their slot 29).
void TRIBE_Action_Pack::setState(unsigned char state)
{
    m_state = state;
    if (state == 6) {
        m_packStatus = 1;
        m_object->new_sprite(static_cast<TRIBE_Master_Building_Object *>(m_object->m_master)->m_constructionGraphic);
        m_timer = 0.0f;
        for (int i = 0; i < 4; i++) {
            TRIBE_Building_Object *annex = static_cast<TRIBE_Building_Object *>(m_object)->m_annexes[i];
            if (annex != NULL)
                annex->flagForDeletion();
        }
    }
}

// 0x4c16a0
// A target with no number forgotten; one gone, or dead (its state above 2),
// let go. 1: done. At work (6): the time spent grows by the turn and the
// master's work rate (1000 with the game's +0x5d8); at its training time,
// done, and it becomes its transformation (+0x21e), told first to attack a
// target it has (order 0x2bc; the height is passed the target's y: a quirk
// kept, as is the unit AI not being checked); 2 in +0x44. 0xd: 1.
char TRIBE_Action_Pack::update()
{
    if (m_target != NULL && m_targetId == -1)
        m_target = NULL;
    if (m_targetId != -1
        && (m_object->m_owner->m_world->getObject(m_targetId) == NULL || (m_target != NULL && m_target->m_state >= 3)))
        setTarget(NULL);
    switch (m_state) {
    case 1:
        return 1;
    case 6: {
        RGE_Static_Object *unit = m_object;
        float work;
        if (g_game->instant_work != 0)
            work = 1000.0f;
        else
            work = unit->m_owner->m_world->m_worldTimeDeltaSeconds * static_cast<RGE_Master_Action_Object *>(unit->m_master)->m_workRate;
        m_timer = work + m_timer;
        if (m_timer >= (float)static_cast<TRIBE_Master_Combat_Object *>(unit->m_master)->m_trainTime) {
            setState(1);
            unit = m_object;
            short transform = static_cast<TRIBE_Master_Building_Object *>(unit->m_master)->m_transformUnit;
            if (transform == -1)
                return 1;
            RGE_Master_Static_Object *master = unit->m_owner->m_masterObjects[transform];
            if (master == NULL)
                return 1;
            if (m_target != NULL) {
                UnitAIModule *ai = unit->getUnitAI();
                RGE_Static_Object *target = m_target;
                int targetPlayer = target->m_owner->m_index;
                int player = m_object->m_owner->m_index;
                ai->order(player, 0x2bc, target->m_id, targetPlayer, target->m_x, target->m_y, target->m_y,
                          m_object->getMaxRange(), 0, 1, 0x32);
                unit = m_object;
            }
            m_packStatus = 2;
            unit->changeMaster(master);
            return 1;
        }
        break;
    }
    case 0xd:
        return 1;
    }
    return 0;
}
