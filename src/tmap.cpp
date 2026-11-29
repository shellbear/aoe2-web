// tmap.cpp: the map of a game of Age of Empires II (TRIBE_Map, tmap.h).
// Partly reconstructed: the constructor, which the world's slot 25 calls
// when it reads the data file, the destructor, the table of the cliffs'
// pieces, and what the random map's cliffs and lands reach: the painting
// of terrain (slot 3, with its test of a tile's neighbours, 0x861550, and
// slot 4, which mends the water's edges round a line, 0x862260, and makes
// the shores, 0x860310) and the cliffs (slots 7 and 8): each cell of 3 x 3
// tiles holds one cliff object whose piece fits the sides it joins.
//
// Original path: tmap.cpp, the path the file's checks pass (0x861940,
// 0x861b00). The file runs from the constructor (0x85f950) to about
// 0.991 with the logged values passed as temporaries (`+random`, `+explicitSeed`): a
// named local's address given to the log made this build add a frame cookie
// or slot the executable does not have. More notes below.
// the triggers' first function, at 0x8628e0.
//
// Not reconstructed yet: the deleting destructor (0x85fee0, the
// compiler's) and the virtual functions the header lists without a comment.

#include "tmap.h"

#include <math.h>

#include "game/randommap/randommapscriptcontroller.h"
#include "game/randommap/rmm_tdbc.h"

#include "engine/core/refcounted.h"
#include "engine/result.h"
#include <algorithm>
#include "keptoutofline.h"

#include "Decomp/Placeholders.h"
#include "game/baseworld.h"
#include "game/basegame.h"
#include "game/campaign/scenarioserver.h"
#include "game/dlc/gamedataset.h"
#include "game/filetypes/scenario/scenariofiletype.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "playermapinfo.h"
#include "terrain.h"
#include "stat_obj.h"
#include "masterobject.h"
#include "game/world/worldplayer.h"
#include "game/world.h"

// 0x85f950
// 0.91 for one inlining decision only: in the inlined Result::operator= the
// executable calls the out-of-line copy of std::shared_ptr<Result::
// FailureInfo>::operator= (0x452250), where this compiler inlines it (see
// RGE_Map's constructor, map.cpp).
TRIBE_Map::TRIBE_Map(Result *result, int terrainCount, unsigned int terrainTableSize, Stream *infile,
                     std::vector<ref_ptr<RefCounted>> *sounds, bool setup)
    : RGE_Map(result, terrainCount, terrainTableSize, infile, sounds, false)
{
    if (setup) {
        *result = TRIBE_Map::readData(infile);
        if (result->failure)
            return;
    }
    m_lastCellX = -1;
    m_lastCellY = -1;
    m_cellX = -1;
    m_cellY = -1;
    CliffPiece *slope = m_cliffPieces;
    for (int i = 0; i < 0x100; i++, slope++) {
        slope->m_offsetX = 0;
        slope->m_offsetY = 0;
        *(int *)&slope->m_sides = 0;
        slope->m_master = -1;
        slope->m_frame = -1;
        slope->m_master2 = -1;
        slope->m_frame2 = -1;
    }
    setCliffPiece(1, 0, 0, 0, 0x108, 0x10, -1, -1, 1.5f, 1.5f);
    setCliffPiece(0, 1, 0, 0, 0x108, 0x12, -1, -1, 1.5f, 1.5f);
    setCliffPiece(0, 0, 1, 0, 0x108, 0x11, -1, -1, 1.5f, 1.5f);
    setCliffPiece(0, 0, 0, 1, 0x108, 0x13, -1, -1, 1.5f, 1.5f);
    setCliffPiece(-1, 0, 0, 0, 0x10a, 0x14, -1, -1, 1.5f, 1.5f);
    setCliffPiece(0, -1, 0, 0, 0x109, 0x16, -1, -1, 1.5f, 1.5f);
    setCliffPiece(0, 0, -1, 0, 0x10a, 0x15, -1, -1, 1.5f, 1.5f);
    setCliffPiece(0, 0, 0, -1, 0x109, 0x17, -1, -1, 1.5f, 1.5f);
    setCliffPiece(-1, 1, 0, 0, 0x10e, 0, -1, -1, 1.5f, 2.0f);
    setCliffPiece(0, -1, -1, 0, 0x110, 9, -1, -1, 1.0f, 2.0f);
    setCliffPiece(0, 0, 1, -1, 0x10c, 6, -1, -1, 1.0f, 1.5f);
    setCliffPiece(1, 0, 0, 1, 0x108, 3, -1, -1, 1.5f, 1.5f);
    setCliffPiece(1, -1, 0, 0, 0x10b, 0xc, -1, -1, 2.0f, 1.5f);
    setCliffPiece(0, 1, 1, 0, 0x108, 0xf, -1, -1, 1.5f, 1.5f);
    setCliffPiece(0, 0, -1, 1, 0x10d, 0xe, -1, -1, 1.5f, 1.0f);
    setCliffPiece(-1, 0, 0, -1, 0x10f, 0xd, -1, -1, 2.0f, 1.0f);
    setCliffPiece(1, 0, 1, 0, 0x108, 4, 0x108, 5, 1.5f, 1.5f);
    setCliffPiece(0, 1, 0, 1, 0x108, 1, 0x108, 2, 1.5f, 1.5f);
    setCliffPiece(-1, 0, -1, 0, 0x10a, 0xb, 0x10a, 10, 1.5f, 1.5f);
    setCliffPiece(0, -1, 0, -1, 0x109, 8, 0x109, 7, 1.5f, 1.5f);
}

