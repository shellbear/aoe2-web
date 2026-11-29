// airesitem.h: a set of resource amounts (ResourceItem, by RTTI): what
// something costs, by resource, as the AIs reckon it.
//
// Original path: not known; game/ai/airesitem.h is provisional (the code,
// 0x4d7680 to 0x4d77b0, lies between the AI module's and the AI rule's, in
// the order of the AI files' names). The class name is from RTTI; every
// other name is ours.

#pragma once

// 0x70 bytes; one slot (0x9b5cdc).
class ResourceItem {
public:
    // A set of `count` resources (up to 8): each amount 0, the places past
    // the count -1.
    ResourceItem(int count);                    // 0x4d7680
    virtual ~ResourceItem();                    // slot 0, 0x4d7730 (deleting), 0x4d7710

    // An amount added to a resource's (none out of range).
    void addAmount(int resource, int amount);   // 0x4d7760
    // The count of resources.
    int getCount();                             // 0x4d7780
    // A resource's amount, -1 out of range.
    int getAmount(int resource);                // 0x4d7790

    int unk_0x4;            // +0x4
    int unk_0x8;            // +0x8
    int m_amounts[8];       // +0xc
    int unk_0x2c[8];        // +0x2c, -1
    int unk_0x4c[8];        // +0x4c, -1
    int m_count;            // +0x6c
};

#if AOE2_LAYOUT_CHECKS
#include <stddef.h>
static_assert(offsetof(ResourceItem, m_amounts) == 0xc, "");
static_assert(offsetof(ResourceItem, m_count) == 0x6c, "");
static_assert(sizeof(ResourceItem) == 0x70, "");
#endif
