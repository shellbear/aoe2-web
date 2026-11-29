// rmm_terr.cpp: see rmm_terr.h.
//
// The file runs from 0x6017f0 (the constructor) to 0x602a60. The deleting
// destructor (0x601870) is the compiler's. 0x6018d0, which lies in it, is an
// instance of the standard library's copy of a range (for the vector
// generate makes): written by the template.

#include "game/randommap/rmm_terr.h"

#include <math.h>
#include <string.h>

#include <vector>

#include "engine/strings/strings.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "map.h"
#include "zonemap.h"
#include "keptoutofline.h"

// 0x6017f0
RGE_RMM_Terrain_Generator::RGE_RMM_Terrain_Generator(RGE_Map *map, RGE_Random_Map_Module *owner, const RMM_Terrain_Info *info)
    : RGE_Random_Map_Module(map, owner, true)
{
    memcpy(&m_info, info, sizeof m_info);
    m_priority = 2.0f;
}

// 0x601870 (deleting)
// The scalar deleting destructor of the compiler's destructor (implicit,
// lever ec).
KEPT_OUT_OF_LINE_CALLED(RGE_RMM_Terrain_Generator::~RGE_RMM_Terrain_Generator);

// 0x601910
// The draws: lines 423 (the hot spots' weight against a growth), 438, 440,
// 442 and 444 (a neighbour's key); listTiles draws lines 233 and 234.
// 0.951 with `y > maxY` (lever ll): the draws, the
// calls, the tests and their order match; the
// executable keeps more of its counts (placed, the lists' pointer, the zones
// reached) in frame slots than this build. The count
// from canPlace is an unsigned byte (movzx) and the lists' pointer a
// one-element array (lever ag, the executable keeps it in the frame).
void RGE_RMM_Terrain_Generator::placeTerrain(RMM_Terrain_Info_Line line)
{
    char zones[99];
    char reached[99];
    RMM_Tile_Info tiles;
    RMM_Tile_Info lists[1000];
    int x;
    int y;
    float value;
    int placed = 0;
    int zonesReached = 0;
    int maxX = m_width - 1;
    int maxY = m_height - 1;
    if (line.clumps > 999)
        line.clumps = 999;
    int clumps = line.clumps;
    if (line.avoid_hot_spots == 2) {
        for (int i = 0; i < m_info.hot_spot_count; i++) {
            zones[i] = (char)m_zoneMap->getZone(m_info.hot_spots[i].x, m_info.hot_spots[i].y);
            reached[i] = 0;
        }
    }
    for (int i = 0; i < clumps; i++)
        initTileList(&lists[i]);
    tiles.m_next = NULL;
    tiles.m_prev = NULL;
    listTiles(&tiles, line.base_terrain_type);
    double root = sqrt((double)line.terrain_size / (double)clumps);
    int radius = 2;
    if ((int)root * 2 > 1)
        radius = (int)root * 2;
    unsigned char terrain = (unsigned char)line.terrain_type;
    int started = 0;
    RMM_Tile_Info *list[1] = {lists};
    if (clumps > 0) {
        do {
            if (popTile(&tiles, &x, &y, &value) == NULL)
                break;
            if (m_tileRows[y][x].m_terrain == line.base_terrain_type && canPlace(x, y, line)
                && (line.avoid_hot_spots == 0 || m_tileFlagRows[y][x] == 0)) {
                removeTilesAround(x, y, radius);
                m_tileRows[y][x].m_terrain = terrain;
                if (x > 0)
                    insertTileSorted(list[0], x - 1, y, 0.0f, 0.0f);
                if (y > 0)
                    insertTileSorted(list[0], x, y - 1, 0.0f, 0.0f);
                if (x < m_width - 1)
                    insertTileSorted(list[0], x + 1, y, 0.0f, 0.0f);
                if (y < m_height - 1)
                    insertTileSorted(list[0], x, y + 1, 0.0f, 0.0f);
                placed++;
                started++;
                list[0]++;
                char zone = (char)m_zoneMap->getZone(x, y);
                if (line.avoid_hot_spots == 2) {
                    for (int i = 0; i < m_info.hot_spot_count; i++) {
                        if (zones[i] == zone && reached[i] == 0) {
                            reached[i] = 1;
                            zonesReached++;
                        }
                    }
                }
            }
        } while (started < clumps);
    }
    if (line.avoid_hot_spots == 2 && zonesReached < m_info.hot_spot_count) {
        do {
            if (popTile(&tiles, &x, &y, &value) == NULL)
                break;
            if (m_tileRows[y][x].m_terrain == line.base_terrain_type && canPlace(x, y, line)
                && m_tileFlagRows[y][x] < 30) {
                char zone = (char)m_zoneMap->getZone(x, y);
                int i;
                for (i = 0; i < m_info.hot_spot_count; i++) {
                    if (zones[i] == zone && reached[i] == 0)
                        break;
                }
                if (i != m_info.hot_spot_count) {
                    zonesReached++;
                    reached[i] = 1;
                    removeTilesAround(x, y, radius);
                    m_tileRows[y][x].m_terrain = terrain;
                    if (x > 0)
                        insertTileSorted(list[0], x - 1, y, 0.0f, 0.0f);
                    if (y > 0)
                        insertTileSorted(list[0], x, y - 1, 0.0f, 0.0f);
                    if (x < m_width - 1)
                        insertTileSorted(list[0], x + 1, y, 0.0f, 0.0f);
                    if (y < m_height - 1)
                        insertTileSorted(list[0], x, y + 1, 0.0f, 0.0f);
                    placed++;
                    started++;
                    list[0]++;
                }
            }
        } while (zonesReached < m_info.hot_spot_count);
    }
    bool done;
    do {
        done = true;
        if (started < 1)
            break;
        list[0] = lists;
        for (int i = started; i != 0; i--, list[0]++) {
            if (placed < line.terrain_size && popTile(list[0], &x, &y, &value) != NULL) {
                done = false;
                if (line.avoid_hot_spots == 0
                    || m_tileFlagRows[y][x] <= debug_rand(__FILE__, __LINE__) * 100 / 0x7fff) { // :423
                    RGE_Tile *tile = &m_tileRows[y][x];
                    // The count as an unsigned byte (the executable's movzx; at most 26).
                    unsigned char count = canPlace(x, y, line);
                    if (tile->m_terrain == line.base_terrain_type && count != 0) {
                        float key = getGrowthKey(count, x, y, line.clumpiness_factor);
                        if (line.avoid_hot_spots != 0)
                            key = (float)m_tileFlagRows[y][x] + key;
                        tile->m_terrain = terrain;
                        if (x > 0 && tile[-1].m_terrain == line.base_terrain_type)
                            insertTileSorted(list[0], x - 1, y, 0.0f,
                                             (float)(debug_rand(__FILE__, __LINE__) * 100 / 0x7fff) + key); // :438
                        if (x < maxX && tile[1].m_terrain == line.base_terrain_type)
                            insertTileSorted(list[0], x + 1, y, 0.0f,
                                             (float)(debug_rand(__FILE__, __LINE__) * 100 / 0x7fff) + key); // :440
                        if (y > 0 && tile[-m_width].m_terrain == line.base_terrain_type)
                            insertTileSorted(list[0], x, y - 1, 0.0f,
                                             (float)(debug_rand(__FILE__, __LINE__) * 100 / 0x7fff) + key); // :442
                        if (y < maxY && tile[m_width].m_terrain == line.base_terrain_type)
                            insertTileSorted(list[0], x, y + 1, 0.0f,
                                             (float)(debug_rand(__FILE__, __LINE__) * 100 / 0x7fff) + key); // :444
                        placed++;
                    }
                }
            }
        }
    } while (!done);
    if (clumps > 0) {
        list[0] = lists;
        for (int i = clumps; i != 0; i--, list[0]++) {
            while (popTile(list[0], &x, &y, &value) != NULL) {
                RGE_Tile *tile = &m_tileRows[y][x];
                // TODO(decomp): the original tests that the row is below the
                // last (maxY < y) before it looks at the tile below.
                if ((x > 0 && tile[-1].m_terrain == terrain && x < maxX && tile[1].m_terrain == terrain)
                    || (y > 0 && tile[-m_width].m_terrain == terrain && y > maxY
                        && tile[m_width].m_terrain == terrain))
                    tile->m_terrain = terrain;
            }
        }
        for (int i = 0; i < clumps; i++)
            detachTiles(&lists[i]);
    }
}

