// terrainregions.cpp: the world's maps of regions, one for each terrain
// restriction the game asks for (TerrainRegionMaps and TerrainRegionMap,
// game/baseworld.h, where the world's terrain restrictions are).
//
// Original path: not known; terrainregions.cpp is provisional. The code lies
// between group.cpp's (to about 0x7eb000) and motion.cpp's (from 0x7f4190),
// and no function there passes a path. The class names are ours. Partly
// reconstructed: the list's constructor, destructor, emptying, finding and
// adding, its callback from the obstruction manager and its update over a
// changed area; a map's constructor, destructor, test of a restriction and
// the computing of its cells; the walls of a random map: the searches
// over a map's cells that find each player's walls (findWalls and its
// helpers, 0x7ed280 to 0x7f11f0); and the search for a way over the
// regions (findPath and its helpers, 0x7ed600 to 0x7f1100), which the
// pathing system's canReachPlace asks.

#include "game/baseworld.h"

#include <stddef.h>
#include <string.h>

#include <vector>

#include "Decomp/Placeholders.h"
#include "game/world/worldplayerbase.h"
#include "m_s_obj.h"
#include "obstructionmanager.h"
#include "stat_obj.h"
#include "terrain.h"

// A column of a map's byte grid set to a value, byte by byte (the executable
// fills it with rep stos inline). Inline.
static inline void fillColumn(unsigned char *column, int size, unsigned char value)
{
    if (size > 0) {
        for (int i = 0; i < size; i++)
            column[i] = value;
    }
}

// A run of bytes cleared one by one: the compiler makes the loop the
// executable's inline rep stosd, then rep stosb of the size's last two bits.
static inline void clearBytes(void *block, unsigned int size)
{
    unsigned char *byte = static_cast<unsigned char *>(block);
    for (unsigned int i = 0; i < size; i++)
        byte[i] = 0;
}

// A copy byte by byte as an indexed loop (inline: the executable expands it,
// the source addressed by its distance from the target; lever ch).
static inline void copyBytesIndexed(void *to, const void *from, unsigned int size)
{
    char *target = static_cast<char *>(to);
    const char *source = static_cast<const char *>(from);
    for (unsigned int i = 0; i < size; i++)
        target[i] = source[i];
}

// 0x7ece90
// TODO(decomp): each grid's columns are made as many as its rows, not as its
// columns, as the executable has it (the maps are square).
TerrainRegionMap::TerrainRegionMap(BaseWorld *world, std::vector<TerrainAccessibility> *restriction)
{
    m_world = world;
    m_tileRows = world->m_map->m_tileRows;
    m_open = NULL;
    m_openTail = NULL;
    m_openLast = NULL;
    m_openCount = 0;
    m_list18.m_next = NULL;
    m_closed.m_next = NULL;
    m_free.m_next = NULL;
    m_accessibility = *restriction;
    m_topCellSize = 8;
    m_width = m_world->m_map->m_width;
    m_height = m_world->m_map->m_height;
    m_maxX = m_width - 1;
    m_maxY = m_height - 1;
    int width = (m_width + 7) / 8 * 8;
    int height = (m_height + 7) / 8 * 8;
    if (width < 1 || height < 1) {
        m_grids = NULL;
    } else {
        m_grids = new TerrainRegionCell **[4];
        for (int level = 0; level < 4; level++) {
            m_gridWidths[level] = width;
            m_gridMaxX[level] = width - 1;
            m_gridHeights[level] = height;
            m_gridMaxY[level] = height - 1;
            m_grids[level] = new TerrainRegionCell *[width];
            for (int x = 0; x < height; x++)
                m_grids[level][x] = new TerrainRegionCell[height];
            width >>= 1;
            height >>= 1;
        }
    }
    resetCells();
    update(0, 0, m_width, m_height);
    for (int i = 0; i < m_world->m_map->m_width * 16; i++) {
        TerrainRegionNode *node = new TerrainRegionNode;
        node->m_next = m_free.m_next;
        m_free.m_next = node;
    }
}

// 0x7ed0f0
TerrainRegionMaps::TerrainRegionMaps(BaseWorld *world)
{
    m_world = world;
    m_maps = NULL;
    m_count = 0;
}

// 0x7ed110
// The cells are let go of one by one as they were not made (an array's
// delete would be the match of an array's new).
TerrainRegionMap::~TerrainRegionMap()
{
    if (m_grids != NULL) {
        for (int level = 0; level < 4; level++) {
            for (int x = 0; x < m_gridWidths[level]; x++)
                delete m_grids[level][x];
            delete m_grids[level];
        }
        delete[] m_grids;
    }
    while (m_free.m_next != NULL) {
        TerrainRegionNode *next = m_free.m_next->m_next;
        delete m_free.m_next;
        m_free.m_next = next;
    }
}

// 0x7ed240
TerrainRegionMaps::~TerrainRegionMaps()
{
    clear();
}

// 0x7ed280
void TerrainRegionMap::addNeighbour(int x, int y, TerrainRegionNode *parent, unsigned char side, bool diagonal)
{
    if (x < m_updateMinX || x > m_updateMaxX || y < m_updateMinY || y > m_updateMaxY)
        return;
    TerrainRegionCell *column = m_grids[0][x];
    if ((column[y].m_exits & 0x10) != 0)
        return;
    int cost;
    if (side == 2 || side == 4) {
        cost = y != m_updateMinY ? -1 : 0;
        if (y == m_updateMaxY) {
            cost = -100;
            goto costed;
        }
    } else {
        cost = x != m_updateMinX ? -1 : 0;
        if (x == m_updateMaxX) {
            cost = -100;
            goto costed;
        }
    }
    if (cost == -1) {
        Terrain *terrain = getTerrainAt(x, y);
        if (terrain->isIce()) {
            cost = 600;
        } else if (x == 0 || y == 0 || x == m_maxX || y == m_maxY) {
            cost = 10;
        } else if (column[y].m_exits == 0) {
            if (hasBlockingObject(x, y) || hasBlockingObject(x + 1, y) || hasBlockingObject(x, y + 1)
                || hasBlockingObject(x - 1, y) || hasBlockingObject(x, y - 1)) {
                cost = 300;
            } else {
                cost = 10;
                switch (side) {
                case 1:
                    cost = y - m_updateMinY + 10;
                    break;
                case 2:
                    cost = x - m_updateMinX + 10;
                    break;
                case 4:
                    cost = m_updateMaxX - x + 10;
                    break;
                case 8:
                    cost = m_updateMaxY - y + 10;
                    break;
                }
            }
        } else {
            if (terrain->isIce())
                cost = 600;
            else
                cost = terrain->isWalkableShallows() ? 300 : 100;
            if (diagonal)
                cost += 10;
        }
        if (m_walls[x][y] != 0)
            cost = 2000;
    }
costed:
    cost += (int)parent->m_cost;
    int estimate;
    if (side == 2 || side == 4)
        estimate = m_updateMaxY - y;
    else
        estimate = m_updateMaxX - x;
    pushOpen(makeNode(x, y, 0, (float)cost, (float)estimate, parent, 0, 0, 0), false);
    column[y].m_exits += 0x10;
}

// 0x7ed500
// The tests (cmpscan) in the executable's operand order and NaN
// sense (comiss tail, total; jb: a NaN total goes to the tail; comiss
// total, node; jbe: a NaN goes before the node), a behaviour fix: 0.986.
void TerrainRegionMap::pushOpen(TerrainRegionNode *node, bool atFront)
{
    if (node == NULL)
        return;
    m_openCount++;
    if (!atFront) {
        TerrainRegionNode *at = m_open;
        TerrainRegionNode **link = &m_open;
        if (at != NULL) {
            float total = node->m_total;
            if (!(m_openTail->m_total >= total)) {
                node->m_next = NULL;
                m_openTail->m_next = node;
                m_openTail = node;
                m_openLast = node;
                return;
            }
            if (total > m_openLast->m_total) {
                link = &m_openLast->m_next;
                at = *link;
            }
            while (at != NULL) {
                if (!(total > at->m_total)) {
                    node->m_next = at;
                    *link = node;
                    m_openLast = node;
                    return;
                }
                link = &at->m_next;
                at = *link;
            }
            *link = node;
            m_openLast = node;
            if (node->m_next == NULL)
                m_openTail = node;
            return;
        }
    }
    node->m_next = m_open;
    m_open = node;
    if (m_openTail == NULL)
        m_openTail = node;
    m_openLast = node;
}

// 0x7ed5c0
void TerrainRegionMap::pushNode(TerrainRegionNode *list, TerrainRegionNode *node, bool atFront)
{
    if (node == NULL)
        return;
    TerrainRegionNode **link = &list->m_next;
    TerrainRegionNode *at = *link;
    if (!atFront) {
        if (at == NULL) {
            *link = node;
            return;
        }
        do {
            if (!(node->m_total > at->m_total))
                goto insert;
            link = &at->m_next;
            at = *link;
        } while (at != NULL);
        *link = node;
        return;
    }
insert:
    node->m_next = at;
    *link = node;
}

