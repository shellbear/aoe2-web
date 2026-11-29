// configdialog.h: the in-game options dialog (ConfigDialog, by RTTI): the
// game's speed, the volumes, the scrolling, nine check boxes, and a button to
// the hotkeys' screen. It holds a multiplayer game paused while it is shown.
//
// Original path: not known; game/ui/configdialog.cpp is provisional, after
// the class. The names are ours.

#pragma once

#include <stddef.h>

#include "engine/core/tarray.h"
#include "engine/ui/dialogpanel.h"
#include "pauserequest.h"

class ButtonPanel;
class Panel;
class ScrollBarPanel;

// 0x2f0 bytes; /sdl zeroes it before its constructor runs.
class ConfigDialog : public DialogPanel {
public:
    ConfigDialog(Panel *parent);                                                // 0x6ac3b0
    // The compiler's (0x6ace90, the deleting one).
    // The destructor is the compiler's own (implicit, see the .cpp).
    // OK sets everything; a speed button, the music's and the master's
    // volumes and the scrolling's two sliders take effect at once; the
    // hotkeys' button opens their screen.
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x6acfc0

    Panel *m_title;                     // +0x248, the text 0x24d7
    Panel *m_speedTitle;                // +0x24c, the text 0x24df
    Panel *m_speedTexts[3];             // +0x250
    ButtonPanel *m_speedButtons[3];     // +0x25c
    Panel *m_musicTitle;                // +0x268, the text 0x24db
    Panel *m_musicHigh;                 // +0x26c
    Panel *m_musicOff;                  // +0x270
    ScrollBarPanel *m_musicSlider;      // +0x274
    Panel *m_masterTitle;               // +0x278, the text 0x24de
    Panel *m_masterHigh;                // +0x27c
    Panel *m_masterOff;                 // +0x280
    ScrollBarPanel *m_masterSlider;     // +0x284
    Panel *m_scrollTitle;               // +0x288, the text 0x24f0
    Panel *m_scrollFast;                // +0x28c
    Panel *m_scrollSlow;                // +0x290
    ScrollBarPanel *m_scrollSlider;     // +0x294
    Panel *m_inertiaTitle;              // +0x298
    Panel *m_inertiaHigh;               // +0x29c
    Panel *m_inertiaOff;                // +0x2a0
    ScrollBarPanel *m_inertiaSlider;    // +0x2a4
    TArray<Panel *> m_checkBoxTexts;    // +0x2a8
    TArray<ButtonPanel *> m_checkBoxes; // +0x2b8
    ButtonPanel *m_okButton;            // +0x2c8, Escape
    ButtonPanel *m_hotkeysButton;       // +0x2cc
    PauseRequest m_pause;                // +0x2d0, holds a multiplayer game
    float m_gameSpeed;                  // +0x2e4, the speed chosen
    int m_scrollSpeed;                  // +0x2e8, when the dialog opened
    int m_scrollInertia;                // +0x2ec, its slider's position then
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ConfigDialog, m_speedButtons) == 0x25c, "");
static_assert(offsetof(ConfigDialog, m_checkBoxTexts) == 0x2a8, "");
static_assert(offsetof(ConfigDialog, m_checkBoxes) == 0x2b8, "");
static_assert(offsetof(ConfigDialog, m_pause) == 0x2d0, "");
static_assert(sizeof(ConfigDialog) == 0x2f0, "");
#endif
