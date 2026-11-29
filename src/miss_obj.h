// miss_obj.h: RGE_Missile_Object (by RTTI; 0x1a8 bytes, derived from
// RGE_Combat_Object). Declared with every slot it overrides or adds, in
// order, with the number of their arguments from their `ret` (the virtual
// table at 0x9e7f40).
//
// Original path: not known; miss_obj.cpp is provisional. Partly
// reconstructed: the constructor from a master (0x89e460, what the
// master's make_new_obj calls), the destructor, the change of owner, the
// height (slot 16), init, the two launches (0x89e810, 0x89e900), the
// flight (its velocity, the objects overlapped, the attacker's master
// taken), slots 2 and 9, the save (slot 12), the rehook and the load
// (slots 11 and 143) and the constructor from a stream (0x89e520).

#pragma once

#include <stddef.h>

#include "comb_obj.h"

class RGE_Master_Missile_Object;

class RGE_Missile_Object : public RGE_Combat_Object {
public:
    // 0x89e460: the combat object's part not set up, then the whole set up
    // when asked to; a missile's class is 60 either way.
    RGE_Missile_Object(RGE_Master_Missile_Object *master, WorldPlayerBase *owner, float x, float y, float z, int setUp);
    // 0x89e520: the combat object's part made empty (its constructor from
    // a stream without the load), the whole read (slot 143) when asked to,
    // then its class 60 when the reading went well.
    RGE_Missile_Object(Result *result, Stream *stream, class BaseWorld *world, int load);
    ~RGE_Missile_Object() override;                            // slot 0 (0x89e650 deleting)
    void destroy() override;                                            // slot 2, 0x89ec50
    unsigned char update() override;                                    // slot 9, 0x89f4d0
    // Slot 11 (0x89ec60): the action object's rehook.
    Result rehook() override;
    Result save(Stream *stream) override;                               // slot 12, 0x89edb0
    float setZ(float z) override;                                       // slot 16, 0x89e7d0
    void changeOwner(WorldPlayerBase *owner) override;              // slot 20, 0x89e680
    // Slot 143 (0x89f040): +0x19c set, the combat object's load, its type
    // (60), then what slot 12 wrote: how far it may fly (up to 7.09 its
    // master's instead), the attacker's number and whether its master is
    // its own copy (from 10.37), and that copy (a kind byte, then a master
    // missile read from the stream).
    Result load(Stream *stream, class BaseWorld *world) override;
    int init(RGE_Master_Combat_Object *master, WorldPlayerBase *owner, float x, float y, float z) override; // slot 219, 0x89f470; 1

    // 0x89e790: what the destructor and the change of owner do first: its
    // own copy of its master (+0x1a4 set) let go for its owner's master.
    void releaseOwnMaster();
    // 0x89e6a0: its own copy of its master taken
    // (when it has none yet) with the attacks, blast and range of an
    // attacker's (the missile's action asks it when its attacker dies);
    // 0 when no copy could be made.
    int takeAttackerMaster(RGE_Static_Object *attacker);
    // 0x89e9f0: the objects it overlapped coming
    // from a place to its own (a new list, NULL when there are none or it
    // has no size).
    RGE_Object_Node_List *findOverlaps(float x, float y, float z);
    // 0x89eb80: moved on by its velocity (its
    // removal, slot 30, once off the map); whether it reached the ground.
    char fly();
    // 0x89e810: launched by an attacker at a place (and a target, NULL for
    // none): a missile action (RGE_Action_Missile) put first in its
    // actions, then the attack count it carries, how far it may fly and
    // the number of the attacker (-1 for none). 0x89e900: at an object,
    // its place the target's; the count set first.
    void launchAt(RGE_Static_Object *attacker, float x, float y, float z, float maxRange, int attackCount,
                  RGE_Static_Object *target);
    void launchAt(RGE_Static_Object *attacker, RGE_Static_Object *target, float maxRange, int attackCount);

    float m_maxRange;                   // +0x198, how far it may fly (the Definitive Edition's max_range)
    char unk_0x19c;                     // +0x19c
    int m_firedFromId;                  // +0x1a0, the attacker's number, -1
    char m_hasOwnMaster;                     // +0x1a4, its master is its own copy
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(RGE_Missile_Object) == 0x1a8, "");
#endif
