// vismap.cpp: what the players see of the map together (UnifiedVisibleMap,
// map.h), and what each sees (RGE_Visible_Map, the old RGE_Visible_Map, in
// game/world/worldplayerbase.h).
//
// Original path: not known; vismap.cpp is provisional. The code runs from
// 0x881e90 (in front of it, 0x881e70 is the instance of engine/core/
// clamp.h's Minimum for short this file makes first). Written: the two
// classes' constructors and destructors, the rows of the bits, the sights
// added (0x882530, 0x8827d0), the whole map explored (0x8824b0), a tile's
// visibility (0x882a30), its checksum (0x8829a0), the share explored (0x882d10), the explored
// counted (0x882d40), a building's rectangle explored (0x882e50) and the
// shape of a sight (0x8829f0).
//
// Written too: the two saves (0x882ff0, 0x883200) and the loads (0x881fe0,
// the player's map read from a stream, and 0x882a80), the bits taken off
// (0x882d90) and the explored tiles marked changed after a load (0x882df0).
// Written too: the sights taken away (0x883540, 0x883690).

#include "map.h"

#include "engine/core/clamp.h"
#include "game/baseworld.h"
#include "game/settings/gameoptionsplayer.h"
#include "game/world/worldplayer.h"
#include "game/world/worldplayerbase.h"
#include "engine/serialize/streamserializer.h"

#include <stddef.h>
#include <stdlib.h>
#include "engine/serialize/stream.h"

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// 0xde1190
int g_visibilityFrozen;
// 0xde1198
unsigned int *g_unifiedVisMapRows[512];

// 0x9e6ffc: the most sights a tile's word counts.
const short g_maxSightCount = 0x7ffe;

// 0x881e90
UnifiedVisibleMap::UnifiedVisibleMap(int width, int height)
{
    m_width = width;
    m_height = height;
    g_visibilityFrozen = 0;
    if (m_height > 0 && m_width > 0) {
        m_tiles = new unsigned int[m_width * m_height];
        clear();
        setRows();
        return;
    }
    m_tiles = NULL;
    m_width = 0;
    m_height = 0;
    setRows();
}

// 0x881f10
RGE_Visible_Map::RGE_Visible_Map(RGE_Map *map, WorldPlayerBase *player)
{
    m_world = player->m_world;
    m_map = map;
    m_player = player;
    m_width = map->m_width;
    m_height = map->m_height;
    m_exploredCount = 0;
    m_tileCount = m_height * m_width;
    if (m_width > 0 && m_height > 0) {
        m_tiles = new short[m_width * m_height];
        for (int y = 0; y < m_height; y++) {
            for (int x = 0; x < m_width; x++)
                m_tiles[m_width * y + x] = -1;
        }
    } else {
        m_tiles = NULL;
    }
    m_bit = 1 << player->m_index;
    m_notBit = ~m_bit;
    m_exploredBit = m_bit << 16;
    m_notExploredBit = ~m_exploredBit;
}

// 0x881fe0
// Its size, the explored count from 6.7 (else 0), the player's index (a
// short), then the words: from 11.8 as save wrote them, before as a byte
// each.
// TODO(decomp): the old bytes are walked by rows of the height's length
// (index height * y + x), as in the executable; the bytes' buffer is not
// freed when their read fails.
RGE_Visible_Map::RGE_Visible_Map(Result *result, Stream *stream, BaseWorld *world)
{
    m_world = world;
    m_map = world->m_map;
    m_exploredCount = 0;
    *result = stream->Read(&m_width, 4);
    if (result->failure)
        return;
    *result = stream->Read(&m_height, 4);
    if (result->failure)
        return;
    if (g_readVersion >= 6.7f) {
        *result = stream->Read(&m_exploredCount, 4);
        if (result->failure)
            return;
    }
    short playerId;
    *result = stream->Read(&playerId, 2);
    if (result->failure)
        return;
    m_tileCount = m_width * m_height;
    m_player = world->m_players[playerId].get();
    if (m_width > 0 && m_height > 0) {
        m_tiles = new short[m_tileCount];
        if (g_readVersion < 11.8f) {
            unsigned char *bytes = new unsigned char[m_width * m_height];
            *result = stream->Read(bytes, m_width * m_height);
            if (result->failure)
                return;
            for (int y = 0; y < m_height; y++) {
                for (int x = 0; x < m_width; x++) {
                    int i = m_height * y + x;
                    if (bytes[i] == 0xff)
                        m_tiles[i] = -1;
                    else
                        m_tiles[i] = bytes[i];
                }
            }
            delete[] bytes;
        } else {
            *result = stream->Read(m_tiles, m_width * m_height * 2);
            if (result->failure)
                return;
        }
    } else {
        m_tiles = NULL;
    }
    m_bit = 1 << playerId;
    m_notBit = ~m_bit;
    m_exploredBit = m_bit << 16;
    m_notExploredBit = ~m_exploredBit;
}

