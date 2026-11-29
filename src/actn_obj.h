// actn_obj.h: RGE_Action_Object (by RTTI; 0x160 bytes, derived from
// RGE_Moving_Object). Declared with every slot it overrides or adds, in
// order, with the number of their arguments from their `ret` (the virtual
// table at 0x9b4234); its members are not laid out yet.
//
// Original path: not known; actn_obj.cpp is provisional. Partly
// reconstructed: the constructor from a master (0x4afe50, what the
// master's make_new_obj calls), the destructor, init and the update, the
// slots the unit AI asks of it (55, 85, 89, 151, 191, 192), and its orders:
// act, move, work and stop (41, 43, 44, 45, 198) and its action's type
// (125).

#pragma once

#include <stddef.h>

#include "game/ai/actions/act_list.h"
#include "move_obj.h"

class RGE_Master_Action_Object;
class RGE_Action;
class RGE_Task;

class RGE_Action_Object : public RGE_Moving_Object {
public:
    // 0x4afe50: the moving object's part not set up, then the whole set
    // up when asked to.
    RGE_Action_Object(RGE_Master_Action_Object *master, WorldPlayerBase *owner, float x, float y, float z, int setUp);
    // 0x4aff20: the moving object's part made empty (its constructor from
    // a stream without the load), then the whole read (slot 143) when asked
    // to.
    RGE_Action_Object(Result *result, Stream *stream, class BaseWorld *world, int load);
    ~RGE_Action_Object() override;                             // slot 0 (0x4b0070 deleting)
    // Slot 1 (0x4b0ac0): the moving object's, then +0x154 cleared.
    void recycle(RGE_Master_Static_Object *master, WorldPlayerBase *owner, float x, float y, float z) override;
    void destroy() override;                                            // slot 2, 0x4b0b00
    unsigned char update() override;                                    // slot 9, 0x4b16e0
    // Slot 11 (0x4b0b20): the static object's rehook, then its actions'.
    Result rehook() override;
    Result save(Stream *stream) override;                               // slot 12, 0x4b0cd0
    void changeOwner(WorldPlayerBase *owner) override;              // slot 20, 0x4b0280
    void changeMaster(RGE_Master_Static_Object *master) override;           // slot 24, 0x4b16c0
    void upgradeTo(RGE_Master_Static_Object *master) override;          // slot 25, 0x4b02b0
    // Slot 29 (0x4b03a0): every action removed, then the static object's.
    void flagForDeletion() override;
    void interactWith(RGE_Static_Object *target, float x, float y, float z) override; // slot 41, 0x4b03c0
    int getActionTypeFor(RGE_Static_Object *target, float x, float y, float z, float *range) override; // slot 42, 0x4b00f0
    char moveTo(RGE_Static_Object *target, float x, float y, float z) override; // slot 43, 0x4b0880
    void workOn(RGE_Static_Object *target, float x, float y, float z) override; // slot 44, 0x4b1b90
    void stop() override;                                           // slot 45, 0x4b16a0
    void playCommandSound() override;                                           // slot 47, 0x4b0a70
    void playMoveSound() override;                                           // slot 48, 0x4b0a80
    RGE_Master_Static_Object *getMasterForOrder(RGE_Static_Object *target, float x, float y, float z) override; // slot 51, 0x4b05d0
    RGE_Static_Object *getActionTarget() override;                             // slot 55, 0x4b0740
    unsigned char getActionState() override;                                  // slot 85, 0x4b00a0
    float getSearchRadius() override;                                          // slot 89, 0x4b0f60
    char isIdle() override;                                           // slot 90, 0x4b07c0
    bool hasAction() override;                                          // slot 124, 0x4b07a0
    int getActionType() override;                                       // slot 125, 0x4b0410
    int getActionChecksum() override;                                           // slot 135, 0x4b05a0
    // Slot 143 (0x4b1350): the moving object's load, its type (40), then
    // what slot 12 wrote: +0x154, +0x155 (from 6.5), its groups (two bytes
    // from 11.58, four from 11.9) and its actions, into a new list (slot
    // 208).
    Result load(Stream *stream, class BaseWorld *world) override;
    int getActionTypeIfAny() override;                                           // slot 150, 0x4b00d0
    int hasActionOfType(int) override;                                        // slot 151, 0x4b0780
    int getNextGroup(int unk) override;                                    // slot 191, 0x4b06e0
    unsigned int getGroups() override;                                  // slot 192, 0x4b0590
    // Slot 194 (0x4b0710): the bits set in its groups (+0x158).
    int countGroups() override;
    // Slot 198: work on a target (an object or a place, -1 for none) with a
    // flag and the kind of work.
    virtual void startTaskFor(RGE_Static_Object *target, float x, float y, float z, int unk, short kind); // slot 198, 0x4b1780
    // Slot 199: its master's task of a number taken up (an action made for
    // it unless it has one of the type).
    virtual void startTaskById(short taskId);                               // slot 199, 0x4b12e0
    // Slot 200 (0x4b0f70): its master's first task of an action type
    // taken up, unless its actions hold one of the type already (as slot
    // 199 does for a task's number).
    virtual void startTaskOfActionType(int actionType);
    // Slot 201 (0x4b1270): an action put first (none for NULL).
    virtual void addAction(RGE_Action *action);
    // Slot 202: an action to carry out.
    virtual void setAction(RGE_Action *action);                         // slot 202, 0x4b12b0
    // Slot 203 (0x4b1290): an action put last (none for NULL).
    virtual void appendAction(RGE_Action *action);
    // Slot 204 (0x4b0470): its master's task for a target (an object and a
    // place), NULL for none.
    virtual RGE_Task *findTaskFor(RGE_Static_Object *target, float x, float y, float z, int unk);
    // Slot 205 (0x4b0fe0): its unit AI told of an action of a type taken up
    // on a target (an object and a place).
    virtual void notifyUnitAIOfAction(int actionType, RGE_Static_Object *target, float x, float y, float z);
    // Slot 206 (0x4b1260): its groups (+0x158) set.
    virtual void setGroups(int groups);
    virtual int init(RGE_Master_Action_Object *master, WorldPlayerBase *owner, float x, float y, float z); // slot 207, 0x4b1630; 1
    // Slot 208 (0x4b02e0): makes the object's list of actions, kept at
    // +0x150 (init asks for it; the destructor deletes it).
    virtual RGE_Action_List *createActionList();

    RGE_Action_List *m_actions;         // +0x150, the actions
    char m_commandFlag;                     // +0x154
    char unk_0x155;                     // +0x155
    int m_selectedGroups;                      // +0x158, the groups it is in: bit n for the group n (slots 191, 192)
    int unk_0x15c;                      // +0x15c
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RGE_Action_Object, unk_0x15c) == 0x15c, "");
static_assert(sizeof(RGE_Action_Object) == 0x160, "");
#endif
