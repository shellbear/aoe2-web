// rmm_elev.cpp: see rmm_elev.h.
//
// The file runs from 0x5f4050 (the constructor) to 0x5f4d60. The deleting
// destructor (0x5f40d0) is the compiler's.

#include "game/randommap/rmm_elev.h"

#include <math.h>
#include <string.h>

#include "engine/strings/strings.h"
#include "game/basegame.h"
#include "map.h"
#include "keptoutofline.h"

// 0x5f4050
RGE_RMM_Elevation_Generator::RGE_RMM_Elevation_Generator(RGE_Map *map, RGE_Random_Map_Module *owner, const RMM_Elevation_Info *info)
    : RGE_Random_Map_Module(map, owner, true)
{
    m_info = *info;
    m_priority = 1.5f;
}

// 0x5f4130
// 0.916 with the halving test written in the flipped sense (ifflip),
// the comparisons in the executable's operand
// order (lever ll): the draws (lines 356 to 375), the calls, the tests and
// their order match; the executable keeps its counts and the key in other frame slots.
// The spacing's bound `>= 4` is the executable's (lever am).
void RGE_RMM_Elevation_Generator::raiseHills(RMM_Elevation_Info_Line line)
{
    RMM_Tile_Info ground;
    RMM_Tile_Info lists[1000];
    int x;
    int y;
    float value;
    int raised = 0;
    int clumps = line.clumps;
    int maxX = m_width - 1;
    int maxY = m_height - 1;
    if (clumps > 999)
        clumps = 999;
    for (int i = 0; i < clumps; i++)
        initTileList(&lists[i]);
    initTileList(&ground);
    listGround(&ground, (unsigned char)line.base_terrain_type, (unsigned char)line.base_elevation);
    int apart = (int)sqrt((double)line.elevation_size / (double)clumps);
    int started = 0;
    if (apart < 4)
        apart = 2;
    else
        apart = apart / 2;
    RMM_Tile_Info *list = lists;
    if (clumps > 0) {
        do {
            if (popTile(&ground, &x, &y, &value) == NULL)
                break;
            if (m_tileFlagRows[y][x] == 0
                && isGroundAround(x, y, (unsigned char)line.base_terrain_type, (unsigned char)line.base_elevation,
                                  (unsigned char)line.spacing)) {
                removeTilesAround(x, y, apart);
                m_tileRows[y][x].m_height = (unsigned char)line.elevation;
                if (x > 0)
                    insertTileSorted(list, x - 1, y, 0.0f, 0.0f);
                if (y > 0)
                    insertTileSorted(list, x, y - 1, 0.0f, 0.0f);
                if (x < m_width - 1)
                    insertTileSorted(list, x + 1, y, 0.0f, 0.0f);
                if (y < m_height - 1)
                    insertTileSorted(list, x, y + 1, 0.0f, 0.0f);
                raised++;
                started++;
                list++;
            }
        } while (clumps > started);
    }
    bool done;
    do {
        done = true;
        if (clumps < 1)
            return;
        list = lists;
        for (int i = clumps; i != 0; i--, list++) {
            if (raised < line.elevation_size && popTile(list, &x, &y, &value) != NULL) {
                done = false;
                int draw = debug_rand(__FILE__, __LINE__) * 100 / 0x7fff; // :356
                unsigned char *weight = &m_tileFlagRows[y][x];
                if (draw < *weight) {
                    *weight = 101;
                } else {
                    RGE_Tile *tile = &m_tileRows[y][x];
                    // The count as an unsigned byte (the executable's movzx; at most 25).
                    unsigned char neighbours =
                        (unsigned char)countElevationAround((char)line.elevation, x, y, line.spacing,
                                                            (unsigned char)line.base_terrain_type,
                                                            (unsigned char)line.base_elevation);
                    if (tile->m_height == line.base_elevation && neighbours != 0) {
                        float key = getGrowthKey(neighbours, x, y);
                        tile->m_height = (unsigned char)line.elevation;
                        if (x > 0 && tile[-1].m_height == line.base_elevation)
                            insertTileSorted(list, x - 1, y, 0.0f,
                                             (float)(debug_rand(__FILE__, __LINE__) * 100 / 0x7fff) + key); // :369
                        if (maxX > x && tile[1].m_height == line.base_elevation)
                            insertTileSorted(list, x + 1, y, 0.0f,
                                             (float)(debug_rand(__FILE__, __LINE__) * 100 / 0x7fff) + key); // :371
                        if (y > 0 && tile[-m_width].m_height == line.base_elevation)
                            insertTileSorted(list, x, y - 1, 0.0f,
                                             (float)(debug_rand(__FILE__, __LINE__) * 100 / 0x7fff) + key); // :373
                        if (y < maxY && tile[m_width].m_height == line.base_elevation)
                            insertTileSorted(list, x, y + 1, 0.0f,
                                             (float)(debug_rand(__FILE__, __LINE__) * 100 / 0x7fff) + key); // :375
                        raised++;
                    }
                }
            }
        }
    } while (!done);
    for (int i = 0; i < clumps; i++)
        detachTiles(&lists[i]);
}

