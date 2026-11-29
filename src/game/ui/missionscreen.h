// missionscreen.h: the screen that shows a scenario's mission before it is
// played (MissionScreen, by RTTI, derived from ScreenPanel; 0x2e8 bytes):
// the scenario's name over three pages (its historical notes, its
// description and its hints), its mission picture when it has one, and a
// start button.
//
// Original path: not known; game/ui/missionscreen.h is provisional, after the
// class. The member names are ours. Written in game/ui/missionscreen.cpp.

#pragma once

#include <stddef.h>

#include <functional>

#include "engine/core/refcounted.h"
#include "engine/ui/screenpanel.h"
#include "game/campaign/missionscreensequenceitem.h"

class ButtonPanel;
class ScrollBarPanel;
class TextPanel;
class TribeScenario;

class MissionScreen : public ScreenPanel {
public:
    // 0x6ebbb0: the screen of a step and its scenario, which calls onDone
    // when it is left. The step is copied.
    MissionScreen(MissionScreenSequenceItem *item, ref_ptr<TribeScenario> scenario, std::function<void()> onDone);
    // The compiler's (0x6ec460 deletes); the step's copy's destructor is
    // kept out of line at 0x6ec3f0.
    ~MissionScreen() override;

    // The screen, then the mission picture at 409, 180 of it.
    void draw() override;                                           // slot 15, 0x6ec770
    // A page's button shows its text; the start button calls onDone.
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x6ec550

    ref_ptr<TribeScenario> m_scenario;      // +0x27c
    TextPanel *m_title;                     // +0x280
    TextPanel *m_text;                      // +0x284
    ScrollBarPanel *m_scrollBar;            // +0x288
    // The start button, then the pages' buttons (a radio group): the
    // historical notes, the description, the hints.
    ButtonPanel *m_buttons[4];              // +0x28c
    int unk_0x29c;                          // +0x29c, not touched
    std::function<void()> m_onDone;         // +0x2a0
    MissionScreenSequenceItem m_item;       // +0x2c8
    int unk_0x2e4;                          // +0x2e4, not touched
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(MissionScreen, m_scenario) == 0x27c, "");
static_assert(offsetof(MissionScreen, m_buttons) == 0x28c, "");
static_assert(offsetof(MissionScreen, m_onDone) == 0x2a0, "");
static_assert(offsetof(MissionScreen, m_item) == 0x2c8, "");
static_assert(sizeof(MissionScreen) == 0x2e8, "");
#endif
