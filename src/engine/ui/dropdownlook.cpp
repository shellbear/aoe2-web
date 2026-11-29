// dropdownlook.cpp: the look of a drop-down list (DropDownLook, looks.h).
//
// Original path: not known; engine/ui/dropdownlook.cpp is provisional, after
// the class. The unit runs from 0x471070 to 0x4713e0: the constructor, then
// the destructors of the looks it holds, which the compiler writes and
// keeps out of line here, the first file that needs them (to unwind the
// constructor): the button's (ButtonLook, 0x471190), the text panel's
// (TextPanelLook, 0x471210) and the scroll bar's (ScrollBarLook, 0x4712b0), in
// the order of their decorated names. In front of it the members of the
// text panel's look end engine/ui/textlook.cpp; behind it the constructor
// of the scroll bar's look (0x4713e0, engine/ui/scrollbarlook.cpp) starts
// the order again after those destructors. The class's own destructor and
// assignment are the compiler's, kept out of line in
// engine/ui/dropdownpanel.cpp (0x47b030, 0x47b1e0).
//
// Those three destructors (0x471190, 0x471210, 0x4712b0) are the
// compiler's; they are claimed at the end with
// KEPT_OUT_OF_LINE_CALLED.
//
// The original makes each of the three styles of the texts in a temporary
// of its own and copies it into place; here (as in TextPanel's constructor,
// engine/ui/textpanel.cpp) the three are made as one array and copied
// together, the one difference left (same 0.93).

#include "engine/ui/looks.h"

#include "engine/core/refcounted.h"
#include "engine/ui/drawable.h"
#include "engine/ui/textstyle.h"
#include "keptoutofline.h"

// 0x471070
DropDownLook::DropDownLook()
    : m_textStyles({{ui::TextStyle(), ui::TextStyle(), ui::TextStyle()}}), m_chosenLineBackground(ui::g_nullDrawable)
{
}

// 0x471190
// ButtonLook's destructor (the compiler's), kept out of line here.
KEPT_OUT_OF_LINE_CALLED(ButtonLook::~ButtonLook);

// 0x471210
// TextPanelLook's destructor, likewise.
KEPT_OUT_OF_LINE_CALLED(TextPanelLook::~TextPanelLook);

// 0x4712b0
// ScrollBarLook's destructor, likewise.
KEPT_OUT_OF_LINE_CALLED(ScrollBarLook::~ScrollBarLook);
