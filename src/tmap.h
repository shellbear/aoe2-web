// tmap.h: the map of a game of Age of Empires II (TRIBE_Map, by RTTI; the
// world's slot 25 makes it from the data file). Partly reconstructed: the
// constructor with its table of the cliffs' pieces, the destructor, the
// painting of terrain with its water's edges and shores, and the cliffs.
//
// Original path: tmap.cpp, the path the file's checks pass (0x861940,
// 0x861b00); that it has this header is assumed. The class name is from RTTI
// (vtable 0x9e6744; RGE_Map, map.h, under it). Every other name is ours.

#pragma once

#include <stddef.h>

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/result.h"
#include "map.h"

class RGE_Static_Object;
class Stream;

// The cliffs' sides of a cell of 3 x 3 tiles (4 bytes; class not known):
// one for each direction to the next cell (0: x + 1, 1: y + 1, 2: x - 1,
// 3: y - 1), 0 where no cliff goes on that way, else 1 or -1 (which side
// of the cliff is high), or 2.
struct CliffSides {
    char m_side[4];
};

// A cliff's piece for one shape of the sides (0x1c bytes; class not known):
// one for each of the 4 x 4 x 4 x 4 combinations of the four sides (-1 to
// 2, the index one more than the side). Unset entries are -1 and 0.
struct CliffPiece {
    int m_master;                       // +0x0, the cliff's master object (0x108 to 0x111)
    int m_frame;                        // +0x4, the frame its sprite starts on
    int m_master2;                      // +0x8, -1 for none, else half the time this one
    int m_frame2;                       // +0xc
    CliffSides m_sides;      // +0x10, the sides as given
    float m_offsetX;                    // +0x14, its place in the cell
    float m_offsetY;                    // +0x18
};

// Defined in tmap.cpp.

// 0x798c bytes.
class TRIBE_Map : public RGE_Map {
public:
    // 0x85f950: the data set's part of the map (RGE_Map's, without its
    // setup), then with `setup` the rest of its own data, a failure of which
    // is the result; the cliffs' pieces reset and twenty of them set.
    TRIBE_Map(Result *result, int terrainCount, unsigned int terrainTableSize, Stream *infile,
              std::vector<ref_ptr<RefCounted>> *sounds, bool setup);
    // 0x85fe40 (slot 0 is the deleting destructor, 0x85fee0).
    ~TRIBE_Map() override;
    // Slot 1, 0x860850: the random maps' database read into a new random
    // map maker.
    Result readData(Stream *infile) override;
    // Slot 2, 0x861860: the base's, the database of the game's kind.
    Result readTextData(const char *mapsFile, const char *landsFile, const char *terrainsFile,
                        const char *objectsFile) override;
    // Slot 3, 0x861450: the base's square, but water (or walkable
    // shallows) only on tiles whose neighbours are all level (0x861550).
    bool paintTerrain(int x, int y, int radius, unsigned char terrain) override;
    // Slot 4, 0x861600: the base's, then the rectangle of the line grown by
    // the width and 2 tiles each way given to 0x862260 (with 1 and the terrain).
    bool paintTerrainLine(int x1, int y1, int x2, int y2, int width, unsigned char terrain) override;
    // Slot 6, 0x860dc0: the base's, then the water that is no longer level
    // drained (0x8621b0) and the water's edges mended (0x862260, with 1 and
    // terrain 0) over the line's rectangle (its ends as given) grown by the
    // width, the height (sic) and 2 tiles each way.
    bool paintHeightLine(int x1, int y1, int x2, int y2, int width, unsigned char height) override;
    // Slot 7, 0x860b90: the cliff of a line at a tile, in the tile's cell
    // (of 3 x 3 tiles; none in the map's last row and column of cells).
    // The first of a line is kept; each next cell (in a straight step from
    // the last: a tile in the last's column of tiles keeps its column,
    // else its row) joins the last's cliff to its own by the sides between
    // them. With `remove` the cell's cliff is taken away instead. False for
    // the same cell as the last, or one off the map.
    bool placeCliff(int x, int y, int unk3, bool remove) override;
    // Slot 8, 0x860d30: the cache at +0x5d78 forgotten (all five -1) unless
    // its +0x5d80 and +0x5d84 are the line's first end's cell (a third of
    // its place), then the base's.
    bool placeCliffLine(int x1, int y1, int x2, int y2, int unk5, bool remove) override;
    // Slot 10, 0x860e70: the base's line of copies (slot 9 at each step,
    // the copies' rectangle kept), then over that rectangle grown by a tile
    // (cut to the map): each tile told to the second player's list at +0x58
    // (unless the world is making its map, its +0x78 3), the elevation
    // smoothed twice (8 and 0 as the highest), the water no longer level
    // drained and the water's edges mended (0x862260, with 1 and terrain 0).
    void pasteMapCopyLine(int x1, int y1, int x2, int y2) override;
    // Slot 11, 0x861b00: the random map's making (see RGE_Map's); the seed
    // is the sync log's explicit one, else the game's, else a new one.
    Result generateRandomMap(int width, int height, const FilePath &scriptFile, const FilePath &scenarioFile,
                             const ref_ptr<PlayerMapInfo> &players) override;
    // Slot 14, 0x861850: the base's (a jump to it).
    void setTileSizes() override;

