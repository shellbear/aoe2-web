// sequencer.h: what plays a campaign's sequence, one step after the other
// (Sequencer, by RTTI, derived from RefCounted; 0x48 bytes).
//
// Original path: not known; game/campaign/sequencer.h is provisional, after
// the class. Its deleting destructor (0x55ea60) is the compiler's.

#pragma once

#include <stddef.h>

#include <functional>
#include <memory>
#include <vector>

#include "engine/core/refcounted.h"
#include "game/campaign/sequenceitem.h"

class Sequencer : public RefCounted {
public:
    // 0x55e9b0: the steps, and what each step is handed to keep (moved in).
    Sequencer(const std::vector<ref_ptr<SequenceItem> > &items, std::shared_ptr<void> keep);
    // 0x55eca0: plays the steps from the first, then calls onDone.
    void start(std::function<void()> onDone);
    // 0x55eb70: plays the current step, which goes on to the next one when
    // it is done (0x55eb50, the lambda); past the last, calls onDone.
    void playNext();

    std::vector<ref_ptr<SequenceItem> > m_items;    // +0x8
    unsigned int m_index;                           // +0x14, the step being played
    std::function<void()> m_onDone;                 // +0x18
    std::shared_ptr<void> m_keep;                   // +0x40
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(Sequencer, m_index) == 0x14, "");
static_assert(offsetof(Sequencer, m_onDone) == 0x18, "");
static_assert(offsetof(Sequencer, m_keep) == 0x40, "");
static_assert(sizeof(Sequencer) == 0x48, "");
#endif