// 0x7ed600
// 0.902: the calls, tests and stores follow the executable's; it lays the
// blocks out in another order and keeps other values in its frame. Now
// 0.916 with the step's square root stored as a float before the cost
// is added (the executable adds in float, not in x87; the
// same result either way).
TerrainRegionNode *TerrainRegionMap::openRegion(int level, int x, int y, float cost, TerrainRegionNode *parent,
                                                unsigned char side)
{
    TerrainRegionCell *column = m_grids[level][x];
    unsigned char exits = column[y].m_exits;
    if ((exits & side) == 0)
        return NULL;
    unsigned char flags = column[y].m_flags;
    TerrainRegionNode *node;
    if ((flags & 0x20) == 0) {
        if ((flags & 0x40) == 0) {
            if ((node = openRegion(level + 1, x >> 1, y >> 1, cost, parent, side)) != NULL)
                return node;
            return NULL;
        }
        level--;
        x *= 2;
        y *= 2;
        if ((side & 3) != 0 && (node = openRegion(level, x, y, cost, parent, side)) != NULL)
            return node;
        if ((side & 5) != 0 && (node = openRegion(level, x + 1, y, cost, parent, side)) != NULL)
            return node;
        if ((side & 10) != 0 && (node = openRegion(level, x, y + 1, cost, parent, side)) != NULL)
            return node;
        if ((side & 0xc) != 0 && (node = openRegion(level, x + 1, y + 1, cost, parent, side)) != NULL)
            return node;
        return NULL;
    }
    if ((exits & 0x20) != 0)
        return NULL;
    int tileX = x;
    int tileY = y;
    if (level > 0) {
        int half = 1 << (level - 1);
        tileX = (x << level) + half;
        tileY = (y << level) + half;
    }
    bool turned = false;
    TerrainRegionNode *grandparent = parent->m_parent;
    int dx;
    int dy;
    if (grandparent != NULL && parent->m_turned == 0
        && ((side == 2 || side == 4) ? (parent->m_side == 1 || parent->m_side == 8)
                                     : (parent->m_side == 2 || parent->m_side == 4))) {
        turned = true;
        dx = grandparent->m_tileX - tileX;
        dy = grandparent->m_tileY - tileY;
        cost = grandparent->m_cost * 1.1f;
    } else {
        dx = parent->m_tileX - tileX;
        dy = parent->m_tileY - tileY;
    }
    float step = (float)sqrt((double)(dy * dy + dx * dx));
    step = step + cost;
    float estimate = (float)sqrt((double)((m_targetY - tileY) * (m_targetY - tileY) + (m_targetX - tileX) * (m_targetX - tileX)));
    node = makeNode(x, y, level, step, estimate, parent, side, tileX, tileY);
    if (m_openLast == NULL || node->m_total > m_openLast->m_total)
        pushOpen(node, false);
    else
        pushNode(&m_list18, node, false);
    node->m_turned = turned;
    if ((column[y].m_exits & 0x10) == 0)
        column[y].m_exits += 0x10;
    if ((column[y].m_flags & 0x10) == 0)
        return NULL;
    return node;
}

// 0x7ed8f0
// 0.909 with dy as one-element
// arrays (lever ag, arr3 --wide): frame slots of their own.
// Layout only (two attempts): the executable works the two
// distances out before it reads the cell; this build after.
// Each bound computed first, then cut (`v = e; if (v < 0) v = 0;`).
// Plain locals cut by ternaries (the executable's cmovns
// on the differences) give 0.805; not used.
int TerrainRegionMap::cellDistance(int toX, int toY, int level, int x, int y)
{
    int dy[1] = {toY - y};
    if (dy[0] < 0)
        dy[0] = 0;
    int dx = toX - x;
    if (dx < 0)
        dx = 0;
    int distance = dy[0] + dx;
    TerrainRegionCell *column = m_grids[level][x];
    if ((column[y].m_flags & 0xf) != 0xf && column[y].m_exits != 0)
        return distance;
    return -1;
}

// 0x7ed950
bool TerrainRegionMap::cellInRange(int level, int x, int y, float targetX, float targetY, float radius, float range)
{
    if (m_updateMinX >> level > x || m_updateMinY >> level > y || m_updateMaxX >> level < x
        || m_updateMaxY >> level < y)
        return false;
    range += 0.5f;
    y <<= level;
    x <<= level;
    int size = 1 << level;
    int lastY = y - 1 + size;
    int lastX = x - 1 + size;
    for (; x <= lastX; x++) {
        for (int cy = y; cy <= lastY; cy++) {
            if (m_grids[0][x][cy].m_exits == 0)
                continue;
            float dx = (float)x - (targetX - 0.5f);
            if (0.0f > dx)
                dx = -dx;
            if (dx > radius)
                dx -= radius;
            else
                dx = 0.0f;
            if (dx > range)
                continue;
            float dy = (float)cy - (targetY - 0.5f);
            if (0.0f > dy)
                dy = -dy;
            if (dy > radius)
                dy -= radius;
            else
                dy = 0.0f;
            if (dy > range)
                continue;
            if (range * range >= dy * dy + dx * dx)
                return true;
        }
    }
    return false;
}

// 0x7edab0
// TODO(decomp): a restriction of another number of terrains counts as
// answered for, as the executable has it.
bool TerrainRegionMap::matches(std::vector<TerrainAccessibility> *restriction)
{
    if (m_accessibility.size() == restriction->size()) {
        for (unsigned int i = 0; i < m_accessibility.size(); i++) {
            if (m_accessibility[i].m_value != (*restriction)[i].m_value)
                return false;
        }
    }
    return true;
}

// 0x7edb10
void TerrainRegionMaps::clear()
{
    if (m_count > 0) {
        for (int i = 0; i < m_count; i++) {
            TerrainRegionMap *map = m_maps[i];
            if (map != NULL)
                delete map;
        }
        delete[] m_maps;
        m_maps = NULL;
    }
    if (g_obstructionManager != NULL)
        g_obstructionManager->setChangeCallback(onObstructionChanged, NULL);
    m_count = 0;
}

// 0x7edb80
// 0.897 with a test or ternary in the executable's sense
// (ifflip, lever cy).
// Besides: the tests, loads and stores follow the executable's; it keeps the
// four bounds and the start in other frame slots.
// TODO(decomp): on a left or right side, the search back from the middle
// reads the column of the row it searches (*y), not *x, as the executable
// has it.
// firstY declared after lastY (declup swap: 0.900).
bool TerrainRegionMap::entryTile(TerrainRegionNode *node, int *x, int *y)
{
    TerrainRegionNode *parent = node->m_parent;
    if (parent == NULL)
        return false;
    int level = parent->m_level;
    unsigned char side = node->m_side;
    int firstX = 0;
    int lastX = 0;
    int lastY = 0;
    int firstY = 0;
    int cellX;
    int cellY;
    if (node->m_level <= level) {
        cellX = node->m_x;
        cellY = node->m_y;
        level = node->m_level;
    } else {
        cellX = parent->m_x;
        cellY = parent->m_y;
    }
    if (side == 1) {
        int start = cellX << level;
        *x = start;
        if (level > 0) {
            firstX = start;
            lastX = (1 << level) + start - 1;
            *x = (1 << (level - 1)) + start;
        }
        *y = node->m_y << node->m_level;
    } else if (side == 8) {
        int start = cellX << level;
        *x = start;
        if (level > 0) {
            firstX = start;
            lastX = (1 << level) + start - 1;
            *x = (1 << (level - 1)) + start;
        }
        *y = ((node->m_y + 1) << node->m_level) - 1;
    } else if (side == 2) {
        int start = cellY << level;
        *y = start;
        if (level > 0) {
            firstY = start;
            lastY = start - 1 + (1 << level);
            *y = (1 << (level - 1)) + start;
        }
        *x = node->m_x << node->m_level;
    } else if (side == 4) {
        int start = cellY << level;
        *y = start;
        if (level > 0) {
            firstY = start;
            lastY = start - 1 + (1 << level);
            *y = (1 << (level - 1)) + start;
        }
        *x = ((node->m_x + 1) << node->m_level) - 1;
    }
    if (level > 0) {
        if (side == 1 || side == 8) {
            int start = *x;
            int distance = 99999;
            int found = start;
            for (int i = start; i <= lastX; i++) {
                if ((m_grids[0][i][*y].m_exits & side) != 0) {
                    distance = i - start;
                    found = i;
                    break;
                }
            }
            for (int i = start; i >= firstX && distance > 0; i--, distance--) {
                if ((m_grids[0][i][*y].m_exits & side) != 0) {
                    found = i;
                    break;
                }
            }
            *x = found;
        } else {
            int start = *y;
            int distance = 99999;
            int found = start;
            for (int i = start; i <= lastY; i++) {
                if ((m_grids[0][*x][i].m_exits & side) != 0) {
                    distance = i - *y;
                    found = i;
                    break;
                }
            }
            for (int i = *y; i >= firstY && distance > 0; i--, distance--) {
                if ((m_grids[0][*y][i].m_exits & side) != 0) {
                    found = i;
                    break;
                }
            }
            *y = found;
        }
    }
    if (*x > m_maxX)
        *x = m_maxX;
    if (*y > m_maxY)
        *y = m_maxY;
    return true;
}

