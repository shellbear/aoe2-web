// zonemap.cpp: see zonemap.h.

#include "zonemap.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <memory>
#include <vector>

#include "engine/result.h"
#include "engine/serialize/stream.h"
#include "engine/serialize/streamserializer.h"
#include "game/baseworld.h"
#include "keptoutofline.h"
#include "libraryinstances.h"
#include "map.h"

// The executable expands the restriction's vector assignment in the
// constructor below and calls its range assignment out of line.
LIBRARY_INSTANCE(void std::vector<TerrainAccessibility>::_Assign_range<TerrainAccessibility *>(
    TerrainAccessibility *, TerrainAccessibility *, std::forward_iterator_tag))

// A call that must succeed: its failure is the function's.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// The pool's code lies among the standard library's instances at the start
// of TOSServices' file; what the zone map reaches of it is written here, with
// the class the zone map uses, until that file is reconstructed.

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

// 0x82a990 (deleting)
// A block's scalar deleting destructor, the compiler's of the inline one
// (zonemap.h): the elements freed, the next block deleted through itself.
KEPT_OUT_OF_LINE_CALLED(FixedSizeAllocator::Block::~Block);

// 0x82a9d0
// 0.992 with the copy through copyBytesIndexed (lever ch).
// 0.975 with the element cleared through a byte loop of
// its own (the executable's rep stos): the executable zeroes the new block
// before its constructor (/sdl's 8-byte clear, which this build leaves out;
// the constructor's stores as assignments tried, the same) and copies the
// list with one more register; layout only.
// TODO(decomp): the free list is grown only while its room is at most a
// block's length, and the copy of the old list copies what it holds (none,
// when it is grown), as the executable has it.
void *FixedSizeAllocator::allocate()
{
    if (m_freeCount == 0) {
        if (m_freeCapacity <= m_blockLength) {
            m_freeCapacity = m_freeCapacity + m_blockLength * 2;
            void **list = new void *[m_freeCapacity];
            if (m_free != NULL) {
                copyBytesIndexed(list, m_free, m_freeCount * sizeof(void *));
            }
            delete[] m_free;
            m_free = list;
        }
        Block *block = new Block;
        if (m_firstBlock == NULL)
            m_firstBlock = block;
        else
            m_firstBlock->append(block);
        block->allocate(m_elementSize, m_blockLength);
        char *element = reinterpret_cast<char *>(block->m_elements);
        for (unsigned int i = 0; i < m_blockLength; i++) {
            m_free[m_freeCount] = element;
            m_freeCount++;
            element += m_elementSize;
        }
    }
    m_freeCount--;
    void *element = m_free[m_freeCount];
    if (m_ready && m_elementSize != 0)
        clearBytes(element, m_elementSize);
    return element;
}

// 0x82ab20
bool FixedSizeAllocator::Block::allocate(unsigned int elementSize, unsigned int count)
{
    m_elements = new int[elementSize * count];
    return true;
}

// 0x82ab50
bool FixedSizeAllocator::setup(int elementSize, int blockLength, bool ready)
{
    m_elementSize = elementSize;
    m_blockLength = blockLength;
    m_ready = ready;
    return true;
}

// 0x82ab70
void FixedSizeAllocator::release(void *element)
{
    m_free[m_freeCount] = element;
    m_freeCount++;
}

// 0x82ab90
void FixedSizeAllocator::Block::append(Block *block)
{
    Block *last = this;
    while (last->m_next != NULL) {
        Block *end = last;
        while (end->m_next != NULL)
            end = end->m_next;
        last = end;
    }
    last->m_next = block;
}

// Two text helpers of the same file (TOSServices'), which the old code
// calls with blocks of memory it frees itself.

// 0x82abd0
// Two texts joined into a new block (zeroed, so ended), which replaces the
// one *joined held (freed).
void joinText(char **joined, const char *first, const char *second)
{
    int firstLength = (int)strlen(first);
    int secondLength = (int)strlen(second);
    int size = firstLength + 1 + secondLength;
    char *text = (char *)calloc(size, 1);
    for (int i = 0; i < firstLength; i++)
        text[i] = first[i];
    char *end = text + firstLength;
    for (int i = 0; i < secondLength; i++)
        end[i] = second[i];
    if (*joined != NULL)
        free(*joined);
    *joined = text;
}

