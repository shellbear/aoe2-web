// agetable.cpp: the names of the ages and their table (g_ages, declared in
// game/settings/gameoptions.h), which the game's options, the setup
// screens and the scenario editor read by an age's number.
//
// Original path: not known; game/settings/agetable.cpp is provisional. The
// unit is its static initialisers alone, 341 to 348 (0x41dca0 to 0x41de80,
// and 0x41d9a0, which makes the table: 0xaadc1c to 0xaadca8 and 0xaf2748),
// which lie between those of game/filetypes/scenario/scenariofiletype.cpp
// and game/settings/civilizationchoice.cpp, and the compiler's functions of
// the table's entries, which lie between rgesound.cpp's code and
// game/settings/campaignprogress.cpp's (0x604a10 to 0x604b40): the entry's
// move constructor, the table's destructor (0x604aa0, std::array<AgeEntry,
// 7>'s; analysis/functions.tsv counted it in 0x604a10) and the entry's destructor (0x604af0, which the linker also
// gives game/settings/gameoptions.cpp's VisibilityEntry, of the same
// code). The compiler makes each name in .data (true, the number, an empty
// String), so a name's initialiser only registers its destructor; the table
// is made as a temporary table of copies, moved in turn. The names are
// ours; the compiler emits the initialisers in an order of their names
// that ours do not keep.

#include "game/settings/gameoptions.h"

#include <array>

#include "keptoutofline.h"

// 0x41de80 (static initialiser 341)
static LocalizedString s_ageText4324(4324);      // "Relics"
// 0x41dcf0 (static initialiser 342)
static LocalizedString s_ageStandard(4327);      // "Standard"
// 0x41dde0 (static initialiser 343)
static LocalizedString s_ageDark(4201);          // "Dark Age"
// 0x41de30 (static initialiser 344)
static LocalizedString s_ageFeudal(4202);        // "Feudal Age"
// 0x41dca0 (static initialiser 345)
static LocalizedString s_ageCastle(4203);        // "Castle Age"
// 0x41dd40 (static initialiser 346)
static LocalizedString s_ageImperial(4204);      // "Imperial Age"
// 0x41dd90 (static initialiser 347)
static LocalizedString s_agePostImperial(4205);  // "Post-Imperial Age"
// 0x41d9a0 (static initialiser 348)
std::array<AgeEntry, 7> g_ages = std::array<AgeEntry, 7>{{
    {0, s_ageStandard, false},
    {1, s_ageDark, false},
    {2, s_ageFeudal, false},
    {3, s_ageCastle, false},
    {4, s_ageText4324, false},
    {5, s_ageImperial, false},
    {6, s_agePostImperial, true},
}};

// 0x604a10
// The entry's move constructor (the compiler's), which the table's
// initialiser calls for each entry of its temporary table.
KEPT_OUT_OF_LINE_CALLED(AgeEntry::AgeEntry);

// 0x604aa0
// The table's destructor (the compiler's, std::array<AgeEntry, 7>'s), which
// an exception in the initialiser calls on its temporary table (0x93ddbd).
KEPT_OUT_OF_LINE_CALLED(std::array<AgeEntry, 7>::~array);

// 0x604af0
// The entry's destructor (the compiler's).
KEPT_OUT_OF_LINE_CALLED(AgeEntry::~AgeEntry);
