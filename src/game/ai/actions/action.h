// action.h: RGE_Action, the base of everything a unit does (the virtual
// table 0x9b3a34, 24 slots; 0x40 bytes); the list of actions an action can
// hold is RGE_Action_List (act_list.h).
//
// Original path: not known; game/ai/actions/action.cpp is the Definitive
// Edition's path for the class, and provisional here (its code lies at
// 0x4a45d0, in front of act_bird.cpp's). The class names are from RTTI; the
// member names follow the Definitive Edition's, the slot names are ours.
// Partly reconstructed: the constructors (the second from a saved game),
// the destructor, slots 1, 2 (the read from a saved game), 4 (the rehook)
// and 5 (the save), the type (slot 6) and the targets (slots 19, 21 and
// 22).

#pragma once

#include "engine/strings/strings.h"

#include <stddef.h>

#include "engine/result.h"
#include "game/ai/actions/act_list.h"

class RGE_Master_Static_Object;
class RGE_Static_Object;
class RGE_Sprite;
class RGE_Task;
class Stream;

class RGE_Action {
public:
    // 0x4a45d0: no targets (-1); the object set through slot 1 when asked.
    RGE_Action(RGE_Static_Object *unit, int setUnit);
    // 0x4a4610: read from a saved game for an object (slot 2's read, when
    // asked: its result into *result); the derived actions' constructors
    // from a stream read their own members after it.
    RGE_Action(Result *result, Stream *stream, RGE_Static_Object *object, int load);

    // 0x4a4700 (0x4a4760 deleting): the targets let go (slots 21 and 22)
    // and the list of actions deleted.
    virtual ~RGE_Action();                                              // slot 0
    // Slot 1 (0x4a5880): the object that carries the action out; the
    // action made empty for it and given a new list of actions (slot 3).
    // 1.
    virtual int setObject(RGE_Static_Object *object);
    // Slot 2 (0x4a5330): the action read from a saved game for an object.
    virtual Result setup(Stream *stream, RGE_Static_Object *object);
    // Slot 3 (0x4a4860): a new list of actions for the action's object (the
    // object passed is not used).
    virtual RGE_Action_List *createActionList(RGE_Static_Object *object);
    // Slot 4 (0x4a4b60): after every object of a saved game is read, the
    // targets' numbers setup kept made objects again (the world's of that
    // number: a failure for none) and the list's actions rehooked.
    virtual Result rehook();
    // Slot 5 (0x4a4cd0): the action into a saved game (what setup reads).
    virtual Result save(Stream *stream);
    // Slot 6 (0x4a5910): its type (+0x4), which the lists compare.
    virtual short getActionType();
    virtual void onMadeFirst(unsigned char unk);                            // slot 7, 0x43a3d0 (empty)
    // Slots 8 and 9 (0x4a4b20, one body): the targets let go once gone
    // (their state above 6); 1. The lists run slot 8 (or the update) on
    // their first action and slot 9 on the others.
    virtual char updateWhileCarried();
    virtual char updateQueued();
    // Slot 10: its update; its state after (1 done, 3 failed: the action
    // lists drop it then).
    virtual char update();                                            // slot 10, 0x4a5920
    virtual int stop();                                             // slot 11, 0x439d50 (0)
    // Slots 12 and 13 (0x4773a0, one body: 0): a new target (an object and
    // a place) for an action under way; slot 12's 1 means the action took
    // it (the combat objects' slot 96 then keeps it), slot 13's result is
    // not read (TRIBE_Combat_Object 0x8c9ea0). The Definitive Edition's
    // slots 9 and 10.
    virtual int offerTarget(RGE_Static_Object *target, float x, float y, float z);
    virtual int retarget(RGE_Static_Object *target, float x, float y, float z);
    // Slot 14 (0x453b60, the linker's one body of one argument that returns
    // 0; no action overrides it): 0.
    virtual char vfunc_14(int unk) { return 0; }
    // Slot 15 (0x4a4cc0, the linker's one body of two arguments): 0.
    virtual char vfunc_15(int unk1, int unk2) { return 0; }
    // Slot 16 (0x4a4790): the object's master changed to another: the new
    // master's task of the same action type found (from the last); the
    // object's sprite, when it is one of that task's, set again; slot 17
    // and the sub-actions (their list's slot 7) told; the task taken. With
    // no task (or the master none), slot 17 and the sub-actions told of no
    // tasks.
    virtual void changeMaster(RGE_Master_Static_Object *master);
    // Slot 17 (empty here: 0x43c7a0, the linker's one empty body of three
    // arguments): the object's master changed to another, with the task it
    // had and the one it has now; the sprites the action holds that were
    // the old ones become the new ones.
    virtual void replaceTaskSprites(RGE_Master_Static_Object *master, RGE_Task *oldTask, RGE_Task *newTask);
    // Slot 18 (0x4a48f0): the name of its state, for a debugging display.
    virtual String getStateName();
    // Slot 19 (0x4a4b00): its target (+0x18 through its object's world), NULL for none.
    virtual RGE_Static_Object *getTarget();
    // Slot 20 (0x4a4ae0): its second target (+0x1c through its object's
    // world), NULL for none.
    virtual RGE_Static_Object *getTarget2();
    // Slots 21 (0x4a52c0) and 22 (0x4a5250): the first and the second
    // target (null for none): the old one (found again by its number in the
    // world) told it is let go (its slot 53), the new one told it is taken
    // (its slot 52) and its number kept; slot 23 (0x4a5240): the state.
    virtual void setTarget(RGE_Static_Object *target);
    virtual void setTarget2(RGE_Static_Object *target);
    virtual void setState(unsigned char state);

    // 0x4a58e0, 0x4a58f0 and 0x4a5900: the target place. The second is the
    // linker's one body for getters of a float at +0x24, written in
    // rmm_base.cpp (RGE_Random_Map_Module::getPriority).
    float getTargetX();
    float getTargetY();
    float getTargetZ();
    // 0x4a5230: +0x3c set (a move made for a build: 1).
    void setSubActionValue(unsigned char value);
    // 0x4a58d0: +0x3c (the world's dump in game.cpp reads it).
    unsigned char getSubActionValue();

    short m_actionType;                // +0x4
    RGE_Static_Object *m_object;        // +0x8, the object that carries it out
    unsigned char m_state;              // +0xc
    RGE_Static_Object *m_target;        // +0x10
    RGE_Static_Object *m_target2;       // +0x14
    int m_targetId;                     // +0x18, -1
    int m_target2Id;                    // +0x1c, -1
    float m_targetX;                    // +0x20
    float m_targetY;                    // +0x24
    float m_targetZ;                    // +0x28
    float m_timer;                      // +0x2c
    RGE_Task *m_task;                   // +0x30
    RGE_Action_List *m_subActions;      // +0x34
    RGE_Sprite *m_sprite;               // +0x38
    unsigned char m_subActionValue;     // +0x3c
    unsigned char m_targetMovedState;   // +0x3d, 0
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RGE_Action, m_actionType) == 0x4, "");
static_assert(offsetof(RGE_Action, m_state) == 0xc, "");
static_assert(offsetof(RGE_Action, m_targetId) == 0x18, "");
static_assert(offsetof(RGE_Action, m_timer) == 0x2c, "");
static_assert(offsetof(RGE_Action, m_subActions) == 0x34, "");
static_assert(offsetof(RGE_Action, m_targetMovedState) == 0x3d, "");
static_assert(sizeof(RGE_Action) == 0x40, "");
#endif