// 0x5f4720
// Exact with each square's next row's first
// tile taken at the end of the row, before the row test, as the executable
// does: `row = *++rows + left` reads the rows' last entry after the last
// row (m_tileRows has m_height + 1, the last one m_tiles: RGE_Map's
// allocation), never used. The
// count is returned as the byte the executable returns (`xor al, al` on the
// early return, its caller's movzx; at most 25) and the rows walked from a
// pointer into the rows taken once.
unsigned char RGE_RMM_Elevation_Generator::countElevationAround(char elevation, int x, int y, int radius,
                                                      unsigned char terrain, unsigned char baseElevation)
{
    int count = 0;
    if (radius > 0) {
        int left = x - radius;
        int top = y - radius;
        int right = x + radius;
        int bottom = y + radius;
        if (left < 0)
            left = 0;
        if (top < 0)
            top = 0;
        if (right >= m_width)
            right = m_width - 1;
        if (bottom >= m_height)
            bottom = m_height - 1;
        RGE_Tile **rows = &m_tileRows[top];
        RGE_Tile *row = *rows + left;
        for (int tileY = top; tileY <= bottom; tileY++) {
            RGE_Tile *tile = row;
            for (int tileX = left; tileX <= right; tileX++, tile++) {
                if (terrain == 0xff || tile->m_terrain != terrain || tile->m_height < baseElevation)
                    return 0;
            }
            row = *++rows + left;
        }
    }
    int left = x - 2;
    int top = y - 2;
    int right = x + 2;
    int bottom = y + 2;
    if (left < 0)
        left = 0;
    if (top < 0)
        top = 0;
    if (right >= m_width)
        right = m_width - 1;
    if (bottom >= m_height)
        bottom = m_height - 1;
    RGE_Tile **rows = &m_tileRows[top];
    RGE_Tile *row = *rows + left;
    for (int tileY = top; tileY <= bottom; tileY++) {
        RGE_Tile *tile = row;
        for (int tileX = left; tileX <= right; tileX++, tile++) {
            if ((char)tile->m_height == elevation)
                count++;
        }
        row = *++rows + left;
    }
    return count;
}

// 0x5f48b0
// Exact with the next row's first tile taken
// at the end of the row, as countElevationAround's,
// each row walked from a pointer into the rows taken once, the bounds
// plain ints (0.873 with the bounds as
// one-element arrays, lever ag, arr3 --wide).
// The tests match; the executable clamps the left
// and the top first
// and walks the rows with a pointer.
bool RGE_RMM_Elevation_Generator::isGroundAround(int x, int y, unsigned char terrain, unsigned char baseElevation,
                                                 unsigned char radius)
{
    int left = x - radius;
    int top = y - radius;
    int right = x + radius;
    int bottom = y + radius;
    if (left < 0)
        left = 0;
    if (top < 0)
        top = 0;
    if (right >= m_width)
        right = m_width - 1;
    if (bottom >= m_height)
        bottom = m_height - 1;
    RGE_Tile **rows = &m_tileRows[top];
    RGE_Tile *row = *rows + left;
    for (int tileY = top; tileY <= bottom; tileY++) {
        RGE_Tile *tile = row;
        for (int tileX = left; tileX <= right; tileX++, tile++) {
            if (terrain == 0xff || tile->m_terrain != terrain || tile->m_height < baseElevation)
                return false;
        }
        row = *++rows + left;
    }
    return true;
}

