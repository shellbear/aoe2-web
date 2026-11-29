// campaignmenuscreen.h: the menu of the campaigns (CampaignMenuScreen, by
// RTTI; 0x358 bytes): seven pictured buttons (back and the five groups of
// the official campaigns; the layout's), each with its text over it, the
// list of the player's own campaigns beside them, the titles of both, and
// the rollover help. Partly reconstructed: campaignmenuscreen.cpp says what.
//
// Original path: not known (provisional). The class name CampaignMenu is
// from RTTI (ReflectClass<CampaignMenu>); the member names are the ones the
// reflection registers (game/ui/campaignmenuscreen.cpp).

#pragma once

#include <vector>

#include "engine/core/handleobject.h"
#include "engine/ui/buttondrawablecontrolpanel.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/textpanel.h"
#include "game/ui/filescreen.h"
#include "game/ui/iconscreenpanel.h"

class BaseGame;
class Campaign;

class CampaignMenu {
public:
    void setBackgroundImageName(const String &value) { m_backgroundImageName = value; }
    String &getBackgroundImageName() { return m_backgroundImageName; }
    const String &getBackgroundImageName() const { return m_backgroundImageName; }
    void setPrimaryButtons(const std::vector<IconScreenButton> &value) { m_primaryButtons = value; }
    std::vector<IconScreenButton> &getPrimaryButtons() { return m_primaryButtons; }
    const std::vector<IconScreenButton> &getPrimaryButtons() const { return m_primaryButtons; }
    void setUnavailableCampaignButtonShrinkDistance(const int &value)
    {
        m_unavailableCampaignButtonShrinkDistance = value;
    }
    int &getUnavailableCampaignButtonShrinkDistance() { return m_unavailableCampaignButtonShrinkDistance; }
    const int &getUnavailableCampaignButtonShrinkDistance() const { return m_unavailableCampaignButtonShrinkDistance; }

    String m_backgroundImageName;                   // +0x0, "BackgroundImageName"
    std::vector<IconScreenButton> m_primaryButtons; // +0xc, "PrimaryButtons"
    int m_unavailableCampaignButtonShrinkDistance;  // +0x18, "UnavailableCampaignButtonShrinkDistance"
};

// Registers the class with the reflection (0x643c70).
void registerCampaignMenu();

class CampaignMenuScreen : public ScreenPanel {
public:
    // What a primary button does when it is pressed.
    typedef void (CampaignMenuScreen::*Action)();

    // The screen; `unk` is the list's first argument, not read (TODO(decomp)).
    CampaignMenuScreen(BaseGame *game, int unk);                        // 0x63dd90
    ~CampaignMenuScreen() override;                                     // 0x63e910 is the deleting one

    // The executable's override only hands on to the base's.
    int handle_update() override;                                       // slot 17, 0x642410
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x63f750

    // The primary buttons: the layout's by their names, in the table's order.
    void createPrimaryButtons(const CampaignMenu &menu);                // 0x640450
    // A primary button and its text. A group's button (groupId not 0) has
    // its group's title and rollover; one whose group is not installed is
    // drawn shrunk, its text in another colour.
    ButtonDrawableControlPanel *createPrimaryButton(int index, int selectable, const IconScreenButton &button,
                                                    Action action, int groupId, const CampaignMenu &menu,
                                                    const char *iconName); // 0x63f8c0
    // The list of the player's own campaigns.
    void createCustomCampaignList(int unk);                             // 0x640650
    // The layout, the background, the titles and the buttons.
    void createControls();                                              // 0x6412c0
    // A primary button was pressed.
    void selectPrimaryButton(int index, int selectable, const String &title, Action action); // 0x642650
    // The back button: back to the main menu, on the next pass of the main
    // loop.
    void goBack();                                                      // 0x642420
    // A group's button: its screen, or the Steam store's question for a
    // group not installed.
    void openGroup();                                                   // 0x6424b0
    // A campaign of the list was chosen: its scenarios' icon screen.
    void startCustomCampaign(const ref_ptr<Campaign> &campaign);        // 0x642670

    int m_selected;                                     // +0x27c, 0xff for none
    Handle<ButtonDrawableControlPanel> m_primaryButtons[7];     // +0x280
    Handle<TextPanel> m_primaryButtonTexts[7];          // +0x2d4
    Handle<TextPanel> m_helpText;                       // +0x328
    Handle<TextPanel> m_officialTitle;                  // +0x334
    Handle<TextPanel> m_communityTitle;                 // +0x340
    DlcColumns m_columns;                               // +0x34c
    BaseGame *m_game;                                   // +0x354
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(CampaignMenuScreen, m_selected) == 0x27c, "");
static_assert(offsetof(CampaignMenuScreen, m_primaryButtons) == 0x280, "");
static_assert(offsetof(CampaignMenuScreen, m_primaryButtonTexts) == 0x2d4, "");
static_assert(offsetof(CampaignMenuScreen, m_helpText) == 0x328, "");
static_assert(offsetof(CampaignMenuScreen, m_columns) == 0x34c, "");
static_assert(offsetof(CampaignMenuScreen, m_game) == 0x354, "");
static_assert(sizeof(CampaignMenuScreen) == 0x358, "");
static_assert(offsetof(CampaignMenu, m_backgroundImageName) == 0x0, "");
static_assert(offsetof(CampaignMenu, m_primaryButtons) == 0xc, "");
static_assert(offsetof(CampaignMenu, m_unavailableCampaignButtonShrinkDistance) == 0x18, "");
static_assert(sizeof(CampaignMenu) == 0x1c, "");
#endif
