// tact_rep.cpp: TRIBE_Action_Repair (tribeactions.h; the file's name is
// provisional). Reconstructed but the save (slot 5) and the load (slot 2).

#include "game/ai/actions/tribeactions.h"

#include "Decomp/Placeholders.h"
#include "game/ai/actions/act_list.h"
#include "game/ai/actions/rgeactions.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/world/worldplayer.h"
#include "game/world/worldplayerbase.h"
#include "actn_obj.h"
#include "m_s_obj.h"
#include "masterobject.h"
#include "move_obj.h"
#include "obj_list.h"
#include "rgesound.h"
#include "stat_obj.h"
#include "t_b_obj.h"
#include "t_c_obj.h"
#include "task.h"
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

// 0x4c1850
TRIBE_Action_Repair::TRIBE_Action_Repair(RGE_Static_Object *unit, RGE_Task *task, float x, float y, float z)
    : RGE_Action(unit, 1)
{
    m_targetX = x;
    m_targetY = y;
    m_actionType = 0x6a;
    m_task = task;
    m_targetZ = z;
    m_counted = 0;
    unk_0x40 = 0;
}

// 0x4c18f0
TRIBE_Action_Repair::TRIBE_Action_Repair(RGE_Static_Object *unit, RGE_Task *task, RGE_Static_Object *target)
    : RGE_Action(unit, 1)
{
    m_actionType = 0x6a;
    m_task = task;
    unk_0x40 = 0;
    m_counted = 0;
    setTarget(target);
    if (target != NULL) {
        m_targetX = target->m_x;
        m_targetY = target->m_y;
        m_targetZ = target->m_z;
        findRepairPlace();
    }
}

// 0x4c1990
// The action's constructor does not read (its result copied onto itself:
// a copy, then the assignment); not counted; the read is this class's
// (slot 2) when asked.
TRIBE_Action_Repair::TRIBE_Action_Repair(Result *result, Stream *stream, RGE_Static_Object *unit, int load)
    : RGE_Action(result, stream, unit, 0)
{
    *result = Result(*result);
    if (result->failure)
        return;
    m_counted = 0;
    if (load) {
        *result = TRIBE_Action_Repair::setup(stream, unit);
        if (result->failure)
            return;
    }
    m_actionType = 0x6a;
}

// 0x4c1ae0, 0x4c1b50 (deleting)
TRIBE_Action_Repair::~TRIBE_Action_Repair()
{
    if (m_counted != 0) {
        TRIBE_Building_Object *building = getBuilding();
        if (building != NULL)
            building->m_builderCount--;
        m_counted = 0;
    }
}

// 0x4c1b80
// Made first with a target: to it (4); else stopped (3).
void TRIBE_Action_Repair::onMadeFirst(unsigned char first)
{
    if (first && m_target != NULL) {
        setState(4);
        return;
    }
    setState(3);
}

