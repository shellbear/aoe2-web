// nulldrawable.cpp: the drawable that draws nothing (nulldrawable.h).
//
// Original path: not known; engine/ui/nulldrawable.cpp is provisional.
// Among the drawables' files of engine/ui, which lie in the order of their
// classes' names, it holds the destructors of the class (the deleting
// one, 0x49f870, and 0x49f8a0), between NullBorder's file and
// NullImageDrawable's (0x49f8f0). Its Draw is an empty function the linker
// folded with the others of two arguments (0x43c7b0). Its static is the one
// object (0xada9fc), the 162nd static initialiser (0x414dd0), which
// registers its destructor (0x9a37f0).

#include "engine/ui/nulldrawable.h"

#include "keptoutofline.h"

// Defined here.

// 0x414dd0 (static initialiser 162)
ref_ptr<ui::Drawable> ui::g_nullDrawable(new ui::NullDrawable());

void ui::NullDrawable::Draw(DrawContext *, const Rect &)
{
}

// 0x49f8a0, 0x49f870 (deleting)
// An empty destructor the deleting one calls out of line (lever
// ec the reverse; 0.977 and 0.609 as the compiler's).
ui::NullDrawable::~NullDrawable()
{
}
