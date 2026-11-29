// rmm_base.cpp: see rmm_base.h. The file runs from about 0x5efd90 to the
// cliffs' constructor (game/randommap/rmm_clif.cpp, 0x5f1840). Written: the
// constructor, the destructor, the list of the modules a module runs, the
// tables and lists of tiles the modules search with, the map's setting and
// the running of a module's modules (0x5f0da0), the coasts (0x5effb0) and
// the cheapest way across the map (0x5f0540, 0x5f0d40).

#include "game/randommap/rmm_base.h"

#include <math.h>
#include <stdlib.h>

#include "map.h"
#include "terrain.h"
#include "Decomp/Placeholders.h"
#include "engine/strings/formatargument.h"
#include "engine/strings/strings.h"
#include "game/basegame.h"
#include "game/comm/commhandler/commhandler.h"

// 0x5efd90
// 0.947 with the map's test `!= NULL` first
// (ifflip).
// The same stores; the executable places the map's branch the other way
// round and writes the zeros as immediates (layout only).
RGE_Random_Map_Module::RGE_Random_Map_Module(RGE_Map *map, void *unk, bool make)
{
    m_owner = static_cast<RGE_Random_Map_Module *>(unk);
    m_map = map;
    int height;
    int maxX;
    int maxY;
    if (map != NULL) {
        m_tileRows = map->getTileRows();
        m_width = m_map->m_width;
        maxX = m_width - 1;
        height = m_map->m_height;
        maxY = height - 1;
    } else {
        maxY = 0;
        m_tileRows = NULL;
        maxX = 0;
        m_width = 0;
        height = 0;
    }
    m_height = height;
    m_maxX = maxX;
    m_maxY = maxY;
    m_modules = NULL;
    m_tileFlags = NULL;
    m_tileFlagRows = NULL;
    m_tileInfo = NULL;
    m_tileInfoRows = NULL;
    if (m_owner == NULL) {
        if (make)
            makeTileTables();
    } else {
        m_owner->addModule(this);
        m_owner->getTileTables(&m_tileFlags, &m_tileFlagRows, &m_tileInfo, &m_tileInfoRows);
    }
}

// 0x5efe50, 0x5eff00 (deleting)
// TODO(decomp): a node whose part is null is never left (the executable
// reads the list again only after deleting a part).
RGE_Random_Map_Module::~RGE_Random_Map_Module()
{
    RMM_Module_Node *node = m_modules;
    while (node != NULL) {
        if (node->m_module != NULL) {
            delete node->m_module;
            node = m_modules;
        }
    }
    if (m_owner == NULL) {
        freeTileTables();
    } else {
        m_owner->removeModule(this);
        m_tileFlags = NULL;
        m_tileFlagRows = NULL;
        m_tileInfo = NULL;
        m_tileInfoRows = NULL;
    }
    m_map = NULL;
    m_tileRows = NULL;
    m_width = 0;
    m_height = 0;
}

// 0x5eff30
bool RGE_Random_Map_Module::addModule(RGE_Random_Map_Module *module)
{
    if (module == NULL)
        return false;
    RMM_Module_Node *node = static_cast<RMM_Module_Node *>(calloc(1, sizeof(RMM_Module_Node)));
    node->m_module = module;
    node->m_next = m_modules;
    m_modules = node;
    return true;
}

// 0x5eff70
void RGE_Random_Map_Module::pushTile(RMM_Tile_Info *list, RMM_Tile_Info *tile)
{
    if (tile->m_next != NULL || tile->m_prev != NULL)
        removeTile(tile);
    tile->m_next = list->m_next;
    tile->m_prev = list;
    if (list->m_next != NULL)
        list->m_next->m_prev = tile;
    list->m_next = tile;
}

