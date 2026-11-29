// rmm_land.cpp: see rmm_land.h.
//
// The file runs from 0x5f4d60 (the constructor) to 0x5f6870. The deleting
// destructor (0x5f4e00) is the compiler's. From 0x5f5c60 on lie instances of
// templates: SyncLogger's log for the object generator's lines (0x5f5c60 to
// 0x5f6560, see rmm_obj.cpp) and std::vector's copy (0x5f6770).

#include "game/randommap/rmm_land.h"

#include <string.h>

#include "engine/strings/strings.h"
#include "game/basegame.h"
#include "map.h"
#include "terrain.h"
#include "keptoutofline.h"

// 0x5f4d60
RGE_RMM_Land_Generator::RGE_RMM_Land_Generator(RGE_Map *map, RGE_Random_Map_Module *owner, const RMM_Land_Info *info)
    : RGE_Random_Map_Module(map, owner, true)
{
    m_priority = 1.0f;
    if (info != NULL) {
        memcpy(&m_info, info, sizeof m_info);
    } else {
        m_info.land_count = 0;
        m_info.base_terrain = 0;
        m_info.base_elevation = 0;
    }
}

// 0x5f4e60
// 0.892 with the top's floor as `top >= 0 ? top :
// 0` (a ternary, ifflip), the left and top bounds as
// one-element arrays (lever ag, arr3 --wide).
// The draws (lines 347 to 372),
// the calls, the tests
// and their order
// match; the executable keeps its pointers into the lines and the lists, and
// the counts, in other frame slots.
// TODO(decomp): a land's first count is kept under its zone, not its index
// (the growth reads it by the index), as the executable has it.
void RGE_RMM_Land_Generator::growLands()
{
    int counts[99];
    RMM_Tile_Info lists[99];
    int x;
    int y;
    float value;
    int maxX = m_width - 1;
    int maxY = m_height - 1;
    for (int i = 0; i < m_info.land_count; i++) {
        RMM_Land_Info_Line *line = &m_info.land[i];
        RMM_Tile_Info *list = &lists[i];
        initTileList(list);
        counts[i] = 0;
        int left[1] = {line->x - line->base_size};
        int top[1] = {line->y - line->base_size};
        int right = line->x + line->base_size;
        int bottom = line->y + line->base_size;
        if (left[0] < 0)
            left[0] = 0;
        top[0] = top[0] >= 0 ? top[0] : 0;
        if (right >= m_width)
            right = m_width - 1;
        if (bottom >= m_height)
            bottom = m_height - 1;
        Terrain *terrain = g_terrains[(unsigned char)line->terrain_type].pointer;
        if (terrain->isWater() || terrain->isIce())
            line->base_elevation = 0;
        m_map->setTerrainRect(NULL, NULL, left[0], top[0], right, bottom, (unsigned char)line->terrain_type, 1, 0);
        unsigned char zone = line->zone;
        counts[zone] = (right + 1 - left[0]) * (bottom - top[0] + 1);
        for (int tileY = top[0]; tileY <= bottom; tileY++) {
            for (int tileX = left[0]; tileX <= right; tileX++) {
                m_tileRows[tileY][tileX].m_height = line->base_elevation;
                m_tileFlagRows[tileY][tileX] = zone;
            }
        }
        if (left[0] > 0) {
            for (int tileY = top[0]; tileY <= bottom; tileY++)
                insertTileSorted(list, left[0] - 1, tileY, (float)i, 0.0f);
        }
        if (top[0] > 0) {
            for (int tileX = left[0]; tileX <= right; tileX++)
                insertTileSorted(list, tileX, top[0] - 1, (float)i, 0.0f);
        }
        if (right < m_width - 1) {
            for (int tileY = top[0]; tileY <= bottom; tileY++)
                insertTileSorted(list, right + 1, tileY, (float)i, 0.0f);
        }
        if (bottom < m_height - 1) {
            for (int tileX = left[0]; tileX <= right; tileX++)
                insertTileSorted(list, tileX, bottom + 1, (float)i, 0.0f);
        }
    }
    bool done;
    do {
        done = true;
        for (int i = 0; i < m_info.land_count; i++) {
            RMM_Land_Info_Line *line = &m_info.land[i];
            RMM_Tile_Info *list = &lists[i];
            int count = counts[i];
            if (count < line->land_size && popTile(list, &x, &y, &value) != NULL) {
                done = false;
                unsigned char chance = getWallChance(x, y, i);
                if (debug_rand(__FILE__, __LINE__) * 100 / 0x7fff < chance) { // :347
                    m_tileFlagRows[y][x] = 0xff;
                } else {
                    RGE_Tile *row = m_tileRows[y];
                    unsigned char baseElevation = line->base_elevation;
                    char terrain = (char)line->terrain_type;
                    unsigned char own = (unsigned char)countOwnTilesAround(terrain, (unsigned char)i, x, y);
                    if (m_tileFlagRows[y][x] == 0xfe && own != 0) {
                        row[x].m_terrain = terrain;
                        row[x].m_height = baseElevation;
                        m_tileFlagRows[y][x] = line->zone;
                        if (x > 0 && m_tileFlagRows[y][x - 1] == 0xfe)
                            insertTileSorted(list, x - 1, y, 0.0f,
                                             (float)(debug_rand(__FILE__, __LINE__) * 100 / 0x7fff // :363
                                                     - line->clumpiness_factor * own + 250));
                        if (x < maxX && m_tileFlagRows[y][x + 1] == 0xfe)
                            insertTileSorted(list, x + 1, y, 0.0f,
                                             (float)(debug_rand(__FILE__, __LINE__) * 100 / 0x7fff // :366
                                                     - line->clumpiness_factor * own + 250));
                        if (y > 0 && m_tileFlagRows[y - 1][x] == 0xfe)
                            insertTileSorted(list, x, y - 1, 0.0f,
                                             (float)(debug_rand(__FILE__, __LINE__) * 100 / 0x7fff // :369
                                                     - line->clumpiness_factor * own + 250));
                        if (y < maxY && m_tileFlagRows[y + 1][x] == 0xfe)
                            insertTileSorted(list, x, y + 1, 0.0f,
                                             (float)(debug_rand(__FILE__, __LINE__) * 100 / 0x7fff // :372
                                                     - line->clumpiness_factor * own + 250));
                        counts[i] = count + 1;
                    }
                }
            }
        }
    } while (!done);
    for (int i = 0; i < m_info.land_count; i++) {
        RMM_Land_Info_Line *line = &m_info.land[i];
        char terrain = (char)line->terrain_type;
        unsigned char baseElevation = line->base_elevation;
        char zone = (char)line->zone;
        while (popTile(&lists[i], &x, &y, &value) != NULL) {
            RGE_Tile *row = m_tileRows[y];
            if ((x > 0 && (char)m_tileFlagRows[y][x - 1] == zone && x < maxX && (char)m_tileFlagRows[y][x + 1] == zone)
                || (y > 0 && (char)m_tileFlagRows[y - 1][x] == zone && y < maxY
                    && (char)m_tileFlagRows[y + 1][x] == zone))
                row[x].m_terrain = terrain;
            row[x].m_height = baseElevation;
        }
    }
    for (int i = 0; i < m_info.land_count; i++)
        detachTiles(&lists[i]);
}

