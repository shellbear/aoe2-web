// buttonlook.cpp: the look of a button (ButtonLook, looks.h) and the sets
// of four borders a button is given.
//
// Original path: not known; engine/ui/buttonlook.cpp is provisional, after
// the class. The unit runs from 0x470830 to 0x470e10: TimeSystem's file
// (engine/core/timesystem.cpp) lies in front, and behind it the constructor
// of a text panel's look (0x470e10, engine/ui/textlook.cpp) starts the order
// of the decorated names again after the members here. In that order: the
// constructor, the destructors the compiler writes
// (std::array<ref_ptr<ui::Border>, 4>'s, 0x4708b0, which the two functions
// that return one unwind with; std::array<ButtonStateLook, 4>'s, 0x470900, and
// the pair's, 0x470950, which the constructor unwinds with), the pair's
// default constructor closure (0x4709c0, `??_F`), then the free functions
// and the members, in the executable's order (the names given them since
// do not sort that way).
//
// In the unit but not written here, as the compiler writes them (the same
// bytes as the compiler's here): 0x4708b0 and 0x470900; 0x470950 and
// 0x4709c0 (the default constructor closure) are claimed below.
//
// Two differences come from engine/core/refcounted.h. The original's
// ref_ptr reads the other pointer's object twice when it copies it, before
// counting it and again after letting go of the old one (SetBorders, and
// the compiler's assignment of the look, 0x47b130), where ours reads it
// once: written so, SetBorders is the same bytes. And the pointer that
// holds a drawable in SetBackground and SetStateBackground is a temporary in the
// original (it is not zeroed first, as /sdl zeroes a named one); here it is
// named, as a temporary assigned would take ref_ptr's move assignment.

#include "engine/ui/looks.h"

#include <stddef.h>

#include <array>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/ui/bevelledborder.h"
#include "engine/ui/border.h"
#include "engine/ui/drawable.h"
#include "engine/ui/rectborder.h"
#include "keptoutofline.h"

// Defined here.

// 0x470830
ButtonLook::ButtonLook() : m_disabledOverlay(ui::g_nullDrawable)
{
}

// 0x470950
// ButtonLook::ButtonStateLook's destructor (the compiler's), kept out of line
// here.
KEPT_OUT_OF_LINE_CALLED(ButtonLook::ButtonStateLook::~ButtonStateLook);

// 0x4709c0 (default constructor closure)
// The compiler's closure that makes a way with the default arguments (the
// null drawable and border) for the constructor's array of four.
KEPT_OUT_OF_LINE_CALLED(ButtonLook::ButtonStateLook::ButtonStateLook);

// 0x470a30
std::array<ref_ptr<ui::Border>, 4> FUN_00470a30()
{
    std::array<ref_ptr<ui::Border>, 4> borders;
    borders.fill(ui::g_nullBorder.pointer);
    return borders;
}

// 0x470b00
std::array<ref_ptr<ui::Border>, 4> FUN_00470b00(int thick, const std::array<ui::Color, 6> &colors, int colorIndex,
                                                int width)
{
    std::array<ref_ptr<ui::Border>, 4> borders;
    ui::BevelledBorder::Type type = thick ? ui::BevelledBorder::Out3 : ui::BevelledBorder::Out2;
    borders[0] = new ui::BevelledBorder(type, colors);
    type = thick ? ui::BevelledBorder::In3 : ui::BevelledBorder::In2;
    borders[1] = new ui::BevelledBorder(type, colors);
    borders[2] = new ui::RectBorder(colors[colorIndex], width);
    borders[3] = new ui::RectBorder(colors[colorIndex], width);
    return borders;
}

// 0x470cb0
// Each way is given the drawable through a pointer of its own that holds it
// and lets go of it again.
void ButtonLook::SetBackground(ui::Drawable *background)
{
    for (int i = 0; i < 4; i++) {
        ref_ptr<ui::Drawable> held = background;
        m_stateLooks[i].m_background = held;
    }
}

// 0x470d40
void ButtonLook::SetStateBackground(int index, ui::Drawable *background)
{
    ref_ptr<ui::Drawable> held = background;
    m_stateLooks[index].m_background = held;
}

// 0x470dd0
void ButtonLook::SetBorders(const std::array<ref_ptr<ui::Border>, 4> &borders)
{
    for (size_t i = 0; i < borders.size(); i++)
        m_stateLooks[i].m_border = borders[i];
}
