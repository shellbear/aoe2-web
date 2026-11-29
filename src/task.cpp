// task.cpp: see task.h. Reconstructed: RGE_Task's constructor and reading,
// and RGE_Task_List's constructor, destructor, slots 0 to 3, clearing and
// reading; TRIBE_Task_List's slots 1 and 2 (0x868d00, 0x869ac0: their
// original file is not known).

#include "task.h"

#include <stdlib.h>
#include <string.h>

#include "Decomp/Placeholders.h"
#include "engine/render/sprite.h"
#include "game/baseworld.h"
#include "game/world/worldplayerbase.h"
#include "m_s_obj.h"
#include "map.h"
#include "rgesound.h"
#include "stat_obj.h"
#include "t_b_obj.h"
#include "tmasterobject.h"

#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x849bf0
// 0.85: the stores match; the executable writes the floats' zeros as
// immediates where this build reuses a register.
RGE_Task::RGE_Task(short id)
{
    m_isDefault = 0;
    m_taskType = 1;
    m_id = id;
    m_actionType = 0;
    m_objectGroup = 0;
    m_objectId = 0;
    m_enableTargeting = 0;
    m_combatLevelFlag = 0;
    m_terrainId = -1;
    m_resourceIn = -1;
    m_resourceMultiplier = -1;
    m_resourceOut = -1;
    m_unusedResource = -1;
    m_gatherType = 0;
    m_workFlag2 = 0;
    m_targetDiplomacy = 0;
    m_carryCheck = 0;
    m_pickForConstruction = 0;
    m_movingSprite = NULL;
    m_proceedingSprite = NULL;
    m_workingSprite = NULL;
    m_carryingSprite = NULL;
    m_gatherSound = NULL;
    m_depositSound = NULL;
    m_workValue1 = 0.0f;
    m_workValue2 = 0.0f;
    m_workRange = 0.0f;
    m_autoSearchTargets = 0;
    m_searchWaitTime = 0.0f;
}

// The destructor (at 0x44a090, folded) is in Decomp/Folded.cpp: defined
// here, its empty body let the compiler drop the lists' calls to it, which
// the executable makes (RGE_Task_List::clear is exact so).

// 0x849c70
// Checked against empires2_x2_p1.dat: 1,402 lists, 1,394 present, 1,943
// tasks, all of the type 1. Each sprite and sound is looked up in place: a
// counted pointer made for the moment (none for -1, or the world's) whose
// pointer is kept (written at each, 1.000; an inline helper the
// compiler keeps out of line scores 0.77).
Result RGE_Task::load(Stream *stream, std::vector<ref_ptr<RGE_Sprite>> *sprites,
                      std::vector<ref_ptr<RefCounted>> *sounds)
{
    RESULT_CHECK(stream->Read(&m_id, 2));
    RESULT_CHECK(stream->Read(&m_isDefault, 1));
    RESULT_CHECK(stream->Read(&m_actionType, 2));
    RESULT_CHECK(stream->Read(&m_objectGroup, 2));
    RESULT_CHECK(stream->Read(&m_objectId, 2));
    RESULT_CHECK(stream->Read(&m_terrainId, 2));
    RESULT_CHECK(stream->Read(&m_resourceIn, 2));
    RESULT_CHECK(stream->Read(&m_resourceMultiplier, 2));
    RESULT_CHECK(stream->Read(&m_resourceOut, 2));
    RESULT_CHECK(stream->Read(&m_unusedResource, 2));
    RESULT_CHECK(stream->Read(&m_workValue1, 4));
    RESULT_CHECK(stream->Read(&m_workValue2, 4));
    RESULT_CHECK(stream->Read(&m_workRange, 4));
    RESULT_CHECK(stream->Read(&m_autoSearchTargets, 1));
    RESULT_CHECK(stream->Read(&m_searchWaitTime, 4));
    RESULT_CHECK(stream->Read(&m_enableTargeting, 1));
    RESULT_CHECK(stream->Read(&m_combatLevelFlag, 1));
    RESULT_CHECK(stream->Read(&m_gatherType, 2));
    RESULT_CHECK(stream->Read(&m_workFlag2, 2));
    RESULT_CHECK(stream->Read(&m_targetDiplomacy, 1));
    RESULT_CHECK(stream->Read(&m_carryCheck, 1));
    RESULT_CHECK(stream->Read(&m_pickForConstruction, 1));
    short id;
    RESULT_CHECK(stream->Read(&id, 2));
    m_movingSprite = (id == -1 ? ref_ptr<RGE_Sprite>() : (*sprites)[id]).pointer;
    RESULT_CHECK(stream->Read(&id, 2));
    m_proceedingSprite = (id == -1 ? ref_ptr<RGE_Sprite>() : (*sprites)[id]).pointer;
    RESULT_CHECK(stream->Read(&id, 2));
    m_workingSprite = (id == -1 ? ref_ptr<RGE_Sprite>() : (*sprites)[id]).pointer;
    RESULT_CHECK(stream->Read(&id, 2));
    m_carryingSprite = (id == -1 ? ref_ptr<RGE_Sprite>() : (*sprites)[id]).pointer;
    RESULT_CHECK(stream->Read(&id, 2));
    m_gatherSound = static_cast<RGE_Sound *>((id == -1 ? ref_ptr<RefCounted>() : (*sounds)[id]).pointer);
    RESULT_CHECK(stream->Read(&id, 2));
    m_depositSound = static_cast<RGE_Sound *>((id == -1 ? ref_ptr<RefCounted>() : (*sounds)[id]).pointer);
    return Result("", 0);
}

