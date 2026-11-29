// mainmenuscreen.cpp: the main menu (mainmenuscreen.h).
//
// Original path: game/ui/mainmenuscreen.cpp, the path its log calls pass
// (0x9d68d0). The unit runs from about 0x6e00e0 (the std::function
// implementations' helpers, then the instances of the file's templates:
// addHandles at 0x6e05c0, the reflection's for MainMenu from 0x6e06b0) to
// about 0x6eb8a0, where the instances of
// engine/serialize/serializers/stdserializer.h begin. Its statics, in the
// order of their static initialisers (438 to 442): the two texts of the
// option that records the campaign games (0xaae248, a header's: see there),
// the scroll speed's scale (0xaf3ee0, also a header's), the table of the
// options' check boxes (0xaf3ef8) and that of the primary buttons
// (0xaf3eec). The compiler emits a file's static initialisers in the order
// of their names (??__E<name>@@YAXXZ), and these names sort as the
// executable has them (0x422f60 the check boxes, 0x423580 the primary
// buttons, 0x4236c0 and 0x423720 the texts, 0x423780 the scale).
//
// Partly reconstructed: what the main menu runs on its way to the screen and
// to the standard game. Written here: the screen's constructor and
// destructor, the list of buttons beside it (SubMenu), the loading of the
// layout, the primary buttons, the expansions' banners, the panel of
// options and the options' functions that are a few lines, the work of a
// frame, the focus, the actions, the single player's list and the standard
// game's button, and the registration of MainMenu with the reflection. The
// names of the menu's actions and of the options' functions are ours and do
// not follow the order of the decorated names (it is not known how the
// original named them).
// Not reconstructed yet:
//   0x6e00e0 to 0x6e05c0   the std::function implementations' helpers and
//                          the static table's construction (the compiler's)
//   0x6e2260 to 0x6e24a0   the destructors of the lambdas and of the
//                          vectors of handles (the compiler's)
//   0x6e3360               the lobbies' screen (the multiplayer list's,
//                          behind the Steam log-on test: offline, never
//                          reached)
//   0x6e2ba0 (std::vector<ui::Position>'s assignment), 0x6e4850 (its
//                          reserve), 0x6e4b80 (the button table's _Tidy),
//                          0x6e4be0 (the copy of handles from an
//                          initializer_list): the library's (the
//                          screen's deleting destructor, 0x6e37c0, is
//                          claimed on the destructor's comment)
//   0x6e8640 (a multiplayer saved game chosen), 0x6e8c00, 0x6e8d70, 0x6e90c0, 0x6e9210, 0x6e9380,
//   0x6e95f0, 0x6e9ed0, 0x6ea520, 0x6ea990,
//   0x6eb1a0 to 0x6eb320   the other primary buttons' actions and their
//                          helpers, the multiplayer list's wait (0x6ea990)
//   0x6e8c80, 0x6e8e80, 0x6e8f50, 0x6e9290, 0x6e9320, 0x6e9900, 0x6e9940,
//   0x6e99f0, 0x6e9a10, 0x6e9a40, 0x6ea4f0   the options' functions that
//                          are more than a few lines or call what is not
//                          declared yet: the player names' dialogs, the
//                          hotkeys' screen, the volumes, the language, the
//                          player colours, the choice of a player, the
//                          audio taunts (mainmenuscreen.h says which is
//                          which; in the browser each is a stop, reached
//                          only when the player touches its option)
//   0x6e87e0, 0x6e8a90, 0x6eaef0, 0x6eb7c0, 0x6eb830   the members'
//                          describe and write (the reflection's writers)

#include "game/ui/mainmenuscreen.h"

#include <stddef.h>
#include <stdlib.h>

#include <array>
#include <functional>
#include <initializer_list>
#include <typeinfo>
#include <vector>

#include <windows.h>

#include "Decomp/Placeholders.h"
#include "engine/core/errors.h"
#include "engine/core/handleobject.h"
#include "engine/core/mainthread.h"
#include "engine/core/log.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/json/json.h"
#include "engine/localization/localizationmanager.h"
#include "engine/reflect/pending.h"
#include "engine/reflect/reflect.h"
#include "engine/render/drawsystem.h"
#include "engine/render/mousepointer.h"
#include "engine/render/shape.h"
#include "engine/result.h"
#include "engine/sound/staticsoundtrigger.h"
#include "engine/strings/stringlist.h"
#include "engine/strings/strings.h"
#include "engine/ui/bevelledborder.h"
#include "engine/ui/buttondrawablecontrolpanel.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/drawable.h"
#include "engine/ui/drawablepanel.h"
#include "engine/ui/dropdownpanel.h"
#include "engine/ui/imagefactory.h"
#include "engine/ui/listpanel.h"
#include "engine/ui/nulldrawable.h"
#include "engine/ui/panel.h"
#include "engine/ui/panelsystem.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/screenstack.h"
#include "engine/ui/scrollbarpanel.h"
#include "engine/ui/styledpanel.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/textstyle.h"
#include "game/basegame.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/comm/providers/icomm_stats.h"
#include "game/comm/commstatejoingame.h"
#include "game/dlc/dlcpackage.h"
#include "game/dlc/gameversionmanager.h"
#include "game/filetypes/gamefiletype.h"
#include "game/game.h"
#include "game/dlc/dlccampaign.h"
#include "game/settings/gameoptions.h"
#include "game/ui/aboutdialog.h"
#include "tchat.h"
#include "taunts.h"
#include "game/settings/gameoptions.h"
#include "game/settings/playerprofile.h"
#include "game/settings/playerprofilemanager.h"
#include "game/settings/playerprofiles.h"
#include "game/ui/campaignmenuscreen.h"
#include "changescenariodependencies.h"
#include "game/filetypes/scenario/scenariofiletype.h"
#include "game/ui/scenariocreatedialog.h"
#include "game/ui/gamesetupscreen/gamesetupscreen.h"
#include "game/filetypes/savegame/multiplayersavegamefiletype.h"
#include "game/filetypes/savegame/singleplayersavegamefiletype.h"
#include "game/ui/filescreen.h"
#include "game/ui/historyscreen.h"
#include "game/ui/hotkeyscreen.h"
#include "game/ui/modmanagerscreen.h"
#include "game/ui/playerprofilenamedialog.h"
#include "game/sound/gamemusicmanager.h"
#include "game/sound/gamesoundeffectsmanager.h"
#include "keptoutofline.h"
#include "scrollspeedscale.h"

// Not reconstructed yet.

// The years of the copyright (0xaad400, the first of a table of texts of
// another file: "1997-2016").
extern const char *g_microsoftCopyrightYears;

// Defined here.

// One check box of the options: its title and its rollover help (texts of
// the language, by their keys), and what it sets when it is checked or
// cleared. 0x2c bytes.
struct CheckBoxDefinition {
    CheckBoxDefinition(const LocalizedString &title, const LocalizedString &rollover,
                       MainMenuScreen::Setter setter);              // 0x6e0ae0

    LocalizedString title;                  // +0x0
    LocalizedString rollover;               // +0x14
    MainMenuScreen::Setter setter;          // +0x28
};

// One primary button: its index in the screen's, its name in the layout,
// whether it stays pressed while its list is shown, and its action. 16 bytes.
struct PrimaryButtonDefinition {
    int index;
    const char *name;
    int selectable;
    MainMenuScreen::Action action;
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(CheckBoxDefinition, rollover) == 0x14, "");
static_assert(offsetof(CheckBoxDefinition, setter) == 0x28, "");
static_assert(sizeof(CheckBoxDefinition) == 0x2c, "");
#endif

// A help assigned as the executable assigns it: made, then copied in
// (String's copy assignment, 0x432970), never moved.
template <class T>
static __forceinline void copyAssign(T &to, const T &from)
{
    to = from;
}

// 0x4236c0 (static initialiser 438)
// The texts of the option that records the campaign games (0xaae248 and
// 0xaae25c; the static initialisers 438 and 439 write their keys, the rest
// of them is in the executable's data). They are a header's: another file
// has its own copies of them (0xaab85c on; the static initialisers 113 and
// 114). The header is not known yet, so they are defined here.
static LocalizedString s_recordCampaignGames("REGISTRY_OPTIONS_RECORD_CAMPAIGN_GAMES");
// 0x423720 (static initialiser 439)
static LocalizedString s_recordCampaignGamesRollover("REGISTRY_OPTIONS_RECORD_CAMPAIGN_GAMES_ROLLOVER");

// 0x423780 (static initialiser 440)
// The scroll speed's scale (0xaf3ee0; the static initialiser 440).
static ScrollSpeedScale s_scrollSpeed;

