// tact_mob.cpp: TRIBE_Action_Make_Obj (tribeactions.h). Reconstructed but
// for the save (slot 5, 0x4bf200: deferred).

#include "game/ai/actions/tribeactions.h"

#include "actn_obj.h"
#include "engine/core/refcounted.h"
#include "game/ai/unitaimodule.h"
#include "game/basegame.h"
#include "game/dlc/dlccampaign.h"
#include "game/game.h"
#include "game/baseworld.h"
#include "game/campaign/scenarioserver.h"
#include "game/settings/difficulty.h"
#include "game/settings/gameoptions.h"
#include "game/world/worldplayer.h"
#include "game/world/worldplayerbase.h"
#include "m_s_obj.h"
#include "masterobject.h"
#include "obj_list.h"
#include "stat_obj.h"
#include "t_b_obj.h"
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

// 0x4beb70
TRIBE_Action_Make_Obj::TRIBE_Action_Make_Obj(RGE_Static_Object *building, short master, int unk1, char unpaid)
    : RGE_Action(building, 1)
{
    unk_0x48 = unk1;
    m_actionType = 0x66;
    m_master = master;
    unk_0x4c = 0;
    m_progress = 0;
    m_subActionValue = unpaid == 0;
    if (m_object->getUnitAI() != NULL) {
        m_object->getUnitAI()->setOrder(0x2cf, 1);
        m_object->getUnitAI()->setCurrentAction(0x26b);
    }
}

// 0x4bec30
// The action's read's result is copied onto itself (a copy, then the
// assignment); then what the save writes, and the unit's AI told as the
// other constructor does: so a building that was making a unit saves,
// after a reload, its AI's last order and action as 0x2cf and 0x26b (a
// save of a reload; the executable's does the same).
TRIBE_Action_Make_Obj::TRIBE_Action_Make_Obj(Result *result, Stream *stream, RGE_Static_Object *building)
    : RGE_Action(result, stream, building, 1)
{
    *result = Result(*result);
    if (result->failure)
        return;
    m_actionType = 0x66;
    unk_0x4c = 0;
    *result = stream->Read(&m_master, 2);
    if (result->failure)
        return;
    *result = stream->Read(&m_progress, 4);
    if (result->failure)
        return;
    *result = stream->Read(&unk_0x48, 4);
    if (result->failure)
        return;
    if (m_object->getUnitAI() != NULL) {
        m_object->getUnitAI()->setOrder(0x2cf, 1);
        m_object->getUnitAI()->setCurrentAction(0x26b);
    }
}

// 0x4beea0, 0x4befa0 (deleting)
TRIBE_Action_Make_Obj::~TRIBE_Action_Make_Obj()
{
    if ((m_state == 6 || m_state == 10) && g_baseGame->world->m_gameState == 0) {
        m_object->m_owner->changeObjectCount(m_master, -1);
        m_object->m_owner->setAttribute(
            0x51, -static_cast<WorldPlayer *>(m_object->m_owner)->getMasterPopulation(m_master), 0);
        if (!m_subActionValue)
            static_cast<WorldPlayer *>(m_object->m_owner)->refundMasterCost(m_master, 1);
    }
    if (m_object->getUnitAI() != NULL)
        m_object->notify(m_object->m_id, m_object->m_id, 0x1fa, 0x26b, 0, 0);
}

// 0x4befd0
void TRIBE_Action_Make_Obj::onMadeFirst(unsigned char start)
{
    if (!start)
        return;
    short master = m_master;
    WorldPlayer *owner = static_cast<WorldPlayer *>(m_object->m_owner);
    if (master < 0 || owner->m_masterObjects[master] == NULL) {
        owner->trainUnitRefused(0, master, m_object->m_id, unk_0x48);
        return;
    }
    if (m_subActionValue != 1 && !owner->payMasterCost(master, 1.0f, 1)) {
        static_cast<WorldPlayer *>(m_object->m_owner)->trainUnitRefused(0, m_master, m_object->m_id, unk_0x48);
        m_object->notify(m_object->m_id, m_object->m_id, 0x1f9, 0x26b, 0, 0);
        setState(1);
        return;
    }
    m_object->m_owner->changeObjectCount(m_master, 1);
    m_object->m_owner->setAttribute(0x51, static_cast<WorldPlayer *>(m_object->m_owner)->getMasterPopulation(m_master), 0);
    setState(6);
}

