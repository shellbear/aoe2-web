// dlcpackage.cpp: the packages of the game (dlcpackage.h). Partly
// reconstructed: the package's making and destruction and what
// GameVersionManager::setup and the files of the civilizations, the random
// maps and the units ask of it, with the instances of the lists' and the
// tree's templates the file is the first to need.
//
// Original path: not known; game/dlc/dlcpackage.cpp is provisional. The file
// runs from 0x5d2620 (the constructor; DlcOptions' file ends in front of it)
// to 0x5d3fb0, where DlcPackageTerrain's constructor starts the next file
// (a constructor cannot follow the members with a small initial this file
// ends with). Its data is the tree of packages (0xaf264c, the static
// initialiser 295). The compiler emits a file's functions in the order of
// their decorated names: here the constructor, the destructors, the members
// with a capital initial, then those with a small one; the names here are
// chosen to fit. The lists' members that intrusivelist.h calls Append lie in
// front of the tree's Insert's followers and behind GetNext, so in the
// original their name sorts between "InsertHelp" and "Remove", not as
// "Append".
//
// In it but written elsewhere:
//   0x5d28e0   std::vector<FilePath>'s destructor, which the compiler writes
//   0x5d2b90   the deleting destructor

#include "game/dlc/dlcpackage.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <utility>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/errors.h"
#include "engine/core/intrusivelist.h"
#include "engine/core/intrusivetree.h"
#include "engine/core/refcounted.h"
#include "engine/localization/localizationmanager.h"
#include "engine/steam/steamapp.h"
#include "engine/strings/strings.h"
#include "engine/ui/imagefactory.h"
#include "game/dlc/civilization.h"
#include "game/dlc/dlccampaign.h"
#include "game/dlc/dlcpackageterrain.h"
#include "game/dlc/dlcpackageunit.h"
#include "game/dlc/gamedataset.h"
#include "game/settings/mapinfo.h"
#include "libraryinstances.h"
#include "terrain.h"
#include "unit.h"

// The executable calls the packages' vector's destructor out of line
// (0x44db50) in hasExpansionInstalled.
LIBRARY_INSTANCE(std::vector<ref_ptr<DlcPackage>>::~vector())

// Defined here.

// 0x41c840 (static initialiser 295)
IntrusiveTree<DlcPackage, &DlcPackage::m_link, DlcPackageOrder> g_dlcPackages;

// 0x54bae0 (in the campaigns' files, the first to use it; instantiated here
// so that the browser build has it)
template
DlcPackage *IntrusiveTree<DlcPackage, &DlcPackage::m_link, DlcPackageOrder>::Find<int>(const int &key);

// 0x5d2620
DlcPackage::DlcPackage(int id, int isExpansion, const std::vector<DlcPackage *> &required, const LocalizedString &name,
                       GameDataSet *dataSet, const FilePath &icon, const std::vector<SteamApp *> &apps,
                       std::vector<FilePath> openingMusic, std::vector<FilePath> townMusic)
    : m_id(id), m_isExpansion(isExpansion), m_required(required), m_name(name), m_dataSet(dataSet), m_apps(apps), m_icon(icon),
      m_openingMusic(std::move(openingMusic)), m_townMusic(std::move(townMusic))
{
    dataSet->m_packages.Append(this);
    g_dlcPackages.Insert(this);
}

// 0x5d2860
template
CountedIntrusiveList<DlcPackageCivilization, &DlcPackageCivilization::m_packageLink>::~CountedIntrusiveList();

// 0x5d28a0 (also the units')
template
CountedIntrusiveList<DlcPackageTerrain, &DlcPackageTerrain::m_packageLink>::~CountedIntrusiveList();

