// buttondrawablecontrolpanel.h: a button drawn with pictures
// (ButtonDrawableControlPanel, by RTTI): an image under everything, then the
// picture of its state (up, down, or with the mouse over it), and an outline
// when it has one. The main menu's buttons are these.
//
// Original path: not known; engine/ui/buttondrawablecontrolpanel.h is
// provisional, after the class. Its functions lie in their own file,
// engine/ui/buttondrawablecontrolpanel.cpp (0x477460 to 0x477930), between
// ButtonControlPanel's file and ButtonPanel's. The names are ours.

#pragma once

#include <stddef.h>

#include <array>
#include <functional>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/sound/staticsoundtrigger.h"
#include "engine/ui/buttoncontrolpanel.h"
#include "engine/ui/drawable.h"

class ButtonDrawableControlPanel : public ButtonControlPanel {
public:
    // A button at a rectangle in its parent: `image` is drawn under the
    // pictures of the three states (each may be null but the state's). The
    // destructor is the compiler's.
    ButtonDrawableControlPanel(Panel *parent, ui::Rect rect, int type, std::function<void()> action,
                               const ref_ptr<ui::Drawable> &image, const ref_ptr<ui::Drawable> &up,
                               const ref_ptr<ui::Drawable> &down, const ref_ptr<ui::Drawable> &over,
                               const ref_ptr<SoundTrigger> &sound);             // 0x477460

    void draw_state(int state) override;                                        // slot 52, 0x4777c0

    ref_ptr<ui::Drawable> m_image;                          // +0x178
    std::array<ref_ptr<ui::Drawable>, 3> m_stateImages;     // +0x17c, by State
    int unk_0x188;                                          // +0x188, the type again
    // +0x18c: a rectangle drawn in a colour of the interface (0xada4e8) over
    // the button when its width is not 0; none at first.
    ui::Rect m_outline;
    int unk_0x19c;                                          // +0x19c, not set here
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ButtonDrawableControlPanel, m_image) == 0x178, "");
static_assert(offsetof(ButtonDrawableControlPanel, m_stateImages) == 0x17c, "");
static_assert(offsetof(ButtonDrawableControlPanel, unk_0x188) == 0x188, "");
static_assert(offsetof(ButtonDrawableControlPanel, m_outline) == 0x18c, "");
static_assert(sizeof(ButtonDrawableControlPanel) == 0x1a0, "");
#endif