// 0x5effb0
// Ice and snow next to a coast become terrain 37 (ice beach), land 2 (beach);
// beaches and water stay.
void RGE_Random_Map_Module::markCoasts()
{
    int maxY = m_height - 1;
    int maxX = m_width - 1;
    for (int y = 0; y < m_height; y++) {
        for (int x = 0; x <= m_width - 1; x++) {
            Terrain *terrain = getTerrainAt(x, y);
            if (terrain->isIce()) {
                // TODO(decomp): the ice looks at its right-hand column only
                // in the map's first column; the snow and the land look at
                // both.
                if ((y > 0 && getTerrainAt(x, y - 1)->isWaterCoastal())
                    || (y < maxY && getTerrainAt(x, y + 1)->isWaterCoastal()))
                    m_tileRows[y][x].m_terrain = 37;
                else if (x > 0) {
                    if (getTerrainAt(x - 1, y)->isWaterCoastal()
                        || (y > 0 && getTerrainAt(x - 1, y - 1)->isWaterCoastal())
                        || (y < maxY && getTerrainAt(x - 1, y + 1)->isWaterCoastal()))
                        m_tileRows[y][x].m_terrain = 37;
                } else if (x < maxX) {
                    if (getTerrainAt(x + 1, y)->isWaterCoastal()
                        || (y > 0 && getTerrainAt(x + 1, y - 1)->isWaterCoastal())
                        || (y < maxY && getTerrainAt(x + 1, y + 1)->isWaterCoastal()))
                        m_tileRows[y][x].m_terrain = 37;
                }
            } else if (!terrain->isBeach()) {
                if (terrain->isSnow()) {
                    bool shore = false;
                    if ((y > 0 && getTerrainAt(x, y - 1)->isWaterCoastal())
                        || (y < maxY && getTerrainAt(x, y + 1)->isWaterCoastal())
                        || (x > 0
                            && (getTerrainAt(x - 1, y)->isWaterCoastal()
                                || (y > 0 && getTerrainAt(x - 1, y - 1)->isWaterCoastal())
                                || (y < maxY && getTerrainAt(x - 1, y + 1)->isWaterCoastal()))))
                        shore = true;
                    if ((x < maxX
                         && (getTerrainAt(x + 1, y)->isWaterCoastal()
                             || (y > 0 && getTerrainAt(x + 1, y - 1)->isWaterCoastal())
                             || (y < maxY && getTerrainAt(x + 1, y + 1)->isWaterCoastal())))
                        || shore == true)
                        m_tileRows[y][x].m_terrain = 37;
                } else if (!terrain->isWaterBody()) {
                    bool shore = false;
                    if ((y > 0 && getTerrainAt(x, y - 1)->isWaterCoastal())
                        || (y < maxY && getTerrainAt(x, y + 1)->isWaterCoastal())
                        || (x > 0
                            && (getTerrainAt(x - 1, y)->isWaterCoastal()
                                || (y > 0 && getTerrainAt(x - 1, y - 1)->isWaterCoastal())
                                || (y < maxY && getTerrainAt(x - 1, y + 1)->isWaterCoastal()))))
                        shore = true;
                    if ((x < maxX
                         && (getTerrainAt(x + 1, y)->isWaterCoastal()
                             || (y > 0 && getTerrainAt(x + 1, y - 1)->isWaterCoastal())
                             || (y < maxY && getTerrainAt(x + 1, y + 1)->isWaterCoastal())))
                        || shore == true)
                        m_tileRows[y][x].m_terrain = 2;
                }
            }
        }
    }
}

// 0x5f0380
void RGE_Random_Map_Module::clearTileInfo()
{
    for (int y = 0; y < m_height; y++) {
        for (int x = 0; x < m_width; x++) {
            m_tileInfoRows[y][x].m_next = NULL;
            m_tileInfoRows[y][x].m_prev = NULL;
        }
    }
}

