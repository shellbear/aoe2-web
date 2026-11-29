// dlccampaign.h: the campaigns of the packages. A package (DlcPackage) has
// groups of campaigns (DlcCampaignGroup: The Age of Kings's, The Conquerors',
// The Forgotten's, The African Kingdoms' and Rise of the Rajas'), a group
// has its campaigns (DlcCampaign) by their number, and a campaign its
// scenarios (DlcCampaignScenario). The groups and campaigns of the first
// three are made by the game (OldDlcCampaignGroup, game/campaign/
// olddlccampaign.h), those of the later expansions are read from their
// packages' folders (NewDlcCampaignGroup, game/campaign/newdlccampaign.h).
// A group puts itself in its package's list and in the tree of groups by its
// number when it is made; a campaign, once it has its file, in its group's
// tree by its number and in the tree of campaigns by the name of its file.
//
// Original path: not known; game/dlc/dlccampaign.cpp is provisional, after
// the classes (dlccampaign.cpp says where the file lies). The class names
// DlcCampaign, DlcCampaignGroup and DlcCampaignScenario are from RTTI; every
// other name is ours. Partly reconstructed: what GameVersionManager::setup
// reaches (dlccampaign.cpp lists the rest).

#pragma once

#include <stddef.h>
#include <string.h>

#include <memory>
#include <unordered_map>
#include <vector>

#include "engine/core/intrusivetree.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/reflect/pending.h"
#include "engine/reflect/reflect.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "game/campaign/campaign.h"

class DlcCampaign;
class DlcCampaignGroup;
class DlcPackage;
class Game;
class ScreenPanel;
class SequenceItem;

// Defined here.

// The maps of numbers to values the campaigns, the groups and the scenarios
// hold (the class is not known; 0x20 bytes, a std::unordered_map), with an
// inline setter. What the numbers and the values stand for is not known yet.
//
// The keys are of a type of their own in each map: dlccampaign.cpp expands
// the constructors of a campaign's and a group's maps of flags, as the
// compiler does with an inline function called once in a file, not twice;
// and game/dlc/gameversionmanager.cpp's setup expands the setters it calls
// once (a campaign's numbers, a scenario's texts and numbers) and calls
// those it calls more often, whose copies kept out of line there are three
// functions: 0x5d8750 (a campaign's and a group's flags, the same code
// folded by the linker), 0x5d8840 (a scenario's flags) and 0x5d8930 (a
// group's numbers). The names of the key types are ours.
template <class Key, class Value>
class TYPE_5d8750 {
public:
    void set(Key key, const Value &value) { m_values[key] = value; }
    // The value of a number, or `missing` without one (taken by reference:
    // the callers pass a local's address). Defined outside the class: the
    // executable calls it (0x6fa640, the copy for a campaign's flags).
    Value get(Key key, const Value &missing) const;
    // Whether a number has a value, which is copied to `value` when that is
    // not NULL. Defined outside the class: the executable calls it (0x55aad0,
    // folded by the linker with HashMap::tryGet, engine/core/hashmap.h; a
    // group's flags call it with NULL).
    bool tryGet(Key key, Value *value) const;

    std::unordered_map<Key, Value> m_values;    // +0x0
};

template <class Key, class Value>
Value TYPE_5d8750<Key, Value>::get(Key key, const Value &missing) const
{
    typename std::unordered_map<Key, Value>::const_iterator found = m_values.find(key);
    return found != m_values.end() ? found->second : missing;
}

template <class Key, class Value>
bool TYPE_5d8750<Key, Value>::tryGet(Key key, Value *value) const
{
    typename std::unordered_map<Key, Value>::const_iterator found = m_values.find(key);
    if (found == m_values.end())
        return false;
    if (value != NULL)
        *value = found->second;
    return true;
}