// 0x7ede40
// 0.897 with the corners ordered as ternaries on
// `x1 >= x0` (the executable's cmovge pairs) and the loops' shifted bounds
// named before the loops, as it computes them; the floors written
// `x >= 0 ? x : 0` (its cmovns) or as new locals give 0.892: registers.
// maxY as one-element
// arrays (lever ag, arr3 --wide): frame slots of their own.
void TerrainRegionMap::markArea(int x0, int y0, int x1, int y1, bool closed)
{
    int maxX = x1 >= x0 ? x1 : x0;
    int minX = x1 >= x0 ? x0 : x1;
    int maxY = y1 >= y0 ? y1 : y0;
    int minY = y1 >= y0 ? y0 : y1;
    minX = minX < 0 ? 0 : minX;
    minY = minY < 0 ? 0 : minY;
    if (maxX >= m_width)
        maxX = m_maxX;
    if (maxY >= m_height)
        maxY = m_maxY;
    m_updateMinX = minX;
    m_updateMaxX = maxX;
    m_updateMinY = minY;
    m_updateMaxY = maxY;
    int lastX = maxX >> 3;
    int firstY = minY >> 3;
    int firstX = minX >> 3;
    int lastY = maxY >> 3;
    for (int x = firstX; x <= lastX; x++) {
        for (int y = firstY; y <= lastY; y++)
            markCell(3, x, y, closed);
    }
}

// 0x7edf00
// (0.961, from 0.963: pushNode is a member, and this build keeps `this`
// for its calls in another register since.)
// TODO(decomp): the line's last row is limited by the map's last column, not
// its last row, as the executable has it (the maps are square).
void TerrainRegionMap::findWallLine(int x0, int y0, int x1, int y1, int player, unsigned char side,
                                    unsigned char mask)
{
    if (x0 >= m_width || x1 < 0 || y0 >= m_height || y1 <= 0)
        return;
    int minX = x0 >= 0 ? x0 : 0;
    m_updateMinX = minX;
    if (x1 > m_maxX)
        x1 = m_maxX;
    int minY = y0 >= 0 ? y0 : 0;
    m_updateMaxX = x1;
    if (y1 > m_maxX)
        y1 = m_maxX;
    m_updateMinY = minY;
    m_updateMaxY = y1;
    int startX = minX;
    int startY = y1;
    switch (side) {
    case 1:
        break;
    case 2:
        startX = x1;
    case 4:
    case 8:
        startY = minY;
        break;
    default:
        startX = 0;
        startY = 0;
    }
    TerrainRegionNode *node = makeNode(startX, startY, 0, 0.0f, 0.0f, NULL, 0, 0, 0);
    node->m_cell->m_exits += 0x10;
    pushOpen(node, false);
    bool found = false;
    node = m_open;
    while (node != NULL) {
        switch (side) {
        case 1:
            if (node->m_x == x1)
                found = true;
            break;
        case 2:
        case 4:
            if (node->m_y == y1)
                found = true;
            break;
        case 8:
            if (node->m_x == x1)
                found = true;
            break;
        }
        if (found)
            break;
        m_open = node->m_next;
        m_openLast = m_open;
        if (m_open == NULL)
            m_openTail = NULL;
        pushNode(&m_closed, node, true);
        addNeighbour(node->m_x + 1, node->m_y + 1, node, side, true);
        addNeighbour(node->m_x - 1, node->m_y + 1, node, side, true);
        addNeighbour(node->m_x + 1, node->m_y - 1, node, side, true);
        addNeighbour(node->m_x - 1, node->m_y - 1, node, side, true);
        addNeighbour(node->m_x + 1, node->m_y, node, side, false);
        addNeighbour(node->m_x - 1, node->m_y, node, side, false);
        addNeighbour(node->m_x, node->m_y + 1, node, side, false);
        addNeighbour(node->m_x, node->m_y - 1, node, side, false);
        node = m_open;
    }
    if (found && node != NULL) {
        for (; node != NULL; node = node->m_parent) {
            unsigned char *wall = &m_walls[node->m_x][node->m_y];
            if ((mask & *wall) == 0)
                *wall += mask;
        }
    }
    while (m_open != NULL) {
        TerrainRegionNode *next = m_open->m_next;
        m_open->m_cell->m_exits -= 0x10;
        pushNode(&m_free, m_open, true);
        m_open = next;
    }
    m_openTail = NULL;
    m_openLast = NULL;
    while (m_closed.m_next != NULL) {
        TerrainRegionNode *next = m_closed.m_next->m_next;
        m_closed.m_next->m_cell->m_exits -= 0x10;
        pushNode(&m_free, m_closed.m_next, true);
        m_closed.m_next = next;
    }
}

// 0x7ee1e0
TerrainWall *TerrainRegionMap::findWalls(int inner, int outer, bool byTerrain)
{
    m_reached = new unsigned char *[m_width];
    for (int x = 0; x < m_width; x++) {
        m_reached[x] = new unsigned char[m_height];
        clearBytes(m_reached[x], m_height);
    }
    m_walls = new unsigned char *[m_width];
    for (int x = 0; x < m_width; x++) {
        m_walls[x] = new unsigned char[m_height];
        fillColumn(m_walls[x], m_height, 0);
    }
    for (int player = 1; player < (int)m_world->m_players.size(); player++) {
        unsigned char mask = 1 << (player - 1);
        int x = m_world->m_players[player]->getTownCenterX();
        int y = m_world->m_players[player]->getTownCenterY();
        findWallLine(x - outer, y - outer, x - inner, y + outer, player, 2, mask);
        findWallLine(x + inner, y - outer, x + outer, y + outer, player, 4, mask);
        findWallLine(x - outer, y - outer, x + outer, y - inner, player, 1, mask);
        findWallLine(x - outer, y + inner, x + outer, y + outer, player, 8, mask);
    }
    keepReachedWalls(byTerrain);
    keepEnemyReachedWalls(byTerrain);
    if (byTerrain)
        thinWalls();
    TerrainWall *walls = new TerrainWall[m_world->m_players.size()];
    for (int i = 0; i < (int)m_world->m_players.size(); i++) {
        walls[i].m_count = 0;
        walls[i].m_segments = NULL;
    }
    collectWalls(walls);
    for (int x = 0; x < m_width; x++)
        delete m_reached[x];
    delete[] m_reached;
    for (int x = 0; x < m_width; x++)
        delete m_walls[x];
    delete[] m_walls;
    return walls;
}

// 0x7ee510
bool TerrainRegionMap::lastStandablePoint(float fromX, float fromY, float toX, float toY, float *outX, float *outY)
{
    bool found = false;
    UnitPath *path = m_world->newPath();
    if (path != NULL) {
        if (findPath(path, fromX, fromY, toX, toY, 0.0f, 0.0f, 0, 0, NULL)) {
            int i = path->m_pointCount;
            while (i > 0) {
                i--;
                Vector3 point = *path->getPoint(i);
                if (m_grids[0][(int)point.x][(int)point.z].m_exits != 0) {
                    found = true;
                    *outX = point.x;
                    *outY = point.z;
                    break;
                }
            }
        }
        m_world->deletePath(path);
    }
    return found;
}

// 0x7ee600
// 0.952 with the quarter's place picked into new
// locals by a switch whose every case (and the default) stores both, the
// sums made once for the calls and the switch (lever dq): the executable's
// jump table. The calls and the choice follow the executable's; it
// jumps to the chosen quarter by a table (tests without the switch).
// The last best kept too, or the cases as `y = y + 1` with a
// default, change nothing (this build makes the last choice a cmov).
void TerrainRegionMap::closestTile(TerrainRegionNode *node, int *outX, int *outY, int toX, int toY)
{
    int level = node->m_level;
    int x = node->m_x;
    if (level == 0) {
        *outX = x;
        *outY = node->m_y;
        return;
    }
    int y = node->m_y;
    for (; level > 0; level--) {
        int sub = level - 1;
        int goalX = toX >> sub;
        int goalY = toY >> sub;
        x *= 2;
        y *= 2;
        int d0 = cellDistance(goalX, goalY, sub, x, y);
        int nextY = y + 1;
        int d1 = cellDistance(goalX, goalY, sub, x, nextY);
        int nextX = x + 1;
        int d2 = cellDistance(goalX, goalY, sub, nextX, y);
        int d3 = cellDistance(goalX, goalY, sub, nextX, nextY);
        int best = 99999;
        int which = -1;
        if (d0 >= 0 && best > d0) {
            which = 0;
            best = d0;
        }
        if (d1 >= 0 && best > d1) {
            which = 1;
            best = d1;
        }
        if (d2 >= 0 && best > d2) {
            which = 2;
            best = d2;
        }
        if (d3 >= 0 && best > d3)
            which = 3;
        int newX;
        int newY;
        switch (which) {
        case 0:
            newX = x;
            newY = y;
            break;
        case 1:
            newX = x;
            newY = nextY;
            break;
        case 2:
            newX = nextX;
            newY = y;
            break;
        case 3:
            newX = nextX;
            newY = nextY;
            break;
        default:
            newX = x;
            newY = y;
            break;
        }
        x = newX;
        y = newY;
    }
    *outX = x;
    *outY = y;
}

