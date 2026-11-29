// panelposition.h: where a panel is placed: at a fixed place in its
// parent, centred in it, or held between the borders of its parent and of
// other panels, with a minimum and a maximum size. A panel works its area
// out from it whenever it or its parent changes (Panel::set_positioning,
// engine/ui/panel.h).
//
// Original path: not known; engine/ui/panelposition.h is provisional, and so
// is every name here (the original TPanel of Age of Empires took the same
// numbers as the arguments of its set_positioning: a mode, the four borders,
// the minimum and maximum width and height, and the panels on the four
// sides). The functions that are not inline lie in their own file,
// engine/ui/panelposition.cpp, between Panel's file and the panel system's;
// the compiler kept copies of the inline ones elsewhere: the assignment in
// Panel's file (0x4830e0), the destructor in ButtonPanel's (0x478010).

#pragma once

#include <stddef.h>

#include "engine/core/handleobject.h"
#include "engine/reflect/pending.h"

class Panel;

// 0x54 bytes.
class PanelPosition {
public:
    // How the area is worked out (m_mode). Any other mode places the panel
    // between its borders. The flags say what a panel wider or taller than
    // its maximum does: stay where its left or top border puts it, or move
    // to keep its right or bottom border.
    enum Mode {
        FIXED = 0,                      // at m_left, m_top, of the minimum size
        CENTRED = 2,                    // centred, of the maximum size
        KEEP = 0xff000000,              // where it is
        KEEP_LEFT = 0x10,
        KEEP_RIGHT = 0x20,
        KEEP_TOP = 0x40,
        KEEP_BOTTOM = 0x80,
    };
    // What the constructor of a centred place takes first.
    struct Centred {
    };

    // At a fixed place: the rectangle's corner, in the parent, and its size.
    PanelPosition(const ui::Rect &rect);                                        // 0x4855e0
    PanelPosition(int mode, int left, int top, int right, int bottom, int minWidth, int maxWidth, int minHeight,
                  int maxHeight, Panel *leftPanel, Panel *topPanel, Panel *rightPanel, Panel *bottomPanel); // 0x485650
    // Centred, of a size.
    PanelPosition(Centred, const ui::Position &size);                           // 0x485770
    // At 0, 0, of no size.
    PanelPosition();                                                            // 0x4857e0

    // The area of `panel` placed this way: in its parent, or in the area of
    // the screen for a panel without a parent.
    void getRect(ui::Rect *rect, const Panel *panel) const;                     // 0x485840

    int m_mode;                     // +0x0, a Mode
    int m_top;                      // +0x4, the borders
    int m_left;                     // +0x8
    int m_right;                    // +0xc
    int m_bottom;                   // +0x10
    int m_minWidth;                 // +0x14, 0 or less for none
    int m_maxWidth;                 // +0x18
    int m_minHeight;                // +0x1c
    int m_maxHeight;                // +0x20
    // The panels whose sides the borders are measured from instead of the
    // parent's, while they are active.
    Handle<Panel> m_leftPanel;      // +0x24
    Handle<Panel> m_topPanel;       // +0x30
    Handle<Panel> m_rightPanel;     // +0x3c
    Handle<Panel> m_bottomPanel;    // +0x48
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(PanelPosition, m_maxHeight) == 0x20, "");
static_assert(offsetof(PanelPosition, m_leftPanel) == 0x24, "");
static_assert(offsetof(PanelPosition, m_bottomPanel) == 0x48, "");
static_assert(sizeof(PanelPosition) == 0x54, "");
#endif
