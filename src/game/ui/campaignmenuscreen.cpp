// campaignmenuscreen.cpp: the menu of the campaigns
// (campaignmenuscreen.h). Partly reconstructed.
//
// Original path: not known (provisional, after CampaignMenuScreen, whose
// functions fill the unit). The unit's bounds are not settled: it holds the
// instances from 0x63d8e0, the screen's functions and the registration, to
// about 0x644170 where the instances of
// engine/serialize/serializers/stdserializer.h begin. Screens have the 0.90
// bar.
// std::sort's instance over the list is 0x63d610 with its helpers
// (0x63c8d0 to 0x63d320).
// The rest of the span from 0x63c120 is the standard library's and the
// compiler's, from the templates: std::vector<IconScreenButton>'s
// members (the moves and copies of ranges at 0x63c120 and 0x63d850, the
// growths of push_back at 0x63c210 and 0x63c390, _Change_array at 0x63f050,
// reserve's at 0x63f510, _Tidy at 0x63f6c0, clear at 0x63f7d0, the
// allocation at 0x63f760), the button table's vector (its initializer_list
// constructor at 0x63d500, the copy of the range at 0x63d820, _Tidy
// at 0x63f650), the std::function wrappers' _Copy and _Move of the lambdas
// (from 0x63c510 to 0x63c850) and the constructor's unwinding helpers
// (0x63ded0, 0x63df20, 0x63df70). The array of handles' constructor
// (0x63dd30) is claimed below.

#include "scrollspeedscale.h"
#include "game/ui/campaignmenuscreen.h"

#include <stdlib.h>

#include <algorithm>
#include <functional>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/dataexchange.h"
#include "engine/core/errors.h"
#include "engine/core/log.h"
#include "engine/core/mainthread.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/json/json.h"
#include "engine/localization/localizationmanager.h"
#include "engine/reflect/reflect.h"
#include "engine/ui/absolutepositiondrawable.h"
#include "engine/ui/bevelledborder.h"
#include "engine/ui/drawablepanel.h"
#include "engine/ui/font.h"
#include "engine/ui/imagefactory.h"
#include "engine/ui/layereddrawable.h"
#include "engine/ui/listpanel.h"
#include "engine/ui/nulldrawable.h"
#include "engine/ui/panelsystem.h"
#include "engine/ui/screenstack.h"
#include "engine/ui/textdrawable.h"
#include "engine/ui/uicolor.h"
#include "game/campaign/campaign.h"
#include "game/campaign/campaignscenario.h"
#include "game/campaign/missionscreensequenceitem.h"
#include "game/campaign/moviesequenceitem.h"
#include "game/campaign/scenarioserver.h"
#include "game/campaign/sequenceitem.h"
#include "game/campaign/sequencer.h"
#include "game/campaign/stopmusic.h"
#include "game/campaign/tribescenario.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/dlc/dlccampaign.h"
#include "game/dlc/dlcpackage.h"
#include "game/dlc/gamedataset.h"
#include "game/filetypes/scenario/campaignfile.h"
#include "game/game.h"
#include "game/programmode/movieprogrammode.h"
#include "game/settings/difficulty.h"
#include "game/settings/playerprofile.h"
#include "game/settings/playerprofilemanager.h"
#include "game/settings/playerprofiles.h"
#include "game/sound/gamesoundeffectsmanager.h"
#include "game/ui/steamstoreprompt.h"
#include "keptoutofline.h"

// One primary button: its index in the screen's, its name in the layout,
// whether it stays pressed, its action, its group's number (0 for none) and
// its icon's file. 24 bytes.
struct CampaignMenuButtonDefinition {
    int index;
    const char *name;
    int selectable;
    CampaignMenuScreen::Action action;
    int groupId;
    const char *iconName;
};

// 0x422390 (static initialiser 411)
// The file's scale of the scroll speed (0xaf3a00), which nothing reads.
static ScrollSpeedScale s_scrollSpeed;

