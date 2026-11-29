// taibldmd.h: the game's build AI (TribeBuildAIModule, by RTTI).
//
// Original path: not known; game/ai/taibldmd.h is provisional (the code,
// 0x4ea460 to 0x4ebce0, follows the actions' file, taiactns.cpp, in the
// order of the AI files' names). The class name is from RTTI; every other
// name is ours.

#pragma once

#include <unordered_map>

#include "game/ai/aibldmd.h"

class RGE_Static_Object;
class TribeMainDecisionAIModule;

// 0x214c bytes; 18 slots (0x9b69cc).
class TribeBuildAIModule : public BuildAIModule {
public:
    // A saved game's: the base's, then what the save (slot 15) writes;
    // older games hold fewer object types (1200 to 12.5, 950 to 12.34, 600
    // to 12.1) and to 11.98 no bytes (each 1).
    TribeBuildAIModule(int player, Result *result, Stream *stream);   // 0x4ea500
    TribeBuildAIModule(int unused, int player); // 0x4eaa10
    virtual ~TribeBuildAIModule();              // slot 0, 0x4eab40 (deleting), 0x4eaac0
    Result save(Stream *stream) override;       // slot 15 (the save), 0x4eb720

    // Told of each object of its player as it is made, and whether it is
    // made as the game is set up (a scenario's or a saved game's objects:
    // the world's +0x78 is 2 or 3): a building's place is told to the
    // construction AI; an object made in the game is the one the first
    // item of its type in the build list not made yet waited for (a
    // wonder's also tells the tactical AI). Whether an item took it.
    int addObject(RGE_Static_Object *object, int settingUp);  // 0x4eadf0
    // The count it keeps of an object type (+0x5ec), which the scripts'
    // total counts take when it is above the player's unfinished ones.
    int getPlacedCount(int type);               // 0x4eb150
    // The build and build-forward actions' building of a type (forward 1
    // for build-forward): a building's master (class 80) added to the build
    // list, its count kept, unless one is placed already and the strategic
    // number 242 is not 1. The list's answer, 0 when none is added.
    int addBuilding(int type, int forward);     // 0x4eb170
    // Told of a building of its player finished (with its unique number,
    // -1 for none), as WorldPlayer's slot 91 passes it: the first item not
    // built yet of the number (of the building's type for -1) is built by
    // it: the information AI's nearest resources of the type found again; a
    // wonder (276) sets the tactical AI's +0x2180 +0x6c to 0 and +0x70 to
    // 1; the first town centre (109) gives the construction AI its town;
    // the item's name and unique number kept (+0x2ad, +0x5b0), its counts
    // taken off; every allied computer player's information AI sees the
    // building; then the item is dropped. 1.
    int buildingFinished(RGE_Static_Object *building, int uniqueBuildId); // 0x4eab70
    // Told of a build command its player could not carry out (why, what
    // stood in the way, the master, the place, the unique number and the
    // builder; WorldPlayer's slot 90): the builder detasked; for an
    // obstacle in the way (reason 8) a unit that can move is moved aside
    // (out of the construction place there, or 2 tiles round the place),
    // else the place given out 10 times more; the construction place freed
    // (slot 19; given out once less but for the reasons 1 to 7, 10 and
    // 11); the item no longer pending and the information AI's entry of
    // the place set to 2 (0 for reason -1); a wonder's (276) failure
    // clears the tactical AI's +0x21ec. 1.
    int buildFailed(int reason, int obstacle, int master, float x, float y, int uniqueBuildId, int unit); // 0x4eaed0
    // The next item of the build list to make, of a kind (0 an object),
    // looked for among the first items not made yet (up to the strategic
    // number 115 of them; one of kind 5 first asks the tactical AI for an
    // attack, one of kind 6 first sets a strategic number, both counted
    // made). An item waits its turns (+0x88, +0x68, the strategic number
    // 114; six times that for a kind 0 of 0x232, 0x248 or 0x44); one its
    // player can pay for with a free place for it is moved to the end of
    // the list and its name and the next's kept (+0x3ae, +0x4af); NULL
    // for none.
    BuildItem *getNextItem(int kind);           // 0x4eb1f0
    void setMainAI(TribeMainDecisionAIModule *mainAI);  // 0x4ebca0
    // 0x4ebcb0: the most villagers to build or repair one of a master
    // (up-assign-builders); a master past the table is left out.
    void setBuilderCount(unsigned short master, unsigned char count);
    // Told of an object of its player that goes (by its id; the main AI's
    // removeObject). A building's item (by its unique number) is marked the
    // first time, and dropped the second, with +0x1bcc and its type's count
    // counted down; then the first item made for the object is set back to
    // not made (unless it was built) and dropped, a wonder's (276) clearing
    // the tactical AI's +0x2180 +0x6c and +0x70. 1.
    int removeObject(int id);                   // 0x4eb600

    // The buildings it waits on to train, by their numbers, with the
    // master each trains (the AI's train adds one; a train command takes
    // its building out; 0x75e900 finds, 0x4e3490 erases).
    std::unordered_map<int, int> m_waitingBuildings; // +0x5c8
    TribeMainDecisionAIModule *m_mainAI;        // +0x5e8
    int m_placedCounts[0x578];                       // +0x5ec
    int m_placedTotal;                             // +0x1bcc
    int unk_0x1bd0;                             // +0x1bd0
    // Per master: the most villagers to repair one (the tactical AI's
    // step 11).
    unsigned char m_builderCounts[0x578];            // +0x1bd4, 1 each
};

#if AOE2_LAYOUT_CHECKS
#include <stddef.h>
static_assert(offsetof(TribeBuildAIModule, m_waitingBuildings) == 0x5c8, "");
static_assert(offsetof(TribeBuildAIModule, m_mainAI) == 0x5e8, "");
static_assert(offsetof(TribeBuildAIModule, m_placedTotal) == 0x1bcc, "");
static_assert(offsetof(TribeBuildAIModule, m_builderCounts) == 0x1bd4, "");
static_assert(sizeof(TribeBuildAIModule) == 0x214c, "");
#endif