// 0x5d29a0, 0x5d2b90 (deleting)
DlcPackage::~DlcPackage()
{
    m_dataSet.pointer->m_packages.Remove(this);
    for (DlcPackageCivilization *civilization = m_civilizations.GetFirst(); civilization != NULL;
         civilization = m_civilizations.GetNext(civilization))
        civilization->m_civilization->m_packages.Remove(civilization);
    m_civilizations.RemoveAll();
    for (DlcPackageTerrain *terrain = m_terrains.GetFirst(); terrain != NULL; terrain = m_terrains.GetNext(terrain))
        terrain->m_terrain->m_packages.Remove(terrain);
    m_terrains.RemoveAll();
    for (DlcPackageUnit *unit = m_units.GetFirst(); unit != NULL; unit = m_units.GetNext(unit))
        unit->m_unit->m_packages.Remove(unit);
    m_units.RemoveAll();
    g_dlcPackages.Remove(this);
}

// 0x5d2bc0
void DlcPackage::AddMap(MapInfo *map)
{
    m_maps.push_back(map);
}

// 0x5d2c50
// Each terrain of the range gets a DlcPackageTerrain of this package, in its
// list and in the package's.
void DlcPackage::AddTerrains(unsigned char first, unsigned char last)
{
    for (int id = first; id <= last; id++) {
        Terrain *terrain = g_terrains[static_cast<unsigned char>(id)].pointer;
        DlcPackageTerrain *packageTerrain = new DlcPackageTerrain(terrain, this);
        terrain->m_packages.Append(packageTerrain);
        m_terrains.Append(packageTerrain);
    }
}

// 0x5d2d20
std::vector<ref_ptr<DlcPackageCivilization>> DlcPackage::GetCivilizations()
{
    std::vector<ref_ptr<DlcPackageCivilization>> civilizations;
    for (DlcPackageCivilization *civilization = m_civilizations.GetFirst(); civilization != NULL;
         civilization = m_civilizations.GetNext(civilization))
        civilizations.push_back(civilization);
    return civilizations;
}

// 0x5d2e10
std::vector<ref_ptr<DlcPackage>> DlcPackage::GetAll(int minimum)
{
    std::vector<ref_ptr<DlcPackage>> packages;
    for (DlcPackage *package = g_dlcPackages.GetFirst(); package != NULL; package = g_dlcPackages.GetNext(package)) {
        if (package->GetSubscriptionState() >= minimum)
            packages.emplace_back(package);
    }
    return packages;
}

// 0x5d2ef0
template
DlcPackageCivilization *CountedIntrusiveList<DlcPackageCivilization, &DlcPackageCivilization::m_packageLink>::GetNext(DlcPackageCivilization *element);

// 0x5d2f10 (a jump to GetNext's code, 0x5cc780)
// The linker kept that code for the campaigns' tree; GetAll's loop calls
// this for the next package. TODO(decomp): a jump is the
// const overload's code; which of the two the original's loop called is
// not settled (the calls of template instances are not checked).
template
const DlcPackage *IntrusiveTree<DlcPackage, &DlcPackage::m_link, DlcPackageOrder>::GetNext(
    const DlcPackage *element) const;

// 0x5d2f20
SteamApp::SubscriptionState DlcPackage::GetSubscriptionState()
{
    SteamApp::SubscriptionState state = SteamApp::HIDDEN;
    for (SteamApp *app : m_apps) {
        SteamApp::SubscriptionState appState = app->GetSubscriptionState();
        state = Max(state, appState);
    }
    return state;
}

// 0x5d2f90
template
void IntrusiveTree<DlcPackage, &DlcPackage::m_link, DlcPackageOrder>::Insert(DlcPackage *element);

// Whether a list of packages holds one: the same code as engine/sound/
// sound.cpp's for a list of ints (0x46ab30), which the linker kept once for
// both instances of the template.
bool contains(const std::vector<DlcPackage *> &values, DlcPackage *const &value)
{
    return std::find(values.begin(), values.end(), value) != values.end();
}

// 0x5d3080
template
void IntrusiveTree<DlcPackage, &DlcPackage::m_link, DlcPackageOrder>::InsertHelp(IntrusiveTreeLink *z);

// 0x5d3120
template
void IntrusiveList<DlcPackage, &DlcPackage::m_dataSetLink>::Append(DlcPackage *element);