// 0x422f60 (static initialiser 441)
// The options' check boxes (0xaf3ef8; the static initialiser 441), in two
// columns of five.
static CheckBoxDefinition s_checkBoxes[10] = {
    {"OPTIONS_TAUNT", "OPTIONS_TAUNT_ROLLOVER", &MainMenuScreen::setAudioTaunts},
    {"OPTIONS_GARRISONING", "OPTIONS_GARRISONING_ROLLOVER", &MainMenuScreen::setAltKeyGarrisoning},
    {"OPTIONS_TWO_BUTTON_MOUSE", "OPTIONS_TWO_BUTTON_MOUSE_ROLLOVER", &MainMenuScreen::setTwoButtonMouse},
    {"OPTIONS_PLAYER_COLORS", "OPTIONS_PLAYER_COLORS_ROLLOVER", &MainMenuScreen::setUniquePlayerColors},
    {"OPTIONS_VSYNC", "OPTIONS_VSYNC_ROLLOVER", &MainMenuScreen::setVerticalSync},
    {"OPTIONS_MOUSECLAMP", "OPTIONS_MOUSECLAMP_ROLLOVER", &MainMenuScreen::setMouseClamp},
    {"OPTIONS_SHADOWAA", "OPTIONS_SHADOWAA_ROLLOVER", &MainMenuScreen::setShadowAntialiasing},
    {"OPTIONS_RMBSCROLL", "OPTIONS_RMBSCROLL_ROLLOVER", &MainMenuScreen::setRightButtonScrolling},
    {"OPTIONS_RENDER3DWATER", "OPTIONS_RENDER3DWATER_ROLLOVER", &MainMenuScreen::setRender3dWater},
    {s_recordCampaignGames, s_recordCampaignGamesRollover, &MainMenuScreen::setRecordCampaignGames},
};

// 0x423580 (static initialiser 442)
// The primary buttons (0xaf3eec; the static initialiser 442).
static std::vector<PrimaryButtonDefinition> s_primaryButtons = {
    {0, "about", 0, &MainMenuScreen::openAbout},
    {1, "single-player", 1, &MainMenuScreen::showSinglePlayer},
    {2, "multi-player", 1, &MainMenuScreen::showMultiplayer},
    {5, "tutorial", 0, &MainMenuScreen::startTutorial},
    {4, "history", 0, &MainMenuScreen::showHistory},
    {7, "options", 1, &MainMenuScreen::openOptions},
    {8, "mod-manager", 0, &MainMenuScreen::showModManager},
    {3, "map-editor", 1, &MainMenuScreen::showScenarioEditor},
    {6, "exit", 0, &MainMenuScreen::quit},
};

// The text of a number in the language, or "" (written out as the other
// files have it; the original's helper is not known).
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
// number, or of its key ("" for none).
static inline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    if (text.m_id != -2)
        return StyledPanel::GetString(text.m_id);
    if (text.m_keyOrText.Length() == 0)
        return "";
    return localizedText(text.m_keyOrText.cString());
}

// The same as the options have it: the text of a number is looked up in the
// language too, not in the string tables.
static inline const char *localizedOptionText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    if (text.m_id != -2)
        return localizedText(text.m_id);
    if (text.m_keyOrText.Length() == 0)
        return "";
    return localizedText(text.m_keyOrText.cString());
}

// The screens and dialogs the menu opens that are not written yet (each a
// stop in the browser when it is reached): by RTTI, with their sizes.
class MultiPlayerCreateDialog : public DialogPanel { // 0x280 bytes, 0x6f43b0
public:
    MultiPlayerCreateDialog(Panel *parent, PlayerProfile *profile);
    char unk_0x248[0x280 - 0x248];
};
class CampaignEditorScreen : public ScreenPanel { // 0x298 bytes, 0x6a4260
public:
    CampaignEditorScreen();
    char unk_0x27c[0x298 - 0x27c];
};
// The lobbies' screen for the profile in use (0x6e3360), the editor's map
// screen (0x6ffdc0).
void FUN_006e3360();
void FUN_006ffdc0(int unused);

// What a function of a panel is set with: the panels' setters (inline, as
// ButtonPanel::set_on_click is; the other panels' headers do not declare
// theirs yet) take the function the caller makes of a lambda, and copy it
// (std::function's copy assignment, 0x4667c0).
template <class Function>
struct FunctionType {
    typedef Function type;
};
template <class Function>
static inline void setFunction(Function &member, const typename FunctionType<Function>::type &function)
{
    member = function;
}

// Adds handles of objects to a list of handles (what showOptions shows).
template <class T>
void addHandles(std::vector<Handle<T> > &handles, std::initializer_list<T *> objects)
{
    for (T *object : objects)
        handles.push_back(Handle<T>(object));
}

// 0x6dfd40
// A position read by its reader (game/ui/iconscreenpanel.cpp's 0x6d39d0).
template
Result SRead<ui::Position>(const char *file, int line, const char *expression, Stream *stream, ui::Position *value);

// 0x6dfe00
// And written by its writer.
template
Result SWrite<ui::Position>(const char *file, int line, const char *expression, Stream *stream,
                            const ui::Position *value);

// 0x6e05c0
template
void addHandles<Panel>(std::vector<Handle<Panel> > &handles, std::initializer_list<Panel *> objects);

// 0x6e06b0
template
void ReflectClass<MainMenu>::addMember<std::vector<IconScreenButton> >(String name,
    void (MainMenu::*set)(const std::vector<IconScreenButton> &), std::vector<IconScreenButton> &(MainMenu::*get)(),
    const std::vector<IconScreenButton> &(MainMenu::*getConst)() const);

// 0x6e0800
template
void ReflectClass<MainMenu>::addMember<std::vector<ui::Position> >(String name,
    void (MainMenu::*set)(const std::vector<ui::Position> &), std::vector<ui::Position> &(MainMenu::*get)(),
    const std::vector<ui::Position> &(MainMenu::*getConst)() const);

// 0x6e0950
template
void ReflectClass<MainMenu>::addMember<String>(String name, void (MainMenu::*set)(const String &),
    String &(MainMenu::*get)(), const String &(MainMenu::*getConst)() const);

// 0x6e0ae0
CheckBoxDefinition::CheckBoxDefinition(const LocalizedString &title, const LocalizedString &rollover,
                                       MainMenuScreen::Setter setter)
    : title(title), rollover(rollover), setter(setter)
{
}

// 0x6e0c30, 0x6e45f0 (lambda)
// 0.854 with FontSetOf (textpanel.h): the four font
// set temporaries match the executable's states; the exception states
// after the options' creation are numbered apart (not chased).
// The layout is read from the default skin's main-menu.json, or a mod's;
// when a mod's cannot be read the default one is, and a message says so once
// the menu is made. Without a layout the game cannot go on.
// Same 0.855 with the rollover help copied in (as the
// executable does: PanelHelp's constructor and copyAssign): the same callees
// (compare.py's call check agrees); what differs is mostly the frame's
// slots and the order of blocks. Not examined further (TODO(decomp)).
// This build's frame is 0x18 bytes deeper (every slot below
// -0x4c sits 0x18 lower); besides that only the first load's test differs
// (the executable makes `failure != 0` with setne and tests the mod's name
// length with jbe): written so through a local helper and `Length() > 0`,
// 0.857, not kept for so little.
MainMenuScreen::MainMenuScreen(unsigned long long lobbyId)
    : ScreenPanel("Main Menu"),
      m_joinGame(NULL),
      m_music(0),
      m_optionsTitle()
{
    setup("main", 50089, 0);
    m_selected = 0xff;
    m_joinGame = new CommStateJoinGame(g_commHandler, lobbyId, [this](const Result &result) {
        if (!result)
            popupOKDialog(result.description().c_str(), NULL, std::function<void()>());
    });
    MainMenu mainMenu;
    ModPackage mod;
    String errorText;
    String jsonPath = g_modManager->getFilePath(
        StoragePoint::TEXTURES, String("%s\\main-menu.json", "ui\\main-menu\\default"), reinterpret_cast<int>(&mod));
    Result result = loadMainMenu(jsonPath, &mainMenu);
    if (!result) {
        if (mod.m_name.Length() != 0) {
            g_log->log(__FILEW__, __LINE__, "Main", true, // :227
                       "  Failed to load modded Main Menu, attempting load of default Main Menu");
            errorText = String(localizedText("MAIN_MENU_JSON_FAILED"), mod.m_name, result.description().c_str());
            result = loadMainMenu(g_modManager->getFilePathInMod(StoragePoint::TEXTURES,
                                                             String("%s\\main-menu.json", "ui\\main-menu\\default"),
                                                             0, 0),
                                  &mainMenu);
        }
        if (!result) {
            g_log->log(__FILEW__, __LINE__, "Main", true, "  Fatal Main Menu load"); // :242
            FatalOnFailure(result);
        }
    }
    ref_ptr<ui::Drawable> background;
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Main Menu a..."); // :249
    set_background_mode(3);
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Main Menu b..."); // :253
    {
        Result loaded = ui::g_imageFactoryManager->CreateImage(
            FilePath(StoragePoint::TEXTURES,
                     String("%s\\%s", "ui\\main-menu\\default", mainMenu.m_backgroundImageName.cString()))
                .Resolve()
                .cString(),
            background);
        loaded.inspected = true;
    }
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Main Menu c..."); // :263
    m_background = background;
    unk_0x200 = false;
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Main Menu d..."); // :268
    g_commHandler->m_commandLog.init();
    SetLabelColors(ui::Color(g_uiColors[ColorPreset::Black]), ui::Color(g_uiColors[ColorPreset::Black]));
    SetLabelStyle(ui::TextStyle::Normal);
    String versionText = g_gameVersionManager->getVersionText();
    m_versionText = create_text(this, versionText.cString(), 375, 720, 250, 20, FontSetOf(10), true, false, false, -1,
                                false);
    apply_text_colors(m_versionText.get());
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Main Menu e..."); // :280
    copyAssign<PanelHelp>(m_rolloverHelp, PanelHelp(String(localizedText(1006), g_microsoftCopyrightYears), 35));
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Main Menu f..."); // :305
    ref_ptr<ui::BevelledBorder> border = new ui::BevelledBorder(ui::BevelledBorder::In2, GetBevelColors());
    createPrimaryButtons(mainMenu);
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Main Menu g..."); // :313
    createDlcBanners(mainMenu);
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Main Menu h..."); // :315
    set_draw_bevel(false);
    PlayerProfiles *profiles = g_playerProfileManager->m_profiles.pointer;
    String playerName = profiles->m_profiles[profiles->m_current].pointer->m_name;
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Main Menu i..."); // :325
    m_playerNameText = create_text((const char *)NULL, ui::Rect(823, 78, 250, 40), FontSetOf(11));
    m_playerNameText.get()->set_column_alignment(0, 0);
    m_playerNameText.get()->set_line_spacing(-3);
    apply_text_colors(m_playerNameText.get());
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Main Menu j..."); // :335
    m_titleText = create_text(this, "", 782, 20, 344, 36, FontSetOf(1), true, false, false, -1, false);
    apply_text_colors(m_titleText.get());
    createOptions();
    showOptions(false);
    m_helpText = create_text(this, "", 690, 660, 450, 120, FontSetOf(10), false, false, true, -1, false);
    apply_text_colors(m_helpText.get());
    set_help_text(m_helpText.get(), true);
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Main Menu created."); // :356
    if (errorText.Length() > 0)
        popupOKDialog(errorText.cString(), NULL, std::function<void()>());
}

