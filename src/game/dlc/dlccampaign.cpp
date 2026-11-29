// dlccampaign.cpp: the campaigns of the packages, their groups and the trees
// of both (dlccampaign.h). Partly reconstructed: what
// GameVersionManager::setup reaches (the making and destruction of the
// campaigns and the groups, a campaign's init and a group's getCampaign),
// with the instances of the trees' template the file is the first to need.
//
// Original path: not known; game/dlc/dlccampaign.cpp is provisional, after
// the classes. The file lies among the files of game/dlc/: the civilizations'
// file (game/dlc/civilization.cpp) ends in front of it, and it runs
// from 0x5cbee0 (DlcCampaign's constructor) to about 0x5ce010, where the functions
// that DlcOptions' file calls begin (0x5ce010, 0x5ce0d0: their callers lie
// at 0x5d1c58 and 0x5d1d4b). The compiler emits a file's functions in the
// order of their decorated names: here the constructors, the destructors
// (the trees' among them), the trees' members with a capital initial (and
// DlcCampaignFileOrder::GetKey between GetFirst and GetNext), the standard
// library's `?_` members, then the members with a small initial, whose names
// here are chosen to fit (getCampaign, getCampaignScenario, getFilePath,
// getGroups, init). Its data are the tree of groups (0xaf260c, the static
// initialiser 293) and the tree of campaigns (0xaf262c, 294).
//
// In it but written elsewhere:
//   0x5cc430, 0x5cc460    the deleting destructors, which the compiler writes
//   0x5cd3d0              std::unordered_map's _Init (the maps' constructors)
//   0x5cd280              the deleting destructor of a std::function's
//                         holder of a lambda (the standard library's)

#include "game/dlc/dlccampaign.h"

#include <stddef.h>

#include "Decomp/Placeholders.h"
#include "engine/core/errors.h"
#include "game/campaign/scenarioserver.h"
#include "game/campaign/sequencer.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/dlc/dlcpackage.h"
#include "game/filetypes/gamefiletype.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "game/settings/playerprofile.h"
#include "game/settings/playerprofilemanager.h"
#include "game/settings/playerprofiles.h"

// Defined here.

// 0x41c820 (static initialiser 293)
DlcCampaignGroupTree g_dlcCampaignGroups;
// 0x41c800 (static initialiser 294)
DlcCampaignFileTree g_dlcCampaigns;

// 0x5cbee0
DlcCampaign::DlcCampaign(DlcCampaignGroup *group, const char *achievement)
    : m_group(group), m_achievement(achievement)
{
}

// 0x5cc060
DlcCampaignGroup::DlcCampaignGroup(DlcPackage *package, int id, const char *achievement)
    : m_package(package), m_id(id), m_achievement(achievement)
{
    package->m_campaignGroups.push_back(this);
    g_dlcCampaignGroups.Insert(this);
}

// 0x5cc210
template
IntrusiveTree<DlcCampaign, &DlcCampaign::m_groupLink, DlcCampaignNumberOrder, false, true>::~IntrusiveTree();

// 0x5cc250
template
IntrusiveTree<DlcCampaign, &DlcCampaign::m_link, DlcCampaignFileOrder>::~IntrusiveTree();

// 0x5cc260
template
IntrusiveTree<DlcCampaignGroup, &DlcCampaignGroup::m_link, DlcCampaignGroupOrder>::~IntrusiveTree();

// 0x5cc270, 0x5cc430 (deleting)
DlcCampaign::~DlcCampaign()
{
    if (m_campaign.pointer != NULL)
        g_dlcCampaigns.Remove(this);
}

// 0x5cc370, 0x5cc460 (deleting)
DlcCampaignGroup::~DlcCampaignGroup()
{
    g_dlcCampaignGroups.Remove(this);
}

// 0x5cc490
template
DlcCampaign *IntrusiveTree<DlcCampaign, &DlcCampaign::m_groupLink, DlcCampaignNumberOrder, false, true>::Find<int>(const int &key);

// 0x5cc560
template
DlcCampaignGroup *IntrusiveTree<DlcCampaignGroup, &DlcCampaignGroup::m_link, DlcCampaignGroupOrder>::Find<int>(const int &key);

// 0x5cc630
template
DlcCampaignGroup *IntrusiveTree<DlcCampaignGroup, &DlcCampaignGroup::m_link, DlcCampaignGroupOrder>::FromLink(
    IntrusiveTreeLink *link);