// 0x5d3170 (also the units')
template
void CountedIntrusiveList<DlcPackageTerrain, &DlcPackageTerrain::m_packageLink>::Append(DlcPackageTerrain *element);

// 0x5d31c0 (also the units')
template
void CountedIntrusiveList<DlcPackageTerrain, &DlcPackageTerrain::m_terrainLink>::Append(DlcPackageTerrain *element);

// 0x5d3210
// 0.855 (two attempts): the calls, their arguments, the tests and the
// stores match in order; the executable keeps the letter and the number
// given to Find in locals of their own (with a stack cookie) where this
// build reuses the text's argument slot (layout only).
std::vector<ref_ptr<DlcPackage>> DlcPackage::ParseStates(const char *text, int minimum)
{
    std::vector<ref_ptr<DlcPackage>> packages;
    int id = 0;
    for (char letter = *text; letter != '\0'; letter = *++text, id++) {
        if (SteamApp::ToSubscriptionState(letter) >= minimum) {
            int number = id;
            packages.push_back(ref_ptr<DlcPackage>(g_dlcPackages.Find(number)));
        }
    }
    return packages;
}

// The executable fills with an inline rep stosd where this build's memset is
// a call: a byte loop.
static inline void fillBytes(void *block, int value, int size)
{
    unsigned char *byte = static_cast<unsigned char *>(block);
    for (int i = 0; i < size; i++)
        byte[i] = static_cast<unsigned char>(value);
}

// 0x5d3330
String DlcPackage::PrintStates()
{
    char states[0x100];
    fillBytes(states, SteamApp::ToChar(SteamApp::HIDDEN), sizeof(states));
    for (DlcPackage *package = g_dlcPackages.GetFirst(); package != NULL; package = g_dlcPackages.GetNext(package))
        states[package->m_id] = SteamApp::ToChar(package->GetSubscriptionState());
    states[8] = '\0';
    return String(states);
}

// 0x5d3430
template
void IntrusiveList<DlcPackage, &DlcPackage::m_dataSetLink>::Remove(DlcPackage *element);

// 0x5d3490 (also the units')
template
void CountedIntrusiveList<DlcPackageTerrain, &DlcPackageTerrain::m_packageLink>::Remove(DlcPackageTerrain *element);

// 0x5d34f0 (also the units', and Terrain::m_packages')
template
void CountedIntrusiveList<DlcPackageTerrain, &DlcPackageTerrain::m_terrainLink>::Remove(DlcPackageTerrain *element);

// 0x5d3550
template
void CountedIntrusiveList<DlcPackageCivilization, &DlcPackageCivilization::m_packageLink>::RemoveAll();

// 0x5d35a0 (also the units')
template
void CountedIntrusiveList<DlcPackageTerrain, &DlcPackageTerrain::m_packageLink>::RemoveAll();

// 0x5d35f0
template
IntrusiveListLink<DlcPackage> *IntrusiveList<DlcPackage, &DlcPackage::m_dataSetLink>::ToLink(DlcPackage *element);

// 0x5d3600
void DlcPackage::addGameMode(int value)
{
    m_gameModes.insert(std::lower_bound(m_gameModes.begin(), m_gameModes.end(), value), value);
}

// The text of a localized string (the language's GetString of its number or
// key, "" for none, the text itself when it is not looked up). Inline: the
// executable expands it at each use (__forceinline: this build's compiler
// keeps a plain inline one out of line at times, as gameoptions.cpp's).
static __forceinline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    const char *found;
    if (text.m_id != -2) {
        _itoa_s(text.m_id, DAT_00ada368, 100, 10);
        found = g_localization->GetString(DAT_00ada368);
    } else {
        if (text.m_keyOrText.Length() == 0)
            return "";
        found = g_localization->GetString(text.m_keyOrText.cString());
    }
    return found != NULL ? found : "";
}