// 0x85fe40, 0x85fee0 (deleting)
TRIBE_Map::~TRIBE_Map()
{
}

// 0x85fe90
// The script controller's destructor (the base's, game/randommap/
// randommapscriptcontroller.h), kept out of line for the unwinding of slot
// 11 (0x861b00), whose controller is a local.
KEPT_OUT_OF_LINE_CALLED(TRIBE_RMM_Script_Controller::~TRIBE_RMM_Script_Controller);

// 0x85ff10
int TRIBE_Map::joinCliff(int cellX, int cellY, int side, int value, int keepSide)
{
    RGE_Static_Object *cliff = findCliff(cellX, cellY);
    CliffSides sides = cliffSides(cliff);
    int first = -1;
    int second = -1;
    int firstValue = 0;
    int secondValue = 0;
    if (sides.m_side[side] != 0) {
        if (value == 0)
            return sides.m_side[side];
        if (value == sides.m_side[side])
            return value;
    }
    if (cliff != NULL) {
        if (m_world->m_gameState != 3) {
            for (int i = -1; i < 2; i++) {
                for (int j = -1; j < 2; j++)
                    m_world->m_players[1]->m_mapChangedTiles.add((int)cliff->m_x + i, (int)cliff->m_y + j);
            }
        }
        delete cliff;
    }
    int kept = keepSide != side ? keepSide : -1;
    if (kept >= 0) {
        for (int i = 0; i < 4; i++) {
            if (i != kept) {
                removeCliffSide(cellX, cellY, i);
                sides.m_side[i] = 0;
            }
        }
    } else {
        int count = 0;
        if (sides.m_side[0] != 0 && side != 0)
            count = 1;
        if (sides.m_side[1] != 0 && side != 1)
            count++;
        if (sides.m_side[2] != 0 && side != 2)
            count++;
        if (sides.m_side[3] != 0 && side != 3)
            count++;
        if (count == 2) {
            for (int i = 0; i < 4; i++) {
                if (sides.m_side[i] != 0 && i != side) {
                    int other = sides.m_side[i];
                    sides.m_side[i] = 0;
                    if (first < 0) {
                        first = i;
                        firstValue = other;
                    } else {
                        second = i;
                        secondValue = other;
                    }
                }
            }
        }
    }
    if (value != 0) {
        sides.m_side[side] = (char)value;
        if (first > -1) {
            sides.m_side[first] = (char)firstValue;
            if (!isCliffShape(sides)) {
                sides.m_side[first] = 0;
                removeCliffSide(cellX, cellY, first);
            }
        }
        if (second > -1) {
            sides.m_side[second] = (char)secondValue;
            if (!isCliffShape(sides)) {
                sides.m_side[second] = 0;
                removeCliffSide(cellX, cellY, second);
            }
        }
        if (!isCliffShape(sides)) {
            for (int i = 0; i < 4; i++) {
                if (i != side && sides.m_side[i] != 0) {
                    removeCliffSide(cellX, cellY, i);
                    sides.m_side[i] = 0;
                }
            }
        }
    } else {
        // The side tried high one way, then the other; a kept side's
        // cliff stays, the others' are taken off.
        bool joined = false;
        sides.m_side[side] = 1;
        value = 1;
        if (first > -1) {
            sides.m_side[first] = (char)firstValue;
            if (isCliffShape(sides)) {
                joined = true;
                firstValue = 0;
            } else {
                sides.m_side[first] = 0;
            }
        }
        if (!joined && second > -1) {
            sides.m_side[second] = (char)secondValue;
            if (isCliffShape(sides)) {
                joined = true;
                secondValue = 0;
            } else {
                sides.m_side[second] = 0;
            }
        }
        if (!joined && !isCliffShape(sides)) {
            sides.m_side[side] = -1;
            value = -1;
            if (first > -1) {
                sides.m_side[first] = (char)firstValue;
                if (isCliffShape(sides)) {
                    joined = true;
                    firstValue = 0;
                } else {
                    sides.m_side[first] = 0;
                }
            }
            if (!joined && second > -1) {
                sides.m_side[second] = (char)secondValue;
                if (isCliffShape(sides)) {
                    joined = true;
                    secondValue = 0;
                } else {
                    sides.m_side[second] = 0;
                }
            }
            if (!joined && !isCliffShape(sides)) {
                for (int i = 0; i < 4; i++) {
                    if (i != side && sides.m_side[i] != 0) {
                        removeCliffSide(cellX, cellY, i);
                        sides.m_side[i] = 0;
                    }
                }
            }
        }
        if (firstValue != 0)
            removeCliffSide(cellX, cellY, first);
        if (secondValue != 0)
            removeCliffSide(cellX, cellY, second);
    }
    makeCliff(cellX, cellY, sides);
    return value;
}

// 0x8602c0
bool TRIBE_Map::isCliffShape(CliffSides sides)
{
    return m_cliffPieces[(((sides.m_side[0] + 1) * 4 + sides.m_side[1] + 1) * 4 + sides.m_side[2] + 1) * 4 +
                         sides.m_side[3] + 1]
               .m_master >= 0;
}

