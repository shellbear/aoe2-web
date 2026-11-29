// unit.h: the kinds of unit the packages bring, made when the engine starts
// (Unit::create, the subsystem Singleton<Unit> creates) and kept in seven
// lists, one for the units of each package. Each package then adds the units
// of its list (unit.cpp's InitUnits* functions, which game/dlc/
// gameversionmanager.cpp calls), the way it adds its terrains: a
// DlcPackageUnit ties a unit to each package that brings it.
//
// Original path: not known; unit.h is provisional (unit.cpp's object lies
// among the files directly in Source, behind terrain.cpp's and a window of
// the developer tools). The class name Unit is from RTTI (Singleton<Unit>,
// and its own virtual table); every other name is ours. Partly reconstructed
// (unit.cpp says what is left).

#pragma once

#include <stddef.h>

#include <vector>

#include "engine/core/intrusivelist.h"
#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "game/dlc/dlcpackageunit.h"

class DlcPackage;

// A kind of unit, 0x2c bytes.
class Unit : public RefCounted {
public:
    // 0x77e920
    Unit(int id, const LocalizedString &name, int unk);
    // Inline, with an empty body: the deleting destructor (0x77ea40) stores
    // the class's virtual table first.
    virtual ~Unit() {}

    // Makes the units of every package (0x77ef20, 290 KB: the compiler
    // turned optimisation off for a function of that size), and lets go of
    // them (0x4702e0, folded with SteamSystem::destroy). The names are those
    // every subsystem has here (engine/core/singleton.h).
    static Result create();
    static Result destroy();

    // +0x8, the packages that bring it.
    CountedIntrusiveList<DlcPackageUnit, &DlcPackageUnit::m_unitLink> m_packages;
    int m_id;                       // +0x10
    int unk_0x14;                   // +0x14
    LocalizedString m_name;         // +0x18
};

// The units of each package, in the order of their data: The Age of Kings'
// (0xaf544c), The Conquerors' (0xaf5458), The Conquerors' on the expansions'
// data set (0xaf5464), The Forgotten's (0xaf5470), The African Kingdoms'
// (0xaf547c), Rise of the Rajas' (0xaf5488) and The Age of Kings' on the
// expansions' data set (0xaf5494). Unit::create fills them; the static
// initialisers 486 to 492 register their destructors. The names fit the
// order of the initialisers' decorated names.
extern std::vector<ref_ptr<Unit>> g_unitsBase;
extern std::vector<ref_ptr<Unit>> g_unitsConquerors;
extern std::vector<ref_ptr<Unit>> g_unitsForgottenBase;
extern std::vector<ref_ptr<Unit>> g_unitsDlc1;
extern std::vector<ref_ptr<Unit>> g_unitsDlc2;
extern std::vector<ref_ptr<Unit>> g_unitsDlc3;
extern std::vector<ref_ptr<Unit>> g_unitsExpansionsKings;

// 0x77ead0: adds a unit to a package, making the unit when no list has it.
void AddUnit(DlcPackage *package, int id, const LocalizedString &name, int unk);

// Each package adds the units of its list: The Age of Kings (0x77ecd0), The
// Conquerors (0x77ed20), The Forgotten (0x77ed70), The African Kingdoms
// (0x77edc0), Rise of the Rajas (0x77ee10), and The Conquerors (0x77ee60)
// and The Age of Kings (0x77eeb0) on the expansions' data set.
void InitUnitsBase(DlcPackage *package);
void InitUnitsConquerors(DlcPackage *package);
void InitUnitsDlc1(DlcPackage *package);
void InitUnitsDlc2(DlcPackage *package);
void InitUnitsDlc3(DlcPackage *package);
void InitUnitsForgottenBase(DlcPackage *package);
void InitUnitsKingsExpansions(DlcPackage *package);

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(Unit, m_packages) == 0x8, "");
static_assert(offsetof(Unit, m_id) == 0x10, "");
static_assert(offsetof(Unit, m_name) == 0x18, "");
static_assert(sizeof(Unit) == 0x2c, "");
#endif
