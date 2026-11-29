// maplocationdropdowndata.h: one choice of the game setup screen's
// map-location drop-down list: the kind of map the game is played on (the
// standard random maps, the real-world ones, or a custom scenario or random
// map).
//
// Original path: not known. The class name is from RTTI
// (MapLocationDropDownData, derived from RefCounted; its vtable is 0x9d0c60)
// and its code lies in game/ui/gamesetupscreen.cpp (0x644550 to 0x662330),
// where this header and its .cpp are a split the reconstruction makes. Its
// three vtable slots are RefCounted's vfunc_0, the deleting destructor
// (0x57d460) and the one below. The custom map's subclass,
// MapLocationDropDownDataCustom (vtable 0x9d16e0, 0x662330 to 0x662580), is
// the next translation unit: maplocationdropdowndatacustom.cpp (the name is
// ours, after the class).

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/filesystem/uniquefile.h"

class GameOptions;

// The kind of map a choice stands for. 0xc bytes.
class MapLocationDropDownData : public RefCounted {
public:
    // The map type the game's options give it (0x65afc5 expands it); 59 for
    // the custom map (MapLocationDropDownDataCustom's constructor, 0x662376).
    MapLocationDropDownData(int mapType) : m_mapType(mapType) {}

    // Makes the game's options choose this kind of map (slot 2).
    virtual void apply(GameOptions *options) const;     // 0x655040

    int m_mapType;  // +0x8, GameOptions::mUserChosenMapType, the type chosen
};

// The custom map: a random map's file and the scenario that goes with it.
// 0x34 bytes; the deleting destructor (0x662490) is the compiler's.
class MapLocationDropDownDataCustom : public MapLocationDropDownData {
public:
    // 0x662330: the custom map type (59), with the two files moved in.
    MapLocationDropDownDataCustom(UniqueFile mapFile, UniqueFile scenarioFile);
    // 0x662530: the custom map type, and the two files as the options' own.
    void apply(GameOptions *options) const override;
    // 0x662580: the name of its line: the map file's name, followed by
    // "(+...)" with what getExtension gives of the scenario's file when it
    // has one.
    String getName() const;

    UniqueFile m_mapFile;       // +0xc
    UniqueFile m_scenarioFile;  // +0x20
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(MapLocationDropDownData, m_mapType) == 0x8, "");
static_assert(sizeof(MapLocationDropDownData) == 0xc, "");
static_assert(offsetof(MapLocationDropDownDataCustom, m_mapFile) == 0xc, "");
static_assert(offsetof(MapLocationDropDownDataCustom, m_scenarioFile) == 0x20, "");
static_assert(sizeof(MapLocationDropDownDataCustom) == 0x34, "");
#endif
