// playerprofile.h: a player's profile: the name, the difficulty of the
// campaigns, the data sets last played, the options of the last games of
// each kind (single player and multiplayer, on each data set), of the lobby
// browser, of a quick match and of a new scenario. PlayerProfiles
// (game/settings/playerprofiles.h) keeps them and writes them to Player.nfp.
//
// Original path: not known; game/settings/playerprofile.h is provisional. The
// code lies in game/settings/playerprofilemanager.cpp (0x61e680 to
// 0x620ba0). The class names are from RTTI (PlayerProfile and
// ScenarioCreateOptions, both Settings). mUniqueId, mrefCampaignDifficulty,
// mrefSinglePlayerGameDataSet and mrefMultiPlayerGameDataSet are the names
// the checks of the profile's reading pass (0x61f4d0, 0x620780); every other
// name is ours. Partly reconstructed: the constructors, which a first
// profile needs; playerprofilemanager.cpp lists what is left.

#pragma once

#include <stddef.h>

#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/intrusivetree.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "game/dlc/gameversionmanager.h"
#include "game/settings/difficulty.h"
#include "game/settings/gamescreenoptions.h"
#include "game/settings/gameoptions.h"
#include "game/settings/lobbybrowsersettings.h"
#include "game/settings/multiplayerquickmatchoptions.h"

class SerializeStream;
class Stream;

// Not reconstructed yet.

class Campaign;
class CampaignProgress;

// The player's progress in a campaign (CampaignProgress, by RTTI; 0x34
// bytes). Its file, with ScenarioProgress' and CampaignProgressList's, lies around
// 0x604d90 to 0x606d00 (0x604d90 is the constructor that reads one, 0x6054e0
// the deleting destructor; the texts of the checks name "mScenarioProgress",
// "mCampaignProgress", "mStatus"). Only what the profile's tree of them needs
// is declared.
// The player's progress in a scenario (ScenarioProgress, by RTTI; 0x14
// bytes).
// 0x604b50 (game/settings/campaignprogress.cpp): a marker read from a stream
// and checked ("Bad Marker").
Result readExpectedMarker(const char *file, int line, const char *expression, Stream *pS, int expected);

class ScenarioProgress : public RefCounted {
public:
    // Inline at its one maker (0x6062b0): the members are set inside the
    // new-expression, so the pointer's null test stays after it.
    ScenarioProgress(CampaignProgress *parent, int index) : m_status(0), m_parent(parent), m_index(index) {}
    // 0x606100, 0x606b90: the status, as a byte (0; 1 and 2 are 1).
    Result read(Stream *pS);
    Result write(Stream *pS);

    int m_status;               // +0x8, 0 for not begun, 1 for begun or won
    CampaignProgress *m_parent; // +0xc
    int m_index;                // +0x10
};

class CampaignProgress : public RefCounted {
public:
    // 0x605420: the progress of a campaign's name, of a number of scenarios.
    CampaignProgress(String name, int scenarioCount);
    // 0x604d90: a progress read from a stream; options older than 1004 name
    // some campaigns otherwise.
    CampaignProgress(Result &result, Stream *pS, float optionsVersion);
    // 0x606390: the progress written.
    Result write(Stream *pS);
    // 0x6062b0: makes the scenarios' progress up to a number.
    void ensureScenarios(unsigned int count);
    // 0x605ae0: how many scenarios may be played: all with the option that
    // reveals them (0xaf2890), else up to the first not begun, with it.
    unsigned int unlockedScenarios();
    // 0x605be0: whether every scenario is won.
    bool isCompleted();
    // 0x605b20: the progress of a scenario of an index, which must exist.
    ScenarioProgress *scenarioAt(int index);
    // 0x605c10: the progress of a scenario of an index, made if need be.
    ScenarioProgress *getScenario(int index);

    String m_campaignName;                 // +0x8, the campaign's name
    bool m_firstTime;                  // +0x14, mFirstTime (written as an int)
    std::vector<ref_ptr<ScenarioProgress> > m_scenarios;    // +0x18
    IntrusiveTreeLink m_link;       // +0x24, in CampaignProgressList's tree
};

// The order of the tree of campaign progresses: by the campaigns' names.
struct CampaignProgressOrder {
    int operator()(const CampaignProgress &progress, const CampaignProgress &other) const
    {
        return strcmp(progress.m_campaignName.cString(), other.m_campaignName.cString());
    }
    int operator()(const CampaignProgress &progress, const String &name) const
    {
        return strcmp(progress.m_campaignName.cString(), name.cString());
    }
};

// The player's progress in the campaigns (class name not known): a name,
// then the tree of the progress in each campaign, which holds a reference
// to each (its Remove, 0x61f2a0, lets go of one). Inline; 0x61f000 is its
// destructor kept out of line, 0x605c30 its reading, of the campaigns'
// progress' file.
class CampaignProgressList {
public:
    // 0x605c30: the progresses read, each behind a marker from the profile
    // version 1.15.
    Result read(Stream *pS, float version, float optionsVersion);
    // 0x606860 (game/settings/campaignprogress.cpp): the progresses written,
    // their count first, each followed by a marker.
    Result write(Stream *pS);
    // 0x605940: the progress of a campaign, made if it has none, with as
    // many scenarios as the campaign.
    CampaignProgress *getProgress(Campaign *campaign);
    // 0x605b30: whether the campaign has a progress (the multiplayer
    // screens' only caller, 0x5bf257).
    bool hasProgress(Campaign *campaign);
    // 0x606830: a campaign's mission (given by the scenario server) marked
    // won.
    void markMissionWon(RefCounted *mission);

