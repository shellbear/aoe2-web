// textdrawable.h: the texts of the interface: a text as a drawable, and the
// functions that draw a text with GDI in a drawing context, at a position or
// in a rectangle with the flags of Windows' DrawText, measure it, and turn
// an alignment into those flags.
//
// Original path: not known; engine/ui/textdrawable.h is provisional. The
// class name is from RTTI (ui::TextDrawable); every other name is ours,
// chosen to sort as the compiler emitted the functions (textdrawable.cpp).

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"
#include "engine/ui/alignment.h"
#include "engine/ui/drawable.h"
#include "engine/ui/font.h"
#include "engine/ui/textstyle.h"

namespace ui {

class DrawContext;

// A text drawn in a style and a font in the area it is given, placed there by
// the flags of DrawText (vtable 0x9b3830). 0x34 bytes, a class with a pointer
// member: /sdl zeroes a new one before its constructor.
class TextDrawable : public Drawable {
public:
    TextDrawable(TextStyle style, ref_ptr<const Font> font, String text, unsigned int flags);   // 0x4a0450
    // Slot 1, the deleting destructor, is 0x4a0540.
    virtual ~TextDrawable() = default;

    void Draw(DrawContext *context, const Rect &area) override;                               // slot 2, 0x4a05c0

    TextStyle m_style;              // +0x8
    ref_ptr<const Font> m_font;     // +0x20
    String m_text;                  // +0x24
    unsigned int m_flags;           // +0x30, DrawText's
};

// Draws a text of a length (UTF-8, or wide) with the top left corner of its
// first character at a position of the context, in the context's font and
// text colour (TextOutW).
void DrawString(DrawContext *context, const char *text, unsigned int length, const Position &position);     // 0x4a0610
void DrawString(DrawContext *context, const wchar_t *text, unsigned int length, const Position &position);  // 0x4a06c0
// Draws a text of a length in a rectangle of the context, placed by the flags
// of DrawText.
void DrawStringInRect(DrawContext *context, const char *text, unsigned int length, const Rect &rect,
                      unsigned int flags);                                                                    // 0x4a06f0
void DrawStringInRect(DrawContext *context, const wchar_t *text, unsigned int length, const Rect &rect,
                      unsigned int flags);                                                                    // 0x4a07a0
// The width and height a text of a length takes in the context's font.
void MeasureString(DrawContext *context, const char *text, unsigned int length, Position *size);            // 0x4a0800
void MeasureString(DrawContext *context, const wchar_t *text, unsigned int length, Position *size);         // 0x4a08c0
// The flags of DrawText for an alignment: DT_LEFT, DT_CENTER or DT_RIGHT;
// DT_TOP, DT_VCENTER or DT_BOTTOM; and both together.
unsigned int ToTextFormat(Alignment::Horizontal horizontal);                                                // 0x4a0910
unsigned int ToTextFormat(Alignment::Vertical vertical);                                                    // 0x4a0930
unsigned int ToTextFormatFlags(Alignment::Horizontal horizontal, Alignment::Vertical vertical);             // 0x4a0950

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TextDrawable, m_style) == 0x8, "");
static_assert(offsetof(TextDrawable, m_font) == 0x20, "");
static_assert(offsetof(TextDrawable, m_text) == 0x24, "");
static_assert(offsetof(TextDrawable, m_flags) == 0x30, "");
static_assert(sizeof(TextDrawable) == 0x34, "");
#endif

} // namespace ui