// 0x5f57c0
// 0.935 with the right's ternary in the
// executable's sense (ifflip),
// each maximum, minimum
// and floor a ternary in the executable's sense (its cmovg, cmovle and
// cmovns), the near end's quarter chosen inside the sum; the values are
// the same as the earlier ifs'. What is left is the order of the loads
// and a frame slot.
unsigned char RGE_RMM_Land_Generator::getWallChance(int x, int y, int land)
{
    unsigned char fade = m_info.land[land].wall_fade;
    if (fade != 0) {
        RMM_Land_Info_Line *line = &m_info.land[land];
        int wallLeft = line->wall_avoidance_line[0];
        int fromLeft = wallLeft - x;
        int fromRight = x - line->wall_avoidance_line[2];
        int dx = fromLeft > fromRight ? fromLeft : fromRight;
        int quarter = (line->wall_avoidance_line[2] - wallLeft) / 4;
        int left = (wallLeft <= quarter ? wallLeft : quarter) + fromLeft;
        int right = fromRight + (line->wall_avoidance_line[2] < m_width - quarter
                                     ? quarter : m_width - line->wall_avoidance_line[2]);
        int across = left > right ? left : right;
        int top;
        int bottom;
        if (across > 0) {
            int third = (line->wall_avoidance_line[3] - line->wall_avoidance_line[1]) / 3;
            int reach = across <= third ? across : third;
            top = reach - y + line->wall_avoidance_line[1];
            bottom = reach - line->wall_avoidance_line[3] + y;
        } else {
            top = line->wall_avoidance_line[1] - y;
            bottom = y - line->wall_avoidance_line[3];
        }
        int dy = top > bottom ? top : bottom;
        int nearY = dy >= 0 ? dy : 0;
        int nearX = dx >= 0 ? dx : 0;
        int chance = (nearY + nearX) * fade;
        if (chance >= 100)
            return 101;
        return (unsigned char)chance;
    }
    return 0;
}

