// act_list.h: RGE_Action_List (by RTTI; the virtual table 0x9b3f94, 8 slots;
// 0xc bytes): the actions of an object, or the sub-actions of an action, as
// a singly linked list whose head is the action being carried out.
//
// Original path: not known; the class's code (0x4ac880-0x4adbff) lies
// between act_gath.cpp's and act_misl.cpp's, where an act_list.cpp sorts:
// the name is provisional (the Definitive Edition's is ActionList.cpp). The
// member names follow the Definitive Edition's where it has them.
// Partly reconstructed: the constructor, the destructors, slots 1 and 2
// (the actions of a saved game and of a task, rgeactions.h), the load, the
// rehook and the save, removing the actions (0x4ad280, 0x4ad7f0), the
// first and the test of a type (0x4ad2e0, 0x4ad380), and
// what passes on to the first action (0x4ac920 to 0x4ac990, 0x4ad360).

#pragma once

#include "engine/strings/strings.h"

#include <stddef.h>

#include "engine/result.h"

class RGE_Action;
class RGE_Master_Static_Object;
class RGE_Static_Object;
class RGE_Task;
class Stream;

// A node of the list (8 bytes, malloc'd and freed: no constructor).
struct RGE_Action_Node {
    RGE_Action *action;                 // +0x0
    RGE_Action_Node *next;              // +0x4
};

class RGE_Action_List {
public:
    // 0x4ac880: empty, for the object.
    RGE_Action_List(RGE_Static_Object *object);

    // 0x4ac8a0 (0x4ac8f0 deleting): every action removed (0x4ad280).
    virtual ~RGE_Action_List();                                         // slot 0
    // Slot 1 (0x4acb70): an action of a type read from a saved game for
    // the object (its constructor from a stream; the read's result into
    // *result), NULL for a type the list does not know.
    virtual RGE_Action *loadAction(Result *result, class Stream *stream, short type);
    // Slot 2: an action made for a task (5 arguments).
    virtual RGE_Action *createAction(RGE_Task *task, RGE_Static_Object *target, float x, float y, float z); // slot 2, 0x4ace70
    virtual char updateWhileCarried();                                             // slot 3, 0x4ad3c0 (the update)
    virtual char update();                                             // slot 4, 0x4ada60
    virtual String vfunc_5();                                           // slot 5, 0x4ad2f0 (a string returned)
    // Slots 6 and 7 (0x4acb10, 0x4acb40): each action told of the object's
    // new master (its slot 16; the master passed as a number by
    // RGE_Action_Object::upgradeTo), or of the new master and tasks (slot 17).
    virtual void changeMaster(int master);
    virtual void replaceTaskSprites(RGE_Master_Static_Object *master, RGE_Task *oldTask, RGE_Task *newTask);

    // 0x4ac9e0: an action put first (its slot 7 told, 1) while the object
    // is alive (its state below 3); deleted otherwise.
    void addAction(RGE_Action *action);
    // 0x4aca40: an action put last (its slot 7 told, 1) while the object
    // is alive (its state below 3); deleted otherwise.
    void appendAction(RGE_Action *action);
    // 0x4ad280: every action removed, the first one by one (0x4ad7f0).
    void removeAll();
    // 0x4ad2a0: its first action of a type, NULL for none.
    RGE_Action *getByType(int type);
    // 0x4ad880: what a saved game keeps of the actions: each one's save,
    // then the end.
    Result save(class Stream *stream);
    // 0x4ad410: the actions read back from a saved game (what save
    // writes): the list emptied, then each type and its action (slot 1)
    // put last, up to a type 0.
    Result load(class Stream *stream);
    // 0x4ad680: each action's links rehooked (their slot 4) after every
    // object of a saved game is read.
    Result rehook();
    // 0x4ac970: the first action's slot 11 (asked to stop: 1 when it
    // handles that itself, as an attack does), 0 with no action (the
    // action object's slot 45 calls it).
    int stopFirstAction();
    // 0x4ad360: the task of the action carried out (its +0x30), NULL with
    // no action (the action object's slot 198).
    RGE_Task *getTask();
    // 0x4ac920: the action carried out offered a new target (an object and
    // a place: its slot 12; 1 when it took it), 0 with no action.
    int offerTarget(RGE_Static_Object *target, float x, float y, float z);
    // 0x4ac990: the action carried out given a new target (an object and a
    // place: its slot 13), 0 with no action.
    int retarget(RGE_Static_Object *target, float x, float y, float z);
    // 0x4ad7f0: the first action deleted and its node freed; the next one,
    // now first, told so (its slot 7, 0) while the object is alive (its
    // state below 3).
    void removeFirst();
    // 0x4ad840: the first action taken out, not deleted (the next one told
    // as by removeFirst); NULL with none. 0x4acac0: an action put first again
    // without telling it (the unpacking keeps itself through a master's
    // change this way).
    RGE_Action *takeFirst();
    void putBack(RGE_Action *action);
    // 0x4ad2e0: the action carried out (the first), NULL for none.
    RGE_Action *getAction();
    // 0x4ad370: whether it holds an action.
    bool hasActions();
    // 0x4ad380: whether it holds an action of a type (the actions' slot 6).
    int hasActionOfType(int type);
    // 0x4be2f0 (past TRIBE_Action_List's code, in tact_list.cpp): each
    // action's update (slot 10) run, the finished (1) or failed (3) ones
    // removed; the number left.
    int updateAll();

    RGE_Static_Object *m_object;        // +0x4
    RGE_Action_Node *m_list;            // +0x8, null when empty
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RGE_Action_Node, next) == 0x4, "");
static_assert(sizeof(RGE_Action_Node) == 0x8, "");
static_assert(offsetof(RGE_Action_List, m_object) == 0x4, "");
static_assert(offsetof(RGE_Action_List, m_list) == 0x8, "");
static_assert(sizeof(RGE_Action_List) == 0xc, "");
#endif
