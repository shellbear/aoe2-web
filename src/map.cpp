// map.cpp: the map of a game's world (RGE_Map, map.h). Partly reconstructed:
// the constructor and the exchange of the data file's part of the map
// (serialize, 0x836830), which the world's createMap reaches when the data
// file is read; the destructor; the borders' shapes and the terrains' and
// borders' sounds; the making of a new map of a size (new_map, 0x83cad0),
// which the world's new game calls, and the functions of the file it calls:
// the release of the paths' cache (0x835380) and its tile cache's (0x835280)
// and of the tiles' object pools
// (0x8353f0), their setup (0x835db0, 0x836680, 0x836700, 0x836730), the
// objects put on and taken off a tile and the pools' entries (0x835f20,
// 0x836160, 0x8365e0, 0x836600), the objects of a tile drawn (0x836260,
// which the view's drawing calls) and the tiles' screen places (0x83f060);
// the elevation's smoothing and its steps (0x8380c0, 0x83d660, 0x83d2f0,
// 0x83eb40), a tile's terrain objects (0x83cfc0) and a building's tiles'
// flags (0x838b00), the tiles a building covers (0x83ee70, 0x83a6e0,
// 0x837cf0, 0x83ac30, 0x83ad30); the rest of its data read (slot 1, 0x839a00), the
// painting of terrain in a square and along a line and the cliffs along a
// line (slots 3, 4 and 8; slot 7 is inline in map.h) and a tile's slope
// (0x83b130); the tile cache's setup for a view (0x835bd0, which the view's
// set_world calls).
//
// Original path: map.cpp, the path the file's checks pass. The file runs from
// RGE_Map's deleting destructor (0x835160) to 0x83f860, where the obstruction
// manager's constructor starts obstructionmanager.cpp. Its data here is the
// obstruction manager the map makes (0xddeecc).
//
// The file starts with the instances of the exchange's templates (0x834310
// to 0x8347c0: the arrays', the conversion's and the terrains' vector's
// resize), which come from their templates and are claimed here.
//
// Not reconstructed yet: everything else from 0x834310 to 0x83f860, among it
// the deleting destructor (0x835160, the compiler's) and the other virtual
// functions.

#include "map.h"

#include "game/randommap/rmm_base.h"
#include "game/randommap/rmm_dbct.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <vector>

#include "comb_obj.h"
#include "dopl_obj.h"
#include "engine/core/rect.h"
#include "engine/core/refcounted.h"
#include "engine/render/shape.h"
#include "engine/result.h"
#include "engine/serialize/serializestream.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/settings/gameoptionsplayer.h"
#include "game/world/worldplayer.h"
#include "obstructionmanager.h"
#include "view.h"
#include "zonemap.h"
#include "keptoutofline.h"

// Defined here.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }
#define RESULT_CHECK_ELSE(expression)          \
    {                                          \
        const Result checked = (expression);   \
        if (!checked.failure)                  \
            checked.inspected = true;          \
        else                                   \
            return checked;                    \
    }

RGE_Obstruction_Manager *g_obstructionManager;      // 0xddeecc

// The main view's corner in the map's pixels while it draws (view.cpp's).
extern int g_viewCornerPixelX;
extern int g_viewCornerPixelY;

// A copy byte by byte as an indexed loop (inline: the executable expands it,
// the source addressed by its distance from the target; lever ch).
static inline void copyBytesIndexed(void *to, const void *from, unsigned int size)
{
    char *target = static_cast<char *>(to);
    const char *source = static_cast<const char *>(from);
    for (unsigned int i = 0; i < size; i++)
        target[i] = source[i];
}

// 0x834310
// The exchanges of the object list pools' counts and heap sizes
// (serialize's "& OL_MaxListSize", "& OL_HeapSize").
template
Result Exchange<int[4]>(const char *file, int line, const char *expression, SerializeStream *pS, int (*value)[4]);

// 0x8343c0
// The pools themselves ("& OL_Pool").
template
Result Exchange<ObjectListPool[4]>(const char *file, int line, const char *expression, SerializeStream *pS,
                                   ObjectListPool (*value)[4]);

// 0x834470
// The exchange of the border types (serialize's "& border_types").
template
Result Exchange<RGE_Border_Type[16]>(const char *file, int line, const char *expression, SerializeStream *pS,
                                     RGE_Border_Type (*value)[16]);

// 0x834520
// The tile cache's lists by type ("& UsedByTypeHead", "& UsedByTypeTail",
// "& FreeByType"); the linker folded the scratch tiles' (TShape *[17],
// "& ScratchTile") into it.
template
Result Exchange<void *[17]>(const char *file, int line, const char *expression, SerializeStream *pS,
                            void *(*value)[17]);

// 0x8345d0
// The terrains' count, an int exchanged as a short (serialize).
template
Result ExchangeWithTypeConversion<short, int>(const char *file, int line, const char *expression, SerializeStream *pS,
                                              int *value);

// 0x834650
// A tile's terrain read as a byte (scenario_load's "&terrainType").
template
Result ReadWithTypeConversion<unsigned char, unsigned char>(const char *file, int line, const char *expression,
                                                            Stream *stream, unsigned char *value);

// 0x541660 (folded)
// The linker folded it with the game's other functions of four arguments
// that return false; TRIBE_Map's calls it.
bool RGE_Map::placeCliff(int x, int y, int unk3, bool remove)
{
    return false;
}

// 0x834a10
// 0.81 for one inlining decision only: in the inlined Result::operator= the
// executable calls the out-of-line copy of std::shared_ptr<Result::
// FailureInfo>::operator= (0x452250), where this compiler inlines it (see
// Engine::create, engine/engine.cpp); the inlined copy's temporary moves the
// other locals.
RGE_Map::RGE_Map(Result *result, int terrainCount, unsigned int terrainTableSize, Stream *infile,
                 std::vector<ref_ptr<RefCounted>> *sounds, bool setup)
{
    m_mapZones = NULL;
    SerializeStream stream(infile, 0);
    *result = serialize(terrainCount, terrainTableSize, &stream);
    if (result->failure)
        return;
    m_world = g_game->world.get();
    m_tiles = NULL;
    m_searchMap = NULL;
    m_tileRows = NULL;
    m_mapCopyData = NULL;
    m_searchMapRows = NULL;
    m_obstructions = NULL;
    g_obstructionManager = NULL;
    m_objectListPoolsActive = 0;
    m_poolOfCount = NULL;
    resolveTerrainSounds(sounds);
    loadBorderShapes(sounds);
    m_umvDataListUsed = 0;
    m_umvDataListSize = 0;
    m_umvDataGuid = NULL;
    m_umvDataPoints = NULL;
    if (setup)
        RGE_Map::readData(infile);
    m_dynamicTileCache = NULL;
    m_dynamicTileCacheSize = 0;
    m_dynamicTileCacheUsed = 0;
    m_disableTileCaching = 0;
    for (int i = 0; i < 17; i++) {
        m_usedByTypeHead[i] = NULL;
        m_usedByTypeTail[i] = NULL;
        m_freeByType[i] = NULL;
        m_scratchTiles[i] = NULL;
    }
    m_theView = NULL;
}

// 0x834de0, 0x835160 (deleting)
RGE_Map::~RGE_Map()
{
    if (m_mapZones != NULL)
        delete m_mapZones;
    if (m_randomMap != NULL)
        delete m_randomMap;
    destroyTileCache();
    if (m_tiles != NULL) {
        for (int y = 0; y < m_height; y++) {
            for (int x = 0; x < m_width; x++) {
                if (m_tileRows[y][x].m_objects != NULL)
                    delete m_tileRows[y][x].m_objects;
            }
        }
        free(m_tiles);
    }
    if (m_searchMap != NULL)
        free(m_searchMap);
    if (m_tileRows != NULL)
        free(m_tileRows);
    if (m_searchMapRows != NULL)
        free(m_searchMapRows);
    for (int i = (int)m_terrainTypes.size() - 1; i >= 0; i--) {
        if (m_terrainTypes[i].m_shape != NULL) {
            delete m_terrainTypes[i].m_shape;
            m_terrainTypes[i].m_shape = NULL;
        }
    }
    for (int i = 15; i >= 0; i--) {
        if (m_borderTypes[i].m_shape != NULL) {
            delete m_borderTypes[i].m_shape;
            m_borderTypes[i].m_shape = NULL;
        }
    }
    if (m_unifiedVisMap != NULL)
        delete m_unifiedVisMap;
    if (m_unitManager != NULL)
        delete m_unitManager;
    if (m_umvDataListUsed > 0 && m_umvDataPoints != NULL) {
        for (int i = 0; i < m_umvDataListUsed; i++)
            delete[] m_umvDataPoints[i];
    }
    if (m_umvDataPoints != NULL)
        delete[] m_umvDataPoints;
    if (m_umvDataGuid != NULL)
        delete[] m_umvDataGuid;
    if (m_obstructions != NULL) {
        delete m_obstructions;
        g_obstructionManager = NULL;
    }
    if (m_mapCopyData != NULL) {
        if (m_mapCopyData->m_objects != NULL)
            free(m_mapCopyData->m_objects);
        if (m_mapCopyData->m_terrains != NULL)
            free(m_mapCopyData->m_terrains);
        if (m_mapCopyData->m_heights != NULL)
            free(m_mapCopyData->m_heights);
        free(m_mapCopyData);
    }
    destroyObjectListPools();
}

// 0x835190 (deleting)
// The zones' list's scalar deleting destructor (its destructor is the
// compiler's), which the destructor above calls.
KEPT_OUT_OF_LINE_CALLED(RGE_Zone_Map_List::~RGE_Zone_Map_List);

// 0x835280
void RGE_Map::clearTileCache()
{
    if (m_dynamicTileCache == NULL)
        return;
    for (int type = 0; type < 17; type++) {
        for (TileCacheNode *node = static_cast<TileCacheNode *>(m_freeByType[type]); node != NULL;
             node = node->m_next) {
            if (node->m_owner != NULL)
                delete static_cast<RGE_Object_List *>(node->m_owner);
            node->m_owner = NULL;
        }
    }
    for (int i = 0; i < m_dynamicTileCacheUsed; i++) {
        if (m_dynamicTileCache[i].m_owner != NULL) {
            if (static_cast<RGE_Tile *>(m_dynamicTileCache[i].m_owner)->m_objects != NULL)
                delete static_cast<RGE_Tile *>(m_dynamicTileCache[i].m_owner)->m_objects;
            static_cast<RGE_Tile *>(m_dynamicTileCache[i].m_owner)->m_objects = NULL;
        }
    }
    for (int type = 0; type < 17; type++) {
        m_usedByTypeHead[type] = NULL;
        m_usedByTypeTail[type] = NULL;
        m_freeByType[type] = NULL;
    }
    unsigned char *bytes = reinterpret_cast<unsigned char *>(m_dynamicTileCache);
    unsigned int size = m_dynamicTileCacheSize * sizeof(TileCacheNode);
    for (unsigned int i = 0; i < size; i++)
        bytes[i] = 0;
    m_dynamicTileCacheUsed = 0;
}

// 0x835380
void RGE_Map::destroyTileCache()
{
    clearTileCache();
    if (m_dynamicTileCache != NULL) {
        delete m_dynamicTileCache;
        m_dynamicTileCache = NULL;
    }
    for (int i = 0; i < 17; i++) {
        delete m_scratchTiles[i];
        m_scratchTiles[i] = NULL;
    }
    m_dynamicTileCacheSize = 0;
    m_dynamicTileCacheUsed = 0;
    m_theView = NULL;
}

// 0x8353f0
// Exact (0.852 through a pointer to the pool taken first):
// each use reads the pool from the table again (lever m).
void RGE_Map::destroyObjectListPools()
{
    if (m_objectListPoolsActive) {
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < m_objectListPools[i].m_count; j++) {
                if (m_objectListPools[i].m_buffers[j] != NULL)
                    delete[] m_objectListPools[i].m_buffers[j];
            }
            if (m_objectListPools[i].m_buffers != NULL)
                delete[] m_objectListPools[i].m_buffers;
            if (m_objectListPools[i].m_sizes != NULL)
                delete[] m_objectListPools[i].m_sizes;
            m_objectListPools[i].m_buffers = NULL;
            m_objectListPools[i].m_sizes = NULL;
        }
        delete[] m_poolOfCount;
        m_poolOfCount = NULL;
        m_objectListPoolsActive = 0;
    }
}

// 0x835490
void RGE_Map::releaseTileCache(RGE_Tile *tile)
{
    unsigned int type = tile->m_type;
    if (tile->m_objects != NULL) {
        TileCacheNode *node = static_cast<TileCacheNode *>(m_usedByTypeHead[type]);
        TileCacheNode *previous = NULL;
        while (node != NULL && node->m_owner != tile) {
            previous = node;
            node = node->m_next;
        }
        node->m_owner = tile->m_objects;
        tile->m_objects = NULL;
        if (previous == NULL)
            m_usedByTypeHead[type] = node->m_next;
        else
            previous->m_next = node->m_next;
        if (m_usedByTypeTail[type] == node)
            m_usedByTypeTail[type] = previous;
        node->m_next = static_cast<TileCacheNode *>(m_freeByType[type]);
        m_freeByType[type] = node;
    }
}

// 0x835510
// The arrays' exchanges, members defined in their template's class
// (engine/serialize/serializestream.h), kept out of line for 0x834310,
// 0x8343c0, 0x834470 and 0x834520.
// The four exact: the executable returns each branch's
// result through an inline reader's or writer's (StreamValueInPlace), with
// its own flag bit (2 for the read, 4 for the write).
template
Result StreamExchange<int[4]>::Do(SerializeStream *pS, int (*value)[4]);

// 0x8355c0
template
Result StreamExchange<ObjectListPool[4]>::Do(SerializeStream *pS, ObjectListPool (*value)[4]);

// 0x835670
// The array's exchange, a member defined in its template's class
// (engine/serialize/serializestream.h), kept out of line for 0x834470.
template
Result StreamExchange<RGE_Border_Type[16]>::Do(SerializeStream *pS, RGE_Border_Type (*value)[16]);

// 0x835720
template
Result StreamExchange<void *[17]>::Do(SerializeStream *pS, void *(*value)[17]);

// 0x8357d0
void RGE_Map::takeTileCache(RGE_Tile *tile)
{
    unsigned int type = tile->m_type;
    if (m_disableTileCaching != 0) {
        tile->m_objects = reinterpret_cast<RGE_Object_List *>(m_scratchTiles[type]);
        return;
    }
    TileCacheNode *node = static_cast<TileCacheNode *>(m_freeByType[type]);
    if (node != NULL) {
        m_freeByType[type] = node->m_next;
        tile->m_objects = static_cast<RGE_Object_List *>(node->m_owner);
        node->m_owner = tile;
        node->m_next = NULL;
        if (m_usedByTypeHead[type] == NULL) {
            m_usedByTypeHead[type] = node;
            m_usedByTypeTail[type] = node;
        } else {
            static_cast<TileCacheNode *>(m_usedByTypeTail[type])->m_next = node;
            m_usedByTypeTail[type] = node;
        }
        return;
    }
    if (m_dynamicTileCacheUsed < m_dynamicTileCacheSize) {
        tile->m_objects = reinterpret_cast<RGE_Object_List *>(
            new TShape(*reinterpret_cast<ShapeData *>(g_tileShapeTemplates[type])));
        m_dynamicTileCache[m_dynamicTileCacheUsed].m_owner = tile;
        m_dynamicTileCache[m_dynamicTileCacheUsed].m_next = NULL;
        TileCacheNode *entry = &m_dynamicTileCache[m_dynamicTileCacheUsed];
        if (m_usedByTypeHead[type] == NULL) {
            m_usedByTypeHead[type] = entry;
            m_usedByTypeTail[type] = entry;
            m_dynamicTileCacheUsed++;
        } else {
            static_cast<TileCacheNode *>(m_usedByTypeTail[type])->m_next = entry;
            m_usedByTypeTail[type] = entry;
            m_dynamicTileCacheUsed++;
        }
        return;
    }
    RGE_View *view = static_cast<RGE_View *>(m_theView);
    int left = view->m_cornerPixelX - 0xc0;
    int top = view->m_cornerPixelY - 0x60;
    int right = view->m_rect.width + view->m_cornerPixelX + 0x60;
    int bottom = view->m_rect.height + view->m_cornerPixelY + 0x30;
    for (node = static_cast<TileCacheNode *>(m_usedByTypeHead[type]); node != NULL; node = node->m_next) {
        RGE_Tile *other = static_cast<RGE_Tile *>(node->m_owner);
        if (other->m_screenX < left || other->m_screenX > right || other->m_screenY < top
            || other->m_screenY > bottom) {
            tile->m_objects = other->m_objects;
            static_cast<RGE_Tile *>(node->m_owner)->m_objects = NULL;
            node->m_owner = tile;
            return;
        }
    }
    for (unsigned int i = 0; (int)i < 17; i++) {
        if (i != type && (node = static_cast<TileCacheNode *>(m_freeByType[i])) != NULL) {
            m_freeByType[i] = node->m_next;
            if (node->m_owner != NULL)
                delete static_cast<TShape *>(node->m_owner);
            tile->m_objects = reinterpret_cast<RGE_Object_List *>(
                new TShape(*reinterpret_cast<ShapeData *>(g_tileShapeTemplates[type])));
            node->m_owner = tile;
            node->m_next = NULL;
            if (m_usedByTypeHead[type] == NULL)
                m_usedByTypeHead[type] = node;
            else
                static_cast<TileCacheNode *>(m_usedByTypeTail[type])->m_next = node;
            m_usedByTypeTail[type] = node;
            return;
        }
    }
    for (;;) {
        for (unsigned int i = 0; (int)i < 17; i++) {
            if (i == type)
                continue;
            TileCacheNode *previous = NULL;
            for (node = static_cast<TileCacheNode *>(m_usedByTypeHead[i]); node != NULL; node = node->m_next) {
                RGE_Tile *other = static_cast<RGE_Tile *>(node->m_owner);
                if (other->m_screenX < left || other->m_screenX > right || other->m_screenY < top
                    || other->m_screenY > bottom) {
                    if (other->m_objects != NULL)
                        delete reinterpret_cast<TShape *>(other->m_objects);
                    static_cast<RGE_Tile *>(node->m_owner)->m_objects = NULL;
                    if (previous == NULL)
                        m_usedByTypeHead[i] = node->m_next;
                    else
                        previous->m_next = node->m_next;
                    if (m_usedByTypeTail[i] == node)
                        m_usedByTypeTail[i] = previous;
                    tile->m_objects = reinterpret_cast<RGE_Object_List *>(
                        new TShape(*reinterpret_cast<ShapeData *>(g_tileShapeTemplates[type])));
                    node->m_owner = tile;
                    node->m_next = NULL;
                    if (m_usedByTypeHead[type] == NULL)
                        m_usedByTypeHead[type] = node;
                    else
                        static_cast<TileCacheNode *>(m_usedByTypeTail[type])->m_next = node;
                    m_usedByTypeTail[type] = node;
                    return;
                }
                previous = node;
            }
        }
        left += 0x60;
        right -= 0x60;
        top += 0x30;
        bottom -= 0x30;
    }
}

