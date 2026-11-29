// playerprofilemanager.cpp: the keeper of the player's profiles
// (playerprofilemanager.h) and a profile's own code (PlayerProfile and
// ScenarioCreateOptions, game/settings/playerprofile.h). Partly
// reconstructed: the loading of the profiles, which the engine's
// createContent runs, the constructors a first profile needs, the file of a
// profile's hotkeys, and the file's data.
//
// The file runs from 0x61e680 to 0x620ba0. It holds 0x620a20, which passes
// this file's path. The compiler emits a file's functions in the order of
// their decorated names: PlayerProfile's constructor (`??0`, 0x61e680) starts
// it, behind MultiPlayerQuickMatchOptions' functions (its deleting
// destructor `??_G` at 0x61dd90 could not precede a constructor in one file,
// and its member 0x61e3b0 is not a template); loadProfiles (0x620a20) ends
// it, as the constructor of PlayerProfiles (`??0`, 0x620be0) behind it could
// not follow it in one file, nor the function template at 0x620ba0
// (game/settings/playerprofiles.cpp). The file's data are the manager
// (0xaf2b24) and the path of the profiles (0xaf2b28), made by the static
// initialiser 359 (0x41e650); PlayerProfiles' writer (0x621680) reads that
// path too.
//
// In it but written elsewhere: ScenarioCreateOptions' deleting destructor
// (0x61f220) and the rest the compiler writes (the progresses' holder's
// destructor kept out of line for the unwinding, 0x61f000, and
// PlayerProfile's deleting one, 0x61f1f0). The tree of campaign progresses'
// template instances (0x61efc0, 0x61f2a0, 0x61f370) are claimed here.

#include "game/settings/playerprofilemanager.h"

#include <stddef.h>

#include <utility>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/log.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/reflect/pending.h"
#include "engine/serialize/serializestream.h"
#include "game/settings/settingsexchange.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "game/dlc/gameversionmanager.h"
#include "game/settings/difficulty.h"
#include "game/settings/gameoptions.h"
#include "game/settings/playerprofile.h"
#include "game/settings/playerprofiles.h"
#include "keptoutofline.h"

// Not reconstructed yet.

// Defined here.

PlayerProfileManager *g_playerProfileManager;
// 0x41e650 (static initialiser 359)
FilePath g_playerProfilesPath(StoragePoint::PROFILE, "Player.nfp");

// 0x61e680
// A new profile: the difficulty of the campaigns is Standard (the fourth
// level), the data set the current one for both kinds of game; each kind of
// game on each data set gets its options, with the packages of the data set
// (GetPackages(3)). The number of a data set is one local whose address the
// search takes, which gives the function its stack cookie (perhaps an inline
// accessor of GameDataSet's header). Same 0.95: the binary reads the other
// pointer again after the release in the two copy assignments of a counted
// pointer (as the Definitive Edition's ref_ptr does), where
// engine/core/refcounted.h's assignment reads it once; and the frame's slots.
PlayerProfile::PlayerProfile(Settings *parent, String name, int uniqueId)
    : Settings(parent), m_name(std::move(name)),
      mUniqueId(uniqueId)
{
    mrefCampaignDifficulty = g_difficulties[3];
    m_lobbyBrowserSettings = new LobbyBrowserSettings(this);
    mrefSinglePlayerGameDataSet = g_gameVersionManager->GetCurrentDataSet();
    mrefMultiPlayerGameDataSet = mrefSinglePlayerGameDataSet;
    int id = 0;
    GameDataSet *conquerors = g_dataSets.Find(id);
    id = 1;
    GameDataSet *expansions = g_dataSets.Find(id);
    ref_ptr<DlcOptions> conquerorsOptions = new DlcOptions(conquerors, conquerors->GetPackages(3));
    m_conquerorsSinglePlayerOptions = new GameOptions(0, ref_ptr<const DlcOptions>(conquerorsOptions.pointer), this);
    m_conquerorsMultiplayerOptions = new GameOptions(1, ref_ptr<const DlcOptions>(conquerorsOptions.pointer), this);
    ref_ptr<DlcOptions> expansionsOptions = new DlcOptions(expansions, expansions->GetPackages(3));
    m_expansionsSinglePlayerOptions = new GameOptions(0, ref_ptr<const DlcOptions>(expansionsOptions.pointer), this);
    m_expansionsMultiplayerOptions = new GameOptions(1, ref_ptr<const DlcOptions>(expansionsOptions.pointer), this);
    m_quickMatchOptions = new MultiPlayerQuickMatchOptions(this);
    m_scenarioCreateOptions = new ScenarioCreateOptions(this);
    unk_0x38 = 0;
    unk_0x3c = 0;
}

