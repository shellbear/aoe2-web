// retailcampaignscenarioselectionscreen.cpp: the screen that lists the
// scenarios of one of the original campaigns
// (RetailCampaignScenarioSelectionScreen, by RTTI; its panel is named "Game
// Mission Dialog", the old mission screen). Partly reconstructed: only its
// command-line options: the category "TRIBE_GAME_Mission_Screen", its one
// option and the function that adds the category, which Engine::create calls
// fifteenth.
//
// Original path: not known; game/ui/retailcampaignscenarioselectionscreen.cpp
// is provisional, after the class. The file runs from 0x6f9c70 to 0x6fb140,
// both bounds not settled: it starts after PlayerProfileNameDialog's code
// with an instance of a template (0x6f9c70, which calls the file's 0x6fa460),
// then the screen's constructor (0x6f9e90, which stores its virtual table and
// names the panel), 0x6fa460, its deleting destructor (0x6fa4a0), its
// lambda's std::function members (0x6fa550, 0x6fa570) and its methods, the
// last 0x6fb030 (which the override of Panel's slot 49 calls). From 0x6fb140
// on come RetailCampaignSelectionScreen's (its constructor at 0x6fb300, "Campaign
// Game Screen"). Its static initialisers are 449 and 450 (0x4239a0, 0x423a60),
// the category and the option; 448 in front (its String at 0xaae2dc is used
// by 0x6f8289) and 451 to 456 behind (the save screen's texts, used from
// 0x6fc7bc on) belong to other files. Its data here is 0xaf40c0 to 0xaf4170.
//
// The adder (0x6fa810) lies after the override of Panel's slot 49 (0x6fa580)
// and two functions (0x6fa640, 0x6fa700), before 0x6fa830 and 0x6fb030.
// Nothing here pins its name; it is the one game/baseworld.cpp's order allows
// (ours).
//
// Screens have the 0.90 bar. The stretch of the scenario buttons' texts
// (0x6fad85 on) was read for its calls only: a browser check is the test.

#include "game/ui/retailcampaignscenarioselectionscreen.h"

#include <stdlib.h>

#include <functional>

#include "Decomp/Placeholders.h"
#include "engine/core/clamp.h"
#include "engine/core/commandline.h"
#include "engine/core/errors.h"
#include "engine/localization/localizationmanager.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/dropdownpanel.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/nulldrawable.h"
#include "engine/ui/screenstack.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/uicolor.h"
#include "game/campaign/campaign.h"
#include "game/campaign/olddlccampaign.h"
#include "game/game.h"
#include "game/settings/difficulty.h"
#include "game/settings/playerprofile.h"
#include "game/settings/playerprofilemanager.h"
#include "game/settings/playerprofiles.h"
#include "game/sound/gamesoundeffectsmanager.h"
#include "game/ui/tribepanelbutton.h"

// The text of a number in the language, or "".
static inline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// The text of a localized string: its text as it is, or the text of its
// number, or of its key ("" for none).
static __forceinline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    if (text.m_id != -2)
        return localizedText(text.m_id);
    if (text.m_keyOrText.Length() == 0)
        return "";
    const char *found = g_localization->GetString(text.m_keyOrText.cString());
    return found != NULL ? found : "";
}

// The player's profile.
static inline PlayerProfile *currentProfile()
{
    PlayerProfiles *profiles = g_playerProfileManager->m_profiles.pointer;
    return profiles->m_profiles[profiles->m_current].pointer;
}

// The screens are drawn at 800 by 600 and their positions are at 1025 by 768
// (0x9d3ccc, 0x9d393c; 0x9d3cc8, 0x9bdee8); the x's move by the screen's margin.
static inline ui::Rect scaleCampaignRect(const ui::Rect &rect)
{
    float scaleX = 1025.0f / 800.0f;
    float scaleY = 768.0f / 600.0f;
    return ui::Rect((int)(rect.x * scaleX) + 171, (int)(rect.y * scaleY), (int)(rect.width * scaleX),
                    (int)(rect.height * scaleY));
}

// 0x4239a0 (static initialiser 449)
// The option (the category at 0xaf40c0). It has no callback, and nothing in
// this build reads its m_set (+0x40): only its constructor writes it. The
// compiler inlined FlagCommandLineHandler's constructor in the static
// initialiser, the file's only handler. The names sort as the static
// initialisers' addresses do (0x4239a0 the category, 0x423a60 the option).
static CommandLineCategory s_commandLineOptions("TRIBE_GAME_Mission_Screen");   // 0xaf40c0
// 0x423a60 (static initialiser 450)
static FlagCommandLineHandler s_revealScenarios(&s_commandLineOptions, "REVEALSCENARIOS",
                                                "Reveal all scenarios on mission screen");   // 0xaf4100

