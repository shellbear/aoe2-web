// olddlccampaign.h: the campaigns of The Age of Kings, The Conquerors and The
// Forgotten (OldDlcCampaignGroup, OldDlcCampaign and OldDlcCampaignScenario,
// by RTTI), which the game makes (game/dlc/gameversionmanager.cpp): each
// group knows the folder and the names of its campaigns' files, each
// campaign reads its file and has a scenario for each one the file has.
//
// Original path: not known; game/campaign/olddlccampaign.cpp is provisional,
// after game/campaign/newdlccampaign.cpp (the path the later expansions'
// campaigns pass for their checks). Every name but the classes' is ours.
// Partly reconstructed: what GameVersionManager::setup reaches
// (olddlccampaign.cpp lists the rest).

#pragma once

#include <stddef.h>

#include <memory>
#include <vector>

#include "engine/filesystem/filepath.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "game/campaign/sequenceitem.h"
#include "game/dlc/dlccampaign.h"

class OldDlcCampaign;

// A group of campaigns: their folder and the names of their files
// ("<folder>\<prefix><number><extension>": dlc0\kings\cam1.cpn), the texts
// of its screen and of its button on the main menu. 0x100 bytes.
class OldDlcCampaignGroup : public DlcCampaignGroup {
public:
    // 0x559670: the screen's title, the main menu button's title and its
    // rollover text, the place of the list on the screen; unk10 and unk11
    // are not known (50344, 53020, 53030; 0, 300, 500).
    OldDlcCampaignGroup(DlcPackage *package, int id, FilePath folder, String prefix, String extension,
                        LocalizedString screenTitle, LocalizedString title, LocalizedString tooltip,
                        ui::Rect area, int positionsResourceBase, int textIdOffset, const char *achievement);

    // The campaigns are made by the game: nothing to read.
    Result load() override;                                         // slot 2, 0x5470c0 (folded)
    const LocalizedString &getTitle() override;                     // slot 3, 0x55a4d0
    const LocalizedString &getTooltip() override;                   // slot 4, 0x55a4e0
    // A RetailCampaignSelectionScreen of itself.
    ScreenPanel *createScreen() override;                           // slot 5, 0x559c60
    // 0x55a990: the file of its screen's panel: "<prefix>.sin".
    FilePath getBackgroundFile();

    // 0x55ab70: the path of the file of a campaign's number.
    FilePath makeCampaignPath(unsigned int number);

    ui::Rect m_area;                        // +0x84, of the list of the campaigns
    int m_positionsResourceBase;                           // +0x94
    int m_textIdBase;                           // +0x98
    FilePath m_folder;                      // +0x9c
    String m_prefix;                        // +0xac
    String m_extension;                     // +0xb8
    LocalizedString m_screenTitle;          // +0xc4, of the group's screen
    LocalizedString m_title;                // +0xd8, of its button on the main menu
    LocalizedString m_tooltip;              // +0xec
};

// A scenario of a campaign. 0x70 bytes. The deleting destructor the
// compiler writes is NewDlcCampaignScenario's (0x5552e0), the same code.
class OldDlcCampaignScenario : public DlcCampaignScenario {
public:
    OldDlcCampaignScenario(OldDlcCampaign *campaign, int index);    // 0x5598c0

    std::shared_ptr<void> createKeep() override;                    // slot 2, 0x559a70
    std::vector<ref_ptr<SequenceItem> > createWinSequence() override;  // slot 3, 0x55aa70
    std::vector<ref_ptr<SequenceItem> > createLoseSequence() override; // slot 4, 0x55a470
    std::vector<ref_ptr<SequenceItem> > createIntroSequence() override; // slot 5, 0x559f00

    // 0x55a4f0: the steps that follow the scenario: the game's scenario's movie
    // of a win or a loss, and only after a win the scenario's closing show.
    std::vector<ref_ptr<SequenceItem> > createEndSequence(bool won);
    // 0x559d20: the text of its name in the language.
    LocalizedString getNameText();
    // Its campaign: the same bytes as NewDlcCampaignScenario's, which the
    // linker kept (0x556810).
    OldDlcCampaign *getParentCampaign();
};

// A campaign: its file, of its group's folder and its number. 0x98 bytes.
// The deleting destructor (0x559920) is the compiler's.
class OldDlcCampaign : public DlcCampaign {
public:
    // Reads the file, which must not fail, and makes a scenario of each of
    // the file's.
    OldDlcCampaign(OldDlcCampaignGroup *group, int number, const char *achievement);   // 0x5594a0

    ScreenPanel *createScreen() override;                           // slot 2, 0x559ba0
    const char *getLocalizedName() override;                        // slot 3, 0x559e50

    // 0x55a7e0: the resource of its position file.
    int getPositionsResource();
    // 0x55a800: the rollover of its button (a number of the language).
    LocalizedString getTitleText();
    // 0x559dc0: its name.
    LocalizedString getTooltipText();
    // 0x55a890: the file of its screen's panel: "<prefix><number>.sin".
    FilePath getBackgroundFile();
    // Its group: the same bytes as NewDlcCampaign's, which the linker kept
    // (0x556820).
    OldDlcCampaignGroup *getParentGroup();
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(OldDlcCampaignGroup, m_area) == 0x84, "");
static_assert(offsetof(OldDlcCampaignGroup, m_positionsResourceBase) == 0x94, "");
static_assert(offsetof(OldDlcCampaignGroup, m_folder) == 0x9c, "");
static_assert(offsetof(OldDlcCampaignGroup, m_prefix) == 0xac, "");
static_assert(offsetof(OldDlcCampaignGroup, m_extension) == 0xb8, "");
static_assert(offsetof(OldDlcCampaignGroup, m_screenTitle) == 0xc4, "");
static_assert(offsetof(OldDlcCampaignGroup, m_title) == 0xd8, "");
static_assert(offsetof(OldDlcCampaignGroup, m_tooltip) == 0xec, "");
static_assert(sizeof(OldDlcCampaignGroup) == 0x100, "");
static_assert(sizeof(OldDlcCampaignScenario) == 0x70, "");
static_assert(sizeof(OldDlcCampaign) == 0x98, "");
#endif