// 0x602380
// Exact with each row's first tile taken
// before the row test, the next one at the end of the row: in the first
// square from the rows' table again (`row = m_tileRows[tileY] + left` after
// tileY++), in the second from a pointer into it (`row = *++rows + left`).
// After the last row both read the table's last entry (m_tileRows has
// m_height + 1, the last one m_tiles), never used, as the executable does.
// The corners are computed first, then clamped.
char RGE_RMM_Terrain_Generator::canPlace(int x, int y, RMM_Terrain_Info_Line line)
{
    int count = 1;
    int height = m_tileRows[y][x].m_height;
    if (height < line.min_height || height > line.max_height)
        return 0;
    if (line.spacing > 0) {
        int left = x - line.spacing;
        int top = y - line.spacing;
        int right = x + line.spacing;
        int bottom = line.spacing + y;
        if (left < 0)
            left = 0;
        if (top < 0)
            top = 0;
        if (right >= m_width)
            right = m_width - 1;
        if (bottom >= m_height)
            bottom = m_height - 1;
        RGE_Tile *row = m_tileRows[top] + left;
        for (int tileY = top; tileY <= bottom;) {
            RGE_Tile *tile = row;
            for (int tileX = left; tileX <= right; tileX++, tile++) {
                if ((tile->m_terrain != line.base_terrain_type && tile->m_terrain != line.terrain_type)
                    || (line.flat_only != 0 && tile->m_type != 0))
                    return 0;
            }
            tileY++;
            row = m_tileRows[tileY] + left;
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
            if (tile->m_terrain == line.terrain_type)
                count++;
        }
        row = *++rows + left;
    }
    return (char)count;
}

