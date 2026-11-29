// mapinfo.h: the random maps the game offers. Each package adds the maps it
// brings (mapinfo.cpp's InitMaps* functions, which game/dlc/
// gameversionmanager.cpp calls); a map is made the first time a package adds
// it and kept by its number in g_mapInfos, and each package that brings it
// lists it (DlcPackage::m_maps).
//
// Original path: not known; game/settings/mapinfo.cpp is provisional, after
// the class (the file lies among the files of game/settings/, behind
// LobbyBrowserSettings'). The class name MapInfo is from RTTI; every other
// name is ours. Partly reconstructed (mapinfo.cpp says what is left).

#pragma once

#include <array>

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/filesystem/filepath.h"
#include "engine/reflect/pending.h"

class DlcPackage;

// On which numbers of players a map can be played, 8 bytes: any number, or
// the one number (m_equal), or any number but one. Passed by value.
class PlayerCountCondition {
public:
    // Any number (the number is not set).
    PlayerCountCondition() : m_equal(false), m_any(true) {}
    // Any number but `count` (Fortress cannot be played by 8), or only
    // `count`. constexpr: the condition of the maps for any number is
    // statically initialised (mapinfo.cpp).
    constexpr PlayerCountCondition(int count, bool equal = false, bool any = false)
        : m_count(count), m_equal(equal), m_any(any)
    {
    }

    // 0x61db70: whether a number meets the condition.
    bool matches(int count) const;

    int m_count;            // +0x0
    bool m_equal;           // +0x4
    bool m_any;             // +0x5
};

// What kind of map it is and when it can be chosen, 0x14 bytes.
class MapSettings {
public:
    // 0x61db40
    MapSettings(int category, int unk4, PlayerCountCondition players, bool unk10);
    // 0x61dba0: whether the map can be chosen for a kind of game: always
    // when unk_0x4 is 0, only in a multiplayer game when it is 2.
    bool allows(bool multiplayer) const;

    // The kind of map: 0 a land or water map, 1 a real world map, 2 one of
    // the Forgotten Empires' maps (es@), 3 a special map.
    int m_category;                         // +0x0
    int unk_0x4;                            // +0x4, 0 or 2 (Crater Lake, Migration, Nile Delta, ...)
    PlayerCountCondition m_players;         // +0x8
    bool unk_0x10;                          // +0x10, false where unk_0x4 is 2, but for map 63
};

// A random map, 0x54 bytes. Its destructor is implicit: the deleting
// destructor (0x6183d0) stores only RefCounted's virtual table.
class GameDataSet;

class MapInfo : public RefCounted {
public:
    // 0x6182d0. The package that first brings it, its number, its settings,
    // its name and description, its script and the scenario of a real
    // world map (null for the others).
    MapInfo(DlcPackage *package, int id, const MapSettings &settings, const LocalizedString &name,
            const LocalizedString &description, const char *scriptFile, const char *scenarioFile);

    // 0x61dad0: whether the map can be chosen in a category (-1 for any),
    // for a number its condition tests (the game options pass their game
    // mode) and a kind of game.
    bool isChoosable(int category, int count, bool multiplayer) const;
    // 0x61d8a0, 0x61d9a0: the map's script and its real world scenario in
    // a data set's folder of the storage point 14 (the scenario none, an
    // empty path, for a map without one).
    FilePath getScriptFile(const GameDataSet *dataSet) const;
    FilePath getScenarioFile(const GameDataSet *dataSet) const;

    DlcPackage *m_package;                  // +0x8
    int m_id;                               // +0xc, its index in g_mapInfos
    MapSettings m_settings;                 // +0x10
    LocalizedString m_name;                 // +0x24
    LocalizedString m_description;          // +0x38
    const char *m_scriptFile;               // +0x4c, in the storage point RANDOM_MAP_SCRIPTS; "" for the random ones
    const char *m_scenarioFile;             // +0x50
};

// The maps by their number (0xaf2930; the static initialiser 357).
extern std::array<ref_ptr<MapInfo>, 122> g_mapInfos;

// 0x61d7c0: the map whose script is a file (by its name, without regard
// to case), or NULL.
MapInfo *findMapInfoByScript(const char *scriptFile);

// 0x61d890: the map of a number (not checked against the table's size).
MapInfo *getMapInfo(int id);

// 0x61d6c0: adds a map to a package, making the map the first time.
void RegisterMap(DlcPackage *package, int id, const MapSettings &settings, const LocalizedString &name,
                 const LocalizedString &description, const char *scriptFile, const char *scenarioFile);

// The maps of each package: The Age of Kings' (0x618460), The Conquerors'
// (0x6191e0), The Forgotten's (0x61ac10), The African Kingdoms' (0x61b810)
// and Rise of the Rajas' (0x61cac0). The names fit the order of the
// decorated names.
void InitMapsBase(DlcPackage *package);
void InitMapsConquerors(DlcPackage *package);
void InitMapsDlc1(DlcPackage *package);
void InitMapsDlc2(DlcPackage *package);
void InitMapsDlc3(DlcPackage *package);

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(PlayerCountCondition) == 0x8, "");
static_assert(offsetof(MapSettings, m_players) == 0x8, "");
static_assert(offsetof(MapSettings, unk_0x10) == 0x10, "");
static_assert(sizeof(MapSettings) == 0x14, "");
static_assert(offsetof(MapInfo, m_package) == 0x8, "");
static_assert(offsetof(MapInfo, m_settings) == 0x10, "");
static_assert(offsetof(MapInfo, m_name) == 0x24, "");
static_assert(offsetof(MapInfo, m_description) == 0x38, "");
static_assert(offsetof(MapInfo, m_scriptFile) == 0x4c, "");
static_assert(sizeof(MapInfo) == 0x54, "");
#endif
