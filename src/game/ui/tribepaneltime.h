// tribepaneltime.h: the clock of the game (TRIBE_Panel_Time, by RTTI): the
// time of the game drawn over the main view, in a player's colour, and the
// countdown clocks of the game screen (a Wonder's, the relics').
//
// Original path: not known; game/ui/tribepaneltime.cpp is provisional, after
// the class. Its code lies from 0x71b1b0 to 0x71bbe0, behind the
// performance panel's (0x71a030, game/ui/tribepanelperformance.cpp). The
// file's functions are:
//   0x71b1b0   the constructor
//   0x71b390   slot 0, its deleting destructor
//   0x71b410   slot 15, draw (not reconstructed yet)
//   0x71b550   getMode
//   0x71b560   getPlayerIndex
//   0x71b950   slot 17, handle_update (not reconstructed yet)
//   0x71bac0   setMode
//   0x71bbc0   start
//
// The layout is read from the constructor and the setters: Panel (0x130
// bytes), the font at +0x130, the text's colour at +0x134, its shadow's at
// +0x13c, the mode at +0x144, the world at +0x158, the player whose colour
// the clock takes at +0x15c and the time it started at +0x160. The names
// are ours.

#pragma once

#include <stddef.h>

#include <windows.h>

#include "engine/core/refcounted.h"
#include "engine/ui/panel.h"
#include "engine/ui/uicolor.h"

class BaseWorld;
class WorldPlayer;

namespace ui {
class Font;
}

class TRIBE_Panel_Time : public Panel {
public:
    // At no place yet, in the interface's font 11, white on black.
    TRIBE_Panel_Time(Panel *parent);                                    // 0x71b1b0
    // The destructor is the compiler's own (implicit, see the .cpp).

    void draw() override;                                               // slot 15, 0x71b410
    int handle_update() override;                                       // slot 17, 0x71b950

    // Shown in a mode (0 hides it; 1 and 2 are the kind 1 of clock, any
    // other the kind 2), in the colour of a player (none for 0 and below:
    // white); nothing changes when the mode and the player are the ones it
    // has.
    void setMode(int mode, int player);                                 // 0x71bac0
    int getMode();                                                      // 0x71b550
    // The index of the player whose colour it takes, 0 for none.
    int getPlayerIndex();                                               // 0x71b560
    // Starts it now: the game's world, and the time.
    void start();                                                       // 0x71bbc0
    // The clock's text, in a buffer of the file (0x71b580).
    const char *getClockText();

    ref_ptr<const ui::Font> m_font;                                           // +0x130
    ui::Color m_textColor;                                              // +0x134
    ui::Color m_shadowColor;                                            // +0x13c
    int m_mode;                                                         // +0x144
    int unk_0x148;                                                      // +0x148
    int m_kind;                                                         // +0x14c, 1 or 2
    int unk_0x150;                                                      // +0x150
    int unk_0x154;                                                      // +0x154
    BaseWorld *m_world;                                                 // +0x158
    WorldPlayer *m_player;                                              // +0x15c
    DWORD m_startTime;                                                  // +0x160
    int m_seconds;                                                      // +0x164
    int unk_0x168;                                                      // +0x168
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TRIBE_Panel_Time, m_font) == 0x130, "");
static_assert(offsetof(TRIBE_Panel_Time, m_mode) == 0x144, "");
static_assert(offsetof(TRIBE_Panel_Time, m_world) == 0x158, "");
static_assert(offsetof(TRIBE_Panel_Time, m_startTime) == 0x160, "");
static_assert(sizeof(TRIBE_Panel_Time) == 0x16c, "");
#endif
