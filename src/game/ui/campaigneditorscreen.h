// campaigneditorscreen.h: the campaign editor (CampaignEditorScreen, by
// RTTI): a campaign of the player's own made of scenarios. A drop-down list
// of the campaigns there are (and a new one), the campaign's file name, the
// list of the scenarios there are and the list of the campaign's, and the
// buttons Add, Remove, Up, Down, Save and Back.
//
// Original path: not known; game/ui/campaigneditorscreen.cpp is provisional,
// after the class. The class name is from RTTI (the vtable at 0x9d3dfc, slot
// 0 at 0x6a4f70); every other name here is ours. The texts are the string
// tables' 11201 to 11212 and 11221, 11222.
//
// The class's own virtual table overrides one slot: the destructor (slot 0,
// 0x6a4f70); every other slot is ScreenPanel's. The constructor's stores give
// the members, at these offsets:
//   +0x27c  the columns of the two lists (DlcColumns, game/ui/filescreen.h)
//   +0x284  the campaign's list changed since it was opened or saved (bool)
//   +0x288  the scenarios there are, those not in the campaign (ListPanel *)
//   +0x28c  the campaign's scenarios, in their order      (ListPanel *)
//   +0x290  the campaign's file name                      (EditPanel *)
//   +0x294  the campaigns                                 (DropDownPanel *)

#pragma once

#include <stddef.h>

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "engine/ui/screenpanel.h"
#include "game/ui/filescreen.h"

class Campaign;
class CampaignScenario;
class DropDownPanel;
class EditPanel;
class GameFileInfo;
class ListPanel;

class CampaignEditorScreen : public ScreenPanel {
public:
    // 0x6a4260 (2,560 bytes). The screen, its lists filled and the new
    // campaign chosen.
    CampaignEditorScreen();
    // Slot 0, 0x6a4f70 (deleting); the destructor is the compiler's.
    ~CampaignEditorScreen() override;

    // 0x6a5880: Add (and a scenario's double click): the chosen scenario
    // moved to the end of the campaign's.
    void addScenario();
    // 0x6a5950: a line of a list for a scenario's file: its packages, its
    // name and its kind.
    void addScenarioLine(ListPanel *list, const ref_ptr<GameFileInfo> &file);
    // 0x6a5a80: Yes to extracting a campaign's missing scenarios: each
    // written out of the campaign and listed, then the campaign opened; a
    // failure is shown instead.
    void extractMissingScenarios(const std::vector<CampaignScenario *> &missing);
    // 0x6a5c60: the campaigns' drop-down list filled (the new campaign
    // first) and the new one chosen.
    void fillCampaignDropDown();
    // 0x6a5f00: the scenarios' list filled with the scenarios there are.
    void fillScenarioList();
    // 0x6a6020: a campaign opened into the lists (none: a new one): its
    // scenarios moved from the scenarios' list into the campaign's. One the
    // list lacks asks whether to extract them, unless `asked`.
    void openCampaign(const ref_ptr<Campaign> &campaign, bool asked);
    // 0x6a64f0: the name of a new campaign: "New Campaign", then with a
    // number, until no file has it.
    String makeNewCampaignName();
    // 0x6a67d0: the campaign's scenarios moved back into the scenarios'
    // list.
    void clearCampaignScenarios();
    // 0x6a68b0, 0x6a68d0: Down and Up: the campaign's chosen scenario moved
    // a place.
    void moveScenarioDown();
    void moveScenarioUp();
    // 0x6a68f0: Back: the screen closed, after asking whether to save
    // changes.
    void onBackClicked();
    // 0x6a6ad0: a campaign chosen in the drop-down list: opened, after
    // asking whether to save changes.
    void onCampaignChosen(int choice);
    // 0x6a6d70: Remove: the campaign's chosen scenario moved back into the
    // scenarios' list.
    void removeScenario();
    // 0x6a6e40: Save: the campaign's file written from the name and the
    // campaign's scenarios, and chosen in the drop-down list.
    void saveCampaign();

    DlcColumns m_columns;               // +0x27c
    bool m_changed;                     // +0x284
    ListPanel *m_scenarioList;          // +0x288
    ListPanel *m_campaignList;          // +0x28c
    EditPanel *m_nameInput;             // +0x290
    DropDownPanel *m_campaigns;         // +0x294
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(CampaignEditorScreen, m_columns) == 0x27c, "");
static_assert(offsetof(CampaignEditorScreen, m_changed) == 0x284, "");
static_assert(offsetof(CampaignEditorScreen, m_scenarioList) == 0x288, "");
static_assert(offsetof(CampaignEditorScreen, m_campaignList) == 0x28c, "");
static_assert(offsetof(CampaignEditorScreen, m_nameInput) == 0x290, "");
static_assert(offsetof(CampaignEditorScreen, m_campaigns) == 0x294, "");
static_assert(sizeof(CampaignEditorScreen) == 0x298, "");
#endif