// 0x5f03d0
void RGE_Random_Map_Module::makeTileTables()
{
    m_tileFlags = static_cast<unsigned char *>(calloc((unsigned int)m_width * (unsigned int)m_height, 1));
    m_tileFlagRows = static_cast<unsigned char **>(calloc(m_height, 4));
    for (int y = 0; y < m_height; y++)
        m_tileFlagRows[y] = m_tileFlags + m_width * y;
    m_tileInfo = static_cast<RMM_Tile_Info *>(calloc((unsigned int)m_width * (unsigned int)m_height, 0x18));
    m_tileInfoRows = static_cast<RMM_Tile_Info **>(calloc(m_height, 4));
    for (int y = 0; y < m_height; y++)
        m_tileInfoRows[y] = m_tileInfo + m_width * y;
    for (int y = 0; y < m_height; y++) {
        for (int x = 0; x < m_width; x++) {
            m_tileInfoRows[y][x].x = x;
            m_tileInfoRows[y][x].y = y;
        }
    }
}

// 0x5f04b0
void RGE_Random_Map_Module::detachTiles(RMM_Tile_Info *list)
{
    if (list->m_next != NULL) {
        list->m_next->m_prev = NULL;
        list->m_next = NULL;
    }
}

// 0x5f04d0
void RGE_Random_Map_Module::freeTileTables()
{
    if (m_tileFlags != NULL)
        free(m_tileFlags);
    m_tileFlags = NULL;
    if (m_tileFlagRows != NULL)
        free(m_tileFlagRows);
    m_tileFlagRows = NULL;
    if (m_tileInfo != NULL)
        free(m_tileInfo);
    m_tileInfo = NULL;
    if (m_tileInfoRows != NULL)
        free(m_tileInfoRows);
    m_tileInfoRows = NULL;
}

// A run of bytes cleared one by one: the compiler makes the loop the
// executable's inline rep stosd, then rep stosb of the size's last two bits.
static inline void clearBytes(void *block, unsigned int size)
{
    unsigned char *byte = static_cast<unsigned char *>(block);
    for (unsigned int i = 0; i < size; i++)
        byte[i] = 0;
}

