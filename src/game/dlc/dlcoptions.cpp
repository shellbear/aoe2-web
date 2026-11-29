// dlcoptions.cpp: what a game may use of the content (DlcOptions, declared
// in game/settings/gameoptions.h). Partly reconstructed: the maps of its
// packages, which the game options' validation asks for, and whether one of
// them offers a game mode, which the Game tab asks; the units of its
// packages, which the world's check of a unit asks for.
//
// Original path: not known; game/dlc/dlcoptions.cpp is provisional, after
// the class (DlcOptions, by RTTI). The file runs from about 0x5d0f40 (the
// deleting destructor) to 0x5d1e50. Not reconstructed yet (the run does not
// reach them): the rest of its functions, 0x5d0fc0 to 0x5d1e50 but
// for 0x5d1450, 0x5d14b0, 0x5d1600, 0x5d1870 and 0x5d19a0; 0x5ce190, the vector's
// insertion of a range that getMaps calls, and 0x5d0a30 and what it calls
// (getUnits' sort), are the standard library's.

#include <string.h>

#include <algorithm>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/result.h"
#include "engine/serialize/streamserializer.h"
#include "game/dlc/dlcpackage.h"
#include "game/dlc/dlcpackageterrain.h"
#include "game/dlc/dlcpackageunit.h"
#include "game/settings/gameoptions.h"
#include "game/settings/mapinfo.h"
#include "game/settings/settingsexchange.h"
#include "unit.h"
#include "terrain.h"
#include "engine/localization/localizationmanager.h"
#include "Decomp/Placeholders.h"
#include "keptoutofline.h"

// Defined here.

// Its data: the version content options are written in (0x9c96e0).
extern const int DlcOptionsCurrentVersion = 1000;

inline std::vector<ref_ptr<MapInfo>> DlcPackage::GetMaps() const
{
    return m_maps;
}

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        const Result checked = (expression); \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x5ce010
template
Result SRead<const GameDataSet>(const char *file, int line, const char *expression, Stream *stream,
                                ref_ptr<const GameDataSet> *value);

// 0x5ce0d0
template
Result SRead<ref_ptr<DlcPackage> >(const char *file, int line, const char *expression, Stream *stream,
                                   std::vector<ref_ptr<DlcPackage> > *values);

// 0x5d0f40 (deleting)
// The compiler's destructor (gameoptions.h declares none), expanded: the
// packages' vector and the data set released.
KEPT_OUT_OF_LINE_CALLED(DlcOptions::~DlcOptions);

// 0x5d1070
// A data set read back by its number ("&id"); a number no data set has is a
// failure. The text's id is not passed, as in the original. The number is
// read through 0x543bb0, ReadWithTypeConversion<int, int>, the executable's
// callee (the same 0.993 through int's SRead).
Result StreamSerializer<ref_ptr<const GameDataSet> >::Read(Stream *stream, ref_ptr<const GameDataSet> *value)
{
    int id;
    RESULT_CHECK(ReadWithTypeConversion<int>("", 0, "&id", stream, &id));
    *value = g_dataSets.Find(id);
    if (value->pointer == NULL)
        return Result(0, "", 0, "Invalid Id: Type: '%s' Id: %d", typeid(GameDataSet).name());
    return Result("", 0);
}

// 0x5d12a0
// The saved games' header read calls it.
// Exact with the emptiness test as `size() <= 0` (lever de).
Result DlcOptions::createFromPackages(const std::vector<ref_ptr<DlcPackage>> &packages, ref_ptr<DlcOptions> *options)
{
    if (packages.size() <= 0)
        return Result("", 0, "Package has no dependencies, can't determine data set");
    ref_ptr<const GameDataSet> dataSet(packages[0].pointer->m_dataSet.pointer);
    for (const ref_ptr<DlcPackage> &package : packages) {
        if (package.pointer->m_dataSet.pointer != dataSet.pointer)
            return Result("", 0, "Conflicting data sets in dependency list");
    }
    *options = new DlcOptions(dataSet, packages);
    return Result("", 0);
}

// 0x5d1450
String DlcOptions::getPackageNames() const
{
    return DlcPackage::describePackages(m_packages);
}

// 0x5d14b0
// The package's list is a named local (as a temporary 0.80: /sdl zeroes
// it before GetMaps fills it, its address gives the stack cookie), the room
// made and the list inserted in place.
std::vector<ref_ptr<MapInfo>> DlcOptions::getInstalledMaps() const
{
    std::vector<ref_ptr<MapInfo>> maps;
    for (const ref_ptr<DlcPackage> &package : m_packages) {
        if (package.pointer->GetSubscriptionState() == SteamApp::INSTALLED) {
            std::vector<ref_ptr<MapInfo>> packageMaps = package.pointer->GetMaps();
            maps.reserve(maps.size() + packageMaps.size());
            maps.insert(maps.end(), packageMaps.begin(), packageMaps.end());
        }
    }
    return maps;
}

// 0x5d1600
// As getInstalledMaps (0.79 otherwise).
std::vector<ref_ptr<MapInfo>> DlcOptions::getMaps() const
{
    std::vector<ref_ptr<MapInfo>> maps;
    for (const ref_ptr<DlcPackage> &package : m_packages) {
        std::vector<ref_ptr<MapInfo>> packageMaps = package.pointer->GetMaps();
        maps.reserve(maps.size() + packageMaps.size());
        maps.insert(maps.end(), packageMaps.begin(), packageMaps.end());
    }
    return maps;
}