// 0x82ac70
// The block *text held freed (and forgotten), then, for a text, a copy of
// it with its end in a new block.
void assignText(char **text, const char *source)
{
    if (*text != NULL) {
        free(*text);
        *text = NULL;
    }
    if (source != NULL) {
        int size = (int)strlen(source) + 1;
        char *copy = (char *)calloc(size, 1);
        *text = copy;
        for (int i = 0; i < size; i++)
            copy[i] = source[i];
    }
}

// 0x888b60
// Exact: the executable expands the vector's assignment and
// calls its range assignment out of line (LIBRARY_INSTANCE above); expanding
// both gives 0.682.
RGE_Zone_Map::RGE_Zone_Map(RGE_Map *map, const std::vector<TerrainAccessibility> &restriction)
{
    m_map = map;
    m_zones = static_cast<short *>(calloc(m_map->m_width * m_map->m_height, sizeof(short)));
    int size = m_map->m_height * m_map->m_width;
    if (size > 0) {
        char *bytes = reinterpret_cast<char *>(m_zones);
        for (int i = 0; i < size; i++)
            bytes[i] = 0;
    }
    m_zoneRows = static_cast<short **>(calloc(m_map->m_height, sizeof(short *)));
    for (int y = 0; y < m_map->m_height; y++)
        m_zoneRows[y] = &m_zones[m_map->m_width * y];
    for (int i = 0; i < 0x200; i++)
        m_tileCounts[i] = 0;
    m_restriction = restriction;
    m_queue = new FixedSizeAllocator;
    m_queue->setup(12, 0x201, true);
    makeZones();
    makeAdjacency();
    delete m_queue;
    m_queue = NULL;
}

// 0x888d90
// 0.886 with the version test read branch first,
// `!(g_readVersion < 11.92)` (ifflip; the same test).
// The load of save (0x88a6f0): each zone's count of tiles (0xff of them,
// after 0xff bytes passed over, before 11.92), the zone of each tile (a byte
// each before 11.92), its restriction's terrains and the count of zones
// (counted from the zones' tiles up to 11.0); then which zones touch is made
// again. The first failure ends it, in `result`; a failed read of the old
// bytes lets them go unfreed, as the executable has it.
// 0.881: the reads, tests and order follow the executable's. The executable
// expands TerrainAccessibility::read inline in the terrains' loop (its result
// made empty first, then copied into: 0x733fb0's code), spelled out here as
// the read handed on; and it keeps the two calls of makeAdjacency apart,
// which this build merges. The rest is frame slots.
RGE_Zone_Map::RGE_Zone_Map(Result *result, Stream *stream, RGE_Map *map)
{
    int zoneCount = 0x200;
    m_map = map;
    if (g_readVersion < 11.92)
        zoneCount = 0xff;
    m_zones = static_cast<short *>(calloc(m_map->m_width * m_map->m_height, sizeof(short)));
    m_zoneRows = static_cast<short **>(calloc(m_map->m_height, sizeof(short *)));
    for (int y = 0; y < m_map->m_height; y++)
        m_zoneRows[y] = &m_zones[m_map->m_width * y];
    if (g_readVersion < 11.92) {
        char skipped[256];
        *result = stream->Read(skipped, 0xff);
        if (result->failure)
            return;
    }
    *result = stream->Read(m_tileCounts, zoneCount * 4);
    if (result->failure)
        return;
    int size = m_map->m_height * m_map->m_width;
    if (!(g_readVersion < 11.92)) {
        *result = stream->Read(m_zones, size * 2);
        if (result->failure)
            return;
    } else {
        unsigned char *bytes = new unsigned char[size];
        *result = stream->Read(bytes, size);
        if (result->failure)
            return;
        for (unsigned int i = 0; i < static_cast<unsigned int>(size); i++)
            m_zones[i] = bytes[i];
        delete[] bytes;
    }
    int count = 0;
    *result = stream->Read(&count, 4);
    if (result->failure)
        return;
    m_restriction.resize(count);
    for (int i = 0; i < count; i++) {
        *result = PassOn(stream->Read(&m_restriction[i], 4));
        if (result->failure)
            return;
    }
    if (g_readVersion > 11.0f) {
        *result = stream->Read(&m_zoneCount, 4);
        if (result->failure)
            return;
        makeAdjacency();
    } else {
        m_zoneCount = 0;
        for (int zone = 0; zone < 0x200; zone++) {
            if (getTileCount(zone) > 0)
                m_zoneCount++;
        }
        makeAdjacency();
    }
}