// 0x5cc640
template
DlcCampaign *IntrusiveTree<DlcCampaign, &DlcCampaign::m_link, DlcCampaignFileOrder>::GetFirst();

// 0x5cc680
template
DlcCampaignGroup *IntrusiveTree<DlcCampaignGroup, &DlcCampaignGroup::m_link, DlcCampaignGroupOrder>::GetFirst();

// 0x5cc6c0
// The key made in a lambda: the executable keeps a flag for a second
// String returned by value (0.851 returned directly, exact so).
inline String DlcCampaignFileOrder::GetKey(const DlcCampaign &campaign)
{
    return [&]() { return campaign.getFilePath().getBaseName(); }();
}

__forceinline int DlcCampaignFileOrder::operator()(const DlcCampaign &campaign, const DlcCampaign &other) const
{
    return strcmp(GetKey(campaign).cString(), GetKey(other).cString());
}

// 0x5cc780
template
DlcCampaign *IntrusiveTree<DlcCampaign, &DlcCampaign::m_link, DlcCampaignFileOrder>::GetNext(DlcCampaign *element);

// 0x5cc7c0
template
DlcCampaignGroup *IntrusiveTree<DlcCampaignGroup, &DlcCampaignGroup::m_link, DlcCampaignGroupOrder>::GetNext(DlcCampaignGroup *element);

// 0x5cc800
template
void IntrusiveTree<DlcCampaign, &DlcCampaign::m_groupLink, DlcCampaignNumberOrder, false, true>::Insert(DlcCampaign *element);

// 0x5cc8f0
template
void IntrusiveTree<DlcCampaign, &DlcCampaign::m_link, DlcCampaignFileOrder>::Insert(DlcCampaign *element);

// 0x5cc9e0
template
void IntrusiveTree<DlcCampaignGroup, &DlcCampaignGroup::m_link, DlcCampaignGroupOrder>::Insert(DlcCampaignGroup *element);

// 0x5ccad0
template
void IntrusiveTree<DlcCampaign, &DlcCampaign::m_groupLink, DlcCampaignNumberOrder, false, true>::InsertHelp(IntrusiveTreeLink *z);

// 0x5ccb90
// 0.687 (0.608 without the file order's comparison __forceinline in
// dlccampaign.h): the executable expands the comparison's key (the
// campaign's FilePath copied member by member, then getBaseName) for both
// campaigns, where this build calls FilePath's implicit copy out of line;
// GetKey __forceinline changed nothing (two attempts).
template
void IntrusiveTree<DlcCampaign, &DlcCampaign::m_link, DlcCampaignFileOrder>::InsertHelp(IntrusiveTreeLink *z);

// 0x5cce50
template
void IntrusiveTree<DlcCampaignGroup, &DlcCampaignGroup::m_link, DlcCampaignGroupOrder>::InsertHelp(IntrusiveTreeLink *z);

// 0x5ccf10
template
void IntrusiveTree<DlcCampaign, &DlcCampaign::m_groupLink, DlcCampaignNumberOrder, false, true>::Remove(DlcCampaign *element);

// 0x5ccfe0
template
void IntrusiveTree<DlcCampaign, &DlcCampaign::m_link, DlcCampaignFileOrder>::Remove(DlcCampaign *element);

// 0x5cd0a0
template
void IntrusiveTree<DlcCampaignGroup, &DlcCampaignGroup::m_link, DlcCampaignGroupOrder>::Remove(DlcCampaignGroup *element);

// 0x5cd160
template
void IntrusiveTree<DlcCampaign, &DlcCampaign::m_groupLink, DlcCampaignNumberOrder, false, true>::RemoveAll();

// 0x5cd1b0
template
void IntrusiveTree<DlcCampaign, &DlcCampaign::m_link, DlcCampaignFileOrder>::RemoveAll();

// 0x5cd200
template
void IntrusiveTree<DlcCampaignGroup, &DlcCampaignGroup::m_link, DlcCampaignGroupOrder>::RemoveAll();

// 0x5cd250
template
IntrusiveTreeLink *IntrusiveTree<DlcCampaign, &DlcCampaign::m_link, DlcCampaignFileOrder>::ToLink(DlcCampaign *element);