// 0x860310
// The shores of the rectangle (clipped to the map; `terrain` is not read):
// ice next to water that makes a shore (isWaterCoastal) on any of its eight
// sides becomes ice beach (37), and so does snow; a beach does when snow is
// next to it (the water next to it is looked at, but not used); other land
// next to such water becomes beach (2). Water is left alone.
void TRIBE_Map::makeShores(int x1, int y1, int x2, int y2, unsigned char terrain)
{
    int fromX = x1;
    if (fromX < 0)
        fromX = 0;
    int maxX = m_width - 1;
    int maxY = m_height - 1;
    int fromY = y1;
    if (fromY < 0)
        fromY = 0;
    if (x2 >= m_width)
        x2 = maxX;
    if (y2 >= m_height)
        y2 = maxY;
    for (int y = fromY; y <= y2; y++) {
        for (int x = fromX; x <= x2; x++) {
            Terrain *here = getTerrainAt(x, y);
            if (here->isIce()) {
                bool shore = false;
                if ((y > 0 && getTerrainAt(x, y - 1)->isWaterCoastal()) ||
                    (y < maxY && getTerrainAt(x, y + 1)->isWaterCoastal()) ||
                    (x > 0 && (getTerrainAt(x - 1, y)->isWaterCoastal() ||
                               (y > 0 && getTerrainAt(x - 1, y - 1)->isWaterCoastal()) ||
                               (y < maxY && getTerrainAt(x - 1, y + 1)->isWaterCoastal()))))
                    shore = true;
                if (x < maxX && (getTerrainAt(x + 1, y)->isWaterCoastal() ||
                                 (y > 0 && getTerrainAt(x + 1, y - 1)->isWaterCoastal()) ||
                                 (y < maxY && getTerrainAt(x + 1, y + 1)->isWaterCoastal())))
                    shore = true;
                if (shore)
                    setTileTerrain(m_world, x, y, 37, 0, 0);
            } else if (here->isBeach()) {
                bool water = false;
                bool snow = false;
                if ((y > 0 && getTerrainAt(x, y - 1)->isWaterCoastal()) ||
                    (y < maxY && getTerrainAt(x, y + 1)->isWaterCoastal()))
                    water = true;
                if ((y > 0 && getTerrainAt(x, y - 1)->isSnow()) || (y < maxY && getTerrainAt(x, y + 1)->isSnow()))
                    snow = true;
                if (x > 0) {
                    if (getTerrainAt(x - 1, y)->isWaterCoastal() ||
                        (y > 0 && getTerrainAt(x - 1, y - 1)->isWaterCoastal()) ||
                        (y < maxY && getTerrainAt(x - 1, y + 1)->isWaterCoastal()))
                        water = true;
                    if (getTerrainAt(x - 1, y)->isSnow() || (y > 0 && getTerrainAt(x - 1, y - 1)->isSnow()) ||
                        (y < maxY && getTerrainAt(x - 1, y + 1)->isSnow()))
                        snow = true;
                }
                if (x < maxX) {
                    if (getTerrainAt(x + 1, y)->isWaterCoastal() ||
                        (y > 0 && getTerrainAt(x + 1, y - 1)->isWaterCoastal()) ||
                        (y < maxY && getTerrainAt(x + 1, y + 1)->isWaterCoastal()))
                        water = true;
                    if (getTerrainAt(x + 1, y)->isSnow() || (y > 0 && getTerrainAt(x + 1, y - 1)->isSnow()) ||
                        (y < maxY && getTerrainAt(x + 1, y + 1)->isSnow()))
                        snow = true;
                }
                if (snow)
                    setTileTerrain(m_world, x, y, 37, 0, 0);
            } else if (here->isSnow()) {
                bool shore = false;
                if ((y > 0 && getTerrainAt(x, y - 1)->isWaterCoastal()) ||
                    (y < maxY && getTerrainAt(x, y + 1)->isWaterCoastal()))
                    shore = true;
                if (x > 0 && (getTerrainAt(x - 1, y)->isWaterCoastal() ||
                              (y > 0 && getTerrainAt(x - 1, y - 1)->isWaterCoastal()) ||
                              (y < maxY && getTerrainAt(x - 1, y + 1)->isWaterCoastal())))
                    shore = true;
                if (x < maxX && (getTerrainAt(x + 1, y)->isWaterCoastal() ||
                                 (y > 0 && getTerrainAt(x + 1, y - 1)->isWaterCoastal()) ||
                                 (y < maxY && getTerrainAt(x + 1, y + 1)->isWaterCoastal())))
                    shore = true;
                if (shore)
                    setTileTerrain(m_world, x, y, 37, 0, 0);
            } else if (!here->isWaterBody()) {
                bool shore = false;
                if ((y > 0 && getTerrainAt(x, y - 1)->isWaterCoastal()) ||
                    (y < maxY && getTerrainAt(x, y + 1)->isWaterCoastal()))
                    shore = true;
                if (x > 0 && (getTerrainAt(x - 1, y)->isWaterCoastal() ||
                              (y > 0 && getTerrainAt(x - 1, y - 1)->isWaterCoastal()) ||
                              (y < maxY && getTerrainAt(x - 1, y + 1)->isWaterCoastal())))
                    shore = true;
                if (x < maxX && (getTerrainAt(x + 1, y)->isWaterCoastal() ||
                                 (y > 0 && getTerrainAt(x + 1, y - 1)->isWaterCoastal()) ||
                                 (y < maxY && getTerrainAt(x + 1, y + 1)->isWaterCoastal())))
                    shore = true;
                if (shore)
                    setTileTerrain(m_world, x, y, 2, 0, 0);
            }
        }
    }
}

// 0x860850
Result TRIBE_Map::readData(Stream *infile)
{
    Result result;
    m_randomMap = new TRIBE_RMM_Database_Controller(&result, infile);
    {
        Result checked = result;
        if (checked.failure)
            return checked;
        checked.inspected = true;
    }
    return Result();
}

