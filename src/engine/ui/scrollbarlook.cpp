// scrollbarlook.cpp: the look of a scroll bar (ScrollBarLook, looks.h).
//
// Original path: not known; engine/ui/scrollbarlook.cpp is provisional,
// after the class. The unit runs from 0x4713e0 to 0x4717a0: the constructor,
// then the two members by their names (SetBackgrounds sorts in front of
// SetBorders). In front of it the destructors in engine/ui/dropdownlook.cpp
// end that file's order of the decorated names; behind it lies
// FlagCommandLineHandler's deleting destructor (0x4717a0), which no name
// here can sort behind. The destructor is the compiler's, kept out of line
// in dropdownlook.cpp (0x4712b0).
//
// SetBorders differs only where the original's ref_ptr reads the other
// pointer's object a second time when it copies it (buttonlook.cpp says
// more).

#include "engine/ui/looks.h"

#include <array>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/render/shape.h"
#include "engine/ui/border.h"
#include "engine/ui/drawable.h"
#include "engine/ui/shapeimagedrawable.h"

// 0x4713e0
ScrollBarLook::ScrollBarLook() : m_background(ui::g_nullDrawable), m_border(ui::g_nullBorder)
{
}

// 0x471470
void ScrollBarLook::SetBackgrounds(ref_ptr<TShape> shape, int backgroundFrame, int frame1, int frame2, int frame3)
{
    m_background = new ui::ShapeImageDrawable(shape, backgroundFrame, ui::ImagePlacement{0, 0, 0});
    m_upArrowLook.SetBackground(new ui::ShapeImageDrawable(shape, frame1, ui::ImagePlacement{0, 1, 1}));
    m_downArrowLook.SetBackground(new ui::ShapeImageDrawable(shape, frame2, ui::ImagePlacement{0, 1, 1}));
    m_thumbLook.SetBackground(new ui::ShapeImageDrawable(shape, frame3, ui::ImagePlacement{0, 1, 1}));
}

// 0x4716d0
void ScrollBarLook::SetBorders(int thick, const std::array<ui::Color, 6> &colors)
{
    std::array<ref_ptr<ui::Border>, 4> borders = FUN_00470b00(thick, colors, 1, 2);
    m_upArrowLook.SetBorders(borders);
    m_downArrowLook.SetBorders(borders);
    m_thumbLook.SetBorders(borders);
    m_border = borders[0];
}
