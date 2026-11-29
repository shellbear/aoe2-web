// dlcpackageterrain.h: a terrain a package brings. The package makes one for
// each terrain number of a range (DlcPackage::AddTerrains); it is in two lists
// at once, the package's (DlcPackage::m_terrains) and the terrain's
// (Terrain::m_packages), each of which holds a reference to it.
//
// Original path: not known; game/dlc/dlcpackageterrain.cpp is provisional,
// after the class (its constructor and deleting destructor lie alone between
// the packages' file and game/dlc/gamedataset.cpp). The class name is from
// RTTI; the member names are ours.

#pragma once

#include <stddef.h>

#include "engine/core/intrusivelist.h"
#include "engine/core/refcounted.h"

class DlcPackage;
class Terrain;

// 0x20 bytes. Its destructor is implicit: the deleting destructor (0x5d4040,
// which DlcPackageUnit's is folded with) stores only RefCounted's virtual
// table.
class DlcPackageTerrain : public RefCounted {
public:
    DlcPackageTerrain(Terrain *terrain, DlcPackage *package);  // 0x5d3fb0

    IntrusiveListLink<DlcPackageTerrain> m_packageLink;    // +0x8, in DlcPackage::m_terrains
    IntrusiveListLink<DlcPackageTerrain> m_terrainLink;    // +0x10, in Terrain::m_packages
    Terrain *m_terrain;                                     // +0x18
    DlcPackage *m_package;                                  // +0x1c
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(DlcPackageTerrain, m_packageLink) == 0x8, "");
static_assert(offsetof(DlcPackageTerrain, m_terrainLink) == 0x10, "");
static_assert(offsetof(DlcPackageTerrain, m_terrain) == 0x18, "");
static_assert(offsetof(DlcPackageTerrain, m_package) == 0x1c, "");
static_assert(sizeof(DlcPackageTerrain) == 0x20, "");
#endif
