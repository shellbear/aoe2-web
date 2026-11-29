// dlcpackageunit.h: a unit a package brings. The units' file makes one for
// each unit of a package (unit.cpp's 0x77ead0); like a package's terrain
// (dlcpackageterrain.h) it is in two lists at once, the package's
// (DlcPackage::m_units) and the unit's (Unit::m_packages), each of which
// holds a reference to it.
//
// Original path: not known; game/dlc/dlcpackageunit.cpp is provisional, after
// the class: its constructor lies alone between game/dlc/gameversionmanager.cpp
// and the instances of templates (`??$`) LimitedCivPool's file starts with.
// The class name is from RTTI; the member names are ours.

#pragma once

#include <stddef.h>

#include "engine/core/intrusivelist.h"
#include "engine/core/refcounted.h"

class DlcPackage;
class Unit;

// 0x20 bytes, laid out as DlcPackageTerrain. Its destructor is implicit; the
// deleting destructor is folded with DlcPackageTerrain's (0x5d4040).
class DlcPackageUnit : public RefCounted {
public:
    DlcPackageUnit(Unit *unit, DlcPackage *package);       // 0x5dc0a0

    IntrusiveListLink<DlcPackageUnit> m_packageLink;        // +0x8, in DlcPackage::m_units
    IntrusiveListLink<DlcPackageUnit> m_unitLink;           // +0x10, in Unit::m_packages
    Unit *m_unit;                                           // +0x18
    DlcPackage *m_package;                                  // +0x1c
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(DlcPackageUnit, m_packageLink) == 0x8, "");
static_assert(offsetof(DlcPackageUnit, m_unitLink) == 0x10, "");
static_assert(offsetof(DlcPackageUnit, m_unit) == 0x18, "");
static_assert(offsetof(DlcPackageUnit, m_package) == 0x1c, "");
static_assert(sizeof(DlcPackageUnit) == 0x20, "");
#endif
