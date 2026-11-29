// dlcpackage.h: the packages of the game, the seven things a player can own
// (The Age of Kings and The Conquerors on each data set, and the three
// expansions). A package has its data set, its name and icon, the Steam
// applications that unlock it, its music, and lists of what it brings: the
// civilizations, the random maps, the terrains, the units and the campaigns.
// Each package puts itself in the tree of packages by its number and in its
// data set's list when it is made.
//
// Original path: not known; game/dlc/dlcpackage.cpp is provisional, after the
// class (the file lies among the files of game/dlc/, behind the campaigns'
// and DlcOptions' and in front of game/dlc/gamedataset.cpp). The class name
// DlcPackage is from RTTI; every other name is ours. Partly reconstructed
// (dlcpackage.cpp says what is left).

#pragma once

#include <stddef.h>

#include <vector>

#include "engine/core/intrusivelist.h"
#include "engine/core/intrusivetree.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "engine/serialize/streamserializer.h"
#include "engine/steam/steamapp.h"
#include "engine/ui/drawable.h"
#include "game/dlc/civilization.h"
#include "game/dlc/dlcpackageterrain.h"
#include "game/dlc/dlcpackageunit.h"

class DlcCampaignGroup;
class GameDataSet;
class MapInfo;

class DlcPackage : public RefCounted {
public:
    // 0x5d2620. The packages it needs, its name, its data set and icon, the
    // Steam applications that unlock it, and its music (the music of its
    // opening and of its towns, taken over).
    DlcPackage(int id, int isExpansion, const std::vector<DlcPackage *> &required, const LocalizedString &name,
               GameDataSet *dataSet, const FilePath &icon, const std::vector<SteamApp *> &apps,
               std::vector<FilePath> openingMusic, std::vector<FilePath> townMusic);
    // Takes the package out of its data set's list, of the lists of the
    // civilizations, terrains and units it brings, and of the tree. Slot 1
    // (0x5d2b90 deleting).
    virtual ~DlcPackage();                                  // 0x5d29a0

    // 0x5d2bc0: adds a random map the package brings.
    void AddMap(MapInfo *map);
    // 0x5d2c50: adds the terrains of a range of numbers (both included).
    void AddTerrains(unsigned char first, unsigned char last);
    // 0x5d2d20: the civilizations it brings, each as it brings it, into a
    // new list (LimitedCivPool's choice, game/dlc/limitedcivpool.cpp).
    std::vector<ref_ptr<DlcPackageCivilization>> GetCivilizations();
    // 0x5d2e10: every package whose subscription state is at least
    // `minimum`, in the tree's order (the random map files' kind asks for
    // those a file may need).
    static std::vector<ref_ptr<DlcPackage>> GetAll(int minimum);
    // 0x5d2f20: the highest subscription state of its Steam applications
    // (SteamApp's 0x46fd10); HIDDEN when it has none.
    SteamApp::SubscriptionState GetSubscriptionState();
    // 0x5d3930: the package's icon (m_icon) with the overlay of its
    // subscription state (GameDataSet's makeIconWithOverlay); a failure to
    // load the image ends the program.
    ref_ptr<ui::Drawable> GetIcon(int markUninstalled, int markBonus);
    // 0x5d3d70: the lowest of the packages' subscription states (INSTALLED
    // for none).
    static SteamApp::SubscriptionState getLowestSubscriptionState(const std::vector<ref_ptr<DlcPackage>> &packages);
    // 0x5d3b20: the packages' names, each followed by its data set's
    // (" (%s)"), with ", " between them (DlcOptions::getPackageNames).
    static String describePackages(const std::vector<ref_ptr<DlcPackage>> &packages);
    // 0x5d3600: adds a number to the sorted list m_gameModes (The Forgotten
    // adds 0 and 1, The African Kingdoms 2 and 3, Rise of the Rajas 3).
    void addGameMode(int value);
    // 0x5d3ef0: whether the package is this one or one this one needs.
    bool includes(DlcPackage *package);
    // 0x5d3f20: whether every needed package is included by one of the
    // available ones (false for none available, true for none needed).
    static bool providesAll(const std::vector<ref_ptr<DlcPackage>> &available,
                            const std::vector<ref_ptr<DlcPackage>> &needed);
    // 0x5d3cc0: the package of the highest number (m_id) of a list (none
    // for an empty list): a saved scenario game's package, the open file
    // screen's.
    static ref_ptr<DlcPackage> findNewest(const std::vector<ref_ptr<DlcPackage>> &packages);
    // 0x5d3dd0: whether an installed package is an expansion's (m_isExpansion).
    static bool hasExpansionInstalled();
    // The packages' subscription states as a text, a letter for each number
    // (SteamApp::ToChar; the lobby's member data, Steam's matchmaking):
    // 0x5d3210 the packages of the letters whose state is at least
    // `minimum`, 0x5d3330 the text of every package's (numbers 0 to 7,
    // HIDDEN's letter for a number no package has).
    static std::vector<ref_ptr<DlcPackage>> ParseStates(const char *text, int minimum);
    static String PrintStates();
    // 0x5d36c0: the packages and whether this computer's user owns each,
    // a text indented by `depth` spaces (GameOptions::getDetails's "Dlc
    // Ownership").
    static String getOwnershipDescription(int depth);
    // 0x5d3e70: whether a number is in that list. The numbers are game
    // modes: the game options ask for the modes 10 and 11 (GameDataSet's
    // 0x5d6d50), the setup screen's Game tab for the modes it offers
    // (DlcOptions' 0x5d19a0).
    bool hasGameMode(int value) const;
    // Its maps, as a copy. Inline: DlcOptions::getMaps expands it, and
    // defines it (game/dlc/dlcoptions.cpp), as MapInfo is not complete here.
    inline std::vector<ref_ptr<MapInfo>> GetMaps() const;

