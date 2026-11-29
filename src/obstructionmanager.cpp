// obstructionmanager.cpp: RGE_Obstruction_Manager (obstructionmanager.h),
// which keeps what stands in the way on the map for the pathing. Partly
// reconstructed: its command-line options (the category
// "RGE_Obstruction_Manager", its one option and the function that adds the
// category, which Engine::create calls sixteenth) and the setter of the
// function told of changes (0x843590).
//
// Original path: not known (provisional). The file lies among the files
// directly under the source tree, after map.cpp, and runs from 0x83f860 to
// 0x843f50. It starts with the manager's constructor (0x83f860, which the
// map calls at 0x83cf70 and keeps at 0xddeecc), where the order of decorated
// names starts over after map.cpp's last function (0x83f520, whose jump table
// runs to 0x83f860): two constructors (0x83f860, 0x83f8a0), two destructors
// (0x83f910, the manager's, 0x83f950), then the methods from 0x83f9a0, a
// static function that intersects two lines (0x843e80) and the function that
// adds the category, the file's last: at 0x843f50 the constructor of the next
// file's class (SpanList, spanlist.cpp) starts it. Its static initialisers are 531 and 532 (0x426190,
// 0x426250), and its data runs from 0xddeed8 (tables that 0x843200 fills) to
// 0xddefb4, the category (0xddeef8) and its option (0xddef38) among them.
//
// The adder's name is ours. Its place says only that the original's sorts
// after the names of all the file's other functions, which are not known.
// The name takes the form all the adders take: in BaseWorld's and World's
// files the adder sorts between the methods init_sprites and loadDatFile
// (game/baseworld.cpp), where no name starting "add" can.
//
// Written here besides: the constructor and destructor and the records'
// pool (ObstructionPool, 0x83f8a0, 0x83f950, 0x842740, 0x842760, 0x842b80,
// 0x8434b0), the setup for a map (0x8427e0), its undoing (0x841d10) and the
// reset both call (0x843200), with the three setters it calls, and the
// ground kinds a new game sets (0x842bf0).
//
// For the pathfinder's straight way and its polygons: the search for the
// obstructions on a line or at a place (0x840440, with 0x840830, 0x840a50,
// the shapes' tests 0x83fd40, 0x8400e0, 0x841530, 0x842ca0, the crossings
// kept 0x842f90 and the map's edges 0x843a50, 0x843e80) and the tiles a
// line passes marked as tried (0x841400, 0x83fbc0).
//
// Also written: an object's tiles marked (0x83fab0) and its record placed
// in the tree of areas when it moves (0x8435b0), and the same undone as it
// goes (0x8430e0, its tiles cleared by 0x843000, its records given back
// by 0x841e80 and 0x841e40). For the pathfinder's search: a terrain
// restriction's kinds of ground (0x8427c0) and the tiles the search marked
// unmarked (0x8433b0).
//
// For the pathfinder's search besides: whether something stands in the way
// on a line or at a place (0x840c60, with 0x841020, 0x841220, 0x841660,
// 0x8419c0).
//
// Not reconstructed yet: everything else from 0x83f860 to 0x843f30.

#include "obstructionmanager.h"

#include <string.h>

#include "engine/core/clamp.h"
#include "engine/core/commandline.h"
#include "engine/strings/strings.h"
#include "game/baseworld.h"
#include "m_s_obj.h"
#include "map.h"
#include "stat_obj.h"
#include "terrain.h"
#include "view.h"
#include "engine/render/shape.h"
#include "game/world/worldplayerbase.h"

// The search for obstructions on a line (findObstructions): the line's
// rectangle (0xddeed8 to 0xddeee4), the rectangle of the record tried
// (0xddeee8 to 0xddeef4) and the line (0xddefa8). The names are ours; they
// are not static (the executable reloads +0x268 after each store to them).
float g_lineTop;                 // 0xddeed8
float g_lineBottom;              // 0xddeedc
float g_lineLeft;                // 0xddeee0
float g_lineRight;               // 0xddeee4
float g_boxTop;                  // 0xddeee8
float g_boxBottom;               // 0xddeeec
float g_boxLeft;                 // 0xddeef0
float g_boxRight;                // 0xddeef4
ShortPathSegment g_line;         // 0xddefa8

static bool segmentsIntersect(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4);
static void lineIntersection(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4,
                             float *x, float *y);

// Which way a path from one place through a second turns to a third: 1
// anticlockwise (or straight on past the second), -1 clockwise (or back
// behind the first), 0 when the third lies between the first two (inlined
// in segmentsIntersect).
static inline int turn(float x0, float y0, float x1, float y1, float x2, float y2)
{
    float dx1 = x1 - x0;
    float dy1 = y1 - y0;
    float dx2 = x2 - x0;
    float dy2 = y2 - y0;
    if (dx1 * dy2 > dy1 * dx2)
        return 1;
    if (dx1 * dy2 < dy1 * dx2)
        return -1;
    if (dx1 * dx2 < 0.0f || dy1 * dy2 < 0.0f)
        return -1;
    if (dx1 * dx1 + dy1 * dy1 < dx2 * dx2 + dy2 * dy2)
        return 1;
    return 0;
}

// 0x426190 (static initialiser 531)
// The option LOGOBMANAGER. Nothing in this build reads it: only its static
// initialiser writes its m_set. The names are ours; they sort as the static
// initialisers' addresses do (the compiler emits a file's initialisers,
// ??__E<name>, in the order of their names).
static CommandLineCategory s_commandLineOptions("RGE_Obstruction_Manager");   // 0xddeef8
// 0x426250 (static initialiser 532)
static FlagCommandLineHandler s_logObManager(&s_commandLineOptions, "LOGOBMANAGER", "???");   // 0xddef38

// A block cleared byte by byte (inline: the executable has a rep stos
// for each block).
static inline void clearBytes(void *block, unsigned int size)
{
    unsigned char *byte = static_cast<unsigned char *>(block);
    for (unsigned int i = 0; i < size; i++)
        byte[i] = 0;
}

// 0x83f860
// 0.571 for the clearing of +0x24 and +0x44 only: the executable stores
// zeros sixteen bytes at a time (movups), this compiler calls memset for
// them (two attempts: loops, value-initialisation; also sixteen
// stores of NULL, 0.432, and two memsets, merged into the same call).
// The memsets after the -2's store, as the executable orders
// them, still one call of 0x40 bytes (0.571).
RGE_Obstruction_Manager::RGE_Obstruction_Manager() : m_debugLines(), m_debugLineColors()
{
    m_searchPlayer = -2;
    reset();
    unk_0x23c = 0;
}

// 0x83f8a0
ObstructionPool::ObstructionPool(int size, int growBy)
{
    m_blocks = NULL;
    m_blockSizes = NULL;
    m_blockCapacity = 8;
    m_blockCount = 0;
    m_free = NULL;
    m_block = -1;
    m_index = -1;
    m_total = 0;
    m_available = 0;
    m_growBy = growBy;
    reserveBlocks(8);
    addBlock(size);
}

// 0x83f910
RGE_Obstruction_Manager::~RGE_Obstruction_Manager()
{
    shutdown();
}

// 0x83f950
ObstructionPool::~ObstructionPool()
{
    if (m_blocks != NULL) {
        for (int i = 0; i < m_blockCount; i++) {
            if (m_blocks[i] != NULL)
                delete m_blocks[i];
        }
        delete[] m_blocks;
    }
    if (m_blockSizes != NULL)
        delete[] m_blockSizes;
}

// 0x83f9a0
void RGE_Obstruction_Manager::addDebugLine(int x1, int y1, int x2, int y2, int color, int kind)
{
    int count = m_debugLineCounts[kind];
    if (count < 0x3ff) {
        m_debugLines[kind][count].m_x1 = x1;
        m_debugLines[kind][count].m_y1 = y1;
        m_debugLines[kind][count].m_x2 = x2;
        m_debugLines[kind][count].m_y2 = y2;
        m_debugLineColors[kind][count] = color;
        m_debugLineCounts[kind]++;
    }
}

// 0x83fa00
// The global manager's map, not this one's: the executable reads 0xddeecc
// for each call.
void RGE_Obstruction_Manager::addMapDebugLine(float x1, float y1, float x2, float y2, unsigned char color, int kind)
{
    int screenX1;
    int screenY1;
    int screenX2;
    int screenY2;
    g_obstructionManager->m_world->m_map->groundToScreen(x1, y1, &screenX1, &screenY1, 0);
    g_obstructionManager->m_world->m_map->groundToScreen(x2, y2, &screenX2, &screenY2, 0);
    g_obstructionManager->addDebugLine(screenX1, screenY1, screenX2, screenY2, color, kind);
}

