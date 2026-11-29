// task.h: what a kind of object can be told to do (RGE_Task) and the lists
// of them the world reads from the game's data (RGE_Task_List, by RTTI; the
// world makes TRIBE_Task_Lists, baseworld.h). A task says which action, on
// which objects, with which sprites and sounds.
//
// Original path: not known; task.cpp is provisional (the Definitive
// Edition's Game/objects/task.cpp holds RGE_Task; the code here lies at
// 0x849bf0 to 0x84b0xx; TRIBE_Task_List's at 0x868d00 joins it here). The
// class names are from RTTI (RGE_Task_List, TRIBE_Task_List) and
// the Definitive Edition (RGE_Task, which has no virtual table in this
// build); the fields' names are the Definitive Edition's and the community's
// for the data file's tasks.

#pragma once

#include <stddef.h>

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/result.h"

class RGE_Sound;
class RGE_Sprite;
class Stream;

// 0x4c bytes, a class /sdl zeroes before its constructor. Deleted with a
// plain operator delete(0x4c).
class RGE_Task {
public:
    // 0x849bf0: a task of the type 1 with its number: no action, no
    // object, the terrain and the resources none (-1).
    RGE_Task(short id);
    // Empty, and not inline: the lists call it before deleting a task (the
    // linker folded it with the other empty functions, at 0x44a090).
    ~RGE_Task();
    // 0x849c70: reads the task's fields in the data file's order, then its
    // four sprites' and two sounds' numbers, each found among the world's
    // (none for -1).
    Result load(Stream *stream, std::vector<ref_ptr<RGE_Sprite>> *sprites, std::vector<ref_ptr<RefCounted>> *sounds);

    short m_taskType;                   // +0x0, 1
    short m_id;                         // +0x2
    unsigned char m_isDefault;          // +0x4
    short m_actionType;                 // +0x6
    short m_objectGroup;                // +0x8, a class of objects
    short m_objectId;                   // +0xa
    unsigned char m_enableTargeting;    // +0xc
    unsigned char m_combatLevelFlag;    // +0xd
    short m_terrainId;                  // +0xe
    unsigned char m_targetDiplomacy;    // +0x10
    unsigned char m_carryCheck;         // +0x11
    unsigned char m_pickForConstruction;    // +0x12
    short m_resourceIn;                 // +0x14
    short m_resourceMultiplier;         // +0x16
    short m_resourceOut;                // +0x18
    short m_unusedResource;             // +0x1a
    float m_workValue1;                 // +0x1c
    float m_workValue2;                 // +0x20
    float m_workRange;                  // +0x24
    unsigned char m_autoSearchTargets;  // +0x28
    float m_searchWaitTime;             // +0x2c
    short m_gatherType;                 // +0x30
    short m_workFlag2;                  // +0x32
    RGE_Sprite *m_movingSprite;         // +0x34
    RGE_Sprite *m_proceedingSprite;     // +0x38
    RGE_Sprite *m_workingSprite;        // +0x3c
    RGE_Sprite *m_carryingSprite;       // +0x40
    RGE_Sound *m_gatherSound;           // +0x44
    RGE_Sound *m_depositSound;          // +0x48
};

// A list of tasks (0xc bytes): the world has an array of them at +0x158 and
// calls its destructor (0x84a8e0) directly.
class RGE_Task_List;
class RGE_Master_Static_Object;
class RGE_Static_Object;
class RGE_Task_List {
public:
    RGE_Task_List();                    // 0x84a8c0
    // Slot 0 (0x84aa70): a new task of a type and a number: a RGE_Task for
    // the type 1, none for any other.
    virtual RGE_Task *createTask(short type, short id);
    // Slot 1 (0x84aba0): the task a unit would carry out on a target or at a
    // place (NULL for none), of an action (-1 for any): for a target (an
    // annex's head building in its place) first a targeting task when the
    // target is alive and has a combat level, then one for its master's
    // number, then one for its master's class, each one that slot 3 lets
    // apply; then one for the terrain of the place. None at all for the
    // mode 2. The master is not read here (TRIBE_Task_List's reads it).
    virtual RGE_Task *findTask(RGE_Static_Object *unit, RGE_Master_Static_Object *master, RGE_Static_Object *target,
                              float x, float y, float z, short action, int mode);
    // Slot 2 (0x84adb0): whether a task is of action 7.
    virtual int vfunc_2(RGE_Task *task);
    // Slot 3 (0x84a920): whether a task of a unit applies to a target: one
    // that must carry something needs a target holding some, the actions 3
    // and 0x6a never, then by the task's diplomacy (1 the unit's own, 2 a
    // player's it is not allied with, 3 Gaia's, 4 its own, its mutual
    // allies' or Gaia's, 5 an unallied player's or, for a unit with a
    // combat level, Gaia's, 6 another's), and never the unit itself.
    virtual int taskAppliesTo(RGE_Task *task, RGE_Static_Object *unit, RGE_Static_Object *target);
    ~RGE_Task_List();                   // 0x84a8e0
    // 0x84ab20: deletes the tasks.
    void clear();
    // 0x84add0: the list read from the data file: the tasks' number, then
    // each one's type, made by slot 0, and read with the world's sprites and
    // sounds (+0x94, +0x88).
    Result load(Stream *stream, std::vector<ref_ptr<RGE_Sprite>> *sprites, std::vector<ref_ptr<RefCounted>> *sounds);

    RGE_Task **m_tasks;                 // +0x4
    short m_count;                      // +0x8
};

// The list of tasks the world reads (TRIBE_Task_List, by RTTI; vtable
// 0x9db0bc): its constructor is inline (baseworld.cpp makes them).
class TRIBE_Task_List : public RGE_Task_List {
public:
    TRIBE_Task_List() {}
    // Slot 1 (0x868d00): the game's tasks before RGE_Task_List's: to enter a
    // building that holds the unit's class (none while it packs or
    // unpacks), to capture (attribute 0x39 at a master 0x6d; the masters
    // 0x1c0 and 0x222 by the player's attribute 95), to deposit what it
    // carries at its drop site, to build its own foundation, to farm, to
    // enter, to trade, to repair, then by the unit's class to convert, pick
    // up a relic, heal, transport over a wall, guard and hunt; for any other
    // RGE_Task_List's slot 1 of any action.
    RGE_Task *findTask(RGE_Static_Object *unit, RGE_Master_Static_Object *master, RGE_Static_Object *target, float x,
                      float y, float z, short action, int mode) override;
    // Slot 2 (0x869ac0): action 0x68 too.
    int vfunc_2(RGE_Task *task) override;
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RGE_Task, m_autoSearchTargets) == 0x28, "");
static_assert(offsetof(RGE_Task, m_movingSprite) == 0x34, "");
static_assert(sizeof(RGE_Task) == 0x4c, "");
static_assert(sizeof(RGE_Task_List) == 0xc, "");
#endif