// 0x835bd0
void RGE_Map::createTileCache(RGE_View *view)
{
    m_theView = view;
    MEMORYSTATUS status;
    GlobalMemoryStatus(&status);
    for (int type = 0; type < 17; type++) {
        m_usedByTypeHead[type] = NULL;
        m_usedByTypeTail[type] = NULL;
        m_freeByType[type] = NULL;
    }
    m_disableTileCaching = 0;
    unsigned int megabytes = (status.dwTotalPhys + 900000) >> 20;
    if (megabytes <= 34) {
        m_dynamicTileCacheSize = 0;
        m_disableTileCaching = 1;
    } else if (megabytes <= 40) {
        m_dynamicTileCacheSize = 400;
    } else if (megabytes <= 64) {
        m_dynamicTileCacheSize = 1200;
    } else {
        m_dynamicTileCacheSize = 2500;
    }
    m_dynamicTileCacheUsed = 0;
    if (m_disableTileCaching != 0) {
        m_dynamicTileCache = NULL;
        for (int i = 0; i < 17; i++)
            m_scratchTiles[i] = new TShape(*reinterpret_cast<ShapeData *>(g_tileShapeTemplates[i]));
    } else {
        m_dynamicTileCache = new TileCacheNode[m_dynamicTileCacheSize];
        unsigned char *bytes = reinterpret_cast<unsigned char *>(m_dynamicTileCache);
        unsigned int size = m_dynamicTileCacheSize * sizeof(TileCacheNode);
        for (unsigned int i = 0; i < size; i++)
            bytes[i] = 0;
        for (int i = 0; i < 17; i++)
            m_scratchTiles[i] = NULL;
    }
}

// 0x835db0
// 1.000 same (0.818 with pointers to the level's limit and
// to the pool taken first): the tables read again at each use (lever m).
//
// The four pools: a tile of n objects takes its array from the first pool
// whose entries hold n (2, 4, 12 and 250 objects); the first two pools'
// blocks are an eighth and a 32nd of the map's tiles, the others 32 and 16.
void RGE_Map::createObjectListPools()
{
    m_poolMaxCounts[0] = 2;
    int tiles = m_height * m_width;
    m_poolMaxCounts[1] = 4;
    m_poolMaxCounts[2] = 12;
    m_poolHeapSizes[2] = 32;
    m_poolMaxCounts[3] = 250;
    m_poolHeapSizes[3] = 16;
    m_poolHeapSizes[0] = tiles / 8;
    m_poolHeapSizes[1] = tiles / 32;
    m_poolOfCount = new unsigned char[251];
    int level = 0;
    for (int i = 0; i <= 250; i++) {
        if (i > m_poolMaxCounts[level])
            level++;
        m_poolOfCount[i] = (unsigned char)level;
    }
    for (int i = 0; i < 4; i++) {
        m_objectListPools[i].m_buffers = NULL;
        m_objectListPools[i].m_sizes = NULL;
        m_objectListPools[i].m_index = i;
        m_objectListPools[i].m_capacity = 8;
        m_objectListPools[i].m_count = 0;
        m_objectListPools[i].m_freeList = NULL;
        m_objectListPools[i].m_block = -1;
        m_objectListPools[i].m_nextEntry = -1;
        m_objectListPools[i].m_totalEntries = 0;
        m_objectListPools[i].m_freeCount = 0;
        m_objectListPools[i].m_heapSize = m_poolHeapSizes[i];
        m_objectListPools[i].m_entrySize = m_poolMaxCounts[i];
        FUN_00836700(&m_objectListPools[i]);
        growPoolTables(&m_objectListPools[i], 8);
        addPoolBlock(&m_objectListPools[i], m_poolHeapSizes[i]);
    }
    m_objectListPoolsActive = 1;
}

// 0x835f20
void RGE_Map::addTileObject(RGE_Tile *tile, RGE_Static_Object *object)
{
    unsigned int count = tile->m_objectCount;
    if (count == 0) {
        RGE_Static_Object **objects = reinterpret_cast<RGE_Static_Object **>(takeObjectList(0));
        tile->m_objectArray = objects;
        objects[0] = object;
        tile->m_objectCount = 1;
        return;
    }
    RGE_Static_Object **objects = tile->m_objectArray;
    unsigned int level = m_poolOfCount[count];
    if (count < 250) {
        RGE_Static_Object **array = objects;
        if (level != m_poolOfCount[count + 1]) {
            array = reinterpret_cast<RGE_Static_Object **>(takeObjectList(level + 1));
            memcpy(array, objects, count * 4);
            releaseObjectList(&m_objectListPools[level], reinterpret_cast<int *>(objects));
            tile->m_objectArray = array;
        }
        array[count] = object;
        tile->m_objectCount++;
    }
}

// 0x835fd0
void RGE_Map::deleteTileObjects(RGE_Tile *tile)
{
    unsigned int count = tile->m_objectCount;
    RGE_Static_Object **objects = tile->m_objectArray;
    int level = m_poolOfCount[count];
    if (count != 0) {
        tile->m_isDeletingObjects = 1;
        for (int i = 0; i < (int)count; i++) {
            if (objects[i] != NULL)
                delete objects[i];
        }
        releaseObjectList(&m_objectListPools[level], reinterpret_cast<int *>(objects));
        tile->m_objectArray = NULL;
        tile->m_objectCount = 0;
        tile->m_isDeletingObjects = 0;
    }
}

// 0x836050
// 0.954 with the copy through copyBytesIndexed (lever ch)
// and the pool's test in the other operand order.
// The stores and the calls follow the executable's; it keeps the
// object's slot in a stack slot of its own.
void RGE_Map::deleteObjectAt(RGE_Tile *tile, int index)
{
    unsigned int count = tile->m_objectCount;
    RGE_Static_Object **objects = tile->m_objectArray;
    unsigned int level = m_poolOfCount[count];
    tile->m_isDeletingObjects = true;
    RGE_Static_Object **slot = &objects[index];
    delete *slot;
    int last = count - 1;
    tile->m_isDeletingObjects = false;
    if (index < last)
        *slot = objects[last];
    if (last != 0) {
        if (m_poolOfCount[count] != m_poolOfCount[last]) {
            RGE_Static_Object **array = reinterpret_cast<RGE_Static_Object **>(takeObjectList(level - 1));
            copyBytesIndexed(array, objects, last * 4);
            releaseObjectList(&m_objectListPools[level], reinterpret_cast<int *>(objects));
            tile->m_objectArray = array;
        }
        tile->m_objectCount = (unsigned char)last;
        return;
    }
    releaseObjectList(&m_objectListPools[level], reinterpret_cast<int *>(objects));
    tile->m_objectCount = 0;
}

// 0x836160
void RGE_Map::removeTileObject(RGE_Tile *tile, RGE_Static_Object *object)
{
    unsigned int count = tile->m_objectCount;
    RGE_Static_Object **objects = tile->m_objectArray;
    unsigned int level = m_poolOfCount[count];
    if (count == 0)
        return;
    int i;
    for (i = 0; i < (int)count; i++) {
        if (objects[i] == object)
            goto found;
    }
    return;
found:
    int last = count - 1;
    if (i < last)
        objects[i] = objects[last];
    if (last == 0) {
        releaseObjectList(&m_objectListPools[level], reinterpret_cast<int *>(objects));
    } else if (m_poolOfCount[last] != m_poolOfCount[count]) {
        RGE_Static_Object **array = reinterpret_cast<RGE_Static_Object **>(takeObjectList(level - 1));
        copyBytesIndexed(array, objects, last * 4);
        releaseObjectList(&m_objectListPools[level], reinterpret_cast<int *>(objects));
        tile->m_objectCount = (unsigned char)last;
        tile->m_objectArray = array;
        return;
    }
    tile->m_objectCount = (unsigned char)last;
}

// 0x836430
RGE_Static_Object *RGE_Map::findObjectOfClass(RGE_Tile *tile, int objectClass)
{
    for (int i = 0; i < tile->m_objectCount; i++) {
        if (tile->m_objectArray[i]->m_master->m_objectClass == objectClass)
            return tile->m_objectArray[i];
    }
    return NULL;
}

// 0x836480
// 0.952 (each object read from the tile at each
// use, lever m): the tests, calls and stores match in order; the executable keeps
// the zone and the nearest distance in each other's frame slots (two
// attempts; layout only).
RGE_Static_Object *RGE_Map::findObject(RGE_Tile *tile, int masterId, float x, float y, char checkState,
                                       unsigned char state, RGE_Static_Object *zoneObject)
{
    int zone;
    if (x > -1.0f && y > -1.0f && zoneObject != NULL)
        zone = (unsigned short)zoneObject->getZone((int)x, (int)y);
    else
        zone = -1;
    RGE_Static_Object *found = NULL;
    float nearest = -1.0f;
    for (int i = 0; i < tile->m_objectCount; i++) {
        if (tile->m_objectArray[i]->m_master->m_id == masterId
            && (!checkState || tile->m_objectArray[i]->m_state == state)) {
            if (x == -1.0f || y == -1.0f)
                return tile->m_objectArray[i];
            if (zone <= -1
                || (unsigned short)zoneObject->getZone((int)tile->m_objectArray[i]->m_x, (int)tile->m_objectArray[i]->m_y)
                       == zone) {
                float dy = y - tile->m_objectArray[i]->m_y;
                float dx = x - tile->m_objectArray[i]->m_x;
                float distance = dy * dy + dx * dx;
                if (nearest == -1.0f || distance < nearest) {
                    nearest = distance;
                    found = tile->m_objectArray[i];
                }
            }
        }
    }
    return found;
}

// 0x836260
// Each object on the tile drawn into the area (the view's records while it
// draws): in sight (0xf) in its owner's colour; otherwise only an object
// whose master is 50 or more and that keeps its look in the fog (+0x188),
// as its owner's bits seen (+0x184) say (sees: drawn as in sight;
// explored: as the fog shows it), and walls (class 0x22) always; on a tile
// not explored those take the layers up to 0x28 meanwhile (else 5). In the
// fog an object is drawn by its master's fog visibility (+0x6d): 3 in the
// colour of the player it was last seen as (its +0xcc) when the viewed
// player shares the owner's sight, 0 only its selection (+0x3a, 0x8b1a40),
// others in its owner's colour; out of the fog, 3 is not drawn.
// TODO(decomp): the static object's slot 3 (the drawing) is declared with
// ints (stat_obj.h): the area and the colour table are passed as such; the
// moving object's +0xcc is declared an int, read here as a player.
void RGE_Map::drawTileObjects(RGE_Tile *tile, TDrawArea *area, int x, short y, DrawRecordList *records,
                           unsigned char seen)
{
    int savedFlags = 0;
    for (int i = 0; i < tile->m_objectCount; i++) {
        RGE_Static_Object *object = tile->m_objectArray[i];
        if (object == NULL)
            continue;
        bool widened = false;
        bool visible = false;
        bool restore = false;
        bool explored = false;
        if (seen != 0xf && object->m_master->m_masterType >= 0x32
            && static_cast<RGE_Combat_Object *>(object)->m_multiUnifiedPoints != 0) {
            unsigned int bits = static_cast<RGE_Combat_Object *>(object)->m_visibility;
            if ((g_viewVisibleMask & bits) != 0) {
                visible = true;
                widened = true;
                restore = true;
            } else if ((g_viewExploredMask & bits) != 0) {
                explored = true;
                widened = true;
                restore = true;
            }
        }
        if (object->m_master->m_objectClass == 0x22) {
            widened = true;
            restore = true;
            visible = true;
        }
        unsigned char fogVisibility = object->m_master->m_fogVisibility;
        WorldPlayerBase *owner = object->m_owner;
        if (widened && seen == 0) {
            records->setLayers(0, 0x28);
            if (!visible)
                goto fogged;
        } else if (seen != 0xf && !visible) {
            goto fogged;
        }
        if (fogVisibility != 3) {
            if (seen != 0xf) {
                savedFlags = g_shapeDrawFlags;
                g_shapeDrawFlags = 0;
            }
            object->draw(area, x, y, owner->m_displayColor);
            if (seen != 0xf)
                g_shapeDrawFlags = savedFlags;
            continue;
        }
    fogged:
        if (seen == 0x80 || explored) {
            if (fogVisibility == 3) {
                WorldPlayer *viewed = g_nullWorldPlayerIndex.m_value == (unsigned int)owner->m_world->m_localPlayerIndex
                                          ? NULL
                                          : owner->m_world->m_players[owner->m_world->m_localPlayerIndex].get();
                if (viewed->m_sharesSight[owner->m_index] != 0)
                    object->draw(area, x, y,
                                 static_cast<RGE_Doppleganger_Object *>(object)->m_originalOwner->m_displayColor);
            } else if (fogVisibility == 0) {
                if (object->m_selectionFlags != 0)
                    object->draw_selection(area, x, y);
            } else {
                object->draw(area, x, y, owner->m_displayColor);
            }
        }
        if (restore && seen == 0)
            records->setLayers(0, 5);
    }
}

// 0x8365e0
void RGE_Map::releaseObjectList(ObjectListPool *pool, int *entry)
{
    *reinterpret_cast<int **>(entry) = pool->m_freeList;
    pool->m_freeCount++;
    pool->m_freeList = entry;
}

// 0x836600
int *RGE_Map::takeObjectList(int level)
{
    ObjectListPool *pool = &m_objectListPools[level];
    if (pool->m_freeCount == 0)
        addPoolBlock(pool, pool->m_heapSize);
    int *entry = pool->m_freeList;
    if (entry != NULL) {
        pool->m_freeCount--;
        pool->m_freeList = *reinterpret_cast<int **>(entry);
        return entry;
    }
    int index = pool->m_nextEntry;
    int block = pool->m_block;
    int *buffer = pool->m_buffers[block];
    pool->m_freeCount--;
    pool->m_nextEntry = index + 1;
    if (index + 1 == pool->m_sizes[block]) {
        block++;
        pool->m_nextEntry = 0;
        if (block == pool->m_count)
            block = -1;
        pool->m_block = block;
    }
    return buffer + pool->m_entrySize * index;
}

// 0x836680
// A block of `size` times the buffer's entries added, the tables made
// larger by four first when they are full.
void RGE_Map::addPoolBlock(ObjectListPool *buffer, int size)
{
    int index = buffer->m_count;
    if (index == buffer->m_capacity) {
        growPoolTables(buffer, index + 4);
        index = buffer->m_count;
    }
    buffer->m_count = index + 1;
    buffer->m_sizes[index] = size;
    buffer->m_buffers[index] = new int[buffer->m_entrySize * size];
    buffer->m_totalEntries += size;
    buffer->m_freeCount += size;
    buffer->m_blocksAdded++;
    if (buffer->m_block == -1) {
        buffer->m_block = index;
        buffer->m_nextEntry = 0;
    }
}

// 0x836700
void RGE_Map::FUN_00836700(ObjectListPool *buffer)
{
    buffer->unk_0x34 = 0;
    buffer->unk_0x38 = 0;
    buffer->m_blocksAdded = 0;
    buffer->unk_0x40 = 0;
}