// 0x860ab0
void TRIBE_Map::removeCliff(int cellX, int cellY)
{
    RGE_Static_Object *cliff = findCliff(cellX, cellY);
    if (cliff == NULL)
        return;
    CliffSides sides = cliffSides(cliff);
    for (int i = 0; i < 4; i++) {
        if (sides.m_side[i] != 0)
            removeCliffSide(cellX, cellY, i);
    }
    if (m_world->m_gameState != 3) {
        for (int i = -1; i < 2; i++) {
            for (int j = -1; j < 2; j++)
                m_world->m_players[1]->m_mapChangedTiles.add((int)cliff->m_x + i, (int)cliff->m_y + j);
        }
    }
    delete cliff;
}

// 0x860b90
bool TRIBE_Map::placeCliff(int x, int y, int unk3, bool remove)
{
    int cellX = x / 3;
    int cellY = y / 3;
    if (RGE_Map::placeCliff(x, y, unk3, remove))
        return true;
    int lastX = m_lastCellX;
    m_cellX = cellX;
    m_cellY = cellY;
    if ((lastX == cellX && m_lastCellY == cellY) || cellX * 3 + 2 >= m_width || cellY * 3 + 2 >= m_height ||
        cellX < 0 || cellY < 0)
        return false;
    if (lastX != -1 && m_lastCellY != -1) {
        y -= m_lastCellY * 3;
        x -= lastX * 3;
        if ((unsigned int)x <= 2) {
            if ((unsigned int)y <= 2)
                return false;
            cellX = lastX;
        } else {
            cellY = m_lastCellY;
        }
    }
    if (cellX == lastX && cellY == m_lastCellY)
        return true;
    if (remove) {
        removeCliff(cellX, cellY);
        return true;
    }
    if (lastX == -1) {
        m_lastCellX = cellX;
        m_lastCellY = cellY;
        m_lastSide = -1;
        return true;
    }
    int side;
    if (lastX < cellX)
        side = 0;
    else if (lastX > cellX)
        side = 2;
    else {
        side = 3;
        if (m_lastCellY < cellY)
            side = 1;
    }
    int value = joinCliff(lastX, m_lastCellY, side, 0, m_lastSide);
    int back = oppositeSide(side);
    m_lastCellY = cellY;
    m_lastSide = back;
    m_lastCellX = cellX;
    joinCliff(cellX, cellY, back, value, -1);
    return true;
}

// 0x860d30
bool TRIBE_Map::placeCliffLine(int x1, int y1, int x2, int y2, int unk5, bool remove)
{
    if (m_cellX != x1 / 3 || m_cellY != y1 / 3) {
        m_lastCellX = -1;
        m_lastCellY = -1;
        m_cellX = -1;
        m_cellY = -1;
        m_lastSide = -1;
    }
    RGE_Map::placeCliffLine(x1, y1, x2, y2, unk5, remove);
    return true;
}

// 0x860dc0
// 0.905 (the corners written into the arguments as the
// executable does, the larger end swapped into x2 and y2): the calls, their
// arguments and the tests match the executable's; it keeps the right edge
// in the height's argument slot (registers and scheduling only).
bool TRIBE_Map::paintHeightLine(int x1, int y1, int x2, int y2, int width, unsigned char height)
{
    RGE_Map::paintHeightLine(x1, y1, x2, y2, width, height);
    if (x1 < x2) {
        x1 -= height + width;
    } else {
        int end = x1;
        x1 = x2 - height - width;
        x2 = end;
    }
    int right = height + x2 + width;
    if (y1 < y2) {
        y1 -= height + width;
    } else {
        int end = y1;
        y1 = y2 - height - width;
        y2 = end;
    }
    int bottom = width + 2 + y2 + height;
    drainUnlevelWater(x1 - 2, y1 - 2, right + 2, bottom);
    mendWaterEdges(x1 - 2, y1 - 2, right + 2, bottom, 1, 0);
    return true;
}

// 0x860e70
// 0.989 (std::max for the clipped start, lever
// o): the calls, their arguments, the tests and the stores match the
// executable's in order; registers and frame slots differ (the base's
// line is 0.997).
// Each bound computed first, then cut (`v = e; if (v < 0) v = 0;`).
void TRIBE_Map::pasteMapCopyLine(int x1, int y1, int x2, int y2)
{
    int minX = x1;
    int maxX = x1;
    int minY = y1;
    int maxY = y1;
    int fromX = x1;
    if (fromX < 0)
        fromX = 0;
    if (x2 >= m_width)
        x2 = m_width - 1;
    int fromY = y1;
    if (fromY < 0)
        fromY = 0;
    if (y2 >= m_height)
        y2 = m_height - 1;
    double dx = x2 - fromX;
    double dy = y2 - fromY;
    int steps = (int)sqrt(dy * dy + dx * dx);
    double stepX = dx / steps;
    double stepY = dy / steps;
    double x = fromX;
    double y = fromY;
    pasteMapCopy(fromX, fromY, &minX, &minY, &maxX, &maxY);
    for (; steps > 0; steps--) {
        y += stepY;
        x += stepX;
        pasteMapCopy((int)x, (int)y, &minX, &minY, &maxX, &maxY);
    }
    if (x != x2 || y != y2)
        pasteMapCopy(x2, y2, &minX, &minY, &maxX, &maxY);
    minX--;
    minY--;
    if (minX < 0)
        minX = 0;
    maxX++;
    maxY++;
    if (minY < 0)
        minY = 0;
    if (maxX >= m_width)
        maxX = m_width - 1;
    if (maxY >= m_height)
        maxY = m_height - 1;
    if (m_world->m_gameState != 3) {
        for (int j = minY; j <= maxY; j++) {
            for (int i = minX; i <= maxX; i++)
                m_world->m_players[1]->m_mapChangedTiles.add(i, j);
        }
    }
    smoothElevation(minX, minY, maxX, maxY, 8);
    smoothElevation(minX, minY, maxX, maxY, 0);
    drainUnlevelWater(minX, minY, maxX, maxY);
    mendWaterEdges(minX, minY, maxX, maxY, 1, 0);
}