// 0x6fa810
void installMissionScreenOptions(CommandLine *commandLine)
{
    commandLine->addCategory(&s_commandLineOptions);
}

// 0x6f9e90, 0x6a5390 (lambda)
// It reads the campaign through its argument; the
// instructions are shown for a campaign with the flag 0 (William Wallace's)
// and the difficulty's list for the others, not both for the one; the texts
// have no help number (-1); the difficulty is clamped with Clamp<int>
// (0x44e840); the tab order's array is not zeroed. 0.796:
// frame slots and the inlining of the counted pointers' copies.
RetailCampaignScenarioSelectionScreen::RetailCampaignScenarioSelectionScreen(const ref_ptr<OldDlcCampaign> &campaign)
    : ScreenPanel("Game Mission Dialog"), m_campaign(campaign)
{
    setup(campaign.pointer->getBackgroundFile());
    ui::Position designSize(800, 600);
    set_design_size(designSize);
    set_margins(true, 171, 0, 171, 0);
    m_instructions = NULL;
    bool fourth = campaign.pointer->m_number == 4;
    m_title = create_text(this, campaign.pointer->getLocalizedName(), fourth ? 50 : 25, 12, fourth ? 775 : 750, 37,
                          FontSetOf(1), true, false, false, -1, false);
    m_title->m_styles[0].m_style = ui::TextStyle::Outlined;
    m_title->set_colors(ui::Color(g_uiColors[ColorPreset::White]), ui::Color(g_uiColors[ColorPreset::Black]));
    bool hasInstructions = campaign.pointer->m_flags.get((DlcCampaignFlag)0, false);
    if (hasInstructions) {
        m_instructions = create_text(this, -2, 4, 515, 283, 80, FontSetOf(11), false, false, true, -1, false);
        m_instructions->set_colors(ui::Color(g_uiColors[ColorPreset::Black]), ui::Color(g_uiColors[ColorPreset::Black]));
        m_instructions->m_styles[0].m_style = ui::TextStyle::Normal;
    }
    m_backButton = create_button(this, localizedText(m_backText), NULL, 292, 550, 195, 37, 0, 0, 0);
    m_backButton->m_hotKey = 27;
    m_backButton->set_on_click([this] { delete this; });
    if (!hasInstructions) {
        m_difficultyTitle = create_text(this, 11215, 100, 540, 190, 20, FontSetOf(0), false, false, false, -1, false);
        m_difficulty = create_drop_down(this, 104, 564, 130, 24, 11, 0);
        m_difficulty->ClearChoice();
        std::vector<ref_ptr<const Difficulty> > difficulties = listDifficulties();
        for (std::vector<ref_ptr<const Difficulty> >::iterator it = difficulties.begin(); it != difficulties.end(); ++it) {
            ref_ptr<const Difficulty> difficulty = *it;
            m_difficulty->AddLine(localizedText(difficulty.pointer->m_name), difficulty.pointer->m_id);
        }
        int low = 1;
        int high = 3;
        ref_ptr<const Difficulty> current =
            g_difficulties[Clamp(currentProfile()->mrefCampaignDifficulty.pointer->m_id, low, high)];
        m_difficulty->SetChoiceByValue(current.pointer->m_id);
    }
    createScenarioButtons();
    Panel *tabOrder[2];
    if (m_difficulty != NULL)
        tabOrder[0] = m_difficulty;
    tabOrder[m_difficulty != NULL ? 1 : 0] = m_backButton;
    set_tab_order(tabOrder, m_difficulty != NULL ? 2 : 1);
    set_focus_child(m_backButton);
}

// 0x6fa4a0 (deleting)
RetailCampaignScenarioSelectionScreen::~RetailCampaignScenarioSelectionScreen()
{
}

// 0x6fa580
int RetailCampaignScenarioSelectionScreen::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    if (from != NULL && (action == 1 || action == 7) && value1 >= 101 && value1 <= 108) {
        ref_ptr<DlcCampaignScenario> scenario = m_campaign.pointer->m_scenarios[value1 - 101];
        startScenario(scenario);
        return 1;
    }
    return StyledPanel::action(from, action, value1, value2);
}