// 0x7ee760
TerrainRegionNode *TerrainRegionMap::searchRegions(int level, int x, int y, int fromX, int fromY)
{
    if (m_grids[level][x][y].m_exits == 0)
        return NULL;
    float estimate = (float)sqrt((double)((m_targetY - fromY) * (m_targetY - fromY) + (m_targetX - fromX) * (m_targetX - fromX)));
    TerrainRegionNode *node = makeNode(x, y, level, 0.0f, estimate, NULL, 0, fromX, fromY);
    pushOpen(node, false);
    if ((node->m_cell->m_flags & 0x10) != 0)
        return node;
    node->m_cell->m_exits += 0x10;
    TerrainRegionNode *found = NULL;
    m_closestDistance = 999999.0f;
    m_closest = NULL;
    for (;;) {
        node = m_open;
        if (node == NULL && m_list18.m_next == NULL)
            return found;
        if (m_list18.m_next != NULL) {
            do {
                TerrainRegionNode *next = m_list18.m_next->m_next;
                pushOpen(m_list18.m_next, false);
                m_list18.m_next = next;
            } while (m_list18.m_next != NULL);
            node = m_open;
        }
        TerrainRegionCell *cell = node->m_cell;
        unsigned char exits = cell->m_exits;
        m_open = node->m_next;
        m_openLast = m_open;
        if (m_open == NULL)
            m_openTail = NULL;
        m_openCount--;
        pushNode(&m_closed, node, true);
        if ((exits & 0x20) != 0)
            continue;
        cell->m_exits += 0x20;
        float distance = node->m_total - node->m_cost;
        if (distance < m_closestDistance) {
            m_closest = node;
            m_closestDistance = distance;
        }
        if ((exits & 2) != 0
            && (found = openRegion(node->m_level, node->m_x - 1, node->m_y, node->m_cost, node, 4)) != NULL)
            return found;
        if ((exits & 4) != 0
            && (found = openRegion(node->m_level, node->m_x + 1, node->m_y, node->m_cost, node, 2)) != NULL)
            return found;
        if ((exits & 1) != 0
            && (found = openRegion(node->m_level, node->m_x, node->m_y - 1, node->m_cost, node, 8)) != NULL)
            return found;
        if ((exits & 8) != 0
            && (found = openRegion(node->m_level, node->m_x, node->m_y + 1, node->m_cost, node, 1)) != NULL)
            return found;
    }
}

// 0x7ee980
// 0.940 with a test or ternary in the executable's sense
// (ifflip, lever cy).
// Node as one-element
// arrays (lever ag, arr3 --wide): frame slots of their own.
// Besides: the calls, stores and results follow the executable's; it
// converts the start's place at each use, this build keeps the floats in
// its frame.
unsigned char TerrainRegionMap::findPath(UnitPath *path, float fromX, float fromY, float toX, float toY,
                                         float radius, float range, int unused, int areaCount, TerrainArea *areas)
{
    Vector3 point;
    int goalX = (int)toX;
    int goalY = (int)toY;
    for (int i = 0; i < areaCount; i++)
        markArea(areas[i].m_x0, areas[i].m_y0, areas[i].m_x1, areas[i].m_y1, true);
    if ((int)fromX < 0 || (int)fromX >= m_width || (int)fromY < 0 || (int)fromY >= m_height || goalX < 0
        || goalX >= m_width || goalY < 0 || goalY >= m_height)
        return 0;
    markTarget(toX, toY, radius, range, true);
    TerrainRegionNode *found = NULL;
    m_closest = NULL;
    for (int level = 3; level >= 0; level--) {
        int x = (int)fromX >> level;
        int y = (int)fromY >> level;
        if (level == 0 || (m_grids[level][x][y].m_flags & 0x20) != 0) {
            found = searchRegions(level, x, y, (int)fromX, (int)fromY);
            break;
        }
    }
    TerrainRegionNode *node[1] = {found};
    if (found == NULL)
        node[0] = m_closest;
    unsigned char result = (found == NULL) + 1;
    path->m_pointCount = 0;
    if (node[0] != NULL) {
        m_wayX = goalX;
        m_wayY = goalY;
        int x;
        int y;
        if (found == NULL || m_grids[0][goalX][goalY].m_exits == 0) {
            closestTile(node[0], &x, &y, goalX, goalY);
            point.x = (float)x + 0.5f;
            point.z = (float)y + 0.5f;
        } else {
            point.x = toX;
            point.z = toY;
        }
        path->prependPoint(point);
        entryTile(node[0], &x, &y);
        do {
            TerrainRegionNode *next = node[0]->m_parent;
            int towardX;
            int towardY;
            if (next == NULL || next->m_parent == NULL || !entryTile(next->m_parent, &towardX, &towardY)) {
                towardX = (int)fromX;
                towardY = (int)fromY;
            }
            if (crossingTile(node[0], &x, &y, towardX, towardY, m_wayX, m_wayY)) {
                point.x = (float)x + 0.5f;
                point.z = (float)y + 0.5f;
                path->prependPoint(point);
                m_wayY = y;
                m_wayX = x;
                next = node[0]->m_parent;
            }
            node[0] = next;
        } while (node[0] != NULL);
        point.x = fromX;
        point.z = fromY;
        path->prependPoint(point);
    } else {
        result = 3;
    }
    markTarget(toX, toY, radius, range, false);
    while (m_list18.m_next != NULL) {
        TerrainRegionNode *next = m_list18.m_next->m_next;
        m_list18.m_next->m_cell->m_exits &= 0xf;
        pushNode(&m_free, m_list18.m_next, true);
        m_list18.m_next = next;
    }
    while (m_open != NULL) {
        TerrainRegionNode *next = m_open->m_next;
        m_open->m_cell->m_exits &= 0xf;
        pushNode(&m_free, m_open, true);
        m_openCount--;
        m_open = next;
    }
    m_openTail = NULL;
    m_openLast = NULL;
    while (m_closed.m_next != NULL) {
        TerrainRegionNode *next = m_closed.m_next->m_next;
        m_closed.m_next->m_cell->m_exits &= 0xf;
        pushNode(&m_free, m_closed.m_next, true);
        m_closed.m_next = next;
    }
    for (int i = 0; i < areaCount; i++)
        markArea(areas[i].m_x0, areas[i].m_y0, areas[i].m_x1, areas[i].m_y1, false);
    return result;
}

// 0x7eeda0
// 0.938 with a test or ternary in the executable's sense
// (ifflip, lever cy).
// The level test as `fine < level`.
// Besides: the tests, the division and the searches follow the
// executable's; it keeps the bounds in other frame slots and registers.
bool TerrainRegionMap::crossingTile(TerrainRegionNode *node, int *outX, int *outY, int towardX, int towardY,
                                    int wayX, int wayY)
{
    TerrainRegionNode *parent = node->m_parent;
    if (parent == NULL)
        return false;
    int level = node->m_level;
    int crossX = -1;
    int fine = parent->m_level;
    unsigned char side = node->m_side;
    int cellX;
    int cellY;
    if (fine < level) {
        cellX = parent->m_x;
        cellY = parent->m_y;
    } else {
        cellX = node->m_x;
        cellY = node->m_y;
        fine = level;
    }
    towardX -= wayX;
    towardY -= wayY;
    int x;
    int y;
    int firstX;
    int lastX;
    int firstY;
    int lastY;
    int crossY;
    if (side != 1 && side != 8) {
        firstX = node->m_x << level;
        lastX = ((node->m_x + 1) << level) - 1;
        firstY = cellY << fine;
        lastY = ((cellY + 1) << fine) - 1;
        crossY = wayY;
        int offset;
        if (side == 2) {
            x = firstX;
            offset = firstX > wayX ? 0 : firstX - wayX;
        } else {
            x = lastX;
            offset = lastX >= wayX ? lastX - wayX : 0;
        }
        if (offset != 0 && towardX != 0)
            crossY = offset * towardY / towardX + wayY;
    } else {
        firstX = cellX << fine;
        lastX = ((cellX + 1) << fine) - 1;
        firstY = node->m_y << level;
        lastY = ((node->m_y + 1) << level) - 1;
        if (lastX > m_maxX)
            lastX = m_maxX;
        if (lastY > m_maxY)
            lastY = m_maxY;
        int offset;
        if (side == 1) {
            y = firstY;
            offset = firstY > wayY ? 0 : firstY - wayY;
        } else {
            y = lastY;
            offset = lastY >= wayY ? lastY - wayY : 0;
        }
        crossX = wayX;
        if (offset != 0 && towardY != 0)
            crossX = offset * towardX / towardY + wayX;
        crossY = -1;
    }
    if (side != 1 && side != 8) {
        y = -1;
        if (crossY <= firstY) {
            for (int i = firstY; i <= lastY; i++) {
                if ((m_grids[0][x][i].m_exits & side) != 0) {
                    y = i;
                    break;
                }
            }
        } else if (crossY >= lastY) {
            for (int i = lastY; i >= firstY; i--) {
                if ((m_grids[0][x][i].m_exits & side) != 0) {
                    y = i;
                    break;
                }
            }
        } else {
            int distance = 99999;
            for (int i = crossY; i <= lastY; i++) {
                if ((m_grids[0][x][i].m_exits & side) != 0) {
                    y = i;
                    distance = i - crossY;
                    break;
                }
            }
            for (int i = crossY; distance > 0 && i >= firstY; i--, distance--) {
                if ((m_grids[0][x][i].m_exits & side) != 0) {
                    y = i;
                    break;
                }
            }
        }
    } else {
        x = -1;
        if (crossX <= firstX) {
            for (int i = firstX; i <= lastX; i++) {
                if ((m_grids[0][i][y].m_exits & side) != 0) {
                    x = i;
                    break;
                }
            }
        } else if (crossX >= lastX) {
            for (int i = lastX; i >= firstX; i--) {
                if ((m_grids[0][i][y].m_exits & side) != 0) {
                    x = i;
                    break;
                }
            }
        } else {
            int distance = 99999;
            for (int i = crossX; i <= lastX; i++) {
                if ((m_grids[0][i][y].m_exits & side) != 0) {
                    x = i;
                    distance = i - crossX;
                    break;
                }
            }
            for (int i = crossX; distance > 0 && i >= firstX; i--, distance--) {
                if ((m_grids[0][i][y].m_exits & side) != 0) {
                    x = i;
                    break;
                }
            }
        }
    }
    *outX = x;
    *outY = y;
    return true;
}