// 0x861110
// The scenario editor's eraser at a tile: each object of the master class
// over the tiles 6 more than half the width round it (cut to the map)
// whose footprint (its master's radii) comes nearer than half the width to
// the tile's middle on both axes is deleted; true. The distances'
// absolute values are the compiler's mask (andps) of a conditional
// negation. 0.903 (each bound cut to the map after it is computed;
// each object read from the tile
// at each use, lever m; two attempts): the bounds, the loops, the tests and
// the deletes follow the executable's; it computes the bounds in another
// order and keeps them in other slots (registers and frame only).
bool TRIBE_Map::eraseObjects(int x, int y, short width, unsigned char masterType)
{
    int half = width / 2;
    int fromY = y - half - 6;
    int toY = y + 6 + half;
    float reach = (float)width / 2.0f;
    int toX = x + 6 + half;
    int fromX = x - half - 6;
    int left = fromX;
    if (left < 0)
        left = 0;
    int right = toX;
    if (right >= m_width)
        right = m_width - 1;
    int bottom = toY;
    if (bottom >= m_height)
        bottom = m_height - 1;
    int top = fromY;
    if (top < 0)
        top = 0;
    float middleX = (float)x + 0.5f;
    float middleY = (float)y + 0.5f;
    for (int j = top; j <= bottom; j++) {
        for (int i = left; i <= right; i++) {
            RGE_Tile *tile = &m_tileRows[j][i];
            for (int k = 0; k < tile->m_objectCount;) {
                RGE_Master_Static_Object *master = tile->m_objectArray[k]->m_master;
                if (master->m_masterType != masterType) {
                    k++;
                    continue;
                }
                float dx = middleX - tile->m_objectArray[k]->m_x;
                float dy = middleY - tile->m_objectArray[k]->m_y;
                dx = dx < 0.0f ? -dx : dx;
                dy = dy < 0.0f ? -dy : dy;
                dx = dx < master->m_radiusX ? 0.0f : dx - master->m_radiusX;
                dy = dy < master->m_radiusY ? 0.0f : dy - master->m_radiusY;
                if (reach > dx && reach > dy)
                    delete tile->m_objectArray[k];
                else
                    k++;
            }
        }
    }
    return true;
}

// 0x8612d0
// The eraser along a line (as RGE_Map's paintTerrainLine, at the whole
// width): at the first end, each step and the second end.
bool TRIBE_Map::eraseObjectsLine(int x1, int y1, int x2, int y2, short width, unsigned char masterType)
{
    int fromX = x1;
    if (fromX < 0)
        fromX = 0;
    if (x2 >= m_width)
        x2 = m_width - 1;
    int fromY = y1;
    if (fromY < 0)
        fromY = 0;
    if (y2 >= m_height)
        y2 = m_height - 1;
    double dx = x2 - fromX;
    double dy = y2 - fromY;
    int steps = (int)sqrt(dy * dy + dx * dx);
    double stepX = dx / steps;
    double stepY = dy / steps;
    double x = fromX;
    double y = fromY;
    eraseObjects(fromX, fromY, width, masterType);
    for (; steps > 0; steps--) {
        y += stepY;
        x += stepX;
        eraseObjects((int)x, (int)y, width, masterType);
    }
    if (x != x2 || y != y2)
        eraseObjects(x2, y2, width, masterType);
    return true;
}

// 0x861450
// 0.938 with the left's floor as
// `fromX >= 0 ? fromX : 0`.
// Each bound computed first, then cut to the
// map; the bounds, the test of the terrain, the loops and
// the calls follow the executable's; it reuses the arguments' slots for the
// bounds and picks the other operand of each bound's cmov (registers only),
// as RGE_Map's (map.cpp).
bool TRIBE_Map::paintTerrain(int x, int y, int radius, unsigned char terrain)
{
    int fromX = x - radius;
    fromX = fromX >= 0 ? fromX : 0;
    int toX = x + radius;
    if (toX >= m_width)
        toX = m_width - 1;
    int fromY = y - radius;
    if (fromY < 0)
        fromY = 0;
    int toY = y + radius;
    if (toY >= m_height)
        toY = m_height - 1;
    if (g_terrains[terrain].pointer->isWaterBody()) {
        for (int j = fromY; j <= toY; j++) {
            for (int i = fromX; i <= toX; i++) {
                if (isLevelAround(i, j))
                    setTileTerrain(m_world, i, j, terrain, 0, 0);
            }
        }
    } else {
        for (int j = fromY; j <= toY; j++) {
            for (int i = fromX; i <= toX; i++)
                setTileTerrain(m_world, i, j, terrain, 0, 0);
        }
    }
    return true;
}

// 0x861550
bool TRIBE_Map::isLevelAround(int x, int y)
{
    RGE_Tile *tile = &m_tileRows[y][x];
    if (x > 0 && tile[-1].m_type != 0)
        return false;
    if (x < m_width - 1 && tile[1].m_type != 0)
        return false;
    if (y > 0) {
        RGE_Tile *above = tile - m_width;
        if (above->m_type != 0 || (x > 0 && above[-1].m_type != 0) || (x < m_width - 1 && above[1].m_type != 0))
            return false;
    }
    if (y < m_height - 1) {
        if (tile[m_width].m_type != 0 || (x > 0 && tile[m_width - 1].m_type != 0) ||
            (x < m_width - 1 && tile[m_width + 1].m_type != 0))
            return false;
    }
    return true;
}