// 0x6fa700
std::vector<ref_ptr<const Difficulty> > RetailCampaignScenarioSelectionScreen::listDifficulties()
{
    std::vector<ref_ptr<const Difficulty> > difficulties;
    difficulties.push_back(g_difficulties[3]);
    difficulties.push_back(g_difficulties[2]);
    difficulties.push_back(g_difficulties[1]);
    return difficulties;
}

// 0x6fa830
// 0x6f9c70 is the buttons' vector's resize (the library's instance of a
// template, not written: rule 4).
// The texts are centred and wrapped,
// in white on black, and moved to the top in a loop of their own; a button
// shows its won face only when the campaign has the flag 3 and the scenario
// is won; the screen's label style is set before the texts; the campaign's
// group getter is called before the texts' loop and its result dropped.
// 0.755: the rest is the inlining of the Result's destructor
// and the vector's (called out of line by the executable) and frame slots.
void RetailCampaignScenarioSelectionScreen::createScenarioButtons()
{
    CampaignProgress *progress = currentProfile()->m_campaignProgressList.getProgress(m_campaign.pointer->m_campaign.pointer);
    unsigned int count = m_campaign.pointer->m_scenarios.size();
    std::vector<CampaignButtonPosition> positions;
    FatalOnFailure(readCampaignPositions(m_campaign.pointer->getPositionsResource(), &positions, count));
    // Only the buttons are scaled to the screen; the texts keep the file's
    // places (the executable's loop writes the first 16 bytes of each).
    for (CampaignButtonPosition &position : positions)
        position.m_button = scaleCampaignRect(position.m_button);
    unsigned int enabled = m_campaign.pointer->m_flags.get((DlcCampaignFlag)2, false)
                               ? m_campaign.pointer->m_scenarios.size()
                               : progress->unlockedScenarios();
    ref_ptr<ui::Font> font(g_fontManager->GetFont(6));
    ref_ptr<SoundTrigger> sound = g_gameSoundEffectsManager->GetSound(0);
    TShape *shape = get_background_picture();
    bool wonFace = m_campaign.pointer->m_flags.get((DlcCampaignFlag)3, false);
    m_buttons.resize(enabled);
    int face = 2;
    for (unsigned int i = 0; i < enabled; i++) {
        TRIBE_Panel_Button *button = new TRIBE_Panel_Button(m_renderArea, this, sound, font.pointer, shape);
        m_buttons[i].first = button;
        int status = progress->getScenario(i)->m_status;
        ui::Rect rect = positions[i].m_button;
        m_buttons[i].first->set_fixed_position(rect);
        m_buttons[i].first->set_notify_info(0, 101 + i, 0);
        m_buttons[i].first->setFocusFace(face);
        m_buttons[i].first->useFocusFace();
        m_buttons[i].first->m_rolloverHelp = PanelHelp(String(""), 35);
        m_buttons[i].first->setRestFace(wonFace && status == 1 ? face : face - 1);
        m_buttons[i].first->move_to_top();
        face += 4;
    }
    m_labelStyle = ui::TextStyle(ui::Color(g_uiColors[ColorPreset::Black]), ui::Color(g_uiColors[ColorPreset::Black]),
                                 ui::TextStyle::Normal);
    // The campaign's group, read and dropped (at 0x556820, the linker's one
    // copy of the getter).
    m_campaign.pointer->getParentGroup();
    for (unsigned int i = 0; i < enabled; i++) {
        ref_ptr<DlcCampaignScenario> scenario = m_campaign.pointer->m_scenarios[i];
        m_buttons[i].second = create_text(this, localizedText(static_cast<OldDlcCampaignScenario *>(scenario.pointer)->getNameText()),
                                          positions[i].m_text.x, positions[i].m_text.y, positions[i].m_text.width,
                                          positions[i].m_text.height, FontSetOf(FontSet::Expanded{11}), true, false, true, -1, false);
        m_buttons[i].second->m_styles[0].m_style = ui::TextStyle::Outlined;
        m_buttons[i].second->set_colors(ui::Color(g_uiColors[ColorPreset::White]),
                                        ui::Color(g_uiColors[ColorPreset::Black]));
        m_buttons[i].second->m_look.SetBackground(ui::g_nullDrawable.pointer);
    }
    for (unsigned int i = 0; i < enabled; i++)
        m_buttons[i].second->move_to_top();
}

// 0x6fb030
void RetailCampaignScenarioSelectionScreen::startScenario(ref_ptr<DlcCampaignScenario> scenario)
{
    ref_ptr<const Difficulty> difficulty = g_difficulties[3];
    if (m_difficulty != NULL)
        difficulty = g_difficulties[m_difficulty->GetChoiceValue()];
    currentProfile()->mrefCampaignDifficulty = difficulty;
    scenario.pointer->start(g_game);
}

