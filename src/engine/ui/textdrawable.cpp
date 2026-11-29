// textdrawable.cpp: the texts of the interface (textdrawable.h): the text
// drawable, and the drawing and measuring of a text with GDI in a drawing
// context.
//
// Original path: not known (provisional, after the class). The unit runs from
// 0x4a0450 to 0x4a096e. In front of it lies the file of the drawable of one
// colour (ui::SolidColorDrawable, 0x4a0350 to 0x4a0430), whose Draw cannot
// sort before a constructor; behind it the instances of
// ui::TextStyle::DrawStyled (0x4a0970) start engine/ui/textstyle.cpp. Its
// functions lie in the order of their decorated names: TextDrawable's
// constructor, its deleting destructor and Draw, then the free functions of
// the namespace, each UTF-8 one ("PBD") in front of its wide one ("PB_W").
// Whether the text drawable and the free functions were one file or two is
// not settled: their order fits both.
//
// The UTF-8 functions convert the text into a std::wstring and pass it on to
// the wide ones (the UTF-8 measure repeats the wide one's code instead); the
// wide ones take the context's device context (DrawContext::GetHDC) and call
// GDI. TextDrawable's deleting destructor (0x4a0540) is the compiler's.

#include "engine/ui/textdrawable.h"

#include <stddef.h>

#include <string>

#include <windows.h>

#include "engine/core/refcounted.h"
#include "engine/localization/common/utf8conversion.h"
#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"
#include "engine/ui/alignment.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/font.h"
#include "engine/ui/textstyle.h"
#include "keptoutofline.h"

// 0x4a0450
ui::TextDrawable::TextDrawable(TextStyle style, ref_ptr<const Font> font, String text, unsigned int flags)
    : m_style(style), m_font(font), m_text(std::move(text)), m_flags(flags)
{
}

// 0x4a0540 (deleting)
// The defaulted destructor (textdrawable.h), expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(ui::TextDrawable::~TextDrawable);

// 0x4a05c0
void ui::TextDrawable::Draw(DrawContext *context, const Rect &area)
{
    context->SetFont(m_font);
    m_style.DrawStringInRect(context, m_text.cString(), m_text.Length(), Rect(area), m_flags);
}

// 0x4a0610
void ui::DrawString(DrawContext *context, const char *text, unsigned int length, const Position &position)
{
    std::wstring wide;
    Utf8ToWide(text, length, &wide);
    DrawString(context, wide.c_str(), wide.size(), position);
}

// 0x4a06c0
void ui::DrawString(DrawContext *context, const wchar_t *text, unsigned int length, const Position &position)
{
    TextOutW(context->GetHDC(), position.x, position.y, text, length);
}

// 0x4a06f0
void ui::DrawStringInRect(DrawContext *context, const char *text, unsigned int length, const Rect &rect,
                          unsigned int flags)
{
    std::wstring wide;
    Utf8ToWide(text, length, &wide);
    DrawStringInRect(context, wide.c_str(), wide.size(), rect, flags);
}

// 0x4a07a0
void ui::DrawStringInRect(DrawContext *context, const wchar_t *text, unsigned int length, const Rect &rect,
                          unsigned int flags)
{
    RECT bounds;
    SetRect(&bounds, rect.x, rect.y, rect.x + rect.width, rect.y + rect.height);
    DrawTextW(context->GetHDC(), text, length, &bounds, flags);
}

// 0x4a0800
void ui::MeasureString(DrawContext *context, const char *text, unsigned int length, Position *size)
{
    std::wstring wide;
    Utf8ToWide(text, length, &wide);
    SIZE extent;
    GetTextExtentPoint32W(context->GetHDC(), wide.c_str(), wide.size(), &extent);
    size->x = extent.cx;
    size->y = extent.cy;
}

// 0x4a08c0
void ui::MeasureString(DrawContext *context, const wchar_t *text, unsigned int length, Position *size)
{
    SIZE extent;
    GetTextExtentPoint32W(context->GetHDC(), text, length, &extent);
    size->x = extent.cx;
    size->y = extent.cy;
}

// 0x4a0910
unsigned int ui::ToTextFormat(Alignment::Horizontal horizontal)
{
    if (horizontal == Alignment::Horizontal::Left)
        return DT_LEFT;
    return horizontal == Alignment::Horizontal::Center ? DT_CENTER : DT_RIGHT;
}

// 0x4a0930
unsigned int ui::ToTextFormat(Alignment::Vertical vertical)
{
    if (vertical == Alignment::Vertical::Top)
        return DT_TOP;
    return vertical == Alignment::Vertical::Center ? DT_VCENTER : DT_BOTTOM;
}

// 0x4a0950
unsigned int ui::ToTextFormatFlags(Alignment::Horizontal horizontal, Alignment::Vertical vertical)
{
    return ToTextFormat(horizontal) | ToTextFormat(vertical);
}
