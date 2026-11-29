// buttondrawablecontrolpanel.cpp: a button drawn with pictures
// (buttondrawablecontrolpanel.h).
//
// Original path: not known (provisional, after the class). The unit runs from
// 0x477460 to 0x477930, between ButtonControlPanel's file and ButtonPanel's
// (whose constructor is at 0x477930): the constructor, the destructor of the
// array of the states' pictures (0x4776d0, std::array's, which the compiler
// keeps out of line for the constructor's unwinding), the deleting destructor
// and draw_state, in the order of their decorated names.
//
// In the unit but not written here, as the compiler writes it: 0x4776d0
// (std::array<ref_ptr<ui::Drawable>, 3>'s destructor). The deleting
// destructor 0x477720, which expands the class's implicit destructor, is
// claimed.

#include "engine/ui/buttondrawablecontrolpanel.h"

#include <stddef.h>

#include <functional>
#include <utility>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/ui/drawable.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/panel.h"
#include "engine/ui/standardcursors.h"
#include "keptoutofline.h"

// Defined here.

// 0x477460
// Over a button the mouse is the hand (cursor 3).
ButtonDrawableControlPanel::ButtonDrawableControlPanel(Panel *parent, ui::Rect rect, int type,
                                                       std::function<void()> action, const ref_ptr<ui::Drawable> &image,
                                                       const ref_ptr<ui::Drawable> &up,
                                                       const ref_ptr<ui::Drawable> &down,
                                                       const ref_ptr<ui::Drawable> &over,
                                                       const ref_ptr<SoundTrigger> &sound)
    : ButtonControlPanel(parent, type, rect, std::move(action), sound),
      m_image(),
      m_stateImages(),
      unk_0x188(type),
      m_outline(0, 0, 0, 0)
{
    m_image = image;
    m_stateImages[UP] = up;
    m_stateImages[DOWN] = down;
    m_stateImages[OVER] = over;
    m_cursor = StandardCursors::Get()->GetCursor(3).pointer;
}

// 0x477720 (deleting)
// The compiler's destructor (implicit), expanded in the deleting one.
KEPT_OUT_OF_LINE_CALLED(ButtonDrawableControlPanel::~ButtonDrawableControlPanel);

// 0x4777c0
// The picture of the state is drawn without a check that there is one.
void ButtonDrawableControlPanel::draw_state(int state)
{
    ui::DrawContext context(m_renderArea);
    ref_ptr<ui::Drawable> drawable = m_image;
    if (drawable.pointer != NULL)
        drawable.pointer->Draw(&context, get_rect());
    drawable = m_stateImages[state];
    drawable.pointer->Draw(&context, get_rect());
    if (m_outline.width > 0)
        context.DrawFilledRect(m_outline, ui::Color(g_uiColors[ColorPreset::Black25]));
}
