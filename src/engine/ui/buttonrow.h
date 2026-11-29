// buttonrow.h: where a button of a row of the interface's buttons goes.
//
// Original path: not known; engine/ui/buttonrow.h, the unit and the name of
// the function are provisional. The evidence is the executable's layout, not
// a source path: standardcursors.cpp's unit ends in front of 0x48c650, the
// function here is the one function at 0x48c650, and a new file starts at
// 0x48c6a0 (the constructor of a std::vector, of another unit). A file
// boundary at 0x48c650 is therefore certain; which file this function
// belonged to, and what it was called, is not.
//
// The function has the interface's button size and design width as its data
// (0xaace7c, 0xaace80 and 0xaace8c, engine/ui files not identified yet), so
// it belongs to one of the interface's files too.

#pragma once

#include "engine/reflect/pending.h"

namespace ui {

// The rectangle of button `index` (from 0) of a row of `count` buttons, its
// top at `y`: the buttons are as wide as the interface's buttons and a
// fifteen-pixel gap apart; the row is centred across the interface's design
// width. The width and the height are the button's size; `index` and `count`
// are not checked. In front of the function's file in the executable's order
// of names lies nothing else of it.
Rect ButtonRowRect(int index, int count, int y);        // 0x48c650

} // namespace ui

// The place of a button at the top left of a screen (0xada4d4): 191 pixels
// in, 20 down, 200 wide, a button high.
extern ui::Rect g_topButtonRect;
