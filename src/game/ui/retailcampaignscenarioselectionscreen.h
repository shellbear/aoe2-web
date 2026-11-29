// retailcampaignscenarioselectionscreen.h: the screens of the original
// campaigns: the campaigns of a group (RetailCampaignSelectionScreen, by RTTI,
// "Campaign Game Screen") and the scenarios of a campaign
// (RetailCampaignScenarioSelectionScreen, "Game Mission Dialog", the old
// mission screen): a background of the campaign's, a title, a button for each
// (the rectangles of the group's position file), a text beside each, and back.
//
// Original path: not known; game/ui/retailcampaignscenarioselectionscreen.cpp
// is provisional, after the class. The names but the classes' are ours.

#pragma once

#include <stddef.h>

#include <utility>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/ui/screenpanel.h"

class ButtonPanel;
class CommandLine;
class Difficulty;
class DlcCampaignScenario;
class DropDownPanel;
class OldDlcCampaign;
class OldDlcCampaignGroup;
class TextPanel;
class TRIBE_Panel_Button;

// A button of the position file's: where it goes, and where its text goes.
struct CampaignButtonPosition {
    ui::Rect m_button;      // +0x0
    ui::Rect m_text;        // +0x10
};

// Adds the category "TRIBE_GAME_Mission_Screen" and its option to the command
// line (0x6fa810). The name is ours.
void installMissionScreenOptions(CommandLine *commandLine);

// 0x55b0a0: the rectangles of a position file, a resource of a number, of
// which there must be at least `required`.
Result readCampaignPositions(int resource, std::vector<CampaignButtonPosition> *positions, unsigned int required);

// 0x2ac bytes.
class RetailCampaignScenarioSelectionScreen : public ScreenPanel {
public:
    RetailCampaignScenarioSelectionScreen(const ref_ptr<OldDlcCampaign> &campaign); // 0x6f9e90
    ~RetailCampaignScenarioSelectionScreen() override;                  // 0x6fa4a0 is the deleting one

    // A scenario's button pressed (action 1 or 7 with the button's number).
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x6fa580

    // The difficulties the drop-down list offers.
    std::vector<ref_ptr<const Difficulty> > listDifficulties();         // 0x6fa700
    // The buttons of the scenarios, and their texts.
    void createScenarioButtons();                                       // 0x6fa830
    // Starts a scenario at the difficulty chosen, kept in the player's profile.
    void startScenario(ref_ptr<DlcCampaignScenario> scenario);          // 0x6fb030

    ref_ptr<OldDlcCampaign> m_campaign;         // +0x27c
    // +0x280: a counted pointer nothing here sets (the destructor releases it).
    ref_ptr<RefCounted> unk_0x280;              // +0x280
    char unk_0x284[0x8];                        // +0x284
    ButtonPanel *m_backButton;                  // +0x28c
    TextPanel *m_title;                         // +0x290
    TextPanel *m_difficultyTitle;               // +0x294
    DropDownPanel *m_difficulty;                // +0x298
    TextPanel *m_instructions;                  // +0x29c, 0 for a campaign without them
    // +0x2a0: each scenario's button and its text. 0x6f9c70 is the vector's
    // resize, 0x6fb140 (the other screen's) its growth.
    std::vector<std::pair<TRIBE_Panel_Button *, TextPanel *> > m_buttons;
};

// 0x2a0 bytes.
class RetailCampaignSelectionScreen : public ScreenPanel {
public:
    RetailCampaignSelectionScreen(const ref_ptr<OldDlcCampaignGroup> &group);   // 0x6fb300
    ~RetailCampaignSelectionScreen() override;                          // 0x6fb720 is the deleting one

    // The campaigns' buttons and texts.
    Result createCampaignButtons();                                     // 0x6fb880
    // Opens a campaign's screen of scenarios (a campaign's button's click).
    void openCampaign(const ref_ptr<OldDlcCampaign> &campaign);         // 0x6fc200

    TextPanel *m_title;                         // +0x27c
    char unk_0x280[0x8];                        // +0x280
    std::vector<std::pair<TRIBE_Panel_Button *, TextPanel *> > m_buttons; // +0x288
    ButtonPanel *m_backButton;                  // +0x294
    TextPanel *m_helpText;                      // +0x298
    ref_ptr<OldDlcCampaignGroup> m_group;       // +0x29c
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RetailCampaignScenarioSelectionScreen, m_campaign) == 0x27c, "");
static_assert(offsetof(RetailCampaignScenarioSelectionScreen, m_backButton) == 0x28c, "");
static_assert(offsetof(RetailCampaignScenarioSelectionScreen, m_instructions) == 0x29c, "");
static_assert(offsetof(RetailCampaignScenarioSelectionScreen, m_buttons) == 0x2a0, "");
static_assert(sizeof(RetailCampaignScenarioSelectionScreen) == 0x2ac, "");
static_assert(offsetof(RetailCampaignSelectionScreen, m_buttons) == 0x288, "");
static_assert(offsetof(RetailCampaignSelectionScreen, m_group) == 0x29c, "");
static_assert(sizeof(RetailCampaignSelectionScreen) == 0x2a0, "");
#endif
