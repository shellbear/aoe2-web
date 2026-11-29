// terrain.cpp: the kinds of terrain (terrain.h), and the look-ups of a map
// tile's terrain.
//
// Original path: not known; terrain.cpp is provisional. The file runs
// from 0x76f260 to 0x773dc0: synclogger.cpp lies in front of it (its last
// functions are the members of std::basic_filebuf and std::basic_streambuf
// it instantiates, up to xsputn at 0x76f1a0, which sort last by their
// decorated names), and a window of the developer tools (it makes panels,
// and nothing in it touches a terrain) follows at 0x773dc0. Its static
// initialiser is the 483rd (0x424ee0), which only registers the destructor
// of g_terrains (0x9ab420) to run at exit: between synclogger.cpp's (482)
// and the next file's (484).
//
// The compiler emits a file's functions in the order of their decorated
// names, and the file's lie in this order: the constructor, the list's
// destructor, the deleting destructor, the list's RemoveAll, the two
// look-ups, Terrain::create, the fifteen predicates, Terrain::destroy. The
// predicates' names here are chosen to fit it (all `is...`, in that order).
// create and destroy are the names every subsystem has in this
// reconstruction (engine/core/singleton.h) and do not fit: the original's
// create sorts after the look-ups and before the predicates, its destroy
// after them, as log.cpp's do around its own functions (an `init...` and a
// `shutdown` would fit both files).
//
// Not written here:
//   0x76f310, 0x76f3e0     the destructor and RemoveAll of the list of the
//                          DLC packages' terrains (Terrain::m_packages), a
//                          CountedIntrusiveList written once in
//                          engine/core/intrusivelist.h; its constructor and
//                          Remove are folded with other code (0x4472c0,
//                          0x5d34f0). Scored with a scratch file that repeats
//                          these addresses on explicit instantiations: the
//                          same bytes.
//   0x76f350               Terrain's deleting destructor, which the compiler
//                          makes of the inline destructor (the same bytes)

#include "terrain.h"

#include <vector>

#include "engine/core/intrusivelist.h"
#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/result.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "map.h"
#include "keptoutofline.h"

// 0x424ee0 (static initialiser 483)
std::vector<ref_ptr<Terrain>> g_terrains;

// 0x76f260
// unk_0x24 is not set: Terrain::create's `new` zeroes the object first (it is
// a class with a pointer member, so /sdl does).
Terrain::Terrain(unsigned char id, const LocalizedString &name, int moddable, int flags)
    : m_id(id), m_name(name), m_moddable(moddable), m_flags(flags)
{
}

// 0x76f350 (deleting)
// The scalar deleting destructor, which expands the inline destructor
// (terrain.h).
KEPT_OUT_OF_LINE_CALLED(Terrain::~Terrain);

// 0x76f430
// g_terrains at the number the map of the game's world gives.
Terrain *getTerrainAt(int x, int y)
{
    return g_terrains[g_game->world->m_map->terrainAt(x, y)].pointer;
}

// 0x76f460
// The same at a place, its coordinates truncated to the tile's.
Terrain *getTerrainAt(float x, float y)
{
    int tileX = (int)x;
    int tileY = (int)y;
    return g_terrains[g_game->world->m_map->terrainAt(tileX, tileY)].pointer;
}