// 0x422250 (static initialiser 412)
// 0xaf3a0c; 0x422250 (its initialiser), 0x63d500 (the vector's constructor).
static std::vector<CampaignMenuButtonDefinition> s_primaryButtons = {
    {0, "back", 0, &CampaignMenuScreen::goBack, 0, "basegame-icon-16x16.png"},
    {1, "retail1", 0, &CampaignMenuScreen::openGroup, 1, "kings-icon-16x16.png"},
    {2, "retail2", 0, &CampaignMenuScreen::openGroup, 2, "conquerors-icon-16x16.png"},
    {3, "retail3", 0, &CampaignMenuScreen::openGroup, 3, "forgotten-icon-16x16.png"},
    {4, "retail4", 0, &CampaignMenuScreen::openGroup, 4, "dlc2-icon-16x16.png"},
    {5, "retail5", 0, &CampaignMenuScreen::openGroup, 5, "dlc3-icon-16x16.png"},
};

// The text of a number in the language, or "".
static inline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// The text of a key in the language, or "".
static inline const char *localizedText(const char *key)
{
    const char *text = g_localization->GetString(key);
    return text != NULL ? text : "";
}

// The text of a localized string: its text as it is, or the text of its
// number, or of its key ("" for none). The executable expands it at each
// use (__forceinline: this build's compiler keeps a plain inline one out
// of line, as victorytype.cpp's).
static __forceinline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    if (text.m_id != -2)
        return localizedText(text.m_id);
    if (text.m_keyOrText.Length() == 0)
        return "";
    return localizedText(text.m_keyOrText.cString());
}

// 0x643f90
// The list's order: by the files' paths, whatever their case.
static bool campaignOrder(ref_ptr<GameFileInfo> a, ref_ptr<GameFileInfo> b)
{
    String first = a.pointer->m_path.getFileName();
    String second = b.pointer->m_path.getFileName();
    return first.ConvertToUpper() < second.ConvertToUpper();
}

// 0x63dcd0 (the list's data as a campaign's file, folded with the other
// files' instances)
template
ref_ptr<CampaignFileInfo> TextPanel::Line::get_data<CampaignFileInfo>();

// 0x63dd30
// A handle's default constructor (handleobject.h), the copy the compiler
// kept out of line for the arrays of handles; one copy serves every
// Handle<T>.
KEPT_OUT_OF_LINE_CALLED(Handle<TextPanel>::Handle);

// 0x63dd90
CampaignMenuScreen::CampaignMenuScreen(BaseGame *game, int unk) : ScreenPanel("Campaign Menu"), m_columns(NULL)
{
    m_game = game;
    setup("scr3", 50053, 0);
    createControls();
    createCustomCampaignList(unk);
}

// 0x63dfd0 (lambda)
// A picture of the skin's campaign menu, or the null picture.
static ref_ptr<ui::Drawable> loadMenuImage(const char *name)
{
    ref_ptr<ui::Drawable> image;
    if (ui::g_imageFactoryManager->CreateImage(
            FilePath(StoragePoint::TEXTURES, String("%s\\%s", "ui\\campaign-menu", name)).Resolve().cString(), image))
        return image;
    return ui::g_nullDrawable;
}

// 0x63e910 (deleting)
CampaignMenuScreen::~CampaignMenuScreen()
{
}

// 0x63f750
int CampaignMenuScreen::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    return StyledPanel::action(from, action, value1, value2);
}

