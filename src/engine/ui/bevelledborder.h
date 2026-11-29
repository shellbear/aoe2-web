// bevelledborder.h: a border drawn as a bevel, in six colours.
//
// Original path: not known; engine/ui/bevelledborder.h is provisional. The
// names of the class and its enumeration are from RTTI
// (ui::BevelledBorder, ReflectEnum<ui::BevelledBorder::Type>); the member
// names ColorArray and Type and the names of the types are the ones the
// reflection registers (engine/ui/bevelledborder.cpp). Only what the
// registration uses is declared: the rest of the class is not reconstructed
// yet.

#pragma once

#include <array>

#include "engine/reflect/pending.h"
#include "engine/ui/border.h"

namespace ui {

class BevelledBorder : public Border {
public:
    enum Type {
        In1 = 0,
        In2 = 1,
        In3 = 2,
        Out1 = 3,
        Out2 = 4,
        Out3 = 5,
    };

    // Inline (the reflection's create, 0x499860, expands it): six colours,
    // the first black (the colour constant at 0xada500) and each other a
    // copy of the one before.
    BevelledBorder() : m_type(In1)
    {
        m_colorArray[0] = g_uiColors[ColorPreset::Black];
        for (int i = 1; i < 6; i++)
            m_colorArray[i] = m_colorArray[i - 1];
    }
    // A border of a type in six colours (StyledPanel draws its bevel with
    // one).
    BevelledBorder(Type type, const std::array<Color, 6> &colorArray);    // 0x498fc0

    // Draws the bevel: one, two or three lines a side, the light colours on
    // the top and the left for a bevel In and on the bottom and the right
    // for one Out.
    void Draw(DrawContext *context, const Rect &area) override;           // 0x4990b0
    // The bevels of one, two and three lines: the outermost in colours 5 and
    // 0, the next in 4 and 1, the innermost in 3 and 2 (swapped for In).
    void DrawBevel1(DrawContext *context, const Rect &area, bool in);     // 0x499140
    void DrawBevel2(DrawContext *context, const Rect &area, bool in);     // 0x4991c0
    void DrawBevel3(DrawContext *context, const Rect &area, bool in);     // 0x4992b0
    // The lines of a rectangle's sides: the top in the first colour, the
    // right, bottom and left in the second.
    void DrawEdges(DrawContext *context, const Rect &rect, const Color &first, const Color &second);  // 0x499400
    // 1, 2 or 3 on every side by the type.
    Rect GetInsets() override;                                            // 0x4994d0

    // The accessors the reflection holds (the getters folded with 0x499ce0
    // and 0x499cf0, the setters at 0x49a840 and 0x49a870).
    void setColorArray(const std::array<Color, 6> &value) { m_colorArray = value; }
    std::array<Color, 6> &getColorArray() { return m_colorArray; }
    const std::array<Color, 6> &getColorArray() const { return m_colorArray; }
    void setType(const Type &value) { m_type = value; }
    Type &getType() { return m_type; }
    const Type &getType() const { return m_type; }

    std::array<Color, 6> m_colorArray;  // +0x8, "ColorArray"
    Type m_type;                        // +0x38, "Type"
};

} // namespace ui

// Registers the class and its enumeration with the reflection (0x49a130).
void registerBevelledBorder();

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ui::BevelledBorder, m_colorArray) == 0x8, "");
static_assert(offsetof(ui::BevelledBorder, m_type) == 0x38, "");
static_assert(sizeof(ui::BevelledBorder) == 0x3c, "");
#endif