// 0x76f4a0
// The table of the terrains: for each number, the string id of its name,
// whether it is one of the moddable ones and what kind of ground it is. The
// texts are the English names (game/resources/en/strings). Terrain 68 has the
// name of 67 (4753, not 4754 "Unused Land 68"), and the moddable beaches (90
// and 91) are walkable shallows, as the executable has them. The terrains
// are made in a table of counted pointers (the initializer list's) that a new
// list is made from and moved into g_terrains. Each name is a temporary that
// LocalizedString's constructor from a string id makes
// (engine/reflect/pending.h; one flag for its cleanup each, as in the
// executable; made member by member it would take two).
Result Terrain::create()
{
    g_terrains = std::vector<ref_ptr<Terrain>>{
        new Terrain(0, LocalizedString(10621), 0, LAND),                        // Grass 1
        new Terrain(1, LocalizedString(10624), 0, SHALLOW_WATER),               // Water, Shallow
        new Terrain(2, LocalizedString(10647), 0, BEACH),                       // Beach
        new Terrain(3, LocalizedString(10622), 0, LAND),                        // Dirt 3
        new Terrain(4, LocalizedString(10627), 0, WALKABLE_SHALLOWS),           // Shallows
        new Terrain(5, LocalizedString(10650), 0, LAND),                        // Leaves
        new Terrain(6, LocalizedString(10648), 0, LAND),                        // Dirt 1
        new Terrain(7, LocalizedString(5149), 0, LAND),                         // Farm
        new Terrain(8, LocalizedString(4711), 0, LAND),                         // Farm, Dead
        new Terrain(9, LocalizedString(4712), 0, LAND),                         // Grass 3
        new Terrain(10, LocalizedString(10623), 0, LAND),                       // Forest
        new Terrain(11, LocalizedString(4713), 0, LAND),                        // Dirt 2
        new Terrain(12, LocalizedString(4714), 0, LAND),                        // Grass 2
        new Terrain(13, LocalizedString(10625), 0, LAND),                       // Palm Desert
        new Terrain(14, LocalizedString(4715), 0, LAND),                        // Desert, Sand
        new Terrain(15, LocalizedString(4716), 0, MEDIUM_WATER),                // Water 2D, Shoreless
        new Terrain(16, LocalizedString(4717), 0, LAND),                        // Grass, Other
        new Terrain(17, LocalizedString(10664), 0, LAND),                       // Jungle
        new Terrain(18, LocalizedString(10649), 0, LAND),                       // Bamboo
        new Terrain(19, LocalizedString(10628), 0, LAND),                       // Pine Forest
        new Terrain(20, LocalizedString(10626), 0, LAND),                       // Oak Forest
        new Terrain(21, LocalizedString(10665), 0, LAND | SNOW),                // Snow Pine Forest
        new Terrain(22, LocalizedString(10629), 0, DEEP_WATER),                 // Water, Deep
        new Terrain(23, LocalizedString(10644), 0, MEDIUM_WATER),               // Water, Medium
        new Terrain(24, LocalizedString(10645), 0, LAND),                       // Road
        new Terrain(25, LocalizedString(10646), 0, LAND),                       // Road, Broken
        new Terrain(26, LocalizedString(10651), 0, WALKABLE_SHALLOWS | ICE),    // Ice
        new Terrain(27, LocalizedString(4718), 0, LAND),                        // Grass, Foundation
        new Terrain(28, LocalizedString(4719), 0, LAND),                        // Water 2D, Bridge
        new Terrain(29, LocalizedString(4720), 0, LAND),                        // Farm, 0%
        new Terrain(30, LocalizedString(4721), 0, LAND),                        // Farm, 33%
        new Terrain(31, LocalizedString(4722), 0, LAND),                        // Farm, 67%
        new Terrain(32, LocalizedString(10666), 0, LAND | SNOW),                // Snow
        new Terrain(33, LocalizedString(10668), 0, LAND | SNOW),                // Snow Dirt
        new Terrain(34, LocalizedString(10667), 0, LAND | SNOW),                // Snow Grass
        new Terrain(35, LocalizedString(4723), 0, LAND | ICE),                  // Ice 2
        new Terrain(36, LocalizedString(4724), 0, LAND | SNOW),                 // Snow, Foundation
        new Terrain(37, LocalizedString(4725), 0, BEACH | ICE),                 // Ice, Beach
        new Terrain(38, LocalizedString(10677), 0, LAND | SNOW),                // Road, Snow
        new Terrain(39, LocalizedString(10678), 0, LAND),                       // Road, Fungus
        new Terrain(40, LocalizedString(5520), 0, LAND),                        // Rock 1
        new Terrain(41, LocalizedString(4727), 0, LAND),                        // Savannah
        new Terrain(42, LocalizedString(4728), 0, LAND),                        // Dirt 4
        new Terrain(43, LocalizedString(4729), 0, LAND),                        // Road, Desert
        new Terrain(44, LocalizedString(4730), 0, LAND),                        // Moorland
        new Terrain(45, LocalizedString(4731), 0, LAND),                        // Desert, Cracked
        new Terrain(46, LocalizedString(4732), 0, LAND),                        // Quicksand
        new Terrain(47, LocalizedString(4733), 0, LAND),                        // Black
        new Terrain(48, LocalizedString(4734), 0, LAND),                        // Dragon Tree Forest
        new Terrain(49, LocalizedString(4735), 0, LAND),                        // Baobab Forest
        new Terrain(50, LocalizedString(4736), 0, LAND),                        // Acacia Forest
        new Terrain(51, LocalizedString(4737), 0, BEACH),                       // Beach, White, Vegetation
        new Terrain(52, LocalizedString(4738), 0, BEACH),                       // Beach, Vegetation
        new Terrain(53, LocalizedString(4739), 0, BEACH),                       // Beach, White
        new Terrain(54, LocalizedString(4740), 0, WALKABLE_SHALLOWS),           // Shallows, Mangrove
        new Terrain(55, LocalizedString(4741), 0, WALKABLE_SHALLOWS),           // Mangrove Forest
        new Terrain(56, LocalizedString(4742), 0, LAND),                        // Rainforest
        new Terrain(57, LocalizedString(4743), 0, DEEP_WATER),                  // Water, Deep Ocean
        new Terrain(58, LocalizedString(4744), 0, SHALLOW_WATER),               // Water, Azure
        new Terrain(59, LocalizedString(4745), 0, WALKABLE_SHALLOWS),           // Shallows, Azure
        new Terrain(60, LocalizedString(4746), 0, LAND),                        // Grass, Jungle
        new Terrain(61, LocalizedString(4747), 0, LAND),                        // Road, Jungle
        new Terrain(62, LocalizedString(4748), 0, LAND),                        // Leaves, Jungle
        new Terrain(63, LocalizedString(4749), 0, WALKABLE_SHALLOWS),           // Rice Farm
        new Terrain(64, LocalizedString(4750), 0, WALKABLE_SHALLOWS),           // Rice Farm, Dead
        new Terrain(65, LocalizedString(4751), 0, WALKABLE_SHALLOWS),           // Rice Farm, 0%
        new Terrain(66, LocalizedString(4752), 0, WALKABLE_SHALLOWS),           // Rice Farm, 33%
        new Terrain(67, LocalizedString(4753), 0, WALKABLE_SHALLOWS),           // Rice Farm, 66%
        new Terrain(68, LocalizedString(4753), 0, 0),                           // Unused Land 68, with the name of 67
        new Terrain(69, LocalizedString(4755), 0, 0),                           // Unused Land 69
        new Terrain(70, LocalizedString(4756), 1, LAND),                        // Moddable Land 70
        new Terrain(71, LocalizedString(4757), 1, LAND),                        // Moddable Land 71
        new Terrain(72, LocalizedString(4758), 1, LAND),                        // Moddable Land 72
        new Terrain(73, LocalizedString(4759), 1, LAND),                        // Moddable Land 73
        new Terrain(74, LocalizedString(4760), 1, LAND),                        // Moddable Land 74
        new Terrain(75, LocalizedString(4761), 1, LAND),                        // Moddable Land 75
        new Terrain(76, LocalizedString(4762), 1, LAND),                        // Moddable Land 76
        new Terrain(77, LocalizedString(4763), 1, LAND),                        // Moddable Land 77
        new Terrain(78, LocalizedString(4764), 1, LAND),                        // Moddable Land 78
        new Terrain(79, LocalizedString(4765), 1, LAND),                        // Moddable Land 79
        new Terrain(80, LocalizedString(4766), 1, LAND),                        // Moddable Land 80
        new Terrain(81, LocalizedString(4767), 1, LAND),                        // Moddable Land 81
        new Terrain(82, LocalizedString(4768), 1, LAND),                        // Moddable Land 82
        new Terrain(83, LocalizedString(4769), 1, LAND),                        // Moddable Land 83
        new Terrain(84, LocalizedString(4770), 1, LAND),                        // Moddable Land 84
        new Terrain(85, LocalizedString(4771), 1, LAND),                        // Moddable Land 85
        new Terrain(86, LocalizedString(4772), 1, LAND),                        // Moddable Land 86
        new Terrain(87, LocalizedString(4773), 1, LAND),                        // Moddable Land 87
        new Terrain(88, LocalizedString(4774), 1, LAND),                        // Moddable Land 88
        new Terrain(89, LocalizedString(4775), 1, LAND),                        // Moddable Land 89
        new Terrain(90, LocalizedString(4776), 1, WALKABLE_SHALLOWS),           // Moddable Beach 90
        new Terrain(91, LocalizedString(4777), 1, WALKABLE_SHALLOWS),           // Moddable Beach 91
        new Terrain(92, LocalizedString(4778), 1, WALKABLE_SHALLOWS),           // Moddable Walkable Shallows 92
        new Terrain(93, LocalizedString(4779), 1, WALKABLE_SHALLOWS),           // Moddable Walkable Shallows 93
        new Terrain(94, LocalizedString(4780), 1, WALKABLE_SHALLOWS),           // Moddable Walkable Shallows 94
        new Terrain(95, LocalizedString(4781), 1, SHALLOW_WATER),               // Moddable Shallow Water 95
        new Terrain(96, LocalizedString(4782), 1, SHALLOW_WATER),               // Moddable Shallow Water 96
        new Terrain(97, LocalizedString(4783), 1, MEDIUM_WATER),                // Moddable Water 97
        new Terrain(98, LocalizedString(4784), 1, MEDIUM_WATER),                // Moddable Water 98
        new Terrain(99, LocalizedString(4785), 1, DEEP_WATER),                  // Moddable Deep Water 99
    };
    return Result();
}