// The text of a localized string: its text as it is, or the text of its
// number, or of its key ("" for none). Inline (the sort's comparison
// of 0x5d1740 expands it).
static __forceinline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    const char *key;
    if (text.m_id != -2) {
        _itoa_s(text.m_id, DAT_00ada368, 100, 10);
        key = DAT_00ada368;
    } else {
        if (text.m_keyOrText.Length() == 0)
            return "";
        key = text.m_keyOrText.cString();
    }
    const char *found = g_localization->GetString(key);
    return found != NULL ? found : "";
}

// 0x5d1740, 0x5d0e30 (lambda)
// The lambda 0.928 (its moddable flags read first, the text's
// number tested first): the executable's sort passes the
// counted pointers' values to it (`push (%edi)`, no reference), which a
// lambda over const ref_ptr& cannot give; ref_ptr has no conversion.
// The terrains its packages bring, in their order, then sorted: the
// terrains that are not moddable first, each group by name in the player's
// language (the sort's instance at 0x5d0830 and its pieces from 0x5cec60).
std::vector<ref_ptr<DlcPackageTerrain>> DlcOptions::getTerrains() const
{
    std::vector<ref_ptr<DlcPackageTerrain>> terrains;
    for (const ref_ptr<DlcPackage> &package : m_packages) {
        for (DlcPackageTerrain *terrain = package.pointer->m_terrains.GetFirst(); terrain != NULL;
             terrain = package.pointer->m_terrains.GetNext(terrain))
            terrains.push_back(ref_ptr<DlcPackageTerrain>(terrain));
    }
    std::sort(terrains.begin(), terrains.end(),
              [](const ref_ptr<DlcPackageTerrain> &left, const ref_ptr<DlcPackageTerrain> &right) {
                  int leftModdable = left.pointer->m_terrain->m_moddable;
                  int rightModdable = right.pointer->m_terrain->m_moddable;
                  const char *leftName = localizedText(left.pointer->m_terrain->m_name);
                  const char *rightName = localizedText(right.pointer->m_terrain->m_name);
                  if (leftModdable != rightModdable)
                      return leftModdable == 0;
                  return strcmp(leftName, rightName) < 0;
              });
    return terrains;
}

// 0x5d1870
std::vector<ref_ptr<DlcPackageUnit>> DlcOptions::getUnits() const
{
    std::vector<ref_ptr<DlcPackageUnit>> units;
    for (const ref_ptr<DlcPackage> &package : m_packages) {
        for (DlcPackageUnit *unit = package.pointer->m_units.GetFirst(); unit != NULL;
             unit = package.pointer->m_units.GetNext(unit))
            units.push_back(ref_ptr<DlcPackageUnit>(unit));
    }
    std::sort(units.begin(), units.end(), [](const ref_ptr<DlcPackageUnit> &left, const ref_ptr<DlcPackageUnit> &right) {
        return left.pointer->m_unit->m_id < right.pointer->m_unit->m_id;
    });
    return units;
}

// 0x5d19a0
bool DlcOptions::hasGameMode(int mode) const
{
    for (const ref_ptr<DlcPackage> &package : m_packages) {
        if (package.pointer->hasGameMode(mode))
            return true;
    }
    return false;
}

// 0x5d19e0
// 0.989 (the current data set assigned to the counted
// pointer as it is, the filter's test with the options' data set first).
void DlcOptions::makeValid(int state)
{
    if (m_dataSet.pointer == NULL || const_cast<GameDataSet *>(m_dataSet.pointer)->GetSubscriptionState() < state)
        m_dataSet = g_gameVersionManager->GetCurrentDataSet();
    std::vector<ref_ptr<DlcPackage>> packages;
    for (const ref_ptr<DlcPackage> &package : m_packages) {
        if (m_dataSet.pointer == package.pointer->m_dataSet.pointer)
            packages.push_back(package);
    }
    m_packages = packages;
}

// 0x5d1b00
// 0.829 (the version a one-element array, lever ag; 0.813 otherwise): the reads, the tests and the packages' filter follow the executable;
// the frame's slots differ (its results lie 4 bytes lower), and it places
// the old versions' Find after the version 1000 read. The failure as
// the last else 0.809 -> 0.813; a switch 0.800; the filter's test turned
// round (as makeValid's) 0.774. Layout only.
Result DlcOptions::Read(Stream *stream)
{
    int version[1] = {0};
    RESULT_CHECK(SRead("", 0, "& version", stream, version));
    if (version[0] == 0 || version[0] == 1) {
        m_dataSet = g_dataSets.Find(version[0]);
    } else if (version[0] == 1000) {
        RESULT_CHECK(SRead("", 0, "& mrefGameDataSet", stream, &m_dataSet));
    } else {
        return Result(0, "", 0, "Invalid DlcOptions version %d", version[0]);
    }
    std::vector<ref_ptr<DlcPackage> > dependencies;
    RESULT_CHECK(SRead("", 0, "& dependencies", stream, &dependencies));
    m_packages.clear();
    for (ref_ptr<DlcPackage> &package : dependencies) {
        if (package.pointer->m_dataSet.pointer == m_dataSet.pointer)
            m_packages.push_back(package);
    }
    return Result("", 0);
}

// 0x5d1e50
Result DlcOptions::Write(Stream *stream)
{
    RESULT_CHECK(SWrite("", 0, "DlcOptionsCurrentVersion", stream, &DlcOptionsCurrentVersion));
    RESULT_CHECK(SWrite("", 0, "mrefGameDataSet", stream, &m_dataSet));
    RESULT_CHECK(SWrite("", 0, "mEnabledDlcPackages", stream, &m_packages));
    return Result("", 0);
}