// 0x7ef0f0
TerrainRegionMap *TerrainRegionMaps::find(std::vector<TerrainAccessibility> *restriction)
{
    for (int i = 0; i < m_count; i++) {
        if (m_maps[i]->matches(restriction) == true)
            return m_maps[i];
    }
    return NULL;
}

// 0x7ef140
TerrainRegionMap *TerrainRegionMaps::findFor(RGE_Master_Static_Object *master)
{
    if (master == NULL)
        return NULL;
    return find(&m_world->m_terrainRestrictions[master->m_terrainRestriction]);
}

// The terrain a tile is passed over as: the one at +0x21 when it has one,
// else its own. Inline: the executable expands it at each tile.
static inline int tileTerrain(const RGE_Tile &tile)
{
    unsigned char overlay = tile.unk_0x21;
    unsigned char own = tile.m_terrain;
    return overlay == 0xff ? own : overlay;
}

// 0x7ef170
TerrainRegionNode *TerrainRegionMap::makeNode(int x, int y, int level, float cost, float estimate,
                                              TerrainRegionNode *parent, char unk_0x28, int unk_0x10,
                                              int unk_0x14)
{
    TerrainRegionNode *node = m_free.m_next;
    if (node != NULL)
        m_free.m_next = node->m_next;
    else
        node = new TerrainRegionNode;
    node->m_cost = cost;
    node->m_parent = parent;
    node->m_side = unk_0x28;
    node->m_x = x;
    node->m_y = y;
    node->m_level = level;
    node->m_total = cost + estimate;
    node->m_next = NULL;
    node->m_cell = &m_grids[level][x][y];
    node->m_tileX = unk_0x10;
    node->m_tileY = unk_0x14;
    return node;
}

// 0x7ef200
// `exits` declared and cleared first (its frame
// slot or register; scratch declup.py).
// Besides: the tests, loads and stores follow the executable's; it keeps
// `this` and the column's offset in its frame and loads the terrains in
// another order. This build widens tileTerrain's choice
// again after the cmove (movzx ecx, cl) where the executable does not; the
// choice's operands cast to int 0.810, an int `own` and an `if` 0.788:
// kept.
// 0.877 with the exits declared at their first use
// (declup4; constant-initialised, no use in between).
void TerrainRegionMap::computeTile(int x, int y, TerrainRegionCell *cell)
{
    int terrain = tileTerrain(m_tileRows[y][x]);
    if (m_accessibility[terrain].m_value <= 0.0f || (g_obstructionManager->m_tileFlags[y][x] & 0x4000) != 0) {
        cell->m_exits = 0;
        return;
    }
    cell->m_exits = 0;
    unsigned char exits = 0;
    if (x > 0) {
        terrain = tileTerrain(m_tileRows[y][x - 1]);
        if (m_accessibility[terrain].m_value > 0.0f && (g_obstructionManager->m_tileFlags[y][x - 1] & 0x4000) == 0) {
            exits = 2;
            cell->m_exits = 2;
        }
    }
    if (y > 0) {
        terrain = tileTerrain(m_tileRows[y - 1][x]);
        if (m_accessibility[terrain].m_value > 0.0f && (g_obstructionManager->m_tileFlags[y - 1][x] & 0x4000) == 0) {
            exits++;
            cell->m_exits = exits;
        }
    }
    if (x < m_maxX) {
        terrain = tileTerrain(m_tileRows[y][x + 1]);
        if (m_accessibility[terrain].m_value > 0.0f && (g_obstructionManager->m_tileFlags[y][x + 1] & 0x4000) == 0) {
            exits += 4;
            cell->m_exits = exits;
        }
    }
    if (y < m_maxY) {
        terrain = tileTerrain(m_tileRows[y + 1][x]);
        if (m_accessibility[terrain].m_value > 0.0f && (g_obstructionManager->m_tileFlags[y + 1][x] & 0x4000) == 0) {
            exits += 8;
            cell->m_exits = exits;
        }
    }
}

// The ways a wall's segment runs from its first tile, as bits.
enum { WALL_UP = 1, WALL_RIGHT = 4, WALL_DOWN = 8 };

// 0x7ef3f0
// 0.875 with the three ways a segment runs as
// bits of one byte (4 right, 8 down, 1 up: the executable stores 4, 0xc, 8
// or 5 and tests the bits in the walk). The tests, the segments' fields and
// the walk follow the executable's; it keeps the loops' counters and the
// column pointers in other frame slots and registers (layout only).
// TODO(decomp): the grid's rows are walked as many as its columns, not as its
// rows, as the executable has it (the maps are square).
void TerrainRegionMap::collectWalls(TerrainWall *walls)
{
    for (int x = 0; x < m_width; x++)
        fillColumn(m_reached[x], m_height, 1);
    for (int x = 0; x < m_width; x++) {
        for (int y = 0; y < m_width; y++) {
            if (m_reached[x][y] == 0)
                continue;
            unsigned char bits = m_walls[x][y];
            if (bits == 0)
                continue;
            TerrainWall *wall = walls;
            for (int bit = 0; bit < 8; bit++) {
                TerrainWall *next = wall + 1;
                if ((bits & 1) != 0) {
                    unsigned char mask = 1 << bit;
                    TerrainRegionCell **columns = &m_grids[0][x];
                    bool onLand = columns[0][y].m_exits != 0;
                    unsigned char ways = 0;
                    if (x < m_maxX) {
                        unsigned char *nextColumn = &m_walls[x + 1][y];
                        if (*nextColumn == mask && onLand == (columns[1][y].m_exits != 0)) {
                            ways = WALL_RIGHT;
                        } else {
                            if (y >= m_maxY || nextColumn[1] != mask || onLand != (columns[1][y + 1].m_exits != 0))
                                goto sideways;
                            ways = WALL_RIGHT | WALL_DOWN;
                        }
                    } else {
                    sideways:
                        if (y < m_maxY && m_walls[x][y + 1] == mask && onLand == (columns[0][y + 1].m_exits != 0)) {
                            ways = WALL_DOWN;
                        } else if (y > 0 && x < m_maxX && m_walls[x + 1][y - 1] == mask) {
                            if (onLand == (columns[1][y - 1].m_exits != 0))
                                ways = WALL_UP | WALL_RIGHT;
                        }
                    }
                    TerrainWallSegment *segment = new TerrainWallSegment;
                    segment->m_startX = x;
                    segment->m_startY = y;
                    segment->m_length = 0;
                    segment->m_onLand = onLand;
                    unsigned char at = m_walls[x][y];
                    int cx = x;
                    int cy = y;
                    while ((at & mask) == mask && onLand == (m_grids[0][cx][cy].m_exits != 0)) {
                        m_reached[cx][cy] = 0;
                        bool moved = false;
                        segment->m_length++;
                        segment->m_endX = cx;
                        segment->m_endY = cy;
                        if ((ways & WALL_RIGHT) != 0 && cx < m_maxX) {
                            cx++;
                            moved = true;
                        }
                        if ((ways & WALL_DOWN) != 0 && cy < m_maxY) {
                            cy++;
                            moved = true;
                        }
                        if ((ways & WALL_UP) != 0 && cy > 0)
                            cy--;
                        else if (!moved)
                            break;
                        at = m_walls[cx][cy];
                    }
                    segment->m_next = next->m_segments;
                    next->m_count++;
                    next->m_segments = segment;
                }
                bits >>= 1;
                wall = next;
            }
        }
    }
}

// 0x7ef720
// TODO(decomp): the copy of the old list takes as many entries as the new
// one has, one more than the old one holds.
void TerrainRegionMaps::add(std::vector<TerrainAccessibility> *restriction)
{
    if (find(restriction) != NULL)
        return;
    m_count++;
    TerrainRegionMap **maps = new TerrainRegionMap *[m_count];
    if (m_maps != NULL) {
        copyBytesIndexed(maps, m_maps, m_count * sizeof(TerrainRegionMap *));
        delete[] m_maps;
    }
    maps[m_count - 1] = new TerrainRegionMap(m_world, restriction);
    m_maps = maps;
    g_obstructionManager->setChangeCallback(onObstructionChanged, this);
}

// 0x7ef820
void TerrainRegionMaps::addFor(RGE_Master_Static_Object *master)
{
    if (master != NULL)
        add(&m_world->m_terrainRestrictions[master->m_terrainRestriction]);
}

// 0x7ef850
bool TerrainRegionMap::isTileBlocked(int x, int y)
{
    return m_grids[0][x][y].m_exits == 0;
}

// 0x7ef870
// Exact with the four neighbours named first, in
// the executable's order (left, right, up, down: it computes all four
// before the first test, and the register pressure puts x - 1 in x's
// slot), as plain ints.
bool TerrainRegionMap::areNeighboursBlocked(int x, int y)
{
    int left = x - 1;
    int right = x + 1;
    int up = y - 1;
    int down = y + 1;
    if (left >= 0 && m_grids[0][left][y].m_exits != 0)
        return false;
    if (up >= 0 && m_grids[0][x][up].m_exits != 0)
        return false;
    if (right <= m_maxX && m_grids[0][right][y].m_exits != 0)
        return false;
    if (down <= m_maxY && m_grids[0][x][down].m_exits != 0)
        return false;
    return true;
}

