// influencemap.h: a grid of byte values over the map (InfluenceMap, by
// RTTI): one value per tile, kept row by row, with a table of the rows. The
// information AI keeps one of 480 by 480 tiles (TribeInformationAIModule's
// +0xa74).
//
// Original path: not known; influencemap.cpp is provisional (the code,
// 0x7ebf70 on, follows group.cpp's among the old files of src/). The class
// name is from RTTI (its virtual table 0x9e0f44, 1 slot); every other name is
// ours. Partly reconstructed: the constructor and the destructor, a tile's
// value read, set, lowered and raised, a rectangle's, the fill and the
// ceiling, the highest value and the origin, the save. Not reconstructed
// yet: the rest.

#pragma once

#include "engine/result.h"

class Stream;

// 0x28 bytes.
class InfluenceMap {
public:
    // A grid of a width and a height, every tile of a value.
    InfluenceMap(int width, int height, unsigned char value);  // 0x7ebf70
    virtual ~InfluenceMap();                    // slot 0, 0x7ec050 (deleting), 0x7ec020
    // A tile's value lowered by an amount (to 0 at least) when it is
    // below the ceiling (+0x24); 0 for a tile off the grid, else 1.
    int lowerValue(int x, int y, unsigned char amount);    // 0x7ec080
    // The same over a rectangle of tiles (its corners kept on the grid,
    // each against the width); 1.
    int lowerArea(int left, int top, int right, int bottom, unsigned char amount);    // 0x7ec0e0
    // A tile's value raised by an amount when it is below the ceiling, to
    // one below the ceiling at most; 0 for a tile off the grid, else 1.
    int raiseValue(int x, int y, unsigned char amount);    // 0x7ec1b0
    // The same over a rectangle of tiles (its corners kept on the grid,
    // each against the width); 1.
    int raiseArea(int left, int top, int right, int bottom, unsigned char amount);    // 0x7ec220
    // Every tile set to a value; 1.
    int fill(unsigned char value);              // 0x7ec300
    // The value of a tile of the map (the grid's origin taken off; not
    // checked).
    int getValue(int x, int y);                 // 0x7ec700
    // The highest value of the grid's tiles.
    int maxValue();                             // 0x7ec720
    // The grid's part of a saved game: its size, origin and ceiling, then
    // its values row by row, a byte at a time.
    // A saved game's values, what the save writes, into the grid as it is
    // (its size read, not reallocated: the information AI makes its maps
    // first).
    Result load(Stream *stream);                // 0x7ec340
    Result save(Stream *stream);                // 0x7ec7e0
    // The map's tile of the grid's first (+0xc, +0x10) set.
    void setOrigin(int x, int y);               // 0x7ecba0
    // The ceiling (+0x24) set, unless the value is 0.
    void setCeiling(unsigned char value);       // 0x7ecbc0
    // A tile's value set; 0 (and nothing set) for a tile off the grid.
    int setValue(int x, int y, unsigned char value);    // 0x7ecbe0
    // Each tile of a rectangle set to a value; 0 (and none set) when a
    // corner is off the grid, else 1.
    int setArea(int left, int top, int right, int bottom, unsigned char value);   // 0x7ecc20

    int m_width;                // +0x4
    int m_height;               // +0x8
    int m_originX;              // +0xc, the map's column of the grid's first
    int m_originY;              // +0x10, the map's row of the grid's first
    unsigned char *m_values;    // +0x14, width x height, row by row
    unsigned char **m_rows;     // +0x18, the first value of each row
    int unk_0x1c;               // +0x1c
    int unk_0x20;               // +0x20
    unsigned char m_ceiling;     // +0x24, the ceiling: a value at or above it is left as it is (setCeiling)
};

#if AOE2_LAYOUT_CHECKS
#include <stddef.h>
static_assert(offsetof(InfluenceMap, m_values) == 0x14, "");
static_assert(offsetof(InfluenceMap, m_ceiling) == 0x24, "");
static_assert(sizeof(InfluenceMap) == 0x28, "");
#endif
