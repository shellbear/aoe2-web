// tribeobjectivesdialog.h: the objectives dialog (TRIBE_Objectives_Dialog,
// by RTTI; "Objective Dialog"): the scenario's texts over the game's screen
// in three pages, each behind a tab: the objectives (the description, or
// the world's conditions with their states), the hints and the scout's
// report; and OK (Escape). The top bar's objectives button opens it; it
// holds a multiplayer game paused while it is shown.
//
// Original path: not known; game/ui/tribeobjectivesdialog.cpp is
// provisional, after the class. The names are ours.

#pragma once

#include <stddef.h>
#include <windows.h>

#include "engine/core/refcounted.h"
#include "engine/ui/dialogpanel.h"
#include "pauserequest.h"

class ButtonPanel;
class GameScreen;
class Panel;
class ScrollBarPanel;
class TShape;
class TextPanel;

// 0x280 bytes; /sdl zeroes it before its constructor runs.
class TRIBE_Objectives_Dialog : public DialogPanel {
public:
    // Shows itself over the game's screen, on its first page.
    TRIBE_Objectives_Dialog(GameScreen *parent);                               // 0x818390
    // The compiler's: the request and the tabs' picture let go, then the
    // dialog's (0x818c10, the deleting one).
    // The destructor is the compiler's own (implicit, see the .cpp).

    // The window's close asked for the first time: "CloseProgramDialog"
    // asks whether to quit.
    LRESULT wnd_proc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) override; // slot 18, 0x819170
    // The quit question's answer (yes quits the program); a tab pressed
    // shows its page.
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x818cd0

    // Shows a page: 0 the objectives, 1 the hints, 2 the scout's report.
    void showPage(int page);                                                    // 0x818df0

    TextPanel *m_title;                         // +0x248, the page's title
    TextPanel *m_text;                          // +0x24c, the page's text
    ScrollBarPanel *m_scrollBar;                // +0x250, m_text's
    ButtonPanel *m_okButton;                    // +0x254, Escape
    ButtonPanel *m_tabs[3];                     // +0x258, the pages' tabs
    ref_ptr<TShape> m_tabShape;                 // +0x264, "objtabs.slp"
    int m_closeAsked;                           // +0x268, 1 once the quit question is asked
    PauseRequest m_pause;                        // +0x26c, holds a multiplayer game
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TRIBE_Objectives_Dialog, m_title) == 0x248, "");
static_assert(offsetof(TRIBE_Objectives_Dialog, m_tabs) == 0x258, "");
static_assert(offsetof(TRIBE_Objectives_Dialog, m_pause) == 0x26c, "");
static_assert(sizeof(TRIBE_Objectives_Dialog) == 0x280, "");
#endif