// 0x5f58c0
// 0.901: the count is an int the executable keeps
// in ebx and returns as its low byte (add ebx, 3; inc ebx; mov al, bl: the
// same value as a char count, which wraps the same), the reach's bounds
// named before the loop ([ebp-0x18], [ebp-0x1c]) and the last row's choice
// in the executable's cmovg sense. A row pointer taken before the loop and
// stepped with tileY: 0.885 (the compiler already strength-reduces the
// rows; the executable keeps them in y's slot and from in x's): layout.
// Every test, count, bound and the 0.666666 factor read
// against the executable: the same. A row-pointer walk
// (`unsigned char **rows = &m_tileFlagRows[firstRow]`, stepped per row)
// tried twice: hoisted above the row loop's guard 0.808, guarded by an `if`
// with a do-while 0.797 (the executable takes the pointer after the guard
// and keeps it in y's argument slot): layout only, kept the plain index.
// The three counts' ternaries are in the
// executable's sense (ifflip),
// the bottom's choice negated (greedy, lever mm).
// Every bound named first in the
// executable's order (its frame slots), the zone read once, and each
// conditional count and step a ternary, its conditional moves; the tests,
// the counts and the widening of the rows match the executable's; what is
// left is registers and the loops' layout. The counts for a row above the map or a
// tile left of it never apply (the tests are the executable's).
// 0.907 with `count` declared first (declup; constant-initialised,
// no earlier use of the name): the rest as above.
char RGE_RMM_Land_Generator::countOwnTilesAround(char unused, unsigned char land, int x, int y)
{
    int count = 0;
    int nearLeft = x - 2;
    int nearTop = y - 2;
    int area = m_info.land[land].area;
    int areaLeft = x - area;
    int areaTop = y - area;
    int nearRight = x + 2;
    int nearBottom = y + 2;
    int areaRight = area + x;
    int left = x - 1;
    int areaBottom = area + y;
    int up = y - 1;
    int right = nearRight - 1;
    int down = nearBottom - 1;
    int firstRow = y - (areaTop < nearTop ? area : 2);
    int lastRow = (areaBottom > nearBottom ? area : 2) + y;
    unsigned char zone = m_info.land[land].zone;
    int reach = (int)((double)area * 0.666666);
    if (m_tileFlagRows[y][x] != 0xfe)
        return 0;
    reach = reach < 2 ? 2 : reach;
    int reachTop = y - reach;
    int reachBottom = reach + y;
    int from = x - reach;
    int to = x + reach;
    for (int tileY = firstRow; tileY <= lastRow; tileY++) {
        if (tileY < 0) {
            count = tileY > up ? count + 3 : count;
        } else if (tileY >= m_height) {
            count = tileY < down ? count + 3 : count;
        } else {
            for (int tileX = from; tileX <= to; tileX++) {
                if (tileX < 0) {
                    count = tileX <= left ? count : count + 1;
                } else if (tileX >= m_width) {
                    count = tileX < right ? count + 1 : count;
                } else {
                    unsigned char flag = m_tileFlagRows[tileY][tileX];
                    if (flag == zone) {
                        if (tileY >= nearTop && tileY <= nearBottom && tileX >= nearLeft && tileX <= nearRight)
                            count++;
                    } else if (flag < 0xfe && tileX >= areaLeft && tileX <= areaRight && tileY >= areaTop
                               && tileY <= areaBottom) {
                        return 0;
                    }
                }
            }
        }
        to = tileY >= reachTop ? to : to + 1;
        from = tileY >= reachTop ? from : from - 1;
        to = tileY <= reachBottom ? to : to + 1;
        from = tileY <= reachBottom ? from : from - 1;
    }
    return (char)count;
}

// 0x5f5ab0
Result RGE_RMM_Land_Generator::generate()
{
    clearTileInfo();
    int size = m_width * m_height;
    if (size > 0) {
        char *bytes = reinterpret_cast<char *>(m_tileFlags);
        for (int i = 0; i < size; i++)
            bytes[i] = (char)0xfe;
    }
    m_map->setTerrainRect(NULL, NULL, 0, 0, (unsigned short)m_width - 1, (unsigned short)m_height - 1, m_info.base_terrain,
                        1, 0);
    growLands();
    m_map->fillTerrainGaps(0, 0, m_width, m_height, m_info.base_terrain);
    return Result();
}

// 0x5f5bc0
String RGE_RMM_Land_Generator::getName()
{
    return String("RGE_RMM_Land_Generator");
}

// 0x5f4e00 (deleting)
// The scalar deleting destructor of the compiler's destructor (implicit,
// lever ec).
KEPT_OUT_OF_LINE_CALLED(RGE_RMM_Land_Generator::~RGE_RMM_Land_Generator);
