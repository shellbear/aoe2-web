// rmm_shal.cpp: see rmm_shal.h.
//
// The file runs from 0x5ffe50 (the constructor) to 0x6004a0. The deleting
// destructor (0x5ffed0) is the compiler's. 0x600430, which lies in it, is
// TRIBE_RMM_Database_Controller's constructor from its text files
// (game/randommap/rmm_tdbc.h): another class's, not reconstructed yet.

#include "game/randommap/rmm_shal.h"

#include <string.h>

#include "engine/strings/strings.h"
#include "game/basegame.h"
#include "map.h"
#include "keptoutofline.h"

// 0x5ffe50
RGE_RMM_Shallows_Generator::RGE_RMM_Shallows_Generator(RGE_Map *map, RGE_Random_Map_Module *owner, const RMM_Shallows_Info *info)
    : RGE_Random_Map_Module(map, owner, true)
{
    m_priority = 2.1f;
    memcpy(&m_info, info, sizeof m_info);
}

// 0x5ffed0 (deleting)
// The scalar deleting destructor of the compiler's destructor (implicit,
// lever ec).
KEPT_OUT_OF_LINE_CALLED(RGE_RMM_Shallows_Generator::~RGE_RMM_Shallows_Generator);

// 0x5fff30
Result RGE_RMM_Shallows_Generator::generate()
{
    clearTileInfo();
    for (int connection = 0; connection < m_info.connection_count; connection++) {
        for (int from = 0; from < m_info.connection[connection].shallows_count; from++) {
            for (int to = from + 1; to < m_info.connection[connection].shallows_count; to++)
                connect(connection, from, to);
        }
    }
    m_map->fillTerrainGaps(0, 0, m_width, m_height, 1);
    markCoasts();
    return Result();
}

// 0x600040
void RGE_RMM_Shallows_Generator::connect(int connection, int from, int to)
{
    RMM_Tile_Info tiles;
    float value;
    int fromX = m_info.connection[connection].shallows[from].x;
    int fromY = m_info.connection[connection].shallows[from].y;
    int toX = m_info.connection[connection].shallows[to].x;
    int toY = m_info.connection[connection].shallows[to].y;
    int y = toY;
    int x = toX;
    initTileList(&tiles);
    findPath(fromX, fromY, &x, &y, m_info.connection[connection].terrain_cost);
    if (x != toX || y != toY)
        return;
    int tileX = x;
    int tileY = y;
    if (tileX < 0 || tileX >= m_width || tileY < 0 || tileY >= m_height)
        return;
    // The list is emptied again, over what initTileList made (the
    // executable stores both links).
    tiles.m_next = NULL;
    tiles.m_prev = NULL;
    int done = 0;
    for (;;) {
        y = tileY;
        x = tileX;
        switch (m_tileFlagRows[tileY][tileX]) {
        case 4:
            tileX++;
            break;
        case 5:
            tileX--;
            break;
        case 6:
            tileY++;
            break;
        case 7:
            tileY--;
            break;
        case 8:
            tileY++;
            tileX++;
            break;
        case 9:
            tileY--;
            tileX++;
            break;
        case 10:
            tileY++;
            tileX--;
            break;
        case 11:
            tileY--;
            tileX--;
            break;
        default:
            done = 1;
            break;
        }
        if (tileX < 0 || tileX >= m_width || tileY < 0 || tileY >= m_height || done)
            break;
        unsigned char terrain = m_tileRows[tileY][tileX].m_terrain;
        int variance = m_info.connection[connection].terrain_variance[terrain];
        int size = m_info.connection[connection].terrain_size[terrain] - variance;
        variance *= 2;
        int left = tileX - debug_rand(__FILE__, __LINE__) * variance / 0x7fff - size; // :153
        if (left < 0)
            left = 0;
        int top = tileY - debug_rand(__FILE__, __LINE__) * variance / 0x7fff - size; // :157
        int right = debug_rand(__FILE__, __LINE__) * variance / 0x7fff + size + tileX; // :161
        if (right >= m_width)
            right = m_width - 1;
        int bottom = debug_rand(__FILE__, __LINE__) * variance / 0x7fff + size + tileY; // :165
        if (bottom >= m_height)
            bottom = m_height - 1;
        if (top < 0)
            top = 0;
        for (int squareY = top; squareY <= bottom; squareY++) {
            for (int squareX = left; squareX <= right; squareX++)
                insertTileSorted(&tiles, squareX, squareY, 0.0f, 0.0f);
        }
        m_tileFlagRows[y][x] = 0xff;
    }
    while (popTile(&tiles, &tileX, &tileY, &value) != NULL) {
        RGE_Tile *tile = &m_tileRows[tileY][tileX];
        int replace = m_info.connection[connection].replace_terrain[tile->m_terrain];
        if (replace >= 0)
            tile->m_terrain = (unsigned char)replace;
    }
    detachTiles(&tiles);
}

// 0x6003c0
String RGE_RMM_Shallows_Generator::getName()
{
    return String("RGE_RMM_Shallows_Generator");
}
