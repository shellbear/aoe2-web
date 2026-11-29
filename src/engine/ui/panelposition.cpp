// panelposition.cpp: where a panel is placed (panelposition.h).
//
// Original path: not known (provisional). The unit runs from 0x4855e0 to
// 0x485aa6, between Panel's file (whose last function is its window
// procedure, 0x485040) and the panel system's (0x485ab0): its constructors
// cannot lie in Panel's file, where they would sort in front of Panel's
// destructor.

#include "engine/ui/panelposition.h"

#include <stddef.h>

#include "engine/ui/panel.h"

// 0x4855e0
PanelPosition::PanelPosition(const ui::Rect &rect)
    : PanelPosition(FIXED, rect.x, rect.y, 0, 0, rect.width, rect.width, rect.height, rect.height, NULL, NULL, NULL,
                    NULL)
{
}

// 0x485650
PanelPosition::PanelPosition(int mode, int left, int top, int right, int bottom, int minWidth, int maxWidth,
                             int minHeight, int maxHeight, Panel *leftPanel, Panel *topPanel, Panel *rightPanel,
                             Panel *bottomPanel)
    : m_mode(mode),
      m_top(top),
      m_left(left),
      m_right(right),
      m_bottom(bottom),
      m_minWidth(minWidth),
      m_maxWidth(maxWidth),
      m_minHeight(minHeight),
      m_maxHeight(maxHeight),
      m_leftPanel(leftPanel),
      m_topPanel(topPanel),
      m_rightPanel(rightPanel),
      m_bottomPanel(bottomPanel)
{
}

// 0x485770
PanelPosition::PanelPosition(Centred, const ui::Position &size)
    : PanelPosition(CENTRED, 0, 0, 0, 0, size.x, size.x, size.y, size.y, NULL, NULL, NULL, NULL)
{
}

// 0x4857e0
PanelPosition::PanelPosition() : PanelPosition(ui::Rect())
{
}

// A rectangle copied member by member, as the executable expands it here.
static __forceinline void copyRect(ui::Rect *to, const ui::Rect &from)
{
    to->x = from.x;
    to->y = from.y;
    to->width = from.width;
    to->height = from.height;
}

// The rectangle of a size at the origin, read from the size the call returns
// (a temporary: a named copy gave the function a stack cookie the executable
// has not).
static __forceinline ui::Rect rectOfSize(const ui::Position &size)
{
    return ui::Rect(0, 0, size.x, size.y);
}

// 0x485840
// Same 0.87 (the kept rectangle copied member by member
// and the area's size read from the call's temporary, which takes away a
// stack cookie the executable has not): the tests, the sums and the stores
// in order; the executable builds the parent's and the fixed rectangles in
// temporaries copied whole into their locals. Screens' glue: layout only
// (two attempts).
void PanelPosition::getRect(ui::Rect *rect, const Panel *panel) const
{
    if (m_mode == KEEP) {
        copyRect(rect, panel->m_rect);
        return;
    }
    ui::Rect parent = ui::Rect();
    if (panel->m_parent != NULL)
        parent = panel->m_parent->m_rect;
    else
        parent = rectOfSize(panel->get_area_size());
    int x;
    int y;
    int width;
    int height;
    if (m_mode == FIXED) {
        x = m_left + parent.x;
        y = m_top + parent.y;
        width = m_minWidth;
        height = m_minHeight;
    }
    else {
        Panel *side;
        if (m_leftPanel.m_object != NULL && (side = m_leftPanel.get())->m_visible)
            x = side->m_rect.width + m_left + side->m_rect.x;
        else
            x = m_left + parent.x;
        if (m_topPanel.m_object != NULL && (side = m_topPanel.get())->m_visible)
            y = side->m_rect.height + side->m_rect.y + m_top;
        else
            y = m_top + parent.y;
        if (m_rightPanel.m_object != NULL && (side = m_rightPanel.get())->m_visible)
            width = side->m_rect.x - m_right - x;
        else
            width = parent.width - m_right - x + parent.x;
        if (m_bottomPanel.m_object != NULL && (side = m_bottomPanel.get())->m_visible)
            height = side->m_rect.y - m_bottom - y;
        else
            height = parent.height - m_bottom - y + parent.y;
        if (m_minWidth > 0 && width < m_minWidth)
            width = m_minWidth;
        else if (m_maxWidth > 0 && width > m_maxWidth) {
            if (m_mode & KEEP_LEFT)
                width = m_maxWidth;
            else if (m_mode & KEEP_RIGHT) {
                x += width - m_maxWidth;
                width = m_maxWidth;
            }
        }
        if (m_minHeight > 0 && height < m_minHeight)
            height = m_minHeight;
        else if (m_maxHeight > 0 && height > m_maxHeight) {
            if (m_mode & KEEP_TOP)
                height = m_maxHeight;
            else if (m_mode & KEEP_BOTTOM) {
                y += height - m_maxHeight;
                height = m_maxHeight;
            }
        }
        if (m_mode == CENTRED) {
            width = m_maxWidth;
            height = m_maxHeight;
            x = parent.width / 2 - width / 2;
            y = parent.height / 2 - height / 2;
        }
    }
    rect->width = width;
    rect->height = height;
    rect->x = x;
    rect->y = y;
}