// 0x889710
RGE_Zone_Map_List::RGE_Zone_Map_List(RGE_Map *map)
{
    m_map = map;
}

// 0x889780
// Exact: the first test as the shared
// pointer's own (`!result->failure`; `== nullptr` calls std::operator== out
// of line here) and the resize with an empty shared pointer spelled out
// (0x8887a0's third argument). The first test reads the failure without
// marking the result inspected, as the executable does. Reached only from a
// saved game's map (0x83c082).
RGE_Zone_Map_List::RGE_Zone_Map_List(Result *result, Stream *stream, RGE_Map *map)
{
    m_map = map;
    int count = 0;
    *result = stream->Read(&count, 4);
    if (!result->failure) {
        m_zoneMaps.resize(count, std::shared_ptr<RGE_Zone_Map>());
        for (int i = 0; i < count; i++) {
            m_zoneMaps[i] = std::make_shared<RGE_Zone_Map>(result, stream, m_map);
            if (!*result)
                break;
        }
    }
}

// 0x889a00
RGE_Zone_Map::~RGE_Zone_Map()
{
    free(m_zones);
    free(m_zoneRows);
    delete[] m_adjacent;
    delete[] m_bridges;
}

// A zone marked as touching a tile's (inside the map), when the zone is
// counted. Inline: the executable expands it at each of the nine tiles.
inline void RGE_Zone_Map::markAdjacent(unsigned short zone, int x, int y)
{
    if (x < m_map->m_width && x >= 0 && y < m_map->m_width && y >= 0 && zone <= m_zoneCount)
        m_adjacent[zone * m_zoneCount + static_cast<unsigned short>(getZone(x, y))] = true;
}

// 0x889ad0
// TODO(decomp): a neighbour's row is tested against the map's width, not its
// height, and only the first half of the bridges is zeroed (as many bytes as
// there are pairs), as the executable has it.
void RGE_Zone_Map::makeAdjacency()
{
    int size = m_zoneCount * m_zoneCount;
    m_adjacent = new bool[size];
    m_bridges = new unsigned short[size];
    if (m_adjacent == NULL || m_bridges == NULL)
        return;
    if (size > 0) {
        char *bytes = reinterpret_cast<char *>(m_adjacent);
        for (int i = 0; i < size; i++)
            bytes[i] = 0;
        bytes = reinterpret_cast<char *>(m_bridges);
        for (int i = 0; i < size; i++)
            bytes[i] = 0;
    }
    for (int y = 0; y < m_map->m_height; y++) {
        for (int x = 0; x < m_map->m_width; x++) {
            unsigned short zone = getZone(x, y);
            markAdjacent(zone, x - 1, y - 1);
            markAdjacent(zone, x, y - 1);
            markAdjacent(zone, x + 1, y - 1);
            markAdjacent(zone, x - 1, y);
            markAdjacent(zone, x, y);
            markAdjacent(zone, x + 1, y);
            markAdjacent(zone, x - 1, y + 1);
            markAdjacent(zone, x, y + 1);
            markAdjacent(zone, x + 1, y + 1);
        }
    }
    for (int a = 0; a < m_zoneCount; a++) {
        for (int b = 0; b < m_zoneCount; b++) {
            if (!isAdjacent(a, b))
                findBridge(a, b);
        }
    }
}

