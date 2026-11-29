// aibaseitem.h: an item of the AI's lists (BaseItem, by RTTI): what the
// build and construction AIs keep in their lists, with a name.
//
// Original path: not known; game/ai/aibaseitem.h is provisional (its code,
// 0x4c88b0 to 0x4c8bb0, follows the AI action's file in the order of the AI
// files' names). The class name is from RTTI; every other name is ours.

#pragma once

// 0x6c bytes; one slot (0x9b5234).
class BaseItem {
public:
    // An item of given values; +0x68 starts at 0 and the name is cut at 63
    // characters.
    BaseItem(int type, int objectId, int uniqueBuildId, char *name, float x, float y, float z,
        float width, float height, float unk0x64);   // 0x4c88f0
    BaseItem();                                 // 0x4c89e0
    // A copy (the construction AI's items copy their places).
    BaseItem(const BaseItem &other);            // 0x4c8970
    virtual ~BaseItem();                        // slot 0, 0x4c8a60 (deleting), 0x4c8a50

    // Its type (a master object's id for the build and construction AIs'
    // items). The linker kept another file's code of the same bytes.
    int getTypeId();                            // 0x4833c0
    // The object made for it (0x4c8a90; the moving objects' slot 173 is
    // the same code).
    int getObjectId();
    void setObjectId(int id);                   // 0x4c8aa0
    void setSkipped(int value);                 // 0x4c8ab0
    void setTypeId(int type);                   // 0x4c8ac0
    void setUniqueBuildId(int id);              // 0x4c8ad0
    int isSkipped();                           // 0x4c8b40 (declared for the game's build AI)
    // The unique number of the building it is for (+0xc; the linker kept
    // Panel's identical get_render_area, 0x477430).
    int getUniqueBuildId();
    // Its name (0x4a1a00: the linker kept BMotion's slot 3, the same code).
    char *getName();
    // Its place on the map (setX 0x4c8ae0, setY 0x4c8b00, setZ 0x4c8b20),
    // and its size (the construction AI's buildings).
    void setX(float x);
    void setY(float y);
    void setZ(float z);
    float getX();                               // 0x4c8b50
    float getWidth();                           // 0x4c8b60
    float getY();                               // 0x4c8b70
    float getHeight();                          // 0x4c8b80
    float getZ();                               // 0x4c8b90
    // +0x64 (0x4c8ba0: the linker kept BMotion's slot 14, the same code;
    // for the information AI's dock place).
    float getUnk0x64();

    int m_typeId;            // +0x4, -1, the type (getTypeId)
    int m_objectId;            // +0x8, -1, the object made for it (setObjectId)
    int m_uniqueBuildId;            // +0xc, -1, a building's unique number (getUniqueBuildId)
    char m_name[0x40];      // +0x10
    float m_x;         // +0x50, the place (getX)
    float m_y;         // +0x54 (getY)
    float m_z;         // +0x58 (getZ)
    float m_width;         // +0x5c, the width (getWidth)
    float m_height;         // +0x60, the height (getHeight)
    float unk_0x64;         // +0x64 (1 for the build list's items)
    int m_isSkipped;           // +0x68
};

#if AOE2_LAYOUT_CHECKS
#include <stddef.h>
static_assert(offsetof(BaseItem, m_name) == 0x10, "");
static_assert(sizeof(BaseItem) == 0x6c, "");
#endif