// 0x6e2170
// The buttons of the list shown before are deleted.
MainMenuScreen::SubMenu::SubMenu(std::vector<Handle<Panel> > *buttons, MainMenuScreen *screen)
    : m_buttons(buttons), m_screen(screen), m_y(132)
{
    for (Handle<Panel> button : *buttons)
        delete button.m_object;
    buttons->clear();
}

// 0x6e2510, 0x6e37c0 (deleting)
// The compiler's destructor (lever ec: the declared empty one stored the
// vtable, 0.999).
KEPT_OUT_OF_LINE_CALLED(MainMenuScreen::~MainMenuScreen);

// 0x6e2a10
// The visible buttons are the screen's tab stops, the first of the list
// having the focus.
MainMenuScreen::SubMenu::~SubMenu()
{
    std::vector<Panel *> tabOrder;
    for (Handle<Panel> button : *m_buttons) {
        if (button.get()->m_visible)
            tabOrder.push_back(button.get());
    }
    if (m_buttons->size() != 0) {
        m_screen->set_tab_order(tabOrder.data(), (short)tabOrder.size());
        m_screen->set_focus_child(m_buttons->at(0).get());
    }
}

// 0x6e37f0
// Each position through the SRead that calls StreamSerializer<ui::Position>
// ::Read (0x6dfd40, then 0x6d39d0: x, then y).
template
Result StreamSerializer<std::vector<ui::Position> >::Read(Stream *stream, std::vector<ui::Position> *values);

// 0x6e3ae0
// Each position through StreamSerializer<ui::Position>::Write (0x6dfe00:
// x, then y).
template
Result StreamSerializer<std::vector<ui::Position> >::Write(Stream *stream, std::vector<ui::Position> *values);

// 0x6e4c90
// The dialogs of the Workshop and of the mods tell the menu they were
// answered: the menu deletes them, and opens the Workshop in Steam's overlay
// or tells the game to overwrite the mod when the answer was the first
// button.
int MainMenuScreen::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    if (from != NULL && from->m_name.cString() != NULL) {
        const char *name = from->m_name.cString();
        if (strcmp(name, "WorkshopTOS") == 0) {
            g_panelSystem->deletePanel("WorkshopTOS");
            if (action == 0)
                g_commHandler->m_provider->vfunc_12("http://steamcommunity.com/workshop/browse?appid=221380");
            return 1;
        }
        if (strcmp(name, "dialogPublishResult") == 0) {
            g_panelSystem->deletePanel("dialogPublishResult");
            g_panelSystem->deletePanel("Mod Manager Dialog");
            g_panelSystem->deletePanel("PublishScreen");
            g_panelSystem->deletePanel("WorkshopTransferDialog");
            return 1;
        }
        if (strcmp(name, "IDS_MOD_OVERWRITE_CONFIRM") == 0) {
            g_panelSystem->deletePanel("IDS_MOD_OVERWRITE_CONFIRM");
            if (action == 0)
                PostMessageW(g_game->prog_window, WM_USER, 0x970be7, 0);
            return 1;
        }
    }
    return StyledPanel::action(from, action, value1, value2);
}

// 0x6e4e20
// The buttons go one under the other, 50 apart, at the right of the screen.
Panel *MainMenuScreen::SubMenu::addButton(const char *text, const char *rollover, std::function<void()> pressed,
                                          const ref_ptr<ui::Drawable> &icon)
{
    m_y += 50;
    Handle<Panel> button(m_screen->create_button(m_screen, text, NULL, 760, m_y, 400, 40, 0, 0, 0));
    if (icon.pointer != NULL)
        new DrawablePanel(button.get(), ui::Rect(12, 12, 16, 16), icon);
    copyAssign<PanelHelp>(button.get()->m_rolloverHelp, PanelHelp(String(rollover), 35));
    static_cast<ButtonPanel *>(button.get())->m_onClick = pressed;
    m_buttons->push_back(button);
    return button.get();
}

// 0x6e5090
void MainMenuScreen::SubMenu::addGap()
{
    m_y += 25;
}

// 0x6e5380
template
void std::vector<Handle<Panel> >::clear() noexcept;

// 0x6e50a0
// The controls of the options show the options' values. A check box's state
// is set through its virtual slot 52; the audio taunts' box (the first) only
// when the chat has its taunts and they are not disabled. The volumes are
// rounded to floats before the products, as the executable does (a
// precision difference, lever bn: 0.986).
void MainMenuScreen::loadOptionValues()
{
    static_cast<ScrollBarPanel *>(m_scrollSpeedSlider.get())
        ->set_position(s_scrollSpeed.getPosition(g_registryOptions->getNumberOption(12)));
    static_cast<ScrollBarPanel *>(m_scrollInertiaSlider.get())->set_position(255 - g_registryOptions->getNumberOption(18));
    float musicVolume;
    musicVolume = sound::Mixer::get()->getKindVolume(0);
    static_cast<ScrollBarPanel *>(m_musicVolumeSlider.get())->set_position(100 - (int)(musicVolume * 100.0f));
    float masterVolume;
    masterVolume = sound::Mixer::get()->getMasterVolume();
    static_cast<ScrollBarPanel *>(m_masterVolumeSlider.get())->set_position(100 - (int)(masterVolume * 100.0f));
    if (g_chat != NULL) {
        TauntPlayer *taunts = g_chat->getTaunts();
        if (taunts != NULL && !taunts->m_disabled)
            static_cast<ButtonPanel *>(m_checkBoxes[0].get())->set_state(1);
    }
    static_cast<DropDownPanel *>(m_displayModeDropDown.get())->SetChoice(g_registryOptions->getNumberOption(1));
    static_cast<ButtonPanel *>(m_checkBoxes[1].get())->set_state(g_registryOptions->getNumberOption(7) != 0);
    static_cast<ButtonPanel *>(m_checkBoxes[2].get())->set_state(g_registryOptions->getNumberOption(3) != 0);
    static_cast<ButtonPanel *>(m_checkBoxes[3].get())->set_state(g_registryOptions->getNumberOption(8) != 0);
    static_cast<ButtonPanel *>(m_checkBoxes[4].get())->set_state(g_registryOptions->getNumberOption(14) != 0);
    static_cast<ButtonPanel *>(m_checkBoxes[5].get())->set_state(g_registryOptions->getNumberOption(4) != 0);
    static_cast<ButtonPanel *>(m_checkBoxes[6].get())->set_state(g_registryOptions->getNumberOption(13) != 0);
    static_cast<ButtonPanel *>(m_checkBoxes[7].get())->set_state(g_registryOptions->getNumberOption(10) != 0);
    static_cast<ButtonPanel *>(m_checkBoxes[8].get())->set_state(g_registryOptions->getNumberOption(9) != 0);
    static_cast<ButtonPanel *>(m_checkBoxes[9].get())->set_state(g_registryOptions->getNumberOption(19) != 0);
}