// A run of bytes cleared one by one: the compiler makes the loop the
// executable's inline rep stosd, then rep stosb of the size's last two bits.
static inline void clearBytes(void *block, unsigned int size)
{
    unsigned char *byte = static_cast<unsigned char *>(block);
    for (unsigned int i = 0; i < size; i++)
        byte[i] = 0;
}

// 0x836730
// The tables of the blocks and their sizes made `capacity` long (zeroed),
// the blocks kept, when they are not that long yet.
void RGE_Map::growPoolTables(ObjectListPool *buffer, int capacity)
{
    if (capacity < buffer->m_capacity)
        return;
    int **buffers = new int *[capacity];
    clearBytes(buffers, capacity * sizeof(int *));
    int *sizes = new int[capacity];
    clearBytes(sizes, capacity * sizeof(int));
    if (buffer->m_buffers != NULL) {
        for (int i = 0; i < buffer->m_count; i++) {
            buffers[i] = buffer->m_buffers[i];
            sizes[i] = buffer->m_sizes[i];
        }
        delete[] buffer->m_buffers;
        delete[] buffer->m_sizes;
    }
    buffer->m_sizes = sizes;
    buffer->m_buffers = buffers;
    buffer->m_capacity = capacity;
}

// 0x836830
// The data file's numbers of pointers are read into the pointers and
// replaced later (new_map); the terrains' limit ("max_terrain") is read and
// dropped.
Result RGE_Map::serialize(int terrainCount, unsigned int terrainTableSize, SerializeStream *pS)
{
    short maxTerrain;

    RESULT_CHECK(pS->Skip(4));
    RESULT_CHECK(Exchange("", 0, "ptr_to_int( map )", pS, ptr_to_int(&m_tiles)));
    RESULT_CHECK(Exchange("", 0, "& map_width", pS, &m_width));
    RESULT_CHECK(Exchange("", 0, "& map_height", pS, &m_height));
    RESULT_CHECK(Exchange("", 0, "& world_width", pS, &m_pixelWidth));
    RESULT_CHECK(Exchange("", 0, "& world_height", pS, &m_pixelHeight));
    RESULT_CHECK(Exchange("", 0, "& tilesizes", pS, &m_tileSizes));
    m_terrainTypes.resize(terrainTableSize);
    RESULT_CHECK(pS->Skip(2));
    for (unsigned int i = 0; i < terrainTableSize; i++)
        RESULT_CHECK(StreamExchange<RGE_Tile_Set>::Do(terrainTableSize, pS, &m_terrainTypes[i]));
    m_terrainTypes.resize(terrainCount);
    RESULT_CHECK(Exchange("", 0, "& border_types", pS, &m_borderTypes));
    RESULT_CHECK(Exchange("", 0, "ptr_to_int( map_row_offset )", pS, ptr_to_int(&m_tileRows)));
    RESULT_CHECK(Exchange("", 0, "& map_min_x", pS, &m_minX));
    RESULT_CHECK(Exchange("", 0, "& map_min_y", pS, &m_minY));
    RESULT_CHECK(Exchange("", 0, "& map_max_x", pS, &m_widthF));
    RESULT_CHECK(Exchange("", 0, "& map_max_y", pS, &m_heightF));
    RESULT_CHECK(Exchange("", 0, "& map_max_xplus1", pS, &m_widthPlusOne));
    RESULT_CHECK(Exchange("", 0, "& map_max_yplus1", pS, &m_heightPlusOne));
    RESULT_CHECK(ExchangeWithTypeConversion<short>("", 0, "& mNumValidTerrainTypes", pS, &mNumValidTerrainTypes));
    RESULT_CHECK(Exchange("", 0, "& num_borders", pS, &m_numBorders));
    RESULT_CHECK(Exchange("", 0, "& max_terrain", pS, &maxTerrain));
    RESULT_CHECK(Exchange("", 0, "& tile_width", pS, &m_tileWidth));
    RESULT_CHECK(Exchange("", 0, "& tile_height", pS, &m_tileHeight));
    RESULT_CHECK(Exchange("", 0, "& tile_half_height", pS, &m_tileHalfHeight));
    RESULT_CHECK(Exchange("", 0, "& tile_half_width", pS, &m_tileHalfWidth));
    RESULT_CHECK(Exchange("", 0, "& elev_height", pS, &m_elevHeight));
    RESULT_CHECK(Exchange("", 0, "& cur_row", pS, &m_curRow));
    RESULT_CHECK(Exchange("", 0, "& cur_col", pS, &m_curCol));
    RESULT_CHECK(Exchange("", 0, "& block_beg_row", pS, &m_blockBegRow));
    RESULT_CHECK(Exchange("", 0, "& block_end_row", pS, &m_blockEndRow));
    RESULT_CHECK(Exchange("", 0, "& block_beg_col", pS, &m_blockBegCol));
    RESULT_CHECK(Exchange("", 0, "& block_end_col", pS, &m_blockEndCol));
    RESULT_CHECK(Exchange("", 0, "ptr_to_int( search_map )", pS, ptr_to_int(&m_searchMap)));
    RESULT_CHECK(Exchange("", 0, "ptr_to_int( search_map_rows )", pS, ptr_to_int(&m_searchMapRows)));
    RESULT_CHECK(Exchange("", 0, "& any_frame_change", pS, &m_anyFrameChange));
    RESULT_CHECK(Exchange("", 0, "& map_visible_flag", pS, &m_mapVisibleFlag));
    RESULT_CHECK(Exchange("", 0, "& fog_flag", pS, &m_fogFlag));
    RESULT_CHECK(pS->Skip(1));
    RESULT_CHECK(Exchange("", 0, "& UMV_Data_List_Used", pS, &m_umvDataListUsed));
    RESULT_CHECK(Exchange("", 0, "& UMV_Data_List_Size", pS, &m_umvDataListSize));
    RESULT_CHECK(Exchange("", 0, "ptr_to_int( UMV_Data_GUID )", pS, ptr_to_int(&m_umvDataGuid)));
    RESULT_CHECK(Exchange("", 0, "ptr_to_int( UMV_Data_Points )", pS, ptr_to_int(&m_umvDataPoints)));
    RESULT_CHECK(Exchange("", 0, "ptr_to_int( OB_Manager )", pS, ptr_to_int(&m_obstructions)));
    RESULT_CHECK(Exchange("", 0, "ptr_to_int( random_map )", pS, ptr_to_int(&m_randomMap)));
    RESULT_CHECK(Exchange("", 0, "ptr_to_int( game_world )", pS, ptr_to_int(&m_world)));
    RESULT_CHECK(Exchange("", 0, "ptr_to_int( map_zones )", pS, ptr_to_int(&m_mapZones)));
    RESULT_CHECK(Exchange("", 0, "ptr_to_int( unified_vis_map )", pS, ptr_to_int(&m_unifiedVisMap)));
    RESULT_CHECK(Exchange("", 0, "ptr_to_int( unit_manager )", pS, ptr_to_int(&m_unitManager)));
    RESULT_CHECK(Exchange("", 0, "ptr_to_int( map_copy_data )", pS, ptr_to_int(&m_mapCopyData)));
    RESULT_CHECK(Exchange("", 0, "& OL_SystemActive", pS, &m_objectListPoolsActive));
    RESULT_CHECK(Exchange("", 0, "ptr_to_int( OL_ZoneNum )", pS, ptr_to_int(&m_poolOfCount)));
    RESULT_CHECK(Exchange("", 0, "& OL_MaxListSize", pS, &m_poolMaxCounts));
    RESULT_CHECK(Exchange("", 0, "& OL_HeapSize", pS, &m_poolHeapSizes));
    RESULT_CHECK(Exchange("", 0, "& OL_Pool", pS, &m_objectListPools));
    RESULT_CHECK(Exchange("", 0, "ptr_to_int( theView )", pS, ptr_to_int(&m_theView)));
    RESULT_CHECK(Exchange("", 0, "& DisableTileCaching", pS, &m_disableTileCaching));
    RESULT_CHECK(Exchange("", 0, "ptr_to_int( DynamicTileCache )", pS, ptr_to_int(&m_dynamicTileCache)));
    RESULT_CHECK(Exchange("", 0, "& DynamicTileCacheSize", pS, &m_dynamicTileCacheSize));
    RESULT_CHECK(Exchange("", 0, "& DynamicTileCacheUsed", pS, &m_dynamicTileCacheUsed));
    RESULT_CHECK(Exchange("", 0, "& UsedByTypeHead", pS, &m_usedByTypeHead));
    RESULT_CHECK(Exchange("", 0, "& UsedByTypeTail", pS, &m_usedByTypeTail));
    RESULT_CHECK(Exchange("", 0, "& FreeByType", pS, &m_freeByType));
    RESULT_CHECK(Exchange("", 0, "& ScratchTile", pS, &m_scratchTiles));
    return Result("", 0);
}

// 0x837cf0
void RGE_Map::addFootprintPoint(UMV_Offset_Point *list, int x, int y)
{
    if ((x != 0 || y != 0) && list != NULL) {
        int count = list[0].m_x;
        if (count < list[0].m_y) {
            for (int i = 1; i <= count; i++) {
                if (list[i].m_x == x && list[i].m_y == y)
                    return;
            }
            count++;
            list[count].m_x = x;
            list[count].m_y = y;
            list[0].m_x = count;
        }
    }
}

// 0x8380c0
// The width kept as a short of its own for
// the lower corners (tile[width - 1], tile[width + 1]) and `below` a copy of
// it for the lower side and the stores, as the executable keeps two slots
// (-0x30 for the corners, -0x40 for below); all five offsets as plain shorts
// gave 0.828 (the compiler merges the copy), up as a plain short 0.857,
// aboveRight as a one-element array 0.867. The executable keeps each short
// offset in a dword slot (movzx on the store, cwde at each load); this build
// does the same for the plain ones, so what is left is frame slots.
// Tried: the grown rectangle's four sums named first, then cut
// (the executable's order: x1 - 2, y1 - 2, x2 + 2, y2 + 2, the floors,
// the caps): 0.852; not kept.
// The neighbours below, above right and up as one-element
// arrays (lever ag, arr3 --wide): frame slots of their own.
// (0.905 while the last step was declared with int corners.) The
// calls, the tests (in the executable's order), the stores and the loops
// follow the executable's; the executable keeps the decision in a register
// and the rectangle in other frame slots, and lays the blocks of the tests
// out in another order. setElevation takes its corners as shorts (it works
// on them as words in place), which makes this compiler keep them in
// registers for the last call, where the executable pushes its slots.
// The neighbours are reached through the map's width cut to a short, as the
// executable does.
// 0.879, `left` declared first in the tile's
// block (declup2; constant-initialised, no earlier use in the block).
void RGE_Map::smoothElevation(int x1, int y1, int x2, int y2, unsigned char maxHeight)
{
    short width = (short)m_width;
    short aboveLeft = ~width;
    short above = -width;
    short aboveRight = 1 - width;
    short below[1] = {width};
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
        x1 = x1 - 2 < 0 ? 0 : x1 - 2;
        y1 = y1 - 2 < 0 ? 0 : y1 - 2;
        changed = false;
        x2 = x2 + 2 >= m_width ? m_width - 1 : x2 + 2;
        y2 = y2 + 2 >= m_height ? m_height - 1 : y2 + 2;
        fillElevationTroughs(x1, y1, x2, y2, maxHeight);
        for (int y = y1; y <= y2; y++) {
            RGE_Tile *tile = &m_tileRows[y][x1];
            for (int x = x1; x <= x2; x++) {
                short left = 0;
                unsigned char height = tile->m_height;
                // Which neighbours are higher.
                short up[1] = {0};
                short upRight = 0;
                short right = 0;
                short downRight = 0;
                short down = 0;
                short downLeft = 0;
                short upLeft = 0;
                if (y > 0 && tile[above].m_height > height)
                    up[0] = 1;
                if (y < m_height - 1 && tile[below[0]].m_height > height)
                    down = 1;
                if (x > 0 && tile[-1].m_height > height)
                    left = 1;
                if (x < m_width - 1 && tile[1].m_height > height)
                    right = 1;
                if (y > 0) {
                    if (x > 0 && tile[aboveLeft].m_height > height)
                        upLeft = 1;
                    if (x < m_width - 1 && tile[aboveRight].m_height > height)
                        upRight = 1;
                }
                if (y < m_height - 1) {
                    if (x > 0 && tile[width - 1].m_height > height)
                        downLeft = 1;
                    if (x < m_width - 1 && tile[width + 1].m_height > height)
                        downRight = 1;
                }
                // A higher corner its sides do not lead up to.
                bool raise = false;
                if (upLeft
                    && ((upRight && !up[0]) || (right && !upRight) || (downLeft && !left) || (down && !downLeft)
                        || (downRight && !down && !right)))
                    raise = true;
                if (upRight && !raise
                    && ((downRight && !right) || (down && !downRight) || (upLeft && !up[0]) || (left && !upLeft)
                        || (downLeft && !left && !down)))
                    raise = true;
                if (downRight && !raise
                    && ((downLeft && !down) || (left && !downLeft) || (upRight && !right) || (up[0] && !upRight)
                        || (upLeft && !up[0] && !left)))
                    raise = true;
                if (downLeft && !raise
                    && ((upLeft && !left) || (up[0] && !upLeft) || (downRight && !down) || (right && !downRight)
                        || (upRight && !right && !up[0])))
                    raise = true;
                if (raise) {
                    if (height >= maxHeight) {
                        if (upLeft)
                            tile[aboveLeft].m_height = height;
                        if (up[0])
                            tile[above].m_height = height;
                        if (upRight)
                            tile[aboveRight].m_height = height;
                        if (right)
                            tile[1].m_height = height;
                        if (downRight)
                            tile[below[0] + 1].m_height = height;
                        if (down)
                            tile[below[0]].m_height = height;
                        if (downLeft)
                            tile[below[0] - 1].m_height = height;
                        if (left)
                            tile[-1].m_height = height;
                    } else {
                        tile->m_height = height + 1;
                    }
                    changed = true;
                }
                tile++;
            }
        }
        if (limitElevationSteps(x1, y1, x2, y2, maxHeight))
            changed = true;
    } while (changed);
    setElevation(x1, y1, x2, y2, 0, 0, 0);
}

// 0x838570
// The grown rectangle's floors tested as
// `left <= 0`, `top <= 0` (the executable's test/cmovle). The executable
// keeps the short offsets as the smoothing does (width at -0x30, ~width,
// -width, 1 - width, a copy of width as below at -0x3c; the lower corners as
// tile[width - 1] and tile[width + 1], no slots of their own): that form
// scored 0.912-0.917 here (the compiler merges the copy of width), so the
// corner offsets stay as named shorts.
// The neighbours above and above left, the new right, the last row and the fill as one-element
// arrays (lever ag, arr3 --wide): frame slots of their own.
// The tests, the fills and their order match (the flags are shorts
// and the rows' offsets shorts worked out first, as the executable has
// them); it keeps the rectangle and the "changed" flag in its arguments'
// slots and other frame slots.
// Each bound computed first, then cut (`v = e; if (v < 0) v = 0;`).
// The neighbours' left and top as `left - 1`
// kept at `left` below 1 (lever jj).
// `upLeft` declared just above the second
// pass's test that first uses it (declup4; constant-initialised).
// downRight declared at the loop body's top (declup; 0.930).
void RGE_Map::fillTerrainGaps(int x1, int y1, int x2, int y2, unsigned char terrain)
{
    short width = (short)m_width;
    short above[1] = {-width};
    short below = width;
    short aboveLeft[1] = {-width - 1};
    short aboveRight = 1 - width;
    short belowLeft = width - 1;
    short belowRight = width + 1;
    int left = x1;
    if (left < 0)
        left = 0;
    int top = y1;
    if (top < 0)
        top = 0;
    if (x2 >= m_width)
        x2 = m_width - 1;
    if (y2 >= m_height)
        y2 = m_height - 1;
    for (;;) {
        bool changed = false;
        int newLeft = left - 1;
        if (left <= 0)
            newLeft = left;
        int newTop = top - 1;
        if (top <= 0)
            newTop = top;
        int newRight[1] = {x2 + 1};
        if (x2 >= m_width - 1)
            newRight[0] = x2;
        int newBottom = y2 + 1;
        if (y2 >= m_height - 1)
            newBottom = y2;
        for (int pass = 0; pass < 2; pass++) {
            for (int y = newTop; y <= newBottom; y++) {
                RGE_Tile *tile = &m_tileRows[y][newLeft];
                for (int x = newLeft; x <= newRight[0]; x++, tile++) {
                    short downRight = 0;
                    if (tile->m_terrain == terrain)
                        continue;
                    short up = 0;
                    short right = 0;
                    short upRight = 0;
                    short downLeft = 0;
                    short left = 0;
                    short down = 0;
                    if (y > 0)
                        if (tile[above[0]].m_terrain == terrain)
                            up = 1;
                    int maxY[1] = {m_height - 1};
                    if (y < maxY[0])
                        if (tile[below].m_terrain == terrain)
                            down = 1;
                    if (x > 0 && tile[-1].m_terrain == terrain)
                        left = 1;
                    int maxX = m_width - 1;
                    if (x < maxX)
                        if (tile[1].m_terrain == terrain)
                            right = 1;
                    short upLeft = 0;
                    if (pass == 1) {
                        upRight = 0;
                        if (y > 0) {
                            if (x > 0)
                                if (tile[aboveLeft[0]].m_terrain == terrain)
                                    upLeft = 1;
                            if (x < maxX)
                                if (tile[aboveRight].m_terrain == terrain)
                                    upRight = 1;
                        }
                        if (y < maxY[0]) {
                            downLeft = 0;
                            if (x > 0)
                                if (tile[belowLeft].m_terrain == terrain)
                                    downLeft = 1;
                            if (x < maxX)
                                if (tile[belowRight].m_terrain == terrain)
                                    downRight = 1;
                        }
                    }
                    bool fill[1] = {false};
                    if (pass == 0) {
                        if ((up && down) || (left && right))
                            fill[0] = true;
                    } else {
                        if (upLeft) {
                            if ((upRight && !up) || (right && !upRight) || (downLeft && !left) || (down && !downLeft))
                                fill[0] = true;
                            else if (downRight && !down && !right)
                                fill[0] = true;
                        }
                        if (upRight && !fill[0]
                            && ((upLeft && !up) || (left && !upLeft) || (downRight && !right) || (down && !downRight)
                                || (downLeft && !left && !down)))
                            fill[0] = true;
                        if (downRight && !fill[0]
                            && ((upRight && !right) || (up && !upRight) || (downLeft && !down) || (left && !downLeft)
                                || (upLeft && !left && !up)))
                            fill[0] = true;
                        if (downLeft) {
                            if (fill[0] || (upLeft && !left) || (up && !upLeft) || (downRight && !down)
                                || (right && !downRight) || (upRight && !right && !up))
                                fill[0] = true;
                        }
                    }
                    if (fill[0]) {
                        setTileTerrain(m_world, x, y, terrain, 0, 0);
                        changed = true;
                    }
                }
            }
        }
        top = newTop;
        x2 = newRight[0];
        left = newLeft;
        y2 = newBottom;
        if (!changed)
            return;
    }
}

