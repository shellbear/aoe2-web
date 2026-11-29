// scrollspeedscale.h: the scale of the scroll speed: the positions of the
// options' scroll speed slider and the speed each gives.
//
// Original path: not known; scrollspeedscale.h is provisional, and so are the
// names (the class has no virtual functions: RTTI does not name it). Its
// functions lie behind main.cpp's code, among the files directly under the
// source tree (scrollspeedscale.cpp). Five files have an object of the
// class of their own (most likely a `static` one of the original header):
// the static initialisers 133 (engine/registryoptions.cpp), 411
// (game/ui/campaignmenuscreen.cpp), 431 (game/ui/configdialog.cpp), 440
// (game/ui/mainmenuscreen.cpp) and 516 (group.cpp) make them.

#pragma once

#include <stddef.h>

// 12 bytes; no pointer member: /sdl does not zero it.
class ScrollSpeedScale {
public:
    // 95 is the highest position, 0.0015 a factor of the speed.
    ScrollSpeedScale();                     // 0x7d4920

    // The scroll speed of a position: 100 less the position, or less half
    // the highest position when the position is out of range.
    int getSpeed(int position);             // 0x7d4940
    // The number of positions.
    int positions();                        // 0x7d4970

    // The position of a scroll speed; a speed out of range is 20.
    int getPosition(int speed);             // 0x7d4980

    int unk_0x0;                            // +0x0, not set
    int m_highest;                          // +0x4
    float unk_0x8;                          // +0x8
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ScrollSpeedScale, m_highest) == 0x4, "");
static_assert(sizeof(ScrollSpeedScale) == 0xc, "");
#endif
