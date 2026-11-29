// forgottenslideshowscreen.cpp: The Forgotten's slides
// (forgottenslideshowscreen.h). The file runs from 0x6b1ef0 to 0x6b30e0:
// the vote dialog's code ends in front of it, the game screen's file starts
// behind it. First the instance of ClampTo for a float the pages' places
// call (0x6b1ef0, engine/core/clamp.h's template), then the constructors,
// the destructor, the deleting destructor (0x6b2c30, the compiler's; it
// calls the destructor) and the members; 0x6b2bd0 is a page's destructor
// (the compiler's), which the unwinding of the constructor and NextSlide
// calls. Screens have the 0.90 bar.

#include "game/ui/forgottenslideshowscreen.h"

#include <stdlib.h>
#include <string.h>

#include "engine/core/clamp.h"
#include "engine/core/strformat.h"
#include "engine/localization/localizationmanager.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/picturepanel.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/uicolor.h"
#include "game/game.h"
#include "keptoutofline.h"

// 0x6b1ef0
template
void ClampTo<float>(float &value, const float &low, const float &high);

// 0x6b1f10
// The show's name is of its campaign and scenario: The Forgotten's sixth
// campaigns by number, its seventh (the battles) by the scenario's name;
// a campaign of another number shows nothing and does not end (the
// function is not called). A show without its first page ends at once.
ForgottenSlideShowScreen::ForgottenSlideShowScreen(const ForgottenSlideShow &show, const std::function<void()> &onDone)
    : ScreenPanel(static_cast<const char *>(NULL)), m_show(show), m_onDone(onDone)
{
    m_nextButton = NULL;
    m_text = NULL;
    m_parchment = NULL;
    m_slide = 1;
    String part(m_show.m_beginning ? "INTRO" : "OUTRO");
    switch (m_show.m_campaign) {
    case 1:
        m_name.Format("ALARIC%d_%s", m_show.m_scenario, part);
        m_infoName.Format("ALARIC%d_%s_INFO", m_show.m_scenario, part);
        break;
    case 2:
        m_name.Format("DRACULA%d_%s", m_show.m_scenario, part);
        m_infoName.Format("DRACULA%d_%s_INFO", m_show.m_scenario, part);
        break;
    case 3:
        m_name.Format("BARI%d_%s", m_show.m_scenario, part);
        m_infoName.Format("BARI%d_%s_INFO", m_show.m_scenario, part);
        break;
    case 4:
        m_name.Format("SFORZA%d_%s", m_show.m_scenario, part);
        m_infoName.Format("SFORZA%d_%s_INFO", m_show.m_scenario, part);
        break;
    case 5:
        m_name.Format("ELDORADO%d_%s", m_show.m_scenario, part);
        m_infoName.Format("ELDORADO%d_%s_INFO", m_show.m_scenario, part);
        break;
    case 6:
        m_name.Format("INDIA%d_%s", m_show.m_scenario, part);
        m_infoName.Format("INDIA%d_%s_INFO", m_show.m_scenario, part);
        break;
    case 7:
        switch (m_show.m_scenario) {
        case 1:
            m_name.Format("BUKHARA_%s", part);
            m_infoName.Format("BUKHARA_%s_INFO", part);
            break;
        case 2:
            m_name.Format("CYPRUS_%s", part);
            m_infoName.Format("CYPRUS_%s_INFO", part);
            break;
        case 3:
            m_name.Format("DOSPILAS_%s", part);
            m_infoName.Format("DOSPILAS_%s_INFO", part);
            break;
        case 4:
            m_name.Format("HONFOGLALAS_%s", part);
            m_infoName.Format("HONFOGLALAS_%s_INFO", part);
            break;
        case 5:
            m_name.Format("KURIKARA_%s", part);
            m_infoName.Format("KURIKARA_%s_INFO", part);
            break;
        case 6:
            m_name.Format("LANGSHAN_%s", part);
            m_infoName.Format("LANGSHAN_%s_INFO", part);
            break;
        case 7:
            m_name.Format("SOGUT_%s", part);
            m_infoName.Format("SOGUT_%s_INFO", part);
            break;
        case 8:
            m_name.Format("YORK_%s", part);
            m_infoName.Format("YORK_%s_INFO", part);
            break;
        default:
            return;
        }
        break;
    default:
        return;
    }
    if (m_name.Length() == 0) {
        Finish();
    } else {
        // TODO(decomp): the executable makes an empty String here and lets
        // it go after the pages are counted; nothing uses it.
        String unused;
        m_slideCount = 0;
        while (g_localization->GetStringInternal(String("%s_%d", m_name, m_slideCount + 1).cString(), NULL))
            ++m_slideCount;
        if (m_slideCount == 0) {
            Finish();
        } else {
            Slide slide(m_infoName, m_slide);
            LoadSlide(slide);
        }
    }
}

