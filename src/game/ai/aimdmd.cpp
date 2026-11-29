// aimdmd.cpp: the generic main decision AI module (MainDecisionAIModule,
// aimdmd.h). Partly reconstructed: its constructor and destructor, the
// slots 16, 17 and 19, the look-ups of its objects and their counts, the
// save (slot 15) and the load constructor.
//
// Not written here (the compiler's):
//   0x4d6990               the deleting destructor
//
// Original path: not known; game/ai/aimdmd.cpp is provisional, after the
// game's taimdmd.cpp (its code lies at 0x4d64f0 to 0x4d724f).

#include "game/ai/aimdmd.h"

#include "Decomp/Placeholders.h"

#include "game/ai/unitaimodule.h"
#include "game/baseworld.h"
#include "game/world/worldplayer.h"
#include "engine/serialize/stream.h"
#include "stat_obj.h"
#include "t_b_obj.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }
#define RESULT_CHECK_ELSE(expression)          \
    {                                          \
        const Result checked = (expression);   \
        if (!checked.failure)                  \
            checked.inspected = true;          \
        else                                   \
            return checked;                    \
    }

// 0x4d64f0
// The load: what the save (slot 15) writes.
// TODO(decomp): the result is first assigned a copy of itself (a copy made
// out of line, 0x430920, then the assignment expanded), as the executable
// does; what the source had there is not known. The game's main decision
// AI's load does the same after its modules'.
MainDecisionAIModule::MainDecisionAIModule(int player, WorldPlayer *worldPlayer, Result *result, Stream *stream)
    : AIModule("Main Decision AI", 1000, player, 0), m_worldPlayer(worldPlayer)
{
    *result = Result(*result);
    if (result->failure)
        return;
    *result = readMarker(stream, "AiMarker2", 12.34f, DAT_00aad32c);
    if (result->failure)
        return;
    int count;
    *result = stream->Read(&count, 4);
    if (result->failure)
        return;
    for (int i = 0; i < count; i++) {
        int id;
        *result = stream->Read(&id, 4);
        if (result->failure)
            return;
        m_objects.add(id);
    }
    *result = readMarker(stream, "AiMarker3", 12.34f, DAT_00aad330);
}

// 0x4d6870
MainDecisionAIModule::MainDecisionAIModule(int unused, int player, WorldPlayer *worldPlayer)
    : AIModule("Main Decision AI", 1000, player, unused), m_worldPlayer(worldPlayer)
{
}

// 0x4d6920, 0x4d6990 (deleting)
MainDecisionAIModule::~MainDecisionAIModule()
{
    m_worldPlayer = NULL;
}

// 0x4d69c0
template
bool ManagedArray<int>::add(int value);

// 0x4d6a10
// The object's id is kept, once.
int MainDecisionAIModule::addObject(RGE_Static_Object *object)
{
    if (object == NULL)
        return 0;
    m_objects.addUnique(object->m_id);
    return 1;
}

// 0x4d6a80
RGE_Static_Object *MainDecisionAIModule::findMostDamaged(int objectClass, int master, int any)
{
    RGE_Static_Object *best = NULL;
    int bestDamage = 0;
    for (int i = 0; i < m_objects.m_count; i++) {
        RGE_Static_Object *object = m_worldPlayer->m_world->getObject(m_objects[i]);
        if (object == NULL || object->getUnitAI() == NULL || object->m_state == 0)
            continue;
        if (object->m_type == 80 && static_cast<TRIBE_Building_Object *>(object)->m_headBuilding != NULL)
            object = static_cast<TRIBE_Building_Object *>(object)->m_headBuilding;
        if (any == 0 && object->isUnderAttack() != 0)
            continue;
        if (object->m_master->m_objectClass != objectClass)
            continue;
        if (!((float)object->m_master->m_hitPoints > object->m_hitPoints))
            continue;
        if (object->canAffordRepair() != 1)
            continue;
        if (master != -1 && object->m_master->m_id != master)
            continue;
        if (object->m_damagedLatelyTimer != 0)
            continue;
        int damage = (int)((float)object->m_master->m_hitPoints - object->m_hitPoints) * 100
                     / object->m_master->m_hitPoints;
        if (damage > bestDamage) {
            bestDamage = damage;
            best = object;
        }
    }
    return best;
}

// 0x4d6bb0
int MainDecisionAIModule::countObjectsWithAction(int action)
{
    int count = 0;
    for (int i = 0; i < m_objects.m_count; i++) {
        RGE_Static_Object *object = m_worldPlayer->m_world->getObject(m_objects[i]);
        if (object != NULL && object->getUnitAI() != NULL && object->getUnitAI()->getCurrentAction() == action)
            count++;
    }
    return count;
}

// 0x4d6c40
RGE_Static_Object *MainDecisionAIModule::getObject(int id)
{
    return m_worldPlayer->m_world->getObject(id);
}

// 0x4d6c60
RGE_Static_Object *MainDecisionAIModule::findObject(int id, int masterId, int masterClass, int action, int action2,
                                                    int target, int targetType, int unused, int state, int maxHeld)
{
    for (int i = 0; i < m_objects.m_count; i++) {
        RGE_Static_Object *object = m_worldPlayer->m_world->getObject(m_objects[i]);
        if (object == NULL || object->getUnitAI() == NULL)
            continue;
        if (id != -1 && object->m_id != id)
            continue;
        if (masterId != -1 && object->m_master->m_id != masterId)
            continue;
        if (masterClass != -1 && object->m_master->m_objectClass != masterClass)
            continue;
        if (action != -1 && object->getUnitAI()->getCurrentAction() != action)
            continue;
        if (action2 != -1 && isOfActionTargetClass(m_objects[i], action2) == 0)
            continue;
        if (target != -1 && object->getUnitAI()->getCurrentTarget() != target)
            continue;
        if (targetType != -1 && object->getUnitAI()->getCurrentTargetType() != targetType)
            continue;
        if (state != -1 && object->m_state != state)
            continue;
        if (maxHeld != -1 && object->m_heldAmount > (float)maxHeld)
            continue;
        return object;
    }
    return NULL;
}

// 0x4d6de0
int MainDecisionAIModule::getActionTargetClass(int unk)
{
    log("ERROR!  %d is an unrecognized action id.", unk);
    return -1;
}

// 0x4d6e00
int MainDecisionAIModule::removeObject(int id)
{
    return m_objects.remove(id);
}

// 0x4d6e70
template
bool ManagedArray<int>::resize(int size);

// 0x4d6ef0
// Exact: the marker checks written RESULT_CHECK_ELSE (the success
// in the `if`, the failure in the `else`) put the failure out of line at the end,
// where the later failures cross-jump into it, as the executable has it
// (ehstates.py: our extra state pair after the first marker; elsegreedy.py).
// Slot 15, the save: a marker, the number of its objects and their ids, a
// marker. Same 0.963: the writes, their values and order match; the gap is
// where the compiler merges the failures' copies and destructions (the
// count's failure destroys out of line, 0x42bab0, in the executable; one
// local per value drops it to 0.84).
Result MainDecisionAIModule::save(Stream *stream)
{
    RESULT_CHECK_ELSE(writeMarker(stream, "AiMarker2", DAT_00aad32c));
    int value = m_objects.m_count;
    RESULT_CHECK(stream->Write(&value, 4));
    for (int i = 0; i < m_objects.m_count; i++) {
        value = m_objects[i];
        RESULT_CHECK(stream->Write(&value, 4));
    }
    RESULT_CHECK_ELSE(writeMarker(stream, "AiMarker3", DAT_00aad330));
    return Result();
}
