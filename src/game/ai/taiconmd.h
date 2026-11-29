// taiconmd.h: the game's construction AI (TribeConstructionAIModule, by
// RTTI): the construction AI with its main decision AI.
//
// Original path: not known; game/ai/taiconmd.h is provisional (the code,
// 0x4ebce0 to 0x4ed2c0, follows the game's build AI in the order of the AI
// files' names). The class name is from RTTI; every other name is ours.

#pragma once

#include "game/ai/aiconmd.h"

class RGE_Static_Object;
class TribeMainDecisionAIModule;

// 0x220 bytes; 23 slots (0x9b6a24), all ConstructionAIModule's but the
// destructor.
class TribeConstructionAIModule : public ConstructionAIModule {
public:
    // A saved game's: the base's (the module saves nothing of its own).
    TribeConstructionAIModule(int player, Result *result, Stream *stream);    // 0x4ebce0
    TribeConstructionAIModule(int unused, int player);  // 0x4ebd50
    virtual ~TribeConstructionAIModule();       // slot 0, 0x4ebe10 (deleting), 0x4ebdc0

    // A building of its player made (the build AI's addObject): the item
    // of the first list of its type and place told whether it stands
    // there, and the information AI told of the building's place.
    void placeBuilding(RGE_Static_Object *building, int placed);   // 0x4ec8a0
    // Whether the first list holds a place free for an item of the build
    // list: one of its type, or of its size for any type (-1), with no
    // building on it and +0x74 clear. 1 too when the town's place is not
    // on the map, for a type 45 (a dock), when DAT_00aeefc8 is 1, or when
    // the list's count is 0.
    int hasFreePlace(class BuildItem *item);    // 0x4ebe40
    void setMainAI(TribeMainDecisionAIModule *mainAI);  // 0x4ec960
    // The tiles of a line from one tile to another, step by step (each
    // way by -1, 0 or 1) until the end or off the map, asked whether an
    // object of a master can stand there for its player (slot 9, its hill
    // mode, with clearance, objects looked at): counts[0] those not
    // explored, counts[1] those free.
    void countLineTiles(class RGE_Master_Static_Object *master, int x, int y, int endX, int endY, int *counts); // 0x4ec970
    // Of two items, the one given out less often (the first when even).
    ConstructionItem *lessUsed(ConstructionItem *first, ConstructionItem *second);  // 0x4ec030
    // A dock's place found by the information AI near the town's place,
    // added to the second list; NULL (and +0x218 set to 5) for none.
    ConstructionItem *addDockPlace(class BuildItem *item);  // 0x4ec060
    // A place for an item of the build list (for a villager, -1 any; a
    // plan, the tactical AI's +0x21f4, and the turn's start): a dock's from
    // the information AI; the information AI's search when the town's place
    // is not on the map, for the types it always places, or when the first
    // list is empty; else one of the first list's free places of its type
    // (or any type) and size, wholly in the villager's zone and on ground
    // the first villager can be on (slot 78), the least given out, unless
    // each was given out twice or more and the information AI finds one.
    // A new item the caller deletes; NULL for none (+0x218 set to 5 when
    // the list had none).
    class BaseItem *findPlace(class BuildItem *item, int villager, int *plan, unsigned int start, int unused);  // 0x4ec0e0

    TribeMainDecisionAIModule *m_mainAI;        // +0x21c
};

#if AOE2_LAYOUT_CHECKS
#include <stddef.h>
static_assert(offsetof(TribeConstructionAIModule, m_mainAI) == 0x21c, "");
static_assert(sizeof(TribeConstructionAIModule) == 0x220, "");
#endif
