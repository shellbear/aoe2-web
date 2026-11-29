// mainmenuscreen.h: the main menu (MainMenuScreen, by RTTI) and the data of
// its layout (MainMenu), which the screen reads from
// ui\main-menu\default\main-menu.json (or a mod's) through the reflection.
//
// Original path: not known (provisional). The class names MainMenuScreen and
// MainMenu are from RTTI (ReflectClass<MainMenu>); the member names of
// MainMenu are the ones the reflection registers (game/ui/mainmenuscreen.cpp),
// the others are ours. Partly reconstructed: mainmenuscreen.cpp says what is
// written.
//
// The menu is a screen of nine primary buttons drawn with pictures (the
// layout's PrimaryButtons, by name), each with a text over it. Some open a
// list of buttons beside them (the single player's: the standard game, the
// campaigns, the saved games) and stay pressed while it is shown; the others
// do what they say at once. Around them: the version, the player's name, the
// title of the open list, the banners of the expansions, the rollover help
// text, and a panel of options that the options button shows: the master
// and music volumes, the scroll speed and inertia, the hotkeys, the display
// mode, ten check boxes, the language and the player names.

#pragma once

#include <stddef.h>

#include <array>
#include <functional>
#include <vector>

#include "engine/core/handleobject.h"
#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "engine/ui/buttondrawablecontrolpanel.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/panel.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/screenstack.h"
#include "engine/ui/textpanel.h"
#include "game/sound/gamemusicmanager.h"
#include "game/ui/iconscreenpanel.h"

class CommStateJoinGame;
class GameFileInfo;

class MainMenu {
public:
    // The constructor and the destructor are the compiler's: 0x6e0ba0 is the
    // constructor kept out of line (ReflectClass<MainMenu>::create calls it).

    void setBackgroundImageName(const String &value) { m_backgroundImageName = value; }
    String &getBackgroundImageName() { return m_backgroundImageName; }
    const String &getBackgroundImageName() const { return m_backgroundImageName; }
    // The two vectors' setters are reached only through the reflection's
    // pointers; their copies are 0x6eb610 and 0x6eb620 (mainmenuscreen.cpp).
    void setDlcBannerPositions(const std::vector<ui::Position> &value);
    std::vector<ui::Position> &getDlcBannerPositions() { return m_dlcBannerPositions; }
    const std::vector<ui::Position> &getDlcBannerPositions() const { return m_dlcBannerPositions; }
    void setPrimaryButtons(const std::vector<IconScreenButton> &value);
    std::vector<IconScreenButton> &getPrimaryButtons() { return m_primaryButtons; }
    const std::vector<IconScreenButton> &getPrimaryButtons() const { return m_primaryButtons; }

    String m_backgroundImageName;                   // +0x0, "BackgroundImageName"
    std::vector<ui::Position> m_dlcBannerPositions; // +0xc, "DlcBannerPositions"
    std::vector<IconScreenButton> m_primaryButtons; // +0x18, "PrimaryButtons"
};

// Registers the class with the reflection (0x6eb320).
void registerMainMenu();

class MainMenuScreen : public ScreenPanel {
public:
    // What a primary button does when it is pressed.
    typedef void (MainMenuScreen::*Action)();
    // What a check box of the options sets when it is checked or cleared.
    typedef void (MainMenuScreen::*Setter)(bool);

    // The list of buttons a primary button opens beside the menu (class name
    // not known; 12 bytes): the buttons go one under the other in the
    // screen's list of them, from the top. Each is a text button of the
    // screen (StyledPanel's 0x48df30) with a rollover help text and, when it
    // has one, an icon.
    class SubMenu {
    public:
        // Deletes the buttons the list had and starts it again.
        SubMenu(std::vector<Handle<Panel> > *buttons, MainMenuScreen *screen);  // 0x6e2170
        // Lays the buttons out.
        ~SubMenu();                                                             // 0x6e2a10

        // A button of a text, with a rollover help and an icon (null for
        // none), doing `pressed` when it is pressed.
        Panel *addButton(const char *text, const char *rollover, std::function<void()> pressed,
                         const ref_ptr<ui::Drawable> &icon);                    // 0x6e4e20
        // A gap before the next button.
        void addGap();                                                          // 0x6e5090

        std::vector<Handle<Panel> > *m_buttons;    // +0x0, MainMenuScreen::m_subMenuButtons
        MainMenuScreen *m_screen;                   // +0x4
        int m_y;                                    // +0x8, where the next button goes
    };

