// tribeobjectivesdialog.cpp: the objectives dialog (tribeobjectivesdialog.h).
//
// Original path: not known (provisional, after the class). The unit runs
// from 0x818390 to 0x8191b0, behind RGE_Dialog_List's: the constructor
// (0x818390), the deleting destructor (0x818c10), the members of the OK
// button's lambda's std::function (0x818ca0, 0x818cc0), the action
// (0x818cd0), the copy of ScenarioText::getText the compiler kept out of
// line (0x818db0, textOf), the page (0x818df0) and the window's messages (0x819170).
//
// Not written here, as the compiler writes them: 0x818ca0 and 0x818cc0. The
// OK button's lambda is folded with another `delete this` (0x6a5390).

#include "game/ui/tribeobjectivesdialog.h"

#include <stdlib.h>
#include <string.h>

#include <array>
#include <functional>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/localization/localizationmanager.h"
#include "engine/render/shape.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/looks.h"
#include "engine/ui/panel.h"
#include "engine/ui/panelsystem.h"
#include "engine/ui/scrollbarpanel.h"
#include "engine/ui/styledpanel.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/uicolor.h"
#include "game/baseworld.h"
#include "game/campaign/basescenario.h"
#include "game/campaign/tribescenario.h"
#include "game/game.h"
#include "game/ui/gamescreen.h"
#include "game/world.h"
#include "temporaryaddress.h"
#include "terraintables.h"
#include "keptoutofline.h"

