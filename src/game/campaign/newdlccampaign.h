// newdlccampaign.h: the campaigns of the later expansions (NewDlcCampaign,
// NewDlcCampaignGroup, NewDlcCampaignScenario, by RTTI), read from their
// packages' folders: the group from config.json, each campaign from the file
// the group names, and the data of each scenario's button and sequences
// (ScenarioInfo), which the reflection registers.
//
// Original path: game/campaign/newdlccampaign.cpp is the path its checks
// pass; the header's is not known. The class name ScenarioInfo is from RTTI
// (ReflectClass<ScenarioInfo>); the member names of ScenarioInfo are the
// ones the reflection registers, those of the others the names of the JSON
// members they are read from where they are read (game/campaign/
// newdlccampaign.cpp); every other name is ours. Partly reconstructed
// (newdlccampaign.cpp lists what is left).

#pragma once

#include <stddef.h>

#include <memory>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/json/json.h"
#include "engine/localization/stringserver.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "game/campaign/sequence.h"
#include "game/dlc/dlccampaign.h"
#include "game/ui/iconscreenpanel.h"

class NewDlcCampaign;
class NewDlcCampaignGroup;

class ScenarioInfo {
public:
    // Inline: the vector's reader expands it; 0x5545e0 is the copy the
    // compiler kept out of line (ReflectClass<ScenarioInfo>::create, 0x555dc0,
    // calls it).
    ScenarioInfo() {}

    void setCampaignScreenButton(const IconScreenButton &value) { m_campaignScreenButton = value; }
    IconScreenButton &getCampaignScreenButton() { return m_campaignScreenButton; }
    const IconScreenButton &getCampaignScreenButton() const { return m_campaignScreenButton; }
    void setIntroSequence(const Sequence &value) { m_introSequence = value; }
    Sequence &getIntroSequence() { return m_introSequence; }
    const Sequence &getIntroSequence() const { return m_introSequence; }
    void setWinSequence(const Sequence &value) { m_winSequence = value; }
    Sequence &getWinSequence() { return m_winSequence; }
    const Sequence &getWinSequence() const { return m_winSequence; }
    void setLoseSequence(const Sequence &value) { m_loseSequence = value; }
    Sequence &getLoseSequence() { return m_loseSequence; }
    const Sequence &getLoseSequence() const { return m_loseSequence; }

    IconScreenButton m_campaignScreenButton; // +0x0, "CampaignScreenButton"
    Sequence m_introSequence;                // +0x9c, "IntroSequence"
    Sequence m_winSequence;                  // +0xa8, "WinSequence"
    Sequence m_loseSequence;                 // +0xb4, "LoseSequence"
};

// Registers the class with the reflection (0x558b70).
void registerScenarioInfo();

// The class a campaign's group or a scenario's campaign is known to be here.
// A function template outside a class, so called: every instance is the
// same code, folded with the other functions that return their argument
// (0x426d40). The name is ours.
template <class T, class U>
T *campaignCast(U *object);

template <class T, class U>
T *campaignCast(U *object)
{
    return static_cast<T *>(object);
}

// A scenario of a campaign. 0x70 bytes. The deleting destructor (0x5552e0,
// the compiler's) serves OldDlcCampaignScenario too, the same code.
class NewDlcCampaignScenario : public DlcCampaignScenario {
public:
    NewDlcCampaignScenario(NewDlcCampaign *campaign, int index);    // 0x554510

    std::shared_ptr<void> createKeep() override;                    // slot 2, 0x555c90
    std::vector<ref_ptr<SequenceItem> > createWinSequence() override;  // slot 3, 0x5569a0
    std::vector<ref_ptr<SequenceItem> > createLoseSequence() override; // slot 4, 0x5568c0
    std::vector<ref_ptr<SequenceItem> > createIntroSequence() override; // slot 5, 0x556830

    // 0x556810: its campaign.
    NewDlcCampaign *getParentCampaign();
};