    // The menu, joining the Steam lobby of an id when it is not 0 (the
    // option +connect_lobby).
    MainMenuScreen(unsigned long long lobbyId = 0);                     // 0x6e0c30
    // The destructor is the compiler's (0x6e2510; 0x6e37c0 deleting).

    // While the multiplayer list is open, waits for 0x6ea990 to say yes,
    // once.
    int handle_update() override;                                       // slot 17, 0x6e8bb0
    // The music goes with the focus; with it the join-game state is the
    // game's program mode.
    void on_focus(unsigned char focused) override;                          // slot 48, 0x6e9160
    // The Workshop's and the mod manager's dialogs close themselves here.
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x6e4c90

    // The banners of the expansions the player has.
    void createDlcBanners(const MainMenu &menu);                        // 0x6e5400
    // The panel of options, which showOptions shows and hides (the
    // constructor hides it at first).
    void createOptions();                                               // 0x6e5760
    // A label of the options at a rectangle, in font 11 and the options'
    // colour.
    TextPanel *createOptionsLabel(const char *text, const ui::Rect &rect); // 0x6e7cd0
    // A primary button and its text, from its definition in the layout.
    ButtonDrawableControlPanel *createPrimaryButton(int index, int selectable, const IconScreenButton &button,
                                                    Action action);     // 0x6e7da0
    // The nine primary buttons; the first goes under the others.
    void createPrimaryButtons(const MainMenu &menu);                    // 0x6e8430

    // The controls of the options show the options' values.
    void loadOptionValues();                                            // 0x6e50a0
    // The primary buttons' actions (only the single player's is
    // reconstructed).
    void openAbout();                                                   // 0x6e8c00
    void openOptions();                                                 // 0x6e8d70
    void quit();                                                        // 0x6e90c0
    void showHistory();                                                 // 0x6e9210
    void showModManager();                                              // 0x6e9380
    // The scenario editor's list's "Modify Scenario Dependencies".
    void modifyScenarioDependencies();                                  // 0x6e9410
    void showMultiplayer();                                             // 0x6e95f0
    // The multiplayer saved games, the one a restart would start again
    // chosen first.
    void showMultiplayerSavedGames();                                   // 0x6e9d00
    // A multiplayer saved game chosen: restored in a lobby of this
    // computer's (not reconstructed yet: the Steam id's test, the computer
    // players' test and the lobby's task).
    void onMultiplayerSavedGameChosen(const ref_ptr<const GameFileInfo> &file);         // 0x6e8640
    // A primary button was pressed: the open list closes, the button stays
    // pressed when it is selectable (its title shown), then its action.
    void selectPrimaryButton(int index, int selectable, const String &title, Action action); // 0x6e9af0
    void showScenarioEditor();                                          // 0x6e9ed0
    // The single player's list: the standard game, the campaigns, the saved
    // and recorded games.
    void showSinglePlayer();                                            // 0x6ea280
    void startTutorial();                                               // 0x6ea520
    // Reads the layout from a JSON file.
    Result loadMainMenu(String path, MainMenu *menu);                   // 0x6ea600
    // What the multiplayer list waits for (not reconstructed yet).
    bool showPlayerRatings();                                                // 0x6ea990
    // The list of the player names, made again.
    void refreshPlayerList();                                           // 0x6eb1a0
    // The options again after the menu was remade, with their title.
    void reopenOptions();                                               // 0x6eb650
    // Shows or hides the panels of the options.
    void showOptions(int visible);                                      // 0x6eb780