// 0x8389f0
void RGE_Map::newFilledMap(WorldPlayer *player, BaseWorld *world, unsigned char terrain, int width, int height,
                           WorldPlayerIndexIncludingGaia players)
{
    new_map(width, height, players);
    if (world != NULL)
        world->beginMapChange();
    setTerrainRect(player, world, 0, 0, width - 1, height - 1, terrain, 1, 0);
    if (world != NULL)
        world->endMapChange();
}

// 0x838a60
void RGE_Map::fillTiles(unsigned char terrain, unsigned char height)
{
    for (int y = 0; y < m_height; y++) {
        RGE_Tile *tile = m_tileRows[y];
        for (int x = 0; x < m_width; x++) {
            tile->m_type = 0;
            tile->m_terrain = terrain;
            tile->m_height = height;
            tile->m_screenX = 0;
            tile->m_screenY = 0;
            tile->m_lastDrawnSeen = 0;
            tile->m_lastDrawnEdge = -1;
            tile->m_seen = 0;
            tile->m_redrawFlags = 0;
            tile->unk_0xf = 0;
            tile->unk_0x10 = 0;
            tile->m_lastDrawnBlend = -1;
            tile->m_isDeletingObjects = false;
            tile->m_objects = NULL;
            tile->unk_0x21 = 0xff;
            tile++;
        }
    }
    set_tile_screen_positions(0, 0, m_width - 1, m_height - 1);
}

// 0x838b00
// 0.919 (the corners in the executable's order,
// larger first, and the map's size read into locals), frame slots: the
// tests, the clipping and the stores are the executable's; it keeps the
// larger corner and the map's width in its parameters' slots, where this
// build keeps others.
bool RGE_Map::clearTileFlags(int x1, int y1, int x2, int y2)
{
    if (x1 == x2 && y1 == y2)
        return true;
    int right = x1 <= x2 ? x2 : x1;
    int left = x1 <= x2 ? x1 : x2;
    int bottom = y1 <= y2 ? y2 : y1;
    int top = y1 <= y2 ? y1 : y2;
    int width = m_width;
    int height = m_height;
    if (left >= width || top >= height || right < 0 || bottom < 0)
        return false;
    left = left >= 0 ? left : 0;
    right = right < width ? right : width - 1;
    bottom = bottom < height ? bottom : height - 1;
    top = top >= 0 ? top : 0;
    for (int y = top; y <= bottom; y++) {
        RGE_Tile *tile = &m_tileRows[y][left];
        for (int x = left; x <= right; x++) {
            tile->unk_0xf &= 0x9f;
            tile->unk_0x10 = 0;
            tile++;
        }
    }
    return true;
}

// 0x838d60
void RGE_Map::setAllTileScreenPositions()
{
    set_tile_screen_positions(0, 0, m_width - 1, m_height - 1);
}

// 0x838be0
// 0.880 without the early return for an empty tile (the
// loop's own test, one exit with the result, as the executable has it).
// The tests, the calls and their order follow the executable's; it
// keeps the result and the array in other stack slots and lays the branches
// to the shared removal out differently (written as three removals, as the
// branches suggest, it scores 0.869).
//
// The tile set's list is searched from m_numObjType down, one entry past its
// last (TODO(decomp): as the executable has it).
short RGE_Map::evictTileObjects(BaseWorld *world, short y, short x, short terrain, int remove, int minId, int maxId)
{
    short result = -1;
    RGE_Tile *tile = &m_tileRows[y][x];
    unsigned int count = tile->m_objectCount;
    RGE_Static_Object **objects = tile->m_objectArray;
    for (int i = 0; i < (int)count; i++) {
        RGE_Static_Object *object = objects[i];
        short id = object->m_master->m_id;
        if (id < minId || id > maxId) {
            if (terrain >= 0) {
                short k;
                for (k = m_terrainTypes[terrain].m_numObjType; k >= 0; k--) {
                    if (m_terrainTypes[terrain].m_objTypes[k] == id)
                        break;
                }
                result = id;
                if (k < 0 && !object->m_master->checkPlacement(object->m_owner, object->m_x, object->m_y, NULL, 0, 1, 1, 1,
                                                        0, 0, 0, 0))
                    continue;
            }
            if (remove) {
                deleteObjectAt(tile, i);
                objects = tile->m_objectArray;
                i--;
                count--;
            } else {
                objects[i]->flagForDeletion();
            }
        }
    }
    return result;
}

// 0x838d80
bool RGE_Map::getMapCopySize(int *width, int *height)
{
    if (m_mapCopyData != NULL) {
        *width = m_mapCopyData->m_width;
        *height = m_mapCopyData->m_height;
        return true;
    }
    return false;
}

// 0x838db0
// The scenario editor's Flip Left/Right (`horizontal`) and Flip Up/Down:
// the objects' places mirrored in the copy and their facings with them
// (kept within 0 to 2 pi), then the tiles' terrains and heights swapped
// column for column or row for row.
bool RGE_Map::flipMapCopy(bool horizontal)
{
    MapCopyData *copy = m_mapCopyData;
    if (copy == NULL)
        return false;
    int width = copy->m_width;
    int lastX = width - 1;
    int lastY = copy->m_height - 1;
    int halfWidth = width / 2;
    int halfHeight = copy->m_height / 2;
    for (int i = 0; i < m_mapCopyData->m_objectCount; i++) {
        if (horizontal) {
            m_mapCopyData->m_objects[i].m_x = (float)m_mapCopyData->m_width - m_mapCopyData->m_objects[i].m_x;
            m_mapCopyData->m_objects[i].m_facing = 3.1415927f - m_mapCopyData->m_objects[i].m_facing;
            if (m_mapCopyData->m_objects[i].m_facing < 0.0f)
                m_mapCopyData->m_objects[i].m_facing += 3.1415927f * 2.0f;
        } else {
            m_mapCopyData->m_objects[i].m_y = (float)m_mapCopyData->m_height - m_mapCopyData->m_objects[i].m_y;
            m_mapCopyData->m_objects[i].m_facing = -m_mapCopyData->m_objects[i].m_facing;
            if (m_mapCopyData->m_objects[i].m_facing < 0.0f)
                m_mapCopyData->m_objects[i].m_facing += 3.1415927f * 2.0f;
        }
    }
    if (horizontal) {
        for (int y = 0; y <= lastY; y++) {
            int from = m_mapCopyData->m_width * y;
            int to = lastX + from;
            for (int x = 0; x < halfWidth; x++, from++, to--) {
                unsigned char terrain = m_mapCopyData->m_terrains[from];
                m_mapCopyData->m_terrains[from] = m_mapCopyData->m_terrains[to];
                m_mapCopyData->m_terrains[to] = terrain;
                unsigned char height = m_mapCopyData->m_heights[from];
                m_mapCopyData->m_heights[from] = m_mapCopyData->m_heights[to];
                m_mapCopyData->m_heights[to] = height;
            }
        }
    } else {
        for (int y = 0; y < halfHeight; y++, lastY--) {
            int from = m_mapCopyData->m_width * y;
            int to = m_mapCopyData->m_width * lastY;
            for (int x = 0; x <= lastX; x++, from++, to++) {
                unsigned char terrain = m_mapCopyData->m_terrains[from];
                m_mapCopyData->m_terrains[from] = m_mapCopyData->m_terrains[to];
                m_mapCopyData->m_terrains[to] = terrain;
                unsigned char height = m_mapCopyData->m_heights[from];
                m_mapCopyData->m_heights[from] = m_mapCopyData->m_heights[to];
                m_mapCopyData->m_heights[to] = height;
            }
        }
    }
    return true;
}

// 0x839050
// The scenario editor's Rotate Left (`left`) and Rotate Right: the
// objects' places turned a quarter in the copy and their facings with
// them (kept within 0 to 2 pi), the tiles' terrains and heights copied
// turned into new blocks, the copy's width and height exchanged.
bool RGE_Map::rotateMapCopy(bool left)
{
    MapCopyData *copy = m_mapCopyData;
    if (copy == NULL)
        return false;
    int lastY = copy->m_height - 1;
    int lastX = copy->m_width - 1;
    unsigned char *terrains = copy->m_terrains;
    unsigned char *heights = copy->m_heights;
    m_mapCopyData->m_terrains =
        (unsigned char *)calloc((unsigned int)copy->m_width * (unsigned int)copy->m_height, 1);
    m_mapCopyData->m_heights = (unsigned char *)calloc(
        (unsigned int)m_mapCopyData->m_width * (unsigned int)m_mapCopyData->m_height, 1);
    for (int i = 0; i < m_mapCopyData->m_objectCount; i++) {
        float x = m_mapCopyData->m_objects[i].m_x;
        float y = m_mapCopyData->m_objects[i].m_y;
        if (left) {
            m_mapCopyData->m_objects[i].m_y = (float)m_mapCopyData->m_width - x;
            m_mapCopyData->m_objects[i].m_x = y;
            m_mapCopyData->m_objects[i].m_facing -= 3.1415927f / 2.0f;
            if (m_mapCopyData->m_objects[i].m_facing < 0.0f)
                m_mapCopyData->m_objects[i].m_facing += 3.1415927f * 2.0f;
        } else {
            m_mapCopyData->m_objects[i].m_y = x;
            m_mapCopyData->m_objects[i].m_x = (float)m_mapCopyData->m_height - y;
            m_mapCopyData->m_objects[i].m_facing += 3.1415927f / 2.0f;
            if (m_mapCopyData->m_objects[i].m_facing > 3.1415927f * 2.0f)
                m_mapCopyData->m_objects[i].m_facing -= 3.1415927f * 2.0f;
        }
    }
    int index = 0;
    for (int y = 0; y <= lastY; y++) {
        for (int x = 0; x <= lastX; x++) {
            int to;
            if (left)
                to = m_mapCopyData->m_height * (lastX - x) + y;
            else
                to = m_mapCopyData->m_height * x - y + lastY;
            m_mapCopyData->m_terrains[to] = terrains[index];
            m_mapCopyData->m_heights[to] = heights[index];
            index++;
        }
    }
    int width = m_mapCopyData->m_width;
    m_mapCopyData->m_width = m_mapCopyData->m_height;
    m_mapCopyData->m_height = width;
    free(terrains);
    free(heights);
    return true;
}

// 0x8392e0
// The corners' order tests as `y2 < y1`,
// `x2 < x1` (lever ll); the master type's bound
// `<= 0x1e` (lever am); 0.940 with the last row's cap an `if` (greedy).
// The scenario editor's Copy: the tiles of a frame (its corners in any
// order, clipped to the map) copied with the objects on them (their
// masters, players, places from the frame's corner and, for moving ones,
// facings), the copy before it freed. 0.925 (three attempts): the frees,
// the clipping, the allocations, the loops and the stores follow the
// executable's in order; it reads the corners into registers before the
// frees and orders the clipping's cmovs otherwise (layout only).
// TODO(decomp): the old copy is freed
// without its pointer cleared, so a frame wholly off the map leaves it
// dangling; kept.
bool RGE_Map::copyMapArea(int x1, int y1, int x2, int y2)
{
    if (m_mapCopyData != NULL) {
        if (m_mapCopyData->m_objects != NULL)
            free(m_mapCopyData->m_objects);
        if (m_mapCopyData->m_terrains != NULL)
            free(m_mapCopyData->m_terrains);
        if (m_mapCopyData->m_heights != NULL)
            free(m_mapCopyData->m_heights);
        free(m_mapCopyData);
    }
    int minX = x1;
    if (x2 < x1) {
        minX = x2;
        x2 = x1;
    }
    int minY = y1;
    if (y2 < y1) {
        minY = y2;
        y2 = y1;
    }
    if (minX < 0)
        minX = 0;
    int maxX = x2 < m_width ? x2 : m_width - 1;
    if (minY < 0)
        minY = 0;
    int maxY = y2;
    if (maxY >= m_height)
        maxY = m_height - 1;
    int width = maxX - minX + 1;
    int height = maxY - minY + 1;
    if (width <= 0 || height <= 0)
        return false;
    m_mapCopyData = (MapCopyData *)calloc(1, sizeof(MapCopyData));
    m_mapCopyData->m_width = width;
    m_mapCopyData->m_height = height;
    m_mapCopyData->m_objectCount = 0;
    for (int x = minX; x <= maxX; x++) {
        for (int y = minY; y <= maxY; y++)
            m_mapCopyData->m_objectCount += m_tileRows[y][x].m_objectCount;
    }
    if (m_mapCopyData->m_objectCount > 0)
        m_mapCopyData->m_objects =
            (MapCopyObject *)calloc(m_mapCopyData->m_objectCount, sizeof(MapCopyObject));
    m_mapCopyData->m_terrains = (unsigned char *)calloc(
        (unsigned int)m_mapCopyData->m_width * (unsigned int)m_mapCopyData->m_height, 1);
    m_mapCopyData->m_heights = (unsigned char *)calloc(
        (unsigned int)m_mapCopyData->m_width * (unsigned int)m_mapCopyData->m_height, 1);
    int count = 0;
    for (int x = minX; x <= maxX; x++) {
        for (int y = minY; y <= maxY; y++) {
            if (m_tileRows[y][x].m_objectCount == 0)
                continue;
            for (int i = 0; i < m_tileRows[y][x].m_objectCount; i++) {
                RGE_Static_Object *object = m_tileRows[y][x].m_objectArray[i];
                MapCopyObject *entry = &m_mapCopyData->m_objects[count];
                entry->m_master = object->m_master->m_id;
                m_mapCopyData->m_objects[count].m_player = object->m_owner->m_index;
                m_mapCopyData->m_objects[count].m_x = object->m_x - (float)minX;
                m_mapCopyData->m_objects[count].m_y = object->m_y - (float)minY;
                if (object->m_master->m_masterType > 0x1e)
                    m_mapCopyData->m_objects[count].m_facing = static_cast<RGE_Moving_Object *>(object)->m_facing;
                else
                    m_mapCopyData->m_objects[count].m_facing = 0.0f;
                count++;
            }
        }
    }
    int index = 0;
    for (int y = minY; y <= maxY; y++) {
        for (int x = minX; x <= maxX; x++) {
            m_mapCopyData->m_terrains[index] = m_tileRows[y][x].m_terrain;
            m_mapCopyData->m_heights[index] = m_tileRows[y][x].m_height;
            index++;
        }
    }
    return true;
}

