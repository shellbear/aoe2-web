// labelstyle.h: the look of a label: its text, frame, text style, font and
// alignment, as the data of a screen gives it.
//
// Original path: not known. The class name is from RTTI
// (ReflectClass<LabelStyle>); the member names are the ones the reflection
// registers (engine/ui/labelpanel.cpp). The registration lies in the file of
// LabelPanel, which uses it; whether LabelStyle had a header of its own is
// not known (engine/ui/labelstyle.h is provisional). Only what the
// registration uses is declared: the rest of the class is not reconstructed
// yet.

#pragma once

#include "engine/reflect/pending.h"
#include "engine/ui/alignment.h"
#include "engine/ui/font.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/textstyle.h"

class LabelStyle {
public:
    // Hands the defaults to the constructor that takes every member
    // (0x47e6b0): no text, the frame 0, 0, 10, 10, the default text style,
    // font 9 of the font manager, text left and centred, on one line. Inline
    // (0x47ee40 expands it).
    LabelStyle()
        : LabelStyle(LocalizedString(), ui::Rect(0, 0, 10, 10), ui::TextStyle(), g_fontManager->GetFont(9),
                     ui::Alignment::Horizontal::Left, ui::Alignment::Vertical::Center, false)
    {
    }
    // Every member (0x47e6b0; SlideShow's constructor calls it): not
    // reconstructed yet.
    LabelStyle(LocalizedString textKey, ui::Rect rect, ui::TextStyle textStyle, ref_ptr<const ui::Font> font,
               ui::Alignment::Horizontal horizontalAlignment, ui::Alignment::Vertical verticalAlignment,
               bool multiline);

    // The accessors the reflection holds (the getters folded with other code
    // of the same bytes, the setters at 0x480a90, 0x480a70, 0x480ab0,
    // 0x480a20, 0x480a50, 0x480ad0 and 0x480a60).
    void setTextKey(const LocalizedString &value) { m_textKey = value; }
    LocalizedString &getTextKey() { return m_textKey; }
    const LocalizedString &getTextKey() const { return m_textKey; }
    void setRect(const ui::Rect &value) { m_rect = value; }
    ui::Rect &getRect() { return m_rect; }
    const ui::Rect &getRect() const { return m_rect; }
    void setTextStyle(const ui::TextStyle &value) { m_textStyle = value; }
    ui::TextStyle &getTextStyle() { return m_textStyle; }
    const ui::TextStyle &getTextStyle() const { return m_textStyle; }
    void setFont(const ref_ptr<const ui::Font> &value) { m_font = value; }
    ref_ptr<const ui::Font> &getFont() { return m_font; }
    const ref_ptr<const ui::Font> &getFont() const { return m_font; }
    void setHorizontalAlignment(const ui::Alignment::Horizontal &value) { m_horizontalAlignment = value; }
    ui::Alignment::Horizontal &getHorizontalAlignment() { return m_horizontalAlignment; }
    const ui::Alignment::Horizontal &getHorizontalAlignment() const { return m_horizontalAlignment; }
    void setVerticalAlignment(const ui::Alignment::Vertical &value) { m_verticalAlignment = value; }
    ui::Alignment::Vertical &getVerticalAlignment() { return m_verticalAlignment; }
    const ui::Alignment::Vertical &getVerticalAlignment() const { return m_verticalAlignment; }
    void setMultiline(const bool &value) { m_multiline = value; }
    bool &getMultiline() { return m_multiline; }
    const bool &getMultiline() const { return m_multiline; }

    LocalizedString m_textKey;                      // +0x0, "TextKey"
    ui::Rect m_rect;                                // +0x14, "Rect"
    ui::TextStyle m_textStyle;                      // +0x24, "TextStyle"
    ref_ptr<const ui::Font> m_font;                 // +0x3c, "Font"
    ui::Alignment::Horizontal m_horizontalAlignment; // +0x40, "HorizontalAlignment"
    ui::Alignment::Vertical m_verticalAlignment;    // +0x44, "VerticalAlignment"
    bool m_multiline;                               // +0x48, "Multiline"
};

// Registers the class with the reflection (0x4804b0).
void registerLabelStyle();

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(LabelStyle, m_rect) == 0x14, "");
static_assert(offsetof(LabelStyle, m_textStyle) == 0x24, "");
static_assert(offsetof(LabelStyle, m_font) == 0x3c, "");
static_assert(offsetof(LabelStyle, m_horizontalAlignment) == 0x40, "");
static_assert(offsetof(LabelStyle, m_verticalAlignment) == 0x44, "");
static_assert(offsetof(LabelStyle, m_multiline) == 0x48, "");
static_assert(sizeof(LabelStyle) == 0x4c, "");
#endif
