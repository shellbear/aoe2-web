// ingamemenudialog.h: the menu over the game's screen (InGameMenuDialog, by
// RTTI; "Menu Dialog", "dlg_men"): a column of buttons (quit, resign,
// achievements, save, save and quit, load, record a chapter, options,
// about, restart, cancel), each a lambda that deletes the
// dialog first. It holds a multiplayer game paused while it is shown.
//
// Original path: not known; game/ui/ingamemenudialog.cpp is provisional,
// after the class. The names are ours.

#pragma once

#include <stddef.h>

#include <functional>
#include <vector>

#include "engine/ui/dialogpanel.h"
#include "pauserequest.h"

class ButtonPanel;
class GameScreen;
class Panel;

// 0x25c bytes; /sdl zeroes it before its constructor runs.
class InGameMenuDialog : public DialogPanel {
public:
    // Shows itself over the game's screen: the buttons the kind of game
    // allows, centred in a column, the first focused.
    InGameMenuDialog(GameScreen *parent);                                       // 0x662680
    // The compiler's: the request let go, then the dialog's (0x662cb0, the
    // deleting one).
    // The destructor is the compiler's own (implicit, see the .cpp).

    // A button of a text of the string tables that calls `pressed`, added to
    // the list.
    ButtonPanel *addButton(std::vector<Panel *> &buttons, int textId, std::function<void()> pressed); // 0x6631a0

    // The buttons' work; each deletes the dialog first. The questions are
    // the screen on top's yes-or-no ones.
    void showAbout();           // 0x6630f0, the about dialog
    void saveChapter();         // 0x663180, a chapter of the recorded game
    void loadGame();            // 0x663280, asked (0xc1c): GameScreen's openLoadScreen (0x6cb9d0)
    void showOptions();         // 0x663390, the options dialog
    void quit();                // 0x663420, asked (0xc1d): GameScreen's 0x6c5cc0
    void resign();              // 0x663530, asked (0xc1f): GameScreen's 0x6c6430
    void restart();             // 0x663640, asked (0x2f44 or 0xc1e): GameScreen's 0x6c6470
    void saveAndQuit();         // 0x663800, GameScreen's 0x6cbbf0 with 1
    void save();                // 0x663820, GameScreen's 0x6cbbf0 with 0
    void showAchievements();    // 0x663840, the achievements screen
    // Cancel: folded with another class's `delete this` (0x5c79a0).
    void close();

    PauseRequest m_pause;                                // +0x248, holds a multiplayer game
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(InGameMenuDialog, m_pause) == 0x248, "");
static_assert(sizeof(InGameMenuDialog) == 0x25c, "");
#endif