// 0x5f0540
// The steps (the bytes left in m_tileFlagRows): 1 cannot be crossed, 2 the
// target, 3 the start; 4 to 11 the step that reached a tile from its
// neighbour: 4 from the right, 5 from the left, 6 from below, 7 from above,
// 8 to 11 the diagonals. A diagonal costs 1.36 times its terrain and is
// taken only when both its sides could be.
// 0.956: the tests, the stores, the keys and their order match (the vertical
// neighbours' costs compared as doubles, the others' as floats). The
// the search walks the parameters x and y themselves (their addresses go to
// popTile: the executable's stack cookie) and the flags are cleared byte by
// byte (its rep stos).
char RGE_Random_Map_Module::searchPath(RMM_Tile_Info *open, int x, int y, int *toX, int *toY, float *costs)
{
    int maxX = m_width - 1;
    int maxY = m_height - 1;
    int fromX = x;
    int fromY = y;
    float base = 0.0f;
    clearTileInfo();
    int size = m_height * m_width;
    if (size > 0)
        clearBytes(m_tileFlags, size);
    m_tileFlagRows[fromY][fromX] = 3;
    unsigned char target = m_tileRows[*toY][*toX].m_terrain;
    m_tileFlagRows[*toY][*toX] = 2;
    if (costs[target] <= 0.0f)
        return 0;
    do {
        float distance = (float)sqrt((double)((y - *toY) * (y - *toY) + (x - *toX) * (x - *toX)));
        if (distance == 0.0) {
            if (open->m_next != NULL)
                open->m_next->m_prev = NULL;
            return 1;
        }
        bool down;
        bool up;
        bool side;
        if (y < maxY) {
            float key = y < *toY ? distance - 1.0f : distance + 1.0f;
            if (m_tileFlagRows[y + 1][x] == 0) {
                float cost = costs[m_tileRows[y + 1][x].m_terrain];
                if (cost > 0.0) {
                    cost += base;
                    m_tileFlagRows[y + 1][x] = 7;
                    insertTileSorted(open, x, y + 1, cost, cost + key);
                    down = true;
                } else {
                    m_tileFlagRows[y + 1][x] = 1;
                    down = false;
                }
            } else {
                if (m_tileFlagRows[y + 1][x] == 2) {
                    m_tileFlagRows[y + 1][x] = 7;
                    *toX = x;
                    *toY = y + 1;
                    return 1;
                }
                down = m_tileFlagRows[y + 1][x] != 1;
            }
        } else {
            down = false;
        }
        if (y < 1) {
            up = false;
        } else {
            float key = *toY < y ? distance - 1.0f : distance + 1.0f;
            if (m_tileFlagRows[y - 1][x] == 0) {
                float cost = costs[m_tileRows[y - 1][x].m_terrain];
                if (cost > 0.0) {
                    cost += base;
                    m_tileFlagRows[y - 1][x] = 6;
                    insertTileSorted(open, x, y - 1, cost, cost + key);
                    up = true;
                } else {
                    m_tileFlagRows[y - 1][x] = 1;
                    up = false;
                }
            } else {
                if (m_tileFlagRows[y - 1][x] == 2) {
                    m_tileFlagRows[y - 1][x] = 6;
                    *toX = x;
                    *toY = y - 1;
                    return 1;
                }
                up = m_tileFlagRows[y - 1][x] != 1;
            }
        }
        if (x > 0) {
            float key = *toX < x ? distance - 1.0f : distance + 1.0f;
            int left = x - 1;
            if (m_tileFlagRows[y][left] == 0) {
                float cost = costs[m_tileRows[y][left].m_terrain];
                if (cost > 0.0f) {
                    cost += base;
                    m_tileFlagRows[y][left] = 4;
                    insertTileSorted(open, left, y, cost, cost + key);
                    side = true;
                } else {
                    m_tileFlagRows[y][left] = 1;
                    side = false;
                }
            } else {
                if (m_tileFlagRows[y][left] == 2) {
                    m_tileFlagRows[y][left] = 4;
                    *toX = left;
                    *toY = y;
                    return 1;
                }
                side = m_tileFlagRows[y][left] != 1;
            }
            if (y > 0) {
                if (m_tileFlagRows[y - 1][left] == 0) {
                    float cost = costs[m_tileRows[y - 1][left].m_terrain];
                    if (!(cost > 0.0f))
                        m_tileFlagRows[y - 1][left] = 1;
                    else if (up && side) {
                        m_tileFlagRows[y - 1][left] = 8;
                        cost = cost * 1.36f + base;
                        float diagonal = *toY < y ? key - 0.41f : key + 0.41f;
                        insertTileSorted(open, left, y - 1, cost, diagonal + cost);
                    }
                } else if (m_tileFlagRows[y - 1][left] == 2) {
                    m_tileFlagRows[y - 1][left] = 8;
                    *toX = left;
                    *toY = y - 1;
                    return 1;
                }
            }
            if (y < maxY) {
                if (m_tileFlagRows[y + 1][left] == 0) {
                    float cost = costs[m_tileRows[y + 1][left].m_terrain];
                    if (!(cost > 0.0f))
                        m_tileFlagRows[y + 1][left] = 1;
                    else if (down && side) {
                        m_tileFlagRows[y + 1][left] = 9;
                        cost = cost * 1.36f + base;
                        key = y < *toY ? key - 0.41f : key + 0.41f;
                        insertTileSorted(open, left, y + 1, cost, key + cost);
                    }
                } else if (m_tileFlagRows[y + 1][left] == 2) {
                    m_tileFlagRows[y + 1][left] = 9;
                    *toX = left;
                    *toY = y + 1;
                    return 1;
                }
            }
        }
        if (maxX > x) {
            // TODO(decomp): the right-hand diagonals' penalty is 0.4 where
            // the left-hand ones' is 0.41.
            distance = x < *toX ? distance - 1.0f : distance + 1.0f;
            int right = x + 1;
            if (m_tileFlagRows[y][right] == 0) {
                float cost = costs[m_tileRows[y][right].m_terrain];
                if (cost > 0.0f) {
                    cost += base;
                    m_tileFlagRows[y][right] = 5;
                    insertTileSorted(open, right, y, cost, cost + distance);
                    side = true;
                } else {
                    m_tileFlagRows[y][right] = 1;
                    side = false;
                }
            } else {
                if (m_tileFlagRows[y][right] == 2) {
                    m_tileFlagRows[y][right] = 5;
                    *toX = right;
                    *toY = y;
                    return 1;
                }
                side = m_tileFlagRows[y][right] != 1;
            }
            if (y > 0) {
                if (m_tileFlagRows[y - 1][right] == 0) {
                    float cost = costs[m_tileRows[y - 1][right].m_terrain];
                    if (!(cost > 0.0f))
                        m_tileFlagRows[y - 1][right] = 1;
                    else if (up && side) {
                        m_tileFlagRows[y - 1][right] = 10;
                        cost = cost * 1.36f + base;
                        float diagonal = *toY < y ? distance - 0.4f : distance + 0.4f;
                        insertTileSorted(open, right, y - 1, cost, diagonal + cost);
                    }
                } else if (m_tileFlagRows[y - 1][right] == 2) {
                    m_tileFlagRows[y - 1][right] = 10;
                    *toX = right;
                    *toY = y - 1;
                    return 1;
                }
            }
            if (y < maxY) {
                if (m_tileFlagRows[y + 1][right] == 0) {
                    float cost = costs[m_tileRows[y + 1][right].m_terrain];
                    if (!(cost > 0.0f))
                        m_tileFlagRows[y + 1][right] = 1;
                    else if (down && side) {
                        m_tileFlagRows[y + 1][right] = 11;
                        cost = cost * 1.36f + base;
                        float diagonal = y < *toY ? distance - 0.4f : distance + 0.4f;
                        insertTileSorted(open, right, y + 1, cost, diagonal + cost);
                    }
                } else if (m_tileFlagRows[y + 1][right] == 2) {
                    m_tileFlagRows[y + 1][right] = 11;
                    *toX = right;
                    *toY = y + 1;
                    return 1;
                }
            }
        }
    } while (popTile(open, &x, &y, &base) != NULL);
    return 0;
}