// 0x7ef8f0
void TerrainRegionMaps::onObstructionChanged(TerrainRegionMaps *maps, int x0, int y0, int x1, int y1)
{
    if (maps != NULL)
        maps->update(x0, y0, x1, y1);
}

// 0x7ef910
bool TerrainRegionMap::isPassable(int x, int y)
{
    return m_accessibility[m_tileRows[y][x].m_terrain].m_value > 0.0f;
}

// 0x7ef950
void TerrainRegionMap::keepReachedWalls(bool byTerrain)
{
    for (int x = 0; x < m_width; x++)
        fillColumn(m_reached[x], m_height, 0);
    for (int player = 1; player < (int)m_world->m_players.size(); player++) {
        unsigned char mask = 1 << (player - 1);
        WorldPlayer *owner = m_world->m_players[player].get();
        int x = owner->getTownCenterX();
        int y = owner->getTownCenterY();
        pushOpen(makeNode(x, y, 0, 0.0f, 0.0f, NULL, 0, 0, 0), false);
        m_reached[x][y] += mask;
        TerrainRegionNode *node = m_open;
        while (node != NULL) {
            int nodeY = node->m_y;
            int nodeX = node->m_x;
            int below = nodeY + 1;
            unsigned char exits = node->m_cell->m_exits;
            m_open = node->m_next;
            m_openLast = m_open;
            if (m_open == NULL)
                m_openTail = NULL;
            pushNode(&m_free, node, true);
            if (byTerrain) {
                if (nodeX > 0) {
                    int left = nodeX - 1;
                    unsigned char *column = m_reached[left];
                    unsigned char reached = column[nodeY];
                    if ((mask & reached) == 0 && isPassable(left, nodeY)) {
                        column[nodeY] = reached + mask;
                        if ((m_walls[left][nodeY] & mask) == 0)
                            pushOpen(makeNode(left, nodeY, 0, 0.0f, 0.0f, NULL, 0, 0, 0), true);
                    }
                }
                if (nodeX < m_maxX) {
                    int right = nodeX + 1;
                    unsigned char *column = m_reached[right];
                    unsigned char reached = column[nodeY];
                    if ((mask & reached) == 0 && isPassable(right, nodeY)) {
                        column[nodeY] = reached + mask;
                        if ((m_walls[right][nodeY] & mask) == 0)
                            pushOpen(makeNode(right, nodeY, 0, 0.0f, 0.0f, NULL, 0, 0, 0), true);
                    }
                }
                if (nodeY > 0) {
                    int above = nodeY - 1;
                    unsigned char *column = m_reached[nodeX];
                    unsigned char reached = column[above];
                    if ((mask & reached) == 0 && isPassable(nodeX, above)) {
                        column[above] = reached + mask;
                        if ((m_walls[nodeX][above] & mask) == 0)
                            pushOpen(makeNode(nodeX, above, 0, 0.0f, 0.0f, NULL, 0, 0, 0), true);
                    }
                }
                if (nodeY < m_maxY) {
                    unsigned char *column = m_reached[nodeX];
                    unsigned char reached = column[below];
                    if ((mask & reached) == 0 && isPassable(nodeX, below)) {
                        column[below] = reached + mask;
                        if ((m_walls[nodeX][below] & mask) == 0)
                            pushOpen(makeNode(nodeX, nodeY + 1, 0, 0.0f, 0.0f, NULL, 0, 0, 0), true);
                    }
                }
            } else {
                if (nodeX > 0) {
                    int left = nodeX - 1;
                    unsigned char *column = m_reached[left];
                    unsigned char reached = column[nodeY];
                    if ((mask & reached) == 0 && (exits & 2) != 0) {
                        column[nodeY] = reached + mask;
                        if ((m_walls[left][nodeY] & mask) == 0)
                            pushOpen(makeNode(left, nodeY, 0, 0.0f, 0.0f, NULL, 0, 0, 0), true);
                    }
                }
                if (nodeX < m_maxX) {
                    int right = nodeX + 1;
                    unsigned char *column = m_reached[right];
                    unsigned char reached = column[nodeY];
                    if ((mask & reached) == 0 && (exits & 4) != 0) {
                        column[nodeY] = reached + mask;
                        if ((m_walls[right][nodeY] & mask) == 0)
                            pushOpen(makeNode(right, nodeY, 0, 0.0f, 0.0f, NULL, 0, 0, 0), true);
                    }
                }
                if (nodeY > 0) {
                    int above = nodeY - 1;
                    unsigned char *column = m_reached[nodeX];
                    unsigned char reached = column[above];
                    if ((mask & reached) == 0 && (exits & 1) != 0) {
                        column[above] = reached + mask;
                        if ((m_walls[nodeX][above] & mask) == 0)
                            pushOpen(makeNode(nodeX, above, 0, 0.0f, 0.0f, NULL, 0, 0, 0), true);
                    }
                }
                if (nodeY < m_maxY) {
                    unsigned char *column = m_reached[nodeX];
                    unsigned char reached = column[below];
                    if ((mask & reached) == 0 && (exits & 8) != 0) {
                        column[below] = reached + mask;
                        if ((m_walls[nodeX][below] & mask) == 0)
                            pushOpen(makeNode(nodeX, nodeY + 1, 0, 0.0f, 0.0f, NULL, 0, 0, 0), true);
                    }
                }
            }
            node = m_open;
        }
    }
    for (int x = 0; x < m_width; x++) {
        for (int y = 0; y < m_height; y++)
            m_walls[x][y] &= m_reached[x][y];
    }
}

// The step of thinWalls to a tile of the wall next to a node's, unless it was
// reached already. Inline: the executable expands it at each of the eight.
inline void thinWallsStep(TerrainRegionMap *map, int x, int y, unsigned char mask, float total)
{
    unsigned char *column = map->m_reached[x];
    unsigned char reached = column[y];
    if ((mask & reached) == 0 && (map->m_walls[x][y] & mask) == mask) {
        column[y] = reached + mask;
        map->pushOpen(map->makeNode(x, y, 0, total, 0.0f, NULL, 0, 0, 0), true);
    }
}

// 0x7efec0
// 0.952 with top as one-element
// arrays (lever ag, arr3 --wide): frame slots of their own.
// Besides: the tests, the steps and the costs follow the executable's; it
// shares the last diagonal step's call with the step down (the cost in the
// same variable), which this build keeps apart, and keeps the node's
// coordinates in other frame slots.
void TerrainRegionMap::thinWalls()
{
    for (int x = 0; x < m_width; x++)
        fillColumn(m_reached[x], m_height, 0);
    for (int player = 1; player < (int)m_world->m_players.size(); player++) {
        unsigned char mask = 1 << (player - 1);
        int x = m_world->m_players[player]->getTownCenterX();
        int y = m_world->m_players[player]->getTownCenterY();
        pushOpen(makeNode(x, y, 0, 0.0f, 0.0f, NULL, 0, 0, 0), false);
        m_reached[x][y] += mask;
        TerrainRegionNode *node = m_open;
        while (node != NULL) {
            int nodeX = node->m_x;
            int nodeY = node->m_y;
            float total = node->m_total;
            int left = nodeX - 1;
            int right = nodeX + 1;
            int top[1] = {nodeY - 1};
            int bottom = nodeY + 1;
            unsigned char exits = node->m_cell->m_exits;
            m_open = node->m_next;
            m_openLast = m_open;
            if (m_open == NULL)
                m_openTail = NULL;
            pushNode(&m_free, node, true);
            if (exits == 0)
                total += 1.0;
            if (total > 0.0f && total < 3.0f) {
                if (exits == 0 || total == 1.0f) {
                    if (left >= 0)
                        thinWallsStep(this, left, nodeY, mask, total);
                    if (right < m_width)
                        thinWallsStep(this, right, nodeY, mask, total);
                    if (top[0] >= 0)
                        thinWallsStep(this, nodeX, top[0], mask, total);
                    if (bottom < m_height)
                        thinWallsStep(this, nodeX, bottom, mask, total);
                    if (top[0] >= 0 && left >= 0)
                        thinWallsStep(this, left, top[0], mask, total);
                    if (bottom < m_height && left >= 0)
                        thinWallsStep(this, left, bottom, mask, total);
                    if (top[0] >= 0 && right < m_width)
                        thinWallsStep(this, right, top[0], mask, total);
                    if (bottom < m_height && right < m_width)
                        thinWallsStep(this, right, bottom, mask, total);
                }
            } else {
                if (nodeX > 0) {
                    unsigned char *column = m_reached[nodeX - 1];
                    unsigned char reached = column[nodeY];
                    if ((mask & reached) == 0 && (exits & 2) != 0) {
                        column[nodeY] = reached + mask;
                        if ((m_walls[left][nodeY] & mask) == 0)
                            pushOpen(makeNode(left, nodeY, 0, 0.0f, 0.0f, NULL, 0, 0, 0), true);
                        else
                            pushOpen(makeNode(left, nodeY, 0, 1.0f, 0.0f, NULL, 0, 0, 0), true);
                    }
                }
                if (nodeX < m_maxX) {
                    unsigned char *column = m_reached[nodeX + 1];
                    unsigned char reached = column[nodeY];
                    if ((mask & reached) == 0 && (exits & 4) != 0) {
                        column[nodeY] = reached + mask;
                        if ((m_walls[right][nodeY] & mask) == 0)
                            pushOpen(makeNode(right, nodeY, 0, 0.0f, 0.0f, NULL, 0, 0, 0), true);
                        else
                            pushOpen(makeNode(right, nodeY, 0, 1.0f, 0.0f, NULL, 0, 0, 0), true);
                    }
                }
                if (nodeY > 0) {
                    unsigned char *column = m_reached[nodeX];
                    unsigned char reached = column[top[0]];
                    if ((mask & reached) == 0 && (exits & 1) != 0) {
                        column[top[0]] = reached + mask;
                        if ((m_walls[nodeX][top[0]] & mask) == 0)
                            pushOpen(makeNode(nodeX, top[0], 0, 0.0f, 0.0f, NULL, 0, 0, 0), true);
                        else
                            pushOpen(makeNode(nodeX, top[0], 0, 1.0f, 0.0f, NULL, 0, 0, 0), true);
                    }
                }
                if (nodeY < m_maxY) {
                    unsigned char *column = m_reached[nodeX];
                    unsigned char reached = column[bottom];
                    if ((mask & reached) == 0 && (exits & 8) != 0) {
                        column[bottom] = reached + mask;
                        total = (m_walls[nodeX][bottom] & mask) != 0 ? 1.0f : 0.0f;
                        pushOpen(makeNode(nodeX, bottom, 0, total, 0.0f, NULL, 0, 0, 0), true);
                    }
                }
            }
            node = m_open;
        }
    }
    for (int x = 0; x < m_width; x++) {
        for (int y = 0; y < m_height; y++)
            m_walls[x][y] &= m_reached[x][y];
    }
}

