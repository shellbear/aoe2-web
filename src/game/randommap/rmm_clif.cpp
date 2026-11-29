// rmm_clif.cpp: see rmm_clif.h.
//
// The file runs from 0x5f1840 (the constructor) to 0x5f2770. The deleting
// destructor (0x5f18c0) is the compiler's. 0x5f2250, which lies in it, is
// the random maps' database controller's constructor from its text files
// (RGE_RMM_Database_Controller, game/randommap/rmm_dbct.h): another class's,
// not reconstructed yet.

#include "game/randommap/rmm_clif.h"

#include <string.h>

#include "engine/strings/strings.h"
#include "game/basegame.h"
#include "map.h"
#include "terrain.h"
#include "keptoutofline.h"

// 0x5f1840
RGE_RMM_Cliffs_Generator::RGE_RMM_Cliffs_Generator(RGE_Map *map, RGE_Random_Map_Module *owner, RMM_Cliffs_Info info)
    : RGE_Random_Map_Module(map, owner, true)
{
    m_priority = 1.75f;
    m_info = info;
}

// 0x5f18c0 (deleting)
// The scalar deleting destructor of the compiler's destructor (implicit,
// lever ec).
KEPT_OUT_OF_LINE_CALLED(RGE_RMM_Cliffs_Generator::~RGE_RMM_Cliffs_Generator);

// 0x5f1920
bool RGE_RMM_Cliffs_Generator::stepCell(int direction, int *x, int *y, unsigned int cell)
{
    int cellX = *x;
    int cellY = *y;
    // TODO(decomp): the directions are four, but the original brings an
    // out-of-range one back by threes (5 becomes 2, -1 becomes 2).
    while (direction > 3)
        direction -= 3;
    while (direction < 0)
        direction += 3;
    switch (direction) {
    case 0:
        if (cellY <= 0)
            return false;
        cellY--;
        break;
    case 1:
        if (cellX >= m_width / 3 - 1)
            return false;
        cellX++;
        break;
    case 2:
        if (cellY >= m_height / 3 - 1)
            return false;
        cellY++;
        break;
    case 3:
        if (cellX <= 0)
            return false;
        cellX--;
        break;
    }
    if (m_tileFlagRows[cellY][cellX] == cell) {
        *x = cellX;
        *y = cellY;
        return true;
    }
    return false;
}

// 0x5f1a00
Result RGE_RMM_Cliffs_Generator::generate()
{
    findCells();
    int count = debug_rand(__FILE__, __LINE__) // :41
                    * (m_info.max_number_of_cliffs - m_info.min_number_of_cliffs) / 0x7fff
                + m_info.min_number_of_cliffs;
    if (count > 0) {
        do {
            makeCliff();
            count--;
        } while (count != 0);
    }
    return Result();
}

// 0x5f1ae0
void RGE_RMM_Cliffs_Generator::makeCliff()
{
    RMM_Tile_Info steps;
    int x = 0;
    int y = 0;
    float value;
    int length = debug_rand(__FILE__, __LINE__) // :176
                     * (m_info.max_length_of_cliff - m_info.min_length_of_cliff) / 0x7fff
                 + m_info.min_length_of_cliff;
    bool first = true;
    if (m_cells.m_next == NULL || length <= 2)
        return;
    initTileList(&steps);
    popTile(&m_cells, &x, &y, &value);
    while (m_tileFlagRows[y][x] == 0) {
        if (m_cells.m_next == NULL)
            return;
        popTile(&m_cells, &x, &y, &value);
    }
    unsigned char cell = m_tileFlagRows[y][x];
    insertTileSorted(&steps, x, y, 0.0f, 0.0f);
    m_tileFlagRows[y][x] = 0;
    int direction = debug_rand(__FILE__, __LINE__) * 4 / 0x7fff; // :200
    for (int step = 0; step < length; step++) {
        bool stuck = false;
        int turn = debug_rand(__FILE__, __LINE__) * 100 / 0x7fff; // :206
        if (turn < m_info.cliff_curliness >> 1) {
            if (direction < 1)
                direction = 3;
            else
                direction--;
        } else if (turn < m_info.cliff_curliness) {
            if (direction < 3)
                direction++;
            else
                direction = 0;
        }
        if (!stepCell(direction, &x, &y, cell) && !stepCell(direction + 1, &x, &y, cell)
            && !stepCell(direction - 1, &x, &y, cell) && (!first || !stepCell(direction - 2, &x, &y, cell)))
            stuck = true;
        first = false;
        if (stuck)
            break;
        insertTileSorted(&steps, x, y, 0.0f, 0.0f);
        m_tileFlagRows[y][x] = 0;
    }
    if (steps.m_next != NULL) {
        int lastX = -1;
        int lastY = -1;
        do {
            popTile(&steps, &x, &y, &value);
            if (lastX == -1) {
                lastX = x;
                lastY = y;
            }
            m_map->paintTerrainLine(lastX * 3 + 1, lastY * 3 + 1, x * 3 + 1, y * 3 + 1, 1, 0x10);
            m_map->placeCliffLine(lastX * 3 + 1, lastY * 3 + 1, x * 3 + 1, y * 3 + 1, 0, 0);
            lastX = x;
            lastY = y;
            clearCellsAround(x, y, m_info.min_distance_cliffs);
        } while (steps.m_next != NULL);
    }
}