// 0x84a8c0
RGE_Task_List::RGE_Task_List()
{
    m_count = 0;
    m_tasks = NULL;
}

// 0x84a8e0
RGE_Task_List::~RGE_Task_List()
{
    clear();
}

// 0x84a920
// 0.97: the tests and returns match; the executable shares the diplomacy 1
// and 3's last test, where this build repeats it.
int RGE_Task_List::taskAppliesTo(RGE_Task *task, RGE_Static_Object *unit, RGE_Static_Object *target)
{
    if (task->m_carryCheck == 1) {
        if (target->m_heldAttribute == -1)
            return 0;
        if (target->m_heldAmount <= 0.0f)
            return 0;
    }
    if (task->m_actionType == 3)
        return 0;
    if (task->m_actionType == 0x6a)
        return 0;
    switch (task->m_targetDiplomacy) {
    case 1:
        if (target->m_owner != unit->m_owner)
            return 0;
        break;
    case 2:
        if (target->m_owner == unit->m_owner)
            return 0;
        if (target->m_owner->m_index == 0)
            return 0;
        if (unit->m_owner->getRelationWith(target->m_owner) == 0)
            return 0;
        break;
    case 3:
        if (target->m_owner->m_index != 0)
            return 0;
        break;
    case 4:
        if (target->m_owner == unit->m_owner)
            return 1;
        if (target->m_owner->m_index != 0 && unit->m_owner->isAllyOf(target->m_owner) &&
            target->m_owner->isAllyOf(unit->m_owner))
            return 1;
        if (target->m_owner->m_index == 0)
            return 1;
        return 0;
    case 5:
        if (target->m_owner == unit->m_owner)
            return 0;
        if (target->m_owner->m_index != 0 && unit->m_owner->getRelationWith(target->m_owner) == 0)
            return 0;
        if (target->m_owner->m_index == 0 && unit->m_master->m_combatLevel == 0)
            return 0;
        break;
    case 6:
        if (target->m_owner == unit->m_owner)
            return 0;
        break;
    }
    if (unit == target)
        return 0;
    return 1;
}

// 0x84aa70
RGE_Task *RGE_Task_List::createTask(short type, short id)
{
    if (type == 1)
        return new RGE_Task(id);
    return NULL;
}

// 0x84ab20
// Exact: the executable calls the task's empty
// destructor (0x44a090) before deleting it, which this build now does too
// with the destructor's body out of this file (Decomp/Folded.cpp); 0.911
// when this build sees the empty body and drops the call.
void RGE_Task_List::clear()
{
    if (m_tasks != NULL) {
        for (short i = 0; i < m_count; i++) {
            if (m_tasks[i] != NULL) {
                delete m_tasks[i];
                m_tasks[i] = NULL;
            }
        }
        free(m_tasks);
        m_tasks = NULL;
    }
    m_count = 0;
}