// 0x861600
// 0.90: the calls and their arguments follow the executable's; the
// executable keeps the first corner in its frame and takes each lesser end
// less width apart (registers and scheduling).
bool TRIBE_Map::paintTerrainLine(int x1, int y1, int x2, int y2, int width, unsigned char terrain)
{
    RGE_Map::paintTerrainLine(x1, y1, x2, y2, width, terrain);
    mendWaterEdges((x1 >= x2 ? x2 : x1) - width - 2, (y1 >= y2 ? y2 : y1) - width - 2, (x1 >= x2 ? x1 : x2) + 2 + width,
                 (y1 >= y2 ? y1 : y2) + 2 + width, 1, terrain);
    return true;
}

// 0x861690
// 0.905 (each tile's column written as `cellX * 3 + 1`,
// `+ 2`: the executable multiplies the cell by the three tiles' size once):
// the tiles, the tests and their order follow the executable's; it reads
// the second row only after the first loop and indexes the objects where
// this compiler steps a pointer (the rows read at each loop: 0.767, 0.819;
// registers and frame only). The row table kept in a local
// and the second row read after the first loop, as the executable does,
// 0.871 (the pointer stepping stays): the two rows stay read first.
RGE_Static_Object *TRIBE_Map::findCliff(int cellX, int cellY)
{
    if (cellX * 3 + 2 <= m_width && cellY * 3 + 2 <= m_height) {
        // The four middle tiles, by columns.
        RGE_Tile *row1 = m_tileRows[cellY * 3 + 1];
        RGE_Tile *row2 = m_tileRows[cellY * 3 + 2];
        for (int i = 0; i < row1[cellX * 3 + 1].m_objectCount; i++) {
            RGE_Static_Object *object = row1[cellX * 3 + 1].m_objectArray[i];
            if (object->m_master->m_id >= 0x108 && object->m_master->m_id <= 0x111)
                return object;
        }
        for (int i = 0; i < row2[cellX * 3 + 1].m_objectCount; i++) {
            RGE_Static_Object *object = row2[cellX * 3 + 1].m_objectArray[i];
            if (object->m_master->m_id >= 0x108 && object->m_master->m_id <= 0x111)
                return object;
        }
        for (int i = 0; i < row1[cellX * 3 + 2].m_objectCount; i++) {
            RGE_Static_Object *object = row1[cellX * 3 + 2].m_objectArray[i];
            if (object->m_master->m_id >= 0x108 && object->m_master->m_id <= 0x111)
                return object;
        }
        for (int i = 0; i < row2[cellX * 3 + 2].m_objectCount; i++) {
            RGE_Static_Object *object = row2[cellX * 3 + 2].m_objectArray[i];
            if (object->m_master->m_id >= 0x108 && object->m_master->m_id <= 0x111)
                return object;
        }
    }
    return NULL;
}

// 0x8617d0
// 0.956 (the four sides cleared one by one, kept
// in the frame as the executable does, and the frame's byte read once
// before the walk). The tests and the copies follow the executable's.
CliffSides TRIBE_Map::cliffSides(RGE_Static_Object *cliff)
{
    CliffSides sides;
    sides.m_side[0] = 0;
    sides.m_side[1] = 0;
    sides.m_side[2] = 0;
    sides.m_side[3] = 0;
    if (cliff != NULL) {
        int frame = cliff->m_frame;
        int id = cliff->m_master->m_id;
        CliffPiece *piece = m_cliffPieces;
        for (int i = 0; i < 0x100; i++, piece++) {
            if ((piece->m_master == id && piece->m_frame == frame) ||
                (piece->m_master2 == id && piece->m_frame2 == frame))
                return m_cliffPieces[i].m_sides;
        }
    }
    return sides;
}

// 0x861850
void TRIBE_Map::setTileSizes()
{
    RGE_Map::setTileSizes();
}

// 0x861860
Result TRIBE_Map::readTextData(const char *mapsFile, const char *landsFile, const char *terrainsFile,
                               const char *objectsFile)
{
    m_randomMap = new TRIBE_RMM_Database_Controller(landsFile, terrainsFile, objectsFile, mapsFile);
    return Result();
}

// 0x861940
RGE_Static_Object *TRIBE_Map::makeCliff(int cellX, int cellY, CliffSides sides)
{
    int index = (((sides.m_side[0] + 1) * 4 + sides.m_side[1] + 1) * 4 + sides.m_side[2] + 1) * 4 + sides.m_side[3] + 1;
    float x = (float)(cellX * 3) + m_cliffPieces[index].m_offsetX;
    float y = (float)(cellY * 3) + m_cliffPieces[index].m_offsetY;
    int master;
    int frame;
    if (m_cliffPieces[index].m_master2 > -1 && debug_rand(__FILE__, __LINE__) * 2 > 0x7fff) { // :675
        master = m_cliffPieces[index].m_master2;
        frame = m_cliffPieces[index].m_frame2;
    } else {
        master = m_cliffPieces[index].m_master;
        frame = m_cliffPieces[index].m_frame;
    }
    if (master < 0)
        return NULL;
    RGE_Static_Object *cliff = m_world->m_players[0]->createObject(master, x, y, 0.0f, 0);
    if (m_world->m_gameState != 3) {
        for (int i = -1; i < 2; i++) {
            for (int j = -1; j < 2; j++)
                m_world->m_players[1]->m_mapChangedTiles.add((int)x + i, (int)y + j);
        }
    }
    if (cliff != NULL)
        cliff->m_frame = (unsigned char)frame;
    static_cast<World *>(m_world)->clearUnderObject(WorldPlayerIndexIncludingGaia(0), (short)master, x, y, true);
    return cliff;
}