// A campaign of an expansion: the file of its scenarios, its button on its
// group's screen, its own screen, and its scenarios' data, as its JSON file
// has them. 0x254 bytes. The destructor is the compiler's (0x555160
// deleting).
class NewDlcCampaign : public DlcCampaign {
public:
    // The index is not kept: read gives the campaign its number.
    NewDlcCampaign(NewDlcCampaignGroup *group, int index);          // 0x554330

    ScreenPanel *createScreen() override;                           // slot 2, 0x555e50
    // The group button's text.
    const char *getLocalizedName() override;                        // slot 3, 0x556790

    // 0x556820: its group.
    NewDlcCampaignGroup *getParentGroup();
    // 0x5586b0: reads the campaign from its JSON file, then its file of
    // scenarios, which must have as many scenarios as the JSON describes,
    // and makes a scenario of each.
    Result read(const OmJson &json);

    String m_fileName;                          // +0x98, "FileName", in its group's folder
    IconScreenButton m_groupButton;             // +0xa4, "GroupButton"
    IconScreen m_scenarioSelectScreen;          // +0x140, "ScenarioSelectScreen"
    std::vector<ScenarioInfo> m_scenarioInfos;  // +0x240, "Scenarios"
    int unk_0x24c;                              // +0x24c
    int m_oneBasedIndex;                        // +0x250, "OneBasedIndex", its number
};

// A group of an expansion's campaigns: its package's folder, the texts its
// package brings, its screen, its button on the main menu. 0x1c0 bytes. The
// destructor is the compiler's (0x555200 deleting).
class NewDlcCampaignGroup : public DlcCampaignGroup {
public:
    NewDlcCampaignGroup(DlcPackage *package, int id, FilePath folder, const char *achievement);  // 0x5543f0

    // Reads the group and its campaigns from the folder.
    Result load() override;                                         // slot 2, 0x556a30
    const LocalizedString &getTitle() override;                     // slot 3, 0x556950
    const LocalizedString &getTooltip() override;                   // slot 4, 0x556960
    ScreenPanel *createScreen() override;                           // slot 5, 0x5561a0

    // 0x556800: its package's folder.
    const FilePath &getPackageFolder();

    IconScreen m_iconScreen;                    // +0x84, "IconScreen", of the group's screen
    FilePath m_folder;                          // +0x184
    LocalizedString m_title;                    // +0x194, "MainMenuButtonTitleKey"
    LocalizedString m_tooltip;                  // +0x1a8, "MainMenuButtonRolloverKey"
    ref_ptr<StringServer> m_strings;            // +0x1bc, the texts of the folder's strings
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ScenarioInfo, m_campaignScreenButton) == 0x0, "");
static_assert(offsetof(ScenarioInfo, m_introSequence) == 0x9c, "");
static_assert(offsetof(ScenarioInfo, m_winSequence) == 0xa8, "");
static_assert(offsetof(ScenarioInfo, m_loseSequence) == 0xb4, "");
static_assert(sizeof(ScenarioInfo) == 0xc0, "");
static_assert(sizeof(NewDlcCampaignScenario) == 0x70, "");
static_assert(offsetof(NewDlcCampaign, m_fileName) == 0x98, "");
static_assert(offsetof(NewDlcCampaign, m_groupButton) == 0xa4, "");
static_assert(offsetof(NewDlcCampaign, m_scenarioSelectScreen) == 0x140, "");
static_assert(offsetof(NewDlcCampaign, m_scenarioInfos) == 0x240, "");
static_assert(offsetof(NewDlcCampaign, m_oneBasedIndex) == 0x250, "");
static_assert(sizeof(NewDlcCampaign) == 0x254, "");
static_assert(offsetof(NewDlcCampaignGroup, m_iconScreen) == 0x84, "");
static_assert(offsetof(NewDlcCampaignGroup, m_folder) == 0x184, "");
static_assert(offsetof(NewDlcCampaignGroup, m_title) == 0x194, "");
static_assert(offsetof(NewDlcCampaignGroup, m_tooltip) == 0x1a8, "");
static_assert(offsetof(NewDlcCampaignGroup, m_strings) == 0x1bc, "");
static_assert(sizeof(NewDlcCampaignGroup) == 0x1c0, "");
#endif
