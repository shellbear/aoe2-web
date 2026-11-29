// labelpanel.h: a label of the interface (LabelPanel, by RTTI): a control
// that draws a text in a style (labelstyle.h): its text (a key or a number
// of the string tables, or the text itself), its font, its text style and
// its alignment, in its rectangle, on one line or wrapped.
//
// Original path: not known; engine/ui/labelpanel.h is provisional, after the
// class. Its functions lie in engine/ui/labelpanel.cpp, among the
// reflection's instances for LabelStyle. Partly reconstructed: the
// construction and the drawing.

#pragma once

#include <stddef.h>

#include "engine/ui/controlpanel.h"
#include "engine/ui/labelstyle.h"
#include "engine/ui/panel.h"

class LabelPanel : public ControlPanel {
public:
    // A label at the style's rectangle in its parent. The destructor is the
    // compiler's.
    LabelPanel(Panel *parent, const LabelStyle &style);                         // 0x47e5b0

    void draw() override;                                                       // slot 15, 0x47ef90

    // The flags of Windows' DrawText the label draws with: its alignment,
    // and a wrapped text (DT_WORDBREAK) or one line (DT_SINGLELINE).
    unsigned int getDrawFlags();                                                // 0x47f8e0

    LabelStyle m_style;                             // +0x140
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(LabelPanel, m_style) == 0x140, "");
static_assert(sizeof(LabelPanel) == 0x18c, "");
#endif