// 0x84aba0
RGE_Task *RGE_Task_List::findTask(RGE_Static_Object *unit, RGE_Master_Static_Object *master,
                                 RGE_Static_Object *target, float x, float y, float z, short action, int mode)
{
    if (m_count == 0 || mode == 2)
        return NULL;
    if (target != NULL) {
        if (target->m_master->m_masterType == 'P' &&
            static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
            target = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding;
        if (target != NULL) {
            if (target->m_state < 3 && target->m_master->m_combatLevel > 0) {
                for (int i = 0; i < m_count; i++) {
                    RGE_Task *task = m_tasks[i];
                    if (task->m_enableTargeting > 0 && taskAppliesTo(task, unit, target) != 0) {
                        if (action == -1)
                            return task;
                        if (action == task->m_actionType)
                            return task;
                    }
                }
            }
            for (int i = 0; i < m_count; i++) {
                RGE_Task *task = m_tasks[i];
                if (task->m_objectId == target->m_master->m_id && taskAppliesTo(task, unit, target) != 0 &&
                    (action == -1 || action == task->m_actionType))
                    return task;
            }
            for (int i = 0; i < m_count; i++) {
                RGE_Task *task = m_tasks[i];
                if (task->m_objectGroup == target->m_master->m_objectClass && taskAppliesTo(task, unit, target) != 0) {
                    if (action == -1)
                        return task;
                    if (action == task->m_actionType)
                        return task;
                }
            }
        }
    }
    if (x != -1.0f && y != -1.0f) {
        short tileX = (short)x;
        if (tileX >= 0) {
            RGE_Map *map = unit->m_owner->m_world->m_map;
            short tileY;
            if (tileX < map->m_width && (tileY = (short)y) >= 0 && tileY < map->m_height) {
                short terrain = map->terrainAt(tileX, tileY);
                for (int i = 0; i < m_count; i++) {
                    RGE_Task *task = m_tasks[i];
                    if (task->m_terrainId == terrain) {
                        if (action == -1)
                            return task;
                        if (action == task->m_actionType)
                            return task;
                    }
                }
            }
        }
    }
    return NULL;
}

// 0x84adb0
int RGE_Task_List::vfunc_2(RGE_Task *task)
{
    return task->m_actionType == 7;
}

// 0x84add0
Result RGE_Task_List::load(Stream *stream, std::vector<ref_ptr<RGE_Sprite>> *sprites,
                           std::vector<ref_ptr<RefCounted>> *sounds)
{
    if (m_tasks != NULL)
        clear();
    RESULT_CHECK(stream->Read(&m_count, 2));
    if (m_count > 0) {
        m_tasks = (RGE_Task **)calloc(m_count, 4);
        for (int i = 0; i < m_count; i++) {
            short type;
            RESULT_CHECK(stream->Read(&type, 2));
            m_tasks[(short)i] = createTask(type, (short)i);
            RESULT_CHECK(m_tasks[(short)i]->load(stream, sprites, sounds));
        }
    }
    return Result();
}

// 0x868d00
// 0.95: the calls, tests and returns match in order (read from the
// instructions: the pseudocode loses several branches); the executable
// copies the place's three floats into its frame at the start and keeps
// other values in other frame slots.
RGE_Task *TRIBE_Task_List::findTask(RGE_Static_Object *unit, RGE_Master_Static_Object *master,
                                   RGE_Static_Object *target, float x, float y, float z, short action, int mode)
{
    int none = 0;
    if (mode == 1 || action == 3) {
        // A unit's own or a mutual ally's finished building that holds units
        // of its class: entering it, unless it packs or unpacks.
        if (target != NULL &&
            (target->m_owner == unit->m_owner ||
             (unit->m_owner->isAllyOf(target->m_owner) && target->m_owner->isAllyOf(unit->m_owner))) &&
            target->m_owner->m_index != 0 && target->m_state == 2 && target->m_master->m_masterType == 'P' &&
            master->m_masterType == 'F') {
            TRIBE_Building_Object *building = static_cast<TRIBE_Building_Object *>(target);
            if (building->m_headBuilding != NULL)
                building = building->m_headBuilding;
            TRIBE_Master_Building_Object *kind = (TRIBE_Master_Building_Object *)building->m_master;
            if (kind->m_garrisonCapacity > 0) {
                for (int i = 0; i < m_count; i++) {
                    RGE_Task *task = m_tasks[i];
                    if (task->m_actionType == 3 && task->m_objectGroup == 3 && (action == -1 || action == 3)) {
                        int holds = 0;
                        unsigned char garrison = kind->m_garrisonType;
                        switch (master->m_objectClass) {
                        case 0:
                        case 6:
                        case 0x23:
                        case 0x2c:
                        case 0x2d:
                        case 0x2e:
                        case 0x32:
                        case 0x38:
                            holds = (garrison >> 1) & 1;
                            break;
                        case 4:
                        case 0x13:
                        case 0x3b:
                            holds = garrison & 1;
                            break;
                        case 0xc:
                        case 0x17:
                        case 0x24:
                        case 0x2f:
                        case 0x39:
                            holds = (garrison >> 2) & 1;
                            break;
                        case 0x12:
                        case 0x2b:
                            if (master->m_id != 0x307 && (garrison & 8) != 0)
                                holds = 1;
                            break;
                        }
                        if ((master->m_id == 0x307 && (garrison & 4) != 0) || holds) {
                            short doing;
                            short itemId;
                            short percent;
                            building->getCurrentActivity(&doing, &itemId, &percent, 0, 0);
                            if (doing == 0x7c || doing == 0x7d)
                                return NULL;
                            return task;
                        }
                    }
                }
            }
            if (action == -1) {
                if (master->m_objectClass == 4)
                    none = 1;
                goto searched;
            }
        }
        if (action == 3 && (target == NULL || (target->m_master->m_traits & 1) == 0))
            return NULL;
    }
searched:
    if (mode == 2)
        return NULL;
    if (unit != NULL && (unit->m_master->m_id == 0x1c0 || unit->m_master->m_id == 0x2ef) && target != NULL &&
        (target->m_master->m_id == 0x41 || target->m_master->m_id == 0x402 || target->m_master->m_id == 0x3fb))
        return NULL;
    if (target != NULL && target->m_master->m_masterType == 'P' &&
        static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
        target = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding;

    if (unit != NULL) {
        // Capturing.
        if (unit->m_heldAttribute == 0x39 && target != NULL && target->m_state == 2 &&
            target->m_owner->m_index == unit->m_owner->m_index && target->m_master->m_id == 0x6d) {
            for (int i = 0; i < m_count; i++) {
                if (m_tasks[i]->m_actionType == 0x87)
                    return m_tasks[i];
            }
        }
        if (unit->m_owner->m_attributes[95] == 2.0f &&
            (unit->m_master->m_id == 0x1c0 || unit->m_master->m_id == 0x222) && target != NULL &&
            target->m_master->m_objectClass == 4 &&
            unit->m_owner->isEnemy(WorldPlayerIndexIncludingGaia(target->m_owner->m_index))) {
            for (int i = 0; i < m_count; i++) {
                if (m_tasks[i]->m_actionType == 0x87)
                    return m_tasks[i];
            }
        }
        if (unit->m_owner->m_attributes[95] == 3.0f &&
            (unit->m_master->m_id == 0x1c0 || unit->m_master->m_id == 0x222) && target != NULL &&
            target->m_master->m_objectClass == 3 && unit->m_owner->isEnemyOf(target->m_owner)) {
            for (int i = 0; i < m_count; i++) {
                if (m_tasks[i]->m_actionType == 0x7a)
                    return m_tasks[i];
            }
        }
        // Depositing what it carries at its own finished drop site.
        short held = unit->m_heldAttribute;
        if (held != -1 && unit->m_heldAmount > 0.0f && target != NULL && target->m_state == 2 &&
            target->m_owner->m_index == unit->m_owner->m_index) {
            bool known = false;
            int site;
            int otherSite = -1;
            if (master->m_objectClass == 0x15) {
                if (held == 9 || held == 0x11) {
                    site = 0x2d;
                    known = true;
                }
            } else {
                switch (held) {
                case 0:
                case 0xf:
                case 0x10:
                case 0x11:
                    otherSite = 0x44;
                    site = 0x6d;
                    known = true;
                    break;
                case 1:
                    otherSite = 0x232;
                    site = 0x6d;
                    known = true;
                    break;
                case 2:
                case 3:
                case 0x38:
                    otherSite = 0x248;
                    site = 0x6d;
                    known = true;
                    break;
                }
            }
            if (known) {
                int id = target->m_master->m_id;
                if (id == site || id == otherSite) {
                    for (int i = 0; i < m_count; i++) {
                        RGE_Task *task = m_tasks[i];
                        if (task->m_resourceIn == held &&
                            (task->m_actionType == 5 || task->m_actionType == 0x6e || task->m_actionType == 0x6f) &&
                            (action == -1 || action == task->m_actionType))
                            return task;
                    }
                }
                if (id == site || id == otherSite)
                    return NULL;
            }
        }
    }

    if (target != NULL) {
        if (unit != NULL) {
            // Building its own foundation, unless it packs or unpacks.
            if (target->m_owner == unit->m_owner && target->m_master->m_masterType == 'P' && target->m_state == 0) {
                short doing;
                short itemId;
                short percent;
                static_cast<TRIBE_Combat_Object *>(target)->getCurrentActivity(&doing, &itemId, &percent, 0, 0);
                if ((short)percent == 100)
                    doing = 0;
                if (doing != 0x7c && doing != 0x7d) {
                    for (int i = 0; i < m_count; i++) {
                        if (m_tasks[i]->m_actionType == 0x65 && (action == -1 || action == 0x65))
                            return m_tasks[i];
                    }
                    return NULL;
                }
            }
            // Farming: its own farm, or one nobody works.
            if (target->m_master->m_id == 0x32 || target->m_master->m_id == 0x4a3) {
                for (int i = 0; i < m_count; i++) {
                    RGE_Task *task = m_tasks[i];
                    if (task->m_actionType == 5 && (task->m_objectId == 0x32 || task->m_objectId == 0x4a3) &&
                        (action == -1 || action == 5)) {
                        if (target->m_owner == unit->m_owner || target->m_workerCount == 0)
                            return task;
                    }
                }
                if (unit->m_master->m_objectClass == 4 && action == -1)
                    return NULL;
            }
            // Entering its own or a mutual ally's.
            if (target->m_owner == unit->m_owner ||
                (unit->m_owner->isAllyOf(target->m_owner) && target->m_owner->isAllyOf(unit->m_owner))) {
                if (target->m_state < 3 && (target->m_master->m_traits & 1) != 0) {
                    for (int i = 0; i < m_count; i++) {
                        RGE_Task *task = m_tasks[i];
                        if (task->m_actionType == 3 && task->m_objectGroup == target->m_master->m_objectClass &&
                            (action == -1 || action == 3))
                            return task;
                    }
                    if (action == 3)
                        return NULL;
                    if (action == -1)
                        none = 1;
                }
            }
        }
        // Trading.
        if (target->m_state < 3) {
            short id = target->m_master->m_id;
            if (id == 0x2d || id == 0x54) {
                for (int i = 0; i < m_count; i++) {
                    RGE_Task *task = m_tasks[i];
                    if (task->m_actionType == 0x6f &&
                        (task->m_objectId == id || task->m_objectGroup == target->m_master->m_objectClass) &&
                        (action == -1 || action == 0x6f))
                        return task;
                }
            }
        }
        // Repairing its own, Gaia's or an ally's building, wall or ship.
        if (unit != NULL &&
            (target->m_owner == unit->m_owner || target->m_owner->m_index == 0 ||
             unit->m_owner->isAllyOf(target->m_owner)) &&
            (target->m_master->m_masterType == 'P' || target->m_master->m_objectClass == 0x14 ||
             target->m_master->m_objectClass == 0x15 || target->m_master->m_objectClass == 0x16 ||
             target->m_master->m_objectClass == 2 || target->m_master->m_objectClass == 0x35 ||
             target->m_master->m_objectClass == 0xd || target->m_master->m_objectClass == 0x33 ||
             target->m_master->m_objectClass == 0x36 || target->m_master->m_objectClass == 0x37) &&
            target->m_hitPoints < (float)target->m_master->m_hitPoints && target->m_state < 3) {
            for (int i = 0; i < m_count; i++) {
                RGE_Task *task = m_tasks[i];
                if (task->m_actionType == 0x6a && (task->m_objectGroup == -1 || task->m_objectGroup == 0) &&
                    (action == -1 || action == 0x6a))
                    return task;
            }
        }
    }

    if (none)
        return NULL;
    if (unit != NULL) {
        short kind = master->m_objectClass;
        if (kind == 0x12) {
            // A monk: converting an unallied player's living object,
            // picking up a relic, healing its own or an ally's.
            if (target == NULL)
                return NULL;
            if (target->m_owner != unit->m_owner && target->m_state < 3 && target->m_owner->m_index > 0 &&
                !unit->m_owner->isAllyOf(target->m_owner)) {
                short group = target->m_master->m_objectClass;
                if (group != 1 && group != 0x3c && group != 0x2a && group != 0x3a && group != 0xe &&
                    !FUN_004aa9c0(target->m_master->m_id)) {
                    for (int i = 0; i < m_count; i++) {
                        if (m_tasks[i]->m_actionType == 0x68 && (action == -1 || action == 0x68))
                            return m_tasks[i];
                    }
                    return NULL;
                }
            }
            if (target->m_master->m_objectClass == 0x2a) {
                for (int i = 0; i < m_count; i++) {
                    if (m_tasks[i]->m_actionType == 0x84 && (action == -1 || action == 0x84))
                        return m_tasks[i];
                }
            }
            if (target->m_owner == unit->m_owner || unit->m_owner->isAllyOf(target->m_owner)) {
                if (target->m_hitPoints < (float)target->m_master->m_hitPoints && target->m_state < 3) {
                    short group = target->m_master->m_objectClass;
                    if (group != 0x15 && group != 2 && group != 0x14 && group != 0x16 && group != 0x35 &&
                        group != 0x33 && group != 0x36 && group != 0xd && group != 0x37 && group != 1 &&
                        group != 0x1b && group != 0x34 && group != 0x27 && group != 3) {
                        for (int i = 0; i < m_count; i++) {
                            if (m_tasks[i]->m_actionType == 0x69 && (action == -1 || action == 0x69))
                                return m_tasks[i];
                        }
                    }
                }
            }
            return NULL;
        }
        // The class 0x35 converts ships, walls, gates and siege.
        if (kind == 0x35 && target != NULL && target->m_owner != unit->m_owner && target->m_state < 3 &&
            target->m_owner->m_index > 0 && !unit->m_owner->isAllyOf(target->m_owner)) {
            short group = target->m_master->m_objectClass;
            if (group == 2 || group == 0x14 || group == 0x15 || group == 0x16 || group == 0x35) {
                for (int i = 0; i < m_count; i++) {
                    if (m_tasks[i]->m_actionType == 0x68 && (action == -1 || action == 0x68))
                        return m_tasks[i];
                }
                return NULL;
            }
        }
        if (master->m_objectClass == 0xd && master->m_id == 0x451 && target != NULL) {
            if (target->m_state < 3 && target->m_master->m_objectClass == 0x1b) {
                for (int i = 0; i < m_count; i++) {
                    if (m_tasks[i]->m_actionType == 0xe && (action == -1 || action == 0xe))
                        return m_tasks[i];
                }
                return NULL;
            }
        }
        if (target != NULL) {
            // Guarding, only when asked for.
            if (target->m_state < 3 &&
                (target->m_owner == unit->m_owner || unit->m_owner->isAllyOf(target->m_owner) ||
                 target->m_master->m_objectClass == 1)) {
                for (int i = 0; i < m_count; i++) {
                    if (m_tasks[i]->m_actionType == 0xd) {
                        if (action != 0xd)
                            return NULL;
                        return m_tasks[i];
                    }
                }
            }
            // Hunting, for the class 4.
            if (target->m_master->m_objectClass == 0x3a && unit->m_master->m_objectClass == 4) {
                for (int i = 0; i < m_count; i++) {
                    RGE_Task *task = m_tasks[i];
                    if (task->m_actionType == 0x6e && task->m_objectGroup == 0x3a && (action == -1 || action == 0x6e))
                        return task;
                }
                return NULL;
            }
        }
    }
    return RGE_Task_List::findTask(unit, master, target, x, y, z, -1, 0);
}

// 0x869ac0
int TRIBE_Task_List::vfunc_2(RGE_Task *task)
{
    if (task->m_actionType == 0x68)
        return 1;
    return RGE_Task_List::vfunc_2(task);
}