// 0x83fab0
bool RGE_Obstruction_Manager::markTiles(int left, int top, int right, int bottom, unsigned int obstructionClass,
                                        int player, RGE_Static_Object *object)
{
    ClampTo(left, 0, m_width - 1);
    ClampTo(top, 0, m_height - 1);
    ClampTo(right, 0, m_width - 1);
    ClampTo(bottom, 0, m_height - 1);
    unsigned int bits = ((obstructionClass & 0x3f) | player << 8 | 0x40) << 8;
    unsigned int mark = obstructionClass == 5 ? bits | 0x8000 : bits;
    for (int y = top; y <= bottom; y++) {
        for (int x = left; x <= right; x++)
            m_tileFlags[y][x] = (unsigned char)m_tileFlags[y][x] | mark;
    }
    if (m_changeCallback != NULL)
        m_changeCallback(m_changeContext, left, top, right, bottom);
    return true;
}

// 0x83fbc0
void RGE_Obstruction_Manager::addTileRecord(int x, int y)
{
    m_tileFlags[y][x] ^= 0x80;
    ObstructionRecord *record = m_pool->take();
    m_tileRecordCount++;
    record->unk_0x5 = 0;
    record->m_flags = 1;
    record->m_object = NULL;
    record->unk_0x7 = 0;
    record->m_bounds[0] = (float)x;
    record->m_next = m_tileRecords;
    record->m_id = ((x | 0xffff0000) << 12) | y;
    record->m_type = 3;
    record->unk_0x1c = 0x3020100;
    record->m_bounds[1] = (float)y;
    record->m_shape = 2;
    record->m_bounds[2] = (float)x + 1.0f;
    record->m_bounds[3] = (float)y + 1.0f;
    int level = m_levelOfSize[0];
    int shift = m_levels[level].m_shift;
    int node = ((y >> shift) << m_levels[level].m_level) + (x >> shift) + m_levels[level].m_firstNode;
    ObstructionNode *entry = &m_nodes[node];
    ObstructionRecord **records;
    if (entry->m_count < entry->m_capacity) {
        records = entry->m_records;
    } else {
        entry->m_capacity += 16;
        records = new ObstructionRecord *[entry->m_capacity];
        if (entry->m_records != NULL) {
            if (entry->m_count > 0)
                memcpy_s(records, entry->m_capacity * sizeof(ObstructionRecord *), entry->m_records,
                         entry->m_count * sizeof(ObstructionRecord *));
            delete[] entry->m_records;
        }
        entry->m_records = records;
    }
    int index = entry->m_count++;
    records[index] = record;
    record->m_node = node;
    record->m_nodeIndex = index;
    m_tileRecords = record;
}

// 0x83fd40
bool RGE_Obstruction_Manager::lineTouchesRectangle(ObstructionRecord *record)
{
    bool crossed = false;
    float left = record->m_bounds[0];
    float top = record->m_bounds[1];
    float right = record->m_bounds[2];
    float minX = left < right ? left : right;
    float minY = top < record->m_bounds[3] ? top : record->m_bounds[3];
    float maxX = left > right ? left : right;
    float maxY = top > record->m_bounds[3] ? top : record->m_bounds[3];
    if (m_growBoundsEnabled) {
        if (crossesEdge(left - m_growDistance, top - m_growDistance, m_growDistance + right, top - m_growDistance, record))
            crossed = true;
        if (crossesEdge(record->m_bounds[2] + m_growDistance, record->m_bounds[1] - m_growDistance,
                        record->m_bounds[2] + m_growDistance, record->m_bounds[3] + m_growDistance, record))
            crossed = true;
        if (crossesEdge(record->m_bounds[2] + m_growDistance, record->m_bounds[3] + m_growDistance,
                        record->m_bounds[0] - m_growDistance, record->m_bounds[3] + m_growDistance, record))
            crossed = true;
        if (crossesEdge(record->m_bounds[0] - m_growDistance, record->m_bounds[3] + m_growDistance,
                        record->m_bounds[0] - m_growDistance, record->m_bounds[1] - m_growDistance, record))
            crossed = true;
        if (crossed)
            return true;
        float grow = m_growDistance;
        if (g_line.start.x >= minX - grow && grow + maxX >= g_line.start.x && g_line.start.y >= minY - grow &&
            grow + maxY >= g_line.start.y)
            return true;
        return g_line.end.x >= minX - grow && grow + maxX >= g_line.end.x && g_line.end.y >= minY - grow &&
               grow + maxY >= g_line.end.y;
    }
    if (crossesEdge(left, top, right, top, record))
        crossed = true;
    if (crossesEdge(record->m_bounds[2], record->m_bounds[1], record->m_bounds[2], record->m_bounds[3], record))
        crossed = true;
    if (crossesEdge(record->m_bounds[2], record->m_bounds[3], record->m_bounds[0], record->m_bounds[3], record))
        crossed = true;
    if (crossesEdge(record->m_bounds[0], record->m_bounds[3], record->m_bounds[0], record->m_bounds[1], record))
        crossed = true;
    if (crossed)
        return true;
    if (g_line.start.x >= minX && maxX >= g_line.start.x && g_line.start.y >= minY && maxY >= g_line.start.y)
        return true;
    return g_line.end.x >= minX && maxX >= g_line.end.x && g_line.end.y >= minY && maxY >= g_line.end.y;
}

// 0x8400e0
bool RGE_Obstruction_Manager::lineTouchesCircle(ObstructionRecord *record)
{
    bool crossed = false;
    float top = record->m_bounds[5];
    if (m_growBoundsEnabled) {
        if (crossesEdge(record->m_bounds[4] - m_growDistance, top - m_growDistance, m_growDistance + record->m_bounds[6],
                        top - m_growDistance, record))
            crossed = true;
        if (crossesEdge(record->m_bounds[6] + m_growDistance, record->m_bounds[5] - m_growDistance,
                        record->m_bounds[6] + m_growDistance, record->m_bounds[7] + m_growDistance, record))
            crossed = true;
        if (crossesEdge(m_growDistance + record->m_bounds[6], record->m_bounds[7] + m_growDistance,
                        record->m_bounds[4] - m_growDistance, record->m_bounds[7] + m_growDistance, record))
            crossed = true;
        if (crossesEdge(record->m_bounds[4] - m_growDistance, record->m_bounds[7] + m_growDistance,
                        record->m_bounds[4] - m_growDistance, record->m_bounds[5] - m_growDistance, record))
            crossed = true;
        if (crossed)
            return true;
        float grow = m_growDistance;
        float left = record->m_bounds[4] - grow;
        float top = record->m_bounds[5] - grow;
        float right = grow + record->m_bounds[6];
        float bottom = record->m_bounds[7] + grow;
        if (g_line.start.x >= left && right >= g_line.start.x && g_line.start.y >= top && bottom >= g_line.start.y)
            return true;
        return g_line.end.x >= left && right >= g_line.end.x && g_line.end.y >= top && bottom >= g_line.end.y;
    }
    if (crossesEdge(record->m_bounds[4], top, record->m_bounds[6], top, record))
        crossed = true;
    if (crossesEdge(record->m_bounds[6], record->m_bounds[5], record->m_bounds[6], record->m_bounds[7], record))
        crossed = true;
    if (crossesEdge(record->m_bounds[6], record->m_bounds[7], record->m_bounds[4], record->m_bounds[7], record))
        crossed = true;
    if (crossesEdge(record->m_bounds[4], record->m_bounds[7], record->m_bounds[4], record->m_bounds[5], record))
        crossed = true;
    if (crossed)
        return true;
    if (g_line.start.x >= record->m_bounds[4] && record->m_bounds[6] >= g_line.start.x &&
        g_line.start.y >= record->m_bounds[5] && record->m_bounds[7] >= g_line.start.y)
        return true;
    return g_line.end.x >= record->m_bounds[4] && record->m_bounds[6] >= g_line.end.x &&
           g_line.end.y >= record->m_bounds[5] && record->m_bounds[7] >= g_line.end.y;
}

