// textstyle.h: how a text is drawn: its colours and its style.
//
// Original path: not known; engine/ui/textstyle.h is provisional. The names
// of the class and its enumeration are from RTTI (ReflectClass<ui::TextStyle>,
// ReflectEnum<ui::TextStyle::Style>); the member names ForgroundColor (sic),
// BackgroundColor and Style and the names of the styles are the ones the
// reflection registers (engine/ui/textstyle.cpp). Only what the registration
// uses is declared: the rest of the class is not reconstructed yet.

#pragma once

#include "engine/reflect/pending.h"

namespace ui {

// The drawing context of the interface (engine/ui/drawcontext.h).
class DrawContext;

class TextStyle {
public:
    enum Style {
        Normal = 0,
        InverseDropShadow = 1,
        DropShadow = 2,
        Outlined = 3,
    };

    // Inline (0x4a1800 and StyledPanel's and TextPanel's constructors expand
    // it): the foreground colour is the colour constant at 0xada508, the
    // background one that at 0xada500, the style DropShadow and unk_0x14
    // true.
    TextStyle()
        : m_forgroundColor(g_uiColors[ColorPreset::White]), m_backgroundColor(g_uiColors[ColorPreset::Black]), m_style(DropShadow), unk_0x14(true)
    {
    }
    // Two colours and a style (StyledPanel's styles for its texts).
    TextStyle(const Color &forgroundColor, const Color &backgroundColor, Style style)
        : m_forgroundColor(forgroundColor), m_backgroundColor(backgroundColor), m_style(style), unk_0x14(true)
    {
    }

    // Draws a text in the style: the drawing it is given, made at an offset
    // (Position), in the foreground colour, with a shadow or an outline in
    // the background colour as the style asks. Its instances lie in
    // textstyle.cpp (0x4a0970, 0x4a0b20, 0x4a0c80).
    template <class Draw>
    void DrawStyled(DrawContext *context, const Draw &draw);
    // Draws a text of a length (UTF-8, or wide) with its top left corner at
    // a position of the context.
    void DrawString(DrawContext *context, const char *text, unsigned int length, const Position &position);     // 0x4a15f0
    void DrawString(DrawContext *context, const wchar_t *text, unsigned int length, const Position &position);  // 0x4a16b0
    // Draws a text of a length (UTF-8) in a rectangle of the context, placed
    // by the flags of Windows' DrawText. An outlined text drawn while the
    // game is in mode 1 or 3 gets its rectangle outlined once.
    void DrawStringInRect(DrawContext *context, const char *text, unsigned int length, const Rect &rect,
                        unsigned int flags);                                                                  // 0x4a16f0

    // The accessors the reflection holds (the getters folded with 0x436a60,
    // 0x499ce0 and 0x4a1a00, the setters at 0x4a2260, 0x4a2240 and 0x4a2280).
    void setForgroundColor(const Color &value) { m_forgroundColor = value; }
    Color &getForgroundColor() { return m_forgroundColor; }
    const Color &getForgroundColor() const { return m_forgroundColor; }
    void setBackgroundColor(const Color &value) { m_backgroundColor = value; }
    Color &getBackgroundColor() { return m_backgroundColor; }
    const Color &getBackgroundColor() const { return m_backgroundColor; }
    void setStyle(const Style &value) { m_style = value; }
    Style &getStyle() { return m_style; }
    const Style &getStyle() const { return m_style; }

    Color m_forgroundColor;     // +0x0, "ForgroundColor"
    Color m_backgroundColor;    // +0x8, "BackgroundColor"
    Style m_style;              // +0x10, "Style"
    bool unk_0x14;              // +0x14, not registered
};

} // namespace ui

// Registers the class and its enumeration with the reflection (0x4a1bc0).
void registerTextStyle();

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ui::TextStyle, m_forgroundColor) == 0x0, "");
static_assert(offsetof(ui::TextStyle, m_backgroundColor) == 0x8, "");
static_assert(offsetof(ui::TextStyle, m_style) == 0x10, "");
static_assert(sizeof(ui::TextStyle) == 0x18, "");
#endif