// 0x5d36c0
// A line for each package: the indent, its name and its subscription state.
String DlcPackage::getOwnershipDescription(int depth)
{
    String indent;
    for (int i = 0; i < depth; i++)
        indent += " ";
    String text;
    for (DlcPackage *package = g_dlcPackages.GetFirst(); package != NULL; package = g_dlcPackages.GetNext(package)) {
        SteamApp::SubscriptionState state = package->GetSubscriptionState();
        text += String("%s%s: ", indent, localizedText(package->m_name));
        switch (state) {
        case 0:
            text += "Hidden\n";
            break;
        case 1:
            text += "Unsubscribed\n";
            break;
        case 2:
            text += "Subscribed\n";
            break;
        case 3:
            text += "Installed\n";
            break;
        default:
            text += String("Unknown(%d)\n", static_cast<int>(state));
            break;
        }
    }
    return text;
}

// 0x5d3930
// 0.849: the executable expands the result's destructor (its list of texts
// freed in place, 161 instructions against 124); the calls and the checks
// match.
ref_ptr<ui::Drawable> DlcPackage::GetIcon(int markUninstalled, int markBonus)
{
    ref_ptr<ui::Drawable> icon;
    FatalOnFailure(ui::g_imageFactoryManager->CreateImage(m_icon.Resolve().cString(), icon));
    return makeIconWithOverlay(icon, GetSubscriptionState(), markUninstalled, markBonus);
}

// 0x5d3b20
String DlcPackage::describePackages(const std::vector<ref_ptr<DlcPackage>> &packages)
{
    String text;
    bool first = true;
    for (const ref_ptr<DlcPackage> &package : packages) {
        if (first)
            first = false;
        else
            text += ", ";
        text += localizedText(package.pointer->m_name);
        const char *dataSet = g_localization->GetString(package.pointer->m_dataSet.pointer->m_description);
        text += String(" (%s)", dataSet != NULL ? dataSet : "");
    }
    return text;
}

// 0x5d3cc0
ref_ptr<DlcPackage> DlcPackage::findNewest(const std::vector<ref_ptr<DlcPackage>> &packages)
{
    ref_ptr<DlcPackage> newest;
    for (const ref_ptr<DlcPackage> &package : packages) {
        if (newest.pointer == NULL || package.pointer->m_id > newest.pointer->m_id)
            newest = package;
    }
    return newest;
}

// 0x5d3d70
SteamApp::SubscriptionState DlcPackage::getLowestSubscriptionState(const std::vector<ref_ptr<DlcPackage>> &packages)
{
    int lowest = SteamApp::INSTALLED;
    for (const ref_ptr<DlcPackage> &package : packages) {
        int state = package.pointer->GetSubscriptionState();
        lowest = Min(lowest, state);
    }
    return static_cast<SteamApp::SubscriptionState>(lowest);
}

// 0x5d3dd0
// Exact (the vector's destructor's instance declared extern,
// LIBRARY_INSTANCE above: the executable calls it out of line, at
// the address 0x44db50, as DlcColumns' 0x5d2160 in game/ui/filescreen.cpp
// does).
bool DlcPackage::hasExpansionInstalled()
{
    std::vector<ref_ptr<DlcPackage>> packages = GetAll(SteamApp::INSTALLED);
    bool found = false;
    for (const ref_ptr<DlcPackage> &package : packages) {
        if (package.pointer->m_isExpansion != 0) {
            found = true;
            break;
        }
    }
    return found;
}

// 0x5d3e70
bool DlcPackage::hasGameMode(int value) const
{
    std::vector<int>::const_iterator found = std::lower_bound(m_gameModes.begin(), m_gameModes.end(), value);
    return found != m_gameModes.end() && *found == value;
}

// 0x5d3ef0
bool DlcPackage::includes(DlcPackage *package)
{
    if (package == this)
        return true;
    return contains(m_required, package);
}

// 0x5d3f20
bool DlcPackage::providesAll(const std::vector<ref_ptr<DlcPackage>> &available,
                             const std::vector<ref_ptr<DlcPackage>> &needed)
{
    for (const ref_ptr<DlcPackage> &package : needed) {
        bool found = false;
        for (const ref_ptr<DlcPackage> &have : available) {
            if (have.pointer->includes(package.pointer))
                found = true;
        }
        if (!found)
            return false;
    }
    return true;
}