// 0x63f8c0, 0x63f300 (lambda)
// 0.768 with FontSetOf (textpanel.h): the font set
// temporary unwinds three levels as the executable's does, but this
// function's exception states are numbered apart from the
// executable's (campaign menu, out of scope; not chased).
ButtonDrawableControlPanel *CampaignMenuScreen::createPrimaryButton(int index, int selectable,
                                                                    const IconScreenButton &button, Action action,
                                                                    int groupId, const CampaignMenu &menu,
                                                                    const char *iconName)
{
    ref_ptr<SoundTrigger> sound = g_gameSoundEffectsManager->GetSound(28);
    std::vector<ref_ptr<DlcCampaignGroup> > groups = getCampaignGroups(1);
    ref_ptr<DlcCampaignGroup> group;
    if (groupId != 0) {
        for (unsigned int i = 0; i < groups.size(); i++) {
            if (groupId == groups[i].pointer->m_id) {
                group = groups[i];
                break;
            }
        }
    }
    String title;
    String rollover;
    if (group.pointer != NULL) {
        title = localizedText(group.pointer->getTitle());
        rollover = localizedText(group.pointer->getTooltip());
    } else {
        title = localizedText(button.m_textKey);
        rollover = localizedText(button.m_rolloverKey);
    }
    String pressedTitle = title;
    auto pressed = [this, index, selectable, pressedTitle, action]() {
        selectPrimaryButton(index, selectable, pressedTitle, action);
    };
    m_primaryButtons[index] = new ButtonDrawableControlPanel(
        this, button.m_buttonRect, selectable, pressed, loadMenuImage(button.m_imageFileName.cString()),
        loadMenuImage(button.m_mouseUpBorderImageFileName.cString()),
        loadMenuImage(button.m_mouseDownBorderImageFileName.cString()),
        loadMenuImage(button.m_mouseOverBorderImageFileName.cString()), sound);
    m_primaryButtonTexts[index] = create_text(this, "", 0, 0, 0, 0, FontSetOf(9), true, true, false, -1, false);
    apply_text_colors(m_primaryButtonTexts[index].get());
    m_primaryButtonTexts[index].get()->set_fixed_position(button.m_textRect);
    m_primaryButtonTexts[index].get()->set_text(title.cString(), std::vector<TextFontChange>());
    m_primaryButtonTexts[index].get()->m_look.SetBackground(ui::g_nullDrawable.pointer);
    m_primaryButtonTexts[index].get()->m_handleMouseInput = 0;
    m_primaryButtons[index].get()->m_rolloverHelp = PanelHelp(rollover, 35);
    m_primaryButtonTexts[index].get()->set_colors(ui::Color(g_uiColors[ColorPreset::White]),
                                                  ui::Color(g_uiColors[ColorPreset::Black]));
    {
        ref_ptr<ui::Drawable> icon;
        Result result = ui::g_imageFactoryManager->CreateImage(
            FilePath(StoragePoint::TEXTURES, String("%s\\%s", "ui", iconName)).Resolve().cString(), icon);
        if (result)
            new DrawablePanel(m_primaryButtons[index].get(), ui::Rect(16, 82, 16, 16), icon);
    }
    if (group.pointer != NULL) {
        if (group.pointer->getSubscriptionState() < 3) {
            int shrink = menu.m_unavailableCampaignButtonShrinkDistance;
            const ui::Rect &rect = button.m_buttonRect;
            m_primaryButtons[index].get()->m_outline =
                ui::Rect(rect.x + shrink, rect.y + shrink, rect.width - shrink * 2, rect.height - shrink * 2);
            m_primaryButtonTexts[index].get()->set_colors(ui::Color(g_uiColors[ColorPreset::YellowCalm]),
                                                          ui::Color(g_uiColors[ColorPreset::Black]));
        } else {
            // TODO(decomp): the executable copies the text panel's own
            // rectangle (its +0xb8) over the button's outline here.
            m_primaryButtons[index].get()->m_outline = m_primaryButtonTexts[index].get()->m_rect;
        }
    }
    m_primaryButtonTexts[index].get()->set_font(g_fontManager->GetFont(0));
    return m_primaryButtons[index].get();
}

// 0x640450
// A primary button the layout does not define stops the game.
void CampaignMenuScreen::createPrimaryButtons(const CampaignMenu &menu)
{
    for (const CampaignMenuButtonDefinition &definition : s_primaryButtons) {
        String name(definition.name);
        std::vector<IconScreenButton>::const_iterator button = menu.m_primaryButtons.begin();
        std::vector<IconScreenButton>::const_iterator end = menu.m_primaryButtons.end();
        while (button != end && !(button->m_name == name))
            ++button;
        if (button == menu.m_primaryButtons.end())
            // The executable passes the String itself to the format (its first
            // word is the text); a String cannot go through "..." in the browser.
            FatalOnFailure(Result(0, "", 0, "Failed to find primary button definition. '%s'", name.cString()));
        m_primaryButtons[definition.index] =
            createPrimaryButton(definition.index, definition.selectable, *button, definition.action,
                                definition.groupId, menu, definition.iconName);
    }
}