// 0x61f060, 0x61f1f0 (deleting)
// The members go, in the compiler's order (PlayerProfile::vfunc_1, 0x61f1f0,
// the deleting one, is the compiler's).
PlayerProfile::~PlayerProfile()
{
    m_conquerorsSinglePlayerOptions.pointer->releaseParent(this);
    m_conquerorsMultiplayerOptions.pointer->releaseParent(this);
    m_expansionsSinglePlayerOptions.pointer->releaseParent(this);
    m_expansionsMultiplayerOptions.pointer->releaseParent(this);
}

// 0x61ee40
// With the packages of the current data set.
ScenarioCreateOptions::ScenarioCreateOptions(Settings *parent)
    : Settings(parent),
      m_dlcOptions(new DlcOptions(g_gameVersionManager->GetCurrentDataSet(),
                                  g_gameVersionManager->GetCurrentDataSet()->GetPackages(3))),
      mScenarioStartMode(0)
{
}

// 0x61f000
// The progresses' holder's destructor (inline, the compiler's), kept out of
// line for the constructor's unwinding.
KEPT_OUT_OF_LINE_CALLED(CampaignProgressList::~CampaignProgressList);

// 0x61f220 (deleting)
// The compiler's destructor (not declared), expanded.
KEPT_OUT_OF_LINE_CALLED(ScenarioCreateOptions::~ScenarioCreateOptions);

// 0x61efc0
template
IntrusiveTree<CampaignProgress, &CampaignProgress::m_link, CampaignProgressOrder, false, true>::~IntrusiveTree();

// 0x61f2a0
template
void IntrusiveTree<CampaignProgress, &CampaignProgress::m_link, CampaignProgressOrder, false, true>::Remove(CampaignProgress *element);

// 0x61f370
template
void IntrusiveTree<CampaignProgress, &CampaignProgress::m_link, CampaignProgressOrder, false, true>::RemoveAll();

// 0x61f3c0
GameOptions *PlayerProfile::getSinglePlayerGameOptions()
{
    if (mrefSinglePlayerGameDataSet.pointer->GetSubscriptionState() == SteamApp::INSTALLED)
        return (&m_conquerorsSinglePlayerOptions)[(mrefSinglePlayerGameDataSet.pointer->m_id != 0) * 2].pointer;
    return m_conquerorsSinglePlayerOptions.pointer;
}

// 0x61f3f0
// "player%d.hki" of the profile's unique id, among the profiles' files.
FilePath PlayerProfile::getHotkeyFilePath()
{
    return FilePath(StoragePoint::PROFILE, String("player%d.hki", mUniqueId));
}

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// The marker between a profile's parts (0x9ce440).
static const int s_expectedMarkerValue = 123456;

