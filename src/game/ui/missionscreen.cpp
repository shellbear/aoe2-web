// missionscreen.cpp: the screen of a scenario's mission (missionscreen.h).
//
// Original path: not known (provisional, after the class). The unit runs
// from the constructor (0x6ebbb0) to about 0x6ec830: the step's copy's
// destructor kept out of line (0x6ec3f0), the deleting destructor
// (0x6ec460), the action (0x6ec550) and the draw (0x6ec770). Screens have
// the 0.90 bar.
//
// Not written here, as the compiler writes them: 0x6ec3f0 and 0x6ec460.

#include "game/ui/missionscreen.h"

#include <stdlib.h>
#include <string.h>

#include <functional>
#include <vector>

#include "Decomp/Placeholders.h"
#include "dibpicture.h"
#include "engine/localization/localizationmanager.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/looks.h"
#include "engine/ui/nullborder.h"
#include "engine/ui/scrollbarpanel.h"
#include "engine/ui/styledpanel.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/uicolor.h"
#include "game/campaign/basescenario.h"
#include "game/campaign/tribescenario.h"

// The text of a scenario's text (its definition is game/ui/
// tribeobjectivesdialog.cpp's, the same inline body: this file expands it).
inline const char *ScenarioText::getText() const
{
    if (m_textId != -2) {
        _itoa_s(m_textId, DAT_00ada368, 100, 10);
        const char *text = g_localization->GetString(DAT_00ada368);
        return text != NULL ? text : "";
    }
    return m_text.cString();
}

// Whether a scenario's text has nothing to show: no number and no text.
static inline bool isEmpty(const ScenarioText &text)
{
    return text.m_textId == -2 && text.m_text.Length() == 0;
}

// 0x6ebbb0
// The skin "scr9" (resource 50060), the help "maindlg3", designed for 1366
// by 768 with a right margin of 135. The title is the scenario's name
// without its extension ("Scenario" when it has none), in font 1; the page's
// text under it in font 11, beside the mission picture when there is one
// (the scenario's, else the step's), on no border, black on light grey.
// The start button and the three pages' buttons along the bottom. A page
// with no text has its button hidden; the first of the description, the
// historical notes and the hints that has one is shown; with a single page
// no button is shown, with none the text is hidden.
// TODO(decomp): the start button's text and its second state's are 4001
// both; the notes' button is 10801, the description's 10802, the hints'
// 10807 (the executable's numbers; their texts not checked).
MissionScreen::MissionScreen(MissionScreenSequenceItem *item, ref_ptr<TribeScenario> scenario,
                             std::function<void()> onDone)
    : ScreenPanel(NULL), m_scenario(scenario), m_onDone(onDone), m_item(*item)
{
    char skin[260];
    char title[260];
    unsigned char shown = 0;
    strcpy_s(skin, "scr9");
    setup(skin, 0xc38c, 0);
    set_popup_info("maindlg3", 0xc3a7);
    set_design_size(ui::Position(0x556, 0x300));
    set_margins(true, 0, 0, 0x87, 0);
    const char *name = m_scenario.pointer->m_scenarioName.cString();
    if (name != NULL && *name != '\0') {
        String base(name);
        int dot = base.FindReverse('.');
        if (dot != -1)
            base = base.Left(dot);
        strcpy_s(title, base.cString());
    } else {
        strcpy_s(title, get_text(0x2a36));
    }
    m_title = create_text(this, title, 0x1b1, 0x8c, 0x29f, 0x28, FontSetOf(1), true, true, false, -1, false);
    DibPicture *picture = m_scenario.pointer->m_missionPicture.get();
    if (picture != NULL && picture->m_width != 0)
        m_item.m_picture = picture;
    bool hasPicture = m_item.m_picture != NULL;
    m_text = create_text(this, m_item.unk_0x8.cString(), 0x186, hasPicture ? 0x1e8 : 0xc8, 0x2d5,
                         hasPicture ? 0x8e : 0x1ae, FontSetOf(0xb), false, false, true, -1, false);
    m_scrollBar = create_auto_scrollbar(m_text);
    m_text->m_reservedWidth = 0x14;
    m_text->m_look.SetBorder(ui::g_nullBorder.pointer);
    m_text->set_colors(ColorPreset::Get(ColorPreset::Black), ui::Color(0xc8c8c8, false));
    m_buttons[0] = create_button(this, 0xfa1, 0xfa1, 0x3c8, 0x294, 0xbe, 0x25, 0, 0, 0, std::function<void()>());
    m_buttons[1] = create_button(this, 0x2a31, 0x2a31, 0x170, 0x294, 0xbe, 0x25, 0, 0, 0, std::function<void()>());
    m_buttons[2] = create_button(this, 0x2a32, 0x2a32, 0x238, 0x294, 0xbe, 0x25, 0, 0, 0, std::function<void()>());
    m_buttons[3] = create_button(this, 0x2a37, 0x2a37, 0x300, 0x294, 0xbe, 0x25, 0, 0, 0, std::function<void()>());
    for (int i = 0; i < 3; i++)
        m_buttons[1 + i]->set_radio_info(&m_buttons[1], 3);

    TribeScenario *shownScenario = m_scenario.pointer;
    if (isEmpty(shownScenario->m_description)) {
        m_buttons[2]->set_visible(0);
    } else {
        m_text->set_text(shownScenario->m_description.getText(), std::vector<TextFontChange>());
        m_buttons[2]->set_radio_button();
        shown = 1;
    }
    if (isEmpty(shownScenario->m_historicalNotes)) {
        m_buttons[1]->set_visible(0);
    } else {
        if (shown == 0) {
            m_text->set_text(shownScenario->m_historicalNotes.getText(), std::vector<TextFontChange>());
            m_buttons[1]->set_radio_button();
        }
        shown++;
    }
    if (isEmpty(shownScenario->m_hints)) {
        m_buttons[3]->set_visible(0);
        if (shown == 0)
            m_text->set_visible(0);
    } else {
        if (shown == 0) {
            m_text->set_text(shownScenario->m_hints.getText(), std::vector<TextFontChange>());
            m_buttons[3]->set_radio_button();
        }
        shown++;
    }
    if (shown == 1) {
        m_buttons[1]->set_visible(0);
        m_buttons[2]->set_visible(0);
        m_buttons[3]->set_visible(0);
    }
    set_focus_child(m_buttons[0]);
}

MissionScreen::~MissionScreen()
{
}

// 0x6ec550
// The pages' tests do not exclude each other; the start button calls onDone
// (the screen stays: the sequence goes on) and is handled.
int MissionScreen::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    if (action == 1) {
        TribeScenario *scenario = m_scenario.pointer;
        if (from == m_buttons[1])
            m_text->set_text(scenario->m_historicalNotes.getText(), std::vector<TextFontChange>());
        if (from == m_buttons[2])
            m_text->set_text(scenario->m_description.getText(), std::vector<TextFontChange>());
        if (from == m_buttons[3])
            m_text->set_text(scenario->m_hints.getText(), std::vector<TextFontChange>());
        if (from == m_buttons[0]) {
            m_onDone();
            return 1;
        }
    }
    return StyledPanel::action(from, action, value1, value2);
}

// 0x6ec770
void MissionScreen::draw()
{
    ScreenPanel::draw();
    if (m_item.m_picture != NULL) {
        ui::DrawContext context(m_renderArea);
        m_item.m_picture->draw(&context, m_rect.x + 0x199, m_rect.y + 0xb4, find_palette()->pointer, 0, 0);
    }
}