// 0x640650, 0x63f2b0 (lambda), 0x63bfe0 (lambda)
// Lambda 0x63f2b0 0.128: the executable's
// std::function<void
// (long)> call reaches the body 0x63bfe0 out of line, this build expands it.
// Each line shows its campaign's banner (the fallback's without one) in a
// frame, its name, and the icon of the newest package it needs.
void CampaignMenuScreen::createCustomCampaignList(int unk)
{
    ui::TextStyle nameStyle;
    set_margins(true, 160, 60, 160, 60);
    ListPanel *list = create_list(ui::Rect(900, 40, 390, 600));
    list->m_extraLineHeight = 48;
    create_auto_scrollbar(list, 30);
    std::vector<ref_ptr<GameFileInfo> > files = g_campaignFileType.pointer->findCustomCampaigns(1);
    std::sort(files.begin(), files.end(), campaignOrder);
    for (const ref_ptr<GameFileInfo> &file : files) {
        const CampaignFileInfo *info = static_cast<const CampaignFileInfo *>(file.pointer);
        ref_ptr<ui::Drawable> banner;
        bool fallback = true;
        if (info->m_campaign.pointer->m_mod != NULL) {
            Result result = ui::g_imageFactoryManager->CreateImage(
                FilePath(StoragePoint::NONE,
                         info->m_campaign.pointer->m_mod->getDirectory(StoragePoint::NONE) + "\\resources\\_common\\"
                             + info->m_campaign.pointer->m_mapScreen.m_menuBannerFileName)
                    .Resolve()
                    .cString(),
                banner);
            if (result)
                fallback = false;
        }
        if (fallback)
            FatalOnFailure(ui::g_imageFactoryManager->CreateImage(
                FilePath((StoragePoint)17, String("custom-campaign-fallback\\textures\\icons\\banner.png"))
                    .Resolve()
                    .cString(),
                banner));
        ref_ptr<ui::Drawable> frame;
        FatalOnFailure(ui::g_imageFactoryManager->CreateImage(
            FilePath(StoragePoint::TEXTURES, String("ui\\campaign-menu\\campaigns\\normal.png")).Resolve().cString(),
            frame));
        ref_ptr<TextPanel::Line> line = list->create_line();
        ref_ptr<ui::LayeredDrawable> layers = new ui::LayeredDrawable(std::vector<ref_ptr<ui::Drawable> >());
        layers.pointer->AddDrawable(banner.pointer);
        layers.pointer->AddDrawable(frame.pointer);
        ref_ptr<ui::TextDrawable> nameText =
            new ui::TextDrawable(nameStyle, g_fontManager->GetFont(9), info->m_campaign.pointer->m_name, 0);
        nameText.pointer->m_flags = 0x10;
        ref_ptr<ui::AbsolutePositionDrawable> placedName =
            new ui::AbsolutePositionDrawable(ref_ptr<ui::Drawable>(nameText.pointer), ui::Rect(48, 8, -64, 0));
        layers.pointer->AddDrawable(placedName.pointer);
        line.pointer->m_columns[0].pointer->set_background(ref_ptr<ui::Drawable>(layers.pointer));
        line.pointer->set_data(ref_ptr<RefCounted>(file.pointer));
        ref_ptr<GameDataSet> dataSet;
        for (const ref_ptr<DlcPackage> &package : file.pointer->m_packages) {
            ref_ptr<GameDataSet> other = package.pointer->m_dataSet;
            if (dataSet.pointer == NULL || other.pointer->m_id > dataSet.pointer->m_id)
                dataSet = other;
        }
        ref_ptr<ui::Drawable> icon;
        if (dataSet.pointer != NULL)
            icon = dataSet.pointer->GetDLCIcon(1, 0);
        ref_ptr<ui::AbsolutePositionDrawable> placedIcon =
            new ui::AbsolutePositionDrawable(icon, ui::Rect(-108, -18, 0, 0));
        layers.pointer->AddDrawable(placedIcon.pointer);
    }
    list->m_onRelease = [this, list](int) {
        ref_ptr<TextPanel::Line> line = list->get_selected_line();
        ref_ptr<CampaignFileInfo> info = line.pointer->get_data<CampaignFileInfo>();
        ref_ptr<Campaign> campaign = info.pointer->m_campaign;
        if (DlcPackage::providesAll(DlcPackage::GetAll(3), campaign.pointer->m_dependencies))
            startCustomCampaign(campaign);
        else
            promptPackagesFromStore(this, campaign.pointer->m_dependencies);
    };
}