// The step of keepEnemyReachedWalls to a neighbour, unless the enemies'
// bits are all on it already. Inline: the executable expands it.
inline void enemyStep(TerrainRegionMap *map, int x, int y, unsigned char enemies)
{
    unsigned char *column = map->m_reached[x];
    unsigned char reached = column[y];
    if ((reached & enemies) != enemies) {
        column[y] = reached | enemies;
        if ((map->m_walls[x][y] & enemies) == 0)
            map->pushOpen(map->makeNode(x, y, 0, 0.0f, 0.0f, NULL, 0, 0, 0), true);
    }
}

// 0x7f0650
// 0.979 with enemies as one-element
// arrays (lever ag, arr3 --wide): frame slots of their own.
// Besides: the enemies' mask, the tests and the steps follow the executable's;
// it keeps the mask and the coordinates in other frame slots and registers.
void TerrainRegionMap::keepEnemyReachedWalls(bool byTerrain)
{
    for (int x = 0; x < m_width; x++)
        fillColumn(m_reached[x], m_height, 0);
    for (int player = 1; player < (int)m_world->m_players.size(); player++) {
        unsigned char enemies[1] = {0};
        for (unsigned int other = 1; other < m_world->m_players.size(); other++) {
            if (!m_world->m_players[player]->isAlly(WorldPlayerIndexIncludingGaia(other)))
                enemies[0] += 1 << (other - 1);
        }
        int x = m_world->m_players[player]->getTownCenterX();
        int y = m_world->m_players[player]->getTownCenterY();
        if ((m_reached[x][y] & enemies[0]) != enemies[0]) {
            pushOpen(makeNode(x, y, 0, 0.0f, 0.0f, NULL, 0, 0, 0), false);
            m_reached[x][y] |= enemies[0];
        }
        TerrainRegionNode *node = m_open;
        while (node != NULL) {
            int nodeY = node->m_y;
            int nodeX = node->m_x;
            int below = nodeY + 1;
            unsigned char exits = node->m_cell->m_exits;
            m_open = node->m_next;
            m_openLast = m_open;
            if (m_open == NULL)
                m_openTail = NULL;
            pushNode(&m_free, node, true);
            if (byTerrain) {
                if (nodeX > 0 && isPassable(nodeX - 1, nodeY))
                    enemyStep(this, nodeX - 1, nodeY, enemies[0]);
                if (nodeX < m_maxX && isPassable(nodeX + 1, nodeY))
                    enemyStep(this, nodeX + 1, nodeY, enemies[0]);
                if (nodeY > 0 && isPassable(nodeX, nodeY - 1))
                    enemyStep(this, nodeX, nodeY - 1, enemies[0]);
                if (nodeY < m_maxY && isPassable(nodeX, below))
                    enemyStep(this, nodeX, below, enemies[0]);
            } else {
                if (nodeX > 0 && (exits & 2) != 0)
                    enemyStep(this, nodeX - 1, nodeY, enemies[0]);
                if (nodeX < m_maxX && (exits & 4) != 0)
                    enemyStep(this, nodeX + 1, nodeY, enemies[0]);
                if (nodeY > 0 && (exits & 1) != 0)
                    enemyStep(this, nodeX, nodeY - 1, enemies[0]);
                if (nodeY < m_maxY && (exits & 8) != 0)
                    enemyStep(this, nodeX, below, enemies[0]);
            }
            node = m_open;
        }
    }
    for (int x = 0; x < m_width; x++) {
        for (int y = 0; y < m_height; y++)
            m_walls[x][y] &= m_reached[x][y];
    }
}

// 0x7f0be0
// 0.950 with a test or ternary in the executable's sense
// (ifflip, lever cy).
// 0.935: the bounds are clamped with cmovns in the executable, cmovs here
// (the same values); the rest follows it.
void TerrainRegionMap::markTarget(float x, float y, float radius, float range, bool mark)
{
    float reach = radius + range;
    int minX = (int)(x - reach) < 0 ? 0 : (int)(x - reach);
    int minY = (int)(y - reach) < 0 ? 0 : (int)(y - reach);
    int maxY = (int)(reach + y);
    int maxX = (int)(reach + x);
    if (maxX >= m_width)
        maxX = m_maxX;
    if (maxY >= m_height)
        maxY = m_maxY;
    m_updateMaxX = maxX;
    m_updateMaxY = maxY;
    m_updateMinX = minX;
    m_updateMinY = minY;
    int marked = 0;
    m_targetX = (int)x;
    m_targetY = (int)y;
    for (int cx = minX >> 3; cx <= maxX >> 3; cx++) {
        for (int cy = minY >> 3; cy <= maxY >> 3; cy++)
            marked += markTargetCells(3, cx, cy, x, y, radius, range, mark);
    }
    if (marked != 0)
        return;
    for (int level = 3; level >= 0; level--) {
        TerrainRegionCell *cell = &m_grids[level][m_targetX >> level][m_targetY >> level];
        if ((cell->m_flags & 0x20) != 0) {
            if (!mark) {
                if ((cell->m_flags & 0x10) != 0)
                    cell->m_flags -= 0x10;
            } else if ((cell->m_flags & 0x10) == 0) {
                cell->m_flags += 0x10;
            }
            return;
        }
    }
}

// 0x7f0da0
// 0.901 with second as one-element
// arrays (lever ag, arr3 --wide): frame slots of their own.
// Besides: the tests, calls and stores follow the executable's; it keeps
// the doubled place in other frame slots for the four calls.
int TerrainRegionMap::markTargetCells(int level, int x, int y, float targetX, float targetY, float radius,
                                      float range, bool mark)
{
    if (m_updateMinX >> level > x || m_updateMinY >> level > y || m_updateMaxX >> level < x
        || m_updateMaxY >> level < y)
        return 0;
    TerrainRegionCell *column = m_grids[level][x];
    unsigned char flags = column[y].m_flags;
    if ((flags & 0x20) != 0) {
        if (cellInRange(level, x, y, targetX, targetY, radius, range)) {
            if (mark) {
                if ((flags & 0x10) == 0) {
                    column[y].m_flags = flags + 0x10;
                    return 1;
                }
            } else if ((flags & 0x10) != 0) {
                column[y].m_flags = flags - 0x10;
                return 1;
            }
        }
    } else if (level > 0) {
        x *= 2;
        y *= 2;
        int first = markTargetCells(level - 1, x, y, targetX, targetY, radius, range, mark);
        int second[1] = {markTargetCells(level - 1, x + 1, y, targetX, targetY, radius, range, mark)};
        int third = markTargetCells(level - 1, x, y + 1, targetX, targetY, radius, range, mark);
        int fourth = markTargetCells(level - 1, x + 1, y + 1, targetX, targetY, radius, range, mark);
        return first + second[0] + third + fourth;
    }
    return 0;
}

// 0x7f0ff0
// 0.869 with cell and flags as one-element
// arrays (lever ag, arr3 --wide): frame slots of their own.
// Besides: the calls and stores match; the executable keeps the doubled
// coordinates in the arguments' slots and stores the zero as an immediate.
// The doubled coordinates written back into x and y, plain
// locals, 0.852; the zero stored through the row before the cell's
// pointer is taken, 0.785: layout, kept.
bool TerrainRegionMap::resetCell(unsigned char level, int x, int y)
{
    TerrainRegionCell *cell[1] = {&m_grids[level][x][y]};
    *reinterpret_cast<short *>(cell[0]) = 0;
    if (level != 0) {
        int left = x * 2;
        int top = y * 2;
        unsigned char child = level - 1;
        if (resetCell(child, left, top))
            cell[0]->m_flags += 1;
        if (resetCell(child, left + 1, top))
            cell[0]->m_flags += 2;
        if (resetCell(child, left, top + 1))
            cell[0]->m_flags += 4;
        if (resetCell(child, left + 1, top + 1))
            cell[0]->m_flags += 8;
        return (cell[0]->m_flags & 0xf) == 0xf;
    }
    unsigned char flags[1] = {0};
    if (x >= m_width || y >= m_height) {
        cell[0]->m_flags = 0xf;
        flags[0] = 0xf;
    }
    return (flags[0] & 0xf) == 0xf;
}

