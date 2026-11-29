// aiconmd.h: the construction AI (ConstructionAIModule, by RTTI): where a
// computer player places its buildings, in two lists of items
// (ConstructionItem, by RTTI).
//
// Original path: not known; game/ai/aiconmd.h is provisional (the code,
// 0x4cbfa0 to 0x4cf500, follows the build AI's in the order of the AI files'
// names). The class names are from RTTI; every other name is ours.

#pragma once

#include "engine/strings/strings.h"
#include "game/ai/aibaseitem.h"
#include "game/ai/aimodule.h"

class BaseItem;
// 0x4cc1d0: whether two items stand at the same place (x and y): 1 or 0.
int isSamePlace(BaseItem *first, BaseItem *second);

// 0x80 bytes; one slot (0x9b5444). A list is a ring through m_next and
// m_previous, around the module's own item.
class ConstructionItem : public BaseItem {
public:
    // A place of a type and size (unk0x64, as the build list's items
    // have it), with a name; none of its own values set.
    ConstructionItem(float x, float y, float z, float width, float height, float unk0x64, int type,
                     char *name);               // 0x4cbfa0
    // A copy, out of any list.
    ConstructionItem(const ConstructionItem &other);    // 0x4cc070
    ConstructionItem();                         // 0x4cc0f0
    virtual ~ConstructionItem();                // slot 0, 0x4cc210 (deleting), 0x4cc170

    // +0x74 (0x4c8ea0: the linker kept the build list item's getter, the
    // same code).
    int isReserved();
    // Whether a building stands at its place (0x4cc250: the linker kept
    // the static object's getUnitAI, the same code).
    int isPlaced();
    // How often it was given out (the construction AI's findPlace takes
    // the least given).
    int getUseCount();                          // 0x4cc240
    void incrementUseCount();                   // 0x4cc270
    // How often it was given out, set (a saved game's).
    void setUseCount(int count);                // 0x4cc280
    // Once less, not below 0.
    void decrementUseCount();                   // 0x4cc260
    void setReserved(int value);                 // 0x4cc2a0
    // Whether a building stands at its place (the construction AI's
    // 0x4ec8a0 sets it when its building is made).
    void setPlaced(int placed);                 // 0x4cc290

    ConstructionItem *m_next;       // +0x6c
    ConstructionItem *m_previous;   // +0x70
    int m_isReserved;                   // +0x74
    int m_isPlaced;                   // +0x78, placed (setPlaced)
    int m_useCount;                   // +0x7c, how often given out (getUseCount)
};

// 0x21c bytes; 23 slots (0x9b544c).
class ConstructionAIModule : public AIModule {
public:
    // A saved game's: what the save (slot 15) writes, each item made
    // anew and put at the end of its ring (the counts are read, not
    // counted).
    ConstructionAIModule(int player, Result *result, Stream *stream);    // 0x4cc2b0
    ConstructionAIModule(int unused, int player);   // 0x4cd2e0
    virtual ~ConstructionAIModule();            // slot 0, 0x4cd4a0 (deleting), 0x4cd400
    virtual Result save(Stream *stream);        // slot 15 (the save), 0x4cdcf0
    // Slot 16: a construction plan read from a text file, its places
    // moved by the town's (setTownPlace first; both lists emptied). A
    // line: x y z width height +0x64 type name; "//" starts a comment.
    // An empty name or "NONE" loads nothing; a ".tmp" file is deleted
    // once read.
    virtual Result loadPlan(const char *name, int mapWidth, int mapHeight, float x, float y, float z);  // slot 16, 0x4cd5d0
    virtual int vfunc_17(int unk) { return 0; } // slot 17, 0x431a20 (folded)
    // Slot 18: the first list's item at an item's place (isSamePlace)
    // told whether a building stands there.
    virtual void setItemPlaced(BaseItem *item, int placed);      // slot 18, 0x4cf1a0
    // Slots 19 and 20: the first list's item at a place, or at an item's,
    // freed (+0x74 and placed cleared, its building's unique number set
    // to -1; given out once less when `used` is 1): the unique number it
    // had, -1 for no item.
    virtual int freePlaceAt(float x, float y, int used);       // slot 19, 0x4cf3b0
    virtual int freeItemPlace(BaseItem *item, int used);         // slot 20, 0x4cf450
    // Slots 21 and 22: the item of either list at a place (findItem)
    // given out a number of times less, or more.
    virtual void decreaseUseCountAt(float x, float y, int count);     // slot 21, 0x4cd4e0
    virtual void increaseUseCountAt(float x, float y, int count);     // slot 22, 0x4cd580

    // Whether the town's place (+0x204, +0x208) lies inside the map
    // (+0x210 by +0x214), not on its edges.
    int isTownPlaceSet();                       // 0x4cd530
    // The item of either list at a place (the first list first); NULL
    // for none.
    ConstructionItem *findItem(float x, float y);   // 0x4cdb10
    // The item of the second list at a place; NULL for none.
    ConstructionItem *findItemInList2(float x, float y);    // 0x4cdbe0
    // The first list emptied (its items deleted, its count cleared).
    void clearList();                           // 0x4cdc50
    // The town's place set, with the map's size: the first list emptied
    // when the place is not on the map; else each item of it moved by the
    // place (its place was from the town), and dropped (deleted, counted
    // off) when its rectangle reaches off the map.
    void setTownPlace(int mapWidth, int mapHeight, float x, float y, float z); // 0x4cf200
    // The second list emptied, when it holds any.
    void clearList2();                          // 0x4cdca0
    // 0x4cd4d0: its plan's name (+0x1f8; WorldPlayer's AI log).
    const char *getPlanName();

    int m_listCount;                // +0xf0
    ConstructionItem m_list;        // +0xf4, the first ring's own item
    int m_list2Count;               // +0x174
    ConstructionItem m_list2;       // +0x178, the second ring's own item
    String m_planName;               // +0x1f8
    float m_townX;                // +0x204, -1, the town's place (setTownPlace)
    float m_townY;                // +0x208, -1
    float m_townZ;                // +0x20c, -1
    int m_mapWidth;                  // +0x210, -1, the map's width
    int m_mapHeight;                  // +0x214, -1, the map's height
    int unk_0x218;                  // +0x218
};

#if AOE2_LAYOUT_CHECKS
#include <stddef.h>
static_assert(sizeof(ConstructionItem) == 0x80, "");
static_assert(offsetof(ConstructionAIModule, m_list) == 0xf4, "");
static_assert(offsetof(ConstructionAIModule, m_list2) == 0x178, "");
static_assert(offsetof(ConstructionAIModule, m_planName) == 0x1f8, "");
static_assert(offsetof(ConstructionAIModule, unk_0x218) == 0x218, "");
static_assert(sizeof(ConstructionAIModule) == 0x21c, "");
#endif
