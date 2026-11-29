// gamedataset.cpp: the game's data sets (gamedataset.h). Partly
// reconstructed: the data set's making and destruction, what
// GameVersionManager and the player's profiles ask of it so far, and its
// file extensions (their setters, and the lists the AI's files search).
//
// Original path: game/dlc/gamedataset.cpp, the path its checks pass
// (0x5d67b0). The file runs from 0x5d40a0 to 0x5d7390: in front of it lies
// DlcPackageTerrain's file (its deleting destructor, 0x5d4040, cannot precede
// the templates this file starts with in one file), behind it
// game/dlc/gameversionmanager.cpp starts with templates again. Its data is
// the tree of data sets (0xaf266c, the static initialiser 296). The compiler
// emits a file's functions in the order of their decorated names: the
// templates (`??$`, to 0x5d5630), the constructors and destructors (`??0` to
// `??_G`, the lambda's operator() at 0x5d5c90 among them), the members with a
// capital initial (AddMod to RemoveAll), then those with a small one (to the
// std::vector<const char *>::emplace_back at 0x5d7360). The names here are
// chosen to fit.
//
// FilePath's default constructor and the destructors the constructor's
// unwinding calls, inline functions kept out of line, are claimed where they
// lie (0x5d5830 to 0x5d5b40).
// In it but written elsewhere:
//   0x5d5d50   the deleting destructor
// Not written, as they come from the standard library:
//   0x5d40a0 to 0x5d5630   instances of the standard library's templates:
//                          std::vector<const char *>::_Insert_range and the
//                          sorting of GetCivilizations' list by its lambda
//                          (0x5d5c90, written there): 0x5d4350, 0x5d4650,
//                          0x5d46c0, 0x5d5280, 0x5d5470, 0x5d5630
//   0x5d7360               std::vector<const char *>::emplace_back
// The tree's FromLink, GetFirst, GetNext and ToLink (0x5d1060, 0x5d20c0
// to 0x5d2150) lie in DlcOptions' file, the first to use them; they are
// instantiated here, as Find is.

#include "game/dlc/gamedataset.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <vector>

#include "Decomp/Placeholders.h"
#include "keptoutofline.h"
#include "engine/core/errors.h"
#include "engine/core/intrusivelist.h"
#include "engine/core/intrusivetree.h"
#include "engine/core/refcounted.h"
#include "engine/filesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/localization/localizationmanager.h"
#include "engine/steam/steamapp.h"
#include "engine/ui/drawable.h"
#include "engine/ui/imagefactory.h"
#include "engine/ui/layereddrawable.h"
#include "engine/ui/nulldrawable.h"
#include "game/basegame.h"
#include "game/dlc/civilization.h"
#include "game/dlc/dlcpackage.h"
#include "game/dlc/limitedcivpool.h"

// Defined here.

// 0x41c860 (static initialiser 296)
IntrusiveTree<GameDataSet, &GameDataSet::m_link, GameDataSetOrder> g_dataSets;

// 0x5d0fc0 (in DlcOptions' file, the first to use it; instantiated here so
// that the browser build has it)
template
GameDataSet *IntrusiveTree<GameDataSet, &GameDataSet::m_link, GameDataSetOrder>::Find<int>(const int &key);

// 0x5d1060 (in DlcOptions' file too, as are the four below)
template
GameDataSet *IntrusiveTree<GameDataSet, &GameDataSet::m_link, GameDataSetOrder>::FromLink(IntrusiveTreeLink *link);

// 0x5d20c0
template
GameDataSet *IntrusiveTree<GameDataSet, &GameDataSet::m_link, GameDataSetOrder>::GetFirst();

// 0x5d2100
template
GameDataSet *IntrusiveTree<GameDataSet, &GameDataSet::m_link, GameDataSetOrder>::GetNext(GameDataSet *element);

// 0x5d2140 (a jump to GetNext)
// The save screen's list calls it (0x5d2347). TODO(decomp): a jump is the
// const overload's code; which of the two the original called there is not
// settled.
template
const GameDataSet *IntrusiveTree<GameDataSet, &GameDataSet::m_link, GameDataSetOrder>::GetNext(
    const GameDataSet *element) const;

// 0x5d2150
template
IntrusiveTreeLink *IntrusiveTree<GameDataSet, &GameDataSet::m_link, GameDataSetOrder>::ToLink(GameDataSet *element);