// 0x7f10c0
void TerrainRegionMap::resetCells()
{
    for (int x = m_gridMaxX[3]; x >= 0; x--) {
        for (int y = m_gridMaxY[3]; y >= 0; y--)
            resetCell(3, x, y);
    }
}

// 0x7f1100
// 0.862 (two attempts): the executable takes the fourth quarter by the
// loop as here; it keeps the cell's place in the frame and `this` in a
// register, this build the reverse. 0.872 with the closed
// case first (ifflip2).
void TerrainRegionMap::markCell(int level, int x, int y, bool closed)
{
    TerrainRegionCell *cell = &m_grids[level][x][y];
    // The fourth quarter is taken by the loop (the last call of four).
    while ((cell->m_flags & 0x20) == 0) {
        if (level <= 0)
            return;
        level--;
        x *= 2;
        y *= 2;
        markCell(level, x, y, closed);
        markCell(level, x + 1, y, closed);
        markCell(level, x + 1, y + 1, closed);
        y++;
        cell = &m_grids[level][x][y];
    }
    if (m_updateMinX >> level <= x && x <= m_updateMaxX >> level && m_updateMinY >> level <= y
        && y <= m_updateMaxY >> level) {
        if (closed) {
            if ((cell->m_exits & 0x20) == 0)
                cell->m_exits += 0x20;
        } else if ((cell->m_exits & 0x20) != 0) {
            cell->m_exits -= 0x20;
        }
    }
}

// 0x7f11f0
bool TerrainRegionMap::hasBlockingObject(int x, int y)
{
    if (x >= 0 && x < m_width && y >= 0 && y < m_height) {
        RGE_Tile *tile = &m_tileRows[y][x];
        unsigned char count = tile->m_objectCount;
        if (count != 0) {
            for (int i = 0; i < count; i++) {
                short objectClass = tile->m_objectArray[i]->m_master->m_objectClass;
                if (objectClass == 8 || objectClass == 32)
                    return true;
            }
        }
    }
    return false;
}

// 0x7f1260
// 0.949: the same tests and calls; the executable shifts the size and sets the
// two flags in another order (layout only).
void TerrainRegionMap::update(int x0, int y0, int x1, int y1)
{
    int minX = (x1 >= x0 ? x0 : x1) - 1;
    int minY = (y1 >= y0 ? y0 : y1) - 1;
    int maxX = (x1 >= x0 ? x1 : x0) + 1;
    int maxY = (y1 >= y0 ? y1 : y0) + 1;
    if (minX < 0)
        minX = 0;
    if (minY < 0)
        minY = 0;
    if (maxX >= m_width)
        maxX = m_maxX;
    if (maxY >= m_height)
        maxY = m_maxY;
    m_updateMinX = minX;
    m_updateMaxX = maxX;
    m_updateMinY = minY;
    m_updateMaxY = maxY;
    unsigned char exits = 0;
    unsigned char flags = 0;
    for (int x = minX >> 3; x <= maxX >> 3; x++) {
        for (int y = minY >> 3; y <= maxY >> 3; y++)
            updateCell(3, x, y, &exits, &flags);
    }
}

// 0x7f1330
void TerrainRegionMaps::update(int x0, int y0, int x1, int y1)
{
    for (int i = 0; i < m_count; i++)
        m_maps[i]->update(x0, y0, x1, y1);
}

// 0x7f1370
// 0.868 with a test or ternary in the executable's sense
// (ifflip, lever cy).
// The quarters' regions are numbered 1 (top left), 2 (top right), 4 (bottom
// right) and 3 (bottom left); each takes its neighbour's number when their
// shared side is open, going round twice. A cell whose quarters end with
// different numbers, or a quarter split itself, is split (0x40); one that is
// not, at the top, is a region of its own (0x20); the quarters of a split
// cell that are not split themselves become regions of their own.
// TODO(decomp): three open sides between the quarters count as a split, as
// the executable has it.
// 0.866: the calls, the numbering and the tests follow the executable's
// (read from its instructions); it tests the quarters' split flags one by
// one where this build merges them, and lays out its locals in another
// order. Rewriting the tests with jumps scores lower (0.828). And
// the executable keeps the quarters' exits and flags as two byte arrays
// by [column][row] next to the cookie (-0x8 and -0xc); written so, they
// land there but the rest moves (0.844), so they stay single bytes. It
// also tests the level again before the split flags (level > 0), which
// this build drops as known.
void TerrainRegionMap::updateCell(unsigned char level, int x, int y, unsigned char *exitsOut,
                                  unsigned char *flagsOut)
{
    TerrainRegionCell *cell = &m_grids[level][x][y];
    unsigned char exits;
    if (level == 0) {
        cell->m_flags &= 0xf;
        if (m_updateMinX <= x && m_updateMinY <= y && m_updateMaxX >= x && m_updateMaxY >= y)
            computeTile(x, y, cell);
        exits = cell->m_exits;
    } else {
        int left = x * 2;
        int top = y * 2;
        int right = left + 1;
        int bottom = top + 1;
        unsigned char child = level - 1;
        unsigned char topLeftExits, topRightExits, bottomLeftExits, bottomRightExits;
        unsigned char topLeftFlags, topRightFlags, bottomLeftFlags, bottomRightFlags;
        if ((cell->m_flags & 0xf) == 0) {
            updateCell(child, left, top, &topLeftExits, &topLeftFlags);
            updateCell(child, right, top, &topRightExits, &topRightFlags);
            updateCell(child, left, bottom, &bottomLeftExits, &bottomLeftFlags);
            updateCell(child, right, bottom, &bottomRightExits, &bottomRightFlags);
        } else {
            if ((cell->m_flags & 1) == 0) {
                updateCell(child, left, top, &topLeftExits, &topLeftFlags);
            } else {
                topLeftExits = 0;
                topLeftFlags = 0;
            }
            if ((cell->m_flags & 2) == 0) {
                updateCell(child, right, top, &topRightExits, &topRightFlags);
            } else {
                topRightExits = 0;
                topRightFlags = 0;
            }
            if ((cell->m_flags & 4) == 0) {
                updateCell(child, left, bottom, &bottomLeftExits, &bottomLeftFlags);
            } else {
                bottomLeftExits = 0;
                bottomLeftFlags = 0;
            }
            if ((cell->m_flags & 8) == 0) {
                updateCell(child, right, bottom, &bottomRightExits, &bottomRightFlags);
            } else {
                bottomRightExits = 0;
                bottomRightFlags = 0;
            }
        }
        exits = ((bottomLeftExits | topLeftExits) & 2) + ((topRightExits | topLeftExits) & 1) +
                ((bottomRightExits | bottomLeftExits) & 8) + ((bottomRightExits | topRightExits) & 4);
        unsigned char flags = cell->m_flags & 0xf;
        bool split = false;
        if (level != 0 && ((topLeftFlags & 0x40) != 0 || (topRightFlags & 0x40) != 0 ||
                           (bottomLeftFlags & 0x40) != 0 || (bottomRightFlags & 0x40) != 0)) {
            split = true;
        } else {
            unsigned char topLeft = topLeftExits != 0 ? 1 : 0;
            unsigned char topRight = topRightExits != 0 ? 2 : 0;
            unsigned char bottomRight = bottomRightExits != 0 ? 4 : 0;
            unsigned char bottomLeft = bottomLeftExits != 0 ? 3 : 0;
            int open = 0;
            if (topLeftExits & 4) {
                topRight = topLeft;
                open++;
            }
            if (topRightExits & 8) {
                bottomRight = topRight;
                open++;
            }
            if (bottomRightExits & 2) {
                bottomLeft = bottomRight;
                open++;
            }
            if (bottomLeftExits & 1) {
                topLeft = bottomLeft;
                open++;
            }
            if (topLeftExits & 4)
                topRight = topLeft;
            if (topRightExits & 8)
                bottomRight = topRight;
            if (open == 3) {
                split = true;
            } else {
                bool differ = false;
                unsigned char region = topLeft;
                if (topRight != 0) {
                    if (region != 0 && region != topRight)
                        differ = true;
                    else
                        region = topRight;
                }
                if (bottomLeft != 0) {
                    if (region != 0 && region != bottomLeft)
                        differ = true;
                    else
                        region = bottomLeft;
                }
                if ((bottomRight != 0 && region != 0 && region != bottomRight) || differ)
                    split = true;
                else if (level == 3)
                    flags += 0x20;
            }
        }
        if (split)
            flags += 0x40;
        if (flags & 0x40) {
            if ((topLeftFlags & 0x60) == 0)
                m_grids[child][left][top].m_flags += 0x20;
            if ((topRightFlags & 0x60) == 0)
                m_grids[child][right][top].m_flags += 0x20;
            if ((bottomLeftFlags & 0x60) == 0)
                m_grids[child][left][bottom].m_flags += 0x20;
            if ((bottomRightFlags & 0x60) == 0)
                m_grids[child][right][bottom].m_flags += 0x20;
        }
        cell->m_flags = flags;
        cell->m_exits = exits;
    }
    *exitsOut = exits;
    *flagsOut = cell->m_flags;
}