// 0x840440
// 0.896 with the right's cap test as
// `m_width >= tileRight`.
// The rest (two attempts): the calls and their arguments, the tests and the
// stores are the executable's in order; it keeps the tile bounds and the
// level's pointers in other frame slots and registers (layout only).
bool RGE_Obstruction_Manager::findObstructions(float x1, float y1, float x2, float y2, unsigned int flags,
                                               int *count, ObstructionRecord **found, int capacity,
                                               int player, int *others, int otherCount)
{
    m_searchPlayer = player;
    m_keepCrossings = (flags & 0x10) != 0 && m_crossings != NULL && m_crossingCapacity > 0;
    char atPlace = (char)((flags >> 5) & 1);
    m_listedMovingOnly = (char)((flags >> 6) & 1);
    *count = 0;
    if (m_keepCrossings)
        *m_crossingCount = 0;
    g_line.start.x = x1;
    g_line.start.y = y1;
    if (atPlace) {
        g_line.end.x = x1;
        g_line.end.y = y1;
        g_lineLeft = x1;
        g_lineRight = x1;
        g_lineTop = y1;
        g_lineBottom = y1;
    } else {
        g_line.end.x = x2;
        g_line.end.y = y2;
        g_lineLeft = Min(x1, x2);
        g_lineRight = Max(x1, x2);
        g_lineTop = Min(y1, y2);
        g_lineBottom = Max(y1, y2);
    }
    float left = g_lineLeft;
    float top = g_lineTop;
    float right;
    float bottom;
    if (m_growBoundsEnabled) {
        left -= m_growDistance;
        top -= m_growDistance;
        right = m_growDistance + g_lineRight;
        bottom = m_growDistance + g_lineBottom;
    } else {
        right = g_lineRight;
        bottom = g_lineBottom;
    }
    int tileRight = (int)right;
    int tileLeft = (int)left;
    int tileTop = (int)top;
    int tileBottom = (int)bottom;
    if (left < 0.0f || top < 0.0f || right > (float)m_width || bottom > (float)m_height) {
        addEdgeRecords(left, top, right, bottom, count, found, capacity);
        if (*count >= capacity)
            return true;
    }
    tileLeft = tileLeft >= 0 ? tileLeft : 0;
    tileTop = tileTop >= 0 ? tileTop : 0;
    tileRight = m_width >= tileRight ? tileRight : m_width;
    tileBottom = tileBottom <= m_height ? tileBottom : m_height;
    int level = Min(m_levelOfSize[(tileLeft ^ tileRight) >> 3], m_levelOfSize[(tileTop ^ tileBottom) >> 3]);
    int x = tileLeft >> m_levels[level].m_shift;
    int y = tileTop >> m_levels[level].m_shift;
    for (; level >= 0; level--) {
        int node = (y << m_levels[level].m_level) + x + m_levels[level].m_firstNode;
        if (m_nodes[node].m_count != 0) {
            if (!atPlace)
                findOnLineInNode(node, flags, count, found, capacity, others, otherCount);
            else
                findAtPlaceInNode(node, flags, count, found, capacity, others, otherCount);
            if (*count >= capacity)
                return true;
        }
        x >>= 1;
        y >>= 1;
    }
    for (level = Min(m_levelOfSize[(tileLeft ^ tileRight) >> 3], m_levelOfSize[(tileTop ^ tileBottom) >> 3]) + 1;
         level < m_levelCount; level++) {
        int shift = m_levels[level].m_shift;
        for (int nodeY = tileTop >> shift; nodeY <= tileBottom >> shift; nodeY++) {
            for (int nodeX = tileLeft >> shift; nodeX <= tileRight >> shift; nodeX++) {
                int node = (nodeY << m_levels[level].m_level) + m_levels[level].m_firstNode + nodeX;
                if (m_nodes[node].m_count != 0) {
                    if (!atPlace)
                        findOnLineInNode(node, flags, count, found, capacity, others, otherCount);
                    else
                        findAtPlaceInNode(node, flags, count, found, capacity, others, otherCount);
                    if (*count >= capacity)
                        return true;
                }
            }
        }
    }
    return false;
}

// 0x840830
bool RGE_Obstruction_Manager::findOnLineInNode(int node, unsigned int flags, int *count,
                                               ObstructionRecord **found, int capacity, int *others,
                                               int otherCount)
{
    if (*count >= capacity)
        return false;
    ObstructionNode *nodes = m_nodes;
    for (int i = 0; i < nodes[node].m_count; i++) {
        ObstructionRecord *record = nodes[node].m_records[i];
        if ((record->m_flags & 1) == 0)
            continue;
        if (m_listedMovingOnly && (record->m_flags & 0x10) != 0) {
            int j;
            for (j = 0; j < otherCount; j++) {
                if (others[j] == (int)record->m_id)
                    break;
            }
            if (j >= otherCount)
                continue;
        }
        g_boxRight = record->m_bounds[record->m_side[2]];
        g_boxLeft = record->m_bounds[record->m_side[0]];
        g_boxBottom = record->m_bounds[record->m_side[3]];
        g_boxTop = record->m_bounds[record->m_side[1]];
        if (m_growBoundsEnabled) {
            g_boxRight += m_growDistance;
            g_boxLeft -= m_growDistance;
            g_boxBottom += m_growDistance;
            g_boxTop -= m_growDistance;
        }
        if (g_lineLeft > g_boxRight || g_boxLeft > g_lineRight || g_lineTop > g_boxBottom || g_boxTop > g_lineBottom)
            continue;
        if (m_isIgnoring) {
            int j;
            for (j = 0; j < m_ignoredCount; j++) {
                if (m_ignoredIds[j] == (int)record->m_id)
                    break;
            }
            if (j < m_ignoredCount)
                continue;
        }
        if (m_searchPlayer != -2 && record->m_object != NULL &&
            record->m_object->passableFor(WorldPlayerIndexIncludingGaia(m_searchPlayer)) != 0)
            continue;
        bool touches;
        if (record->m_type == 2 || record->m_type == 3)
            touches = lineTouchesRectangle(record);
        else if (record->m_type == 5)
            touches = lineTouchesCircle(record);
        else
            continue;
        if (touches) {
            found[*count] = record;
            (*count)++;
            if (*count >= capacity)
                return true;
        }
    }
    return true;
}

// 0x840a50
bool RGE_Obstruction_Manager::findAtPlaceInNode(int node, unsigned int flags, int *count,
                                                ObstructionRecord **found, int capacity, int *others,
                                                int otherCount)
{
    if (*count >= capacity)
        return false;
    ObstructionNode *nodes = m_nodes;
    for (int i = 0; i < nodes[node].m_count; i++) {
        ObstructionRecord *record = nodes[node].m_records[i];
        if ((record->m_flags & 1) == 0)
            continue;
        if (m_listedMovingOnly && (record->m_flags & 0x10) != 0) {
            int j;
            for (j = 0; j < otherCount; j++) {
                if (others[j] == (int)record->m_id)
                    break;
            }
            if (j >= otherCount)
                continue;
        }
        if (m_growBoundsEnabled) {
            g_boxRight = record->m_bounds[record->m_side[2]] + m_growDistance;
            g_boxLeft = record->m_bounds[record->m_side[0]] - m_growDistance;
            g_boxBottom = record->m_bounds[record->m_side[3]] + m_growDistance;
            g_boxTop = record->m_bounds[record->m_side[1]] - m_growDistance;
        } else {
            g_boxRight = record->m_bounds[record->m_side[2]];
            g_boxLeft = record->m_bounds[record->m_side[0]];
            g_boxBottom = record->m_bounds[record->m_side[3]];
            g_boxTop = record->m_bounds[record->m_side[1]];
        }
        if (g_lineLeft > g_boxRight || g_boxLeft > g_lineRight || g_lineTop > g_boxBottom || g_boxTop > g_lineBottom)
            continue;
        if (m_isIgnoring) {
            int j;
            for (j = 0; j < m_ignoredCount; j++) {
                if (m_ignoredIds[j] == (int)record->m_id)
                    break;
            }
            if (j < m_ignoredCount)
                continue;
        }
        if (m_searchPlayer != -2 && record->m_object != NULL &&
            record->m_object->passableFor(WorldPlayerIndexIncludingGaia(m_searchPlayer)) != 0)
            continue;
        found[*count] = record;
        (*count)++;
        if (*count >= capacity)
            return true;
    }
    return true;
}

