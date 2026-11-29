// aftermathscreen.h: the screen of a mission's closing text (AftermathScreen,
// by RTTI; 0x2b8 bytes): a title, the text in a scrolled panel and a button.
//
// Original path: not known (provisional). Its code lies from 0x6a31b0 to about
// 0x6a3b50; slot 0 (0x6a36e0) is the only virtual function of its own.

#pragma once

#include <stddef.h>

#include <functional>

#include "engine/ui/screenpanel.h"
#include "game/campaign/aftermathsequenceitem.h"

class AftermathScreen : public ScreenPanel {
public:
    AftermathScreen(const AftermathSequenceItem &item, const std::function<void()> &onDone);    // 0x6a3230
    // The destructor is the compiler's own (implicit, see the .cpp).

    AftermathSequenceItem m_item;                           // +0x27c, a copy
    std::function<void()> m_onDone;                         // +0x290
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(AftermathScreen, m_item) == 0x27c, "");
static_assert(offsetof(AftermathScreen, m_onDone) == 0x290, "");
static_assert(sizeof(AftermathScreen) == 0x2b8, "");
#endif
