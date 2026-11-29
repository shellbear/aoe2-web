// airesitem.cpp: a set of resource amounts (airesitem.h). Reconstructed.
//
// Original path: not known; game/ai/airesitem.cpp is provisional.
//
// Not written here (the compiler's and the library's):
//   0x4d7730               the deleting destructor

#include "game/ai/airesitem.h"

// 0x4d7680
ResourceItem::ResourceItem(int count)
{
    unk_0x4 = 0;
    unk_0x8 = 0;
    m_count = count;
    int i;
    for (i = 0; i < m_count && i < 8; i++) {
        m_amounts[i] = 0;
        unk_0x2c[i] = -1;
        unk_0x4c[i] = -1;
    }
    for (; i < 8; i++) {
        m_amounts[i] = -1;
        unk_0x2c[i] = -1;
        unk_0x4c[i] = -1;
    }
}

// 0x4d7710, 0x4d7730 (deleting)
ResourceItem::~ResourceItem()
{
    unk_0x8 = 0;
    unk_0x4 = 0;
}

// 0x4d7760
void ResourceItem::addAmount(int resource, int amount)
{
    if (resource >= 0 && resource < m_count)
        m_amounts[resource] += amount;
}

// 0x4d7780
int ResourceItem::getCount()
{
    return m_count;
}

// 0x4d7790
int ResourceItem::getAmount(int resource)
{
    if (resource >= 0 && resource < m_count)
        return m_amounts[resource];
    return -1;
}