// 0x6412c0
// 0.819 with FontSetOf (textpanel.h), as
// createPrimaryButton above (states numbered apart already; not chased).
void CampaignMenuScreen::createControls()
{
    m_selected = 0xff;
    OmJson json;
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Load Campaign Menu screen from json file..."); // :149
    Result result = loadJsonFile(
        FilePath(StoragePoint::TEXTURES, String("%s\\campaign-screen.json", "ui\\campaign-menu")).Resolve(), json);
    if (!result) {
        g_log->log(__FILEW__, __LINE__, "Main", true, "  Fatal JSON failure: %s", // :158
                   result.description().c_str());
        FatalOnFailure(result);
    }
    OmJson member = json.getMember(String("CampaignMenu"));
    CampaignMenu menu;
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Read Reflected Campaign Menu screen..."); // :166
    result = g_reflectRegistry->find(typeid(CampaignMenu))->read(member, &menu);
    if (!result) {
        g_log->log(__FILEW__, __LINE__, "Main", true, "  Fatal Reflection Read: %s", // :170
                   result.description().c_str());
        FatalOnFailure(result);
    }
    ref_ptr<ui::Drawable> background;
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Campaign Menu a..."); // :176
    set_background_mode(3);
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Campaign Menu b..."); // :180
    {
        Result loaded = ui::g_imageFactoryManager->CreateImage(
            FilePath(StoragePoint::TEXTURES, String("%s\\%s", "ui\\campaign-menu", menu.m_backgroundImageName.cString()))
                .Resolve()
                .cString(),
            background);
        loaded.inspected = true;
    }
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Campaign Menu c..."); // :187
    m_background = background;
    unk_0x200 = false;
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Campaign Menu d..."); // :192
    g_commHandler->m_commandLog.init();
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Campaign Menu e..."); // :195
    m_rolloverHelp = PanelHelp(String(localizedText("CAMPAIGN_MENU_INSTRUCTIONS_ROLLOVER")), 35);
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Campaign Menu f..."); // :198
    ref_ptr<ui::BevelledBorder> border = new ui::BevelledBorder(ui::BevelledBorder::In2, GetBevelColors());
    createPrimaryButtons(menu);
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Campaign Menu g..."); // :206
    set_draw_bevel(false);
    PlayerProfiles *profiles = g_playerProfileManager->m_profiles.pointer;
    String playerName = profiles->m_profiles[profiles->m_current].pointer->m_name;
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Campaign Menu j..."); // :213
    m_officialTitle = create_text(this, "", 224, 25, 552, 36, FontSetOf(1), true, false, false, -1, false);
    apply_text_colors(m_officialTitle.get());
    m_officialTitle.get()->set_text(localizedText("CAMPAIGN_MENU_OFFICIAL_TITLE"), std::vector<TextFontChange>());
    m_communityTitle = create_text(this, "", 830, 25, 340, 36, FontSetOf(1), true, false, false, -1, false);
    apply_text_colors(m_communityTitle.get());
    m_communityTitle.get()->set_text(localizedText("CAMPAIGN_MENU_COMMUNITY_TITLE"), std::vector<TextFontChange>());
    m_helpText = create_text(this, "", 690, 660, 450, 120, FontSetOf(11), false, false, true, -1, false);
    apply_text_colors(m_helpText.get());
    set_help_text(m_helpText.get(), true);
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Campaign Menu created."); // :229
}

// 0x642410
int CampaignMenuScreen::handle_update()
{
    return StyledPanel::handle_update();
}

// 0x642420, 0x63f330 (lambda)
void CampaignMenuScreen::goBack()
{
    QueueMainThreadCall([] {
        g_screenStack->push("Main Menu");
        g_panelSystem->deletePanel("Campaign Menu");
    });
}

// 0x6424b0
void CampaignMenuScreen::openGroup()
{
    int groupId = s_primaryButtons[m_selected].groupId;
    std::vector<ref_ptr<DlcCampaignGroup> > groups = getCampaignGroups(1);
    if (groupId == 0)
        return;
    for (unsigned int i = 0; i < groups.size(); i++) {
        DlcCampaignGroup *group = groups[i].pointer;
        if (groupId != group->m_id)
            continue;
        ref_ptr<DlcCampaignGroup> held(group);
        if (group->getSubscriptionState() >= 3) {
            g_screenStack->push(group->createScreen());
            return;
        }
        ref_ptr<DlcPackage> package = group->m_package;
        std::vector<ref_ptr<DlcPackage> > packages(&package, &package + 1);
        promptPackagesFromStore(this, packages);
    }
}