// 0x8823d0
UnifiedVisibleMap::~UnifiedVisibleMap()
{
    m_height = 0;
    setRows();
    if (m_tiles != NULL) {
        delete[] m_tiles;
        m_tiles = NULL;
    }
}

// 0x882400
RGE_Visible_Map::~RGE_Visible_Map()
{
    if (m_tiles != NULL) {
        delete[] m_tiles;
        m_tiles = NULL;
    }
    m_map = NULL;
    m_player = NULL;
}

// 0x882430
void UnifiedVisibleMap::setRows()
{
    int y;
    for (y = 0; y < m_height; y++)
        g_unifiedVisMapRows[y] = m_tiles + m_width * y;
    for (y = m_height; y < 512; y++)
        g_unifiedVisMapRows[y] = NULL;
}

// 0x882480
void UnifiedVisibleMap::addBits(unsigned int bits)
{
    for (int i = 0; i < m_width * m_height; i++)
        m_tiles[i] |= bits;
}

// 0x8824b0
void RGE_Visible_Map::explore_all()
{
    for (int y = 0; y < m_height; y++) {
        for (int x = 0; x < m_width; x++) {
            if (m_tiles[m_width * y + x] == -1) {
                m_tiles[m_width * y + x] = 0;
                g_unifiedVisMapRows[y][x] |= m_exploredBit;
                m_player->m_exploredTiles.add(x, y);
            }
        }
    }
    count_explored();
    m_player->m_exploredTiles.m_shrinkOnClear = 1;
}

// 0x882530
int RGE_Visible_Map::explore_terrain(int x, int y, int radius, int even, int viewed, int objectId)
{
    int explored = 0;
    if (g_visibilityFrozen != 0)
        return 0;
    WorldPlayer *viewer = g_nullWorldPlayerIndex.m_value == (unsigned int)m_world->m_localPlayerIndex
                              ? NULL
                              : m_world->m_players[m_world->m_localPlayerIndex].get();
    // TODO(decomp): the viewed player is read without a test for none, as
    // the executable does.
    int shares = viewer->m_sharesSight[m_player->m_index];
    if (shares != 1)
        viewer = NULL;
    if (radius > 20)
        radius = 20;
    TileSpan *line = even ? g_evenSightCircles[radius] : g_sightCircles[radius];
    while (line->m_row != 999) {
        int row = line->m_row + y;
        if (row >= 0 && row < m_height) {
            int first = line->m_first + x;
            if (first < 0)
                first = 0;
            int last = x + line->m_last;
            if (last >= m_width)
                last = m_width - 1;
            unsigned int *bits = g_unifiedVisMapRows[row] + first;
            RGE_Tile *tile = &m_map->m_tileRows[row][first];
            for (int column = first; column <= last; column++) {
                short count = m_tiles[m_width * row + column] + 1;
                if (count == 0) {
                    explored++;
                    m_exploredCount++;
                    m_player->m_exploredTiles.add(column, row);
                    if (m_player->isComputer())
                        m_player->tileExplored(column, row);
                    if (shares == 1)
                        viewer->m_mapChangedTiles.add(column, row);
                    int left;
                    int top;
                    int right;
                    int bottom;
                    if ((tile->unk_0xf & 0x60) != 0 && m_map->footprintOrigin(column, row, &left, &top) &&
                        m_tiles[m_width * top + left] == -1 &&
                        m_map->footprintRect(column, row, &left, &top, &right, &bottom)) {
                        m_tiles[m_width * row + column] = 1;
                        explore_terrain_sq_fogged(left, top, right, bottom, viewed, objectId);
                    }
                    count = 1;
                    *bits |= m_exploredBit;
                }
                if (count == 1) {
                    if (viewed)
                        tile->m_seen = 15;
                    *bits |= m_bit;
                    if (m_player->isComputer())
                        m_player->tileExplored(column, row);
                }
                m_tiles[m_width * row + column] = Minimum(count, g_maxSightCount);
                tile++;
                bits++;
            }
        }
        line++;
    }
    return explored;
}

