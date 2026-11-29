// tribepanelperformance.h: the performance figures drawn over the main view
// (TRIBE_Panel_Performance, by RTTI), in a player's colour.
//
// Original path: not known; game/ui/tribepanelperformance.cpp is
// provisional, after the class. Its code lies from 0x71a030 to 0x71ab20,
// behind ProgressBarPanel's (engine/ui/progressbarpanel.cpp) and in front
// of the clock's (0x71b1b0, game/ui/tribepaneltime.cpp). The file's
// functions are:
//   0x71a030   the constructor
//   0x71a230   slot 0, its deleting destructor
//   0x71a6d0   slot 15, draw (not reconstructed yet)
//   0x71a820   getMode
//   0x71a830   slot 17, handle_update (not reconstructed yet)
//   0x71aa00   setMode
//   0x71aaf0   start
//
// The layout is read from the constructor and the setters: Panel (0x130
// bytes), the font at +0x130, the text's colour at +0x134, the mode at
// +0x13c, the world at +0x150, the player whose colour it takes at +0x154,
// the time it started at +0x158, a text at +0x16c and a figure at +0x178.
// The names are ours.

#pragma once

#include <stddef.h>

#include <windows.h>

#include "engine/core/refcounted.h"
#include "engine/strings/strings.h"
#include "engine/ui/panel.h"
#include "engine/ui/uicolor.h"

class BaseWorld;
class TDrawArea;
class WorldPlayer;

namespace ui {
class Font;
}

class TRIBE_Panel_Performance : public Panel {
public:
    // At no place yet, in the interface's font 11, white. The drawing area
    // is not used.
    TRIBE_Panel_Performance(TDrawArea *area, Panel *parent);            // 0x71a030
    // The destructor is the compiler's own (implicit, see the .cpp).

    void draw() override;                                               // slot 15, 0x71a6d0
    int handle_update() override;                                       // slot 17, 0x71a830

    // Shown in a mode (0 hides it; 1 and 2 are the kind 1, any other the
    // kind 2), in the colour of a player (none for 0 and below: white);
    // nothing changes when the mode and the player are the ones it has.
    void setMode(int mode, int player);                                 // 0x71aa00
    int getMode();                                                      // 0x71a820
    // Starts it now: the game's world, the time, and the figure back to 0.
    void start();                                                       // 0x71aaf0
    // The figure's text into m_text (0x71a2c0).
    void updateText();

    ref_ptr<const ui::Font> m_font;                                           // +0x130
    ui::Color m_textColor;                                              // +0x134
    int m_mode;                                                         // +0x13c
    int unk_0x140;                                                      // +0x140
    int m_kind;                                                         // +0x144, 1 or 2
    int unk_0x148;                                                      // +0x148
    int unk_0x14c;                                                      // +0x14c
    BaseWorld *m_world;                                                 // +0x150
    WorldPlayer *m_player;                                              // +0x154
    DWORD m_startTime;                                                  // +0x158
    int m_figure;                                                      // +0x15c
    int unk_0x160;                                                      // +0x160
    int unk_0x164;                                                      // +0x164, not set by the constructor
    int unk_0x168;                                                      // +0x168, -1
    String m_text;                                                   // +0x16c
    double m_frameTimeSum;                                                   // +0x178
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TRIBE_Panel_Performance, m_font) == 0x130, "");
static_assert(offsetof(TRIBE_Panel_Performance, m_mode) == 0x13c, "");
static_assert(offsetof(TRIBE_Panel_Performance, m_world) == 0x150, "");
static_assert(offsetof(TRIBE_Panel_Performance, m_text) == 0x16c, "");
static_assert(offsetof(TRIBE_Panel_Performance, m_frameTimeSum) == 0x178, "");
static_assert(sizeof(TRIBE_Panel_Performance) == 0x180, "");
#endif