// 0x642650
void CampaignMenuScreen::selectPrimaryButton(int index, int selectable, const String &title, Action action)
{
    m_selected = index;
    (this->*action)();
}


// 0x642670, 0x63e1c0 (lambda), 0x63e750 (lambda), 0x63f320 (lambda)
// The campaign's own menu: an icon screen of its scenarios the player may
// play. A campaign with a name first has the scenarios its map screen
// unlocks marked as begun in the profile's progress. Each icon is placed
// where the map screen's data puts it, with its texts and border pictures;
// past those, the icons stand in rows of six, named after their files
// without the scenario's extensions, with the fallback's pictures and
// background. The pictures come from the mod the campaign is in, else from
// the fallback's folder. A press makes its scenario's server (a failure is
// shown) and plays its intro steps: the music stopped, its movie when
// there is one, the mission's screen; then the game starts at the
// profile's campaign difficulty (a failure resets the comm handler and is
// shown, the screen popped when it is closed).
// 0.71 (a screen; the press 0.79, the start 0.90): the calls and their
// arguments are the executable's in order; the frame's slots differ, and
// the executable keeps the name's copy and the scenario's in the press
// under flags, as conditional temporaries, which this build does not.
// TODO(decomp): the executable value-initialises the screen's layout and
// each button (zeroes them before their constructors), which their
// user-written constructors here do not.
void CampaignMenuScreen::startCustomCampaign(const ref_ptr<Campaign> &campaign)
{
    PlayerProfiles *profiles = g_playerProfileManager->m_profiles.pointer;
    PlayerProfile *profile = profiles->m_profiles[profiles->m_current].pointer;
    CampaignProgress *progress = NULL;
    if (String(campaign.pointer->m_name).m_Length > 0) {
        progress = profile->m_campaignProgressList.getProgress(campaign.pointer);
        if (progress != NULL) {
            for (int i = 0; i < campaign.pointer->m_mapScreen.m_unlockedScenarios
                            && i < (int)campaign.pointer->m_scenarios.size();
                 i++) {
                ref_ptr<CampaignScenario> scenario = campaign.pointer->m_scenarios[i];
                profile->m_campaignProgressList.markMissionWon(scenario.pointer);
            }
        }
    }
    int count = campaign.pointer->m_scenarios.size();
    if (progress != NULL)
        count = progress->unlockedScenarios();

    IconScreen screen;
    screen.m_titleLabel = LabelStyle(LocalizedString(campaign.pointer->m_name), ui::Rect(0, 0, m_rect.width, 100),
                                     ui::TextStyle(), g_fontManager->GetFont(1), ui::Alignment::Horizontal::Center,
                                     ui::Alignment::Vertical::Center, false);
    screen.m_rolloverTextPanelRect = ui::Rect(150, 595, 350, 150);
    screen.m_backgroundImageFileName = campaign.pointer->m_mapScreen.m_backgroundImageFileName;
    std::vector<IconScreenButton> buttons;
    for (int i = 0; i < count; i++) {
        ref_ptr<CampaignScenario> scenario = campaign.pointer->m_scenarios[i];
        IconScreenButton button;
        button.m_labelHorizontalAlignment = ui::Alignment::Horizontal::Center;
        const MapScreenData &map = campaign.pointer->m_mapScreen;
        if ((unsigned int)i < map.m_buttonPlacementInfo.size()) {
            ScenarioMapData placement = map.m_buttonPlacementInfo[i];
            button.m_name = placement.m_scenarioName;
            button.m_buttonRect = ui::Rect(placement.m_x, placement.m_y, 94, 97);
            button.m_textRect = ui::Rect(placement.m_x - 42, placement.m_y + 100, 162, 64);
            button.m_mouseUpBorderImageFileName = map.m_mouseUpBorderImageFileName;
            button.m_mouseDownBorderImageFileName = map.m_mouseDownBorderImageFileName;
            button.m_mouseOverBorderImageFileName = map.m_mouseOverBorderImageFileName;
            button.m_textKey = LocalizedString(placement.m_scenarioName);
            button.m_rolloverKey = LocalizedString(placement.m_rolloverDetails);
        } else {
            String name = scenario.pointer->m_name;
            name.ReplaceAll(".scn", "", true);
            name.ReplaceAll(".scx", "", true);
            name.ReplaceAll(".scx2", "", true);
            name.ReplaceAll(".aoe2scenario", "", true);
            button.m_name = name;
            int column = i % 6;
            int row = i / 6;
            button.m_buttonRect = ui::Rect(column * 164 + 222, row * 196 + 128, 94, 97);
            button.m_textRect = ui::Rect(column * 164 + 180, row * 196 + 228, 162, 64);
            button.setMouseUpBorderImageFileName(String("textures\\icons\\fallback_up.png"));
            button.setMouseDownBorderImageFileName(String("textures\\icons\\fallback_down.png"));
            button.setMouseOverBorderImageFileName(String("textures\\icons\\fallback_hover.png"));
            button.m_textKey = LocalizedString(name);
            button.m_rolloverKey = LocalizedString(String(""));
            screen.setBackgroundImageFileName(String("textures\\backgrounds\\fallback_campaign_render.jpg"));
        }
        buttons.push_back(button);
    }

    auto onPick = [campaign, profile, this](unsigned int index) {
        if (String(campaign.pointer->m_name).m_Length > 0)
            profile->m_campaignProgressList.m_lastCampaignName = campaign.pointer->getName();
        ref_ptr<RefCounted> server;
        Result result = campaign.pointer->createScenarioServer(&server, index);
        if (!result) {
            popupOKDialog(result.description().c_str(), NULL, std::function<void()>());
        } else {
            std::vector<ref_ptr<SequenceItem> > items;
            items.push_back(ref_ptr<SequenceItem>(new StopMusic()));
            bool hasMovie;
            {
                ref_ptr<TribeScenario> scenario = static_cast<ScenarioServer *>(server.pointer)->m_scenario;
                hasMovie = MovieProgramMode::LocateMovie(scenario.pointer->m_movie.cString(), NULL);
            }
            if (hasMovie)
                items.push_back(ref_ptr<SequenceItem>(new MovieSequenceItem(
                    static_cast<ScenarioServer *>(server.pointer)->getScenario().pointer->m_movie)));
            items.push_back(ref_ptr<SequenceItem>(new MissionScreenSequenceItem(
                static_cast<ScenarioServer *>(server.pointer)->getScenario())));
            ref_ptr<Sequencer> sequencer(new Sequencer(items, std::shared_ptr<void>()));
            sequencer.pointer->start([sequencer, server, profile, this]() {
                ref_ptr<GameOptions> options = static_cast<ScenarioServer *>(server.pointer)->createGameOptions(
                    profile->mrefCampaignDifficulty, g_registryOptions->getNumberOption(19) != 0);
                {
                    ref_ptr<GameFileInfo> noSavedGame;
                    m_game->comm_handler->applyGameOptions(options, noSavedGame, false);
                }
                Result result = g_game->startGame();
                if (!result) {
                    m_game->comm_handler->resetForNewGame();
                    g_screenStack->getTop()->popupOKDialog(result.description().c_str(), NULL,
                                                           [this]() { g_screenStack->pop(); });
                }
            });
        }
    };
    g_screenStack->push(new IconScreenPanel(
        screen, buttons,
        campaign.pointer->m_mod != NULL
            ? FilePath(StoragePoint::NONE, campaign.pointer->m_mod->getDirectory(StoragePoint::NONE) + "\\resources\\_common")
            : FilePath((StoragePoint)17, String("custom-campaign-fallback")),
        onPick,
        ref_ptr<DataExchange<ref_ptr<const Difficulty> > >(new DataExchangeFx<ref_ptr<const Difficulty> >(
            [profile](const ref_ptr<const Difficulty> &difficulty) { profile->mrefCampaignDifficulty = difficulty; },
            [profile]() { return profile->mrefCampaignDifficulty; }))));
}