// 0x889f40
// The zones' rows are walked as many as the map is wide, each as long as it
// is high, as the executable has it (the maps are square).
void RGE_Zone_Map::makeZones()
{
    int count = 0;
    int width = m_map->m_width;
    int height = m_map->m_height;
    for (int i = 0; i < width; i++) {
        for (int j = 0; j < height; j++)
            m_zoneRows[i][j] = 0x200;
    }
    bool overflow = false;
    for (int y = 0; y < width; y++) {
        for (int x = 0; x < height; x++) {
            if (getZone(x, y) == 0x200) {
                if (count >= 0x200)
                    overflow = true;
                int zone = count < 0x200 ? count : 0;
                bool passable = m_restriction[m_map->m_tileRows[y][x].m_terrain].m_value > 0.0f;
                setZone(x, y, zone);
                fill(x, y, passable, zone);
                count = zone + 1;
            }
        }
    }
    m_zoneCount = overflow ? 0x200 : count;
}

// 0x88a0a0
void RGE_Zone_Map::fill(int x, int y, bool passable, unsigned short zone)
{
    ZoneMapTile *head = NULL;
    ZoneMapTile *tail = NULL;
    int maxX = m_map->m_width - 1;
    int maxY = m_map->m_height - 1;
    do {
        if (x > 0 && getZone(x - 1, y) == 0x200 &&
            (m_restriction[m_map->m_tileRows[y][x - 1].m_terrain].m_value > 0.0f) == passable) {
            setZone(x - 1, y, zone);
            pushTile(&head, &tail, x - 1, y);
        }
        if (y > 0 && getZone(x, y - 1) == 0x200 &&
            (m_restriction[m_map->m_tileRows[y - 1][x].m_terrain].m_value > 0.0f) == passable) {
            setZone(x, y - 1, zone);
            pushTile(&head, &tail, x, y - 1);
        }
        if (x < maxX && getZone(x + 1, y) == 0x200 &&
            (m_restriction[m_map->m_tileRows[y][x + 1].m_terrain].m_value > 0.0f) == passable) {
            setZone(x + 1, y, zone);
            pushTile(&head, &tail, x + 1, y);
        }
        if (y < maxY && getZone(x, y + 1) == 0x200 &&
            (m_restriction[m_map->m_tileRows[y + 1][x].m_terrain].m_value > 0.0f) == passable) {
            setZone(x, y + 1, zone);
            pushTile(&head, &tail, x, y + 1);
        }
    } while (popTile(&head, &tail, &x, &y));
    getTileCount(zone);
}

// 0x88a310
// 0.918 with the bounds named and cut as in
// zoneWithin (the executable's order, its cmovns/cmovle senses); the
// right computed twice and the bounds' slots are what is left.
// The right bound's ternary in the
// executable's sense (ifflip).
// The nearer test as `best > distance`.
// Besides: the reads, tests, calls and stores follow the executable's; it
// keeps the loops' bounds and differences in other registers and slots
// (two attempts; layout only).
// Each bound computed first, then cut (`v = e; if (v < 0) v = 0;`).
int RGE_Zone_Map::findTerrainNear(int x, int y, int *point, unsigned int terrain, unsigned int otherTerrain,
                                  int radius)
{
    int fromX = x - radius;
    int fromY = y - radius;
    int top = fromY >= 0 ? fromY : 0;
    int toX = x + radius;
    int toY = radius + y;
    int lastX = m_map->m_width - 1;
    int right = toX <= lastX ? toX : lastX;
    int lastY = m_map->m_height - 1;
    int bottom = toY <= lastY ? toY : lastY;
    int best = -1;
    int tileX = fromX >= 0 ? fromX : 0;
    if (tileX <= right) {
        int dx = x - tileX;
        do {
            if (top <= bottom) {
                int dy = y - top;
                int tileY = top;
                do {
                    unsigned int found = m_map->terrainAt(tileX, tileY);
                    if (found == terrain || found == otherTerrain) {
                        int distance = dx * dx + dy * dy;
                        if (best == -1 || best > distance) {
                            point[0] = tileX;
                            point[1] = tileY;
                            best = distance;
                        }
                    }
                    tileY++;
                    dy--;
                } while (tileY <= bottom);
            }
            tileX++;
            dx--;
        } while (tileX <= right);
        if (best != -1)
            return 1;
    }
    return 0;
}