// 0x5f4970
float RGE_RMM_Elevation_Generator::getGrowthKey(int neighbours, int x, int y)
{
    float key = (float)(neighbours * -15 + 250);
    return key;
}

// 0x5f49a0
Result RGE_RMM_Elevation_Generator::generate()
{
    clearTileInfo();
    makeHotSpotWeights();
    for (int i = 0; i < m_info.elevation_count; i++) {
        raiseHills(m_info.elevation[i]);
        m_map->smoothElevation(0, 0, m_width - 1, m_height - 1, 8);
    }
    if (m_info.elevation_count == 0)
        m_map->smoothElevation(0, 0, m_width - 1, m_height - 1, 8);
    return Result();
}

// 0x5f4ab0
// 0.963 with the distances as `d >= 0 ? d : -d` after both,
// the executable's cmovns (the values are the same).
// Each hot spot is read from the table at each
// use: the fill, the distances and the sums match; the executable keeps
// the sum in a frame slot and walks the hot spots from their y.
void RGE_RMM_Elevation_Generator::makeHotSpotWeights()
{
    int size = m_width * m_height;
    if (size > 0) {
        char *bytes = reinterpret_cast<char *>(m_tileFlags);
        for (int i = 0; i < size; i++)
            bytes[i] = 0;
    }
    for (int y = 0; y < m_height; y++) {
        for (int x = 0; x < m_width; x++) {
            int weight = 0;
            for (int i = 0; i < m_info.hot_spot_count; i++) {
                int dx = x - m_info.hot_spots[i].x;
                int dy = y - m_info.hot_spots[i].y;
                dx = dx >= 0 ? dx : m_info.hot_spots[i].x - x;
                dy = dy >= 0 ? dy : m_info.hot_spots[i].y - y;
                int distance = (int)sqrt((double)(dy * dy + dx * dx));
                if (m_info.hot_spots[i].radius - distance > 0)
                    weight += m_info.hot_spots[i].fade * (m_info.hot_spots[i].radius - distance);
            }
            if (weight > 100)
                weight = 101;
            m_tileFlagRows[y][x] = (unsigned char)weight;
        }
    }
}

// 0x5f4bd0
// Exact with the tile read twice as
// m_tileRows[y][x] instead of through a pointer local: the executable steps
// the tile's and the tile info's offsets along the row (0x24 and 0x18 per
// tile) where the local made this build scale the index in the address.
void RGE_RMM_Elevation_Generator::listGround(RMM_Tile_Info *list, unsigned char terrain, unsigned char baseElevation)
{
    for (int y = 0; y < m_height; y++) {
        for (int x = 0; x < m_width; x++) {
            if (m_tileRows[y][x].m_terrain == terrain && m_tileRows[y][x].m_height == baseElevation
                && m_tileFlagRows[y][x] == 0)
                pushTile(list, &m_tileInfoRows[y][x]);
        }
    }
    shuffleTiles(list);
}

// 0x5f4c70
String RGE_RMM_Elevation_Generator::getName()
{
    return String("RGE_RMM_Elevation_Generator");
}

// 0x5f4ce0
// TODO(decomp): the rows run to the square's last column, not its last row
// (the bottom of the square is never computed), as the executable has it.
void RGE_RMM_Elevation_Generator::removeTilesAround(int x, int y, int radius)
{
    int left = x - radius;
    int right = x + radius;
    int top = y - radius;
    if (left < 0)
        left = 0;
    if (right >= m_width)
        right = m_width - 1;
    if (top < 0)
        top = 0;
    for (int tileY = top; tileY <= right; tileY++) {
        for (int tileX = left; tileX <= right; tileX++)
            removeTile(&m_tileInfoRows[tileY][tileX]);
    }
}

// 0x5f40d0 (deleting)
// The scalar deleting destructor of the compiler's destructor (implicit,
// lever ec).
KEPT_OUT_OF_LINE_CALLED(RGE_RMM_Elevation_Generator::~RGE_RMM_Elevation_Generator);
