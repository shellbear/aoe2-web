// nullimagedrawable.cpp: the image of a picture that could not be made
// (nullimagedrawable.h).
//
// Original path: not known; engine/ui/nullimagedrawable.cpp is provisional.
// Among the drawables' files of engine/ui, which lie in the order of their
// classes' names, it runs from 0x49f8f0 to 0x49fb20, behind NullDrawable's
// file and in front of PanelBackgroundDrawable's (its constructor,
// 0x49fb20). The deleting destructor (0x49f9a0) is the compiler's; the
// SetPlacement of the class is an empty function the linker folded with
// others (0x43a3d0).

#include "engine/ui/nullimagedrawable.h"

#include "engine/ui/drawcontext.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/textstyle.h"
#include "keptoutofline.h"

// Not reconstructed yet.

// The colour of the square (0xada550, a colour of the interface's
// defaults, uicolor.cpp's statics).
extern ui::Color DAT_00ada550;

// Defined here.

// 0x414e70 (static initialiser 163)
// One with no text (0xadaa00), which nothing reads.
static ref_ptr<ui::ImageDrawable> s_nullImageDrawable(new ui::NullImageDrawable(String()));

// 0x49f8f0
ui::NullImageDrawable::NullImageDrawable(String text) : m_text(static_cast<String &&>(text))
{
}

// 0x49f9a0 (deleting)
// The compiler's destructor, expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(ui::NullImageDrawable::~NullImageDrawable);

// 0x49fa10
void ui::NullImageDrawable::Draw(DrawContext *context, const Rect &area)
{
    context->DrawFilledRect(area, Color(DAT_00ada550));
    TextStyle style;
    context->SetFont(g_fontManager->GetFont(8));
    style.DrawStringInRect(context, m_text.cString(), m_text.Length(), area, DT_CENTER | DT_VCENTER | DT_WORDBREAK);
}

// 0x43a3d0 (folded)
void ui::NullImageDrawable::SetPlacement(const ImagePlacement &)
{
}

// 0x49fb00
ui::Position ui::NullImageDrawable::GetSize() const
{
    return Position(50, 50);
}
