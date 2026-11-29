// aftermathscreen.cpp: see aftermathscreen.h.
//
// 0x6a31b0 and 0x6a37a0 to 0x6a39f0 are the lambda's std::function members, the
// compiler's; 0x6a35b0 and 0x6a3640 the copy of the item and the lambda's
// destructor.

#include "game/ui/aftermathscreen.h"

#include <stdlib.h>

#include "Decomp/Placeholders.h"
#include "engine/localization/localizationmanager.h"
#include "engine/ui/bevelledborder.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/solidcolordrawable.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/uicolor.h"
#include "keptoutofline.h"

// The text of a number in the language, or "" (expanded in the executable).
static inline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// 0x6a3230, 0x6a3810 (lambda)
// Same 0.8x: the calls and their arguments are the executable's in order; the
// slots of the temporaries differ. Checked in a run when a mission ends.
// The button only calls what was to be called at the end: whatever comes next
// takes the screen off (the lambda's copies of `this` and the item are unused).
AftermathScreen::AftermathScreen(const AftermathSequenceItem &item, const std::function<void()> &onDone)
    : ScreenPanel("Aftermath Screen"), m_item(item), m_onDone(onDone)
{
    setup("scr2", 0xc384, 0);
    SetLabelColors(ui::Color(), ui::Color());
    SetLabelStyle(static_cast<ui::TextStyle::Style>(0));
    set_design_size(ui::Position(0x320, 0x258));
    set_margins(true, 0xd2, 0x32, 0xd2, 0x14);
    create_text(this, localizedText(0xc351), 3, 0xc, 0x31a, 0x28, FontSetOf(1), true, true, false, -1, false);
    TextPanel *text = create_text(this, item.m_text.cString(), 0x57, 0x57, 0x272, 0x1aa, FontSetOf(0xb), false, false,
                                  true, -1, false);
    create_auto_scrollbar(text);
    apply_text_colors(text);
    text->set_background(new ui::SolidColorDrawable(g_uiColors[ColorPreset::Black50]));
    text->m_look.SetBorder(new ui::BevelledBorder(ui::BevelledBorder::Type(1), GetBevelColors()));
    ButtonPanel *button = create_button(this, 0xc352, 0, 0x131, 0x226, 0xbe, 0x25, 0, 0, 0, std::function<void()>());
    set_focus_child(button);
    button->set_on_click([this, item, onDone]() { onDone(); });
}

// 0x6a36e0 (deleting)
// The compiler's destructor, left implicit (no declaration in the class):
// the executable has only the deleting one, scored against it. An empty one
// declared, even `inline` here (lever dv), stored the virtual table once
// more (0.98); the implicit one is exact.
KEPT_OUT_OF_LINE_CALLED(AftermathScreen::~AftermathScreen);