// 0x620080
// The name in a buffer of 255, the unique id, the data sets and the four
// game options through a stream that counts what it writes, then the lobby's
// filters, the game screen's options and the campaigns' progress, between
// markers.
Result PlayerProfile::write(float version, Stream *stream)
{
    RESULT_CHECK(m_name.writeFixedBufferSize(0xff, stream));
    RESULT_CHECK(SWrite("", 0, "mUniqueId", stream, &mUniqueId));
    SerializeStream serializeStream(stream, 1);
    RESULT_CHECK(exchangeDataSets(version, &serializeStream));
    RESULT_CHECK(m_conquerorsSinglePlayerOptions.pointer->write(&serializeStream));
    RESULT_CHECK(m_conquerorsMultiplayerOptions.pointer->write(&serializeStream));
    RESULT_CHECK(m_expansionsSinglePlayerOptions.pointer->write(&serializeStream));
    RESULT_CHECK(m_expansionsMultiplayerOptions.pointer->write(&serializeStream));
    RESULT_CHECK(SWrite("", 0, "expectedMarkerValue", stream, &s_expectedMarkerValue));
    RESULT_CHECK(m_lobbyBrowserSettings.pointer->Serialize(version, &serializeStream));
    RESULT_CHECK(SWrite("", 0, "expectedMarkerValue", stream, &s_expectedMarkerValue));
    RESULT_CHECK(m_screenOptions.write(stream));
    bool unusedFlag = false;
    RESULT_CHECK(SWrite("", 0, "0", stream, &unusedFlag));
    RESULT_CHECK(SWrite("", 0, "expectedMarkerValue", stream, &s_expectedMarkerValue));
    int unusedNumber = 0;
    RESULT_CHECK(SWrite("", 0, "0", stream, &unusedNumber));
    RESULT_CHECK(m_campaignProgressList.write(stream));
    return Result("", 0);
}

// 0x61f4d0
// What write writes, in its order. The four options then get their players'
// places back, the flag and the number between the last markers are read and
// dropped, the campaigns' progress is given the version of the expansions'
// single player options (the old campaigns' names go by it), and the profile
// is made valid. The old name's test compares doubles (the version
// widened, 1.6 a double), as the executable does.
Result PlayerProfile::read(float version, Stream *stream)
{
    bool oldName = version < 1.6;
    RESULT_CHECK(m_name.readFixedBufferSize(0xff, stream, oldName));
    RESULT_CHECK(SRead("", 0, "& mUniqueId", stream, &mUniqueId));
    SerializeStream serializeStream(stream, 0);
    RESULT_CHECK(exchangeDataSets(version, &serializeStream));
    RESULT_CHECK(m_conquerorsSinglePlayerOptions.pointer->readFromProfile(version, stream));
    m_conquerorsSinglePlayerOptions.pointer->resetScenarioPlayers();
    RESULT_CHECK(m_conquerorsMultiplayerOptions.pointer->readFromProfile(version, stream));
    m_conquerorsMultiplayerOptions.pointer->resetScenarioPlayers();
    RESULT_CHECK(m_expansionsSinglePlayerOptions.pointer->readFromProfile(version, stream));
    m_expansionsSinglePlayerOptions.pointer->resetScenarioPlayers();
    RESULT_CHECK(m_expansionsMultiplayerOptions.pointer->readFromProfile(version, stream));
    m_expansionsMultiplayerOptions.pointer->resetScenarioPlayers();
    RESULT_CHECK(readExpectedMarker("", 0, "expectedMarkerValue", stream, s_expectedMarkerValue));
    RESULT_CHECK(m_lobbyBrowserSettings.pointer->Serialize(version, &serializeStream));
    RESULT_CHECK(readExpectedMarker("", 0, "expectedMarkerValue", stream, s_expectedMarkerValue));
    RESULT_CHECK(m_screenOptions.read(stream));
    bool hasShowDifficultyDialog = false;
    RESULT_CHECK(SRead("", 0, "& hasShowDifficultyDialog", stream, &hasShowDifficultyDialog));
    RESULT_CHECK(readExpectedMarker("", 0, "expectedMarkerValue", stream, s_expectedMarkerValue));
    int currentCampaignIndex = 0;
    RESULT_CHECK(SRead("", 0, "& currentCampaignIndex", stream, &currentCampaignIndex));
    RESULT_CHECK(m_campaignProgressList.read(stream, version, m_expansionsSinglePlayerOptions.pointer->mInternalVersion));
    makeValid();
    return Result("", 0);
}