// 0x88a420
short RGE_Zone_Map::getZone(int x, int y)
{
    return m_zoneRows[y][x];
}

// 0x88a440
bool RGE_Zone_Map::matches(const std::vector<TerrainAccessibility> &restriction)
{
    unsigned int count = m_restriction.size();
    if (restriction.size() < count)
        return false;
    for (unsigned int i = 0; i < count; i++) {
        bool passable = restriction[i].m_value > 0.0f;
        bool mine = m_restriction[i].m_value > 0.0f;
        if (passable != mine)
            return false;
    }
    return true;
}

// 0x88a5f0
// 0.914: the tests, calls and the store follow the executable's; it keeps the
// zones' count and the second zone in the frame (layout only).
void RGE_Zone_Map::findBridge(unsigned short a, unsigned short b)
{
    int count = m_zoneCount;
    if (a <= count && b <= count) {
        for (int zone = 0; zone < count; zone++) {
            if (isAdjacent(a, zone) && isAdjacent(b, zone)) {
                m_bridges[count * a + b] = zone;
                return;
            }
        }
    }
}

// 0x88a670
int RGE_Zone_Map::getTileCount(unsigned short zone)
{
    int *count = &m_tileCounts[zone];
    int tiles = *count;
    if (tiles <= 0) {
        tiles = 0;
        int width = m_map->m_width;
        int height = m_map->m_height;
        for (int x = 0; x < width; x++) {
            for (int y = 0; y < height; y++) {
                if (static_cast<unsigned short>(getZone(x, y)) == zone)
                    tiles++;
            }
        }
        *count = tiles;
    }
    return tiles;
}

// 0x88a4b0
RGE_Zone_Map *RGE_Zone_Map_List::getZoneMap(const std::vector<TerrainAccessibility> &restriction, bool refresh,
                                      unsigned int *index)
{
    unsigned int count = m_zoneMaps.size();
    for (unsigned int i = 0; i < count; i++) {
        RGE_Zone_Map *zoneMap = m_zoneMaps[i].get();
        if (zoneMap->matches(restriction)) {
            if (index != NULL)
                *index = i;
            if (refresh)
                zoneMap->makeZones();
            return zoneMap;
        }
    }
    if (index != NULL)
        *index = count;
    std::shared_ptr<RGE_Zone_Map> zoneMap = std::make_shared<RGE_Zone_Map>(m_map, restriction);
    m_zoneMaps.push_back(zoneMap);
    return zoneMap.get();
}

// 0x88a6f0
// A zone map's part of a saved game: each zone's count of tiles, the zone of
// each tile, its restriction's terrains (each its own write) and the count
// of zones.
Result RGE_Zone_Map::save(Stream *outfile)
{
    RESULT_CHECK(WriteArray("", 0, "numberTilesInZoneValue", outfile, m_tileCounts, 0x200));
    RESULT_CHECK(WriteArray("", 0, "zone_map", outfile, m_zones, m_map->m_width * m_map->m_height));
    unsigned int count = m_restriction.size();
    RESULT_CHECK(SWrite("", 0, "mTerrainPassabilityRules.size( )", outfile, &count));
    for (unsigned int i = 0; i < m_restriction.size(); i++)
        RESULT_CHECK(m_restriction[i].write(outfile));
    RESULT_CHECK(SWrite("", 0, "mNumberZones", outfile, &m_zoneCount));
    return Result();
}

// 0x88ab00
// The zone maps' count, then each one's save.
Result RGE_Zone_Map_List::save(Stream *outfile)
{
    unsigned int count = m_zoneMaps.size();
    RESULT_CHECK(outfile->Write(&count, 4));
    for (unsigned int i = 0; i < count; i++)
        RESULT_CHECK(m_zoneMaps[i]->save(outfile));
    return Result();
}

// 0x88ad50
void RGE_Zone_Map::setZone(int x, int y, unsigned short zone)
{
    m_zoneRows[y][x] = zone;
}