enum DlcCampaignFlag {};            // Wallace's campaign has 0, 2 and 3 set and 1 cleared
enum DlcCampaignValue {};           // Wallace's campaign has 0 at 1.5
enum DlcCampaignGroupFlag {};       // The Forgotten's group has 0 to 2 set
enum DlcCampaignGroupValue {};      // The Age of Kings's and The Conquerors' have 0 at 0
enum DlcCampaignScenarioFlag {};    // Wallace's three scenarios have 0 cleared
enum DlcCampaignScenarioText {};    // Wallace's first scenario has "intro" as 0
enum DlcCampaignScenarioValue {};   // Joan of Arc's second scenario has 0 at 7

// A scenario of a campaign: its campaign and its place in it. 0x70 bytes.
// Its constructor and destructor lie in game/campaign/newdlccampaign.cpp's
// span (0x553da0, 0x554a30), which the virtual table and the deleting
// destructor (0x555130) come with.
class DlcCampaignScenario : public RefCounted {
public:
    DlcCampaignScenario(DlcCampaign *campaign, int index);          // 0x553da0
    virtual ~DlcCampaignScenario();                                 // 0x554a30, slot 1 (0x555130 deleting)

    // What each step of its sequences is handed to keep while they play.
    virtual std::shared_ptr<void> createKeep() = 0;                 // slot 2
    // The steps shown after a win, after a loss, and before it starts.
    virtual std::vector<ref_ptr<SequenceItem> > createWinSequence() = 0;   // slot 3
    virtual std::vector<ref_ptr<SequenceItem> > createLoseSequence() = 0;  // slot 4
    virtual std::vector<ref_ptr<SequenceItem> > createIntroSequence() = 0; // slot 5

    // 0x5cd5d0, 0x5cd2f0 (lambda): plays its intro sequence, then the game
    // starts (startGame). `game` is only kept in the lambda.
    void start(Game *game);
    // 0x5cde10: the game of the scenario set up and started.
    Result startGame();

    // 0x5cdcb0 (the world's load of a campaign game too): the scenario
    // server of its scenario (its index) made by its campaign's file
    // (0x54e330) into `server`.
    Result createScenarioServer(ref_ptr<RefCounted> *server);

    TYPE_5d8750<DlcCampaignScenarioFlag, bool> m_flags;      // +0x8
    TYPE_5d8750<DlcCampaignScenarioText, String> m_texts;   // +0x28
    TYPE_5d8750<DlcCampaignScenarioValue, int> m_aiValues;     // +0x48
    DlcCampaign *m_campaign;                        // +0x68
    int m_index;                                    // +0x6c, from 0
};

// 0x5cd8e0 (__cdecl): the scenario of a number (from 1) of the campaign of a number of a group of a number (0x5cd820),
// none when there is no such campaign. The world's load of a campaign game
// asks for it.
ref_ptr<DlcCampaignScenario> FUN_005cd8e0(int group, int campaign, int scenario);

// A campaign: its group, its file, its number in the group and its
// scenarios. 0x98 bytes.
class DlcCampaign : public RefCounted {
public:
    // The campaign is made empty: init gives it its number and its file.
    DlcCampaign(DlcCampaignGroup *group, const char *achievement);  // 0x5cbee0
    // Takes the campaign out of the tree of campaigns when it has its file.
    virtual ~DlcCampaign();                                         // 0x5cc270, slot 1 (0x5cc430 deleting)

    // Not reconstructed yet.
    // Slot 2 makes the campaign's screen (OldDlcCampaign's makes a
    // RetailCampaignScenarioSelectionScreen of itself).
    virtual ScreenPanel *createScreen() = 0;                        // slot 2
    // Slot 3: the campaign's name in the player's language.
    virtual const char *getLocalizedName() = 0;                     // slot 3

    // The campaign's file. Inline, defined in dlccampaign.cpp under the copy
    // the compiler kept out of line (0x5cd980; its name fits the order of
    // the decorated names: behind getCampaignScenario, in front of the
    // getters of the groups; lever ca).
    inline FilePath getFilePath() const;
    int getNumber() const { return m_number; }
    // 0x5cdb10: gives the campaign its number and its file, puts it in its
    // group's tree and in the tree of campaigns, and reads the file.
    Result init(int number, FilePath path);