// 0x8827d0
// 0.949, frame slots: the tests, calls and stores are the executable's,
// which keeps one more local in a parameter's slot.
int RGE_Visible_Map::explore_terrain_sq(int left, int top, int right, int bottom, int viewed, int objectId)
{
    int explored = 0;
    if (g_visibilityFrozen == 0) {
        int shares = 0;
        WorldPlayer *viewer = g_nullWorldPlayerIndex.m_value == (unsigned int)m_world->m_localPlayerIndex
                                  ? NULL
                                  : m_world->m_players[m_world->m_localPlayerIndex].get();
        if (viewer != NULL)
            shares = viewer->m_sharesSight[m_player->m_index] == 1;
        if (!shares)
            viewer = NULL;
        RGE_Tile *tile = NULL;
        if (left < m_width && right >= 0 && top < m_height && bottom >= 0) {
            if (left < 0)
                left = 0;
            if (right >= m_width)
                right = m_width - 1;
            if (top < 0)
                top = 0;
            if (bottom >= m_height)
                bottom = m_height - 1;
            for (int row = top; row <= bottom; row++) {
                unsigned int *bits = g_unifiedVisMapRows[row] + left;
                if (viewed)
                    tile = &m_map->m_tileRows[row][left];
                for (int column = left; column <= right; column++) {
                    short count = m_tiles[m_width * row + column] + 1;
                    if (count == 0) {
                        explored++;
                        m_exploredCount++;
                        m_player->m_exploredTiles.add(column, row);
                        if (shares)
                            viewer->m_mapChangedTiles.add(column, row);
                        *bits |= m_exploredBit;
                        count = 1;
                    }
                    if (count == 1) {
                        if (viewed)
                            tile->m_seen = 15;
                        *bits |= m_bit;
                    }
                    m_tiles[m_width * row + column] = Minimum(count, g_maxSightCount);
                    bits++;
                    tile++;
                }
            }
            return explored;
        }
    }
    return 0;
}

// 0x8829a0
// 0.862 with the rotated checksum a volatile local (lever cd:
// kept in the frame and the size read again each pass, as the executable's
// __asm block makes it; the rotation stays a load, rol and store where the
// executable rotates the slot in place). Before, 0.49: the same arithmetic in the same order; the executable keeps the
// rotated checksum in its frame (rotated there in place) and reads the size
// again each pass, where this build keeps both in registers and unrolls the
// loop by two. The construct: the rotation is an __asm block in
// the executable, `rol crc, 1` on the local in place (roll -0x4(%ebp)); an
// __asm block keeps the locals it names in memory and makes the compiler
// reload the members (the tiles, the size) after it each pass. The browser
// cannot compile __asm, so it is written as the C it does (as
// unitmanager.cpp's findObjects is); with `__asm rol crc, 1` in place of
// the _rotl the function scores 0.92 (measured, not kept).
// 0.892 with the sum declared after the crc and the
// word (declup4; constant-initialised, none used in between).
unsigned long UnifiedVisibleMap::checksum()
{
    volatile unsigned long crc = 0;
    unsigned long word = 0;
    unsigned long sum = 0;
    for (int i = 0; i < m_width * m_height; i++) {
        word = m_tiles[i];
        sum += word;
        crc = _rotl(crc, 1);
        word ^= crc;
        crc = word;
    }
    return word + sum;
}

// 0x8829f0
TileSpan *RGE_Visible_Map::getSightShape(int radius, int even)
{
    int index = radius <= 20 ? radius : 20;
    if (index < 0)
        index = 0;
    if (even != 0)
        return g_evenSightCircles[index];
    return g_sightCircles[index];
}

// 0x882a30
char RGE_Visible_Map::get_visible(int x, int y)
{
    unsigned int bits = g_unifiedVisMapRows[y][x];
    if ((m_player->m_visibleBits & bits & 0x1ff01ff) != 0)
        return 15;
    return (m_player->m_exploredBits & bits & 0x1ff01ff) != 0 ? -128 : 0;
}

// 0x882a80
// TODO(decomp): for no tiles the words are forgotten, not freed, as in the
// executable.
Result UnifiedVisibleMap::load(Stream *stream)
{
    int width = m_width;
    int height = m_height;
    RESULT_CHECK(stream->Read(&m_width, 4));
    RESULT_CHECK(stream->Read(&m_height, 4));
    if (m_height > 0 && m_width > 0) {
        if (width != m_width || height != m_height) {
            if (m_tiles != NULL) {
                delete[] m_tiles;
                m_tiles = NULL;
            }
            m_tiles = new unsigned int[m_height * m_width];
            clear();
        }
        RESULT_CHECK(stream->Read(m_tiles, m_height * m_width * 4));
    } else {
        m_tiles = NULL;
        m_height = 0;
        m_width = 0;
    }
    return Result("", 0);
}

