// sequence.h: the steps a campaign shows before or after a scenario.
//
// Original path: not known; game/campaign/sequence.h is provisional. The
// class name is from RTTI (ReflectClass<Sequence>); the member name
// SequenceItems is the one the reflection registers
// (game/campaign/sequence.cpp). Only what the registration uses is declared:
// the rest is not reconstructed yet.

#pragma once

#include <vector>

#include "engine/reflect/pending.h"
#include "game/campaign/sequenceitem.h"

class Sequence {
public:
    // The setter's copy kept out of line is at 0x55e380, the getter's folded
    // with 0x436a60.
    void setSequenceItems(const std::vector<ref_ptr<SequenceItem> > &value) { m_sequenceItems = value; }
    std::vector<ref_ptr<SequenceItem> > &getSequenceItems() { return m_sequenceItems; }
    const std::vector<ref_ptr<SequenceItem> > &getSequenceItems() const { return m_sequenceItems; }

    std::vector<ref_ptr<SequenceItem> > m_sequenceItems; // +0x0, "SequenceItems"
};

// Registers the class with the reflection (0x55e1d0).
void registerSequence();

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(Sequence, m_sequenceItems) == 0x0, "");
static_assert(sizeof(Sequence) == 0xc, "");
#endif
