// forgottenslideshow.h: the step of a campaign's sequence that shows The
// Forgotten's slides of a scenario's beginning or end (ForgottenSlideShow, by
// RTTI, a SequenceItem; 0x14 bytes), played by a ForgottenSlideShowScreen.
//
// Original path: not known; game/campaign/forgottenslideshow.h is provisional.
// Its deleting destructor (0x4330b0, folded) is the compiler's.

#pragma once

#include <stddef.h>

#include "game/campaign/sequenceitem.h"

class ForgottenSlideShow : public SequenceItem {
public:
    // 0x5501d0
    ForgottenSlideShow(int campaign, int scenario, bool beginning);
    // 0x550250: opens the screen (0x6b1f10, not reconstructed yet).
    void play(std::function<void()> onDone, std::shared_ptr<void> keep) override;

    bool m_beginning;   // +0x8
    int m_campaign;     // +0xc
    int m_scenario;     // +0x10
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ForgottenSlideShow, m_beginning) == 0x8, "");
static_assert(offsetof(ForgottenSlideShow, m_campaign) == 0xc, "");
static_assert(offsetof(ForgottenSlideShow, m_scenario) == 0x10, "");
static_assert(sizeof(ForgottenSlideShow) == 0x14, "");
#endif