// 0x6fb300, 0x6a5390 (lambda)
RetailCampaignSelectionScreen::RetailCampaignSelectionScreen(const ref_ptr<OldDlcCampaignGroup> &group)
    : ScreenPanel("Campaign Game Screen"), m_group(group)
{
    setup(m_group.pointer->getBackgroundFile());
    FatalOnFailure(createCampaignButtons());
    ui::Position designSize(800, 600);
    set_design_size(designSize);
    set_margins(true, 171, 0, 171, 0);
    m_title = create_text(this, localizedText(m_group.pointer->m_screenTitle), 25, 12, 750, 37, FontSetOf(1), true, false, false,
                          -1, false);
    m_title->m_styles[0].m_style = ui::TextStyle::Outlined;
    m_title->set_colors(ui::Color(g_uiColors[ColorPreset::White]), ui::Color(g_uiColors[ColorPreset::Black]));
    m_helpText = create_text(this, m_group.pointer->m_area, FontSetOf(11));
    set_help_text(m_helpText, true);
    m_backButton = create_button(this, localizedText(m_backText), NULL, 292, 550, 195, 37, 0, 0, 0);
    m_backButton->m_hotKey = 27;
    m_backButton->set_on_click([this] { delete this; });
    m_helpText->move_to_top();
    Panel *tabOrder[1] = {m_backButton};
    set_tab_order(tabOrder, 1);
    set_focus_child(m_backButton);
}

// 0x6fb720 (deleting)
RetailCampaignSelectionScreen::~RetailCampaignSelectionScreen()
{
}

// 0x6fb880, 0x6fb7f0 (lambda)
// The fonts through FontSetOf (textpanel.h) (campaign, out
// of scope; the gap not chased).
// 0x6fb140 is the buttons' vector's growth (the library's instance of a
// template, not written: rule 4).
// 0x6fb880 is 0.73 with Result's copy constructor inline
// and no move constructor (engine/result.h): the compiler's
// inlining of the results' copies differs from the executable's.
// 0.723: its lambda captures the screen too, to call
// openCampaign (0x6fc200) as the executable's does, a larger closure to copy.
Result RetailCampaignSelectionScreen::createCampaignButtons()
{
    std::vector<CampaignButtonPosition> positions;
    {
        const Result checked = readCampaignPositions(m_group.pointer->m_positionsResourceBase, &positions, m_group.pointer->m_campaigns.Count());
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    ui::Font *font = g_fontManager->GetFont(6);
    ref_ptr<SoundTrigger> sound = g_gameSoundEffectsManager->GetSound(0);
    unsigned int index = 0;
    for (DlcCampaign *dlc = m_group.pointer->m_campaigns.GetFirst(); dlc != NULL; dlc = m_group.pointer->m_campaigns.GetNext(dlc)) {
        OldDlcCampaign *campaign = static_cast<OldDlcCampaign *>(dlc);
        ui::Rect buttonRect = scaleCampaignRect(positions[index].m_button);
        ui::Rect textRect = scaleCampaignRect(positions[index].m_text);
        TRIBE_Panel_Button *button = new TRIBE_Panel_Button(m_renderArea, this, sound, font, get_background_picture());
        button->set_fixed_position(buttonRect);
        int number = campaign->m_number;
        button->setRestFace(number * 4 - 3);
        button->setFocusFace(number * 4 - 2);
        button->useFocusFace();
        ref_ptr<OldDlcCampaign> held(campaign);
        button->set_on_click([this, held] {
            ref_ptr<OldDlcCampaign> opened = held;
            openCampaign(opened);
        });
        button->m_rolloverHelp = PanelHelp(String(localizedText(campaign->getTitleText())), 35);
        TextPanel *text = create_text(localizedText(campaign->getTooltipText()), textRect, FontSetOf(FontSet::Expanded{11}));
        text->set_column_alignment(0, 0);
        text->set_word_wrap(true);
        text->m_styles[0].m_style = ui::TextStyle::Outlined;
        text->set_colors(ui::Color(g_uiColors[ColorPreset::White]), ui::Color(g_uiColors[ColorPreset::Black50]));
        text->move_to_top();
        m_buttons.push_back(std::make_pair(button, text));
        index++;
    }
    return Result();
}

// 0x6fc200
void RetailCampaignSelectionScreen::openCampaign(const ref_ptr<OldDlcCampaign> &campaign)
{
    g_screenStack->push(new RetailCampaignScenarioSelectionScreen(campaign));
}