// 0x6b2780
// Quirk kept: the word after "slp" is compared with the other words too
// (it is no "bg"... unless the parchment is so named).
ForgottenSlideShowScreen::Slide::Slide(const String &infoName, int number)
{
    m_left = 0.0f;
    m_top = 0.0f;
    m_right = 1.0f;
    m_bottom = 1.0f;
    m_parchment = "parch";
    char delimiters[] = " =";
    char *context = NULL;
    String info;
    String key("%s_%d", infoName, number);
    info = g_game->getStringTextByKey(key.cString());
    char *word = strtok_s(const_cast<char *>(info.cString()), delimiters, &context);
    while (word != NULL) {
        if (_stricmp(word, "slp") == 0) {
            word = strtok_s(NULL, delimiters, &context);
            if (word == NULL)
                break;
            m_parchment = word;
        }
        if (_stricmp(word, "bg") == 0) {
            char *value = strtok_s(NULL, delimiters, &context);
            if (value != NULL)
                m_background = value;
        } else if (_stricmp(word, "parchslpframe") == 0) {
            char *value = strtok_s(NULL, delimiters, &context);
            if (value != NULL) {
                m_parchmentFrame = atoi(value);
                ClampTo(m_parchmentFrame, 0, 1000);
            }
        } else if (_stricmp(word, "left") == 0) {
            char *value = strtok_s(NULL, delimiters, &context);
            if (value != NULL) {
                m_left = (float)atof(value);
                ClampTo(m_left, 0.0f, 1.0f);
            }
        } else if (_stricmp(word, "top") == 0) {
            char *value = strtok_s(NULL, delimiters, &context);
            if (value != NULL) {
                m_top = (float)atof(value);
                ClampTo(m_top, 0.0f, 1.0f);
            }
        } else if (_stricmp(word, "right") == 0) {
            char *value = strtok_s(NULL, delimiters, &context);
            if (value != NULL) {
                m_right = (float)atof(value);
                ClampTo(m_right, 0.0f, 1.0f);
            }
        } else if (_stricmp(word, "bottom") == 0) {
            char *value = strtok_s(NULL, delimiters, &context);
            if (value != NULL) {
                m_bottom = (float)atof(value);
                ClampTo(m_bottom, 0.0f, 1.0f);
            }
        }
        word = strtok_s(NULL, delimiters, &context);
    }
}

// 0x6b2b10, 0x6b2c30 (deleting)
ForgottenSlideShowScreen::~ForgottenSlideShowScreen()
{
}

// 0x6b2bd0
// A page's destructor (the compiler's: its two texts), kept out of line for
// the unwinding of the constructor and of NextSlide (their local Slide).
KEPT_OUT_OF_LINE_CALLED(ForgottenSlideShowScreen::Slide::~Slide);

// 0x6b2c60
void ForgottenSlideShowScreen::Finish()
{
    m_onDone();
}

// 0x6b2c80
// Quirk kept: the Done button of the page before is not deleted (it stays
// among the children, under the new one), nor its pointer cleared.
void ForgottenSlideShowScreen::LoadSlide(const Slide &slide)
{
    deleteChild(&m_nextButton);
    deleteChild(&m_text);
    deleteChild(&m_parchment);
    m_nextButton = NULL;
    setup(slide.m_background.cString(), 0xcfde, 0);
    m_parchment = create_picture(this, slide.m_parchment.cString(), -1, 0xd1, 0x74, 0x3b4, 0x218,
                                 slide.m_parchmentFrame, -1, 0, 1, 0);
    int left = (int)(slide.m_left * 948.0f + 209.0f);
    int top = (int)(slide.m_top * 536.0f + 116.0f);
    int right = (int)(slide.m_right * 948.0f + 209.0f);
    int bottom = (int)(slide.m_bottom * 536.0f + 116.0f);
    SetLabelColors(ui::Color(0, false), ui::Color(0xf0ce98, false));
    SetLabelStyle((ui::TextStyle::Style)3);
    String key("%s_%d", m_name, m_slide);
    String text(g_game->getStringTextByKey(key.cString()));
    create_text(this, &m_text, text.cString(), left, top, right - left, bottom - top + 100, 0, false, false, true);
    set_label_styles(static_cast<TextPanel *>(m_text));
    m_nextButton = create_button(this, 0xfa1, 0, 0x2c8, 0x2a5, 0x90, 0x1e, 0, 0, 0, std::function<void()>());
    set_focus_child(m_nextButton);
    m_doneButton = create_button(this, 0xfaa, 0, 0x224, 0x2a5, 0x90, 0x1e, 0, 0, 0, std::function<void()>());
    set_focus_child(m_doneButton);
    Panel *order[2] = {m_nextButton, m_doneButton};
    set_tab_order(order, 2);
}

// 0x6b2f90
void ForgottenSlideShowScreen::NextSlide()
{
    ++m_slide;
    if (m_slide > m_slideCount) {
        Finish();
    } else {
        Slide slide(m_infoName, m_slide);
        LoadSlide(slide);
    }
}

// 0x6b3050
int ForgottenSlideShowScreen::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    if (from != NULL && action == 1) {
        if (from == m_nextButton) {
            NextSlide();
            return 1;
        }
        if (from == m_doneButton) {
            Finish();
            return 1;
        }
    }
    return ScreenPanel::action(from, action, value1, value2);
}

// 0x6b30a0
LRESULT ForgottenSlideShowScreen::wnd_proc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_KEYDOWN) {
        if (wParam == VK_ESCAPE)
            Finish();
        else
            NextSlide();
        return 1;
    }
    return ScreenPanel::wnd_proc(window, message, wParam, lParam);
}

// Folded with TribePopUpHelp::deleteChild (at 0x6adfb0, game/ui/techtreescreen.cpp,
// which is scored there).
void ForgottenSlideShowScreen::deleteChild(Panel **panel)
{
    if (panel != NULL && *panel != NULL) {
        delete *panel;
        *panel = NULL;
    }
}