    // What the controls of the options do (createOptions gives them these
    // in lambdas). Most set a number option of the registry
    // (RegistryOptions, its index in the comments). The ones marked so are
    // not reconstructed yet.
    //
    // The player names' buttons: a dialog for a new name, for the chosen
    // name, and, when there is more than one, to delete it (not
    // reconstructed yet).
    void changePlayerName();                                            // 0x6e8c80
    void newPlayer();                                                   // 0x6e8e80
    void deletePlayer();                                                // 0x6e8f50
    // The display mode drop-down's choice: the window becomes it, when it
    // is another (option 1).
    void setDisplayMode(int mode);                                      // 0x6e9090
    // Units garrison with Alt and a right click (option 7).
    void setAltKeyGarrisoning(bool on);                                 // 0x6e91f0
    // The hotkeys' screen (not reconstructed yet).
    void openHotkeys();                                                 // 0x6e9290
    // The master volume slider: its position, 0 at the top, is the volume
    // (not reconstructed yet); once it is let go, a sound plays at it.
    void setMasterVolume(int position);                                 // 0x6e9320
    void playMasterVolumeSample(int position);                          // 0x6e9360
    // The mouse is kept in the window (option 4).
    void setMouseClamp(bool on);                                        // 0x6e95b0
    // The music volume slider's position (not reconstructed yet).
    void setMusicVolume(int position);                                  // 0x6e9900
    // The language drop-down's choice: the language is set and the menu
    // made again (not reconstructed yet).
    void setLanguage(int language);                                     // 0x6e9940
    // Each player has a colour of his own, or the colours say friend or
    // foe (the game's 0x6374f0; not reconstructed yet).
    void setUniquePlayerColors(bool on);                                // 0x6e99f0
    // A player name double clicked in the list is the one in use; one let
    // go of opens the dialog to change it (not reconstructed yet).
    void choosePlayer(int line);                                        // 0x6e9a10
    void editPlayerName(int line);                                      // 0x6e9a40
    // The campaign games are recorded (option 19).
    void setRecordCampaignGames(bool on);                               // 0x6e9cc0
    // The water is drawn in 3D (option 9).
    void setRender3dWater(bool on);                                     // 0x6e9ce0
    // The map scrolls with the right button held (option 10).
    void setRightButtonScrolling(bool on);                              // 0x6e9eb0
    // The scroll inertia slider's position, 254 at the bottom for none
    // (option 18), and the scroll speed slider's (option 12).
    void setScrollInertia(int position);                                // 0x6ea1f0
    void setScrollSpeed(int position);                                  // 0x6ea220
    // The objects' shadows are antialiased (option 13).
    void setShadowAntialiasing(bool on);                                // 0x6ea250
    // The other players' audio taunts are played (the chat's; not
    // reconstructed yet).
    void setAudioTaunts(bool on);                                       // 0x6ea4f0
    // The mouse has two buttons (option 3).
    void setTwoButtonMouse(bool on);                                    // 0x6ea5b0
    // The frames wait for the vertical sync (option 14).
    void setVerticalSync(bool on);                                      // 0x6ea5d0

