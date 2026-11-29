// dlcpackageunit.cpp: a unit a package brings (dlcpackageunit.h).
//
// The file holds the constructor alone, from 0x5dc0a0 to 0x5dc130: in front
// of it game/dlc/gameversionmanager.cpp ends with setup; behind it
// LimitedCivPool's file starts with the instances of templates (`??$`), which
// cannot follow a constructor in one file. The deleting destructor the
// compiler writes here is folded with DlcPackageTerrain's (0x5d4040).

#include "game/dlc/dlcpackageunit.h"

#include <stddef.h>

// 0x5dc0a0
DlcPackageUnit::DlcPackageUnit(Unit *unit, DlcPackage *package) : m_unit(unit), m_package(package)
{
}