// 0x5f0d40
char RGE_Random_Map_Module::findPath(int fromX, int fromY, int *toX, int *toY, float *costs)
{
    RMM_Tile_Info open;
    initTileList(&open);
    char found = searchPath(&open, fromX, fromY, toX, toY, costs);
    detachTiles(&open);
    return found;
}

// 0x5f0da0
// 0.787 with the logged values passed as temporaries (`+random`): a
// named local's address given to the log made this build add a frame cookie
// or slot the executable does not have.
// The sort, the calls, the logs and the map's text follow the
// executable's in order; the frame's slots differ (and the executable keeps
// a flag for its returned result from the start).
// The modules are sorted first, each put behind the last one whose priority
// is not higher. The map is printed into a text after each module (each
// tile's elevation) whether the log logs it or not.
Result RGE_Random_Map_Module::generate()
{
    RMM_Module_Node *sorted = NULL;
    RMM_Module_Node *node = m_modules;
    while (node != NULL) {
        RMM_Module_Node *next = node->m_next;
        if (sorted == NULL || sorted->m_module->getPriority() > node->m_module->getPriority()) {
            node->m_next = sorted;
            sorted = node;
        } else {
            RMM_Module_Node *previous = sorted;
            RMM_Module_Node *other;
            while ((other = previous->m_next) != NULL) {
                if (other->m_module->getPriority() > node->m_module->getPriority())
                    break;
                previous = other;
            }
            node->m_next = other;
            previous->m_next = node;
        }
        node = next;
    }
    m_modules = sorted;
    if (g_syncLogger->FUN_0076bc60(13))
        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, "************************************************"); // :150
    if (g_syncLogger->FUN_0076bc60(13))
        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, "Post Init:"); // :151
    if (g_syncLogger->FUN_0076bc60(13))
        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, "************************************************"); // :152
    if (g_syncLogger->FUN_0076bc60(2)) {
        int random = debug_rand(__FILE__, __LINE__); // :156
        g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 2, "Random Seed at moment: %d.", random); // :156
    }
    for (RMM_Module_Node *module = m_modules; module != NULL; module = module->m_next) {
        if (g_commHandler != NULL)
            g_commHandler->ProcessFrame();
        String name = module->m_module->getName();
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, "************************************************"); // :167
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_005efbd0(__FILE__, __LINE__, 13, "%s", name); // :168
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, "************************************************"); // :169
        Result result = module->m_module->generate();
        if (!result) {
            Result failure;
            failure = result;
            return failure;
        }
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_005efbd0(__FILE__, __LINE__, 13, "Map after generating module %s:", name); // :178
        String map;
        map.SetBufferSize((m_width + 10) * m_height);
        map += "\n";
        for (int y = 0; y < m_height; y++) {
            map += String("[%03d]: ", y);
            for (int x = 0; x < m_width; x++)
                map += String("%d", m_tileRows[y][x].m_height);
            map += "\n";
        }
        if (g_syncLogger->FUN_0076bc60(13))
            g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, 13, map.cString()); // :194
        if (g_syncLogger->FUN_0076bc60(2)) {
            int random = debug_rand(__FILE__, __LINE__); // :195
            g_syncLogger->FUN_0053cfe0(__FILE__, __LINE__, 2, "module completed with random: %d", +random); // :195
        }
    }
    return Result();
}