// 0x602540
float RGE_RMM_Terrain_Generator::getGrowthKey(int count, int x, int y, int clumpiness)
{
    float key = (float)(250 - count * clumpiness);
    return key;
}

// 0x602570
Result RGE_RMM_Terrain_Generator::generate()
{
    makeHotSpotWeights();
    std::vector<TerrainAccessibility> restriction;
    restriction.resize((short)g_game->world->m_terrainCount);
    for (unsigned int i = 0; i < restriction.size(); i++)
        restriction[i].m_value = (float)i;
    m_zoneMap = m_map->m_mapZones->getZoneMap(restriction, true, NULL);
    for (int i = 0; i < m_info.terrain_count; i++)
        placeTerrain(m_info.terrain[i]);
    for (int x = 0; x < m_width; x++) {
        for (int y = 0; y < m_height; y++) {
            if (m_tileRows[y][x].m_terrain == 16)
                m_tileRows[y][x].m_terrain = 0;
        }
    }
    m_map->fillTerrainGaps(0, 0, m_width, m_height, 1);
    markCoasts();
    return Result();
}

// 0x6027d0
// 0.963 with the distances as `d >= 0 ? d : -d` after both,
// the executable's cmovns (the values are the same).
// Each hot spot is read from the table at each
// use), as the elevation's twin (0x5f4ab0): the fill, the distances and the
// sums match; the executable keeps the sum in a frame slot and walks the hot
// spots from their y.
void RGE_RMM_Terrain_Generator::makeHotSpotWeights()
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

// 0x6028f0
void RGE_RMM_Terrain_Generator::listTiles(RMM_Tile_Info *list, int terrain)
{
    int height = m_height;
    int width = m_width;
    RMM_Tile_Info *first = m_tileInfo;
    first->m_prev = list;
    RMM_Tile_Info *last = &first[height * width - 1];
    first->m_next = first + 1;
    list->m_next = first;
    last->m_next = NULL;
    last->m_prev = last - 1;
    for (RMM_Tile_Info *tile = first + 1; tile < last; tile++) {
        tile->m_next = tile + 1;
        tile->m_prev = tile - 1;
    }
    int moves = m_height * m_width / 8;
    if (moves > 0) {
        do {
            int tileX = debug_rand(__FILE__, __LINE__) * (width - 1) / 0x7fff; // :233
            int tileY = debug_rand(__FILE__, __LINE__) * (height - 1) / 0x7fff; // :234
            pushTile(list, &m_tileInfoRows[tileY][tileX]);
            moves--;
        } while (moves != 0);
    }
}

// 0x6029f0
String RGE_RMM_Terrain_Generator::getName()
{
    return String("RGE_RMM_Terrain_Generator");
}