// 0x4bf0c0
void TRIBE_Action_Make_Obj::getProgress(short *master, short *percent, int unused1, int unused2)
{
    *master = m_master;
    if (m_state != 1 && m_state != 10) {
        *percent = (short)(int)(m_progress * 100.0f
            / (float)((TRIBE_Master_Combat_Object *)m_object->m_owner->m_masterObjects[m_master])->m_trainTime);
        return;
    }
    *percent = 100;
}

// 0x4bf130
bool TRIBE_Action_Make_Obj::makeUnit(RGE_Static_Object **unit)
{
    int master = m_master;
    if (master == 0x53 && debug_rand(__FILE__, 360) % 100 >= 50)
        master = 0x125;
    RGE_Master_Static_Object *made = m_object->m_owner->m_masterObjects[master];
    float x = -1.0f;
    float y = -1.0f;
    if (!static_cast<TRIBE_Building_Object *>(m_object)->findExit(made, &x, &y))
        return false;
    *unit = made->make_new_obj(m_object->m_owner, x, y, m_object->m_z);
    return true;
}

// 0x4bf200
// The action's, then the master trained, the time spent and +0x48.
Result TRIBE_Action_Make_Obj::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action::save(stream));
    RESULT_CHECK(stream->Write(&m_master, 2));
    RESULT_CHECK(stream->Write(&m_progress, 4));
    RESULT_CHECK(stream->Write(&unk_0x48, 4));
    return Result("", 0);
}

// 0x4bf460
void TRIBE_Action_Make_Obj::setState(unsigned char state)
{
    m_state = state;
    switch (state) {
    case 6: {
        TRIBE_Master_Combat_Object *master =
            (TRIBE_Master_Combat_Object *)m_object->m_owner->m_masterObjects[m_master];
        if (master == NULL || m_object->m_state != 2 || master->m_trainLocationId != m_object->m_master->m_id)
            setState(1);
        break;
    }
    case 10:
        m_timer = 5.0f;
        break;
    }
}

// 0x4bf4c0
int TRIBE_Action_Make_Obj::stop()
{
    m_object->m_owner->changeObjectCount(m_master, -1);
    m_object->m_owner->setAttribute(0x51, -static_cast<WorldPlayer *>(m_object->m_owner)->getMasterPopulation(m_master), 0);
    setState(1);
    if (!m_subActionValue)
        static_cast<WorldPlayer *>(m_object->m_owner)->refundMasterCost(m_master, 1);
    g_game->notify(0x67, m_object->m_owner->m_index, m_master, 0, 0);
    m_object->notify(m_object->m_id, m_object->m_id, 0x1f9, 0x26b, 0, 0);
    return 1;
}