    // 0x861550: whether none of the eight tiles round a tile has a slope
    // (those off the map aside); the tile's own is not looked at.
    bool isLevelAround(int x, int y);
    // 0x861110: the scenario editor's eraser (the game mode 0x7c): the
    // objects of a master class within half the width of a tile deleted.
    bool eraseObjects(int x, int y, short width, unsigned char masterType);
    // 0x8612d0: the eraser along a line.
    bool eraseObjectsLine(int x1, int y1, int x2, int y2, short width, unsigned char masterType);
    // 0x85ff10: the cell's cliff given a side (`value`, or 1 then -1 for
    // 0) and made again, the sides it had (all but `keepSide`'s when that
    // is another, else two others kept when it had two) kept as long as a
    // piece has the shape, the others' cliffs taken off (0x861fb0); the
    // side's value is the result.
    int joinCliff(int cellX, int cellY, int side, int value, int keepSide);
    // 0x8602c0: whether a cliff's piece has the shape.
    bool isCliffShape(CliffSides sides);
    // 0x860310: land next to water in a rectangle made beach (ice and snow
    // ice beach).
    void makeShores(int x1, int y1, int x2, int y2, unsigned char terrain);
    // 0x860ab0: a cell's cliff taken away, its sides off the cliffs next to
    // it first.
    void removeCliff(int cellX, int cellY);
    // 0x861690: the cliff (an object whose master is 0x108 to 0x111) on one
    // of the four middle tiles of a cell, NULL for none or a cell off the
    // map.
    RGE_Static_Object *findCliff(int cellX, int cellY);
    // 0x8617d0: the sides of a cliff by its master and frame (all 0 for
    // none, or no cliff).
    CliffSides cliffSides(RGE_Static_Object *cliff);
    // 0x861940: a cliff's piece for the sides made in a cell for gaia, NULL
    // for no such piece.
    RGE_Static_Object *makeCliff(int cellX, int cellY, CliffSides sides);
    // 0x861fb0: the cliff of the next cell a way made again without the side
    // toward this one.
    void removeCliffSide(int cellX, int cellY, int side);
    // 0x8620e0: the opposite way.
    int oppositeSide(int side);
    // 0x862260: the water's edges round a painted rectangle mended, then
    // its shores made (0x860310).
    void mendWaterEdges(int x1, int y1, int x2, int y2, int unk5, unsigned char terrain);
    // 0x8621b0: each water tile (or walkable shallows) of a rectangle
    // (clipped to the map) whose neighbours are not all level made terrain
    // 0 (setTileTerrain, no object ids).
    void drainUnlevelWater(int x1, int y1, int x2, int y2);
    // 0x862100: the cliff's piece for the four sides (-1 to 2).
    void setCliffPiece(int side0, int side1, int side2, int side3, int master, int frame, int master2, int frame2,
                       float offsetX, float offsetY);

    char unk_0x5d64[0x14];
    // +0x5d78, the cell (of 3 x 3 tiles) the last cliff went in, -1 for
    // none (from the constructor, and when a line of cliffs does not go on
    // from the last)
    int m_lastCellX;
    int m_lastCellY;                    // +0x5d7c
    int m_cellX;                        // +0x5d80, the cell of the last tile asked for
    int m_cellY;                        // +0x5d84
    int m_lastSide;                     // +0x5d88, the side of the last cell the line came in by, -1 for none
    // +0x5d8c, by ((north * 4 + east) * 4 + south) * 4 + west of the rises
    // one more each
    CliffPiece m_cliffPieces[0x100];
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(CliffSides) == 0x4, "");
static_assert(sizeof(CliffPiece) == 0x1c, "");
static_assert(offsetof(TRIBE_Map, m_lastCellX) == 0x5d78, "");
static_assert(offsetof(TRIBE_Map, m_lastSide) == 0x5d88, "");
static_assert(offsetof(TRIBE_Map, m_cliffPieces) == 0x5d8c, "");
static_assert(sizeof(TRIBE_Map) == 0x798c, "");
#endif
