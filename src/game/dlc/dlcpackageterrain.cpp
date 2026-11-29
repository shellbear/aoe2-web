// dlcpackageterrain.cpp: a terrain a package brings (dlcpackageterrain.h).
//
// The file runs from 0x5d3fb0 to 0x5d40a0: the constructor, then the deleting
// destructor (0x5d4040), which the compiler writes. In front of it the
// packages' file ends (game/dlc/dlcpackage.cpp); behind it
// game/dlc/gamedataset.cpp starts with the instances of templates (`??$`),
// which cannot follow a constructor in one file.

#include "game/dlc/dlcpackageterrain.h"

#include <stddef.h>
#include "keptoutofline.h"

// 0x5d3fb0
DlcPackageTerrain::DlcPackageTerrain(Terrain *terrain, DlcPackage *package) : m_terrain(terrain), m_package(package)
{
}

// 0x5d4040 (deleting)
// The compiler's destructor: only RefCounted's virtual table stored. The
// linker folded DlcPackageUnit's with it.
KEPT_OUT_OF_LINE_CALLED(DlcPackageTerrain::~DlcPackageTerrain);