// 0x840c60
// 0.932 (two attempts): the calls and their arguments, the tests and the
// stores are the executable's in order; the clamped tile bounds and the
// level's pointers take other frame slots (layout only, as in
// findObstructions).
// TODO(decomp): the first level is looked up with the indexes cut to a byte
// (the executable zero-extends their low byte), the second without.
bool RGE_Obstruction_Manager::lineBlocked(float x1, float y1, float x2, float y2, unsigned int flags, int player,
                                          int *others, int otherCount)
{
    m_searchPlayer = player;
    m_keepCrossings = (flags & 0x10) != 0 && m_crossings != NULL && m_crossingCapacity > 0;
    char atPlace = (char)((flags >> 5) & 1);
    m_listedMovingOnly = (char)((flags >> 6) & 1);
    if (m_keepCrossings)
        *m_crossingCount = 0;
    g_line.start.x = x1;
    g_line.start.y = y1;
    if (atPlace) {
        g_line.end.x = x1;
        g_line.end.y = y1;
        g_lineLeft = x1;
        g_lineRight = x1;
        g_lineTop = y1;
        g_lineBottom = y1;
    } else {
        g_line.end.x = x2;
        g_line.end.y = y2;
        g_lineLeft = Min(x1, x2);
        g_lineRight = Max(x1, x2);
        g_lineTop = Min(y1, y2);
        g_lineBottom = Max(y1, y2);
    }
    float left = g_lineLeft;
    float top = g_lineTop;
    float right;
    float bottom;
    if (m_growBoundsEnabled) {
        left -= m_growDistance;
        top -= m_growDistance;
        right = m_growDistance + g_lineRight;
        bottom = m_growDistance + g_lineBottom;
    } else {
        right = g_lineRight;
        bottom = g_lineBottom;
    }
    int tileLeft = (int)left;
    int tileTop = (int)top;
    int tileRight = (int)right;
    int tileBottom = (int)bottom;
    if (left < 0.0f || top < 0.0f || right > (float)m_width || bottom > (float)m_height)
        return true;
    tileLeft = tileLeft >= 0 ? tileLeft : 0;
    tileTop = tileTop >= 0 ? tileTop : 0;
    tileRight = tileRight <= m_width ? tileRight : m_width;
    tileBottom = tileBottom <= m_height ? tileBottom : m_height;
    int level = Min(m_levelOfSize[(unsigned char)((tileLeft ^ tileRight) >> 3)],
                    m_levelOfSize[(unsigned char)((tileTop ^ tileBottom) >> 3)]);
    int x = tileLeft >> m_levels[level].m_shift;
    int y = tileTop >> m_levels[level].m_shift;
    for (; level >= 0; level--) {
        int node = (y << m_levels[level].m_level) + x + m_levels[level].m_firstNode;
        if (m_nodes[node].m_count != 0) {
            bool blocked;
            if (!atPlace)
                blocked = lineBlockedInNode(node, flags, others, otherCount);
            else
                blocked = placeBlockedInNode(node, flags, others, otherCount);
            if (blocked)
                return true;
        }
        x >>= 1;
        y >>= 1;
    }
    for (level = Min(m_levelOfSize[(tileLeft ^ tileRight) >> 3], m_levelOfSize[(tileTop ^ tileBottom) >> 3]) + 1;
         level < m_levelCount; level++) {
        int shift = m_levels[level].m_shift;
        for (int nodeY = tileTop >> shift; nodeY <= tileBottom >> shift; nodeY++) {
            for (int nodeX = tileLeft >> shift; nodeX <= tileRight >> shift; nodeX++) {
                int node = (nodeY << m_levels[level].m_level) + m_levels[level].m_firstNode + nodeX;
                if (m_nodes[node].m_count != 0) {
                    bool blocked;
                    if (!atPlace)
                        blocked = lineBlockedInNode(node, flags, others, otherCount);
                    else
                        blocked = placeBlockedInNode(node, flags, others, otherCount);
                    if (blocked)
                        return true;
                }
            }
        }
    }
    return false;
}

// 0x841020
bool RGE_Obstruction_Manager::lineBlockedInNode(int node, unsigned int flags, int *others, int otherCount)
{
    ObstructionNode *nodes = m_nodes;
    for (int i = 0; i < nodes[node].m_count; i++) {
        ObstructionRecord *record = nodes[node].m_records[i];
        if ((record->m_flags & 1) == 0)
            continue;
        if (m_listedMovingOnly && (record->m_flags & 0x10) != 0) {
            int j;
            for (j = 0; j < otherCount; j++) {
                if (others[j] == (int)record->m_id)
                    break;
            }
            if (j >= otherCount)
                continue;
        }
        g_boxRight = record->m_bounds[record->m_side[2]];
        g_boxLeft = record->m_bounds[record->m_side[0]];
        g_boxBottom = record->m_bounds[record->m_side[3]];
        g_boxTop = record->m_bounds[record->m_side[1]];
        if (m_growBoundsEnabled) {
            g_boxRight += m_growDistance;
            g_boxLeft -= m_growDistance;
            g_boxBottom += m_growDistance;
            g_boxTop -= m_growDistance;
        }
        if (g_lineLeft > g_boxRight || g_boxLeft > g_lineRight || g_lineTop > g_boxBottom || g_boxTop > g_lineBottom)
            continue;
        if (m_isIgnoring) {
            int j;
            for (j = 0; j < m_ignoredCount; j++) {
                if (m_ignoredIds[j] == (int)record->m_id)
                    break;
            }
            if (j < m_ignoredCount)
                continue;
        }
        if (m_searchPlayer != -2 && record->m_object != NULL &&
            record->m_object->passableFor(WorldPlayerIndexIncludingGaia(m_searchPlayer)) != 0)
            continue;
        bool blocks;
        if (record->m_type == 2 || record->m_type == 3)
            blocks = lineBlockedByRectangle(record);
        else if (record->m_type == 5)
            blocks = lineBlockedByCircle(record);
        else
            continue;
        if (blocks)
            return true;
    }
    return false;
}

// 0x841220
bool RGE_Obstruction_Manager::placeBlockedInNode(int node, unsigned int flags, int *others, int otherCount)
{
    ObstructionNode *nodes = m_nodes;
    for (int i = 0; i < nodes[node].m_count; i++) {
        ObstructionRecord *record = nodes[node].m_records[i];
        if ((record->m_flags & 1) == 0)
            continue;
        if (m_listedMovingOnly && (record->m_flags & 0x10) != 0) {
            int j;
            for (j = 0; j < otherCount; j++) {
                if (others[j] == (int)record->m_id)
                    break;
            }
            if (j >= otherCount)
                continue;
        }
        if (m_growBoundsEnabled) {
            g_boxRight = record->m_bounds[record->m_side[2]] + m_growDistance;
            g_boxLeft = record->m_bounds[record->m_side[0]] - m_growDistance;
            g_boxBottom = record->m_bounds[record->m_side[3]] + m_growDistance;
            g_boxTop = record->m_bounds[record->m_side[1]] - m_growDistance;
        } else {
            g_boxRight = record->m_bounds[record->m_side[2]];
            g_boxLeft = record->m_bounds[record->m_side[0]];
            g_boxBottom = record->m_bounds[record->m_side[3]];
            g_boxTop = record->m_bounds[record->m_side[1]];
        }
        if (g_lineLeft > g_boxRight || g_boxLeft > g_lineRight || g_lineTop > g_boxBottom || g_boxTop > g_lineBottom)
            continue;
        if (m_isIgnoring) {
            int j;
            for (j = 0; j < m_ignoredCount; j++) {
                if (m_ignoredIds[j] == (int)record->m_id)
                    break;
            }
            if (j < m_ignoredCount)
                continue;
        }
        if (m_searchPlayer != -2 && record->m_object != NULL &&
            record->m_object->passableFor(WorldPlayerIndexIncludingGaia(m_searchPlayer)) != 0)
            continue;
        return true;
    }
    return false;
}

// 0x841400
// 0.986 (two attempts): the calls, tests and stores match; the results of
// Min and Max land in other frame slots and the clamps in other registers.
// Each bound computed first, then cut (`v = e; if (v < 0) v = 0;`).
bool RGE_Obstruction_Manager::markTilesOnLine(float x1, float y1, float x2, float y2, unsigned int groundKinds)
{
    groundKinds = (groundKinds & 0x7f) | 0x80;
    float left = Min(x1, x2);
    float top = Min(y1, y2);
    float right = Max(x1, x2);
    float bottom = Max(y1, y2);
    if (m_growBoundsEnabled) {
        left -= m_growDistance;
        right = m_growDistance + right;
        top -= m_growDistance;
        bottom = m_growDistance + bottom;
    }
    int tileLeft = (int)left;
    if (tileLeft < 0)
        tileLeft = 0;
    int tileRight = (int)right;
    if (tileRight >= m_width)
        tileRight = m_width - 1;
    int tileBottom = (int)bottom;
    if (tileBottom >= m_height)
        tileBottom = m_height - 1;
    int tileTop = (int)top;
    if (tileTop < 0)
        tileTop = 0;
    for (int y = tileTop; y <= tileBottom; y++) {
        for (int x = tileLeft; x <= tileRight; x++) {
            if ((m_tileFlags[y][x] & groundKinds) == 0)
                addTileRecord(x, y);
        }
    }
    return true;
}

// 0x841530
bool RGE_Obstruction_Manager::crossesEdge(float x1, float y1, float x2, float y2, ObstructionRecord *record)
{
    bool crosses = segmentsIntersect(g_line.start.x, g_line.start.y, g_line.end.x, g_line.end.y, x1, y1, x2, y2);
    if (crosses && m_keepCrossings) {
        float along = ((g_line.start.y - record->m_bounds[1]) * (record->m_bounds[2] - record->m_bounds[0]) -
                       (g_line.start.x - record->m_bounds[0]) * (record->m_bounds[3] - record->m_bounds[1])) /
                      ((g_line.end.x - g_line.start.x) * (record->m_bounds[3] - record->m_bounds[1]) -
                       (g_line.end.y - g_line.start.y) * (record->m_bounds[2] - record->m_bounds[0]));
        float place[2];
        place[0] = (g_line.end.x - g_line.start.x) * along + g_line.start.x;
        place[1] = (g_line.end.y - g_line.start.y) * along + g_line.start.y;
        addCrossing(record, place);
    }
    return crosses;
}

