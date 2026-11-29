// aboutdialog.h: the about dialog (AboutDialog, by RTTI; "About Dialog"):
// the game's name and version, the copyrights of its two makers with their
// logos, and two buttons: the credits and OK. The in-game menu and the main
// menu open it; it holds a multiplayer game paused while it is shown.
//
// Original path: not known; game/ui/aboutdialog.cpp is provisional, after
// the class. The names are ours.

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/ui/dialogpanel.h"
#include "pauserequest.h"

class ButtonPanel;
class Panel;
class PicturePanel;
class TShape;

// 0x29c bytes; /sdl zeroes it before its constructor runs.
class AboutDialog : public DialogPanel {
public:
    // Shows itself over a panel; over the main menu with the first logos and
    // the circle picture "circlepx", elsewhere the second ones and
    // "circlep".
    AboutDialog(Panel *parent);                                                 // 0x69cfb0
    // The compiler's: the request and the two logos let go, then the
    // dialog's (0x69d930, the deleting one).
    // The destructor is the compiler's own (implicit, see the .cpp).

    Panel *m_title;                             // +0x248, the text 0x2419
    Panel *m_version;                           // +0x24c, the game's version
    Panel *m_firstText;                         // +0x250, the text 0x241b
    Panel *m_firstCopyright;                    // +0x254, the text 0x241c with "1997-2016"
    Panel *m_secondText;                        // +0x258, the text 0x241d
    Panel *m_secondCopyright;                   // +0x25c, the text 0x2423 with "1995-2013"
    Panel *m_thirdText;                         // +0x260, the text 0x241f
    Panel *unk_0x264;                           // +0x264, NULL
    Panel *unk_0x268;                           // +0x268, NULL
    ButtonPanel *m_firstLogo;                   // +0x26c, a button showing the first logo
    ButtonPanel *m_secondLogo;                  // +0x270
    ButtonPanel *m_creditsButton;               // +0x274
    ButtonPanel *m_okButton;                    // +0x278, Escape
    PicturePanel *m_circle;                     // +0x27c
    ref_ptr<TShape> m_firstLogoShape;           // +0x280
    ref_ptr<TShape> m_secondLogoShape;          // +0x284
    PauseRequest m_pause;                        // +0x288, holds a multiplayer game
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(AboutDialog, m_title) == 0x248, "");
static_assert(offsetof(AboutDialog, m_circle) == 0x27c, "");
static_assert(offsetof(AboutDialog, m_pause) == 0x288, "");
static_assert(sizeof(AboutDialog) == 0x29c, "");
#endif