// The argument itself, as a const reference: a temporary assigned by copy.
template <class T>
static inline const T &copyOf(const T &value)
{
    return value;
}

// 0x61fc50
// Data sets not installed are replaced by The Conquerors' (below the state
// 3, SteamApp::INSTALLED); each kind of game on each data set gets the data
// set's packages again; the options of a new scenario are made valid.
// 0.890 with `id` (constant-initialised) declared at the
// function's top: each option's counted copy is assigned by copy
// from its temporary, as the executable counts the new object and
// lets go of the old one without the move's flags.
// What is left is the frame's slots.
void PlayerProfile::makeValid()
{
    int id = 0;
    if (mrefMultiPlayerGameDataSet.pointer->GetSubscriptionState() < SteamApp::INSTALLED)
        mrefMultiPlayerGameDataSet = g_gameVersionManager->GetDefaultDataSet();
    if (mrefSinglePlayerGameDataSet.pointer->GetSubscriptionState() < SteamApp::INSTALLED)
        mrefSinglePlayerGameDataSet = g_gameVersionManager->GetDefaultDataSet();
    GameDataSet *conquerors = g_dataSets.Find(id);
    ref_ptr<DlcOptions> conquerorsOptions = new DlcOptions(conquerors, conquerors->GetPackages(3));
    m_conquerorsSinglePlayerOptions.pointer->mrefDlcOptions = copyOf(ref_ptr<const DlcOptions>(conquerorsOptions.pointer));
    m_conquerorsMultiplayerOptions.pointer->mrefDlcOptions = copyOf(ref_ptr<const DlcOptions>(conquerorsOptions.pointer));
    id = 1;
    GameDataSet *expansions = g_dataSets.Find(id);
    ref_ptr<DlcOptions> expansionsOptions = new DlcOptions(expansions, expansions->GetPackages(3));
    m_expansionsSinglePlayerOptions.pointer->mrefDlcOptions = copyOf(ref_ptr<const DlcOptions>(expansionsOptions.pointer));
    m_expansionsMultiplayerOptions.pointer->mrefDlcOptions = copyOf(ref_ptr<const DlcOptions>(expansionsOptions.pointer));
    m_scenarioCreateOptions.pointer->makeValid();
}

// 0x620780
Result PlayerProfile::exchangeDataSets(float version, SerializeStream *pS)
{
    if (version >= 1.26f) {
        RESULT_CHECK(Exchange("", 0, "&mrefSinglePlayerGameDataSet", pS, &mrefSinglePlayerGameDataSet));
        RESULT_CHECK(Exchange("", 0, "&mrefMultiPlayerGameDataSet", pS, &mrefMultiPlayerGameDataSet));
        RESULT_CHECK(m_quickMatchOptions.pointer->Serialize(pS));
        if (pS->m_mode == 0)
            RESULT_CHECK(m_scenarioCreateOptions.pointer->read(pS))
        else
            RESULT_CHECK(m_scenarioCreateOptions.pointer->write(pS))
    }
    if (version >= 2.02f)
        RESULT_CHECK(Exchange("", 0, "&mrefCampaignDifficulty", pS, &mrefCampaignDifficulty));
    return Result();
}

// 0x620a20
void PlayerProfileManager::loadProfiles()
{
    m_profiles = new PlayerProfiles();
    g_log->log(__FILEW__, __LINE__, "Main", true, "\nAbout to load player profile (player.nfp)..."); // :12
    if (!m_profiles.pointer->load(g_playerProfilesPath)) {
        m_profiles = new PlayerProfiles();
        m_profiles.pointer->makeValid();
    }
    g_log->log(__FILEW__, __LINE__, "Main", true, "...finished with player profile.\n"); // :31
}