// 0x818390
// The title "Objectives" over the page's text (in the font 0x16, the
// highlighted state in 0x1c, white on no shadow) and its scroll bar; the
// three tabs of "objtabs.slp" (two frames each) under it, a radio group;
// OK (Escape, focused) closing the dialog. The tabs of the hints and of the
// scout's report are hidden when the scenario has none, all three when it
// has neither. The first page shown.
// Same 0.89: the calls, their arguments, the tests and the stores are the
// executable's in order. The rest is layout: each FontSet temporary takes
// one more exception state and slot there (as in the diplomacy dialog's),
// and the executable stores the highlighted style's two colours through one
// load of m_text where this build reloads it. FontSet(int) is out of
// line (textpanel.h; the executable
// calls it here, 0x472500): the call matches, but the executable keeps
// each temporary's address from the call's result in a slot with its own
// exception state (2) that this build's call does not. The
// executable takes four exception states per temporary (5 to 8) where this
// build takes three, and stores the temporary's address once more as it
// destroys it: one more destructor level. Not an inline ~FontSet() {} (no
// change), not a class derived from FontSet around the call (0.868: five
// states). Lever hh (FontSet::Expanded) gives 0.891 but drops the
// call to 0x472500 the executable makes: not kept. The texts' lengths
// tested `<= 0`, the executable's `ja`.
TRIBE_Objectives_Dialog::TRIBE_Objectives_Dialog(GameScreen *parent)
    : DialogPanel("Objective Dialog", parent, ui::Position(0x24b, 0x1fb)), m_title(NULL), m_text(NULL),
      m_scrollBar(NULL), m_okButton(NULL), m_tabShape(), m_pause(1, 0)
{
    m_tabs[0] = NULL;
    m_tabs[1] = NULL;
    m_tabs[2] = NULL;
    m_closeAsked = 0;
    if (!setup("dlg_objx", 0xc365))
        return;
    m_tabShape = TShape::LoadShared("objtabs.slp", 0xcf0d, StoragePoint(0x12));
    m_title = create_text(this, 0x2a9e, 0x28, 0xd, 0x204, 0x28, FontSetOf(1), true, true, false, -1, false);
    m_text = create_text(this, "", 0x28, 0x3d, 0x203, 0x167, FontSetOf(0x16), false, false, true, -1, false);
    m_scrollBar = create_auto_scrollbar(m_text);
    m_text->set_colors(m_text->m_styles[0].m_forgroundColor, ColorPreset::Get(ColorPreset::White));
    m_text->m_styles[0].m_style = ui::TextStyle::Normal;
    m_text->set_colors(ui::Color(0, false), ui::Color(0, false));
    m_text->m_styles[1].m_style = ui::TextStyle::Normal;
    m_text->m_styles[1].m_forgroundColor = ui::Color(0, false);
    m_text->m_styles[1].m_backgroundColor = ui::Color(0, false);
    m_text->m_reservedWidth = 0x14;

    m_tabs[0] = create_button(this, 0x2a9e, 0x2a9e, 0x3a, 0x1a5, 0x76, 0x40, 0xb, 0, 0, std::function<void()>());
    m_tabs[0]->set_picture(0, m_tabShape, 0);
    m_tabs[0]->set_picture(1, m_tabShape, 0);
    m_tabs[0]->m_drawType = 3;
    m_tabs[0]->SetStateBorders(FUN_00470a30());
    m_tabs[0]->SetPressedOffset(false);
    m_tabs[1] = create_button(this, 0x2aa0, 0x2aa0, 0xb0, 0x1a5, 0x76, 0x40, 0xb, 0, 0, std::function<void()>());
    m_tabs[1]->set_picture(0, m_tabShape, 2);
    m_tabs[1]->set_picture(1, m_tabShape, 2);
    m_tabs[1]->m_drawType = 3;
    m_tabs[1]->SetStateBorders(FUN_00470a30());
    m_tabs[1]->SetPressedOffset(false);
    m_tabs[2] = create_button(this, 0x2aa1, 0x2aa1, 0x126, 0x1a5, 0x76, 0x40, 0xb, 0, 0, std::function<void()>());
    m_tabs[2]->set_picture(0, m_tabShape, 4);
    m_tabs[2]->set_picture(1, m_tabShape, 4);
    m_tabs[2]->m_drawType = 3;
    m_tabs[2]->SetStateBorders(FUN_00470a30());
    m_tabs[2]->SetPressedOffset(false);

    BaseScenario *scenario = g_game->world->m_scenario.pointer;
    m_okButton = create_button(this, 0xfa1, 0, 0x1a4, 0x1be, 0x91, 0x1e, 0, 0, 0, std::function<void()>());
    m_okButton->set_on_click([this] { delete this; });
    m_tabs[0]->set_radio_info(m_tabs, 3);
    m_tabs[1]->set_radio_info(m_tabs, 3);
    m_tabs[2]->set_radio_info(m_tabs, 3);
    m_tabs[0]->set_radio_button();
    if (scenario->m_hints.m_textId == -2) {
        if (scenario->m_hints.m_text.Length() <= 0 && scenario->m_scoutMessage.m_textId == -2 &&
            scenario->m_scoutMessage.m_text.Length() <= 0) {
            m_tabs[0]->set_visible(0);
            m_tabs[1]->set_visible(0);
            m_tabs[2]->set_visible(0);
        }
        if (scenario->m_hints.m_textId == -2 && scenario->m_hints.m_text.Length() <= 0)
            m_tabs[1]->set_visible(0);
    }
    if (scenario->m_scoutMessage.m_textId == -2 && scenario->m_scoutMessage.m_text.Length() <= 0)
        m_tabs[2]->set_visible(0);
    m_okButton->m_hotKey = 0x1b;
    m_okButton->m_hotKeyShift = 0;
    m_okButton->m_hotKeyControl = 0;
    m_okButton->m_hotKeyAlt = 0;

    FontSet fonts;
    fonts.m_fonts[0] = g_fontManager->GetFont(0x16);
    fonts.m_fonts[1] = g_fontManager->GetFont(0x1c);
    fonts.m_fonts[2] = g_fontManager->GetFont(0x16);
    fonts.m_fonts[3] = g_fontManager->GetFont(0x16);
    m_text->set_fonts(fonts);
    showPage(0);
    Panel *order[] = {m_okButton, m_text};
    set_tab_order(order, 2);
    set_focus_child(m_okButton);
    set_use_bevels(false);
}

// 0x818c10 (deleting)
// The compiler's destructor, left implicit (no declaration in the class):
// the executable has only the deleting one, scored against it. An empty one
// declared, even `inline` here (lever dv), stored the virtual table once
// more (0.98); the implicit one is exact.
KEPT_OUT_OF_LINE_CALLED(TRIBE_Objectives_Dialog::~TRIBE_Objectives_Dialog);