// 0x63d8e0
template
void ReflectClass<CampaignMenu>::addMember<int>(String name, void (CampaignMenu::*set)(const int &),
    int &(CampaignMenu::*get)(), const int &(CampaignMenu::*getConst)() const);

// 0x63da30
template
void ReflectClass<CampaignMenu>::addMember<std::vector<IconScreenButton> >(String name,
    void (CampaignMenu::*set)(const std::vector<IconScreenButton> &),
    std::vector<IconScreenButton> &(CampaignMenu::*get)(),
    const std::vector<IconScreenButton> &(CampaignMenu::*getConst)() const);

// 0x63db80
template
void ReflectClass<CampaignMenu>::addMember<String>(String name, void (CampaignMenu::*set)(const String &),
    String &(CampaignMenu::*get)(), const String &(CampaignMenu::*getConst)() const);

// 0x63bc70
// A button read by the registry's reader of its reflected class (the
// instance lies in game/game.cpp's span, after its methods). Nothing reads
// a campaign menu from a stream.
template
Result SRead<IconScreenButton>(const char *file, int line, const char *expression, Stream *stream,
                               IconScreenButton *value);

// 0x63bd50
// And written by the registry's writer.
template
Result SWrite<IconScreenButton>(const char *file, int line, const char *expression, Stream *stream,
                                const IconScreenButton *value);