// 0x841660
bool RGE_Obstruction_Manager::lineBlockedByRectangle(ObstructionRecord *record)
{
    float left = record->m_bounds[0];
    float top = record->m_bounds[1];
    float right = record->m_bounds[2];
    float minX = left < right ? left : right;
    float minY = top < record->m_bounds[3] ? top : record->m_bounds[3];
    float maxX = left > right ? left : right;
    float maxY = top > record->m_bounds[3] ? top : record->m_bounds[3];
    if (m_growBoundsEnabled) {
        if (crossesEdge(left - m_growDistance, top - m_growDistance, m_growDistance + right, top - m_growDistance, record))
            return true;
        if (crossesEdge(record->m_bounds[2] + m_growDistance, record->m_bounds[1] - m_growDistance,
                        record->m_bounds[2] + m_growDistance, record->m_bounds[3] + m_growDistance, record))
            return true;
        if (crossesEdge(record->m_bounds[2] + m_growDistance, record->m_bounds[3] + m_growDistance,
                        record->m_bounds[0] - m_growDistance, record->m_bounds[3] + m_growDistance, record))
            return true;
        if (crossesEdge(record->m_bounds[0] - m_growDistance, record->m_bounds[3] + m_growDistance,
                        record->m_bounds[0] - m_growDistance, record->m_bounds[1] - m_growDistance, record))
            return true;
        float grow = m_growDistance;
        if (g_line.start.x >= minX - grow && grow + maxX >= g_line.start.x && g_line.start.y >= minY - grow &&
            grow + maxY >= g_line.start.y)
            return true;
        return g_line.end.x >= minX - grow && grow + maxX >= g_line.end.x && g_line.end.y >= minY - grow &&
               grow + maxY >= g_line.end.y;
    }
    if (crossesEdge(left, top, right, top, record))
        return true;
    if (crossesEdge(record->m_bounds[2], record->m_bounds[1], record->m_bounds[2], record->m_bounds[3], record))
        return true;
    if (crossesEdge(record->m_bounds[2], record->m_bounds[3], record->m_bounds[0], record->m_bounds[3], record))
        return true;
    if (crossesEdge(record->m_bounds[0], record->m_bounds[3], record->m_bounds[0], record->m_bounds[1], record))
        return true;
    if (g_line.start.x >= minX && maxX >= g_line.start.x && g_line.start.y >= minY && maxY >= g_line.start.y)
        return true;
    return g_line.end.x >= minX && maxX >= g_line.end.x && g_line.end.y >= minY && maxY >= g_line.end.y;
}

// 0x8419c0
bool RGE_Obstruction_Manager::lineBlockedByCircle(ObstructionRecord *record)
{
    float top = record->m_bounds[5];
    if (m_growBoundsEnabled) {
        if (crossesEdge(record->m_bounds[4] - m_growDistance, top - m_growDistance, m_growDistance + record->m_bounds[6],
                        top - m_growDistance, record))
            return true;
        if (crossesEdge(record->m_bounds[6] + m_growDistance, record->m_bounds[5] - m_growDistance,
                        record->m_bounds[6] + m_growDistance, record->m_bounds[7] + m_growDistance, record))
            return true;
        if (crossesEdge(m_growDistance + record->m_bounds[6], record->m_bounds[7] + m_growDistance,
                        record->m_bounds[4] - m_growDistance, record->m_bounds[7] + m_growDistance, record))
            return true;
        if (crossesEdge(record->m_bounds[4] - m_growDistance, record->m_bounds[7] + m_growDistance,
                        record->m_bounds[4] - m_growDistance, record->m_bounds[5] - m_growDistance, record))
            return true;
        float grow = m_growDistance;
        float left = record->m_bounds[4] - grow;
        float top = record->m_bounds[5] - grow;
        float right = grow + record->m_bounds[6];
        float bottom = record->m_bounds[7] + grow;
        if (g_line.start.x >= left && right >= g_line.start.x && g_line.start.y >= top && bottom >= g_line.start.y)
            return true;
        return g_line.end.x >= left && right >= g_line.end.x && g_line.end.y >= top && bottom >= g_line.end.y;
    }
    if (crossesEdge(record->m_bounds[4], top, record->m_bounds[6], top, record))
        return true;
    if (crossesEdge(record->m_bounds[6], record->m_bounds[5], record->m_bounds[6], record->m_bounds[7], record))
        return true;
    if (crossesEdge(record->m_bounds[6], record->m_bounds[7], record->m_bounds[4], record->m_bounds[7], record))
        return true;
    if (crossesEdge(record->m_bounds[4], record->m_bounds[7], record->m_bounds[4], record->m_bounds[5], record))
        return true;
    if (g_line.start.x >= record->m_bounds[4] && record->m_bounds[6] >= g_line.start.x &&
        g_line.start.y >= record->m_bounds[5] && record->m_bounds[7] >= g_line.start.y)
        return true;
    return g_line.end.x >= record->m_bounds[4] && record->m_bounds[6] >= g_line.end.x &&
           g_line.end.y >= record->m_bounds[5] && record->m_bounds[7] >= g_line.end.y;
}

// 0x841cf0
// The group's debug drawing (0xafba20) clears a kind's count of records.
void RGE_Obstruction_Manager::clearDebugLines(int kind)
{
    m_debugLineCounts[kind] = 0;
}

// 0x841d10
// TODO(decomp): the blocks at +0x24 and +0x44, made with new[], are let go
// of with delete (the sized delete of one entry), as the executable has it.
bool RGE_Obstruction_Manager::shutdown()
{
    for (int i = 0; i < 4; i++)
        m_pool->release(m_edgeRecords[i]);
    if (m_tileFlagData != NULL)
        delete[] m_tileFlagData;
    if (m_tileFlags != NULL)
        delete[] m_tileFlags;
    if (m_pool != NULL)
        delete m_pool;
    if (unk_0x244 != NULL)
        delete[] unk_0x244;
    if (m_pather != NULL)
        delete m_pather;
    for (int i = 0; i < m_nodeCount; i++) {
        delete[] (char *)m_nodes[i].m_records;
        m_nodes[i].m_records = NULL;
    }
    if (m_nodes != NULL)
        delete[] m_nodes;
    reset();
    for (int i = 0; i < 8; i++) {
        delete m_debugLines[i];
        m_debugLines[i] = NULL;
        delete m_debugLineColors[i];
        m_debugLineColors[i] = NULL;
        m_debugLineCounts[i] = 0;
    }
    return true;
}

// 0x841e40
bool RGE_Obstruction_Manager::releaseObjectList(RGE_Static_Object *object)
{
    for (ObstructionRecord *record = object->m_obstructionList; record != NULL;) {
        ObstructionRecord *next = record->m_next;
        releaseRecord(record);
        record = next;
    }
    object->m_obstructionList = NULL;
    return true;
}

// 0x841e80
void RGE_Obstruction_Manager::releaseRecord(ObstructionRecord *record)
{
    if (record != NULL) {
        int index = record->m_nodeIndex;
        ObstructionNode *entry = &m_nodes[record->m_node];
        int count = entry->m_count;
        if (index + 1 < count) {
            entry->m_records[index] = entry->m_records[count - 1];
            entry->m_records[index]->m_nodeIndex = index;
            count = entry->m_count;
        }
        entry->m_count = count - 1;
        if (record->unk_0x7 == 0xed)
            unk_0x20--;
        m_pool->release(record);
    }
}