// 0x839690
// Lever ds does not apply: the density's test already
// compiles to the executable's `mov eax, 1000; cmp si, ax`.
// 0.890 with the terrain and the tile as one-element
// arrays (lever ag, arr3 --wide): frame slots of their own.
// The calls, their arguments, the random draws (lines 3593, 3594,
// 3606) and the stores follow the executable's; its two identical ways of
// taking an object off the tile (for no old terrain, and for one that lists
// the object) stay two copies there, where this compiler merges them into
// one, and it keeps its locals in other slots (four attempts).
void RGE_Map::placeTerrainObjects(WorldPlayer *player, BaseWorld *world, short y, short x, short oldTerrain,
                                  int remove, int minId, int maxId)
{
    float placeX = 0.0f;
    float placeY = 0.0f;
    int terrain[1] = {terrainAt(x, y)};
    short typeCount = m_terrainTypes[terrain[0]].m_numObjType;
    int row = y;
    int column = x;
    RGE_Tile *tile[1] = {&m_tileRows[row][column]};
    int count = tile[0]->m_objectCount;
    RGE_Static_Object **objects = tile[0]->m_objectArray;
    if (count != 0) {
        for (int i = 0; i < count; i++) {
            RGE_Static_Object *object = objects[i];
            short id = object->m_master->m_id;
            if (object->m_owner == player && (id < minId || id > maxId)) {
                if (oldTerrain < 0) {
                    if (remove) {
                        deleteObjectAt(tile[0], i);
                        i--;
                        objects = tile[0]->m_objectArray;
                        count--;
                    } else {
                        object->flagForDeletion();
                    }
                } else {
                    short k;
                    for (k = m_terrainTypes[oldTerrain].m_numObjType; k >= 0; k--) {
                        if (m_terrainTypes[oldTerrain].m_objTypes[k] == id)
                            break;
                    }
                    if (k >= 0) {
                        if (remove) {
                            deleteObjectAt(tile[0], i);
                            i--;
                            objects = tile[0]->m_objectArray;
                            count--;
                        } else {
                            objects[i]->flagForDeletion();
                        }
                    }
                }
            }
        }
    }
    for (int j = 0; j < typeCount; j++) {
        short type = m_terrainTypes[terrain[0]].m_objTypes[j];
        if (type == -1)
            continue;
        RGE_Master_Static_Object *master = player->m_masterObjects[type];
        short density = m_terrainTypes[terrain[0]].m_objDensity[j];
        unsigned char placement = m_terrainTypes[terrain[0]].m_objPlacementFlag[j];
        if (master == NULL || density <= 0)
            continue;
        int left = density;
        do {
            switch (placement) {
            case 0:
                placeX = (float)debug_rand(__FILE__, __LINE__) / 32767.0f + (float)column; // :3593
                placeY = (float)debug_rand(__FILE__, __LINE__) / 32767.0f + (float)row; // :3594
                break;
            case 1:
                placeX = (float)column + 0.5f;
                placeY = (float)row + 0.5f;
                break;
            }
            if ((density >= 1000 || debug_rand(__FILE__, __LINE__) * 1000 / 0x7fff < left) && // :3606
                !master->checkPlacement(player, placeX, placeY, NULL, 0, 1, 0, 1, 0, 1, 0, 0))
                master->make_new_obj(player, placeX, placeY, 0.0f);
            density -= 1000;
            left -= 1000;
        } while (density > 0);
    }
}

// 0x839a00
Result RGE_Map::readData(Stream *infile)
{
    Result result;
    m_randomMap = new RGE_RMM_Database_Controller(&result, infile);
    RESULT_CHECK(result);
    return Result("", 0);
}

// 0x839ca0
bool RGE_Map::placeCliffLine(int x1, int y1, int x2, int y2, int unk5, bool remove)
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
    placeCliff(fromX, fromY, unk5, remove);
    for (; steps > 0; steps--) {
        y += stepY;
        x += stepX;
        placeCliff((int)x, (int)y, unk5, remove);
    }
    if (x != x2 || y != y2)
        placeCliff(x2, y2, unk5, remove);
    return true;
}

// 0x839e20
// 0.934 with the first row's floor as a ternary.
// Slot 5: the height of the square of tiles `radius` around a tile (cut to
// the map) set, the tiles' own byte only (nothing else told); true.
// 0.898 (each bound computed first, then cut to the map):
// the bounds, their tests, the loops and the store are the executable's; it
// keeps other values in the frame (registers and scheduling only).
bool RGE_Map::paintHeight(int x, int y, int radius, unsigned char height)
{
    int fromX = x - radius;
    if (fromX < 0)
        fromX = 0;
    int toX = x + radius;
    if (toX >= m_width)
        toX = m_width - 1;
    int toY = y + radius;
    if (toY >= m_height)
        toY = m_height - 1;
    int fromY = y - radius;
    fromY = fromY < 0 ? 0 : fromY;
    for (int j = fromY; j <= toY; j++) {
        for (int i = fromX; i <= toX; i++)
            m_tileRows[j][i].m_height = height;
    }
    return true;
}

// 0x839ec0
// 0.931 (two attempts): the calls, their arguments, the tests and the
// stores match the executable's in order; it keeps the halved width and
// the clipped ends in the arguments' slots (registers and frame only).
// The sides tested value first (`a > b ? b : a` flipped).
bool RGE_Map::paintHeightLine(int x1, int y1, int x2, int y2, int width, unsigned char height)
{
    width >>= 1;
    int fromX = 0 <= x1 ? x1 : 0;
    if (x2 >= m_width)
        x2 = m_width - 1;
    int fromY = 0 <= y1 ? y1 : 0;
    if (y2 >= m_height)
        y2 = m_height - 1;
    double dx = x2 - fromX;
    double dy = y2 - fromY;
    int steps = (int)sqrt(dy * dy + dx * dx);
    double stepX = dx / steps;
    double stepY = dy / steps;
    double x = fromX;
    double y = fromY;
    paintHeight(fromX, fromY, width, height);
    for (; steps > 0; steps--) {
        y += stepY;
        x += stepX;
        paintHeight((int)x, (int)y, width, height);
    }
    if (x != x2 || y != y2)
        paintHeight(x2, y2, width, height);
    int maxY = y2 > fromY ? y2 : fromY;
    int maxX = x2 > fromX ? x2 : fromX;
    int minY = fromY >= y2 ? y2 : fromY;
    int minX = fromX >= x2 ? x2 : fromX;
    smoothElevation(minX - width, minY - width, maxX + width, maxY + width, height);
    return true;
}

// 0x83a080
// 0.966 (each object read from the table at each use,
// lever m): the same reads, stores and their order; the executable scales
// the tile's index in the addresses where this build steps pointers (layout
// only).
bool RGE_Map::pasteMapCopy(int x, int y, int *minX, int *minY, int *maxX, int *maxY)
{
    if (m_mapCopyData == NULL)
        return false;
    x -= m_mapCopyData->m_width >> 1;
    y -= m_mapCopyData->m_height >> 1;
    int right = m_mapCopyData->m_width - 1 + x;
    int bottom = m_mapCopyData->m_height - 1 + y;
    if (x < *minX)
        *minX = x;
    if (y < *minY)
        *minY = y;
    if (right > *maxX)
        *maxX = right;
    if (bottom > *maxY)
        *maxY = bottom;
    int index = 0;
    for (int j = y; j <= bottom; j++) {
        if (j < 0 || j >= m_height) {
            index += m_mapCopyData->m_width;
            continue;
        }
        for (int i = x; i <= right; i++) {
            if (i >= 0 && i < m_width) {
                m_tileRows[j][i].m_terrain = m_mapCopyData->m_terrains[index];
                m_tileRows[j][i].m_height = m_mapCopyData->m_heights[index];
                m_tileRows[j][i].unk_0x21 = 0xff;
            }
            index++;
        }
    }
    for (int j = y; j <= bottom; j++) {
        if (j >= 0 && j < m_height) {
            for (int i = x; i <= right; i++) {
                if (i >= 0 && i < m_height)
                    deleteTileObjects(&m_tileRows[j][i]);
            }
        }
    }
    for (int k = 0; k < m_mapCopyData->m_objectCount; k++) {
        float placeX = m_mapCopyData->m_objects[k].m_x + (float)x;
        if (placeX >= 0.0f && placeX < (float)m_width) {
            float placeY = (float)y + m_mapCopyData->m_objects[k].m_y;
            if (placeY >= 0.0f && placeY < (float)m_height)
                m_world->m_players[m_mapCopyData->m_objects[k].m_player]->placeObject(
                    placeX, placeY, 0.0f, m_mapCopyData->m_objects[k].m_master, 2, m_mapCopyData->m_objects[k].m_facing);
        }
    }
    return true;
}

// 0x83a2f0
// 0.997: each clipped start computed first, then cut
// (`v = x1; if (v < 0) v = 0;`); the calls, arguments, tests and stores
// match the executable's in order.
void RGE_Map::pasteMapCopyLine(int x1, int y1, int x2, int y2)
{
    int minX = x1;
    int minY = y1;
    int maxX = x1;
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
    smoothElevation(minX, minY, maxX, maxY, 4);
}

// 0x83a4c0
// The first row's floor as a ternary,
// the last column's cap as a ternary too (incternary),
// each bound computed first, then cut to the
// map: the bounds, the loops and the calls with their
// arguments follow the executable's; it keeps the map in a frame slot and
// the bounds in other registers and argument slots (registers only).
bool RGE_Map::paintTerrain(int x, int y, int radius, unsigned char terrain)
{
    int fromX = x - radius;
    if (fromX < 0)
        fromX = 0;
    int toX = x + radius;
    if (toX >= m_width)
        toX = m_width - 1;
    int toY = y + radius;
    if (toY >= m_height)
        toY = m_height - 1;
    int fromY = y - radius;
    fromY = fromY < 0 ? 0 : fromY;
    for (int j = fromY; j <= toY; j++) {
        for (int i = fromX; i <= toX; i++)
            setTileTerrain(m_world, i, j, terrain, 0, 0);
    }
    return true;
}

// 0x83a560
// Exact: each clipped start computed first, then cut.
bool RGE_Map::paintTerrainLine(int x1, int y1, int x2, int y2, int width, unsigned char terrain)
{
    width >>= 1;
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
    paintTerrain(fromX, fromY, width, terrain);
    for (; steps > 0; steps--) {
        y += stepY;
        x += stepX;
        paintTerrain((int)x, (int)y, width, terrain);
    }
    if (x != x2 || y != y2)
        paintTerrain(x2, y2, width, terrain);
    return true;
}

// 0x83a6e0
// 0.955 with the one-row choice as `height != 1 ? 0 : ...`
// and the larger corners as `>` tests, each
// before the smaller; frame slots and registers: the tests, the
// allocations, the copies and the calls are the executable's in order; it
// keeps the reach's bytes in the x parameter's slot and the counts in other
// slots.
int RGE_Map::footprintList(int x, int y, int x1, int y1, int x2, int y2)
{
    int right = x1 > x2 ? x1 : x2;
    int left = x1 <= x2 ? x1 : x2;
    int bottom = y1 > y2 ? y1 : y2;
    int top = y1 <= y2 ? y1 : y2;
    if (left >= m_width || top >= m_height || right < 0 || bottom < 0 || (left == right && top == bottom))
        return 0;
    union {
        char m_bytes[4];
        unsigned int m_key;
    } reach;
    reach.m_bytes[0] = (char)(x - left);
    reach.m_bytes[1] = (char)(y - top);
    reach.m_bytes[2] = (char)(right - x);
    reach.m_bytes[3] = (char)(bottom - y);
    unsigned int key = reach.m_key;
    if (m_umvDataListSize > 0) {
        for (int i = 0; i < m_umvDataListUsed;) {
            i++;
            if (m_umvDataGuid[i - 1] == key)
                return i;
        }
    }
    if (m_umvDataListUsed >= m_umvDataListSize || m_umvDataListSize == 0) {
        int size = m_umvDataListSize + 8;
        unsigned int *keys = new unsigned int[size];
        UMV_Offset_Point **lists = new UMV_Offset_Point *[size];
        for (int i = 0; i < size; i++) {
            if (i < m_umvDataListUsed) {
                keys[i] = m_umvDataGuid[i];
                lists[i] = m_umvDataPoints[i];
            } else {
                keys[i] = 0;
                lists[i] = NULL;
            }
        }
        if (m_umvDataGuid != NULL)
            delete[] m_umvDataGuid;
        m_umvDataGuid = keys;
        if (m_umvDataPoints != NULL)
            delete[] m_umvDataPoints;
        m_umvDataPoints = lists;
        m_umvDataListSize = size;
    }
    m_umvDataGuid[m_umvDataListUsed] = key;
    int width = right - left + 1;
    int columns = width == 1;
    if (width == 2)
        columns = 2;
    else if (width > 2)
        columns = (width + 1) >> 1;
    int height = bottom - top + 1;
    int points = height != 1 ? 0 : columns;
    int rows = height == 1;
    if (height == 2)
        rows = 2;
    if (height == 2)
        points = columns * 2;
    if (height > 2) {
        rows = (height + 1) >> 1;
        points = (rows + columns) * 2 - 4;
    }
    m_umvDataPoints[m_umvDataListUsed] = new UMV_Offset_Point[points + 2];
    UMV_Offset_Point *list = m_umvDataPoints[m_umvDataListUsed];
    list[0].m_y = points + 1;
    list[0].m_x = 0;
    addFootprintPoint(list, left - x, top - y);
    addFootprintPoint(list, right - x, top - y);
    addFootprintPoint(list, left - x, bottom - y);
    addFootprintPoint(list, right - x, bottom - y);
    for (int i = 1; i < columns - 1; i++) {
        addFootprintPoint(list, left - x + i * 2, top - y);
        if (rows > 1)
            addFootprintPoint(list, right - x - i * 2, bottom - y);
    }
    for (int i = 1; i < rows - 1; i++) {
        addFootprintPoint(list, left - x, top - y + i * 2);
        if (columns > 1)
            addFootprintPoint(list, right - x, bottom - y - i * 2);
    }
    return ++m_umvDataListUsed;
}

// 0x83aa50
// Exact, with the two stand-in lookups in the
// executable's sense, `n != -1 ? n : terrain` (lever cy).
void RGE_Map::updateBorderFlag(int x, int y)
{
    if (x >= 0 && x < m_width && y >= 0 && y < m_height) {
        bool higher = false;
        RGE_Tile *tile = &m_tileRows[y][x];
        short standIn = m_terrainTypes[tile->m_terrain].m_terrainToDraw;
        unsigned int terrain = standIn != -1 ? standIn : tile->m_terrain;
        int level = m_terrainTypes[terrain].m_drawLevel;
        if (tile->m_objects != NULL)
            releaseTileCache(tile);
        for (int j = y - 1; j <= y + 1 && !higher; j++) {
            for (int i = x - 1; i <= x + 1; i++) {
                if (j >= 0 && i >= 0 && j < m_height && i < m_width) {
                    RGE_Tile *neighbour = &m_tileRows[j][i];
                    short neighbourStandIn = m_terrainTypes[neighbour->m_terrain].m_terrainToDraw;
                    unsigned int neighbourTerrain =
                        neighbourStandIn != -1 ? neighbourStandIn : neighbour->m_terrain;
                    if (neighbour->m_objects != NULL)
                        releaseTileCache(tile);
                    if (neighbourTerrain != terrain) {
                        int neighbourLevel = m_terrainTypes[neighbourTerrain].m_drawLevel;
                        if (neighbourLevel > level) {
                            higher = true;
                            break;
                        }
                        if (neighbourLevel < level)
                            neighbour->unk_0xf |= 1;
                    }
                }
            }
        }
        if (higher)
            tile->unk_0xf |= 1;
        else
            tile->unk_0xf &= 0xfe;
    }
}

// 0xab1e68: a nibble of a covered tile's way to the object's own tile, as
// a step (0 to 7, then -8 to -1).
int g_footprintSteps[16] = {0, 1, 2, 3, 4, 5, 6, 7, -8, -7, -6, -5, -4, -3, -2, -1};

// 0x83ac00
// Exact with the tile's byte kept as it is and the
// ternary in the executable's sense.
unsigned char RGE_Map::heightAt(short x, short y)
{
    unsigned char height = m_tileRows[y][x].m_height;
    return height > 8 ? 0 : height;
}

// 0x83ac30
// 0.916, frame slots: the stores, tests and steps are the executable's; it
// keeps four of the pointers in locals (and reads the four signed bytes
// back from them), where this build reads its parameters' slots.
bool RGE_Map::footprintRect(int x, int y, int *left, int *top, int *right, int *bottom)
{
    *left = x;
    *top = y;
    *right = x;
    *bottom = y;
    int stepX;
    int stepY;
    do {
        if (x < 0 || x >= m_width || y < 0 || y >= m_height)
            return false;
        RGE_Tile *tile = &m_tileRows[y][x];
        unsigned char kind = tile->unk_0xf & 0x60;
        if (kind == 0x40) {
            int entry = tile->unk_0x10;
            if (entry == 0)
                return false;
            unsigned int reach = m_umvDataGuid[entry - 1];
            *left = x - (char)reach;
            *top = y - (char)(reach >> 8);
            *right = (char)(reach >> 16) + x;
            *bottom = (char)(reach >> 24) + y;
            return true;
        }
        if (kind == 0)
            return false;
        if (kind == 0x20) {
            stepX = g_footprintSteps[tile->unk_0x10 & 0xf];
            stepY = g_footprintSteps[tile->unk_0x10 >> 4];
        } else {
            stepX = 0;
            stepY = 0;
        }
        x -= stepX;
        y -= stepY;
    } while (stepX != 0 || stepY != 0);
    return false;
}