// 0x6e5400
// Each expansion the player has gets the next of the layout's places, the
// expansions he does not have keeping theirs empty, while there are places.
void MainMenuScreen::createDlcBanners(const MainMenu &menu)
{
    size_t banner = 0;
    for (DlcPackage *package = g_dlcPackages.GetFirst(); package != NULL; package = g_dlcPackages.GetNext(package)) {
        if (package->m_isExpansion == 1) {
            if (menu.m_dlcBannerPositions.size() <= banner)
                return;
            if (package->GetSubscriptionState() >= SteamApp::INSTALLED) {
                ui::Position position = menu.m_dlcBannerPositions[banner];
                ref_ptr<ui::Drawable> image;
                FatalOnFailure(ui::g_imageFactoryManager->CreateImage(
                    FilePath(StoragePoint::TEXTURES, String("%s\\dlc\\dlc%d.png", "ui\\main-menu\\default", banner + 1))
                        .Resolve()
                        .cString(),
                    image));
                new DrawablePanel(this, ui::Rect(position, static_cast<ui::ImageDrawable *>(image.pointer)->GetSize()),
                                  image);
            }
            banner++;
        }
    }
}

// 0x6e56d0
template
void *ReflectClass<MainMenu>::create();

// 0x6e5760, 0x6e4460 (lambda), 0x6e4720 (lambda), 0x6e4430 (lambda),
// 0x6e45c0 (lambda), 0x6e42a0 (lambda), 0x6e4270 (lambda), 0x6e45a0 (lambda),
// 0x6e4410 (lambda), 0x6e41d0 (lambda), 0x6e4220 (lambda), 0x6e43f0 (lambda),
// 0x6e4280 (lambda), 0x6e41f0 (lambda), 0x6e44a0 (lambda)
// Each control has a rollover help and goes in the list that showOptions
// shows and hides. The sliders' positions count from their top: 0 is the
// most volume, the fastest scrolling, the most inertia.
// `x` declared at the top (declup.py): 0.934.
void MainMenuScreen::createOptions()
{
    int x = 715;
    // The creators' arguments as the executable has them (styledpanel.h's
    // names for them are guesses): create_vert_slider(parent, positions,
    // line step, page step, x, y, width, height) makes a
    // VerticalSliderPanel; create_check_box(parent, x, y, width, height, 0,
    // 0) a ButtonPanel; create_drop_down(parent, x, y, width, height, font,
    // 0) a DropDownPanel; create_list(parent, x, y, width, height, font) a
    // ListPanel.

    // The master volume: 101 positions, moved by 10 and by 20 (a page).
    m_masterVolumeSlider = create_vert_slider(this, 101, 10, 20, 775, 294, 20, 90);
    copyAssign<PanelHelp>(m_masterVolumeSlider.get()->m_rolloverHelp, PanelHelp(String(localizedText(31151)), 35));
    setFunction(static_cast<ScrollBarPanel *>(m_masterVolumeSlider.get())->m_onChange,
                [this](int position) { setMasterVolume(position); });
    setFunction(static_cast<ScrollBarPanel *>(m_masterVolumeSlider.get())->m_onRelease,
                [this](int position) { playMasterVolumeSample(position); });
    m_masterVolumeTitle = createOptionsLabel(localizedText(9514), ui::Rect(775, 254, 108, 40));
    m_masterVolumeHigh = createOptionsLabel(localizedText(9516), ui::Rect(801, 294, 80, 25));
    m_masterVolumeOff = createOptionsLabel(localizedText(9517), ui::Rect(801, 359, 80, 40));
    addHandles<Panel>(m_optionPanels, {m_masterVolumeSlider.get(), m_masterVolumeTitle.get(),
                                       m_masterVolumeHigh.get(), m_masterVolumeOff.get()});

    // The music volume.
    m_musicVolumeSlider = create_vert_slider(this, 101, 10, 20, 857, 294, 20, 90);
    copyAssign<PanelHelp>(m_musicVolumeSlider.get()->m_rolloverHelp, PanelHelp(String(localizedText(31150)), 35));
    setFunction(static_cast<ScrollBarPanel *>(m_musicVolumeSlider.get())->m_onChange,
                [this](int position) { setMusicVolume(position); });
    m_musicVolumeTitle = createOptionsLabel(localizedText(9515), ui::Rect(857, 254, 108, 40));
    m_musicVolumeHigh = createOptionsLabel(localizedText(9516), ui::Rect(883, 294, 80, 25));
    m_musicVolumeOff = createOptionsLabel(localizedText(9517), ui::Rect(883, 359, 80, 40));
    addHandles<Panel>(m_optionPanels, {m_musicVolumeSlider.get(), m_musicVolumeTitle.get(),
                                       m_musicVolumeHigh.get(), m_musicVolumeOff.get()});

    // The scroll speed, set once the slider is let go: the scale's
    // positions, moved by 1 and by 5.
    m_scrollSpeedSlider = create_vert_slider(this, s_scrollSpeed.positions(), 1, 5, 939, 294, 20, 90);
    copyAssign<PanelHelp>(m_scrollSpeedSlider.get()->m_rolloverHelp, PanelHelp(String(localizedText(31153)), 35));
    setFunction(static_cast<ScrollBarPanel *>(m_scrollSpeedSlider.get())->m_onRelease,
                [this](int position) { setScrollSpeed(position); });
    m_scrollSpeedTitle = createOptionsLabel(localizedText(9518), ui::Rect(939, 254, 108, 40));
    m_scrollSpeedFast = createOptionsLabel(localizedText(9519), ui::Rect(965, 294, 80, 25));
    m_scrollSpeedSlow = createOptionsLabel(localizedText(9520), ui::Rect(965, 359, 80, 40));
    addHandles<Panel>(m_optionPanels, {m_scrollSpeedSlider.get(), m_scrollSpeedTitle.get(),
                                       m_scrollSpeedFast.get(), m_scrollSpeedSlow.get()});

    // The scroll inertia, the same way: 255 positions.
    m_scrollInertiaSlider = create_vert_slider(this, 255, 1, 5, 1021, 294, 20, 90);
    copyAssign<PanelHelp>(m_scrollInertiaSlider.get()->m_rolloverHelp,
        PanelHelp(String(localizedText("OPTIONS_SCROLL_INERTIA_ROLLOVER")), 35));
    setFunction(static_cast<ScrollBarPanel *>(m_scrollInertiaSlider.get())->m_onRelease,
                [this](int position) { setScrollInertia(position); });
    m_scrollInertiaTitle = createOptionsLabel(localizedText("OPTIONS_SCROLL_INERTIA"), ui::Rect(1021, 254, 108, 40));
    m_scrollInertiaHigh =
        createOptionsLabel(localizedText("OPTIONS_SCROLL_INERTIA_HIGH"), ui::Rect(1047, 294, 80, 25));
    m_scrollInertiaOff = createOptionsLabel(localizedText("OPTIONS_SCROLL_INERTIA_OFF"), ui::Rect(1047, 359, 80, 40));
    addHandles<Panel>(m_optionPanels, {m_scrollInertiaSlider.get(), m_scrollInertiaTitle.get(),
                                       m_scrollInertiaHigh.get(), m_scrollInertiaOff.get()});

    // The hotkeys: a button of the text 9529, without a function at first.
    m_hotkeysButton = create_button(this, 9529, 0, 775, 218, 210, 34, 0, 0, 0, std::function<void()>());
    m_hotkeysButton.get()->set_on_click([this] { openHotkeys(); });
    copyAssign<PanelHelp>(m_hotkeysButton.get()->m_rolloverHelp, PanelHelp(String(localizedText(31160)), 35));
    m_optionPanels.push_back(Handle<Panel>(m_hotkeysButton.get()));

    // The display mode: windowed, full screen, full desktop, as many lines
    // as there are.
    m_displayModeTitle = createOptionsLabel(localizedText("OPTIONS_DISPLAYMODE"), ui::Rect(750, 400, 145, 25));
    m_displayModeDropDown = create_drop_down(this, 895, 400, 150, 25, 10, 0);
    static_cast<DropDownPanel *>(m_displayModeDropDown.get())->SetListLimit(-1);
    static_cast<DropDownPanel *>(m_displayModeDropDown.get())->AddLine(g_game->getStringTextByKey("OPTIONS_DISPLAYMODE_WINDOWED"),
                                                                       0);
    static_cast<DropDownPanel *>(m_displayModeDropDown.get())->AddLine(
        g_game->getStringTextByKey("OPTIONS_DISPLAYMODE_FULLSCREEN"), 1);
    static_cast<DropDownPanel *>(m_displayModeDropDown.get())->AddLine(g_game->getStringTextByKey("OPTIONS_DISPLAYMODE_DESKTOP"),
                                                                       2);
    setFunction(static_cast<DropDownPanel *>(m_displayModeDropDown.get())->m_onSelect,
                [this](int mode) { setDisplayMode(mode); });
    copyAssign<PanelHelp>(m_displayModeDropDown.get()->m_rolloverHelp, PanelHelp(String(localizedText("OPTIONS_DISPLAYMODE_ROLLOVER")), 35));
    addHandles<Panel>(m_optionPanels, {m_displayModeDropDown.get(), m_displayModeTitle.get()});

    // The check boxes, five under the other, then five more beside them,
    // each with its title at its right.
    int titleX = x + 24;
    int y = 440;
    for (int i = 0; i < 10; i++) {
        if (i == 5) {
            y = 440;
            x += 225;
            titleX += 225;
        }
        const CheckBoxDefinition &checkBox = s_checkBoxes[i];
        Setter setter = checkBox.setter;
        m_checkBoxes[i] = create_check_box(this, x, y, 22, 22, 0, 0);
        copyAssign<PanelHelp>(m_checkBoxes[i].get()->m_rolloverHelp, PanelHelp(String(localizedOptionText(checkBox.rollover)), 35));
        setFunction(static_cast<ButtonPanel *>(m_checkBoxes[i].get())->m_onToggle,
                    [this, setter](bool checked) { (this->*setter)(checked); });
        m_checkBoxTitles[i] = createOptionsLabel(localizedOptionText(checkBox.title), ui::Rect(titleX, y, 200, 22));
        copyAssign<PanelHelp>(m_checkBoxTitles[i].get()->m_rolloverHelp, PanelHelp(String(localizedOptionText(checkBox.rollover)), 35));
        y += 28;
        m_optionPanels.push_back(Handle<Panel>(m_checkBoxTitles[i].get()));
        m_optionPanels.push_back(Handle<Panel>(m_checkBoxes[i].get()));
    }

    // The language, under the second column: the languages the game has,
    // the one in use chosen.
    m_languageDropDown = create_drop_down(this, x, y + 10, 250, 25, 10, 0);
    unsigned int languageCount = g_localization->GetLanguageCount();
    for (unsigned int language = 0; language < languageCount; language++)
        static_cast<DropDownPanel *>(m_languageDropDown.get())->AddLine(g_localization->GetLanguageName(language),
                                                                        language);
    // TODO(decomp): the executable reads the language in use through a
    // function of LocalizationManager (one that returns its first member,
    // folded into 0x43c0d0) that localizationmanager.h does not declare yet;
    // its member is read here.
    static_cast<DropDownPanel *>(m_languageDropDown.get())->SetChoice(g_localization->m_language);
    setFunction(static_cast<DropDownPanel *>(m_languageDropDown.get())->m_onSelect,
                [this](int language) { setLanguage(language); });
    copyAssign<PanelHelp>(m_languageDropDown.get()->m_rolloverHelp, PanelHelp(String(localizedText("LANGUAGE_SELECT_ROLLOVER")), 35));
    m_optionPanels.push_back(Handle<Panel>(m_languageDropDown.get()));

    // The player names: the list (font 11) and its scroll bar, its title,
    // and the buttons New (hidden), Change and Delete beside it.
    m_playerList = create_list(this, 775, 121, 210, 90, 11);
    copyAssign<PanelHelp>(m_playerList.get()->m_rolloverHelp, PanelHelp(String(localizedText(31090)), 35));
    setFunction(static_cast<ListPanel *>(m_playerList.get())->m_onDoubleClick,
                [this](int line) { choosePlayer(line); });
    setFunction(static_cast<ListPanel *>(m_playerList.get())->m_onRelease,
                [this](int line) { editPlayerName(line); });
    m_optionPanels.push_back(Handle<Panel>(m_playerList.get()));
    m_playerListScrollBar = create_auto_scrollbar(static_cast<TextPanel *>(m_playerList.get()));
    m_optionPanels.push_back(Handle<Panel>(m_playerListScrollBar.get()));
    m_playerListTitle = create_text(this, get_text(9213), 775, 102, 120, 18, FontSetOf(11), false, false, false, -1,
                                    false);
    m_playerListTitle.get()->set_colors(ui::Color(0xd9d0b0, false), ui::Color(0, false));
    m_optionPanels.push_back(Handle<Panel>(m_playerListTitle.get()));
    m_newPlayerButton = create_button(this, get_text(9214), NULL, 989, 121, 110, 28, 11, 0, 0);
    m_newPlayerButton.get()->set_on_click([this] { newPlayer(); });
    m_newPlayerButton.get()->set_visible(false);
    copyAssign<PanelHelp>(m_newPlayerButton.get()->m_rolloverHelp, PanelHelp(String(localizedText(31091)), 35));
    m_optionPanels.push_back(Handle<Panel>(m_newPlayerButton.get()));
    m_changePlayerButton = create_button(this, get_text(9215), NULL, 989, 151, 110, 28, 11, 0, 0);
    m_changePlayerButton.get()->set_on_click([this] { changePlayerName(); });
    copyAssign<PanelHelp>(m_changePlayerButton.get()->m_rolloverHelp, PanelHelp(String(localizedText(31092)), 35));
    m_optionPanels.push_back(Handle<Panel>(m_changePlayerButton.get()));
    m_deletePlayerButton = create_button(this, get_text(9216), NULL, 989, 181, 110, 28, 11, 0, 0);
    copyAssign<PanelHelp>(m_deletePlayerButton.get()->m_rolloverHelp, PanelHelp(String(localizedText(31093)), 35));
    m_deletePlayerButton.get()->set_on_click([this] { deletePlayer(); });
    m_optionPanels.push_back(Handle<Panel>(m_deletePlayerButton.get()));
}