    String m_lastCampaignName;         // +0x0
    IntrusiveTree<CampaignProgress, &CampaignProgress::m_link, CampaignProgressOrder, false, true> m_campaignProgress; // +0xc
};

// Defined in game/settings/playerprofilemanager.cpp.

// The options of a new scenario (ScenarioCreateOptions, by RTTI), 0x14
// bytes. Its slot 3 is 0x622de0, of another file.
class ScenarioCreateOptions : public Settings {
public:
    ScenarioCreateOptions(Settings *parent);        // 0x61ee40
    void makeValid() override;                      // 0x622de0
    // 0x622e00, 0x623200 (game/settings/scenariocreateoptions.cpp): read and
    // write the options: the version, the content options, the start mode.
    // The reading is not reconstructed yet.
    Result read(Stream *pS);
    Result write(Stream *pS);
    // The deleting destructor (0x61f220) is the compiler's.

    // The version the options are written in (0x9ce7bc, 3).
    static const int VERSION = 3;

    ref_ptr<DlcOptions> m_dlcOptions;               // +0xc
    int mScenarioStartMode;                         // +0x10
};

class PlayerProfile : public Settings {
public:
    // 0x61e680
    PlayerProfile(Settings *parent, String name, int uniqueId);
    // 0x61f060: lets the four game options go of the profile first (slot 1
    // is its deleting destructor, 0x61f1f0).
    virtual ~PlayerProfile();
    // Slot 2: Settings's, as GameOptions has it (the linker kept one copy of
    // the two, 0x610ed0): the profile asks its parent to save it.
    Result save() override { return Settings::save(); }
    // 0x61fc50: gives the profile data sets that can be played.
    void makeValid() override;

    // 0x61f4d0, 0x620080: read and write the profile.
    Result read(float version, Stream *stream);
    Result write(float version, Stream *stream);
    // 0x620780: the profile's data sets, its quick match's and scenario
    // creation's options and its campaigns' difficulty, read or written by
    // the stream's direction.
    Result exchangeDataSets(float version, SerializeStream *pS);
    // 0x61f3f0: the file of the profile's hotkeys ("player%d.hki" of its
    // unique id); Game::setup_hotkeys reads it.
    FilePath getHotkeyFilePath();
    // 0x61f3c0: the options of the profile's last single player game on its
    // single player data set: the expansions' (+0x54) when that data set is
    // installed and is not The Conquerors' (number 0), else The Conquerors'
    // (+0x4c).
    GameOptions *getSinglePlayerGameOptions();

    GameScreenOptions m_screenOptions;              // +0xc
    String m_name;                                  // +0x14
    int mUniqueId;                                  // +0x20
    ref_ptr<const Difficulty> mrefCampaignDifficulty;       // +0x24
    ref_ptr<LobbyBrowserSettings> m_lobbyBrowserSettings;   // +0x28
    ref_ptr<GameDataSet> mrefSinglePlayerGameDataSet;       // +0x2c
    int m_singlePlayerMod;                                   // +0x30, not set by the constructor
    ref_ptr<GameDataSet> mrefMultiPlayerGameDataSet;        // +0x34
    int unk_0x38;                                   // +0x38
    int unk_0x3c;                                   // +0x3c
    String unk_0x40;                                // +0x40
    // The options of the last games: single player (0) and multiplayer (1)
    // on The Conquerors' data set, then on the expansions'.
    ref_ptr<GameOptions> m_conquerorsSinglePlayerOptions;                  // +0x4c
    ref_ptr<GameOptions> m_conquerorsMultiplayerOptions;                  // +0x50
    ref_ptr<GameOptions> m_expansionsSinglePlayerOptions;                  // +0x54
    ref_ptr<GameOptions> m_expansionsMultiplayerOptions;                  // +0x58
    ref_ptr<ScenarioCreateOptions> m_scenarioCreateOptions;         // +0x5c
    ref_ptr<MultiPlayerQuickMatchOptions> m_quickMatchOptions;      // +0x60
    CampaignProgressList m_campaignProgressList;                           // +0x64
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(CampaignProgress, m_link) == 0x24, "");
static_assert(sizeof(CampaignProgress) == 0x34, "");
static_assert(sizeof(CampaignProgressList) == 0x2c, "");
static_assert(offsetof(ScenarioCreateOptions, m_dlcOptions) == 0xc, "");
static_assert(sizeof(ScenarioCreateOptions) == 0x14, "");
static_assert(offsetof(PlayerProfile, m_screenOptions) == 0xc, "");
static_assert(offsetof(PlayerProfile, m_name) == 0x14, "");
static_assert(offsetof(PlayerProfile, mUniqueId) == 0x20, "");
static_assert(offsetof(PlayerProfile, mrefCampaignDifficulty) == 0x24, "");
static_assert(offsetof(PlayerProfile, mrefSinglePlayerGameDataSet) == 0x2c, "");
static_assert(offsetof(PlayerProfile, mrefMultiPlayerGameDataSet) == 0x34, "");
static_assert(offsetof(PlayerProfile, unk_0x40) == 0x40, "");
static_assert(offsetof(PlayerProfile, m_conquerorsSinglePlayerOptions) == 0x4c, "");
static_assert(offsetof(PlayerProfile, m_scenarioCreateOptions) == 0x5c, "");
static_assert(offsetof(PlayerProfile, m_campaignProgressList) == 0x64, "");
static_assert(sizeof(PlayerProfile) == 0x90, "");
#endif
