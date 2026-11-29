// achievementssequenceitem.h: a step of a campaign's sequence that shows the
// achievements screen with a title.
//
// Original path: not known; game/campaign/achievementssequenceitem.h is
// provisional. The class name is from RTTI (AchievementsSequenceItem,
// derived from SequenceItem); its constructor (0x5437e0) starts the unit
// after game/basegame.cpp. Not reconstructed yet; only what the in-game
// menu uses is declared.

#pragma once

#include <stddef.h>

#include "engine/strings/strings.h"
#include "game/campaign/sequenceitem.h"

class AchievementsSequenceItem : public SequenceItem {
public:
    // A title and a number (0x5437e0).
    AchievementsSequenceItem(const String &title, int unk);
    // The destructor is the compiler's, inline (the in-game menu destroys
    // its temporary inline; 0x662c50 is a copy kept out of line).

    // Pushes the achievements screen (achievementsscreen.cpp).
    void play(std::function<void()> onDone, std::shared_ptr<void> keep) override; // 0x5438f0

    String m_title;     // +0x8
    int unk_0x14;       // +0x14
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(AchievementsSequenceItem, m_title) == 0x8, "");
static_assert(sizeof(AchievementsSequenceItem) == 0x18, "");
#endif