// 0x5f1440
void RGE_Random_Map_Module::initTileList(RMM_Tile_Info *list)
{
    list->x = -1;
    list->y = -1;
    list->m_next = NULL;
    list->m_prev = NULL;
    list->m_value = 0;
    list->m_key = 0;
}

// 0x5f1480
String RGE_Random_Map_Module::getName()
{
    return String("RGE_Random_Map_Module");
}

// 0x5f14f0
RMM_Tile_Info *RGE_Random_Map_Module::popTile(RMM_Tile_Info *list, int *x, int *y, float *value)
{
    RMM_Tile_Info *tile = list->m_next;
    if (tile == NULL)
        return NULL;
    *x = tile->x;
    *y = tile->y;
    *value = tile->m_value;
    removeTile(tile);
    return tile;
}

// 0x5f1530
void RGE_Random_Map_Module::insertTileSorted(RMM_Tile_Info *list, int x, int y, float value, float key)
{
    RMM_Tile_Info *tile = &m_tileInfoRows[y][x];
    removeTile(tile);
    RMM_Tile_Info *next = list->m_next;
    if (next != NULL && !(next->m_key >= key)) {
        list = next;
        for (next = next->m_next; next != NULL && !(next->m_key >= key); next = next->m_next)
            list = next;
    }
    pushTile(list, tile);
    tile->m_value = value;
    tile->m_key = key;
}

