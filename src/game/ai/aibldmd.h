// aibldmd.h: the build AI (BuildAIModule, by RTTI): the list of what a
// computer player is to build and train, read from its script's build list
// (BuildItem, by RTTI, an item of the list).
//
// Original path: not known; game/ai/aibldmd.h is provisional (the code,
// 0x4c8bb0 to 0x4cbfa0, lies between the AI lists' item and the
// construction AI, in the order of the AI files' names). The class names are
// from RTTI; every other name is ours.

#pragma once

#include "game/ai/aibaseitem.h"
#include "game/ai/aimodule.h"
#include "game/ai/managedarray.h"

// An item of the build list. 0xb8 bytes; one slot (0x9b523c). The list is
// a ring through m_next and m_previous, around the build AI's own item.
class BuildItem : public BaseItem {
public:
    // An item of given values: its kind (+0x74; 6 sets the gather
    // percentages), its type, its number in the list (the unique number of
    // the building made for it), its size and the values of +0x78 to +0x9c.
    BuildItem(int kind, int type, int uniqueBuildId, int unk0x78, int unk0x7c, int unk0x8c,
        char *name, float width, float height, float unk0x64, int unk0x90, int unk0x94,
        int unk0x98, int unk0x9c);              // 0x4c8bb0
    BuildItem();                                // 0x4c8cf0
    virtual ~BuildItem();                       // slot 0, 0x4c8e50 (deleting), 0x4c8df0

    // Declared for the game's build AI's getNextItem (not
    // written yet): +0x88 (a wait in turns: counted up, counted down to
    // 0), +0xa4 (-1 any number), the kind (+0x74), +0x8c (the strategic
    // number's value of a kind 6), whether it is being made (+0x80), how
    // many were made (+0xa0), +0xac.
    int getBuildAttempts();                           // 0x4c8e80
    int getBuildCap();                           // 0x4c8e90
    int getKind();                              // 0x4c8ea0
    int getBuildFrom();                           // 0x4c8eb0
    // Whether an object was made for it (+0x84).
    int isBuilt();                              // 0x4c8ec0
    void decrementBuildAttempts();                    // 0x4c8ed0, not below 0
    int isPending();                            // 0x4c8ef0
    void incrementBuildAttempts();                    // 0x4c8f00
    // One more object made for it (+0xa0).
    void addBuilt();                            // 0x4c8f10
    int getBuiltCount();                        // 0x4c8f20
    char getPermanentSkip();                          // 0x4c8f30
    // +0xb4, which removeObject sets the first time the item's building
    // goes (0x4c8fc0) and drops the item the second time.
    int getUnk0xb4();                           // 0x4c8f50
    void setBuildAttempts(int value);                 // 0x4c8f60
    void setBuildCap(int value);                 // 0x4c8f70
    void setBuilt(int built);                   // 0x4c8f80
    // Whether it is being made (+0x80).
    void setPending(int pending);               // 0x4c8f90
    // How many were made (+0xa0).
    void setBuiltCount(int count);              // 0x4c8fa0
    void setPermanentSkip(char value);                // 0x4c8fb0
    void setUnk0xb4();                          // 0x4c8fc0
    void setSkipCycles(int value);                 // 0x4c8fd0
    int getSkipCycles();                           // 0x4c8fe0
    // +0x9c (the linker kept this copy for AIModule's isLogging too, the
    // same code), +0x90, and +0x94 or +0x98 for 1 or 2 (-1 for any other
    // number): the save's.
    int getUnk0x9c();                           // 0x4c8f40
    int getUnk0x90Entry(int index);             // 0x4c8ff0
    int getUnk0x90();                           // 0x4c9010