// 0x841ef0
// A rectangle's or a square's corners go through the map's ground (raised by
// `raise`); a circle's points are drawn from the object's place of the
// screen (its centre's place on the ground moved there), the halves of
// seven points raised, the octagon's first four only (its last four are
// kept as the ground has them).
// 0.898 (two attempts; drawing only): the calls, their arguments and the
// stores follow the executable's in order; it picks the type through a
// table of six (this build compares), keeps the result's true in a frame
// slot and the points in other slots (layout only). 0.988
// with the kinds drawn as nothing returning false in their case (the
// executable's table sends 0, 1, 4 and the default to one `return false`)
// and the result's flag volatile, as the executable keeps it in its frame
// byte and reads it at each return (lever cd; 0.932 without).
bool RGE_Obstruction_Manager::drawRecord(ObstructionRecord *record, int row, int color, int id, int raise)
{
    volatile bool drawn = true;
    RGE_Map *map = m_world->m_map;
    int x1, y1, x2, y2, x3, y3, x4, y4;
    switch (record->m_type) {
    case 0:
    case 1:
    case 4:
        return false;
    case 2:
    case 3:
        map->groundToScreen(record->m_bounds[0], record->m_bounds[1], &x1, &y1, 1);
        map->groundToScreen(record->m_bounds[0], record->m_bounds[3], &x2, &y2, 1);
        map->groundToScreen(record->m_bounds[2], record->m_bounds[3], &x3, &y3, 1);
        map->groundToScreen(record->m_bounds[2], record->m_bounds[1], &x4, &y4, 1);
        g_shapeRenderer->addFigure(1, row, x1, y1 + raise, x2, y2 + raise, x3, y3 + raise, x4, y4 + raise,
                                   11 - raise, color, id);
        return drawn;
    case 5: {
        float x = record->m_bounds[0];
        float y = record->m_bounds[1];
        short objectX, objectY;
        record->m_object->getScreenPlace(&objectX, &objectY);
        map->groundToScreen(x, y, &x1, &y1, 1);
        float radius = record->m_bounds[2];
        short dx = objectX - x1;
        float side = radius * 0.7071f;
        short dy = objectY - y1;
        if (radius < 0.125f) {
            map->groundToScreen(x, y - radius, &x1, &y1, 1);
            map->groundToScreen(side + x, y - side, &x2, &y2, 1);
            map->groundToScreen(radius + x, y, &x3, &y3, 1);
            map->groundToScreen(side + x, side + y, &x4, &y4, 1);
            DrawRecord *figure = g_shapeRenderer->addFigure(6, row, x1, y1 + raise, x2, y2 + raise, x3,
                                                                    y3 + raise, x4, y4 + raise, 11 - raise, color, id);
            if (figure == NULL)
                return false;
            map->groundToScreen(x, radius + y, &x1, &y1, 1);
            map->groundToScreen(x - side, side + y, &x2, &y2, 1);
            map->groundToScreen(x - radius, y, &x3, &y3, 1);
            map->groundToScreen(x - side, y - side, &x4, &y4, 1);
            figure->m_points[8] = x1;
            figure->m_points[9] = y1;
            figure->m_points[10] = x2;
            figure->m_points[11] = y2;
            figure->m_points[12] = x3;
            figure->m_points[13] = y3;
            figure->m_points[14] = x4;
            figure->m_points[15] = y4;
            return drawn;
        }
        float shortSide = radius * 0.5f;
        float longSide = radius * 0.866f;
        DrawRecord *figure = g_shapeRenderer->addFigure(7, row, 0, 0, 0, 0, 0, 0, 0, 0, 11 - raise, color, id);
        if (figure == NULL)
            return false;
        map->groundToScreen(x, y - radius, &x1, &y1, 1);
        map->groundToScreen(shortSide + x, y - longSide, &x2, &y2, 1);
        map->groundToScreen(longSide + x, y - shortSide, &x3, &y3, 1);
        map->groundToScreen(radius + x, y, &x4, &y4, 1);
        dy += (short)raise;
        figure->m_points[0] = x1 + dx;
        figure->m_points[8] = y1 + dy;
        figure->m_points[1] = x2 + dx;
        figure->m_points[9] = y2 + dy;
        figure->m_points[2] = x3 + dx;
        figure->m_points[10] = y3 + dy;
        figure->m_points[3] = x4 + dx;
        figure->m_points[11] = y4 + dy;
        map->groundToScreen(longSide + x, shortSide + y, &x2, &y2, 1);
        map->groundToScreen(shortSide + x, longSide + y, &x3, &y3, 1);
        map->groundToScreen(x, radius + y, &x4, &y4, 1);
        figure->m_points[4] = x2 + dx;
        figure->m_points[12] = y2 + dy;
        figure->m_points[5] = x3 + dx;
        figure->m_points[13] = y3 + dy;
        figure->m_points[6] = x4 + dx;
        figure->m_pointCount = 6;
        figure->m_points[14] = y4 + dy;
        figure = g_shapeRenderer->addFigure(7, row, 0, 0, 0, 0, 0, 0, 0, 0, 11 - raise, color, id);
        if (figure == NULL)
            return false;
        figure->m_points[0] = x1 + dx;
        figure->m_points[8] = y1 + dy;
        figure->m_points[6] = x4 + dx;
        figure->m_points[14] = y4 + dy;
        map->groundToScreen(x - shortSide, y - longSide, &x2, &y2, 1);
        map->groundToScreen(x - longSide, y - shortSide, &x3, &y3, 1);
        map->groundToScreen(x - radius, y, &x4, &y4, 1);
        figure->m_points[1] = x2 + dx;
        figure->m_points[9] = y2 + dy;
        figure->m_points[2] = x3 + dx;
        figure->m_points[10] = y3 + dy;
        figure->m_points[3] = x4 + dx;
        figure->m_points[11] = y4 + dy;
        map->groundToScreen(x - longSide, shortSide + y, &x1, &y1, 1);
        map->groundToScreen(x - shortSide, longSide + y, &x2, &y2, 1);
        figure->m_points[4] = x1 + dx;
        figure->m_points[12] = y1 + dy;
        figure->m_points[5] = x2 + dx;
        figure->m_points[13] = y2 + dy;
        figure->m_pointCount = 6;
        return drawn;
    }
    }
    return false;
}

// 0x842740
void ObstructionPool::release(ObstructionRecord *record)
{
    record->m_next = m_free;
    m_available++;
    m_free = record;
}

// 0x842760
ObstructionRecord *ObstructionPool::take()
{
    if (m_available == 0)
        addBlock(m_growBy);
    ObstructionRecord *record = m_free;
    if (record != NULL) {
        m_free = record->m_next;
        m_available--;
        return record;
    }
    record = &m_blocks[m_block][m_index];
    m_available--;
    m_index++;
    if (m_index == m_blockSizes[m_block]) {
        m_block++;
        m_index = 0;
        if (m_block == m_blockCount)
            m_block = -1;
    }
    return record;
}

// 0x8427c0
unsigned int RGE_Obstruction_Manager::getGroundKinds(short restriction, const char *file, int line)
{
    return m_world->m_terrainRestrictionKinds[restriction];
}

// 0x8427e0
bool RGE_Obstruction_Manager::setUp(BaseWorld *world)
{
    m_world = world;
    m_width = world->m_map->m_width;
    m_height = world->m_map->m_height;
    m_widthF = (float)m_width;
    m_heightF = (float)m_height;
    m_tileFlagData = new unsigned int[m_width * m_height];
    m_tileFlags = new unsigned int *[m_height];
    for (int y = 0; y < m_height; y++)
        m_tileFlags[y] = &m_tileFlagData[m_width * y];
    clearBytes(m_tileFlagData, m_width * m_height * sizeof(unsigned int));
    int records = (int)((float)(m_width * m_height) * 0.25f);
    m_pool = new ObstructionPool(records, records / 2);
    int size = 0x1000;
    int longer = m_width < m_height ? m_height : m_width;
    while (size > longer * 2)
        size >>= 1;
    m_levelCount = 0;
    int count = 1;
    m_nodeCount = 0;
    if (size >= 8) {
        int nodes = 0;
        int levels = 0;
        for (int areaSize = size; areaSize >= 8; areaSize >>= 1) {
            nodes += count;
            levels++;
            count <<= 2;
        }
        m_levelCount = levels;
        m_nodeCount = nodes;
    }
    m_nodes = new ObstructionNode[m_nodeCount];
    clearBytes(m_nodes, m_nodeCount * sizeof(ObstructionNode));
    int levelNodes = 1;
    int first = 0;
    int level;
    for (level = 0; level < m_levelCount; level++) {
        m_levels[level].m_level = level;
        m_levels[level].m_shift = m_levelCount - level + 2;
        m_levels[level].m_areaSize = size >> level;
        m_levels[level].m_firstNode = first;
        m_levels[level].m_nodes = &m_nodes[first];
        first += levelNodes;
        levelNodes <<= 2;
    }
    for (; level < 8; level++) {
        m_levels[level].m_level = -1;
        m_levels[level].m_shift = -1;
        m_levels[level].m_areaSize = 0;
        m_levels[level].m_firstNode = -1;
        m_levels[level].m_nodes = NULL;
    }
    for (int i = 0; i < 0x40; i++) {
        int fit = m_levelCount - 1;
        for (int rest = i; rest > 0; rest >>= 1)
            fit--;
        if (fit < 0)
            fit = -1;
        m_levelOfSize[i] = fit;
    }
    unk_0x248 = 0x10;
    unk_0x244 = new ObstructionDebugLine[0x10];
    clearBytes(unk_0x244, unk_0x248 * sizeof(ObstructionDebugLine));
    m_pather = new ShortPathFinder(this);
    m_ready = true;
    for (int i = 0; i < 4; i++)
        m_edgeRecords[i] = m_pool->take();
    return true;
}

// 0x842b80
void ObstructionPool::addBlock(int size)
{
    int block = m_blockCount;
    if (block == m_blockCapacity) {
        reserveBlocks(block + 4);
        block = m_blockCount;
    }
    m_blockCount = block + 1;
    m_blockSizes[block] = size;
    m_blocks[block] = new ObstructionRecord[size];
    m_total += size;
    m_available += size;
    if (m_block == -1) {
        m_block = block;
        m_index = 0;
    }
}