// 0x818cd0
int TRIBE_Objectives_Dialog::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    if (from->m_name.cString() != NULL && strcmp(from->m_name.cString(), "CloseProgramDialog") == 0) {
        if (action == 0) {
            g_panelSystem->deletePanel("CloseProgramDialog");
            g_game->closeProgramWindow();
            return 1;
        }
        m_closeAsked = 0;
        return 1;
    }
    if (action == 1) {
        if (from == m_tabs[2]) {
            showPage(2);
            set_focus_child(m_text);
        } else if (from == m_tabs[1]) {
            showPage(1);
            set_focus_child(m_text);
        } else if (from == m_tabs[0]) {
            showPage(0);
            set_focus_child(m_text);
        }
    }
    return StyledPanel::action(from, action, value1, value2);
}

inline const char *ScenarioText::getText() const
{
    if (m_textId != -2) {
        _itoa_s(m_textId, DAT_00ada368, 100, 10);
        const char *text = g_localization->GetString(DAT_00ada368);
        return text != NULL ? text : "";
    }
    return m_text.cString();
}

static __declspec(noinline) const char *__fastcall textOf(const ScenarioText *text);

// 0x818db0
// ScenarioText::getText's copy the compiler kept out of line (its `this` in
// ecx: __fastcall), called for the description (lever ao).
static const char *__fastcall textOf(const ScenarioText *text)
{
    return text->getText();
}

// 0x818df0
// The page's title and text: the scout's report (2), the hints (1), or the
// objectives (0): the world's conditions, each followed by a space, in the
// font of their state (met or not), or the scenario's description when
// there is none.
// Same 1.000: the three single texts' vectors
// as temporaries whose address is passed (TEMPORARY_ADDRESS: one zeroing
// each, built before the text); the description's text through the copy
// kept out of line (textOf, 0x818db0), which also stops this build merging
// the hints' and the scout report's expansions; the conditions' loop as
// `while (true)`, which expands the vector's destructor at the loop's end as
// the executable does.
void TRIBE_Objectives_Dialog::showPage(int page)
{
    if (page == 2) {
        m_title->set_text(0x2aa1);
        m_text->remove_all_lines();
        m_text->wrap_text(g_game->world->m_scenario.pointer->m_scoutMessage.getText(),
                          TEMPORARY_ADDRESS(std::vector<TextFontChange>()), 0);
    } else if (page == 1) {
        m_title->set_text(0x2aa0);
        m_text->remove_all_lines();
        m_text->wrap_text(g_game->world->m_scenario.pointer->m_hints.getText(),
                          TEMPORARY_ADDRESS(std::vector<TextFontChange>()), 0);
    } else {
        m_title->set_text(0x2a9e);
        m_text->remove_all_lines();
        TriggerSystem *conditions = static_cast<World *>(g_game->world.get())->m_triggerSystem;
        bool listed = false;
        if (conditions != NULL) {
            conditions->m_objectivesChanged = false;
            conditions->startObjectives();
            while (true) {
                bool done;
                const char *text = conditions->nextObjective(&done);
                std::vector<TextFontChange> colors;
                if (done)
                    colors.emplace_back(0, 1);
                else
                    colors.emplace_back(0, 0);
                if (text == NULL)
                    break;
                m_text->wrap_text(text, &colors, 1);
                colors[0].font = 0;
                m_text->wrap_text(" ", &colors, 1);
                listed = true;
            }
            if (listed)
                return;
        }
        m_text->wrap_text(textOf(&g_game->world->m_scenario.pointer->m_description),
                          TEMPORARY_ADDRESS(std::vector<TextFontChange>()), 0);
    }
}

// 0x819170
LRESULT TRIBE_Objectives_Dialog::wnd_proc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_CLOSE && m_closeAsked != 1) {
        m_closeAsked = 1;
        popupYesNoDialog(0xc1d, "CloseProgramDialog");
        return 1;
    }
    return Panel::wnd_proc(window, message, wParam, lParam);
}
