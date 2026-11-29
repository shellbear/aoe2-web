// textlook.cpp: the borders and the backgrounds of a text panel in its two
// states (TextPanelLook, looks.h).
//
// Original path: not known; engine/ui/textlook.cpp is provisional, after
// the class. The unit runs from 0x470e10 to 0x471070: the constructor, then
// the members in the executable's order (their names do not sort so). Before
// it, the members of the button's look end engine/ui/buttonlook.cpp; behind
// it, the constructor of the drop-down list's look (0x471070,
// engine/ui/dropdownlook.cpp) starts the order of the decorated names
// again. The destructor is the compiler's, kept out of line in
// dropdownlook.cpp (0x471210).

#include "engine/ui/looks.h"

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/ui/border.h"
#include "engine/ui/drawable.h"

// 0x470e10
TextPanelLook::TextPanelLook()
    : m_enabledBorder(ui::g_nullBorder), m_disabledBorder(ui::g_nullBorder), m_disabledBackground(ui::g_nullDrawable), m_enabledBackground(ui::g_nullDrawable)
{
}

// 0x470ea0
void TextPanelLook::DrawBackground(int disabled, ui::DrawContext *context, const ui::Rect &area)
{
    GetBackground(disabled)->Draw(context, area);
}

// 0x470ec0
void TextPanelLook::DrawBorder(int disabled, ui::DrawContext *context, const ui::Rect &area)
{
    GetBorder(disabled)->Draw(context, area);
}

// 0x470ee0
ui::Drawable *TextPanelLook::GetBackground(int disabled)
{
    return (disabled == 0 ? m_enabledBackground : m_disabledBackground).pointer;
}

// 0x470f00
ui::Border *TextPanelLook::GetBorder(int disabled)
{
    return (disabled == 0 ? m_enabledBorder : m_disabledBorder).pointer;
}

// 0x470f20
void TextPanelLook::SetBackground(ui::Drawable *background)
{
    m_enabledBackground = background;
    m_disabledBackground = background;
}

// 0x470f70
void TextPanelLook::SetStateBackground(ui::Drawable *background, int disabled)
{
    if (disabled == 0)
        m_enabledBackground = background;
    else
        m_disabledBackground = background;
}

// 0x470fd0
void TextPanelLook::SetBorder(ui::Border *border)
{
    m_enabledBorder = border;
    m_disabledBorder = border;
}

// 0x471020
void TextPanelLook::SetStateBorder(ui::Border *border, int disabled)
{
    if (disabled == 0)
        m_enabledBorder = border;
    else
        m_disabledBorder = border;
}