// 0x882d10
float RGE_Visible_Map::explored_share()
{
    return (float)m_exploredCount / (float)m_tileCount;
}

// 0x882d40
void RGE_Visible_Map::count_explored()
{
    int height = m_height;
    m_exploredCount = 0;
    for (int y = 0; y < height; y++) {
        int width = m_width;
        for (int x = 0; x < width; x++) {
            if (m_tiles[width * y + x] != -1)
                m_exploredCount++;
        }
    }
}

// 0x882d90
void UnifiedVisibleMap::removeBits(unsigned int bits)
{
    unsigned int mask = ~bits;
    for (int i = 0; i < m_width * m_height; i++)
        m_tiles[i] &= mask;
}

// 0x882dc0
void UnifiedVisibleMap::clear()
{
    if (m_tiles != NULL) {
        unsigned int size = m_height * m_width * sizeof(unsigned int);
        if (size != 0) {
            unsigned char *bytes = reinterpret_cast<unsigned char *>(m_tiles);
            for (unsigned int i = 0; i < size; i++)
                bytes[i] = 0;
        }
    }
}

// 0x882df0
void RGE_Visible_Map::markExploredChanged()
{
    for (int y = 0; y < m_height; y++) {
        for (int x = 0; x < m_width; x++) {
            if (m_tiles[m_width * y + x] != -1)
                m_player->m_exploredTiles.add(x, y);
        }
    }
    m_player->m_exploredTiles.m_shrinkOnClear = 1;
}

// 0x882e50
// 0.891 with the top's floor as a ternary.
// Besides, block order and frame slots: the tests, the calls and the stores
// are the executable's in order; it places the clamping of the rectangle
// after the test for the viewed player that has none, where this build
// places it after the join, and keeps the row's tile pointer and bits in
// the other parameter's slot.
int RGE_Visible_Map::explore_terrain_sq_fogged(int left, int top, int right, int bottom, int viewed, int objectId)
{
    int explored = 0;
    if (g_visibilityFrozen == 0) {
        WorldPlayer *viewer = g_nullWorldPlayerIndex.m_value == (unsigned int)m_world->m_localPlayerIndex
                                  ? NULL
                                  : m_world->m_players[m_world->m_localPlayerIndex].get();
        int shares;
        if (viewer == NULL || viewer->m_sharesSight[m_player->m_index] == 0)
            shares = 0;
        else
            shares = 1;
        if (!shares)
            viewer = NULL;
        if (left < m_width && right >= 0 && top < m_height && bottom >= 0) {
            if (left < 0)
                left = 0;
            if (right >= m_width)
                right = m_width - 1;
            top = top < 0 ? 0 : top;
            if (bottom >= m_height)
                bottom = m_height - 1;
            for (int row = top; row <= bottom; row++) {
                unsigned int *bits = g_unifiedVisMapRows[row] + left;
                RGE_Tile *tile = &m_map->m_tileRows[row][left];
                for (int column = left; column <= right; column++) {
                    if (m_tiles[m_width * row + column] == -1) {
                        explored++;
                        m_exploredCount++;
                        m_player->m_exploredTiles.add(column, row);
                        if (shares)
                            viewer->m_mapChangedTiles.add(column, row);
                        if (viewed)
                            tile->m_seen = 0x80;
                        *bits |= m_exploredBit;
                        m_tiles[m_width * row + column] = 0;
                    }
                    tile++;
                    bits++;
                }
            }
            return explored;
        }
    }
    return 0;
}

// 0x882ff0
Result UnifiedVisibleMap::save(Stream *stream)
{
    RESULT_CHECK(stream->Write(&m_width, 4));
    RESULT_CHECK(stream->Write(&m_height, 4));
    if (m_height > 0 && m_width > 0)
        RESULT_CHECK(stream->Write(m_tiles, m_width * m_height * 4));
    return Result("", 0);
}