// 0x5f1df0
void RGE_RMM_Cliffs_Generator::clearCellsAround(int x, int y, int radius)
{
    int maxX = m_width / 3 - 1;
    int maxY = m_height / 3 - 1;
    int left = x - radius;
    int right = x + radius;
    int top = y - radius;
    int bottom = y + radius;
    if (left < 0)
        left = 0;
    if (right > maxX)
        right = maxX;
    // TODO(decomp): the original compares the clamped right column, not the
    // bottom row, with the last row.
    if (right > maxY)
        bottom = maxY;
    if (top < 0)
        top = 0;
    for (int cellY = top; cellY <= bottom; cellY++) {
        for (int cellX = left; cellX <= right; cellX++) {
            if (m_tileFlagRows[cellY][cellX] != 0) {
                m_tileFlagRows[cellY][cellX] = 0;
                removeTile(&m_tileInfoRows[cellY][cellX]);
            }
        }
    }
}

// 0x5f1ec0
String RGE_RMM_Cliffs_Generator::getName()
{
    return String("RGE_RMM_Cliffs_Generator");
}

// 0x5f1f30
// 0.883 with the tile's height read as
// m_tileRows[..][..] at each use instead of through a pointer local taken
// before getTerrainAt (the rows are not changed by the call).
// The draws (none), the calls, the tests and their order match; the
// executable keeps the cell's flags and its elevation in the frame and walks
// the tiles with running sums where this build keeps them in registers.
void RGE_RMM_Cliffs_Generator::findCells()
{
    int cellsX = m_width / 3;
    int cellsY = m_height / 3;
    clearTileInfo();
    initTileList(&m_cells);
    int size = m_height * m_width;
    if (size > 0) {
        for (int i = 0; i < size; i++)
            m_tileFlags[i] = 1;
    }
    for (int cellY = 0; cellY < cellsY; cellY++) {
        for (int cellX = 0; cellX < cellsX; cellX++) {
            bool level = true;
            bool water = false;
            int elevation = -1;
            for (int dy = 0; dy < 3; dy++) {
                for (int dx = 0; dx < 3; dx++) {
                    Terrain *terrain = getTerrainAt(cellX * 3 + dx, cellY * 3 + dy);
                    if (!terrain->isWater() && !terrain->isWalkableShallows() && !terrain->isIce()) {
                        if (elevation < 0)
                            elevation = m_tileRows[cellY * 3 + dy][cellX * 3 + dx].m_height;
                        else if (elevation != m_tileRows[cellY * 3 + dy][cellX * 3 + dx].m_height)
                            level = false;
                    } else {
                        level = false;
                        water = true;
                    }
                }
            }
            if (level) {
                if (m_tileFlagRows[cellY][cellX] != 0) {
                    m_tileFlagRows[cellY][cellX] = (char)elevation + 1;
                    insertTileSorted(&m_cells, cellX, cellY, 0.0f, 0.0f);
                }
            } else {
                if (water)
                    clearCellsAround(cellX, cellY, m_info.min_terrain_distance);
                m_tileFlagRows[cellY][cellX] = 0;
            }
        }
    }
    for (int i = 0; i < m_info.land_count; i++) {
        RMM_Cliffs_Land *land = &m_info.lands[i];
        clearCellsAround(land->x / 3, land->y / 3, land->radius / 3 + 2);
    }
    for (int cellY = 0; cellY < cellsY; cellY++) {
        for (int cellX = 0; cellX < cellsX; cellX++) {
            if (m_tileFlagRows[cellY][cellX] != 0 && (cellY <= 0 || m_tileFlagRows[cellY - 1][cellX] == 0)
                && (cellX <= 0 || m_tileFlagRows[cellY][cellX - 1] == 0)
                && (cellY >= cellsY - 1 || m_tileFlagRows[cellY + 1][cellX] == 0)
                && (cellX >= cellsX - 1 || m_tileFlagRows[cellY][cellX + 1] == 0)) {
                m_tileFlagRows[cellY][cellX] = 0;
                removeTile(&m_tileInfoRows[cellY][cellX]);
            }
        }
    }
    shuffleTiles(&m_cells);
}