// 0x4bf580
bool TRIBE_Action_Make_Obj::finishTraining()
{
    RGE_Static_Object *unit;
    if (!makeUnit(&unit)) {
        setState(10);
        g_game->notify(0x68, m_object->m_owner->m_index, m_master, m_object->m_id, 0);
        return false;
    }
    m_object->m_owner->changeObjectCount(m_master, -1);
    m_object->m_owner->setAttribute(0x51, -static_cast<WorldPlayer *>(m_object->m_owner)->getMasterPopulation(m_master), 0);
    setState(1);
    g_game->notify(0x66, m_object->m_owner->m_index, m_master, m_object->m_id, 0);
    static_cast<WorldPlayer *>(m_object->m_owner)->unitTrained(m_master, m_object->m_id, unk_0x48, unit->m_id);
    m_object->notify(m_object->m_id, m_object->m_id, 0x1fa, 0x26b, 0, 0);
    TRIBE_Building_Object *building = static_cast<TRIBE_Building_Object *>(m_object);
    if (building->m_hasGatherPoint) {
        float x = building->m_gatherPointX;
        float y = building->m_gatherPointY;
        RGE_Static_Object *target = NULL;
        int targetId = building->m_gatherPointObject;
        if (targetId != -1)
            target = building->m_owner->m_world->getObject(targetId);
        if (target == m_object) {
            if (m_object->getCarriedCount() < 10 || m_object->getCarriedCount() < m_object->m_master->m_garrisonCapacity) {
                // TODO(decomp): slot 57 is declared (int, int); it is passed
                // the building.
                unit->enterCarrier(m_object, 1);
                return true;
            }
        }
        if (targetId != -1 && target == NULL) {
            short master = building->m_gatherPointMaster;
            target = building->m_owner->m_world->m_players[0].get()->m_objects->findObject(master, -1, x, y, 0, 0, NULL);
            if (target == NULL || target->m_x - x < -3.0f || target->m_x - x > 3.0f || target->m_y - y < -3.0f
                || target->m_y - y > 3.0f) {
                target = m_object->m_owner->m_world->m_players[0].get()->m_sleepingObjects->findObject(master, -1, x, y, 0, 0,
                                                                                               NULL);
                if (target != NULL
                    && (target->m_x - x < -3.0f || target->m_x - x > 3.0f || target->m_y - y < -3.0f
                        || target->m_y - y > 3.0f))
                    target = NULL;
            }
        }
        unit->vfunc_83(1);
        if (target != NULL && target->m_master->m_masterType == 80
            && static_cast<RGE_Master_Action_Object *>(unit->m_master)->m_tasks->findTask(unit, unit->m_master, target, x, y, 0.0f, 3, 0) != NULL) {
            static_cast<RGE_Action_Object *>(unit)->startTaskFor(target, x, y, 0.0f, 0, 3);
            return true;
        }
        unit->interactWith(target, x, y, 0.0f);
    }
    return true;
}

// 0x4bf8f0
// The scenario's flag 0 (true without one) keeps the handicap of the two
// hardest levels.
// 0.934 (each case tests and trains on its own, so
// the compiler merges the two tails into the executable's one `jb` instead
// of a flag): the calls, the tests and the stores follow the executable's;
// the frame's slots differ (the scenario's counted pointer and the found
// flag swapped, layout only).
char TRIBE_Action_Make_Obj::update()
{
    ref_ptr<DlcCampaignScenario> rules = m_object->m_owner->m_world->getScenarioRules();
    bool hardHandicap = true;
    if (rules.pointer != NULL) {
        const std::unordered_map<DlcCampaignGroupFlag, bool> &flags = rules.pointer->m_campaign->m_group->m_flags.m_values;
        std::unordered_map<DlcCampaignGroupFlag, bool>::const_iterator found = flags.find(static_cast<DlcCampaignGroupFlag>(0));
        hardHandicap = found == flags.end() ? hardHandicap : found->second;
    }
    switch (m_state) {
    case 1:
        return 1;
    case 6: {
        float rate;
        if (g_game->instant_work != 0)
            rate = 1000.0f;
        else
            rate = m_object->m_owner->m_world->m_worldTimeDeltaSeconds
                   * static_cast<RGE_Master_Action_Object *>(m_object->m_master)->m_workRate;
        float step = rate;
        if (m_object->m_owner->isComputer()) {
            int level = m_object->m_owner->m_world->getGameOptions()->getDifficulty().pointer->m_id;
            if (hardHandicap && level == 1)
                step = rate * 0.95f;
            else if (hardHandicap && level == 2)
                step = rate * 0.875f;
            else if (level == 3)
                step = rate * 0.75f;
            else if (level == 4)
                step = rate * 0.5f;
        }
        m_progress += step;
        if (m_progress >= (float)((TRIBE_Master_Combat_Object *)m_object->m_owner->m_masterObjects[m_master])->m_trainTime
            && finishTraining())
            return 1;
        return 0;
    }
    case 10:
        m_timer -= m_object->m_owner->m_world->m_worldTimeDeltaSeconds;
        if (m_timer <= 0.0f && finishTraining())
            return 1;
        return 0;
    default:
        return 0;
    }
}