// 0x83ad30
bool RGE_Map::footprintOrigin(int x, int y, int *originX, int *originY)
{
    *originX = x;
    *originY = y;
    int stepX;
    int stepY;
    do {
        if (x < 0 || x >= m_width || y < 0 || y >= m_height)
            return false;
        RGE_Tile *tile = &m_tileRows[y][x];
        unsigned char kind = tile->unk_0xf & 0x60;
        if (kind == 0x40 || kind == 0) {
            *originX = x;
            *originY = y;
            return true;
        }
        if (kind == 0x20) {
            stepX = g_footprintSteps[tile->unk_0x10 & 0xf];
            stepY = g_footprintSteps[tile->unk_0x10 >> 4];
        } else {
            stepX = 0;
            stepY = 0;
        }
        x -= stepX;
        y -= stepY;
    } while (stepX != 0 || stepY != 0);
    return false;
}

// 0x83add0
void RGE_Map::mapToScreen(short *screenX, short *screenY, float x, float y, float z, short offsetX, short offsetY)
{
    *screenX = (short)(m_tileHalfWidth * (x + y)) + offsetX;
    *screenY = (short)((y + 1.0f - x - z) * m_tileHalfHeight) - m_tileHalfHeight + offsetY;
}

// 0x83ae40
// Exact with the drawn terrain's test as a ternary into a
// named result.
unsigned char RGE_Map::terrainAt(short x, short y)
{
    unsigned char terrain = m_tileRows[y][x].m_terrain;
    if ((unsigned int)terrain >= (unsigned int)mNumValidTerrainTypes)
        return 0;
    if (!m_terrainTypes[terrain].m_enabled) {
        unsigned char result = m_terrainTypes[terrain].m_terrainToDraw >= 0 ? terrain : 0;
        return result;
    }
    return terrain;
}

// 0x83aeb0 (same 0.99: one register copy the executable keeps in place of
// a saved register)
// The tile's elevation plus what its shape (0 to 16) adds at the place within
// it; 0 without tiles, for another shape, or (unless `clamp`) off the map.
// With `clamp` a place off the map counts as on its edge.
float RGE_Map::getHeight(float x, float y, char clamp)
{
    if (m_tiles == NULL)
        return 0.0f;
    if (!clamp && (x < m_minX || x >= m_widthF || y < m_minY || y >= m_heightF))
        return 0.0f;
    if (x < m_minX)
        x = m_minX;
    else if (x >= m_widthF)
        x = m_widthF - 0.005f;
    if (y < m_minY)
        y = m_minY;
    else if (y >= m_heightF)
        y = m_heightF - 0.005f;
    RGE_Tile *tile = &m_tileRows[(int)y][(int)x];
    float fx = x - (float)(int)x;
    float fy = y - (float)(int)y;
    if (tile == NULL)
        return 0.0f;
    float height;
    switch (tile->m_type) {
    case 0:
        height = 0.0f;
        break;
    case 1:
        if (fx + fy < 1.0f)
            height = fy;
        else
            height = 1.0f - fx;
        break;
    case 2:
        if (fx + fy < 1.0f)
            height = fx;
        else
            height = 1.0f - fy;
        break;
    case 3:
        if (fx > fy)
            height = 1.0f - fx;
        else
            height = 1.0f - fy;
        break;
    case 4:
        if (fx > fy)
            height = fy;
        else
            height = fx;
        break;
    case 5:
        height = 1.0f - fx;
        break;
    case 6:
        height = 1.0f - fy;
        break;
    case 7:
        height = fy;
        break;
    case 8:
        height = fx;
        break;
    case 9:
        height = fx - fy;
        if (height < 0.0f)
            height = -height;
        else
            height = 0.0f;
        break;
    case 10:
        height = fx - fy;
        if (!(height > 0.0f))
            height = 0.0f;
        break;
    case 11:
        height = fx + fy;
        if (height < 1.0f)
            height = 1.0f - height;
        else
            height = 0.0f;
        break;
    case 12:
        height = fx + fy;
        if (height > 1.0f)
            height = height - 1.0f;
        else
            height = 0.0f;
        break;
    case 13:
        if (fx + fy < 1.0f)
            height = 1.0f - fx;
        else
            height = fy;
        break;
    case 14:
        if (fx + fy < 1.0f)
            height = 1.0f - fy;
        else
            height = fx;
        break;
    case 15:
        if (fx > fy)
            height = fx;
        else
            height = fy;
        break;
    case 16:
        if (fx > fy)
            height = 1.0f - fy;
        else
            height = 1.0f - fx;
        break;
    default:
        return 0.0f;
    }
    return (float)tile->m_height + height;
}

// 0x83b130
// 0.985 with the north and west heights as one-element
// arrays (lever ag, arr3 --wide): frame slots of their own.
// Two attempts; the reads, the tests and the results follow the
// executable's in order; it keeps the map's last column and row and the
// row's place in other frame slots and registers (layout only).
// The neighbours are named as on the map's grid (north the row above, east
// the next column); a neighbour off the map counts as level with the tile.
// A side one step higher than the tile gives the shapes 5 to 8 (two sides
// 13 to 16), else a higher corner gives 9 to 12, or 1 to 4 when the two
// sides next to the opposite corner are one step lower; 0 for flat ground.
unsigned char RGE_Map::tileSlope(short x, short y)
{
    if (x >= 0 && x < m_width && y >= 0 && y < m_height) {
        RGE_Tile **row = &m_tileRows[y];
        RGE_Tile *tile = &(*row)[x];
        unsigned short height = tile->m_height;
        unsigned short lower = height - 1;
        unsigned short higher = height + 1;
        unsigned short northEast = y > 0 && x < m_width - 1 ? row[-1][x + 1].m_height : height;
        unsigned short north[1] = {y > 0 ? row[-1][x].m_height : height};
        unsigned short east = x < m_width - 1 ? tile[1].m_height : height;
        unsigned short southWest = x > 0 && y < m_height - 1 ? row[1][x - 1].m_height : height;
        unsigned short west[1] = {x > 0 ? tile[-1].m_height : height};
        unsigned short south = y < m_height - 1 ? row[1][x].m_height : height;
        unsigned short northWest = y > 0 && x > 0 ? row[-1][x - 1].m_height : height;
        unsigned short southEast = y < m_height - 1 && x < m_width - 1 ? row[1][x + 1].m_height : height;
        if (north[0] == higher && east == higher)
            return 14;
        if (west[0] == higher && south == higher)
            return 13;
        if (north[0] == higher && west[0] == higher)
            return 16;
        if (east == higher && south == higher)
            return 15;
        if (north[0] == higher)
            return 6;
        if (east == higher)
            return 8;
        if (west[0] == higher)
            return 5;
        if (south == higher)
            return 7;
        if (northEast == higher) {
            if (west[0] == lower && south == lower)
                return 2;
            return 10;
        }
        if (southWest == higher) {
            if (north[0] == lower && east == lower)
                return 1;
            return 9;
        }
        if (northWest == higher) {
            if (east == lower && south == lower)
                return 3;
            return 11;
        }
        if (southEast == higher) {
            if (north[0] == lower && west[0] == lower)
                return 4;
            return 12;
        }
    }
    return 0;
}

// 0x83b400
// 0.929 with `upper` declared and cleared first
// (scratch declup.py).
// The place of the screen of a point of the map on its ground: the point held
// to the map (just inside its far sides), its tile's corner place moved by
// the point within the tile, raised over a slope by how far up the slope it
// lies (`lift`, and a tile a level up for the slopes drawn from the upper
// corner: `upper`); from the view's corner (g_viewCornerPixelX, g_viewCornerPixelY) when
// asked. Returns true.
// 0.916: the reads, tests, stores and results follow the executable's; it
// converts the tile's height and sizes with cvtsi2ss where this build uses
// cvtdq2ps (layout only). Case 0 stores the lift,
// which keeps the table of slopes from 0 as the executable's (no `dec`).
// lift declared after fy (declup first).
bool RGE_Map::groundToScreen(float x, float y, int *screenX, int *screenY, char fromView)
{
    float upper = 0.0f;
    float fx = 0.0f > x ? 0.0f : x;
    float fy = 0.0f > y ? 0.0f : y;
    if (fx >= m_widthF)
        fx = m_widthF - 0.005f;
    if (fy >= m_heightF)
        fy = m_heightF - 0.005f;
    int column = (int)fx;
    *screenX = 0;
    *screenY = 0;
    fx -= (float)column;
    int row = (int)fy;
    RGE_Tile *tile = &m_tileRows[row][column];
    fy -= (float)row;
    float lift = 0.0f;
    switch (tile->m_type) {
    case 0:
        lift = 0.0f;
        break;
    case 1:
        if (fy + fx < 1.0f)
            lift = fy;
        else
            lift = 1.0f - fx;
        break;
    case 2:
        if (fy + fx < 1.0f)
            lift = fx;
        else
            lift = 1.0f - fy;
        upper = 1.0f;
        break;
    case 3:
        if (fx > fy)
            lift = 1.0f - fx;
        else
            lift = 1.0f - fy;
        break;
    case 4:
        lift = fy < fx ? fy : fx;
        break;
    case 5:
        lift = 1.0f - fx;
        break;
    case 6:
        lift = 1.0f - fy;
        upper = 1.0f;
        break;
    case 7:
        lift = fy;
        break;
    case 8:
        lift = fx;
        upper = 1.0f;
        break;
    case 9:
        if (fx - fy < 0.0f)
            lift = -(fx - fy);
        break;
    case 10:
        lift = fx - fy > lift ? fx - fy : lift;
        upper = 1.0f;
        break;
    case 11:
        if (fy + fx < 1.0f)
            lift = 1.0f - (fy + fx);
        break;
    case 12:
        if (fy + fx > 1.0f)
            lift = fy + fx - 1.0f;
        break;
    case 13:
        if (fy + fx < 1.0f)
            lift = 1.0f - fx;
        else
            lift = fy;
        break;
    case 14:
        if (fy + fx < 1.0f)
            lift = 1.0f - fy;
        else
            lift = fx;
        upper = 1.0f;
        break;
    case 15:
        lift = fx > fy ? fx : fy;
        upper = 1.0f;
        break;
    case 16:
        if (fx > fy)
            lift = 1.0f - fy;
        else
            lift = 1.0f - fx;
        upper = 1.0f;
        break;
    }
    *screenX = (int)((float)m_tileHalfWidth * (fy + fx)) + tile->m_screenX;
    *screenY = (int)((float)m_tileHalfHeight * (upper + 1.0f + fy - fx + (float)tile->m_height - ((float)tile->m_height + lift)))
        + tile->m_screenY;
    if (fromView) {
        *screenX -= g_viewCornerPixelX;
        *screenY -= g_viewCornerPixelY;
    }
    return true;
}

// 0x83b670
RGE_Tile **RGE_Map::getTileRows()
{
    return m_tileRows;
}

// 0x83b680
void RGE_Map::setTileSizes()
{
    m_tileWidth = 64;
    m_tileHeight = 32;
    m_tileHalfHeight = 16;
    m_tileHalfWidth = 32;
    m_elevHeight = 16;
    setTileSize(0, m_tileWidth, m_tileHeight, 0);
    setTileSize(1, m_tileWidth, m_elevHeight, -8);
    setTileSize(2, m_tileWidth, m_tileHeight + m_elevHeight, 8);
    setTileSize(3, m_tileWidth, m_tileHeight, -8);
    setTileSize(4, m_tileWidth, m_tileHeight, -8);
    setTileSize(5, m_tileWidth, m_elevHeight, -8);
    setTileSize(6, m_tileWidth, m_tileHeight + m_elevHeight, 8);
    setTileSize(7, m_tileWidth, m_elevHeight, -8);
    setTileSize(8, m_tileWidth, m_tileHeight + m_elevHeight, 8);
    setTileSize(9, m_tileWidth, m_elevHeight, -8);
    setTileSize(10, m_tileWidth, m_tileHeight + m_elevHeight, 8);
    setTileSize(11, m_tileWidth, m_tileHeight, -8);
    setTileSize(12, m_tileWidth, m_tileHeight, -8);
    setTileSize(13, m_tileWidth, m_elevHeight, -8);
    setTileSize(14, m_tileWidth, m_tileHeight + m_elevHeight, 8);
    setTileSize(15, m_tileWidth, m_tileHeight, 8);
    setTileSize(16, m_tileWidth, m_tileHeight, 8);
    setTileSize(17, m_tileHalfWidth, m_tileHeight, 0);
    setTileSize(18, m_tileHalfWidth, m_tileHeight, 0);
}

// 0x83b8d0
// The footprints' lists freed (with free, as the map frees them
// elsewhere), then their count and room read, the reaches and the lists
// made anew (new[]) for the room and read for the count; each list's first
// point holds its count and its room (the count and one more).
Result RGE_Map::load_umv_data(Stream *infile)
{
    if (m_umvDataListUsed > 0 && m_umvDataPoints != NULL) {
        for (int i = 0; i < m_umvDataListUsed; i++)
            delete[] m_umvDataPoints[i];
    }
    if (m_umvDataPoints != NULL)
        delete[] m_umvDataPoints;
    if (m_umvDataGuid != NULL)
        delete[] m_umvDataGuid;
    m_umvDataPoints = NULL;
    m_umvDataGuid = NULL;
    RESULT_CHECK(infile->Read(&m_umvDataListUsed, 4));
    RESULT_CHECK(infile->Read(&m_umvDataListSize, 4));
    m_umvDataGuid = new unsigned int[(unsigned int)m_umvDataListSize];
    m_umvDataPoints = new UMV_Offset_Point *[(unsigned int)m_umvDataListSize];
    if (m_umvDataListUsed > 0) {
        RESULT_CHECK(infile->Read(m_umvDataGuid, m_umvDataListUsed * 4));
        for (int i = 0; i < m_umvDataListUsed; i++) {
            int count;
            RESULT_CHECK(infile->Read(&count, 4));
            m_umvDataPoints[i] = new UMV_Offset_Point[(unsigned int)(count + 2)];
            UMV_Offset_Point *points = m_umvDataPoints[i];
            points->m_x = count;
            points->m_y = count + 1;
            RESULT_CHECK(infile->Read(points + 1, count * 8));
        }
    }
    return Result("", 0);
}

// 0x83bdd0
void RGE_Map::loadBorderShapes(std::vector<ref_ptr<RefCounted>> *sounds)
{
    char *fileName = NULL;
    for (short i = 15; i >= 0; i--) {
        if (!m_borderTypes[i].m_enabled)
            continue;
        joinText(&fileName, m_borderTypes[i].m_fileName, ".shp");
        m_borderTypes[i].m_shape = TShape::Load(fileName, m_borderTypes[i].m_resourceId, (StoragePoint)0x12);
        if (m_borderTypes[i].m_shape == NULL)
            m_borderTypes[i].m_enabled = 0;
        int sound = (int)m_borderTypes[i].m_sound;
        if (sound >= 0)
            m_borderTypes[i].m_sound = (*sounds)[sound].pointer;
        else
            m_borderTypes[i].m_sound = NULL;
    }
    if (fileName != NULL)
        free(fileName);
}

// 0x83be70
// The Definitive Edition's load_map. A tile's screen place is made again
// from its place and elevation; the fields a saved game does not keep are
// cleared (its objects, the redraw, the particles' count is left).
Result RGE_Map::load_map(Stream *infile, WorldPlayerIndexIncludingGaia players)
{
    int width;
    int height;
    RESULT_CHECK(infile->Read(&width, 4));
    RESULT_CHECK(infile->Read(&height, 4));
    new_map(width, height, players);
    if (m_mapZones != NULL)
        delete m_mapZones;
    Result zones;
    m_mapZones = new RGE_Zone_Map_List(&zones, infile, this);
    if (!zones)
        return zones;
    RESULT_CHECK(infile->Read(&m_mapVisibleFlag, 1));
    RESULT_CHECK(infile->Read(&m_fogFlag, 1));
    if (g_readVersion >= 7.0f) {
        for (int y = 0; y < m_height; y++) {
            RGE_Tile *tile = m_tileRows[y];
            for (int x = 0; x < m_width; x++) {
                if (g_readVersion < 10.8f) {
                    RESULT_CHECK(infile->Read(&tile->m_screenX, 2));
                    RESULT_CHECK(infile->Read(&tile->m_screenY, 2));
                    RESULT_CHECK(infile->Read(&tile->m_type, 1));
                }
                RESULT_CHECK(infile->Read(&tile->m_terrain, 1));
                RESULT_CHECK(infile->Read(&tile->m_height, 1));
                tile->m_screenX = m_tileHalfWidth * (x + y);
                tile->m_screenY = m_tileHalfHeight * (y - x) - m_elevHeight * tile->m_height;
                unsigned char ignored;
                if (g_readVersion < 10.65f) {
                    RESULT_CHECK(infile->Read(&ignored, 1));
                    RESULT_CHECK(infile->Read(&ignored, 1));
                }
                if (g_readVersion >= 10.69f && g_readVersion < 10.8f) {
                    RESULT_CHECK(infile->Read(&ignored, 1));
                    tile->unk_0xf = ignored & 1;
                } else {
                    tile->unk_0xf = 0;
                }
                tile->m_lastDrawnSeen = 0;
                tile->m_lastDrawnEdge = -1;
                tile->m_seen = 0;
                tile->m_redrawFlags = 0;
                tile->unk_0x10 = 0;
                tile->m_objectCount = 0;
                tile->m_lastDrawnBlend = -1;
                tile->m_isDeletingObjects = false;
                tile->m_objects = NULL;
                tile->m_objectArray = NULL;
                tile->unk_0x21 = 0xff;
                tile++;
            }
        }
    } else {
        RESULT_CHECK(infile->Read(m_tiles, m_width * m_height * 0x24));
        for (int y = 0; y < m_height; y++) {
            for (int x = 0; x < m_width; x++) {
                m_tileRows[y][x].m_objectCount = 0;
                m_tileRows[y][x].m_objectArray = NULL;
            }
        }
    }
    if (g_readVersion >= 9.09f)
        RESULT_CHECK(load_umv_data(infile));
    RESULT_CHECK(m_unifiedVisMap->load(infile));
    if (g_readVersion >= 10.8f) {
        setElevation(0, 0, m_width - 1, m_height - 1, 0, 0, 0);
        setTerrainRect(NULL, m_world, 0, 0, m_width - 1, m_height - 1, 0, 0, 0);
    }
    return Result("", 0);
}