// 0x6e7cd0
TextPanel *MainMenuScreen::createOptionsLabel(const char *text, const ui::Rect &rect)
{
    TextPanel *label =
        create_text(this, text, rect.x, rect.y, rect.width, rect.height, FontSetOf(11), false, true, false, -1, false);
    label->set_colors(ui::Color(0xd9d0b0, false), ui::Color(0, false));
    return label;
}

// 0x6e7da0, 0x6e2d10 (lambda), 0x6e44b0 (lambda)
// The button is drawn with the layout's pictures (the skin's files; a
// picture that cannot be read is none) and plays sound 28 when pressed; its
// text goes over it, at the layout's place for the text. The options
// button's text is kept for the title of the options.
ButtonDrawableControlPanel *MainMenuScreen::createPrimaryButton(int index, int selectable,
                                                               const IconScreenButton &button, Action action)
{
    ref_ptr<SoundTrigger> sound = g_gameSoundEffectsManager->GetSound(28);
    auto pressed = [this, index, selectable, button, action]() {
        selectPrimaryButton(index, selectable, String(localizedText(button.m_textKey)), action);
    };
    if (index == 7)
        m_optionsTitle = button.m_textKey;
    auto loadImage = [](const char *name) -> ref_ptr<ui::Drawable> {
        ref_ptr<ui::Drawable> image;
        if (ui::g_imageFactoryManager->CreateImage(
                FilePath(StoragePoint::TEXTURES, String("%s\\%s", "ui\\main-menu\\default", name)).Resolve().cString(),
                image))
            return image;
        return ui::g_nullDrawable;
    };
    m_primaryButtons[index] = new ButtonDrawableControlPanel(
        this, button.m_buttonRect, selectable, pressed, loadImage(button.m_imageFileName.cString()),
        loadImage(button.m_mouseUpBorderImageFileName.cString()),
        loadImage(button.m_mouseDownBorderImageFileName.cString()),
        loadImage(button.m_mouseOverBorderImageFileName.cString()), sound);
    m_primaryButtonTexts[index] = create_text(this, "", 0, 0, 0, 0, FontSetOf(9), true, true, false, -1, false);
    apply_text_colors(m_primaryButtonTexts[index].get());
    m_primaryButtonTexts[index].get()->set_fixed_position(button.m_textRect);
    m_primaryButtonTexts[index].get()->set_text(localizedText(button.m_textKey), std::vector<TextFontChange>());
    m_primaryButtonTexts[index].get()->m_look.SetBackground(ui::g_nullDrawable.pointer);
    m_primaryButtonTexts[index].get()->m_handleMouseInput = 0;
    copyAssign<PanelHelp>(m_primaryButtons[index].get()->m_rolloverHelp, PanelHelp(String(localizedText(button.m_rolloverKey)), 35));
    return m_primaryButtons[index].get();
}

