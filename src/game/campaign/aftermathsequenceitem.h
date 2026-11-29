// aftermathsequenceitem.h: the step of a campaign's sequence that shows a
// mission's closing text (AftermathSequenceItem, by RTTI; 0x14 bytes).
//
// Original path: not known (provisional). Its code lies from 0x5439d0 to
// 0x543baa, in front of BaseScenario's.

#pragma once

#include "engine/strings/strings.h"
#include "game/campaign/sequenceitem.h"

class AftermathSequenceItem : public SequenceItem {
public:
    AftermathSequenceItem(const String &text);              // 0x5439d0
    // Opens an AftermathScreen of the text, which calls onDone when it is left.
    void play(std::function<void()> onDone, std::shared_ptr<void> keep) override;   // slot 2, 0x543ad0

    String m_text;                                          // +0x8
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(AftermathSequenceItem) == 0x14, "");
#endif