// 0x773b60
bool Terrain::isBeach() const
{
    return m_beach;
}

// 0x773b70
bool Terrain::isBog() const
{
    return m_id >= 54 && m_id <= 55;
}

// 0x773b80
bool Terrain::isFarm() const
{
    switch (m_id) {
    case 7:
    case 8:
    case 29:
    case 30:
    case 31:
    case 63:
    case 64:
    case 65:
    case 66:
    case 67:
        return true;
    default:
        return false;
    }
}

// 0x773bf0
bool Terrain::isIce() const
{
    return m_ice;
}

// 0x773c00
bool Terrain::isLandFarm() const
{
    switch (m_id) {
    case 7:
    case 8:
    case 29:
    case 30:
    case 31:
        return true;
    default:
        return false;
    }
}

// 0x773c50
bool Terrain::isRiceFarm() const
{
    return m_id >= 63 && m_id <= 67;
}

// 0x773c60
bool Terrain::isShore() const
{
    return m_walkableShallows || m_beach;
}

// 0x773c70
bool Terrain::isSnow() const
{
    return m_snow;
}

// 0x773c80
bool Terrain::isWalkableShallows() const
{
    return m_walkableShallows;
}

// 0x773c90
bool Terrain::isWater() const
{
    return m_mediumWater || m_deepWater || m_shallowWater;
}

// 0x773ca0
bool Terrain::isWaterBody() const
{
    return m_mediumWater || m_deepWater || m_shallowWater || m_walkableShallows;
}

// 0x773cb0
bool Terrain::isWaterCoastal() const
{
    return (m_mediumWater || m_deepWater || m_shallowWater || m_walkableShallows) && !isIce() && m_id != 15;
}

// 0x773cd0
bool Terrain::isWaterDeep() const
{
    return m_deepWater;
}

// 0x773ce0
bool Terrain::isWaterMedium() const
{
    return m_mediumWater;
}

// 0x773cf0
bool Terrain::isWaterShallow() const
{
    return m_shallowWater;
}

// 0x773d00
// The terrains go as their last reference does; the list keeps its memory.
Result Terrain::destroy()
{
    g_terrains.clear();
    return Result();
}