// 0x83c7f0
Result RGE_Map::readTextData(const char *mapsFile, const char *landsFile, const char *terrainsFile,
                             const char *objectsFile)
{
    m_randomMap = new RGE_RMM_Database_Controller(landsFile, terrainsFile, objectsFile, mapsFile);
    return Result("", 0);
}

// 0x83c8d0
void RGE_Map::resolveTerrainSounds(std::vector<ref_ptr<RefCounted>> *sounds)
{
    for (short i = (short)(mNumValidTerrainTypes - 1); i >= 0; i--) {
        if (!m_terrainTypes[i].m_enabled)
            continue;
        int sound = (int)m_terrainTypes[i].m_sound;
        if (sound >= 0)
            m_terrainTypes[i].m_sound = (*sounds)[sound].pointer;
        else
            m_terrainTypes[i].m_sound = NULL;
    }
}

// 0x83c930
void RGE_Map::generateDatabaseMap(BaseWorld *world, int width, int height, unsigned char mapType, int unk5)
{
    int making = m_world->m_gameState;
    m_world->m_gameState = 3;
    int seed = g_game->getRandomSeedMap();
    if (seed == -1)
        seed = debug_rand(__FILE__, __LINE__); // :2817
    g_game->saveRandomSeedMap(seed);
    FUN_0044a090(g_debuggingLog, "Random Map Seed = %d", seed);
    if (width < 0)
        width = m_width;
    if (height < 0)
        height = m_height;
    debug_srand(__FILE__, __LINE__, seed); // :2829
    newFilledMap(NULL, world, 0, width, height, WorldPlayerIndexIncludingGaia(0));
    debug_srand(__FILE__, __LINE__, seed); // :2832
    RGE_RMM_Database_Controller *database = static_cast<RGE_RMM_Database_Controller *>(m_randomMap);
    database->setupMap(this, world, mapType, unk5, 1);
    debug_srand(__FILE__, __LINE__, seed); // :2836
    m_randomMap->generate();
    database = static_cast<RGE_RMM_Database_Controller *>(m_randomMap);
    database->clearMap();
    FUN_0044a090(g_debuggingLog, "After Random Map Generation random number is %d",
                 debug_rand(__FILE__, __LINE__)); // :2841
    m_world->m_gameState = making;
}

// 0x83cad0
// 0.936: the executable lets go of +0x5ae8 through its deleting destructor
// (0x835190, one call), which this build expands, and keeps the width and the
// height in stack slots; the calls, the stores and their order match.
void RGE_Map::new_map(int width, int height, WorldPlayerIndexIncludingGaia players)
{
    if (width <= 0 || height <= 0)
        return;
    if (m_tiles != NULL) {
        if (m_world != NULL) {
            int count = m_world->m_players.size();
            for (int i = 0; i < count; i++) {
                if (!m_world->m_players.empty() && m_world->m_players[i] != nullptr) {
                    m_world->m_players[i]->m_objects->deleteAll();
                    m_world->m_players[i]->m_sleepingObjects->deleteAll();
                    m_world->m_players[i]->m_dopplegangerObjects->deleteAll();
                }
            }
        }
        destroyTileCache();
        for (int y = 0; y < m_height; y++) {
            for (int x = 0; x < m_width; x++) {
                RGE_Tile *tile = &m_tileRows[y][x];
                if (tile->m_objects != NULL) {
                    delete tile->m_objects;
                    tile->m_objects = NULL;
                }
            }
        }
        free(m_tiles);
        destroyObjectListPools();
    }
    if (m_searchMap != NULL)
        free(m_searchMap);
    if (m_tileRows != NULL)
        free(m_tileRows);
    if (m_searchMapRows != NULL)
        free(m_searchMapRows);
    m_width = width;
    m_pixelWidth = m_tileWidth * width;
    m_height = height;
    m_minX = 0;
    m_minY = 0;
    m_pixelHeight = m_tileHeight * height;
    m_widthF = (float)width;
    m_heightF = (float)height;
    m_widthPlusOne = (float)width + 1.0f;
    m_heightPlusOne = (float)height + 1.0f;
    m_tiles = (RGE_Tile *)calloc(width * height, sizeof(RGE_Tile));
    m_searchMap = (unsigned char *)calloc(m_width * m_height, 1);
    m_tileRows = (RGE_Tile **)calloc(m_height + 1, sizeof(RGE_Tile *));
    m_searchMapRows = (unsigned char **)calloc(m_height + 1, sizeof(unsigned char *));
    for (int y = 0; y < m_height; y++) {
        m_tileRows[y] = &m_tiles[m_width * y];
        m_searchMapRows[y] = &m_searchMap[m_width * y];
    }
    m_tileRows[m_height] = m_tiles;
    m_searchMapRows[m_height] = m_searchMap;
    for (int y = 0; y < m_height; y++) {
        for (int x = 0; x < m_width; x++) {
            m_tileRows[y][x].m_height = 0;
            m_tileRows[y][x].unk_0x21 = 0xff;
        }
    }
    set_tile_screen_positions(0, 0, m_width - 1, m_height - 1);
    delete m_mapZones;
    m_mapZones = new RGE_Zone_Map_List(this);
    delete m_unifiedVisMap;
    m_unifiedVisMap = new UnifiedVisibleMap(width, height);
    delete m_unitManager;
    m_unitManager = new UnitManager(players.m_value, 0x40);
    delete m_obstructions;
    m_obstructions = g_obstructionManager = new RGE_Obstruction_Manager();
    m_obstructions->setUp(m_world);
    createObjectListPools();
}

// 0x83cfc0
// 0.949, frame slots only: the calls, their arguments, the random draws
// (lines 3806, 3807, 3820, 3833, 3834), the tests and their order are the
// executable's; it gives the object and the places other slots.
// 0.958 with the placements tested `!= 0` first (ifflip).
// The world and the master (the last one setTileTerrain's 0x838be0 looked
// at) are not used.
void RGE_Map::addTerrainObjects(WorldPlayer *player, BaseWorld *world, short y, short x, short master, int mode)
{
    int terrain = terrainAt(x, y);
    int typeCount = m_terrainTypes[terrain].m_numObjType;
    for (int j = 0; j < typeCount; j++) {
        int type = m_terrainTypes[terrain].m_objTypes[j];
        if (type == -1)
            continue;
        RGE_Master_Static_Object *object = player->m_masterObjects[type];
        short density = m_terrainTypes[terrain].m_objDensity[j];
        char placement = m_terrainTypes[terrain].m_objPlacementFlag[j];
        if (object == NULL)
            continue;
        if (mode == 0) {
            // As many as the density says (a thousandth of one for each
            // part of a thousand), each at a place of the tile.
            if (density > 0) {
                int left = density;
                do {
                    float offsetX;
                    float offsetY;
                    if (placement != 0) {
                        offsetX = 0.5f;
                        offsetY = 0.5f;
                    } else {
                        offsetX = (float)debug_rand(__FILE__, __LINE__) / 32767.0f; // :3806
                        offsetY = (float)debug_rand(__FILE__, __LINE__) / 32767.0f; // :3807
                    }
                    float placeX = offsetX + (float)x;
                    float placeY = (float)y + offsetY;
                    if ((density >= 1000 || debug_rand(__FILE__, __LINE__) * 1000 / 0x7fff < left) && // :3820
                        !object->checkPlacement(player, placeX, placeY, NULL, 0, 1, 0, 1, 0, 1, 0, 0))
                        object->make_new_obj(player, placeX, placeY, 0.0f);
                    left -= 1000;
                    density -= 1000;
                } while (density > 0);
            }
        } else if (mode == 1) {
            // One object, of the first kind that can stand there.
            float placeX;
            float placeY;
            if (placement != 0) {
                placeX = (float)x + 0.5f;
                placeY = (float)y + 0.5f;
            } else {
                placeX = (float)debug_rand(__FILE__, __LINE__) / 32767.0f + (float)x; // :3833
                placeY = (float)debug_rand(__FILE__, __LINE__) / 32767.0f + (float)y; // :3834
            }
            if (!object->checkPlacement(player, placeX, placeY, NULL, 0, 1, 0, 1, 0, 1, 0, 0)) {
                object->make_new_obj(player, placeX, placeY, 0.0f);
                return;
            }
        }
    }
}

// 0x83d2f0
// 0.918: the tests, their order and the stores are the executable's; it
// compares the height (sign-extended) with the highest unsigned, keeps the
// grown rectangle in other slots and works out the lowered height's
// comparisons from the short again each time (all the same for heights of
// a byte).
// The neighbours are reached through the map's width cut to a short, as in
// smoothElevation.
bool RGE_Map::limitElevationSteps(int x1, int y1, int x2, int y2, unsigned char maxHeight)
{
    bool changed = false;
    short below = (short)m_width;
    short aboveLeft = ~below;
    short above = -below;
    short aboveRight = 1 - below;
    x1 = x1 > 0 ? x1 - 1 : x1;
    x2 = x2 < m_width - 1 ? x2 + 1 : x2;
    y2 = y2 < m_height - 1 ? y2 + 1 : y2;
    y1 = y1 > 0 ? y1 - 1 : y1;
    for (int y = y1; y <= y2; y++) {
        RGE_Tile *tile = &m_tileRows[y][x1];
        for (int x = x1; x <= x2; x++) {
            short height = tile->m_height;
            bool steep = false;
            if (height < maxHeight) {
                // A neighbour two or more higher.
                unsigned short raised = height + 1;
                if (y > 0 && tile[above].m_height > raised)
                    steep = true;
                if (y < m_height - 1 && tile[below].m_height > raised)
                    steep = true;
                if (x > 0 && tile[-1].m_height > raised)
                    steep = true;
                if (x < m_width - 1 && tile[1].m_height > raised)
                    steep = true;
                if (y > 0) {
                    if (x > 0 && tile[aboveLeft].m_height > raised)
                        steep = true;
                    if (x < m_width - 1 && tile[aboveRight].m_height > raised)
                        steep = true;
                }
                if (y < m_height - 1) {
                    if (x > 0 && tile[below - 1].m_height > raised)
                        steep = true;
                    if (x < m_width - 1 && tile[below + 1].m_height > raised)
                        steep = true;
                }
                if (steep) {
                    tile->m_height = (unsigned char)raised;
                    changed = true;
                }
            } else if (height > maxHeight) {
                // A neighbour two or more lower.
                unsigned short lowered = height - 1;
                if (y > 0 && tile[above].m_height < height - 1)
                    steep = true;
                if (y < m_height - 1 && tile[below].m_height < height - 1)
                    steep = true;
                if (x > 0 && tile[-1].m_height < height - 1)
                    steep = true;
                if (x < m_width - 1 && tile[1].m_height < height - 1)
                    steep = true;
                if (y > 0) {
                    if (x > 0 && tile[aboveLeft].m_height < height - 1)
                        steep = true;
                    if (x < m_width - 1 && tile[aboveRight].m_height < height - 1)
                        steep = true;
                }
                if (y < m_height - 1) {
                    if (x > 0 && tile[below - 1].m_height < height - 1)
                        steep = true;
                    if (x < m_width - 1 && tile[below + 1].m_height < height - 1)
                        steep = true;
                }
                if (steep) {
                    tile->m_height = (unsigned char)lowered;
                    changed = true;
                }
            }
            tile++;
        }
    }
    return changed;
}

// 0x83d660
// 0.930, frame slots: the tests, their order, the stores and the loops are
// the executable's; it keeps the rectangle and the offsets in other slots
// and its frame is 4 bytes smaller (the flags are shorts and the change
// flag a whole word there, as here).
// The neighbours are reached through the map's width cut to a short, as in
// smoothElevation.
void RGE_Map::fillElevationTroughs(int x1, int y1, int x2, int y2, unsigned char maxHeight)
{
    short below = (short)m_width;
    short aboveLeft = ~below;
    short above = -below;
    short aboveRight = 1 - below;
    int changed;
    do {
        changed = 0;
        x1 = x1 > 0 ? x1 - 1 : x1;
        y1 = y1 > 0 ? y1 - 1 : y1;
        x2 = x2 < m_width - 1 ? x2 + 1 : x2;
        y2 = y2 < m_height - 1 ? y2 + 1 : y2;
        for (int y = y1; y <= y2; y++) {
            RGE_Tile *tile = &m_tileRows[y][x1];
            for (int x = x1; x <= x2; x++) {
                unsigned char height = tile->m_height;
                // Which neighbours are higher.
                short upLeft = 0;
                short up = 0;
                short upRight = 0;
                short right = 0;
                short downRight = 0;
                short down = 0;
                short downLeft = 0;
                short left = 0;
                if (y > 0 && tile[above].m_height > height)
                    up = 1;
                if (y < m_height - 1 && tile[below].m_height > height)
                    down = 1;
                if (x > 0 && tile[-1].m_height > height)
                    left = 1;
                if (x < m_width - 1 && tile[1].m_height > height)
                    right = 1;
                if (y > 0) {
                    if (x > 0 && tile[aboveLeft].m_height > height)
                        upLeft = 1;
                    if (x < m_width - 1 && tile[aboveRight].m_height > height)
                        upRight = 1;
                }
                if (y < m_height - 1) {
                    if (x > 0 && tile[below - 1].m_height > height)
                        downLeft = 1;
                    if (x < m_width - 1 && tile[below + 1].m_height > height)
                        downRight = 1;
                }
                // Higher on two opposite sides.
                bool between = false;
                if (up && down)
                    between = true;
                if ((right && left) || between) {
                    if (height >= maxHeight) {
                        if (upLeft)
                            tile[aboveLeft].m_height = height;
                        if (up)
                            tile[above].m_height = height;
                        if (upRight)
                            tile[aboveRight].m_height = height;
                        if (right)
                            tile[1].m_height = height;
                        if (downRight)
                            tile[below + 1].m_height = height;
                        if (down)
                            tile[below].m_height = height;
                        if (downLeft)
                            tile[below - 1].m_height = height;
                        if (left)
                            tile[-1].m_height = height;
                    } else {
                        tile->m_height = height + 1;
                    }
                    changed = 1;
                }
                tile++;
            }
        }
    } while (changed);
}

// 0x83d940
// Exact: each bound tested `v < bound ? v : bound`
// written as the value cut after it is taken.
void RGE_Map::requestRedraw(int x1, int y1, int x2, int y2, unsigned char flags)
{
    if (x1 > x2) {
        int swap = x1;
        x1 = x2;
        x2 = swap;
    }
    if (y1 > y2) {
        int swap = y1;
        y1 = y2;
        y2 = swap;
    }
    if (x2 >= 0 && y2 >= 0 && x1 < m_width && y1 < m_height) {
        int left = x1;
        if (left < 0)
            left = 0;
        int right = x2;
        if (right >= m_width)
            right = m_width - 1;
        int bottom = y2;
        if (bottom >= m_height)
            bottom = m_height - 1;
        int top = y1;
        if (top < 0)
            top = 0;
        for (int y = top; y <= bottom; y++) {
            RGE_Tile *tile = &m_tileRows[y][left];
            for (int x = left; x <= right; x++) {
                tile->m_lastDrawnSeen = 0xcc;
                tile->m_redrawFlags = flags;
                tile++;
            }
        }
    }
}

// 0x83da00
// A check written success-if, failure-else
// (RESULT_CHECK_ELSE, tools/greedy/elsegreedy.py): 0.982.
// The outlines of the buildings' footprints (the Definitive Edition's
// UMV_Data): their count and room, the reaches of each from its tile, then
// each outline's list: its count (the first point's x), then its points
// after the first.
Result RGE_Map::save_umv_data(Stream *outfile)
{
    RESULT_CHECK_ELSE(outfile->Write(&m_umvDataListUsed, 4));
    RESULT_CHECK(outfile->Write(&m_umvDataListSize, 4));
    if (m_umvDataListUsed > 0) {
        RESULT_CHECK(outfile->Write(m_umvDataGuid, m_umvDataListUsed * 4));
        for (int i = 0; i < m_umvDataListUsed; i++) {
            UMV_Offset_Point *points = m_umvDataPoints[i];
            int count = points->m_x;
            RESULT_CHECK(outfile->Write(&count, 4));
            RESULT_CHECK(outfile->Write(points + 1, count * 8));
        }
    }
    return Result("", 0);
}