    // +0x27c: the primary button that is pressed, 0xff for none (2, the
    // multiplayer's, makes handle_update wait).
    int m_selected;
    Handle<TextPanel> m_versionText;                            // +0x280
    Handle<Panel> unk_0x28c;                                    // +0x28c
    std::array<Handle<ButtonDrawableControlPanel>, 9> m_primaryButtons;    // +0x298, by index
    std::array<Handle<TextPanel>, 9> m_primaryButtonTexts;      // +0x304
    std::vector<Handle<Panel> > m_subMenuButtons;               // +0x370, the open list's
    Handle<TextPanel> m_playerNameText;                         // +0x37c
    Handle<TextPanel> m_helpText;                               // +0x388, the rollover help
    Handle<TextPanel> m_titleText;                              // +0x394, the open list's title
    std::vector<Handle<Panel> > m_optionPanels;                 // +0x3a0, what showOptions shows
    // +0x3ac: the controls of the options (createOptions). Four sliders
    // (ScrollBarPanels, StyledPanel::create_vert_slider), each with its
    // title over it and the texts of its bottom and of its top beside it.
    Handle<Panel> m_masterVolumeSlider;                         // +0x3ac
    Handle<Panel> m_musicVolumeSlider;                          // +0x3b8
    Handle<Panel> m_scrollSpeedSlider;                          // +0x3c4
    Handle<Panel> m_scrollInertiaSlider;                        // +0x3d0
    Handle<TextPanel> m_masterVolumeTitle;                      // +0x3dc
    Handle<TextPanel> m_masterVolumeOff;                        // +0x3e8
    Handle<TextPanel> m_masterVolumeHigh;                       // +0x3f4
    Handle<TextPanel> m_musicVolumeTitle;                       // +0x400
    Handle<TextPanel> m_musicVolumeOff;                         // +0x40c
    Handle<TextPanel> m_musicVolumeHigh;                        // +0x418
    Handle<TextPanel> m_scrollSpeedTitle;                       // +0x424
    Handle<TextPanel> m_scrollSpeedSlow;                        // +0x430
    Handle<TextPanel> m_scrollSpeedFast;                        // +0x43c
    Handle<TextPanel> m_scrollInertiaTitle;                     // +0x448
    Handle<TextPanel> m_scrollInertiaOff;                       // +0x454
    Handle<TextPanel> m_scrollInertiaHigh;                      // +0x460
    Handle<Panel> m_languageDropDown;                           // +0x46c, a DropDownPanel
    Handle<TextPanel> m_displayModeTitle;                       // +0x478
    Handle<Panel> m_displayModeDropDown;                        // +0x484, a DropDownPanel
    // +0x490: the check boxes (ButtonPanels) of the table of them in
    // mainmenuscreen.cpp, in two columns of five, and their titles.
    Handle<TextPanel> m_checkBoxTitles[10];
    Handle<Panel> m_checkBoxes[10];                             // +0x508
    Handle<ButtonPanel> m_hotkeysButton;                        // +0x580
    // +0x58c: the list of the player names (a ListPanel), its scroll bar,
    // its title and its buttons (the first hidden).
    Handle<Panel> m_playerList;
    Handle<Panel> m_playerListScrollBar;                        // +0x598
    Handle<TextPanel> m_playerListTitle;                        // +0x5a4
    Handle<ButtonPanel> m_newPlayerButton;                      // +0x5b0
    Handle<ButtonPanel> m_changePlayerButton;                   // +0x5bc
    Handle<ButtonPanel> m_deletePlayerButton;                   // +0x5c8
    ref_ptr<CommStateJoinGame> m_joinGame;                      // +0x5d4, the program mode while the menu is up
    bool m_playerRatingsShown;                                             // +0x5d8, set once 0x6ea990 said yes
    GameMusicTrack m_music;                                     // +0x5dc, the menu's music (track 0)
    LocalizedString m_optionsTitle;                             // +0x5e0, the options button's text
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(MainMenu, m_backgroundImageName) == 0x0, "");
static_assert(offsetof(MainMenu, m_dlcBannerPositions) == 0xc, "");
static_assert(offsetof(MainMenu, m_primaryButtons) == 0x18, "");
static_assert(sizeof(MainMenu) == 0x24, "");
static_assert(sizeof(MainMenuScreen::SubMenu) == 0xc, "");
static_assert(offsetof(MainMenuScreen, m_selected) == 0x27c, "");
static_assert(offsetof(MainMenuScreen, m_versionText) == 0x280, "");
static_assert(offsetof(MainMenuScreen, m_primaryButtons) == 0x298, "");
static_assert(offsetof(MainMenuScreen, m_primaryButtonTexts) == 0x304, "");
static_assert(offsetof(MainMenuScreen, m_subMenuButtons) == 0x370, "");
static_assert(offsetof(MainMenuScreen, m_playerNameText) == 0x37c, "");
static_assert(offsetof(MainMenuScreen, m_optionPanels) == 0x3a0, "");
static_assert(offsetof(MainMenuScreen, m_masterVolumeSlider) == 0x3ac, "");
static_assert(offsetof(MainMenuScreen, m_scrollInertiaSlider) == 0x3d0, "");
static_assert(offsetof(MainMenuScreen, m_masterVolumeTitle) == 0x3dc, "");
static_assert(offsetof(MainMenuScreen, m_scrollInertiaHigh) == 0x460, "");
static_assert(offsetof(MainMenuScreen, m_languageDropDown) == 0x46c, "");
static_assert(offsetof(MainMenuScreen, m_displayModeDropDown) == 0x484, "");
static_assert(offsetof(MainMenuScreen, m_checkBoxTitles) == 0x490, "");
static_assert(offsetof(MainMenuScreen, m_checkBoxes) == 0x508, "");
static_assert(offsetof(MainMenuScreen, m_hotkeysButton) == 0x580, "");
static_assert(offsetof(MainMenuScreen, m_playerList) == 0x58c, "");
static_assert(offsetof(MainMenuScreen, m_playerListTitle) == 0x5a4, "");
static_assert(offsetof(MainMenuScreen, m_deletePlayerButton) == 0x5c8, "");
static_assert(offsetof(MainMenuScreen, m_joinGame) == 0x5d4, "");
static_assert(offsetof(MainMenuScreen, m_playerRatingsShown) == 0x5d8, "");
static_assert(offsetof(MainMenuScreen, m_music) == 0x5dc, "");
static_assert(offsetof(MainMenuScreen, m_optionsTitle) == 0x5e0, "");
static_assert(sizeof(MainMenuScreen) == 0x5f4, "");
#endif
