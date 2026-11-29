// buttonrow.cpp: where a button of a row of the interface's buttons goes
// (buttonrow.h).
//
// Original path: not known (provisional). The unit is one function:
// 0x48c650, the first address after standardcursors.cpp's unit, and the last
// in front of the unit that starts at 0x48c6a0, and the rectangle
// g_topButtonRect (the static initialiser 156). Its other data are elsewhere in
// the interface's files (the button size and the design width, 0xaace7c,
// 0xaace80 and 0xaace8c). Its address alone settles neither the file's
// name nor the function's, so both are ours.

#include "engine/ui/buttonrow.h"

// The interface's button size (0xaace7c, 150, by 0xaace80, 30) and the design
// width rows of buttons are centred across (0xaace8c, 1366). Data of the
// interface whose file is not identified yet; src/Decomp/Data.cpp defines
// them until it is.
extern int g_buttonWidth;
extern int g_buttonHeight;
extern int g_designWidth;

// 0x411ed0 (static initialiser 156)
// The place of a button at the top left of a screen, a button high (0xada4d4;
// its data lie right behind standardcursors.cpp's, as this unit's code lies
// behind that file's). IconScreen centres its title right of it.
// Same 0.67: the executable stores all four words at start-up; this compiler
// puts the three constants in the image and stores only the height (a
// ui::Rect, a struct of four ints or an int[4] alike). The same values
// before any code reads them (TODO(decomp): the original's form not found).
ui::Rect g_topButtonRect(191, 20, 200, g_buttonHeight);

// 0x48c650
// The row is `count` buttons wide and `count - 1` gaps, and its left edge is
// rounded up by the fifteen added before the division by two; the button's
// own fifteen-pixel gap follows it.
// (tools/compare.py: same 0.964, 28 instructions against the executable's 28.
// The executable works out g_buttonWidth + 15 a second time for the index
// term; this compiler keeps the first one in a register and copies it
// instead. The same value and the same stores either way, and the source
// shapes tried for the two terms all compile to that one copy, so the
// difference is the compiler's, not the code's.)
ui::Rect ui::ButtonRowRect(int index, int count, int y)
{
    ui::Rect result;
    result.x = ((g_designWidth - (g_buttonWidth + 15) * count) + 15) / 2 + (g_buttonWidth + 15) * index;
    result.y = y;
    result.height = g_buttonHeight;
    result.width = g_buttonWidth;
    return result;
}