// 0x883200
// The explored count is written by the version last read, a saved game's
// or FLT_MAX (the executable tests g_readVersion in its save).
// Same 0.993 (the file's successes written
// `Result("", 0)`: the success's constructor is called out of line,
// 0x4327c0, as in the executable): the executable loads the player's index
// as a word and zero-extends it (a getter's int narrowed, likely) where this
// build loads the short at once.
Result RGE_Visible_Map::save(Stream *stream)
{
    RESULT_CHECK(stream->Write(&m_width, 4));
    RESULT_CHECK(stream->Write(&m_height, 4));
    if (g_readVersion >= 6.7f)
        RESULT_CHECK(stream->Write(&m_exploredCount, 4));
    {
        short playerId = (short)m_player->m_index;
        RESULT_CHECK(SWrite("", 0, "player->getId()", stream, &playerId));
    }
    if (m_width > 0 && m_height > 0)
        RESULT_CHECK(stream->Write(m_tiles, m_height * m_width * 2));
    return Result("", 0);
}

// 0x8834b0
void RGE_Visible_Map::see_all()
{
    for (int y = 0; y < m_height; y++) {
        for (int x = 0; x < m_width; x++)
            m_tiles[m_width * y + x] = 0x7ffe;
    }
    for (int y = 0; y < m_height; y++) {
        for (int x = 0; x < m_width; x++)
            g_unifiedVisMapRows[y][x] |= m_exploredBit | m_bit;
    }
    m_exploredCount = m_tileCount;
}

// 0x883530
void UnifiedVisibleMap::setFrozen(int frozen)
{
    g_visibilityFrozen = frozen;
}

// 0x883540
// An object's sight taken away (the circle of explore_terrain): each tile's
// count of sights lowered (not below 0); a tile left with none is out of
// sight (its bit cleared, and for the viewed player its tile explored but
// not seen, 0x80). 0.847 with the line walked
// through a pointer at its last column (+8, the first read at [-1], the
// next row at [1]) and the floors as `a >= 0 ? a : 0`, `a < w ? a : w - 1`
// (cmovns, cmovl); the count's load through `row` and the decrement as a
// ternary change nothing. The tests and stores are the executable's, in
// order; the rest is which locals live in registers (layout only).
void RGE_Visible_Map::unexplore_terrain(int x, int y, int radius, int even, int viewed, int objectId)
{
    RGE_Tile *tile = NULL;
    if (g_visibilityFrozen == 0) {
        if (radius > 20)
            radius = 20;
        TileSpan *line = even ? g_evenSightCircles[radius] : g_sightCircles[radius];
        int dy = line->m_row;
        int *span = &line->m_last;
        while (dy != 999) {
            int row = dy + y;
            if (row >= 0 && row < m_height) {
                int first = span[-1] + x >= 0 ? span[-1] + x : 0;
                int last = span[0] + x < m_width ? span[0] + x : m_width - 1;
                unsigned int *bits = g_unifiedVisMapRows[row] + first;
                if (viewed)
                    tile = &m_map->m_tileRows[row][first];
                for (int column = first; column <= last; column++) {
                    short count = m_tiles[m_width * (dy + y) + column];
                    short remaining = 0;
                    if (count != 0)
                        remaining = count - 1;
                    if (remaining == 0) {
                        if (viewed)
                            tile->m_seen = 0x80;
                        *bits &= m_notBit;
                    }
                    bits++;
                    tile++;
                    m_tiles[m_width * (dy + y) + column] = remaining;
                }
            }
            dy = span[1];
            span += 3;
        }
    }
}

// 0x883690
// 0.935 with the left's floor as
// `left >= 0 ? left : 0`.
// The same for a rectangle of tiles (explore_terrain_sq's). Same 0.91:
// frame slots and registers only.
void RGE_Visible_Map::unexplore_terrain_sq(int left, int top, int right, int bottom, int viewed, int objectId)
{
    RGE_Tile *tile = NULL;
    if (g_visibilityFrozen == 0 && left < m_width && right >= 0 && top < m_height && bottom >= 0) {
        left = left >= 0 ? left : 0;
        if (right >= m_width)
            right = m_width - 1;
        if (top < 0)
            top = 0;
        if (bottom >= m_height)
            bottom = m_height - 1;
        for (int row = top; row <= bottom; row++) {
            unsigned int *bits = g_unifiedVisMapRows[row] + left;
            if (viewed)
                tile = &m_map->m_tileRows[row][left];
            for (int column = left; column <= right; column++) {
                short count = m_tiles[m_width * row + column];
                short remaining = 0;
                if (count != 0)
                    remaining = count - 1;
                if (remaining == 0) {
                    if (viewed)
                        tile->m_seen = 0x80;
                    *bits &= m_notBit;
                }
                bits++;
                tile++;
                m_tiles[m_width * row + column] = remaining;
            }
        }
    }
}