    TYPE_5d8750<DlcCampaignFlag, bool> m_flags;             // +0x8
    TYPE_5d8750<DlcCampaignValue, float> m_floatValues;          // +0x28
    DlcCampaignGroup *m_group;                              // +0x48
    int m_index;                                            // +0x4c, the count of its group's campaigns before it
    std::vector<ref_ptr<DlcCampaignScenario>> m_scenarios;  // +0x50
    ref_ptr<Campaign> m_campaign;                           // +0x5c, its file read
    FilePath m_path;                                        // +0x60
    int m_number;                                           // +0x70, from 1
    const char *m_achievement;                              // +0x74, for finishing it
    IntrusiveTreeLink m_groupLink;                          // +0x78, in DlcCampaignGroup::m_campaigns
    IntrusiveTreeLink m_link;                               // +0x88, in g_dlcCampaigns
};

// The order of a group's campaigns: by their number.
struct DlcCampaignNumberOrder {
    int operator()(const DlcCampaign &campaign, const DlcCampaign &other) const
    {
        return compareValues<int>(campaign.getNumber(), other.getNumber());
    }
    int operator()(const DlcCampaign &campaign, const int &number) const
    {
        return compareValues<int>(campaign.getNumber(), number);
    }
};

// The order of the tree of campaigns: by the names of their files, without
// folder and extension.
struct DlcCampaignFileOrder {
    // Inline, defined in dlccampaign.cpp under the copy the compiler kept
    // out of line (0x5cc6c0; its name fits the order: between the trees'
    // GetFirst and GetNext; lever ca).
    static inline String GetKey(const DlcCampaign &campaign);
    // __forceinline: the executable expands it in the tree's InsertHelp
    // (0x5ccb90), where this build kept it out of line. Defined in
    // dlccampaign.cpp, behind GetKey.
    __forceinline int operator()(const DlcCampaign &campaign, const DlcCampaign &other) const;
};

// A group's campaigns by their number. It holds a reference to each.
typedef IntrusiveTree<DlcCampaign, &DlcCampaign::m_groupLink, DlcCampaignNumberOrder, false, true> DlcCampaignTree;
// The campaigns by the names of their files.
typedef IntrusiveTree<DlcCampaign, &DlcCampaign::m_link, DlcCampaignFileOrder> DlcCampaignFileTree;

// The campaign of a number of a group of a number, none when the group is not
// there (0x5cd820, __cdecl).
ref_ptr<DlcCampaign> getDlcCampaign(int group, int number);

// A group of campaigns of a package: its number, its campaigns, and the
// achievement for finishing them all. 0x84 bytes.
class DlcCampaignGroup : public RefCounted {
public:
    // Adds the group to its package's groups and to the tree of groups.
    DlcCampaignGroup(DlcPackage *package, int id, const char *achievement);    // 0x5cc060
    // Takes the group out of the tree of groups.
    virtual ~DlcCampaignGroup();                                    // 0x5cc370, slot 1 (0x5cc460 deleting)

    // Reads the group's campaigns (NewDlcCampaignGroup's, from its
    // package's folder; nothing for OldDlcCampaignGroup).
    virtual Result load() = 0;                                      // slot 2
    // The title and the rollover text of the group's button on the main
    // menu (the names fit the order of the decorated names in both files of
    // the derived classes).
    virtual const LocalizedString &getTitle() = 0;                  // slot 3
    virtual const LocalizedString &getTooltip() = 0;                // slot 4
    // Not reconstructed yet: makes the group's screen
    // (OldDlcCampaignGroup's makes a RetailCampaignSelectionScreen of
    // itself).
    virtual ScreenPanel *createScreen() = 0;                        // slot 5

    int getId() const { return m_id; }
    // 0x5cdb00: its package's subscription state.
    int getSubscriptionState();
    // 0x5cd7b0: the campaign of a number, or none.
    ref_ptr<DlcCampaign> getCampaign(int number);