// 0x842bf0
bool RGE_Obstruction_Manager::setGroundKinds()
{
    RGE_Map *map = m_world->m_map;
    for (int y = 0; y < m_height; y++) {
        RGE_Tile *tile = map->m_tileRows[y];
        unsigned int *flags = m_tileFlags[y];
        for (int x = 0; x < m_width; x++) {
            int ground = g_terrains[tile->m_terrain].pointer->m_flags;
            unsigned int kind = 0;
            if (ground != 0) {
                if ((ground & 7) != 0)
                    kind = 1;
                else if ((ground & 0x18) != 0)
                    kind = 2;
                else
                    kind = ((unsigned char)ground >> 3) & 4;
            }
            flags[x] = (flags[x] & 0xffffff00) | kind;
            tile++;
        }
    }
    return true;
}

// 0x842ca0
static bool segmentsIntersect(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4)
{
    if (turn(x1, y1, x2, y2, x3, y3) * turn(x1, y1, x2, y2, x4, y4) <= 0.0f &&
        turn(x3, y3, x4, y4, x1, y1) * turn(x3, y3, x4, y4, x2, y2) <= 0.0f)
        return true;
    return false;
}

// 0x842f70
void RGE_Obstruction_Manager::setRecordFlags(RGE_Static_Object *object, unsigned char flags)
{
    ObstructionRecord *record = object->m_obstruction;
    if (record != NULL)
        record->m_flags = (record->m_flags & 0xf) | flags;
}

// 0x842f90
bool RGE_Obstruction_Manager::addCrossing(ObstructionRecord *record, const float *place)
{
    int index = *m_crossingCount;
    if (index >= m_crossingCapacity)
        return false;
    m_crossings[index].m_record = record;
    m_crossings[index].m_id = record->m_id;
    m_crossings[index].m_x = place[0];
    m_crossings[index].m_y = place[1];
    *m_crossingCount = index + 1;
    return true;
}

// 0x843000
bool RGE_Obstruction_Manager::clearTiles(int left, int top, int right, int bottom, RGE_Static_Object *object)
{
    ClampTo(left, 0, m_width - 1);
    ClampTo(right, 0, m_width - 1);
    ClampTo(top, 0, m_height - 1);
    ClampTo(bottom, 0, m_height - 1);
    for (int y = top; y <= bottom; y++) {
        for (int x = left; x <= right; x++)
            m_tileFlags[y][x] &= 0xff;
    }
    if (m_changeCallback != NULL)
        m_changeCallback(m_changeContext, left, top, right, bottom);
    return true;
}

// 0x8430e0
bool RGE_Obstruction_Manager::removeObject(RGE_Static_Object *object)
{
    RGE_Master_Static_Object *master = object->m_master;
    int type = master->m_obstructionType;
    if (type == 0)
        return false;
    if (type == 10) {
        int left = (int)(object->m_x - master->m_radiusX);
        int top = (int)(object->m_y - master->m_radiusY);
        int right = (int)(master->m_radiusX + object->m_x - 0.01f);
        int bottom = (int)(master->m_radiusY + object->m_y - 0.01f);
        m_world->m_map->clearTileFlags(left, top, right, bottom);
        master = object->m_master;
        type = 2;
    } else if (type > 2) {
        goto record;
    }
    {
        int left = (int)(object->m_x - master->m_radiusX);
        int top = (int)(object->m_y - master->m_radiusY);
        int right = (int)(master->m_radiusX + object->m_x - 0.001f);
        int bottom = (int)(master->m_radiusY + object->m_y - 0.001f);
        clearTiles(left, top, right, bottom, object);
    }
    if (type == 1)
        return true;
record:
    if (object->m_obstruction != NULL) {
        releaseRecord(object->m_obstruction);
        object->m_obstruction = NULL;
        return true;
    }
    return false;
}

// 0x843200
// 0.79: the stores, the calls and their order match; the executable clears
// the levels sixteen bytes at a time (movups), where this compiler calls
// memset (two attempts, as the constructor).
void RGE_Obstruction_Manager::reset()
{
    m_ready = false;
    m_world = NULL;
    m_width = 0;
    m_height = 0;
    m_widthF = 0.0f;
    m_heightF = 0.0f;
    m_tileRecordCount = 0;
    unk_0x20 = 0;
    m_tileFlagData = NULL;
    m_tileFlags = NULL;
    m_pool = NULL;
    m_levelCount = 0;
    m_nodes = NULL;
    m_nodeCount = 0;
    for (int i = 0; i < 0x40; i++)
        m_levelOfSize[i] = 0;
    memset(m_levels, 0, sizeof(m_levels));
    unk_0x244 = NULL;
    unk_0x248 = 0;
    m_pather = NULL;
    setIgnoredObjects(0, 0, 0);
    setCrossingBuffer(0, 0, 0);
    setGrowBounds(0, 0.0f);
    for (int i = 0; i < 8; i++) {
        if (m_debugLines[i] == NULL)
            m_debugLines[i] = new ObstructionDebugLine[0x400];
        if (m_debugLineColors[i] == NULL)
            m_debugLineColors[i] = new int[0x400];
        m_debugLineCounts[i] = 0;
    }
    m_tileRecords = NULL;
    m_changeCallback = NULL;
    m_changeContext = NULL;
    unk_0x238 = 0;
    unk_0x23c = 0;
    unk_0x84 = 0;
    g_lineTop = 0.0f;
    g_lineBottom = 0.0f;
    g_lineLeft = 0.0f;
    g_lineRight = 0.0f;
    g_boxTop = 0.0f;
    g_boxBottom = 0.0f;
    g_boxLeft = 0.0f;
    g_boxRight = 0.0f;
    g_line.start.x = 0.0f;
    g_line.start.y = 0.0f;
    g_line.end.x = 0.0f;
    g_line.end.y = 0.0f;
}

// 0x8433b0
void RGE_Obstruction_Manager::unmarkTiles()
{
    ObstructionRecord *record = m_tileRecords;
    while (record != NULL) {
        unsigned int tile = record->m_id;
        m_tileFlags[tile & 0xfff][(tile >> 12) & 0xfff] ^= 0x80;
        ObstructionRecord *next = record->m_next;
        releaseRecord(record);
        m_tileRecordCount--;
        record = next;
    }
    m_tileRecords = NULL;
}

// 0x843410
void RGE_Obstruction_Manager::setGrowBounds(char flag, float value)
{
    m_growBoundsEnabled = flag;
    m_growDistance = value;
}

// 0x843430
void RGE_Obstruction_Manager::setCrossingBuffer(ObstructionCrossing *crossings, int *crossingCount, int crossingCapacity)
{
    m_crossings = crossings;
    m_crossingCount = crossingCount;
    m_crossingCapacity = crossingCapacity;
}

// 0x843460
// Same 1.000 with each choice a ternary in the executable's
// sense and the count's before the list's.
void RGE_Obstruction_Manager::setIgnoredObjects(char on, const int *ids, int count)
{
    char set = ids == NULL ? 0 : on;
    set = count <= 0 ? 0 : set;
    m_isIgnoring = set;
    count = set == 0 ? 0 : count;
    ids = set == 0 ? NULL : ids;
    m_ignoredIds = ids;
    m_ignoredCount = count;
}

// 0x8434b0
void ObstructionPool::reserveBlocks(int capacity)
{
    if (capacity < m_blockCapacity)
        return;
    ObstructionRecord **blocks = new ObstructionRecord *[capacity];
    for (int i = 0; i < capacity; i++)
        blocks[i] = NULL;
    int *sizes = new int[capacity];
    for (int i = 0; i < capacity; i++)
        sizes[i] = 0;
    if (m_blocks != NULL) {
        for (int i = 0; i < m_blockCount; i++) {
            blocks[i] = m_blocks[i];
            sizes[i] = m_blockSizes[i];
        }
        delete[] m_blocks;
        delete[] m_blockSizes;
    }
    m_blocks = blocks;
    m_blockSizes = sizes;
    m_blockCapacity = capacity;
}

// 0x843590
void RGE_Obstruction_Manager::setChangeCallback(void (*callback)(TerrainRegionMaps *, int, int, int, int),
                                                TerrainRegionMaps *context)
{
    m_changeCallback = callback;
    m_changeContext = context;
}

