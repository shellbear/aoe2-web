// rectborder.cpp: a border drawn as a rectangle of one colour (rectborder.h).
//
// Original path: not known; engine/ui/rectborder.cpp is provisional. Among
// the drawables' files of engine/ui, which lie in the order of their
// classes' names, it runs from 0x49fec0 to 0x49ff80: the functions of
// ui::Rect (engine/ui/rect.cpp) lie in front, ShapeImageDrawable's file
// behind (its constructor, 0x49ff80). Its functions lie in the order of
// their decorated names: the constructor, Draw and GetInsets. The deleting
// destructor is the compiler's, folded with others (0x4330b0).
//
// Claimed here besides, at the end: three deleting destructors the linker
// folded (identical code) and kept in strings.cpp's span, 0x433080 to
// 0x433110, which strings.cpp cannot claim (the SerializeStream whose
// construction emitted them there was dropped). Each is any
// class's whose destructor only RefCounted's runs, by the size it frees:
// RefCounted's own (8 bytes, no frame), this border's (0x14) and Border's
// (8, with the frame of a destructor that has a base to destroy); Stream,
// ui::Drawable, ui::ImageFactory and others share the last.

#include "engine/ui/rectborder.h"

#include "engine/ui/drawcontext.h"
#include "keptoutofline.h"

// 0x49fec0
ui::RectBorder::RectBorder(const Color &color, int width) : m_color(color), m_width(width)
{
}

// 0x49ff40
void ui::RectBorder::Draw(DrawContext *context, const Rect &area)
{
    context->DrawRect(area, m_color, m_width);
}

// 0x49ff60
ui::Rect ui::RectBorder::GetInsets()
{
    return Rect(m_width, m_width, m_width, m_width);
}

// The folded deleting destructors (above). They sit in the executable
// before this file's code, in strings.cpp's span.

// 0x433080 (deleting)
KEPT_OUT_OF_LINE_CALLED(RefCounted::~RefCounted);

// 0x4330b0 (deleting)
KEPT_OUT_OF_LINE_CALLED(ui::RectBorder::~RectBorder);

// 0x433110 (deleting)
KEPT_OUT_OF_LINE_CALLED(ui::Border::~Border);