    TYPE_5d8750<DlcCampaignGroupFlag, bool> m_flags;        // +0x8
    TYPE_5d8750<DlcCampaignGroupValue, int> m_intValues;       // +0x28
    DlcPackage *m_package;              // +0x48
    int m_id;                           // +0x4c, its number in the tree of groups
    DlcCampaignTree m_campaigns;        // +0x50
    const char *m_achievement;          // +0x70, for finishing all its campaigns
    IntrusiveTreeLink m_link;           // +0x74, in g_dlcCampaignGroups
};

// 0x5cda00 (__cdecl): the groups whose package is at least of a subscription
// state, in the order of the tree.
std::vector<ref_ptr<DlcCampaignGroup> > getCampaignGroups(int minimum);

// The order of the tree of groups: by their number.
struct DlcCampaignGroupOrder {
    int operator()(const DlcCampaignGroup &group, const DlcCampaignGroup &other) const
    {
        return compareValues<int>(group.getId(), other.getId());
    }
    int operator()(const DlcCampaignGroup &group, const int &id) const
    {
        return compareValues<int>(group.getId(), id);
    }
};

typedef IntrusiveTree<DlcCampaignGroup, &DlcCampaignGroup::m_link, DlcCampaignGroupOrder> DlcCampaignGroupTree;

// The groups by their number (0xaf260c; the static initialiser 293) and the
// campaigns that have their file by its name (0xaf262c; 294).
extern DlcCampaignGroupTree g_dlcCampaignGroups;
extern DlcCampaignFileTree g_dlcCampaigns;

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(Campaign, m_scenarios) == 0x14, "");
static_assert(offsetof(Campaign, m_path) == 0x20, "");
static_assert(offsetof(Campaign, m_owner) == 0x3c, "");
static_assert(offsetof(Campaign, m_mapScreen) == 0x44, "");
static_assert(sizeof(Campaign) == 0x90, "");
static_assert(sizeof(TYPE_5d8750<DlcCampaignFlag, bool>) == 0x20, "");
static_assert(offsetof(DlcCampaignScenario, m_flags) == 0x8, "");
static_assert(offsetof(DlcCampaignScenario, m_texts) == 0x28, "");
static_assert(offsetof(DlcCampaignScenario, m_aiValues) == 0x48, "");
static_assert(offsetof(DlcCampaignScenario, m_campaign) == 0x68, "");
static_assert(offsetof(DlcCampaignScenario, m_index) == 0x6c, "");
static_assert(sizeof(DlcCampaignScenario) == 0x70, "");
static_assert(offsetof(DlcCampaign, m_flags) == 0x8, "");
static_assert(offsetof(DlcCampaign, m_floatValues) == 0x28, "");
static_assert(offsetof(DlcCampaign, m_group) == 0x48, "");
static_assert(offsetof(DlcCampaign, m_index) == 0x4c, "");
static_assert(offsetof(DlcCampaign, m_scenarios) == 0x50, "");
static_assert(offsetof(DlcCampaign, m_campaign) == 0x5c, "");
static_assert(offsetof(DlcCampaign, m_path) == 0x60, "");
static_assert(offsetof(DlcCampaign, m_number) == 0x70, "");
static_assert(offsetof(DlcCampaign, m_achievement) == 0x74, "");
static_assert(offsetof(DlcCampaign, m_groupLink) == 0x78, "");
static_assert(offsetof(DlcCampaign, m_link) == 0x88, "");
static_assert(sizeof(DlcCampaign) == 0x98, "");
static_assert(offsetof(DlcCampaignGroup, m_flags) == 0x8, "");
static_assert(offsetof(DlcCampaignGroup, m_intValues) == 0x28, "");
static_assert(offsetof(DlcCampaignGroup, m_package) == 0x48, "");
static_assert(offsetof(DlcCampaignGroup, m_id) == 0x4c, "");
static_assert(offsetof(DlcCampaignGroup, m_campaigns) == 0x50, "");
static_assert(offsetof(DlcCampaignGroup, m_achievement) == 0x70, "");
static_assert(offsetof(DlcCampaignGroup, m_link) == 0x74, "");
static_assert(sizeof(DlcCampaignGroup) == 0x84, "");
#endif