// 0x5f15b0
// The list's tiles dealt at random into 100 buckets and gathered back, twice.
// The buckets are gathered two at a time, a tile from each in turn until both
// are empty (the executable's order; draining one bucket after
// the other, as written before, put the tiles back in another order).
void RGE_Random_Map_Module::shuffleTiles(RMM_Tile_Info *list)
{
    RMM_Tile_Info buckets[100];
    for (int i = 0; i < 100; i++)
        initTileList(&buckets[i]);
    for (int pass = 0; pass < 2; pass++) {
        while (list->m_next != NULL) {
            int bucket = debug_rand(__FILE__, __LINE__) * 100 / 0x7fff; // :544
            if (bucket > 99)
                bucket = 99;
            pushTile(&buckets[bucket], list->m_next);
        }
        for (int i = 0; i < 100; i += 2) {
            while (buckets[i].m_next != NULL || buckets[i + 1].m_next != NULL) {
                if (buckets[i].m_next != NULL)
                    pushTile(list, buckets[i].m_next);
                if (buckets[i + 1].m_next != NULL)
                    pushTile(list, buckets[i + 1].m_next);
            }
        }
    }
}

// 0x5f16d0
// 0.962 with the removed node as a
// one-element array (lever ag, arr3 --wide).
// The walk and the unlinking follow the executable's; it keeps fewer
// registers.
bool RGE_Random_Map_Module::removeModule(RGE_Random_Map_Module *module)
{
    RMM_Module_Node *node = m_modules;
    RMM_Module_Node *removed[1] = {NULL};
    if (node != NULL) {
        if (node->m_module == module) {
            m_modules = node->m_next;
            removed[0] = node;
        } else {
            if (node->m_next == NULL)
                return false;
            // TODO(decomp): when the module is the last of the list, the
            // test reads the link of no node (as the executable does).
            do {
                RMM_Module_Node *next = node->m_next;
                if (next->m_module == module) {
                    node->m_next = next->m_next;
                    removed[0] = next;
                }
                node = node->m_next;
            } while (node->m_next != NULL);
        }
        if (removed[0] != NULL) {
            free(removed[0]);
            return true;
        }
    }
    return false;
}

// 0x5f1730
void RGE_Random_Map_Module::removeTile(RMM_Tile_Info *tile)
{
    if (tile->m_prev != NULL)
        tile->m_prev->m_next = tile->m_next;
    if (tile->m_next != NULL)
        tile->m_next->m_prev = tile->m_prev;
    tile->m_next = NULL;
    tile->m_prev = NULL;
}

// 0x5f1770
void RGE_Random_Map_Module::getTileTables(unsigned char **tileFlags, unsigned char ***tileFlagRows,
                                          RMM_Tile_Info **tileInfo, RMM_Tile_Info ***tileInfoRows)
{
    if (tileFlags != NULL)
        *tileFlags = m_tileFlags;
    if (tileFlagRows != NULL)
        *tileFlagRows = m_tileFlagRows;
    if (tileInfo != NULL)
        *tileInfo = m_tileInfo;
    if (tileInfoRows != NULL)
        *tileInfoRows = m_tileInfoRows;
}

// 0x5f17b0
void RGE_Random_Map_Module::setModulesMap()
{
    for (RMM_Module_Node *node = m_modules; node != NULL; node = node->m_next)
        node->m_module->setMap(m_map);
}

// 0x5f17e0
// 0.933 with the last column as a
// one-element array (lever ag, arr3 --wide).
// The same stores in the same order; the executable writes the zeros as
// immediates where this build stores a zeroed register (layout only).
void RGE_Random_Map_Module::setMap(RGE_Map *map)
{
    m_map = map;
    int height;
    int maxX[1];
    int maxY;
    if (map != NULL) {
        m_tileRows = map->getTileRows();
        m_width = m_map->m_width;
        maxX[0] = m_width - 1;
        height = m_map->m_height;
        maxY = height - 1;
    } else {
        maxY = 0;
        m_tileRows = NULL;
        maxX[0] = 0;
        m_width = 0;
        height = 0;
    }
    m_height = height;
    m_maxX = maxX[0];
    m_maxY = maxY;
    setModulesMap();
}

// 0x4a58f0 (the linker's copy shared with other classes' getters of a float
// at +0x24)
float RGE_Random_Map_Module::getPriority()
{
    return m_priority;
}
