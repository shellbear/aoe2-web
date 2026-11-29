// aibaseitem.cpp: the AI lists' item (aibaseitem.h). Partly reconstructed:
// the item of given values, the empty item, the destructor and the accessors
// the AIs reach.
//
// Original path: not known; game/ai/aibaseitem.cpp is provisional. The
// instances of the copies of a text into 64 characters in front of it
// (0x4c88b0, 0x4c88d0: ucs2utf8.h's CopyText templates, which the item's
// strcpy_s and strncpy_s compile to the same code as) are claimed here.

#include "game/ai/aibaseitem.h"

#include "ucs2utf8.h"

#include <string.h>

// 0x4833c0 (the linker kept another file's code of the same bytes)
int BaseItem::getTypeId()
{
    return m_typeId;
}

// 0x477430 (the linker kept Panel's identical get_render_area)
int BaseItem::getUniqueBuildId()
{
    return m_uniqueBuildId;
}

// 0x4a1a00 (the linker kept BMotion's slot 3, the same code)
char *BaseItem::getName()
{
    return m_name;
}

// 0x4c88b0
template
void CopyText<64>(char (&buffer)[64], const char *text);

// 0x4c88d0
template
void CopyText<64>(char (&buffer)[64], const char *text, unsigned int count);

// 0x4c88f0 (same 0.96: the strncpy_s instance, as above)
BaseItem::BaseItem(int type, int objectId, int uniqueBuildId, char *name, float x, float y, float z,
    float width, float height, float unk0x64)
{
    m_x = x;
    m_y = y;
    m_z = z;
    m_typeId = type;
    m_objectId = objectId;
    m_width = width;
    m_uniqueBuildId = uniqueBuildId;
    m_height = height;
    unk_0x64 = unk0x64;
    m_isSkipped = 0;
    CopyText(m_name, name, 0x3f);
}

// 0x4c8970
BaseItem::BaseItem(const BaseItem &other)
    : m_typeId(other.m_typeId), m_objectId(other.m_objectId), m_uniqueBuildId(other.m_uniqueBuildId), m_x(other.m_x),
      m_y(other.m_y), m_z(other.m_z), m_width(other.m_width), m_height(other.m_height),
      unk_0x64(other.unk_0x64), m_isSkipped(other.m_isSkipped)
{
    CopyText(m_name, other.m_name);
}

// 0x4c89e0
BaseItem::BaseItem()
{
    m_typeId = -1;
    m_objectId = -1;
    m_uniqueBuildId = -1;
    m_x = 0;
    m_y = 0;
    m_z = 0;
    m_width = 0;
    m_height = 0;
    unk_0x64 = 0;
    m_isSkipped = 0;
    CopyText(m_name, "");
}

// 0x4c8a50, 0x4c8a60 (deleting)
BaseItem::~BaseItem()
{
}

// 0x4c8a90
int BaseItem::getObjectId()
{
    return m_objectId;
}

// 0x4c8aa0
void BaseItem::setObjectId(int id)
{
    m_objectId = id;
}

// 0x4c8ab0
void BaseItem::setSkipped(int value)
{
    m_isSkipped = value;
}

// 0x4c8ac0
void BaseItem::setTypeId(int type)
{
    m_typeId = type;
}

// 0x4c8ad0
void BaseItem::setUniqueBuildId(int id)
{
    m_uniqueBuildId = id;
}

// 0x4c8ae0
void BaseItem::setX(float x)
{
    m_x = x;
}

// 0x4c8b00
void BaseItem::setY(float y)
{
    m_y = y;
}

// 0x4c8b20
void BaseItem::setZ(float z)
{
    m_z = z;
}

// 0x4c8b40
int BaseItem::isSkipped()
{
    return m_isSkipped;
}

// 0x4c8b50
float BaseItem::getX()
{
    return m_x;
}

// 0x4c8b60
float BaseItem::getWidth()
{
    return m_width;
}

// 0x4c8b70
float BaseItem::getY()
{
    return m_y;
}

// 0x4c8b80
float BaseItem::getHeight()
{
    return m_height;
}

// 0x4c8b90
float BaseItem::getZ()
{
    return m_z;
}

// 0x4c8ba0 (the linker kept BMotion's slot 14, the same code)
float BaseItem::getUnk0x64()
{
    return unk_0x64;
}