// 0x6e8430
// A primary button the layout does not define stops the game.
// 0.869: the calls and tests in order; the gap is the failure's format
// argument (below) and the loop's pointer kept in other slots (layout).
void MainMenuScreen::createPrimaryButtons(const MainMenu &menu)
{
    for (const PrimaryButtonDefinition &definition : s_primaryButtons) {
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
            createPrimaryButton(definition.index, definition.selectable, *button, definition.action);
    }
    m_primaryButtons[0].get()->move_to_bottom();
}

// 0x6e8840
template
String Serializer<std::vector<ui::Position> >::describe(const std::vector<ui::Position> &values);

// 0x6e8b90
template
const std::type_info &ClassMember<MainMenu, std::vector<ui::Position> >::getTypeInfo() const;

// 0x6e8ba0
template
const std::type_info &ReflectClass<MainMenu>::getTypeInfo() const;

// 0x6e8bb0
int MainMenuScreen::handle_update()
{
    if (m_selected == 2) {
        if (!m_playerRatingsShown && showPlayerRatings())
            m_playerRatingsShown = true;
    }
    else if (m_playerRatingsShown)
        m_playerRatingsShown = false;
    return StyledPanel::handle_update();
}

// 0x6e9090
// The game's 0x542e70 changes the window and records the mode.
void MainMenuScreen::setDisplayMode(int mode)
{
    if (mode != g_registryOptions->getNumberOption(1))
        g_game->setMaximized(mode);
}

// 0x6e8c00
// The dialog shows itself over the menu.
void MainMenuScreen::openAbout()
{
    new AboutDialog(this);
}

// 0x6e8c80
// A dialog to change the name in use, the focus on the list first.
void MainMenuScreen::changePlayerName()
{
    set_focus_child(m_playerList.get());
    new PlayerProfileNameDialog(this, 2, localizedText(9220), [this] { refreshPlayerList(); });
}

// 0x6e8d70
void MainMenuScreen::openOptions()
{
    showOptions(1);
    refreshPlayerList();
    std::vector<Panel *> tabOrder = {m_playerList.get(), m_newPlayerButton.get(), m_changePlayerButton.get(),
                                     m_deletePlayerButton.get(), m_hotkeysButton.get()};
    set_tab_order(tabOrder);
    set_focus_child(m_playerList.get());
}

// 0x6e8e80
// A dialog for a new name, the list's focus dropped first.
void MainMenuScreen::newPlayer()
{
    set_focus_child(m_playerList.get());
    new PlayerProfileNameDialog(this, 1, get_text(9231), [this] { refreshPlayerList(); });
}

// 0x6e8f50
// When there is more than one name, a dialog to delete the one in use.
void MainMenuScreen::deletePlayer()
{
    set_focus_child(m_playerList.get());
    ref_ptr<PlayerProfiles> profiles = g_playerProfileManager->m_profiles;
    if ((int)profiles.pointer->m_profiles.size() > 1)
        new PlayerProfileNameDialog(this, 0, localizedText(9232), [this] { refreshPlayerList(); });
}

// 0x6e90c0, 0x6e4700 (lambda)
// The menu goes, and the window is closed twice: on the main thread's next
// turn, and now.
void MainMenuScreen::quit()
{
    delete this;
    QueueMainThreadCall([] { g_game->closeProgramWindow(); });
    g_game->closeProgramWindow();
}

// 0x6e9160
void MainMenuScreen::on_focus(unsigned char focused)
{
    m_music.setFocused(focused);
    if (focused) {
        ref_ptr<CommStateJoinGame> state = m_joinGame;
        static_cast<BaseGame *>(g_game)->setProgramMode(state.pointer);
    }
}

// 0x6e91f0
void MainMenuScreen::setAltKeyGarrisoning(bool on)
{
    g_registryOptions->setNumberOption(7, on);
}

// 0x6e9360
// The sound effect 4, at the volume the slider was let go at.
void MainMenuScreen::playMasterVolumeSample(int position)
{
    g_gameSoundEffectsManager->cueSound(4, 0, 0);
}

// 0x6e9210
void MainMenuScreen::showHistory()
{
    g_screenStack->push(new HistoryScreen());
}

// 0x6e9290
void MainMenuScreen::openHotkeys()
{
    g_screenStack->push(new HotkeyScreen(0));
}

// 0x6e9320
// The slider's position counts from the top: 0 is the whole volume.
void MainMenuScreen::setMasterVolume(int position)
{
    sound::Mixer::get()->setMasterVolume(1.0 - (float)position / 100.0);
}

// 0x6e9380
void MainMenuScreen::showModManager()
{
    g_screenStack->push(new ModManagerScreen(this));
}

// 0x6e9410, 0x6e3400 (lambda), 0x6e3280 (lambda)
// The scenario editor's "Modify Scenario Dependencies": the list of the
// scenarios; the one chosen gets the dialog of a new scenario's options,
// with the packages it needs, whose OK has the developers' tool write it
// again with those chosen (the tool manager runs it).
// TODO(decomp): the executable's chosen-file lambda is 8 bytes, the
// screen and a word holding the address of its std::function's own
// storage, which its body does not read; this one captures the screen only.
// Same 0.885: the calls and their arguments in order; the executable
// evaluates the file type and the empty file before the vector and the two
// functions, this build the reverse (as FUN_006ffdc0's note says), which
// renumbers the exception states. The chosen-file lambda (0x6e3400) 0.877:
// the same calls, tests and stores; the frame's slots differ (layout only,
// two attempts: std::bind, then this lambda of the options, the file and
// the inner lambda, the closure layout the executable's _Do_call reads).
// Its inner lambda (0x6e3280) 0.963.
void MainMenuScreen::modifyScenarioDependencies()
{
    g_screenStack->push(new OpenFileScreen(
        ref_ptr<GameFileType>(g_scenarioFileType.pointer), ref_ptr<const GameFileInfo>(),
        [this](const ref_ptr<const GameFileInfo> &file, bool) {
            ref_ptr<ScenarioCreateOptions> options(new ScenarioCreateOptions(NULL));
            ref_ptr<DlcOptions> dlcOptions;
            Result result = const_cast<GameFileInfo *>(file.pointer)->createDlcOptions(&dlcOptions);
            if (!result) {
                popupOKDialog(result.description().c_str(), NULL, std::function<void()>());
            } else {
                options.pointer->m_dlcOptions = dlcOptions;
                auto change = [](const ref_ptr<const GameFileInfo> &chosen,
                                 const ref_ptr<ScenarioCreateOptions> &chosenOptions) {
                    ChangeScenarioDependencies task(chosen.pointer->m_path, chosenOptions.pointer->m_dlcOptions);
                    ToolManager::get()->runTask(&task);
                };
                new ScenarioCreateDialog(this, options, [options, file, change] { change(file, options); });
            }
        },
        [] {}, std::vector<ref_ptr<DlcPackage> >()));
}

// 0x6e95b0
void MainMenuScreen::setMouseClamp(bool on)
{
    g_registryOptions->setNumberOption(4, on);
    if (on)
        g_mousePointer->clipCursor();
    else
        g_mousePointer->unclipCursor();
}

// 0x6e95f0, 0x6e43e0 (lambda), 0x6e42c0 (lambda), 0x6e4350 (lambda)
// Lambda 0x6e43e0 0.667: the executable's
// std::function call
// adds 4 to ecx and jumps to the lambda's own body, 0x6e3360 (the lobbies'
// screen, multiplayer: out of scope), where this one calls FUN_006e3360.
// Multiplayer needs the user to be logged on to Steam: otherwise a message
// says so (always, in the browser: it is offline). The second test is the
// executable's, inside the list.
void MainMenuScreen::showMultiplayer()
{
    if (!g_commHandler->m_provider->isLoggedOn()) {
        popupOKDialog(g_game->getStringTextByKey("COMM_LOGIN_ERROR"), NULL, std::function<void()>());
        return;
    }
    SubMenu menu(&m_subMenuButtons, this);
    if (!g_commHandler->m_provider->isLoggedOn()) {
        popupOKDialog(g_game->getStringTextByKey("COMM_LOGIN_ERROR"), NULL, std::function<void()>());
        return;
    }
    menu.addButton(localizedText(170002), localizedText(170003), [] { FUN_006e3360(); },
                   ref_ptr<ui::Drawable>());
    menu.addButton(localizedText(9235), localizedText(31054),
                   [this] {
                       PlayerProfiles *profiles = g_playerProfileManager->m_profiles.pointer;
                       new MultiPlayerCreateDialog(this, profiles->m_profiles[profiles->m_current].pointer);
                   },
                   ref_ptr<ui::Drawable>());
    menu.addGap();
    menu.addButton(localizedText(9236), localizedText(31055), [this] { showMultiplayerSavedGames(); }, ref_ptr<ui::Drawable>());
}