// 0x861b00
// 0.83 (the SyncLogger lines' numbers as the executable's): the calls, their arguments, tests and order follow the
// executable's; the frame's slots differ (the executable keeps the explicit
// seed and later the scenario in one slot).
// The world's state is 3 while the map is made. The seed is set twice,
// before and after the empty map is made; the scenario's and the
// controller's failures are the result, the state left at 3 then.
Result TRIBE_Map::generateRandomMap(int width, int height, const FilePath &scriptFile, const FilePath &scenarioFile,
                                    const ref_ptr<PlayerMapInfo> &players)
{
    int state = m_world->m_gameState;
    m_world->m_gameState = 3;
    int seed = g_game->getRandomSeedMap();
    int explicitSeed = g_syncLogger->m_explicitMapRandomSeed;
    if (explicitSeed >= 0) {
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 13, // :125
                                       "Using explicity random seed %d for map from SyncLogger settings",
                                       +explicitSeed);
        seed = explicitSeed;
    } else if (seed == -1) {
        seed = debug_rand(__FILE__, __LINE__); // :130
    }
    g_game->saveRandomSeedMap(seed);
    FUN_0044a090(g_debuggingLog, "Random Map Seed = %d", seed);
    if (width < 0)
        width = m_width;
    if (height < 0)
        height = m_height;
    debug_srand(__FILE__, __LINE__, seed); // :147
    newFilledMap(NULL, m_world, 0, width, height, players.pointer->getPlayerCount());
    debug_srand(__FILE__, __LINE__, seed); // :156
    if (scenarioFile.m_fileName.Length() != 0) {
        ref_ptr<RefCounted> scenario;
        {
            const Result result = g_scenarioFileType.pointer->readScenario(&scenario, scenarioFile);
            if (!result)
                return result;
        }
        {
            // The scenario read is the server the world loads.
            const Result result = m_world->loadScenario(reinterpret_cast<ref_ptr<ScenarioServer> &>(scenario), true);
            if (!result)
                return result;
        }
    }
    TRIBE_RMM_Script_Controller controller(scriptFile);
    {
        const Result result = controller.generate(players);
        if (!result)
            return result;
    }
    if (g_syncLogger->FUN_0076bc60(13))
        controller.logSettings(m_world->m_dlcOptions.pointer->m_dataSet.pointer->m_randomMapList);
    if (g_syncLogger->FUN_0076bc60(2)) {
        int random = debug_rand(__FILE__, __LINE__); // :178
        g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 2, // :178
                                   "After Random Map Generation random number is %d", +random);
    }
    m_world->m_gameState = state;
    return Result();
}

// 0x861fb0
// The sides are assigned from the returned copy, not built in place: the
// executable has no stack cookie (1.000).
void TRIBE_Map::removeCliffSide(int cellX, int cellY, int side)
{
    switch (side) {
    case 0:
        cellX++;
        if (cellX >= m_width)
            return;
        break;
    case 1:
        cellY++;
        if (cellY >= m_height)
            return;
        break;
    case 2:
        if (cellX <= 0)
            return;
        cellX--;
        break;
    case 3:
        if (cellY <= 0)
            return;
        cellY--;
        break;
    }
    RGE_Static_Object *cliff = findCliff(cellX, cellY);
    CliffSides sides;
    sides = cliffSides(cliff);
    if (cliff == NULL)
        return;
    if (m_world->m_gameState != 3) {
        for (int i = -1; i < 2; i++) {
            for (int j = -1; j < 2; j++)
                m_world->m_players[1]->m_mapChangedTiles.add((int)cliff->m_x + i, (int)cliff->m_y + j);
        }
    }
    delete cliff;
    sides.m_side[oppositeSide(side)] = 0;
    makeCliff(cellX, cellY, sides);
}

// 0x8620e0
int TRIBE_Map::oppositeSide(int side)
{
    return side + 2 < 4 ? side + 2 : side - 2;
}

// 0x8621b0
void TRIBE_Map::drainUnlevelWater(int x1, int y1, int x2, int y2)
{
    int fromX = x1;
    if (fromX < 0)
        fromX = 0;
    int fromY = y1;
    if (fromY < 0)
        fromY = 0;
    if (x2 >= m_width)
        x2 = m_width - 1;
    if (y2 >= m_height)
        y2 = m_height - 1;
    for (int y = fromY; y <= y2; y++) {
        for (int x = fromX; x <= x2; x++) {
            if (getTerrainAt(x, y)->isWaterBody() && !isLevelAround(x, y))
                setTileTerrain(m_world, x, y, 0, 0, 0);
        }
    }
}