// 0x88ad70
// 0.905 with each bound named first in the
// executable's order (x - r, y - r, the top, x + r, r + y, the last
// column, the right, the last row, the bottom, then the left) and each cut
// in its cmovns/cmovle sense; the values are the earlier ternaries'. The
// rest: the executable computes the right twice (once for the first test)
// and keeps the bounds in other slots.
// 0.861: the reads, tests, the distance (one not a number counts as within,
// as in the executable) and the calls follow the executable's; it keeps the
// bounds in other registers and slots, as findTerrainNear does (layout
// only; several attempts). The bounds as the executable's
// cmovns/cmovle senses (`>= 0 ? v : 0`, `<= max ? v : max`, lever mm) 0.840;
// computed then clamped (lever jj) 0.850; not kept.
int RGE_Zone_Map::zoneWithin(unsigned short zone, int x, int y, float range, int *found)
{
    int radius = (int)range;
    int fromX = x - radius;
    int fromY = y - radius;
    int top = fromY >= 0 ? fromY : 0;
    int toX = x + radius;
    int toY = radius + y;
    int lastX = m_map->m_width - 1;
    int right = toX <= lastX ? toX : lastX;
    int lastY = m_map->m_height - 1;
    int bottom = toY <= lastY ? toY : lastY;
    int left = fromX >= 0 ? fromX : 0;
    for (int tileX = left; tileX <= right; tileX++) {
        for (int tileY = top; tileY <= bottom; tileY++) {
            if (!(sqrt((float)((y - tileY) * (y - tileY) + (x - tileX) * (x - tileX))) > range) &&
                getZone(tileX, tileY) == (short)zone) {
                if (found != NULL) {
                    found[0] = tileX;
                    found[1] = tileY;
                }
                return 1;
            }
        }
    }
    return 0;
}

// 0x88ae80
int RGE_Zone_Map::zoneReaches(int fromX, int fromY, int toX, int toY, float range, int *found)
{
    return zoneWithin(getZone(fromX, fromY), toX, toY, range, found);
}

namespace {

// The write below goes through three inline levels, each returning a
// Result: the executable's conditional temporaries' flags (4 for the
// stream's result, 2 for the copy handed on, 1 for the function's own) and
// the stream's result destroyed before the copy is handed on say so.

// A value's bytes as the stream writes them, the stream's result as it is.
inline Result WriteBytes(Stream *stream, const void *data, unsigned int size)
{
    return stream->Write(data, size);
}

// A result counted as inspected, handed on as it is.
inline const Result &Inspected(const Result &result)
{
    result.inspected = true;
    return result;
}

// A plain value written as its bytes, the write's result the caller's.
template <class T>
inline Result WriteValue(Stream *stream, const T *value)
{
    return Inspected(WriteBytes(stream, value, sizeof(T)));
}

}  // namespace

// 0x88aec0
// The write of TerrainAccessibility::read's (game/baseworld.cpp) value; its
// code lies here, among the zone maps' (the first file that needed it).
Result TerrainAccessibility::write(Stream *stream)
{
    return WriteValue(stream, this);
}

// 0x88afa0
bool RGE_Zone_Map::popTile(ZoneMapTile **head, ZoneMapTile **tail, int *x, int *y)
{
    ZoneMapTile *tile = *head;
    if (tile == NULL)
        return false;
    *x = tile->m_x;
    *y = tile->m_y;
    *head = tile->m_next;
    m_queue->release(tile);
    if (*head == NULL)
        *tail = NULL;
    return true;
}

// 0x88aff0
void RGE_Zone_Map::pushTile(ZoneMapTile **head, ZoneMapTile **tail, int x, int y)
{
    ZoneMapTile *tile = static_cast<ZoneMapTile *>(m_queue->allocate());
    if (*tail != NULL)
        (*tail)->m_next = tile;
    tile->m_y = y;
    tile->m_x = x;
    *tail = tile;
    if (*head == NULL)
        *head = tile;
}

// 0x88b030
bool RGE_Zone_Map::isAdjacent(unsigned short a, unsigned short b)
{
    int count = m_zoneCount;
    if (a <= count && b <= count)
        return m_adjacent[count * a + b];
    return false;
}