// 0x8435b0
// 0.870 with the full-entry test first (ifflip).
// 0.840, scheduling and frame slots (two attempts): the calls, their
// arguments, the tests and the stores are the executable's in order; it
// converts all of a call's floats before pushing them and keeps the type,
// the class and the record in the frame, where this build interleaves the
// conversions with the pushes and keeps them in registers.
bool RGE_Obstruction_Manager::placeObject(RGE_Static_Object *object)
{
    RGE_Master_Static_Object *master = object->m_master;
    ObstructionRecord *record = object->m_obstruction;
    int type = master->m_obstructionType;
    int obstructionClass = master->m_obstructionClass;
    if (type == 0 || obstructionClass == 0)
        return false;
    if (type == 10) {
        if (record == NULL) {
            float x = object->m_x;
            float y = object->m_y;
            m_world->m_map->markFootprint((int)x, (int)y, (int)(x - master->m_radiusX), (int)(y - master->m_radiusY),
                                          (int)(master->m_radiusX + x - 0.01f),
                                          (int)(master->m_radiusY + y - 0.01f));
            master = object->m_master;
        }
        type = 2;
    } else if (type > 2) {
        goto record;
    }
    markTiles((int)(object->m_x - master->m_radiusX), (int)(object->m_y - master->m_radiusY),
              (int)(object->m_x + master->m_radiusX - 0.001f), (int)(object->m_y + master->m_radiusY - 0.001f),
              obstructionClass, object->m_owner->m_index, object);
    if (type == 1)
        return true;
record:
    int node;
    int index;
    if (record == NULL) {
        record = m_pool->take();
        object->m_obstruction = record;
        node = -1;
        index = -1;
        record->unk_0x5 = 0;
        record->m_flags = 1;
        record->m_object = object;
        record->unk_0x7 = 0;
        record->m_next = NULL;
        record->m_id = object->m_id;
        record->m_type = 0;
    } else {
        node = record->m_node;
        index = record->m_nodeIndex;
    }
    master = object->m_master;
    float left = object->m_x - master->m_radiusX;
    float right = object->m_x + master->m_radiusX;
    float bottom = object->m_y + master->m_radiusY;
    float top = object->m_y - master->m_radiusY;
    int tileLeft = (int)left;
    int tileTop = (int)top;
    int tileRight = (int)(right - 0.000001f);
    int tileBottom = (int)(bottom - 0.000001f);
    ClampTo(tileLeft, 0, m_width - 1);
    ClampTo(tileTop, 0, m_height - 1);
    ClampTo(tileRight, 0, m_width - 1);
    ClampTo(tileBottom, 0, m_height - 1);
    int levelX = m_levelOfSize[(tileRight ^ tileLeft) >> 3];
    int levelY = m_levelOfSize[(tileBottom ^ tileTop) >> 3];
    int level = levelY >= levelX ? levelX : levelY;
    int shift = m_levels[level].m_shift;
    int newNode = ((tileTop >> shift) << m_levels[level].m_level) + (tileLeft >> shift) + m_levels[level].m_firstNode;
    if (newNode != node) {
        if (node >= 0) {
            ObstructionNode *nodes = m_nodes;
            int last = nodes[node].m_count;
            if (index + 1 < nodes[node].m_count) {
                nodes[node].m_records[index] = nodes[node].m_records[last - 1];
                nodes[node].m_records[index]->m_nodeIndex = index;
            }
            nodes[node].m_count--;
        }
        ObstructionNode *entry = &m_nodes[newNode];
        if (entry->m_count >= entry->m_capacity) {
            entry->m_capacity += 16;
            ObstructionRecord **records = new ObstructionRecord *[entry->m_capacity];
            if (entry->m_records != NULL) {
                if (entry->m_count > 0)
                    memcpy_s(records, entry->m_capacity * sizeof(ObstructionRecord *), entry->m_records,
                             entry->m_count * sizeof(ObstructionRecord *));
                delete[] entry->m_records;
            }
            index = entry->m_count;
            entry->m_records = records;
            entry->m_count = index + 1;
            records[index] = record;
        } else {
            index = entry->m_count++;
            entry->m_records[index] = record;
        }
    }
    if (record->m_type != type) {
        if (type == 2 || type == 3)
            record->unk_0x1c = 0x3020100;
        else if (type == 5)
            record->unk_0x1c = 0x7060504;
    }
    record->m_type = (unsigned char)type;
    record->m_node = newNode;
    record->m_nodeIndex = index;
    switch (type) {
    case 2:
        record->m_shape = 3;
        break;
    case 3:
        record->m_shape = 2;
        break;
    case 5:
        record->m_shape = 2;
        record->m_bounds[0] = object->m_x;
        record->m_bounds[1] = object->m_y;
        record->m_bounds[2] = object->m_master->m_radiusX;
        record->m_bounds[3] = record->m_bounds[2] * record->m_bounds[2];
        record->m_bounds[4] = left;
        record->m_bounds[5] = top;
        record->m_bounds[6] = right;
        record->m_bounds[7] = bottom;
        return true;
    default:
        return false;
    }
    record->m_bounds[0] = left;
    record->m_bounds[1] = top;
    record->m_bounds[2] = right;
    record->m_bounds[3] = bottom;
    return true;
}

// 0x843a50
// The records of the map's edges take the tile of the crossing; the
// rectangle's diagonal (its first corner to the second) is what is crossed
// with the edge, not the line searched. The top edge's ends are (0, 0) and
// (height, 0): the map's height where its width would be (kept).
void RGE_Obstruction_Manager::addEdgeRecords(float left, float top, float right, float bottom, int *count,
                                             ObstructionRecord **found, int capacity)
{
    float hitX;
    float hitY;
    if (left < 0.0f) {
        lineIntersection(left, top, right, bottom, 0.0f, 0.0f, 0.0f, m_heightF, &hitX, &hitY);
        int tileX = (int)hitX;
        ObstructionRecord *record = m_edgeRecords[0];
        record->unk_0x5 = 0;
        record->m_flags = 1;
        record->m_object = NULL;
        record->unk_0x7 = 0xed;
        int tileY = (int)hitY;
        record->m_next = NULL;
        record->m_type = 3;
        record->unk_0x1c = 0x3020100;
        record->m_shape = 2;
        record->m_id = ((tileX | 0xfffff000) << 12) | tileY;
        record->m_bounds[0] = (float)tileX;
        record->m_bounds[1] = (float)tileY;
        record->m_bounds[2] = (float)tileX + 1.0f;
        record->m_bounds[3] = (float)tileY + 1.0f;
        found[*count] = record;
        (*count)++;
        if (*count >= capacity)
            return;
    }
    if (top < 0.0f) {
        lineIntersection(left, top, right, bottom, 0.0f, 0.0f, m_heightF, 0.0f, &hitX, &hitY);
        int tileX = (int)hitX;
        ObstructionRecord *record = m_edgeRecords[1];
        record->unk_0x5 = 0;
        record->m_flags = 1;
        record->m_object = NULL;
        record->unk_0x7 = 0xed;
        int tileY = (int)hitY;
        record->m_next = NULL;
        record->m_type = 3;
        record->unk_0x1c = 0x3020100;
        record->m_shape = 2;
        record->m_id = ((tileX | 0xfffff000) << 12) | tileY;
        record->m_bounds[0] = (float)tileX;
        record->m_bounds[1] = (float)tileY;
        record->m_bounds[2] = (float)tileX + 1.0f;
        record->m_bounds[3] = (float)tileY + 1.0f;
        found[*count] = record;
        (*count)++;
        if (*count >= capacity)
            return;
    }
    if (right > m_widthF) {
        lineIntersection(left, top, right, bottom, m_widthF, 0.0f, m_widthF, m_heightF, &hitX, &hitY);
        int tileX = (int)hitX;
        ObstructionRecord *record = m_edgeRecords[2];
        record->unk_0x5 = 0;
        record->m_flags = 1;
        record->m_object = NULL;
        record->unk_0x7 = 0xed;
        int tileY = (int)hitY;
        record->m_next = NULL;
        record->m_type = 3;
        record->unk_0x1c = 0x3020100;
        record->m_shape = 2;
        record->m_id = ((tileX | 0xfffff000) << 12) | tileY;
        record->m_bounds[0] = (float)tileX;
        record->m_bounds[1] = (float)tileY;
        record->m_bounds[2] = (float)tileX + 1.0f;
        record->m_bounds[3] = (float)tileY + 1.0f;
        found[*count] = record;
        (*count)++;
        if (*count >= capacity)
            return;
    }
    if (bottom > m_heightF) {
        lineIntersection(left, top, right, bottom, 0.0f, m_heightF, m_widthF, m_heightF, &hitX, &hitY);
        int tileX = (int)hitX;
        ObstructionRecord *record = m_edgeRecords[3];
        record->unk_0x5 = 0;
        record->m_flags = 1;
        record->m_object = NULL;
        record->unk_0x7 = 0xed;
        int tileY = (int)hitY;
        record->m_next = NULL;
        record->m_type = 3;
        record->unk_0x1c = 0x3020100;
        record->m_shape = 2;
        record->m_id = ((tileX | 0xfffff000) << 12) | tileY;
        record->m_bounds[0] = (float)tileX;
        record->m_bounds[1] = (float)tileY;
        record->m_bounds[2] = (float)tileX + 1.0f;
        record->m_bounds[3] = (float)tileY + 1.0f;
        found[*count] = record;
        (*count)++;
    }
}

// 0x843e80
static void lineIntersection(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4,
                             float *x, float *y)
{
    float along = ((y1 - y3) * (x4 - x3) - (x1 - x3) * (y4 - y3)) / ((x2 - x1) * (y4 - y3) - (y2 - y1) * (x4 - x3));
    *x = (x2 - x1) * along + x1;
    *y = (y2 - y1) * along + y1;
}

// 0x843f30
void installObstructionManagerOptions(CommandLine *commandLine)
{
    commandLine->addCategory(&s_commandLineOptions);
}