// 0x5cd260
template
IntrusiveTreeLink *IntrusiveTree<DlcCampaignGroup, &DlcCampaignGroup::m_link, DlcCampaignGroupOrder>::ToLink(DlcCampaignGroup *element);

// 0x5cd5d0, 0x5cd2f0 (lambda)
// A failure to start the game is shown (0x428e50, the message box's form of
// a fatal error) and the program goes on. The lambda holds the sequencer
// counted and the scenario as a plain pointer, as the executable's does
// (0.984; 0.834 counting a second pointer to the scenario).
void DlcCampaignScenario::start(Game *game)
{
    ref_ptr<Sequencer> sequencer = new Sequencer(createIntroSequence(), createKeep());
    sequencer.pointer->start([sequencer, this, game] {
        Result result = startGame();
        if (!result)
            Warning(result.description().c_str());
    });
}

// 0x5cd7b0
ref_ptr<DlcCampaign> DlcCampaignGroup::getCampaign(int number)
{
    return m_campaigns.Find(number);
}

// 0x5cd980
inline FilePath DlcCampaign::getFilePath() const
{
    return m_path;
}

// 0x5cda00
std::vector<ref_ptr<DlcCampaignGroup> > getCampaignGroups(int minimum)
{
    std::vector<ref_ptr<DlcCampaignGroup> > groups;
    for (DlcCampaignGroup *group = g_dlcCampaignGroups.GetFirst(); group != NULL;
         group = g_dlcCampaignGroups.GetNext(group)) {
        if (group->getSubscriptionState() >= minimum)
            groups.push_back(ref_ptr<DlcCampaignGroup>(group));
    }
    return groups;
}

// 0x5cdb00
int DlcCampaignGroup::getSubscriptionState()
{
    return m_package->GetSubscriptionState();
}

// 0x5cd820
// Exact (the group passed as a temporary,
// `+group`, lever cc). Checked in the browser: the
// main menu's Learn to Play reaches the campaign's createScreen.
ref_ptr<DlcCampaign> getDlcCampaign(int group, int number)
{
    ref_ptr<DlcCampaignGroup> campaignGroup = g_dlcCampaignGroups.Find(+group);
    if (campaignGroup.pointer == NULL)
        return ref_ptr<DlcCampaign>();
    return campaignGroup.pointer->getCampaign(number);
}

// 0x5cdb10
// The campaign's place in its group is the count of the campaigns the group
// had before it. A failure to read the file is returned.
Result DlcCampaign::init(int number, FilePath path)
{
    m_path = static_cast<FilePath &&>(path);
    DlcCampaignTree &campaigns = m_group->m_campaigns;
    m_number = number;
    m_index = campaigns.Count();
    campaigns.Insert(this);
    g_dlcCampaigns.Insert(this);
    Result result;
    m_campaign = new Campaign(result, getFilePath(), this);
    return result;
}

// 0x5cd8e0
ref_ptr<DlcCampaignScenario> FUN_005cd8e0(int group, int campaign, int scenario)
{
    ref_ptr<DlcCampaign> found = getDlcCampaign(group, campaign);
    if (found.pointer == NULL)
        return ref_ptr<DlcCampaignScenario>();
    return found.pointer->m_scenarios[scenario - 1];
}

// 0x5cdcb0
Result DlcCampaignScenario::createScenarioServer(ref_ptr<RefCounted> *server)
{
    Result result = m_campaign->m_campaign.pointer->createScenarioServer(server, m_index);
    if (result.failure)
        return result;
    result.inspected = true;
    return Result();
}

// 0x5cde10
Result DlcCampaignScenario::startGame()
{
    ref_ptr<RefCounted> server;
    {
        Result result = createScenarioServer(&server);
        if (result.failure)
            return result;
        result.inspected = true;
    }
    PlayerProfiles *profiles = g_playerProfileManager->m_profiles.pointer;
    PlayerProfile *profile = profiles->m_profiles[profiles->m_current].pointer;
    ref_ptr<GameOptions> options = static_cast<ScenarioServer *>(server.pointer)->createGameOptions(
        profile->mrefCampaignDifficulty, g_registryOptions->getNumberOption(19) != 0);
    {
        ref_ptr<GameFileInfo> noSavedGame;
        g_commHandler->applyGameOptions(options, noSavedGame, false);
    }
    return g_game->startGame();
}