// 0x63ea20
// Each element through the SRead of a reflected class (0x63bc70).
template
Result StreamSerializer<std::vector<IconScreenButton> >::Read(Stream *stream, std::vector<IconScreenButton> *values);

// 0x63edc0
// Each element through the registry's writer of the type (0x63bd50).
template
Result StreamSerializer<std::vector<IconScreenButton> >::Write(Stream *stream, std::vector<IconScreenButton> *values);

// 0x63f810
template
void *ReflectClass<CampaignMenu>::create();

// 0x641f80 (folded with the other classes' int members')
template
String ClassMember<CampaignMenu, int>::describe(void *pObject) const;

// 0x642040 (also MainMenu's)
template
String ClassMember<CampaignMenu, std::vector<IconScreenButton> >::describe(void *pObject) const;

// 0x6422e0 (also MainMenu's)
template
String ClassMember<CampaignMenu, std::vector<IconScreenButton> >::describeValue(void *pObject) const;

// 0x6423f0
template
const std::type_info &ClassMember<CampaignMenu, std::vector<IconScreenButton> >::getTypeInfo() const;

// 0x642400
template
const std::type_info &ReflectClass<CampaignMenu>::getTypeInfo() const;

// 0x6437e0 (also MainMenu's)
template
Result ClassMember<CampaignMenu, std::vector<IconScreenButton> >::read(const OmJson &json, void *pObject) const;

// 0x643850 (also MainMenu's)
template
Result ClassMember<CampaignMenu, std::vector<IconScreenButton> >::read(Stream *pS, void *pObject) const;

// 0x6438c0
template
Result Serializer<std::vector<IconScreenButton> >::read(const OmJson &json, std::vector<IconScreenButton> &values);

// 0x643c10 (engine/reflect/reflect.h's, kept out of line here)
template
Result Serializer<IconScreenButton>::read(const OmJson &json, IconScreenButton &value);

// 0x643c70
void registerCampaignMenu()
{
    g_reflectRegistry->add(new ReflectClass<CampaignMenu>("CampaignMenu"));
    reflectMember("CampaignMenu", "BackgroundImageName", &CampaignMenu::setBackgroundImageName,
                  &CampaignMenu::getBackgroundImageName, &CampaignMenu::getBackgroundImageName);
    reflectMember("CampaignMenu", "PrimaryButtons", &CampaignMenu::setPrimaryButtons, &CampaignMenu::getPrimaryButtons,
                  &CampaignMenu::getPrimaryButtons);
    reflectMember("CampaignMenu", "UnavailableCampaignButtonShrinkDistance",
                  &CampaignMenu::setUnavailableCampaignButtonShrinkDistance,
                  &CampaignMenu::getUnavailableCampaignButtonShrinkDistance,
                  &CampaignMenu::getUnavailableCampaignButtonShrinkDistance);
}

// 0x644090 (also MainMenu's)
template
Result ClassMember<CampaignMenu, std::vector<IconScreenButton> >::write(OmJson &json, void *pObject) const;

// 0x644100 (also MainMenu's)
template
Result ClassMember<CampaignMenu, std::vector<IconScreenButton> >::write(Stream *pS, void *pObject) const;