// 0x6e9900
void MainMenuScreen::setMusicVolume(int position)
{
    sound::Mixer::get()->setKindVolume(0, 1.0f - (float)position / 100.0f);
}

// 0x6e9940
// The language changes, and the menu is made again in it, its options open.
void MainMenuScreen::setLanguage(int language)
{
    g_localization->SetLanguage(language);
    delete this;
    MainMenuScreen *menu = new MainMenuScreen(0);
    menu->reopenOptions();
    g_screenStack->push(menu);
}

// 0x6e99f0
void MainMenuScreen::setUniquePlayerColors(bool on)
{
    g_game->setUniquePlayerColors(on ^ 1);
}

// 0x6e9a10
void MainMenuScreen::choosePlayer(int line)
{
    g_playerProfileManager->m_profiles.pointer->setCurrent(line);
    g_game->setup_hotkeys();
}

// 0x6e9a40
// A dialog to change the name of a line the list let go of.
void MainMenuScreen::editPlayerName(int line)
{
    new PlayerProfileNameDialog(this, 2, get_text(9220), [this] { refreshPlayerList(); });
}

// 0x6e9af0
// The list shown before goes; the player's name is shown unless the
// multiplayer button was pressed.
void MainMenuScreen::selectPrimaryButton(int index, int selectable, const String &title, Action action)
{
    if (m_selected == index)
        return;
    if (index != 2) {
        PlayerProfiles *profiles = g_playerProfileManager->m_profiles.pointer;
        m_playerNameText.get()->set_text(profiles->m_profiles[profiles->m_current].pointer->m_name.cString(),
                                         std::vector<TextFontChange>());
    }
    for (Handle<Panel> &button : m_subMenuButtons)
        delete button.m_object;
    m_subMenuButtons.clear();
    showOptions(false);
    m_titleText.get()->set_text("", std::vector<TextFontChange>());
    if (m_selected != 0xff) {
        m_primaryButtons[m_selected].get()->set_checked(false);
        m_selected = 0xff;
    }
    if (selectable == 1) {
        m_selected = index;
        m_primaryButtons[index].get()->set_checked(true);
        m_titleText.get()->set_text(title.cString(), std::vector<TextFontChange>());
    }
    (this->*action)();
}

// 0x6e9cc0
void MainMenuScreen::setRecordCampaignGames(bool on)
{
    g_registryOptions->setNumberOption(19, on);
}

// 0x6e9ce0
void MainMenuScreen::setRender3dWater(bool on)
{
    g_registryOptions->setNumberOption(9, on);
}

// 0x6e9d00, 0x6e4200 (lambda)
// The file and the kind are made before the packages and the two
// functions, as in modifyScenarioDependencies (this build evaluates them the
// other way round).
void MainMenuScreen::showMultiplayerSavedGames()
{
    g_screenStack->push(new OpenFileScreen(
        ref_ptr<GameFileType>(g_multiPlayerSaveGameFileType.pointer),
        ref_ptr<const GameFileInfo>(g_game->m_currentSavedGame.pointer),
        [this](const ref_ptr<const GameFileInfo> &file, bool) { onMultiplayerSavedGameChosen(file); }, [] {},
        std::vector<ref_ptr<DlcPackage> >()));
}

// 0x6e9eb0
void MainMenuScreen::setRightButtonScrolling(bool on)
{
    g_registryOptions->setNumberOption(10, on);
}

// 0x6e9ed0, 0x666270 (lambda), 0x6e4710 (lambda), 0x6e4360 (lambda), 0x6e4590 (lambda)
// The scenario editor's list: two buttons, then each of the other two after
// a gap.
void MainMenuScreen::showScenarioEditor()
{
    SubMenu menu(&m_subMenuButtons, this);
    menu.addButton(localizedText(9262), localizedText(31110), [this] { g_game->showScenarioCreateDialog(this); },
                   ref_ptr<ui::Drawable>());
    menu.addButton(localizedText(9263), localizedText(31111), [this] { FUN_006ffdc0(0); }, ref_ptr<ui::Drawable>());
    menu.addGap();
    menu.addButton(localizedText(9265), localizedText(31112),
                   [this] { g_screenStack->push(new CampaignEditorScreen()); }, ref_ptr<ui::Drawable>());
    menu.addGap();
    menu.addButton(localizedText(9266), localizedText(31113), [this] { modifyScenarioDependencies(); }, ref_ptr<ui::Drawable>());
}

// 0x6ea1f0
// The option is 255 at the top (position 0), down to 2 just above the
// bottom, and 0 at the bottom (254).
void MainMenuScreen::setScrollInertia(int position)
{
    g_registryOptions->setNumberOption(18, position == 254 ? 0 : 255 - position);
}

// 0x6ea220
// The options read before the speed, as the executable reads them.
void MainMenuScreen::setScrollSpeed(int position)
{
    RegistryOptions *options = g_registryOptions;
    options->setNumberOption(12, s_scrollSpeed.getSpeed(position));
}

// 0x6ea250
void MainMenuScreen::setShadowAntialiasing(bool on)
{
    g_registryOptions->setNumberOption(13, on);
    g_game->draw_system->SetShadowAA(on);
}

// 0x6ea280, 0x6e36b0 (lambda), 0x6e31f0 (lambda), 0x6e2f00 (lambda), 0x6e30b0 (lambda)
// The standard game is a game against the computer in the player's options,
// set up on the setup screen.
void MainMenuScreen::showSinglePlayer()
{
    SubMenu menu(&m_subMenuButtons, this);
    menu.addButton(localizedText(9226), localizedText(31031),
                   [] {
                       PlayerProfiles *profiles = g_playerProfileManager->m_profiles.pointer;
                       ref_ptr<GameOptions> options =
                           profiles->m_profiles[profiles->m_current].pointer->getSinglePlayerGameOptions();
                       options.pointer->setStandardGameRules();
                       {
                           ref_ptr<GameFileInfo> noSavedGame;
                           g_commHandler->applyGameOptions(options, noSavedGame, false);
                       }
                       g_screenStack->push(new GameSetupScreen(g_commHandler));
                   },
                   ref_ptr<ui::Drawable>());
    menu.addButton(localizedText(11251), localizedText(42228),
                   [] { g_screenStack->push(new CampaignMenuScreen(g_game, 0)); }, ref_ptr<ui::Drawable>());
    menu.addGap();
    // TODO(decomp): the saved games' button's lambda captures the screen
    // twice (its body reads only the second copy); kept.
    MainMenuScreen *screen = this;
    menu.addButton(localizedText(9223), localizedText(31036),
                   [this, screen] {
                       g_screenStack->push(new OpenFileScreen(
                           g_singlePlayerSaveGameFileType.pointer,
                           ref_ptr<const GameFileInfo>(g_game->m_currentSavedGame.pointer),
                           [screen](const ref_ptr<const GameFileInfo> &file, bool unk) {
                               ref_ptr<SaveGameFileInfo> saved(
                                   static_cast<SaveGameFileInfo *>(const_cast<GameFileInfo *>(file.pointer)));
                               Result result = g_game->loadGame(saved, unk);
                               if (!result)
                                   screen->popupOKDialog(result.description().c_str(), NULL,
                                                         std::function<void()>());
                           },
                           [] {}, std::vector<ref_ptr<DlcPackage> >()));
                   },
                   ref_ptr<ui::Drawable>());
}

// 0x6ea4f0
void MainMenuScreen::setAudioTaunts(bool on)
{
    if (g_chat != NULL) {
        TauntPlayer *taunts = g_chat->getTaunts();
        if (taunts != NULL)
            taunts->setDisabled(!on);
    }
}

// 0x6ea520
// The tutorial is campaign 8 of the campaigns' group 1.
void MainMenuScreen::startTutorial()
{
    ref_ptr<DlcCampaign> campaign = getDlcCampaign(1, 8);
    g_screenStack->push(campaign.pointer->createScreen());
}

// 0x6ea5b0
void MainMenuScreen::setTwoButtonMouse(bool on)
{
    g_registryOptions->setNumberOption(3, on);
}

// 0x6ea5d0
void MainMenuScreen::setVerticalSync(bool on)
{
    g_registryOptions->setNumberOption(14, on);
    g_game->draw_system->SetVSync(on);
}

// 0x6ea600
Result MainMenuScreen::loadMainMenu(String path, MainMenu *menu)
{
    OmJson json;
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Load Main Menu screen from json file..."); // :368
    Result result = loadJsonFile(path, json);
    if (!result) {
        g_log->log(__FILEW__, __LINE__, "Main", true, "  JSON failure: %s", result.description().c_str()); // :373
        return result;
    }
    OmJson member = json.getMember(String("MainMenu"));
    g_log->log(__FILEW__, __LINE__, "Main", true, "  Read Reflected Main Menu screen..."); // :379
    result = g_reflectRegistry->find(typeid(MainMenu))->read(member, menu);
    if (!result) {
        g_log->log(__FILEW__, __LINE__, "Main", true, "  Reflection Read Error: %s", // :383
                   result.description().c_str());
        return result;
    }
    return result;
}