// 0x83dd00
// The map's part of a saved game (the Definitive Edition's save_map): its
// size, its zone maps, the two flags, each tile's terrain and elevation
// (before version 7 the tiles whole), the footprints and what the players
// see.
Result RGE_Map::save_map(Stream *outfile)
{
    RESULT_CHECK(outfile->Write(&m_width, 4));
    RESULT_CHECK(outfile->Write(&m_height, 4));
    RESULT_CHECK(m_mapZones->save(outfile));
    RESULT_CHECK(outfile->Write(&m_mapVisibleFlag, 1));
    RESULT_CHECK(outfile->Write(&m_fogFlag, 1));
    if (g_readVersion >= 7.0f) {
        for (int y = 0; y < m_height; y++) {
            for (int x = 0; x < m_width; x++) {
                RGE_Tile *tile = &m_tileRows[y][x];
                RESULT_CHECK(outfile->Write(&tile->m_terrain, 1));
                RESULT_CHECK(outfile->Write(&tile->m_height, 1));
            }
        }
    } else {
        RESULT_CHECK(outfile->Write(m_tiles, m_width * m_height * 0x24));
    }
    RESULT_CHECK(save_umv_data(outfile));
    RESULT_CHECK(m_unifiedVisMap->save(outfile));
    return Result("", 0);
}

// 0x83e190
// A check written success-if, failure-else
// (RESULT_CHECK_ELSE, tools/greedy/elsegreedy.py): 0.955.
// The terrain's read goes through its conversion's
// instance, 0x834650: the reads, tests and order follow the executable's; the executable
// calls Result's destructor (0x42bab0) for the fifth read's result on both
// its ways, which this build expands (the compiler's inlining budget, the
// Result question of rgesound.cpp's note), and reads the terrain count as
// an unsigned short made a short and compares it unsigned (two forms tried:
// the compiler folds the casts into one sign extension).
Result RGE_Map::scenario_load(Stream *infile, WorldPlayer *unused, WorldPlayerIndexIncludingGaia numPlayers)
{
    int width;
    int height;
    RESULT_CHECK_ELSE(infile->Read(&width, 4));
    RESULT_CHECK(infile->Read(&height, 4));
    new_map(width, height, numPlayers);
    for (short y = 0; y < m_height; y++) {
        for (short x = 0; x < m_height; x++) {
            unsigned char terrainType;
            RESULT_CHECK(ReadWithTypeConversion<unsigned char>("", 0, "&terrainType", infile, &terrainType));
            int terrainCount = (short)m_world->m_terrainCount;
            if ((unsigned int)terrainCount <= terrainType)
                return Result(0, "", 0, "Tile [%d][%d] has invalid terrain type: %d (this world has %d valid terrains)",
                              (int)x, (int)y, terrainType, terrainCount);
            unsigned char height_;
            unsigned char unused_;
            RESULT_CHECK(infile->Read(&height_, 1));
            RESULT_CHECK(infile->Read(&unused_, 1));
            m_tileRows[y][x].m_terrain = terrainType;
            m_tileRows[y][x].m_height = height_;
            m_tileRows[y][x].unk_0x21 = 0xff;
        }
    }
    setElevation(0, 0, (short)m_width - 1, (short)m_height - 1, 0, 0, 0);
    setTerrainRect(NULL, NULL, 0, 0, (short)m_width - 1, (short)m_height - 1, 0, 0, 0);
    return Result("", 0);
}

// 0x83e6b0
// Exact with the tile read as m_tileRows[y][x] at
// both uses instead of through a pointer local.
Result RGE_Map::scenario_save(Stream *outfile)
{
    RESULT_CHECK(outfile->Write(&m_width, 4));
    RESULT_CHECK(outfile->Write(&m_height, 4));
    for (short y = 0; y < m_height; y++) {
        for (short x = 0; x < m_height; x++) {
            unsigned char terrainType = m_tileRows[y][x].m_terrain;
            unsigned char height = m_tileRows[y][x].m_height;
            unsigned char unused = 0;
            RESULT_CHECK(outfile->Write(&terrainType, 1));
            RESULT_CHECK(outfile->Write(&height, 1));
            RESULT_CHECK(outfile->Write(&unused, 1));
        }
    }
    return Result("", 0);
}

// 0x83eb40
// The viewed player is looked up first and only tested afterwards.
void RGE_Map::setElevation(short x1, short y1, short x2, short y2, unsigned char height, short delta, char apply)
{
    WorldPlayer *viewed = NULL;
    if (m_world->m_players.size() != 0) {
        if (g_nullWorldPlayerIndex.m_value == (unsigned int)m_world->m_localPlayerIndex)
            viewed = NULL;
        else
            viewed = m_world->m_players[m_world->m_localPlayerIndex].get();
    }
    if (!Clip(&x1, &y1, &x2, &y2, 0, 0, m_width - 1, m_height - 1))
        return;
    if (apply) {
        if (delta == 0) {
            unsigned char level = 8;
            if (height < 9)
                level = height;
            for (short y = y1; y <= y2; y++) {
                for (short x = x1; x <= x2; x++) {
                    RGE_Tile *tile = &m_tileRows[y][x];
                    if (tile->m_objects != NULL)
                        releaseTileCache(tile);
                    tile->m_height = level;
                }
            }
        } else {
            for (short y = y1; y <= y2; y++) {
                for (short x = x1; x <= x2; x++) {
                    RGE_Tile *tile = &m_tileRows[y][x];
                    if (tile->m_objects != NULL)
                        releaseTileCache(tile);
                    int raised = tile->m_height + delta;
                    int level = raised;
                    if (level < 0)
                        level = 0;
                    if (raised > 8)
                        level = 8;
                    tile->m_height = (unsigned char)level;
                }
            }
        }
    }
    // The slopes of the rectangle and of a tile round it made again, and
    // the objects on them put where they stand.
    if (y1 > 0)
        y1--;
    if (y2 < m_height - 1)
        y2++;
    if (x1 > 0)
        x1--;
    if (x2 < m_width - 1)
        x2++;
    for (short y = y1; y <= y2; y++) {
        for (short x = x1; x <= x2; x++) {
            RGE_Tile *tile = &m_tileRows[y][x];
            if (tile->m_objects != NULL)
                releaseTileCache(tile);
            tile->m_type = tileSlope(x, y);
            for (int i = 0; i < tile->m_objectCount; i++) {
                RGE_Static_Object *object = tile->m_objectArray[i];
                object->new_location(object->m_x, object->m_y, 0.0f);
            }
            if (m_world->m_gameState != 3 && viewed != NULL)
                m_world->m_players[1]->m_mapChangedTiles.add(x, y);
        }
    }
    set_tile_screen_positions(x1, y1, x2, y2);
    requestRedraw(x1, y1, x2, y2, 0);
}

// 0xab1ea8: a step of -8 to 7 (by its index from -8) as a nibble of a
// covered tile's way (g_footprintSteps's inverse).
unsigned char g_footprintNibbles[16] = {8, 9, 10, 11, 12, 13, 14, 15, 0, 1, 2, 3, 4, 5, 6, 7};

// 0x83ee70
// 0.857 with the left's floor an `if` (0.832 as `left < 0 ? 0 : left`);
// 0.861 with the step's floor tested
// `dx >= -8` first (ifflip).
// `m_width > right` in the executable's order;
// frame slots and scheduling (two attempts): the tests, the steps,
// the call and the stores are the executable's in order; it keeps the
// clipped corners in other slots (the right one in its parameter's) and
// reads the map's size again for each test.
bool RGE_Map::markFootprint(int x, int y, int x1, int y1, int x2, int y2)
{
    if (x1 == x2 && y1 == y2)
        return true;
    int right = x1 <= x2 ? x2 : x1;
    int left = x1 <= x2 ? x1 : x2;
    int bottom = y1 <= y2 ? y2 : y1;
    int top = y1 <= y2 ? y1 : y2;
    if (x < left || x > right || y < top || y > bottom || left >= m_width || top >= m_height || right < 0 ||
        bottom < 0)
        return false;
    if (left < 0)
        left = 0;
    top = top >= 0 ? top : 0;
    right = m_width > right ? right : m_width - 1;
    bottom = bottom < m_height ? bottom : m_height - 1;
    for (int row = top; row <= bottom; row++) {
        RGE_Tile *tile = &m_tileRows[row][left];
        int dy = row - y;
        int stepY;
        if (dy < -8) {
            stepY = -8;
        } else {
            stepY = dy;
            if (dy > 7)
                stepY = 7;
        }
        unsigned char high = g_footprintNibbles[stepY + 8] << 4;
        for (int column = left; column <= right; column++) {
            int dx = column - x;
            int stepX;
            if (dx >= -8) {
                stepX = dx;
                if (dx > 7)
                    stepX = 7;
            } else {
                stepX = -8;
            }
            unsigned char way = g_footprintNibbles[stepX + 8];
            if (row == y && column == x) {
                way = (unsigned char)footprintList(x, y, left, top, right, bottom);
                tile->unk_0xf = (tile->unk_0xf & 0xdf) | 0x40;
            } else {
                way |= high;
                tile->unk_0xf = (tile->unk_0xf & 0xbf) | 0x20;
            }
            tile->unk_0x10 = way;
            tile++;
        }
    }
    return true;
}

// 0x83f050
void RGE_Map::set_map_fog(unsigned char flag)
{
    m_fogFlag = flag;
}

// 0x83f060
void RGE_Map::set_tile_screen_positions(int left, int top, int right, int bottom)
{
    if (left < 0)
        left = 0;
    else if (left > m_width - 1)
        left = m_width - 1;
    if (top < 0)
        top = 0;
    else if (top > m_height - 1)
        top = m_height - 1;
    if (right < 0)
        right = 0;
    else if (right > m_width - 1)
        right = m_width - 1;
    if (bottom < 0)
        bottom = 0;
    else if (bottom > m_height - 1)
        bottom = m_height - 1;
    for (int y = top; y <= bottom; y++) {
        RGE_Tile *tile = &m_tileRows[y][left];
        int difference = y - left;
        for (int x = left; x <= right; x++) {
            tile->m_screenX = (x + y) * m_tileHalfWidth;
            tile->m_screenY = m_tileHalfHeight * difference - tile->m_height * m_elevHeight;
            switch (tile->m_type) {
            case 2:
            case 6:
            case 8:
            case 10:
            case 14:
            case 15:
            case 16:
                tile->m_screenY -= m_elevHeight;
                break;
            }
            tile++;
            difference--;
        }
    }
}

// 0x83f1a0
void RGE_Map::set_map_visible(unsigned char flag)
{
    m_mapVisibleFlag = flag;
}

// 0x83f1b0
void RGE_Map::setTileTerrain(BaseWorld *world, short x, short y, unsigned char terrain, int minId, int maxId)
{
    WorldPlayer *gaia = world->m_players[0].get();
    RGE_Tile *tile = &m_tileRows[y][x];
    short oldTerrain = tile->m_terrain;
    if (oldTerrain != terrain) {
        tile->m_terrain = terrain;
        tile->unk_0x21 = 0xff;
        if (tile->m_objects != NULL)
            releaseTileCache(tile);
        if (gaia != NULL) {
            requestRedraw(x, y, x, y, 0);
            if (world->m_gameState != 3)
                world->m_players[1]->m_mapChangedTiles.add(x, y);
            short master = evictTileObjects(world, y, x, oldTerrain, 1, minId, maxId);
            addTerrainObjects(gaia, world, y, x, master, 0);
        }
    }
    updateBorderFlag(x, y);
}

// 0x83f280
// 0.927: the tests, the calls and their order follow the executable's; it
// keeps the first corner's x in a local of its own and the loops' counters in
// other registers.
void RGE_Map::setTerrainRect(WorldPlayer *player, BaseWorld *world, short x1, short y1, short x2, short y2,
                           unsigned char terrain, char setTerrain, int unk)
{
    if (terrain >= (unsigned int)mNumValidTerrainTypes)
        return;
    if (!m_terrainTypes[terrain].m_enabled) {
        short standIn = m_terrainTypes[terrain].m_terrainToDraw;
        if (standIn <= -1 || m_terrainTypes[standIn].m_enabled != 1)
            return;
    }
    Clip(&x1, &y1, &x2, &y2, 0, 0, m_width - 1, m_height - 1);
    if (setTerrain || player != NULL) {
        for (short y = y1; y <= y2; y++) {
            RGE_Tile *tile = &m_tileRows[y][x1];
            for (short x = x1; x <= x2; x++) {
                unsigned char old = tile->m_terrain;
                if (old != terrain && setTerrain) {
                    tile->m_terrain = terrain;
                    tile->unk_0x21 = 0xff;
                }
                if (player != NULL)
                    placeTerrainObjects(player, world, y, x, old, unk, -1, -1);
                tile++;
            }
        }
    }
    if (y1 > 0)
        y1--;
    if (y2 < m_height - 1)
        y2++;
    if (x1 > 0)
        x1--;
    if (x2 < m_width - 1)
        x2++;
    for (short y = y1; y <= y2; y++) {
        for (short x = x1; x <= x2; x++) {
            RGE_Tile *tile = &m_tileRows[y][x];
            if (tile->m_objects != NULL)
                releaseTileCache(tile);
            updateBorderFlag(x, y);
        }
    }
    requestRedraw(x1, y1, x2, y2, 0);
}

// 0x83f4d0
void RGE_Map::setTileSize(unsigned char type, short width, short height, short deltaY)
{
    m_tileSizes[type].m_width = width;
    m_tileSizes[type].m_height = height;
    m_tileSizes[type].m_deltaY = deltaY;
}

// 0x83f500
int RGE_Map::tileTerrain(int x, int y)
{
    return m_tileRows[y][x].m_terrain;
}

// 0x83f520
// The point's place in the tile's diamond, in parts of a tile's width
// (fx) and height (fy), lifted by the slope's height there (by the tile's
// shape), then turned into the map's axes: y = (2fy - 1 + 2fx + lift) / 2,
// x = 2fx - y. TODO(decomp): the slopes 3, 4, 15 and 16 compare the
// point's row in pixels (dy, not fy) with a part of the width; kept.
// 1.000: case 0 written out with its store
// (lever bg) and slope 11's test in the executable's sense (lever be: a NaN
// fx lifts, as there).
void RGE_Map::screenToTilePoint(short dx, short dy, RGE_Tile *tile, float *x, float *y)
{
    double lift = 0.0;
    double fx = (double)dx / m_tileWidth;
    double fy = (double)dy / m_tileHeight;
    switch (tile->m_type) {
    case 0:
        lift = 0.0;
        break;
    case 1:
        if (fx > 0.5)
            lift = fy * 2.0 - (fx - 0.5) * 2.0;
        else
            lift = fy * 2.0 - (0.5 - fx) * 2.0;
        break;
    case 2:
        if (fx > 0.5)
            lift = fx / -2.0 - (fy - 0.5);
        else
            lift = (1.0 - fx) / -2.0 - (fy - 0.5);
        break;
    case 3:
        if ((double)dy > fx / 2.0)
            lift = (1.0 - fx) / 2.0 - (fy - 0.5);
        else
            lift = (1.0 - fx) * 2.0 - 1.0 + fy * 2.0;
        break;
    case 4:
        if ((double)dy > (1.0 - fx) / 2.0)
            lift = fx / 2.0 - (fy - 0.5);
        else
            lift = fx * 2.0 - 1.0 + fy * 2.0;
        break;
    case 5:
        lift = 1.0 - fx * 2.0 + fy * 2.0;
        break;
    case 6:
        lift = fx / -2.0 - (fy - 0.5);
        break;
    case 7:
        lift = fx * 2.0 - 1.0 + fy * 2.0;
        break;
    case 8:
        lift = (1.0 - fx) / -2.0 - (fy - 0.5);
        break;
    case 10:
        if (1.0 > fy)
            lift = -fy;
        else
            lift = -1.0;
        break;
    case 11:
        if (!(fx > 0.5))
            lift = (0.5 - fx) * 2.0;
        break;
    case 12:
        if (fx > 0.5)
            lift = (fx - 0.5) * 2.0;
        break;
    case 13:
        if (fx > 0.5)
            lift = (fx - 0.5) * 2.0 + fy * 2.0;
        else
            lift = (0.5 - fx) * 2.0 + fy * 2.0;
        break;
    case 14:
        if (fx > 0.5)
            lift = (1.0 - fx) / -2.0 - (fy - 0.5);
        else
            lift = fx / -2.0 - (fy - 0.5);
        break;
    case 15:
        if ((double)dy > 1.0 - fx / 2.0)
            lift = (1.0 - fx) / -2.0 - (fy - 0.5);
        else
            lift = fx * 2.0 - 1.0 + fy * 2.0;
        break;
    case 16:
        if ((double)dy > 1.0 - (1.0 - fx) / 2.0)
            lift = fx / -2.0 - (fy - 0.5);
        else
            lift = 1.0 - fx * 2.0 + fy * 2.0;
        break;
    }
    *y = (float)((fy * 2.0 - 1.0 + fx * 2.0 + lift) / 2.0);
    *x = (float)(fx * 2.0 - *y);
}