    BuildItem *m_next;      // +0x6c
    BuildItem *m_previous;  // +0x70
    int m_kind;           // +0x74, -1, the kind (6 sets the gather percentages)
    int unk_0x78;           // +0x78, 1 for an item added in a game
    int unk_0x7c;           // +0x7c
    int m_isPending;           // +0x80, being made (setPending)
    int m_isBuilt;           // +0x84, made (isBuilt)
    int m_buildAttempts;           // +0x88 (setBuildAttempts)
    int m_buildFrom;           // +0x8c, -1
    int unk_0x90;           // +0x90, -1
    int unk_0x94;           // +0x94, -1
    int unk_0x98;           // +0x98, -1
    int unk_0x9c;           // +0x9c
    int m_builtCount;           // +0xa0, how many were made (addBuilt)
    int m_buildCap;           // +0xa4, -1 (setBuildCap)
    int m_skipCycles;           // +0xa8
    char m_permanentSkip;          // +0xac
    int m_isForward;           // +0xb0, left as it is by the constructors (the
                            // added item's "forward", addItem)
    int unk_0xb4;           // +0xb4 (getUnk0xb4, setUnk0xb4): removeObject drops the item the second time its building goes (why twice is not settled)
};

// 0x5c8 bytes; 18 slots (0x9b5244).
class BuildAIModule : public AIModule {
public:
    // A saved game's: what the save (slot 15) writes. An item that was
    // made is read and dropped: only the items not made yet are put back
    // in the list.
    BuildAIModule(int player, Result *result, Stream *stream);    // 0x4c9320
    BuildAIModule(int unused, int player);      // 0x4ca270
    virtual ~BuildAIModule();                   // slot 0, 0x4ca420 (deleting), 0x4ca3a0
    virtual Result save(Stream *stream);        // slot 15 (the save), 0x4ca8a0 (the game's 0x4eb720)
    // Slot 16: the build list logged, an item a line ("BLT" for one
    // made).
    virtual void logBuildList();                    // slot 16, 0x4ca450
    virtual int countItemsBuiltOrPending(int unk1, int unk2);   // slot 17, 0x4ca7d0

    // The build list emptied: every item deleted, the ring closed on the
    // module's own item.
    void clearBuildList();                      // 0x4ca860
    // An item of a player's master added to the end of the build list (a
    // kind 6 is named "SetGatherPercentage", one without a master
    // "AddedBuildListItem"), numbered by the count of items; 0 when it
    // cannot be made, else 1.
    int addItem(class WorldPlayer *player, int type, int kind, int unk1, int unk2, int forward);  // 0x4ca580
    // An item taken out of the ring and deleted (none for NULL); the count
    // of items is left as it is.
    void removeItem(BuildItem *item);           // 0x4ca830
    // An item moved to the end of the ring (none for NULL; declared for
    // the game's build AI, not written yet).
    void moveItemToEnd(BuildItem *item);        // 0x4ca790
    // The item of the list for a building's unique number, NULL for none.
    BuildItem *getItemOfBuilding(int uniqueBuildId);    // 0x4cbf50

    BuildItem m_buildList;          // +0xf0, the ring's own item
    int m_buildItemCount;           // +0x1a8
    char m_buildListName[0x101];    // +0x1ac
    char m_lastBuiltName[0x101];          // +0x2ad, "None"
    char m_currentBuildName[0x101];          // +0x3ae, "None"
    char m_nextBuildName[0x101];          // +0x4af, "None"
    int m_lastUniqueBuildId;                  // +0x5b0
    ManagedArray<int> unk_0x5b4;    // +0x5b4
};

#if AOE2_LAYOUT_CHECKS
#include <stddef.h>
static_assert(offsetof(BuildItem, m_next) == 0x6c, "");
static_assert(offsetof(BuildItem, unk_0xb4) == 0xb4, "");
static_assert(sizeof(BuildItem) == 0xb8, "");
static_assert(offsetof(BuildAIModule, m_buildList) == 0xf0, "");
static_assert(offsetof(BuildAIModule, m_buildItemCount) == 0x1a8, "");
static_assert(offsetof(BuildAIModule, m_nextBuildName) == 0x4af, "");
static_assert(offsetof(BuildAIModule, unk_0x5b4) == 0x5b4, "");
static_assert(sizeof(BuildAIModule) == 0x5c8, "");
#endif
