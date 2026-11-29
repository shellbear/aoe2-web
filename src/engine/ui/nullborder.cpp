// nullborder.cpp: the border that draws nothing (nullborder.h).
//
// Original path: not known; engine/ui/nullborder.cpp is provisional. Among
// the drawables' files of engine/ui, which lie in the order of their
// classes' names, its only function of its own is GetInsets (0x49f840),
// behind AbsolutePositionDrawable's file and in front of NullDrawable's
// (0x49f870). Its Draw is an empty function the linker folded with the
// others of two arguments (0x43c7b0). Its static is the one object
// (0xada9f8), the 161st static initialiser (0x414d30), which registers its
// destructor (0x9a37d0).

#include "engine/ui/nullborder.h"

// Defined here.

// 0x414d30 (static initialiser 161)
ref_ptr<ui::Border> ui::g_nullBorder(new ui::NullBorder());

void ui::NullBorder::Draw(DrawContext *, const Rect &)
{
}

// 0x49f840
ui::Rect ui::NullBorder::GetInsets()
{
    return Rect(0, 0, 0, 0);
}