// 0x5d5830
// FilePath's default constructor (filepath.h), kept out of line for the
// constructor of the data set's music (a std::array of them).
KEPT_OUT_OF_LINE_CALLED(FilePath::FilePath);

// 0x5d5890
GameDataSet::GameDataSet(int id, const char *dataFile, const char *dataFolder, const char *description,
                         const FilePath &icon, const DataSetFileExtensions &extensions, int lastMapSize,
                         const char *spriteEditsFile, const char *aiGame, const char *randomMapList, int unk11,
                         const char *introMovie, int terrainTableSize)
    : m_id(id), m_dataFile(dataFile), m_dataFileChecksum(0), m_dataFolder(dataFolder), m_description(description),
      m_extensions(extensions), m_largestMapSize(lastMapSize), m_spriteEditsFile(spriteEditsFile), m_aiGame(aiGame),
      m_randomMapList(randomMapList), unk_0x60(introMovie), unk_0x64(unk11), m_terrainTableSize(terrainTableSize)
{
    g_dataSets.Insert(this);
    m_icon = ui::g_imageFactoryManager->GetImage(icon.Resolve().cString());
}

// 0x5d5a80
template
IntrusiveList<DlcPackage, &DlcPackage::m_dataSetLink>::~IntrusiveList();

// 0x5d5a90
template
IntrusiveTree<GameDataSet, &GameDataSet::m_link, GameDataSetOrder>::~IntrusiveTree();

// 0x5d5aa0
// The destructors of the std::arrays of DataSetFileExtensions (its other
// names) and of GameDataSet (its music), kept out of line for the unwinding
// of the constructor.
KEPT_OUT_OF_LINE_CALLED(std::array<std::vector<const char *>, 3>::~array);

// 0x5d5af0
KEPT_OUT_OF_LINE_CALLED(std::array<FilePath, 3>::~array);

// 0x5d5b40
// DataSetFileExtensions' implicit destructor, kept out of line for the
// unwinding of the constructor.
KEPT_OUT_OF_LINE_CALLED(DataSetFileExtensions::~DataSetFileExtensions);

// 0x5d5ba0, 0x5d5d50 (deleting)
GameDataSet::~GameDataSet()
{
    g_dataSets.Remove(this);
}

// 0x5d5d80
bool GameDataSet::AddMod(ModPackage *mod)
{
    if (mod != NULL && std::find(m_mods.begin(), m_mods.end(), mod) == m_mods.end()) {
        m_mods.push_back(mod);
        return true;
    }
    return false;
}

// 0x5d5de0
template
int CountedIntrusiveList<DlcPackageCivilization, &DlcPackageCivilization::m_packageLink>::Count();

// 0x5d5e90
ref_ptr<ui::Drawable> GameDataSet::GetDLCIcon(int markUninstalled, int markBonus)
{
    return makeIconWithOverlay(m_icon, GetSubscriptionState(), markUninstalled, markBonus);
}

// 0x5d5f20
// Exact (0.79 with a named path: it gets the zero fill and the
// frame the executable lacks; the path is a temporary argument, lever bl).
unsigned int GameDataSet::GetDataFileChecksum()
{
    if (m_dataFileChecksum == 0) {
        unsigned int checksum = m_dataFileChecksum;
        FatalOnFailure(g_fileSystem->calculateFileCrc32(FilePath(StoragePoint::DAT, String(m_dataFile)), &checksum));
        m_dataFileChecksum = checksum;
    }
    return m_dataFileChecksum;
}

