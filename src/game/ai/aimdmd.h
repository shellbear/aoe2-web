// aimdmd.h: the generic main decision AI (MainDecisionAIModule, by RTTI),
// the base of the game's (TribeMainDecisionAIModule, taimdmd.h).
//
// Original path: not known; game/ai/aimdmd.h is provisional (the
// code lies at 0x4d64f0 to 0x4d724f). The class name is
// from RTTI; every other name is ours.

#pragma once

#include "game/ai/aimodule.h"
#include "game/ai/managedarray.h"

class RGE_Static_Object;
class WorldPlayer;

// 0x108 bytes; 23 slots (0x9b5ba4).
class MainDecisionAIModule : public AIModule {
public:
    // A saved game's: the ids of its objects between two markers (each
    // added once).
    MainDecisionAIModule(int player, WorldPlayer *worldPlayer, Result *result, Stream *stream);    // 0x4d64f0
    MainDecisionAIModule(int unused, int player, WorldPlayer *worldPlayer);   // 0x4d6870
    virtual ~MainDecisionAIModule();            // slot 0, 0x4d6990 (deleting), 0x4d6920
    // Slot 15: the module's save into a saved game.
    virtual Result save(Stream *stream);        // slot 15, 0x4d6ef0
    // Slots 16 (0x515900 in the game's) and 17 (0x516320): an object of its
    // player is made (by the object) and goes (by its id; whether it was
    // kept).
    virtual int addObject(RGE_Static_Object *object);   // slot 16, 0x4d6a10
    virtual int removeObject(int id);           // slot 17, 0x4d6e00
    virtual int getStrategicNumber(int unk) { return -1; }        // slot 18, 0x4b0440 (folded)
    // Slot 19: the class of object an action of an id is for: here an
    // error logged, -1.
    virtual int getActionTargetClass(int unk);              // slot 19, 0x4d6de0
    virtual int isOfActionTargetClass(int unk1, int unk2) { return 0; }  // slot 20, 0x4773c0 (folded)
    virtual int getKnownNonWallBuildingCount(int unk) { return 0; } // slot 21, 0x431a20 (folded)
    virtual int getKnownBuildingCount(int unk) { return 0; } // slot 22, 0x431a20 (folded)

    // The object of an id (the world's; NULL for none).
    RGE_Static_Object *getObject(int id);       // 0x4d6c40
    // The first of its objects (m_objects) that has a unit AI and matches
    // each condition not -1: its id, its master's id and class, its unit
    // AI's action, slot 20 of its id and `action2`, its unit AI's target
    // and the target's class, its state, and a held amount at most
    // `maxHeld`; NULL for none. The eighth number is not read.
    RGE_Static_Object *findObject(int id, int masterId, int masterClass, int action, int action2, int target,
                                  int targetType, int unused, int state, int maxHeld);  // 0x4d6c60
    // Its most damaged object (by the share of its hit points lost) of a
    // class and a master (-1 any), with a unit AI, not in the state 0, of
    // +0x74 clear, that can be repaired (slot 39); an annex counts as its
    // head building; one whose slot 66 is set only when `any` (the tactical
    // AI's steps 12 and 13). NULL for none.
    RGE_Static_Object *findMostDamaged(int objectClass, int master, int any);  // 0x4d6a80
    // The number of its objects whose unit AI's action is one.
    int countObjectsWithAction(int action);     // 0x4d6bb0

    WorldPlayer *m_worldPlayer;     // +0xf0
    ManagedArray<int> m_objects;     // +0xf4
};

#if AOE2_LAYOUT_CHECKS
#include <stddef.h>
static_assert(offsetof(MainDecisionAIModule, m_objects) == 0xf4, "");
static_assert(sizeof(MainDecisionAIModule) == 0x108, "");
#endif
