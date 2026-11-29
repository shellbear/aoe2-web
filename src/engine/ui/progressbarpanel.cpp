// progressbarpanel.cpp: a panel that shows how far something got
// (progressbarpanel.h).
//
// Original path: not known; see progressbarpanel.h for why engine/ui/ was
// chosen. The file lies at 0x719ab0 to 0x719fc0; the functions are in
// address order.

#include "engine/ui/progressbarpanel.h"

#include <string.h>

#include "engine/ui/drawcontext.h"
#include "engine/ui/panelposition.h"
#include "engine/ui/textstyle.h"
#include "keptoutofline.h"

// Defined here.

// The clamp the setter expands. An unsigned value below its lower bound is
// the bound, one above its upper bound is that one, and anything between is
// itself. Its arguments travel by reference: the caller passes its own
// parameter and two constants.

// 0x719ab0
unsigned int clampPercent(const unsigned int &value, const unsigned int &low, const unsigned int &high)
{
    if (value < low)
        return low;
    if (value > high)
        return high;
    return value;
}

// The executable copies a rectangle here as one 16-byte block (movups), not
// member by member as ui::Rect's copy constructor does.
static __forceinline ui::Rect blockCopy(const ui::Rect &rect)
{
    ui::Rect copy;
    memcpy(&copy, &rect, sizeof copy);
    return copy;
}

// 0x719ad0
// The text's first style: black, on white, with a drop shadow.
// 0.83: the inner rectangle copied as one block (blockCopy);
// the rest is the frame: the executable keeps `this` in two slots of its
// own (-0x14, -0x10) where this build reuses the parameter's.
ProgressBarPanel::ProgressBarPanel(Panel *parent, const ui::Rect &rect, const ui::Color &color,
                                   const ui::Color &second, const ui::Color &third, const ui::Rect &inner)
    : Panel(parent, PanelPosition(rect)), m_progress(0), m_backgroundColor(color), m_borderColor(second),
      m_fillColor(third), m_inner(blockCopy(inner))
{
    m_text = new TextPanel(this, ui::Rect(0, 0, 0, 0));
    m_text.get()->set_alignment(0, 0, 0);
    m_text.get()->m_styles[0] = ui::TextStyle(g_uiColors[ColorPreset::Black], g_uiColors[ColorPreset::White],
                                              ui::TextStyle::DropShadow);
}

// 0x719d40 (deleting)
// The compiler's destructor, left implicit (no declaration in the class):
// the executable has only the deleting one, scored against it. An empty one
// declared, even `inline` here (lever dv), stores the virtual table once
// more (0.98); the implicit one is exact.
KEPT_OUT_OF_LINE_CALLED(ProgressBarPanel::~ProgressBarPanel);

// 0x719dd0
// The inner rectangle's four numbers are margins: x the left, y the right,
// width the top and height the bottom. The bar is drawn unfilled, then its
// filled part, then the two borders.
void ProgressBarPanel::draw()
{
    ui::Rect bar(m_rect.x + m_inner.x, m_rect.y + m_inner.width, m_rect.width - m_inner.y - m_inner.x,
                 m_rect.height - m_inner.height - m_inner.width);
    ui::Rect filled(bar.x, bar.y, (unsigned int)(m_progress * bar.width) / 100, bar.height);
    ui::DrawContext context(m_renderArea);
    context.DrawFilledRect(bar, m_backgroundColor);
    context.DrawFilledRect(filled, m_fillColor);
    context.DrawRect(filled, m_borderColor, 1);
    context.DrawRect(bar, m_borderColor, 1);
}

// 0x719f10
void ProgressBarPanel::set_fill_color(const ui::Color &color)
{
    m_fillColor = color;
}

// 0x719f30
void ProgressBarPanel::set_progress(unsigned int percent)
{
    m_progress = clampPercent(percent, 0u, 100u);
}

// 0x719f70
void ProgressBarPanel::set_rect(const ui::Rect &rect)
{
    Panel::set_rect(rect);
    // Slot 2 (not set_rect, slot 1).
    m_text.get()->set_fixed_position(ui::Rect(0, 0, rect.width, rect.height));
}

// 0x719fc0
void ProgressBarPanel::set_text(String text)
{
    m_text.get()->set_text(text);
}
