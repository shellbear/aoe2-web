// statusmessagescreen.h: the screen a status message shows while the game
// makes something (StatusMessageScreen, by RTTI): a text, and under it, when
// the message has the options of a game, a summary of them: twenty-two lines
// of its settings ("Game: Random Map", "Map Style: Standard", ...) and a line
// for each player. Game::startGame shows one while the world is made, the
// lobby while it joins (game/ui/statusmessage.h holds it).
//
// Original path: not known; game/ui/statusmessagescreen.cpp is provisional,
// after the class. The class name is from RTTI; every other name is ours.
// The screen's virtual table (0x9d8d64) overrides slot 0 (the deleting
// destructor, 0x7022b0, the compiler's) and slot 24 (handle_user_command);
// every other slot is ScreenPanel's.

#pragma once

#include <stddef.h>

#include <array>

#include <windows.h>

#include "engine/core/handleobject.h"
#include "engine/render/pointerhider.h"
#include "engine/ui/screenpanel.h"

class GameOptions;
class TextPanel;

// 0x3f8 bytes.
class StatusMessageScreen : public ScreenPanel {
public:
    // The screen of a text and, given options, their summary ("scr_stms",
    // designed for 640 by 480; the mouse pointer hidden while it lives).
    StatusMessageScreen(const char *text, GameOptions *options);   // 0x701c70
    // The destructor is the compiler's own (implicit, see the .cpp).

    // The screen's commands go to the screen behind it, when there is one.
    int handle_user_command(WPARAM wParam, LPARAM lParam) override; // slot 24, 0x7023a0

    // Shows a text and the summary of the options (none for no options, or
    // for a game of the mode 5: the lines emptied and the text centred).
    void setText(const char *text, GameOptions *options);           // 0x7023c0

    OwnedHandle<TextPanel> m_text;                      // +0x27c
    std::array<OwnedHandle<TextPanel>, 22> m_rows;      // +0x288, the settings' lines
    std::array<OwnedHandle<TextPanel>, 8> m_playerRows; // +0x390, the players' lines
    PointerHider m_pointerHider;                        // +0x3f0
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(StatusMessageScreen, m_text) == 0x27c, "");
static_assert(offsetof(StatusMessageScreen, m_rows) == 0x288, "");
static_assert(offsetof(StatusMessageScreen, m_playerRows) == 0x390, "");
static_assert(offsetof(StatusMessageScreen, m_pointerHider) == 0x3f0, "");
static_assert(sizeof(StatusMessageScreen) == 0x3f8, "");
#endif