// 0x4c1bb0
TRIBE_Building_Object *TRIBE_Action_Repair::getBuilding()
{
    if (m_target != NULL) {
        RGE_Static_Object *target = m_target;
        if (g_game->world->getObject(m_targetId) == target) {
            if (target->m_master->m_masterType == 80 && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
                target = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding;
            return static_cast<TRIBE_Building_Object *>(target);
        }
    }
    return NULL;
}

// 0x4c1bf0
// The place to repair a siege weapon or ship from (classes 2, 0x14-0x16,
// 0x35): when another of the owner's units of master 0x9c already repairs
// it (its slot 55 the target) and is not given up (slot 85 not 2), the
// target's place, or where the target's action goes while it moves (its
// slot 85 0xb); else the free tile next to it the unit's slot 123 finds,
// the target told to stop there (slot 96), and the target's +0x155 kept.
// 0.973 (the list's array read once before the
// loop, as the executable keeps it in a frame slot; the count is read at
// each test): the calls, tests and stores in order; the executable stores
// the place's y through the FPU stack (layout only).
void TRIBE_Action_Repair::findRepairPlace()
{
    short objectClass = m_target->m_master->m_objectClass;
    if (objectClass != 0x14 && objectClass != 0x15 && objectClass != 0x16 && objectClass != 2 && objectClass != 0x35)
        return;
    RGE_Static_Object *unit = m_object;
    RGE_Static_Object **list = unit->m_owner->m_objects->m_list;
    for (int i = 0; i < unit->m_owner->m_objects->m_count; i++) {
        RGE_Static_Object *other = list[i];
        if (other != unit && other->m_master->m_id == 0x9c && other->getActionTarget() == m_target
            && other->getActionState() != 2) {
            if (m_target->getActionState() == 0xb) {
                m_targetX = static_cast<RGE_Action_Object *>(m_target)->m_actions->getAction()->getTargetX();
                m_targetY = static_cast<RGE_Action_Object *>(m_target)->m_actions->getAction()->getTargetY();
                return;
            }
            m_targetX = m_target->m_x;
            m_targetY = m_target->m_y;
            return;
        }
        unit = m_object;
    }
    int from[2];
    int to[2];
    int found[2];
    from[0] = (int)unit->m_x;
    from[1] = (int)unit->m_y;
    to[0] = (int)m_target->m_x;
    to[1] = (int)m_target->m_y;
    if (unit->findBeachTileOnLine(from, to, found, 1) == 1) {
        m_targetX = (float)found[0] + 0.5f;
        m_targetY = (float)found[1] + 0.5f;
        m_target->moveToPlace(m_targetX, m_targetY, m_target->m_z, 0.0f, 1, 0);
        unk_0x40 = static_cast<RGE_Action_Object *>(m_target)->unk_0x155;
    }
}

// 0x4c1dd0
// A new place: the target let go, to the place (0xb). 1.
int TRIBE_Action_Repair::offerTarget(RGE_Static_Object *target, float x, float y, float z)
{
    m_targetX = x;
    m_targetY = y;
    m_targetZ = z;
    setTarget(NULL);
    setState(0xb);
    return 1;
}

// 0x4c1e10
// The action's, then +0x40 and whether it is counted.
Result TRIBE_Action_Repair::save(Stream *stream)
{
    RESULT_CHECK(RGE_Action::save(stream));
    RESULT_CHECK(stream->Write(&unk_0x40, 1));
    RESULT_CHECK(stream->Write(&m_counted, 4));
    return Result("", 0);
}

// 0x4c2030
// Any state: no longer counted among the building's repairers, the moves
// under way given up. Done (1): the target let go, the notice 0x1fa to
// itself unless +0x3c is set, standing. Given up (2): standing. Stopped
// (3): the notice 0x202, standing. To the target (4): a move to it within
// the unit's master's range (+0x154). Coming (6): the target's place kept,
// the moving sprite. Repairing (7): the proceeding sprite, the task's sound
// and counted. Waiting (10): standing, a second; a siege weapon or ship
// still where it was told to stop (+0x155 as kept) told to stop at the
// unit. To the place (0xb): a move there. A move not made: failed (0xd).
void TRIBE_Action_Repair::setState(unsigned char state)
{
    if (m_counted != 0) {
        TRIBE_Building_Object *building = getBuilding();
        if (building != NULL)
            building->m_builderCount--;
        m_counted = 0;
    }
    m_subActions->removeAll();
    m_state = state;
    RGE_Action *move;
    switch (state) {
    case 1:
        setTarget(NULL);
        if (!m_subActionValue) {
            m_object->notify(m_object->m_id, m_object->m_id, 0x1fa, 0x26a, 0, 0);
            break;
        }
        break;
    case 2:
        break;
    case 3:
        m_object->notify(m_object->m_id, m_object->m_id, 0x202, 0x26a, 0, 0);
        break;
    case 4:
        if (m_target != NULL) {
            m_targetX = m_target->m_x;
            m_targetY = m_target->m_y;
            m_targetZ = m_target->m_z;
        }
        move = new RGE_Action_Move_To(m_object, m_target,
                                      static_cast<RGE_Master_Combat_Object *>(m_object->m_master)->m_maxRange,
                                      m_task->m_movingSprite);
        goto made;
    default:
        return;
    case 6:
        m_targetX = m_target->m_x;
        m_targetY = m_target->m_y;
        m_targetZ = m_target->m_z;
        m_object->new_sprite(m_task->m_movingSprite);
        return;
    case 7:
        m_object->new_sprite(m_task->m_proceedingSprite);
        if (m_task->m_gatherSound != NULL)
            m_task->m_gatherSound->play(1, 0, 0, -1, -1);
        if (m_counted == 0) {
            TRIBE_Building_Object *building = getBuilding();
            if (building != NULL) {
                building->m_builderCount++;
                m_counted = 1;
                return;
            }
        }
        return;
    case 10: {
        m_object->new_sprite(m_object->m_master->m_standingSprite);
        RGE_Static_Object *target = m_target;
        m_timer = 1.0f;
        if (target != NULL) {
            short objectClass = target->m_master->m_objectClass;
            if ((objectClass == 0x14 || objectClass == 0x15 || objectClass == 0x16 || objectClass == 2
                 || objectClass == 0x35)
                && static_cast<RGE_Action_Object *>(target)->unk_0x155 == (char)unk_0x40) {
                target->moveToPlace(m_object->m_x, m_object->m_y, m_object->m_z, 0.0f, 1, 0);
                return;
            }
        }
        return;
    }
    case 0xb:
        move = new RGE_Action_Move_To(m_object, m_targetX, m_targetY, m_targetZ, 0.0f, m_task->m_movingSprite);
    made:
        if (move == NULL) {
            setState(0xd);
            return;
        }
        move->setSubActionValue(1);
        m_subActions->addAction(move);
        return;
    }
    m_object->new_sprite(m_object->m_master->m_standingSprite);
}

// 0x4c2370
// A new target: no longer counted among the old building's repairers.
void TRIBE_Action_Repair::setTarget(RGE_Static_Object *target)
{
    if (target != m_target && m_counted != 0) {
        TRIBE_Building_Object *building = getBuilding();
        if (building != NULL)
            building->m_builderCount--;
        m_counted = 0;
    }
    RGE_Action::setTarget(target);
}

// 0x4c23b0
// What save writes after the action's: +0x40 (from version 6.5, else 0)
// and whether it is counted (from 10.47, else 0).
Result TRIBE_Action_Repair::setup(Stream *stream, RGE_Static_Object *object)
{
    RESULT_CHECK(RGE_Action::setup(stream, object));
    if (g_readVersion >= 6.5f) {
        RESULT_CHECK(stream->Read(&unk_0x40, 1))
    } else
        unk_0x40 = 0;
    if (g_readVersion >= 10.47f) {
        RESULT_CHECK(stream->Read(&m_counted, 4))
    } else
        m_counted = 0;
    return Result("", 0);
}

// 0x4c25e0
// First: a target gone from the world, let go and done; a second target
// gone, let go. A target missing, or built (state 2) above half a hit
// point and the owner's ally's or Gaia's, by state: done (1, 1). To it
// (4): the move over or failed (1 to 3), coming (6) within 0.1 of its
// edge (the distance less 2, kept), else waiting (10); its target gone (4,
// 5): let go, done. Coming (6): turned toward it, repairing (7). Repairing
// (7): a target that moved: to it again (4) when out of reach, else its
// new place kept; else the unit's work (its master's work rate, the
// task's, the world's turn), shared among more repairers (each one more
// adds half), a quarter for a class 'F' unit or a wall or gate (classes
// 0x33, 0x36), repaired (slot 226) paid by the unit's owner for those and
// for buildings, else hit points added (slot 38): fully repaired (1),
// done; not paid (2), the notice 0x1fb, the game told (0x6b) and given up
// (2). Waiting (10): every second, coming (6) when in reach. To the place
// (0xb): the move over or failed, done; its target gone, let go, to it
// again. Failed (0xd): the notice 0x1f9, given up; 3. Any other target:
// let go, done.
char TRIBE_Action_Repair::update()
{
    if (m_targetId != -1 && m_object->m_owner->m_world->getObject(m_targetId) == NULL)
        goto letGo;
    if (m_target2Id != -1 && m_object->m_owner->m_world->getObject(m_target2Id) == NULL)
        setTarget2(NULL);
    {
        RGE_Static_Object *target = m_target;
        if (target != NULL
            && (target->m_state != 2 || target->m_hitPoints < 0.5f
                || (!m_object->m_owner->isAlly(WorldPlayerIndexIncludingGaia(target->m_owner->m_index))
                    && m_target->m_owner->m_index != 0)))
            goto letGo;
    }
    switch (m_state) {
    case 1:
        return 1;
    case 4:
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 2:
        case 3:
            g_repairDistance = m_object->distance_to(m_target) - 2.0f;
            if (g_repairDistance <= 0.1f) {
                setState(6);
                return 0;
            }
            setState(10);
            return 0;
        case 4:
        case 5:
            goto letGo;
        default:
            return 0;
        }
    case 6:
        if (m_target == NULL)
            goto done;
        if (static_cast<RGE_Moving_Object *>(m_object)->turnToward(m_target, 0.0f, 0.0f))
            setState(7);
        return 0;
    case 7: {
        RGE_Static_Object *target = m_target;
        if (target == NULL)
            goto done;
        if (target->m_x != m_targetX || m_targetY != target->m_y) {
            g_repairDistance = m_object->distance_to(target) - 2.0f;
            if (g_repairDistance > 0.1f) {
                setState(4);
                return 0;
            }
            m_targetX = m_target->m_x;
            m_targetY = m_target->m_y;
            m_targetZ = m_target->m_z;
            return 0;
        }
        float work = static_cast<RGE_Master_Action_Object *>(m_object->m_master)->m_workRate * m_task->m_workValue1
                     * m_object->m_owner->m_world->m_worldTimeDeltaSeconds;
        float repairers = (float)getBuilding()->m_builderCount;
        if (repairers > 1.0f)
            work = ((repairers - 1.0f) * 0.5f + 1.0f) / repairers * work;
        target = m_target;
        unsigned char result;
        if (target->m_master->m_masterType == 'F' || target->m_master->m_objectClass == 0x33
            || target->m_master->m_objectClass == 0x36) {
            work = work / 4.0f;
            result = static_cast<TRIBE_Combat_Object *>(target)->repair(work, static_cast<WorldPlayer *>(m_object->m_owner), 1);
        } else if (target->m_master->m_masterType == 'P') {
            result = static_cast<TRIBE_Combat_Object *>(target)->repair(work, static_cast<WorldPlayer *>(m_object->m_owner), 1);
        } else {
            result = target->addHitPoints(work);
        }
        if (result == 1)
            goto done;
        if (result == 2) {
            m_object->notify(m_object->m_id, m_object->m_id, 0x1fb, 0x26a, 0, 0);
            g_game->notify(0x6b, m_object->m_owner->m_index, m_target->m_id, 0, 0);
            setState(2);
        }
        return 0;
    }
    case 10:
        if (m_target != NULL) {
            m_timer = m_timer - m_object->m_owner->m_world->m_worldTimeDeltaSeconds;
            if (m_timer <= 0.0f) {
                g_repairDistance = m_object->distance_to(m_target) - 2.0f;
                if (g_repairDistance <= 0.1f) {
                    setState(6);
                    return 0;
                }
                m_timer = 1.0f;
                return 0;
            }
        }
        break;
    case 0xb:
        switch ((unsigned char)m_subActions->update()) {
        case 1:
        case 2:
        case 3:
        case 5:
            goto done;
        case 4:
            setTarget(NULL);
            setState(0xb);
            return 0;
        }
        break;
    case 0xd:
        m_object->notify(m_object->m_id, m_object->m_id, 0x1f9, 0x26a, 0, 0);
        setState(2);
        return 3;
    }
    return 0;
letGo:
    setTarget(NULL);
done:
    setState(1);
    return 0;
}

// 0x4c2a50
// A new target: none, to the place (0xb); another object (or the same one
// while not going to it or coming, 4 and 6), its place, the place to repair
// it from, and to it (4). 1.
// Exact (ifflip2: the target's branch first).
int TRIBE_Action_Repair::retarget(RGE_Static_Object *target, float x, float y, float z)
{
    if (target != NULL) {
        if (target != m_target || (m_state != 4 && m_state != 6)) {
            setTarget(target);
            m_targetX = target->m_x;
            m_targetY = target->m_y;
            m_targetZ = target->m_z;
            findRepairPlace();
            setState(4);
            return 1;
        }
    } else {
        m_targetX = x;
        m_targetY = y;
        m_targetZ = z;
        setTarget(NULL);
        setState(0xb);
    }
    return 1;
}

// Slot 11: given up (2); 1 (the linker's one body of this form, 0x4a6200,
// act_tow.cpp).
int TRIBE_Action_Repair::stop()
{
    setState(2);
    return 1;
}