    int m_id;                                               // +0x8, its number in the tree
    int m_isExpansion;                                            // +0xc, 0 for the base game's, 1 for the expansions
    std::vector<DlcPackage *> m_required;                   // +0x10, the packages it needs
    LocalizedString m_name;                                 // +0x1c
    ref_ptr<GameDataSet> m_dataSet;                         // +0x30
    std::vector<SteamApp *> m_apps;                         // +0x34, any of which unlocks it
    FilePath m_icon;                                        // +0x40
    std::vector<ref_ptr<MapInfo>> m_maps;                   // +0x50
    std::vector<int> m_gameModes;                              // +0x5c, sorted
    std::vector<FilePath> m_openingMusic;                   // +0x68
    std::vector<FilePath> m_townMusic;                      // +0x74
    IntrusiveListLink<DlcPackage> m_dataSetLink;            // +0x80, in GameDataSet::m_packages
    IntrusiveTreeLink m_link;                               // +0x88, in g_dlcPackages
    // +0x98, +0xa0, +0xa8: the civilizations, terrains and units it brings.
    CountedIntrusiveList<DlcPackageCivilization, &DlcPackageCivilization::m_packageLink> m_civilizations;
    CountedIntrusiveList<DlcPackageTerrain, &DlcPackageTerrain::m_packageLink> m_terrains;
    CountedIntrusiveList<DlcPackageUnit, &DlcPackageUnit::m_packageLink> m_units;
    // +0xb0, its campaign groups (each adds itself when it is made, 0x5cc060).
    std::vector<ref_ptr<DlcCampaignGroup>> m_campaignGroups;
};

// The order of the tree of packages: by their number.
struct DlcPackageOrder {
    int operator()(const DlcPackage &package, const DlcPackage &other) const { return package.m_id - other.m_id; }
    int operator()(const DlcPackage &package, const int &id) const { return package.m_id - id; }
};

// The packages by their number (0xaf264c; the static initialiser 295).
extern IntrusiveTree<DlcPackage, &DlcPackage::m_link, DlcPackageOrder> g_dlcPackages;
// Its Find by a number lies in the campaigns' files (0x54bae0), the first to
// use it, and is not instantiated in the files that call it.
extern template DlcPackage *IntrusiveTree<DlcPackage, &DlcPackage::m_link, DlcPackageOrder>::Find<int>(
    const int &key);

// A package through a Stream: read by its number ("&id"; the package of that
// number must be there, game/campaign/campaign.cpp, 0x54bc40) and written so
// (the linker's one copy with the data set's writer, 0x54c4f0).
template <>
class StreamSerializer<ref_ptr<DlcPackage> > {
public:
    static Result Read(Stream *stream, ref_ptr<DlcPackage> *value);
    static Result Write(Stream *stream, ref_ptr<DlcPackage> *value);
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(DlcPackage, m_id) == 0x8, "");
static_assert(offsetof(DlcPackage, m_required) == 0x10, "");
static_assert(offsetof(DlcPackage, m_name) == 0x1c, "");
static_assert(offsetof(DlcPackage, m_dataSet) == 0x30, "");
static_assert(offsetof(DlcPackage, m_apps) == 0x34, "");
static_assert(offsetof(DlcPackage, m_icon) == 0x40, "");
static_assert(offsetof(DlcPackage, m_maps) == 0x50, "");
static_assert(offsetof(DlcPackage, m_gameModes) == 0x5c, "");
static_assert(offsetof(DlcPackage, m_openingMusic) == 0x68, "");
static_assert(offsetof(DlcPackage, m_townMusic) == 0x74, "");
static_assert(offsetof(DlcPackage, m_dataSetLink) == 0x80, "");
static_assert(offsetof(DlcPackage, m_link) == 0x88, "");
static_assert(offsetof(DlcPackage, m_civilizations) == 0x98, "");
static_assert(offsetof(DlcPackage, m_terrains) == 0xa0, "");
static_assert(offsetof(DlcPackage, m_units) == 0xa8, "");
static_assert(offsetof(DlcPackage, m_campaignGroups) == 0xb0, "");
static_assert(sizeof(DlcPackage) == 0xbc, "");
#endif