// 0x862260
// The water's edges of a rectangle (clipped to the map) mended after
// `terrain` is painted: the rectangle grows by a tile each way, then two
// passes over it look at each tile that is not water (or walkable
// shallows) and at the water round it: the first finds a tile between
// water on two opposite sides, the second a tile whose diagonal water
// does not join its other water. Such a tile becomes the terrain when it
// is water and its eight neighbours are level, else the water round it
// becomes the terrain. Until a pass of both changes nothing; then the
// rectangle's shores (0x860310) and its tiles made again (0x83f280).
// `unk5` is not read.
void TRIBE_Map::mendWaterEdges(int x1, int y1, int x2, int y2, int unk5, unsigned char terrain)
{
    short width = (short)m_width;
    short upLeftOffset = -width - 1;
    short upOffset = -width;
    short upRightOffset = 1 - width;
    short downOffset = width;
    if (x1 < 0)
        x1 = 0;
    if (y1 < 0)
        y1 = 0;
    if (x2 >= m_width)
        x2 = m_width - 1;
    if (y2 >= m_height)
        y2 = m_height - 1;
    bool changed;
    do {
        changed = false;
        if (x1 > 0)
            x1--;
        if (y1 > 0)
            y1--;
        if (x2 < m_width - 1)
            x2++;
        if (y2 < m_height - 1)
            y2++;
        for (int pass = 0; pass < 2; pass++) {
            for (int y = y1; y <= y2; y++) {
                RGE_Tile *tile = &m_tileRows[y][x1];
                for (int x = x1; x <= x2; x++, tile++) {
                    if (g_terrains[tile->m_terrain].pointer->isWaterBody())
                        continue;
                    short upLeft = 0;
                    short upRight = 0;
                    short downLeft = 0;
                    short downRight = 0;
                    short up = 0;
                    short down = 0;
                    short left = 0;
                    short right = 0;
                    if (y > 0 && g_terrains[tile[upOffset].m_terrain].pointer->isWaterBody())
                        up = 1;
                    if (y < m_height - 1 && g_terrains[tile[downOffset].m_terrain].pointer->isWaterBody())
                        down = 1;
                    if (x > 0 && g_terrains[tile[-1].m_terrain].pointer->isWaterBody())
                        left = 1;
                    if (x < m_width - 1 && g_terrains[tile[1].m_terrain].pointer->isWaterBody())
                        right = 1;
                    if (y > 0) {
                        if (x > 0 && g_terrains[tile[upLeftOffset].m_terrain].pointer->isWaterBody())
                            upLeft = 1;
                        if (x < m_width - 1 && g_terrains[tile[upRightOffset].m_terrain].pointer->isWaterBody())
                            upRight = 1;
                    }
                    if (y < m_height - 1) {
                        if (x > 0 && g_terrains[tile[width - 1].m_terrain].pointer->isWaterBody())
                            downLeft = 1;
                        if (x < m_width - 1 && g_terrains[tile[width + 1].m_terrain].pointer->isWaterBody())
                            downRight = 1;
                    }
                    bool mend = false;
                    if (pass == 0) {
                        if ((up && down) || (right && left))
                            mend = true;
                    } else {
                        if (upLeft && ((upRight && !up) || (right && !upRight) || (downLeft && !left) ||
                                       (down && !downLeft) || (downRight && !down && !right)))
                            mend = true;
                        if (upRight && !mend &&
                            ((upLeft && !up) || (left && !upLeft) || (downRight && !right) || (down && !downRight) ||
                             (downLeft && !left && !down)))
                            mend = true;
                        if (downRight && !mend &&
                            ((upRight && !right) || (up && !upRight) || (downLeft && !down) || (left && !downLeft) ||
                             (upLeft && !left && !up)))
                            mend = true;
                        if (downLeft && !mend &&
                            ((upLeft && !left) || (up && !upLeft) || (downRight && !down) || (right && !downRight) ||
                             (upRight && !right && !up)))
                            mend = true;
                    }
                    if (!mend)
                        continue;
                    if (g_terrains[terrain].pointer->isWaterBody()) {
                        if (isLevelAround(x, y)) {
                            setTileTerrain(m_world, x, y, terrain, 0, 0);
                            changed = true;
                        }
                    } else {
                        if (upLeft)
                            setTileTerrain(m_world, x - 1, y - 1, terrain, 0, 0);
                        if (up)
                            setTileTerrain(m_world, x, y - 1, terrain, 0, 0);
                        if (upRight)
                            setTileTerrain(m_world, x + 1, y - 1, terrain, 0, 0);
                        if (right)
                            setTileTerrain(m_world, x + 1, y, terrain, 0, 0);
                        if (downRight)
                            setTileTerrain(m_world, x + 1, y + 1, terrain, 0, 0);
                        if (down)
                            setTileTerrain(m_world, x, y + 1, terrain, 0, 0);
                        if (downLeft)
                            setTileTerrain(m_world, x - 1, y + 1, terrain, 0, 0);
                        if (left)
                            setTileTerrain(m_world, x - 1, y, terrain, 0, 0);
                        changed = true;
                    }
                }
            }
        }
    } while (changed);
    makeShores(x1, y1, x2, y2, terrain);
    setTerrainRect(NULL, NULL, x1, y1, x2, y2, 0, 0, 0);
}

// 0x862100
void TRIBE_Map::setCliffPiece(int side0, int side1, int side2, int side3, int master, int frame, int master2,
                              int frame2, float offsetX, float offsetY)
{
    int index = (((side0 + 1) * 4 + side1 + 1) * 4 + side2 + 1) * 4 + side3 + 1;
    m_cliffPieces[index].m_master = master;
    m_cliffPieces[index].m_frame = frame;
    m_cliffPieces[index].m_master2 = master2;
    m_cliffPieces[index].m_frame2 = frame2;
    m_cliffPieces[index].m_offsetX = offsetX;
    m_cliffPieces[index].m_offsetY = offsetY;
    m_cliffPieces[index].m_sides.m_side[0] = (char)side0;
    m_cliffPieces[index].m_sides.m_side[1] = (char)side1;
    m_cliffPieces[index].m_sides.m_side[3] = (char)side3;
    m_cliffPieces[index].m_sides.m_side[2] = (char)side2;
}