// 0x6eae80
template
Result ClassMember<MainMenu, std::vector<ui::Position> >::read(const OmJson &json, void *pObject) const;

// 0x6eaf60
template
Result Serializer<std::vector<ui::Position> >::read(const OmJson &json, std::vector<ui::Position> &values);

// 0x6ea990
// The player's name line while the multiplayer list is open: his ratings and
// ranks once the statistics are in (true then), otherwise his Steam name.
bool MainMenuScreen::showPlayerRatings()
{
    IComm_Provider *provider = g_commHandler->m_provider;
    IComm_Stats *stats = provider->m_stats;
    if (!stats->unk_0x4 || stats->unk_0x8 != 0) {
        m_playerNameText.get()->set_text(provider->getPersonaName(0), std::vector<TextFontChange>());
        return false;
    }
    char randomMapText[1024];
    char randomMapDetails[1024];
    char deathmatchText[1024];
    char deathmatchDetails[1024];
    char text[1024];
    char details[1024];
    int randomMapRating = stats->getStat(112);
    int randomMapRank = stats->getRank(6);
    int deathmatchRating = stats->getStat(107);
    int deathmatchRank = stats->getRank(1);
    stats->getRatings(&randomMapRating, &deathmatchRating);
    if (randomMapRating > 0 && randomMapRank > 0) {
        sprintf_s(randomMapText, 1024, g_game->getStringTextByKey("PLAYER_RM_RANKED"), randomMapRating, randomMapRank);
        int wins = stats->getStat(116);
        int games = stats->getStat(114);
        int played = stats->getStat(115);
        float winPercent = played > 0 ? (float)wins * 100.0f / (float)played : 0.0f;
        float playedPercent = games > 0 ? (float)played * 100.0f / (float)games : 0.0f;
        sprintf_s(randomMapDetails, 1024, g_game->getStringTextByKey("PLAYER_RM_RANKED_DETAILED"), winPercent, wins, played,
                  playedPercent, played, games);
    } else {
        sprintf_s(randomMapText, 1024, g_game->getStringTextByKey("PLAYER_RM_UNRANKED"), randomMapRating, randomMapRank);
        sprintf_s(randomMapDetails, 1024, g_game->getStringTextByKey("PLAYER_RM_UNRANKED_DETAILED"), randomMapRating,
                  randomMapRank);
    }
    if (deathmatchRating > 0 && deathmatchRank > 0) {
        sprintf_s(deathmatchText, 1024, g_game->getStringTextByKey("PLAYER_DM_RANKED"), deathmatchRating, deathmatchRank);
        int wins = stats->getStat(111);
        int games = stats->getStat(109);
        int played = stats->getStat(110);
        float winPercent = played > 0 ? (float)wins * 100.0f / (float)played : 0.0f;
        float playedPercent = games > 0 ? (float)played * 100.0f / (float)games : 0.0f;
        sprintf_s(deathmatchDetails, 1024, g_game->getStringTextByKey("PLAYER_DM_RANKED_DETAILED"), winPercent, wins, played,
                  playedPercent, played, games);
    } else {
        sprintf_s(deathmatchText, 1024, g_game->getStringTextByKey("PLAYER_DM_UNRANKED"), deathmatchRating, deathmatchRank);
        sprintf_s(deathmatchDetails, 1024, g_game->getStringTextByKey("PLAYER_DM_UNRANKED_DETAILED"), deathmatchRating,
                  deathmatchRank);
    }
    sprintf_s(text, "%s\n%s", randomMapText, deathmatchText);
    sprintf_s(details, "%s\n%s", randomMapDetails, deathmatchDetails);
    copyAssign<PanelHelp>(m_playerNameText.get()->m_rolloverHelp, PanelHelp(String(details), 35));
    m_playerNameText.get()->set_text(text, std::vector<TextFontChange>());
    return true;
}

// 0x6eb1a0
// The list has every player's name, the one in use chosen and shown; a player
// can be deleted when there is more than one. Then the other controls.
void MainMenuScreen::refreshPlayerList()
{
    static_cast<TextPanel *>(m_playerList.get())->remove_all_lines();
    PlayerProfiles *profiles = g_playerProfileManager->m_profiles.pointer;
    unsigned int count = profiles->m_profiles.size();
    m_deletePlayerButton.get()->set_enabled(count > 1);
    for (unsigned int i = 0; i < count; i++)
        static_cast<TextPanel *>(m_playerList.get())
            ->add_line(profiles->m_profiles[i].pointer->m_name.cString(), i, std::vector<TextFontChange>());
    static_cast<TextPanel *>(m_playerList.get())->set_selection_by_value(profiles->getCurrent());
    ListPanel *list = static_cast<ListPanel *>(m_playerList.get());
    list->select_line(1, list->m_selectedLine, true);
    m_playerNameText.get()->set_text(profiles->m_profiles[profiles->m_current].pointer->m_name.cString(),
                                     std::vector<TextFontChange>());
    loadOptionValues();
}

// 0x6eb320
void registerMainMenu()
{
    g_reflectRegistry->add(new ReflectClass<MainMenu>("MainMenu"));
    reflectMember("MainMenu", "BackgroundImageName", &MainMenu::setBackgroundImageName,
                  &MainMenu::getBackgroundImageName, &MainMenu::getBackgroundImageName);
    reflectMember("MainMenu", "DlcBannerPositions", &MainMenu::setDlcBannerPositions, &MainMenu::getDlcBannerPositions,
                  &MainMenu::getDlcBannerPositions);
    reflectMember("MainMenu", "PrimaryButtons", &MainMenu::setPrimaryButtons, &MainMenu::getPrimaryButtons,
                  &MainMenu::getPrimaryButtons);
}

// The executable jumps to std::vector<ui::Position>'s assignment kept out of
// line (0x6e2ba0, the library's) where this build would expand it (0.05
// so): the instance declared extern here (lever bb).
extern template std::vector<ui::Position> &std::vector<ui::Position>::operator=(const std::vector<ui::Position> &);

// 0x6eb610
void MainMenu::setDlcBannerPositions(const std::vector<ui::Position> &value)
{
    m_dlcBannerPositions = value;
}

// 0x6eb620
void MainMenu::setPrimaryButtons(const std::vector<IconScreenButton> &value)
{
    m_primaryButtons = value;
}

// 0x6eb650
// The options again, with their title when there is one.
// Exact: the text passed as a temporary (lever bl).
// Not checked in the browser yet: only the language drop-down reaches it.
void MainMenuScreen::reopenOptions()
{
    openOptions();
    if (m_optionsTitle.m_isLocalized && m_optionsTitle.m_id == -2 && m_optionsTitle.m_keyOrText.Length() == 0)
        return;
    if (m_titleText.get() != NULL) {
        LocalizedString title(m_optionsTitle);
        m_titleText.get()->set_text(String(title.GetText()));
    }
}

// 0x6eb780
void MainMenuScreen::showOptions(int visible)
{
    for (Handle<Panel> &panel : m_optionPanels)
        panel.get()->set_visible(visible);
}

// The instances of the reflection's templates whose slots were written
// later (ClassMember's writes to JSON and texts, the other slots of the
// same members), in address order.

// 0x6e87e0
template
String ClassMember<MainMenu, std::vector<ui::Position> >::describe(void *pObject) const;

// 0x6e8a90
template
String ClassMember<MainMenu, std::vector<ui::Position> >::describeValue(void *pObject) const;

// 0x6eaef0
template
Result ClassMember<MainMenu, std::vector<ui::Position> >::read(Stream *pS, void *pObject) const;

// 0x6eb7c0
template
Result ClassMember<MainMenu, std::vector<ui::Position> >::write(OmJson &json, void *pObject) const;

// 0x6eb830
template
Result ClassMember<MainMenu, std::vector<ui::Position> >::write(Stream *pS, void *pObject) const;

// 0x6eb8a0
// The vector's writer to JSON (engine/serialize/serializers/stdserializer.h),
// MainMenu's member's slot above calls it. 0.925: the executable calls
// OmJson::makeArray (its copy at 0x58e3c0) where this build expands it, as
// in std::vector<char>'s (0x595d10, game/comm/commpackets.cpp).
template
Result Serializer<std::vector<ui::Position> >::write(OmJson &json, const std::vector<ui::Position> &values);

// 0x6ebb50
// A place's writer to JSON (engine/ui/uiserializer.h: a failure, "not
// implemented"), kept out of line: the vector's writer above calls it for
// each place.
KEPT_OUT_OF_LINE_CALLED(Serializer<ui::Position>::write);