// The text of a number in the player's language, "" for none (-2) or when
// there is no such text. Inline: the binary expands it (the number is
// written as text into the shared buffer first); the original's helper is
// not known.
static inline const char *localizedText(int id)
{
    if (id == -2)
        return "";
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// 0x5d5e20
// Same 0.83, layout only: the executable copies the number into a local of
// its own (with a stack cookie, as its address goes to Find) where this
// build reuses the argument's slot; a one-element array and a temporary
// give the same (two attempts).
DlcPackageCivilization *GameDataSet::findCivilization(int id)
{
    CivType number = CivType(id);
    Civilization *civilization = g_civilizations.Find(number);
    if (civilization != NULL) {
        for (DlcPackageCivilization *entry = civilization->m_packages.GetFirst(); entry != NULL;
             entry = civilization->m_packages.GetNext(entry)) {
            if (entry->m_package->m_dataSet.pointer == this)
                return entry;
        }
    }
    return NULL;
}

// 0x5d6090, 0x5d5c90 (lambda)
// The lambda takes the counted pointers by reference here, where the
// binary's takes the pointers themselves (the sort hands it the pointers:
// the original's ref_ptr converts to its pointer, which
// engine/core/refcounted.h's does not); hence the extra loads (same 0.985).
std::vector<ref_ptr<Civilization>> GameDataSet::GetCivilizations(int minimum)
{
    std::vector<ref_ptr<Civilization>> civilizations;
    for (DlcPackage *package = m_packages.GetFirst(); package != NULL; package = m_packages.GetNext(package)) {
        if (package->GetSubscriptionState() >= minimum) {
            for (DlcPackageCivilization *packageCivilization = package->m_civilizations.GetFirst();
                 packageCivilization != NULL;
                 packageCivilization = package->m_civilizations.GetNext(packageCivilization)) {
                Civilization *civilization = packageCivilization->m_civilization;
                if (civilization->m_id != 0)
                    civilizations.emplace_back(civilization);
            }
        }
    }
    std::sort(civilizations.begin(), civilizations.end(),
              [](const ref_ptr<Civilization> &first, const ref_ptr<Civilization> &second) {
                  return strcmp(localizedText(first.pointer->m_nameId), localizedText(second.pointer->m_nameId)) < 0;
              });
    return civilizations;
}

// 0x5d61c0
// The packages of the data set whose subscription state is at least
// `minimum`.
std::vector<ref_ptr<DlcPackage>> GameDataSet::GetPackages(int minimum)
{
    std::vector<ref_ptr<DlcPackage>> packages;
    for (DlcPackage *package = m_packages.GetFirst(); package != NULL; package = m_packages.GetNext(package)) {
        if (package->GetSubscriptionState() >= minimum)
            packages.push_back(ref_ptr<DlcPackage>(package));
    }
    return packages;
}

// 0x5d62c0
std::vector<ref_ptr<GameDataSet>> GameDataSet::GetSubscribed(int minimum)
{
    std::vector<ref_ptr<GameDataSet>> dataSets;
    for (GameDataSet *dataSet = g_dataSets.GetFirst(); dataSet != NULL; dataSet = g_dataSets.GetNext(dataSet)) {
        if (dataSet->GetSubscriptionState() >= minimum)
            dataSets.emplace_back(dataSet);
    }
    return dataSets;
}

// 0x5d63a0
ModPackage *GameDataSet::GetMod(int index)
{
    return m_mods[index];
}

// 0x5d63c0
template
DlcPackage *IntrusiveList<DlcPackage, &DlcPackage::m_dataSetLink>::GetNext(DlcPackage *element);

// 0x5d63e0
int GameDataSet::GetCivilizationCount()
{
    int count = 0;
    for (DlcPackage *package = m_packages.GetFirst(); package != NULL; package = m_packages.GetNext(package))
        count += package->m_civilizations.Count();
    return count;
}

// 0x5d6430
// Count calls it through 0x5d6450, a jump to it (GetPreceding below; which
// function of the original's that is is not known).
template
DlcPackageCivilization *CountedIntrusiveList<DlcPackageCivilization, &DlcPackageCivilization::m_packageLink>::GetPrevious(
    DlcPackageCivilization *element);

// 0x5d6450
template
DlcPackageCivilization *CountedIntrusiveList<DlcPackageCivilization, &DlcPackageCivilization::m_packageLink>::GetPreceding(
    DlcPackageCivilization *element);

// 0x5d65e0
SteamApp::SubscriptionState GameDataSet::GetSubscriptionState()
{
    SteamApp::SubscriptionState state = SteamApp::HIDDEN;
    for (DlcPackage *package = m_packages.GetFirst(); package != NULL; package = m_packages.GetNext(package)) {
        SteamApp::SubscriptionState packageState = package->GetSubscriptionState();
        if (packageState > state)
            state = packageState;
    }
    return state;
}

// 0x5d6460
// A package counts when it is not hidden; its civilizations are the player's
// when the package is among `packages`, or else when the pool offers them.
// The executable sorts with GetCivilizations' comparison (one instance of the
// sort serves both, 0x5d5630); a lambda here is another type, the same code.
std::vector<ref_ptr<Civilization>> GameDataSet::GetCivilizationsOf(const std::vector<ref_ptr<DlcPackage>> &packages,
                                                                   LimitedCivPool *pool)
{
    std::vector<ref_ptr<Civilization>> civilizations;
    for (DlcPackage *package = m_packages.GetFirst(); package != NULL; package = m_packages.GetNext(package)) {
        if (package->GetSubscriptionState() > SteamApp::HIDDEN) {
            std::vector<ref_ptr<DlcPackage>>::const_iterator owned = packages.begin();
            while (owned != packages.end() && owned->pointer != package)
                ++owned;
            for (DlcPackageCivilization *packageCivilization = package->m_civilizations.GetFirst();
                 packageCivilization != NULL;
                 packageCivilization = package->m_civilizations.GetNext(packageCivilization)) {
                Civilization *civilization = packageCivilization->m_civilization;
                if (civilization->m_playable
                    && (owned != packages.end()
                        || (pool != NULL && pool->contains(civilization, SteamApp::UNSUBSCRIBED))))
                    civilizations.emplace_back(civilization);
            }
        }
    }
    std::sort(civilizations.begin(), civilizations.end(),
              [](const ref_ptr<Civilization> &first, const ref_ptr<Civilization> &second) {
                  return strcmp(localizedText(first.pointer->m_nameId), localizedText(second.pointer->m_nameId)) < 0;
              });
    return civilizations;
}

// 0x5d6620
template
void IntrusiveTree<GameDataSet, &GameDataSet::m_link, GameDataSetOrder>::Insert(GameDataSet *element);

// 0x5d6710
template
void IntrusiveTree<GameDataSet, &GameDataSet::m_link, GameDataSetOrder>::InsertHelp(IntrusiveTreeLink *z);

// 0x5d67b0
Civilization *GameDataSet::RandomCivilization(int minimum)
{
    std::vector<ref_ptr<Civilization>> civilizations = GetCivilizations(minimum);
    return civilizations[debug_rand(__FILE__, __LINE__) % civilizations.size()].pointer; // :322
}

// 0x5d6850
template
void IntrusiveTree<GameDataSet, &GameDataSet::m_link, GameDataSetOrder>::Remove(GameDataSet *element);

// 0x5d6910
template
void IntrusiveList<DlcPackage, &DlcPackage::m_dataSetLink>::RemoveAll();

// 0x5d6960
template
void IntrusiveTree<GameDataSet, &GameDataSet::m_link, GameDataSetOrder>::RemoveAll();

// 0x5d69b0
void GameDataSet::RemoveMod(ModPackage *mod)
{
    for (GameDataSet *dataSet = g_dataSets.GetFirst(); dataSet != NULL; dataSet = g_dataSets.GetNext(dataSet)) {
        std::vector<ModPackage *>::iterator found = std::find(dataSet->m_mods.begin(), dataSet->m_mods.end(), mod);
        if (found != dataSet->m_mods.end())
            dataSet->m_mods.erase(found);
    }
}

// 0x5d6ae0
void GameDataSet::addCompatiblePackage(int id)
{
    m_compatiblePackages.insert(std::lower_bound(m_compatiblePackages.begin(), m_compatiblePackages.end(), id), id);
}

// 0x5d6ba0
void DataSetFileExtensions::addExtension(int kind, const char *extension)
{
    m_alternatives[kind].push_back(extension);
}

// 0x5d6a40
// GetCivilizations does not change the data set; it is not declared const.
bool GameDataSet::hasCivilization(const Civilization *civilization, int minimum) const
{
    std::vector<ref_ptr<Civilization>> civilizations = const_cast<GameDataSet *>(this)->GetCivilizations(minimum);
    for (std::vector<ref_ptr<Civilization>>::const_iterator it = civilizations.begin(); it != civilizations.end();
         ++it) {
        if (it->pointer == civilization)
            return true;
    }
    return false;
}

// 0x5d6be0
std::vector<const char *> DataSetFileExtensions::getAllExtensions(int kind) const
{
    std::vector<const char *> extensions;
    const char *name = m_names[kind];
    if (name != NULL)
        extensions.push_back(name);
    extensions.insert(extensions.begin(), m_alternatives[kind].begin(), m_alternatives[kind].end());
    return extensions;
}

// 0x5d6cb0
const std::vector<const char *> &DataSetFileExtensions::getAlternatives(int kind) const
{
    return m_alternatives[kind];
}

// 0x5d6cd0
bool GameDataSet::hasCompatiblePackage(int id) const
{
    std::vector<int>::const_iterator found = std::lower_bound(m_compatiblePackages.begin(), m_compatiblePackages.end(), id);
    return found != m_compatiblePackages.end() && *found == id;
}

// 0x5d6d50
// GetPackages does not change the data set; it is not declared const.
bool GameDataSet::hasGameMode(int value) const
{
    std::vector<ref_ptr<DlcPackage>> packages = const_cast<GameDataSet *>(this)->GetPackages(3);
    for (std::vector<ref_ptr<DlcPackage>>::const_iterator it = packages.begin(); it != packages.end(); ++it) {
        if (it->pointer->hasGameMode(value))
            return true;
    }
    return false;
}

// 0x472020 (FontManager::GetFont's code, which the linker kept for both)
const char *DataSetFileExtensions::getExtension(int kind) const
{
    return m_names[kind];
}

// 0x5d6df0
// 0.982: the path, the test and the copy follow the
// executable's. TODO(decomp): the executable constructs an empty String
// first and destroys it last, used by nothing: an unused local, kept so.
Result GameDataSet::findFile(const String &name, FilePath *path) const
{
    String unused;
    FilePath file(StoragePoint::DRS, String("%s\\%s", m_dataFolder, name.cString()));
    if (!g_fileSystem->FileExists(file))
        return Result(0, "", 0, "File not found in data set resource: '%s'", name.cString());
    *path = file;
    return Result();
}

// 0x5d6fb0
void DataSetFileExtensions::defineExtension(int kind, const char *extension)
{
    m_names[kind] = extension;
}

// 0x5d6fc0
// 0.816 (the overlays' emptiness test `size() <= 0`, lever de,
// and the bonus overlay's test the other way round, ifflip;
// and the "no overlay" name pushed from a named
// local, which this build then calls out of line as the executable does
// (0x5d7360); the icon returned as a new counted pointer, copied, not
// moved). Left: the executable expands the list's release at both exits
// (two copies, one with `sar`/`lea`, one with `and -4`) where this build
// calls it out of line (the inlining budget), and the frame. Two attempts: the executable passes each name through a
// local at -0x14, calls the vector's emplace_back for three of them and
// _Emplace_reallocate (with the empty vector's end, 0) for the fourth;
// locals with emplace_back declared extern (LIBRARY_INSTANCE) give 0.802,
// the compiler then merging the four calls into one; not kept.
// Nothing for content that is hidden; the icon itself when no overlay is
// asked for or none fits the state; else the icon with the overlay drawn
// over it (in the storage point of the textures).
ref_ptr<ui::Drawable> makeIconWithOverlay(ref_ptr<ui::Drawable> icon, int state, int markUninstalled, int markBonus)
{
    if (state == SteamApp::HIDDEN)
        return ui::g_nullDrawable;
    std::vector<const char *> overlays;
    if (markBonus == 1) {
        if (state != SteamApp::INSTALLED)
            overlays.push_back("ui\\bonus-icon-overlay-not-installed-16x16.png");
        else
            overlays.push_back("ui\\bonus-icon-overlay-installed-16x16.png");
    } else if (markUninstalled == 1) {
        if (state == SteamApp::SUBSCRIBED)
            overlays.push_back("ui\\uninstalled-overlay.png");
        else if (state == SteamApp::UNSUBSCRIBED)
        {
            const char *name = "ui\\no-overlay.png";
            overlays.push_back(name);
        }
    }
    if (overlays.size() <= 0)
        return ref_ptr<ui::Drawable>(icon.pointer);
    ref_ptr<ui::LayeredDrawable> layered(new ui::LayeredDrawable(std::vector<ref_ptr<ui::Drawable> >()));
    layered.pointer->AddDrawable(icon.pointer);
    for (const char *overlay : overlays) {
        ref_ptr<ui::Drawable> image =
            ui::g_imageFactoryManager->GetImage(FilePath(StoragePoint::TEXTURES, overlay).Resolve().cString());
        layered.pointer->AddDrawable(image.pointer);
    }
    return ref_ptr<ui::Drawable>(layered.pointer);
}
