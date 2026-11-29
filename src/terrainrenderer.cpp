// terrainrenderer.cpp: the terrain's renderer of a view and its mesh
// (terrainrenderer.h).
//
// Written here: the mesh's constructor (0x8571e0), destructor (0x857d70),
// setup (0x85b960) and what they call (0x8582c0, 0x8586f0, 0x858ba0,
// 0x85beb0, 0x85c170, 0x85c380, 0x85c5e0); the renderer's constructor
// (0x857730), destructor (0x857fc0), slots 0 and 1 (0x85b110, 0x85acc0),
// setup (0x85b4f0) and the fill of the terrain surface (0x8586c0), its
// rectangle (0x85df10); the terrain's draw (0x85d480) and all it calls: the
// mesh brought up to date with the map (0x85ec60: the ground, the vertices,
// the index buffers, the blocks' blend pieces, the lighting, the water and
// visibility textures, the town areas' outlines) and drawn through the
// effects (0x85d870, 0x85c9d0, 0x85d9f0). Not reconstructed yet: the rest
// from about 0x8569b0 to 0x85fee0, among them the mesh's slots 1 and 2.
// The standard library's instances among them (the vectors' resize and
// reserve, make_unique, the copies and destructions of ranges) come from
// the templates.

#include "terrainrenderer.h"
#include "x87.h"
#include "keptoutofline.h"

#include <math.h>
#include <string.h>

#include <algorithm>

#include "engine/core/clamp.h"
#include "engine/core/errors.h"
#include "engine/core/mersennetwister.h"
#include "engine/strings/strings.h"
#include "Decomp/Placeholders.h"
#include "fpscontrol.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/world/worldplayer.h"
#include "map.h"
#include "pauserequest.h"
#include "tchat.h"
#include "terrain.h"
#include "view.h"

static const float PI = 3.1415927f;

// String's formatting constructors as the executable calls them in the
// commands' and keys' handlers: out of line (copies the compiler kept in
// game/basegame.cpp's code, 0x53e090 with one argument and 0x53e030 with
// two), where this build would expand them. The same constructors, called.
struct OutOfLineText : String {
    __declspec(noinline) OutOfLineText(const char *format, FormatArgument a0) : String(format, a0) {}
    __declspec(noinline) OutOfLineText(const char *format, FormatArgument a0, FormatArgument a1)
        : String(format, a0, a1)
    {
    }
};

// A vertex of the mesh (0x28 bytes): where it is, its normal and two
// texture coordinates.
struct TerrainVertex {
    float x, y, z;
    D3DXVECTOR3 normal;
    float u0, v0;
    float u1, v1;
};

// Their declaration (0xab1ef4).
static D3DVERTEXELEMENT9 s_terrainVertexElements[] = {
    {0, 0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0},
    {0, 12, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, 0},
    {0, 24, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0},
    {0, 32, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 1},
    D3DDECL_END()};

// The side of a block of the mesh, in tiles (0xab1f20).
int s_chunkSize = 20;

// A tile's eight neighbours (0xab1f90).
static const struct {
    int dx;
    int dy;
} s_neighbours[8] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}, {0, -1}, {1, 0}, {0, 1}, {-1, 0}};

// A tile's eight neighbours and the bit of each in the borders of a blend
// (0xab1f28; the bits view.cpp's masks, g_blendMaskIndices, are made for). In
// the executable's order (datascan2.py), corners then sides clockwise
// from the top left; the third, fourth and last four entries in another
// order would give the borders other bits.
static const struct {
    int dx;
    int dy;
    unsigned char bit;
} s_blendNeighbours[8] = {{-1, -1, 1}, {1, -1, 2}, {1, 1, 4}, {-1, 1, 8},
                          {0, -1, 16}, {1, 0, 32}, {0, 1, 64}, {-1, 0, 128}};

// The blend texture of a terrain over another, by the draw classes of the
// one blended over and of the one blending (0xab4bb0).
static const int s_blendOfClasses[8][8] = {
    {2, 3, 2, 1, 1, 6, 5, 4}, {3, 3, 3, 1, 1, 6, 5, 4}, {2, 3, 2, 1, 1, 6, 1, 4}, {1, 1, 1, 0, 7, 6, 5, 4},
    {1, 1, 1, 7, 7, 6, 5, 4}, {6, 6, 6, 6, 6, 6, 5, 4}, {5, 5, 1, 5, 5, 5, 5, 4}, {4, 3, 4, 4, 4, 4, 4, 4},
};

// A tile a terrain blends over: its place and which of its neighbours are of
// the terrain (s_blendNeighbours' bits). 0xc bytes.
struct BlendedTile {
    int x;
    int y;
    unsigned char borders;
};

// The views' shared state (view.cpp): the frame of tiles they show, the
// blend masks of each combination of borders (four cells of the blend
// textures, 0xff after the last), and the outlined areas (the town areas).
extern int g_viewFrame[4];
extern void *g_blendMaskIndices;
extern int g_outlinedAreaCount;
extern TileRect g_outlinedAreas[18];

// The edges' cross product, by value (D3DXVec3Cross is inline in D3DX's
// header).
static inline D3DXVECTOR3 cross(const D3DXVECTOR3 &first, const D3DXVECTOR3 &second)
{
    D3DXVECTOR3 product;
    D3DXVec3Cross(&product, &first, &second);
    return product;
}

// A number from min up to max of the generator's 32 bits.
static inline float randomRange(MersenneTwister &random, float min, float max)
{
    return (max - min) * ((float)random.next() / 4294967296.0f) + min;
}

// Defined here.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }
// The same, the result kept const: the executable copies it out (0x430920)
// rather than moving it.
#define RESULT_CHECK_COPY(expression)          \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// 0x8571e0
// 0.938: the stores, calls and tests match in order; the executable counts
// one more unwinding state in the member at +0x36c (what it holds besides
// its list is not known) and keeps the locals in other frame slots.
TerrainMesh::TerrainMesh(Result *result)
{
    m_drawnOutlineCount = 0;
    m_heightScale = sqrtf(2.0f) * tanf(PI / 180.0f * 30.0f) * 0.5f;
    m_lightingHeightScale = sqrtf(2.0f) * tanf(PI / 180.0f * 50.0f) * 0.5f;
    TDrawSystem *drawSystem = g_game->draw_system;
    *result = drawSystem->LoadEffect("Terrain", &m_terrainEffect);
    if (result->failure)
        return;
    *result = drawSystem->LoadEffect("Water", &m_waterEffect);
    if (result->failure)
        return;
    *result = loadBlendTextures();
    if (result->failure)
        return;
    *result = loadWaterTextures();
    if (result->failure)
        return;
    makeBlendCells();
    for (int i = 0; i < 18; i++) {
        m_drawnOutlines[i].m_left = 0;
        m_drawnOutlines[i].m_top = 0;
        m_drawnOutlines[i].m_right = 0;
        m_drawnOutlines[i].m_bottom = 0;
    }
}

// 0x857730
// Same 1.000, order 0.925: the compiler zeroes the view's rectangle (a
// struct here) before +0x20 to +0x2c, where the executable's (exact with an
// array of six words) does it after them.
TerrainRenderer::TerrainRenderer()
{
    m_drawSystem = g_game->draw_system;
}

// The structures' implicit constructors and destructors the compiler kept
// out of line (the pieces' new, the blocks' resize, the index buffers'
// make_unique, the unwinding of the mesh's constructor).

// 0x8570a0
KEPT_OUT_OF_LINE_CALLED(TerrainMeshPiece::TerrainMeshPiece);

// 0x857110
KEPT_OUT_OF_LINE_CALLED(TerrainMeshChunk::TerrainMeshChunk);

// 0x857180
KEPT_OUT_OF_LINE_CALLED(TerrainMeshIndexBuffer::TerrainMeshIndexBuffer);

// 0x8577d0
KEPT_OUT_OF_LINE_CALLED(TerrainHeightGrid::~TerrainHeightGrid);

// 0x857820
KEPT_OUT_OF_LINE_CALLED(TerrainNormalGrid::~TerrainNormalGrid);

// 0x857cb0
KEPT_OUT_OF_LINE_CALLED(TerrainMeshGround::~TerrainMeshGround);

// 0x857d20
KEPT_OUT_OF_LINE_CALLED(TerrainMeshIndexBuffer::~TerrainMeshIndexBuffer);

// 0x857d70, 0x858260 (deleting)
TerrainMesh::~TerrainMesh()
{
    deleteChunks();
    if (m_light != NULL)
        delete[] m_light;
    m_light = NULL;
}

// 0x857fc0
TerrainRenderer::~TerrainRenderer()
{
}

// 0x858290
// The device is back: the two effects are told.
void TerrainMesh::AcquireResources()
{
    m_terrainEffect->OnResetDevice();
    m_waterEffect->OnResetDevice();
}

// 0x8582c0
Result TerrainMesh::makeVertexBuffer()
{
    m_vertexCount = m_mapHeight * m_mapWidth * 4;
    if (FAILED(g_device->CreateVertexBuffer(m_vertexCount * sizeof(TerrainVertex),
                                           g_vertexBufferUsage | D3DUSAGE_WRITEONLY, 0, D3DPOOL_MANAGED,
                                           m_vertexBuffer.getFillAddress(), NULL)))
        return Result(0, "", 0, "Failed to create vertex buffer");
    if (FAILED(g_device->CreateVertexDeclaration(s_terrainVertexElements, m_vertexDeclaration.getFillAddress())))
        return Result(0, "", 0, "Failed to create vertex declaration");
    return Result();
}

// 0x858430
// The order of a block's pieces: by draw level, then blend texture, then
// terrain (std::sort's predicate).
static bool comparePieces(const TerrainMeshPiece *piece, const TerrainMeshPiece *other)
{
    if (piece == NULL || other == NULL)
        return false;
    return ((piece->m_drawLevel << 8 | piece->m_blend) << 8 | piece->m_terrain)
           < ((other->m_drawLevel << 8 | other->m_blend) << 8 | other->m_terrain);
}

// 0x858470
// 0.847 (the two starting values computed then replaced, the
// executable's two cmove; a ternary in
// the executable's sense, lever mm) for the frame and the loop's registers: the executable reads the
// width of what the players see anew for each column and keeps the counts
// in other slots; the loads, the tests and the mix are the same.
// Over every tile of what the players see: the tiles the view's player sees
// and has explored counted (the low halves) and the sums of their columns
// and rows (the high halves), and the bits it sees mixed into a running
// number that starts from the map's visible and fog flags.
// `visibleCount` declared at the top (declup.py: 0.856).
unsigned int TerrainRenderer::computeSeenHash(unsigned int *explored)
{
    int visibleCount = 0;
    RGE_Map *map = g_game->world->m_map;
    UnifiedVisibleMap *seen = map->m_unifiedVisMap;
    WorldPlayer *player = m_view->m_player;
    unsigned int exploredBits = player->m_exploredBits;
    unsigned int visibleBits = player->m_visibleBits;
    unsigned int visibleHalf = 0xffff0000;
    if (map->m_mapVisibleFlag == 0)
        visibleHalf = 0;
    unsigned int mix = visibleHalf | 0xffff;
    if (map->m_fogFlag == 0)
        mix = visibleHalf;
    unsigned int exploredCount = 0;
    unsigned int exploredSum = 0;
    int visibleSum = 0;
    for (int y = 0; y < seen->m_height; y++) {
        for (int x = 0; x < seen->m_width; x++) {
            unsigned int bits = g_unifiedVisMapRows[y][x];
            unsigned int visible = bits & visibleBits;
            mix = mix >> 31 ^ mix * 2 ^ visible;
            if ((bits & exploredBits) != 0) {
                exploredCount++;
                exploredSum += y + x;
            }
            if (visible != 0) {
                visibleCount++;
                visibleSum += y + x;
            }
        }
    }
    *explored = visibleSum << 16 | exploredSum;
    return (visibleCount << 16 | exploredCount) ^ mix;
}

// 0x8585b0
void TerrainMesh::setUpIfMapChanged()
{
    if (m_map != g_game->world->m_map || m_map->m_width != m_mapWidth || m_map->m_height != m_mapHeight)
        FatalOnFailure(setUp());
}

// 0x8586c0
void TerrainRenderer::clearRect(const RECT *rect, unsigned int color)
{
    g_device->ColorFill(m_drawSystem->m_terrainSurface->m_surface, rect, 0xff000000);
}

// 0x8586f0
// Each cell of the blend textures' 8 by 8 grid that the table names (-1 for
// none) gets its corners: an eighth of the texture a column and a row.
// The cells are cleared byte by byte: the compiler makes that loop the
// executable's inline rep stosd (memset is a call).
void TerrainMesh::makeBlendCells()
{
    int cells[64] = {
        16, 0,  1,  2,  -1, -1, 3,  17,
        4,  -1, -1, -1, 20, -1, -1, -1,
        5,  -1, 30, -1, 26, -1, 27, -1,
        6,  -1, -1, -1, -1, -1, -1, 8,
        -1, 21, 29, -1, 22, 23, -1, 9,
        -1, -1, -1, -1, 24, 25, -1, 10,
        7,  -1, 28, -1, -1, -1, -1, 11,
        18, -1, -1, 12, 13, 14, 15, 19,
    };
    unsigned char *byte = reinterpret_cast<unsigned char *>(m_blendCells);
    for (unsigned int i = 0; i < sizeof(m_blendCells); i++)
        byte[i] = 0;
    for (int row = 0; row < 8; row++) {
        for (int column = 0; column < 8; column++) {
            int cell = cells[row * 8 + column];
            if (cell >= 0) {
                m_blendCells[cell].u0 = (float)column / 8.0f;
                m_blendCells[cell].v0 = (float)row / 8.0f;
                m_blendCells[cell].u1 = (float)(column + 1) / 8.0f;
                m_blendCells[cell].v1 = (float)(row + 1) / 8.0f;
            }
        }
    }
}

// 0x858b50
// 0.918 (the ternary in the executable's sense, ifflip): the
// same six stores, scheduled in another order with other
// registers.
void TerrainMesh::makeTileTriangles(int *indices, int first, char flip)
{
    indices[0] = first;
    indices[1] = first + 1;
    indices[2] = first + (flip == 0) + 2;
    indices[3] = flip == 0 ? first : first + 1;
    indices[4] = first + 3;
    indices[5] = first + 2;
}

// 0x858ba0
// Each block's pieces deleted and its list emptied, then the blocks.
void TerrainMesh::deleteChunks()
{
    for (int row = 0; row < m_chunkRows; row++) {
        for (int column = 0; column < m_chunkColumns; column++) {
            TerrainMeshChunk &chunk = m_chunks[m_chunkColumns * row + column];
            for (int i = 0; i < (int)chunk.m_pieces.size(); i++) {
                if (chunk.m_pieces[i] != NULL)
                    delete chunk.m_pieces[i];
            }
            chunk.m_pieces.clear();
        }
    }
    m_chunks.clear();
    m_chunkColumns = 0;
    m_chunkRows = 0;
}

// 0x858d00
// A two-dimensional Gaussian of deviation sigma at (x, y).
static float gaussian(float x, float y, float sigma)
{
    float variance = sigma * sigma;
    return expf(-(x * x + y * y) / (variance * 2.0f)) / (2.0f * PI * variance);
}

// 0x858d80
// Two triangles a tile, its four vertices from 4 times its index.
void TerrainMesh::makeTileIndices()
{
    m_tileIndices.reset();
    m_tileIndices = std::make_unique<TerrainMeshIndexBuffer>();
    m_tileIndices->m_terrain = 0;
    m_tileIndices->m_triangles = m_mapWidth * m_mapHeight * 2;
    int triangles = m_tileIndices->m_triangles;
    g_device->CreateIndexBuffer(triangles * 3 * sizeof(int), g_vertexBufferUsage | D3DUSAGE_WRITEONLY,
                                D3DFMT_INDEX32, D3DPOOL_MANAGED, m_tileIndices->m_indices.getFillAddress(), NULL);
    int *indices = NULL;
    m_tileIndices->m_indices->Lock(0, 0, (void **)&indices, 0);
    int first = 0;
    for (int y = 0; y < m_mapHeight; y++) {
        for (int x = 0; x < m_mapWidth; x++) {
            makeTileTriangles(indices, first, slopeFlipsDiagonal(m_map->tileSlope(x, y)));
            indices += 6;
            first += 4;
        }
    }
    m_tileIndices->m_indices->Unlock();
}

// 0x858f60
// For each terrain, the block's tiles of a terrain drawn at its level or
// below that it borders (a bit for each of the eight neighbours of the
// terrain), sorted into the nine blend textures by the two terrains' draw
// classes; each list a piece: four vertices for each cell of the blend
// texture the borders pick (up to four; the cells of a tile's edges vary
// with its place), and its triangles.
void TerrainMesh::makeChunkPieces(TerrainMeshChunk *chunk)
{
    for (int terrain = 0; terrain < (int)m_map->mNumValidTerrainTypes; terrain++) {
        int drawLevel = m_map->m_terrainTypes[(unsigned char)terrain].m_drawLevel;
        int drawClass = m_map->m_terrainTypes[(unsigned char)terrain].m_drawClass;
        std::vector<BlendedTile> tiles[9];
        for (int y = chunk->m_y; y < chunk->m_y + chunk->m_height; y++) {
            for (int x = chunk->m_x; x < chunk->m_x + chunk->m_width; x++) {
                unsigned int other = m_map->tileTerrain(x, y);
                if (other == (unsigned int)terrain
                    || m_map->m_terrainTypes[(unsigned char)other].m_drawLevel > drawLevel)
                    continue;
                unsigned char borders = 0;
                for (unsigned int i = 0; i < 8; i++) {
                    int nx = x + s_blendNeighbours[i].dx;
                    int ny = y + s_blendNeighbours[i].dy;
                    if (nx >= 0 && nx < m_mapWidth && ny >= 0 && ny < m_mapHeight
                        && m_map->tileTerrain(nx, ny) == (unsigned int)terrain)
                        borders |= s_blendNeighbours[i].bit;
                }
                if (borders != 0) {
                    int blend = s_blendOfClasses[m_map->m_terrainTypes[(unsigned char)other].m_drawClass][drawClass];
                    BlendedTile tile = {x, y, borders};
                    tiles[blend].push_back(tile);
                }
            }
        }
        for (int blend = 0; blend < 9; blend++) {
            if (tiles[blend].empty())
                continue;
            std::vector<TerrainVertex> vertices;
            std::vector<int> indices;
            vertices.reserve(tiles[blend].size() * 16);
            indices.reserve(tiles[blend].size() * 24);
            for (const BlendedTile *tile = tiles[blend].data(); tile != tiles[blend].data() + tiles[blend].size();
                 tile++) {
                unsigned int parity = (tile->x + tile->y) & 3;
                for (int i = 0; i < 4; i++) {
                    unsigned int cell = static_cast<unsigned char *>(g_blendMaskIndices)[tile->borders * 4 + i];
                    if (cell == 0xff)
                        break;
                    unsigned int index = cell + parity;
                    if (cell >= 16)
                        index = cell;
                    TerrainVertex corners[4];
                    makeBlendVertex((float)tile->x, (float)tile->y, 0.0f, 0.0f, m_blendCells[index].u0,
                                 m_blendCells[index].v0, &corners[0]);
                    makeBlendVertex((float)tile->x, (float)tile->y, 1.0f, 0.0f, m_blendCells[index].u1,
                                 m_blendCells[index].v0, &corners[1]);
                    makeBlendVertex((float)tile->x, (float)tile->y, 0.0f, 1.0f, m_blendCells[index].u0,
                                 m_blendCells[index].v1, &corners[2]);
                    makeBlendVertex((float)tile->x, (float)tile->y, 1.0f, 1.0f, m_blendCells[index].u1,
                                 m_blendCells[index].v1, &corners[3]);
                    int first = (int)vertices.size();
                    vertices.push_back(corners[0]);
                    vertices.push_back(corners[1]);
                    vertices.push_back(corners[2]);
                    vertices.push_back(corners[3]);
                    int split = slopeFlipsDiagonal(m_map->tileSlope((short)tile->x, (short)tile->y));
                    switch (split) {
                    case 0:
                        indices.push_back(first);
                        indices.push_back(first + 1);
                        indices.push_back(first + 3);
                        indices.push_back(first);
                        indices.push_back(first + 3);
                        indices.push_back(first + 2);
                        break;
                    case 1:
                        indices.push_back(first);
                        indices.push_back(first + 1);
                        indices.push_back(first + 2);
                        indices.push_back(first + 1);
                        indices.push_back(first + 3);
                        indices.push_back(first + 2);
                        break;
                    }
                }
            }
            int vertexCount = (int)vertices.size();
            int indexCount = (int)indices.size();
            int triangles = indexCount / 3;
            TerrainMeshPiece *piece = new TerrainMeshPiece;
            piece->m_terrain = terrain;
            short drawn = m_map->m_terrainTypes[(unsigned char)terrain].m_terrainToDraw;
            if (drawn != -1)
                piece->m_terrain = drawn;
            piece->m_blend = blend;
            piece->m_triangles = triangles;
            piece->m_vertexCount = vertexCount;
            piece->m_drawLevel = drawLevel;
            unsigned int size = vertexCount * sizeof(TerrainVertex);
            g_device->CreateVertexBuffer(size, g_vertexBufferUsage | D3DUSAGE_WRITEONLY, 0, D3DPOOL_MANAGED,
                                         piece->m_vertices.getFillAddress(), NULL);
            void *data = NULL;
            if (piece->m_vertices->Lock(0, 0, &data, 0) == D3D_OK) {
                memcpy_s(data, size, vertices.data(), size);
                piece->m_vertices->Unlock();
            }
            size = indexCount * sizeof(int);
            g_device->CreateIndexBuffer(size, g_vertexBufferUsage | D3DUSAGE_WRITEONLY, D3DFMT_INDEX32,
                                        D3DPOOL_MANAGED, piece->m_indices.getFillAddress(), NULL);
            void *indexData = NULL;
            if (piece->m_indices->Lock(0, 0, &indexData, 0) == D3D_OK) {
                memcpy_s(indexData, size, indices.data(), size);
                piece->m_indices->Unlock();
            }
            chunk->m_pieces.push_back(piece);
        }
    }
    std::sort(chunk->m_pieces.begin(), chunk->m_pieces.end(), comparePieces);
}

// 0x859d90
// TODO(decomp): the index is checked against 18, but the mesh keeps 16
// outlines' buffers (m_outlineIndices): the 17th and 18th would write past them,
// over the vertex declaration and the effects; kept.
// 0.88 for the frame and registers (the executable computes the buffer's
// size from the corners in another order); the calls and their arguments
// are the same.
// The tiles along the rectangle's four edges: its corners, then the top and
// bottom rows between them, then the left and right columns.
void TerrainMesh::makeOutlineIndices(int index)
{
    if (index >= 18)
        return;
    int right = m_drawnOutlines[index].m_right;
    int left = m_drawnOutlines[index].m_left;
    int top = m_drawnOutlines[index].m_top;
    int bottom = m_drawnOutlines[index].m_bottom;
    TerrainMeshIndexBuffer &outline = m_outlineIndices[index];
    int tiles = bottom - top - left + right;
    outline.m_triangles = tiles * 4;
    if (tiles * 12 <= 0)
        return;
    g_device->CreateIndexBuffer(tiles * 12 * sizeof(int), g_vertexBufferUsage | D3DUSAGE_WRITEONLY, D3DFMT_INDEX32,
                                D3DPOOL_MANAGED, outline.m_indices.getFillAddress(), NULL);
    int *indices = NULL;
    outline.m_indices->Lock(0, 0, (void **)&indices, 0);
    makeTileTriangles(indices, (m_mapWidth * top + left) * 4, slopeFlipsDiagonal(m_map->tileSlope(left, top)));
    indices += 6;
    makeTileTriangles(indices, (m_mapWidth * top + right) * 4, slopeFlipsDiagonal(m_map->tileSlope(right, top)));
    indices += 6;
    makeTileTriangles(indices, (m_mapWidth * bottom + left) * 4, slopeFlipsDiagonal(m_map->tileSlope(left, bottom)));
    indices += 6;
    makeTileTriangles(indices, (m_mapWidth * bottom + right) * 4, slopeFlipsDiagonal(m_map->tileSlope(right, bottom)));
    indices += 6;
    for (int x = left + 1; x < right; x++) {
        makeTileTriangles(indices, (m_mapWidth * top + x) * 4, slopeFlipsDiagonal(m_map->tileSlope(x, top)));
        indices += 6;
        makeTileTriangles(indices, (m_mapWidth * bottom + x) * 4, slopeFlipsDiagonal(m_map->tileSlope(x, bottom)));
        indices += 6;
    }
    for (int y = top + 1; y < bottom; y++) {
        makeTileTriangles(indices, (m_mapWidth * y + left) * 4, slopeFlipsDiagonal(m_map->tileSlope(left, y)));
        indices += 6;
        makeTileTriangles(indices, (m_mapWidth * y + right) * 4, slopeFlipsDiagonal(m_map->tileSlope(right, y)));
        indices += 6;
    }
    outline.m_indices->Unlock();
}

// 0x85a0c0
void TerrainMesh::updateGround()
{
    m_ground.resize(m_mapWidth, m_mapHeight);
    for (int y = 0; y < m_mapHeight; y++) {
        for (int x = 0; x < m_mapWidth; x++) {
            float height = m_map->getHeight((float)x, (float)y, 1) * m_heightScale;
            m_ground.m_heights.m_values[m_ground.m_heights.m_width * y + x] = height;
        }
    }
    m_ground.computeNormals();
}

// 0x85a190
// 0.836 for the frame and the clamps' temporaries (the row count read once,
// lever el, 0.833 -> 0.836: nothing in the body changes it); of the two orders of
// the four cross products tried this one scores best. TODO(decomp): which
// order the sum takes is not settled (it only changes the rounding).
// The normal of a corner: the sum of the cross products of the edges to its
// four neighbours (up, right, down, left), each a step away and as much
// higher or lower as its height says.
void TerrainMeshGround::computeNormals()
{
    for (int y = 0, yCount = m_heights.m_height; y < yCount; y++) {
        for (int x = 0; x < m_heights.m_width; x++) {
            int cx = x;
            int cy = y;
            ClampTo(cx, 0, m_heights.m_width - 1);
            ClampTo(cy, 0, m_heights.m_height - 1);
            int center = m_heights.m_width * cy + cx;
            int ux = x;
            int uy = y - 1;
            ClampTo(ux, 0, m_heights.m_width - 1);
            ClampTo(uy, 0, m_heights.m_height - 1);
            float up = m_heights.m_values[m_heights.m_width * uy + ux] - m_heights.m_values[center];
            int lx = x - 1;
            int ly = y;
            ClampTo(lx, 0, m_heights.m_width - 1);
            ClampTo(ly, 0, m_heights.m_height - 1);
            float left = m_heights.m_values[m_heights.m_width * ly + lx] - m_heights.m_values[center];
            int rx = x + 1;
            int ry = y;
            ClampTo(rx, 0, m_heights.m_width - 1);
            ClampTo(ry, 0, m_heights.m_height - 1);
            float right = m_heights.m_values[m_heights.m_width * ry + rx] - m_heights.m_values[center];
            int dx = x;
            int dy = y + 1;
            ClampTo(dx, 0, m_heights.m_width - 1);
            ClampTo(dy, 0, m_heights.m_height - 1);
            float down = m_heights.m_values[m_heights.m_width * dy + dx] - m_heights.m_values[center];
            D3DXVECTOR3 toUp(0.0f, -1.0f, up);
            D3DXVECTOR3 toLeft(-1.0f, 0.0f, left);
            D3DXVECTOR3 toRight(1.0f, 0.0f, right);
            D3DXVECTOR3 toDown(0.0f, 1.0f, down);
            D3DVector normal = cross(toLeft, toUp) + cross(toDown, toLeft) + cross(toUp, toRight)
                               + cross(toRight, toDown);
            normal.unitize();
            m_normals.m_values[m_normals.m_width * y + x] = normal;
        }
    }
}

// 0x85a530
void TerrainMesh::makeFrameIndices()
{
    m_frameIndices.reset();
    int width = m_frame.right - m_frame.left;
    int height = m_frame.bottom - m_frame.top;
    m_frameIndices = std::make_unique<TerrainMeshIndexBuffer>();
    m_frameIndices->m_terrain = 0;
    m_frameIndices->m_triangles = height * width * 2;
    int indexCount = m_frameIndices->m_triangles * 3;
    if (indexCount <= 0)
        return;
    g_device->CreateIndexBuffer(indexCount * sizeof(int), g_vertexBufferUsage | D3DUSAGE_WRITEONLY, D3DFMT_INDEX32,
                                D3DPOOL_MANAGED, m_frameIndices->m_indices.getFillAddress(), NULL);
    int *indices = NULL;
    m_frameIndices->m_indices->Lock(0, 0, (void **)&indices, 0);
    for (int y = m_frame.top; y < m_frame.bottom; y++) {
        for (int x = m_frame.left; x < m_frame.right; x++) {
            int row = m_mapWidth * y;
            makeTileTriangles(indices, (row + x) * 4, slopeFlipsDiagonal(m_map->tileSlope(x, y)));
            indices += 6;
        }
    }
    m_frameIndices->m_indices->Unlock();
}

// 0x85a750
// A buffer for each terrain of the map, of the tiles of it (drawn with the
// texture of the terrain it draws as).
void TerrainMesh::makeTerrainIndices()
{
    std::vector<int> counts;
    int zero = 0;
    counts.resize(m_map->mNumValidTerrainTypes, +zero);
    for (int y = 0; y < m_mapHeight; y++) {
        for (int x = 0; x < m_mapWidth; x++)
            counts[m_map->tileTerrain(x, y)]++;
    }
    m_terrainIndices.resize(m_map->mNumValidTerrainTypes);
    for (unsigned int terrain = 0; terrain < m_map->mNumValidTerrainTypes; terrain++) {
        short drawn = m_map->m_terrainTypes[(unsigned char)terrain].m_terrainToDraw;
        unsigned int texture = drawn == -1 ? terrain : drawn;
        TerrainMeshIndexBuffer &buffer = m_terrainIndices[terrain];
        buffer.m_indices = NULL;
        buffer.m_terrain = texture;
        int tiles = counts[terrain];
        buffer.m_triangles = tiles * 2;
        if (counts[terrain] == 0)
            continue;
        g_device->CreateIndexBuffer(tiles * 6 * sizeof(int), g_vertexBufferUsage | D3DUSAGE_WRITEONLY,
                                    D3DFMT_INDEX32, D3DPOOL_MANAGED, buffer.m_indices.getFillAddress(), NULL);
        int *indices = NULL;
        buffer.m_indices->Lock(0, 0, (void **)&indices, 0);
        int first = 0;
        for (int y = 0; y < m_mapHeight; y++) {
            for (int x = 0; x < m_mapWidth; x++) {
                if (m_map->tileTerrain(x, y) == terrain) {
                    makeTileTriangles(indices, first, slopeFlipsDiagonal(m_map->tileSlope(x, y)));
                    indices += 6;
                }
                first += 4;
            }
        }
        buffer.m_indices->Unlock();
    }
}

// 0x85a9d0
TerrainMeshChunk *TerrainMesh::getChunkAt(int x, int y)
{
    return &m_chunks[y / s_chunkSize * m_chunkColumns + x / s_chunkSize];
}

// 0x85aa10
// Exact with slope 0 a case of its own (merged with the
// default, the jump table starts at 1 with a `dec`).
int TerrainMesh::slopeFlipsDiagonal(int slope)
{
    switch (slope) {
    case 1:
    case 3:
    case 4:
    case 5:
    case 7:
    case 9:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
        return 1;
    case 0:
        return 0;
    case 2:
    case 6:
    case 8:
    case 10:
    default:
        return 0;
    }
}

// 0x85aa50
// Exact with the slope an int (the executable reads the whole
// argument), slope 0 a case of its own so the jump table starts at 0, and
// case 4's test in the executable's sense (a NaN returns x). The
// differences are returned unrounded (fld1; fsubs; ret) to callers that
// multiply on: X87Float and X87 (x87.h) for the browser.
X87Float TerrainMesh::slopeHeightAt(int slope, float x, float y)
{
    float sum = x + y;
    switch (slope) {
    case 0:
        return 0.0f;
    case 1:
        if (sum < 1.0f)
            return y;
    case 5:
        return X87(1.0f) - x;
    case 2:
        if (sum < 1.0f)
            return x;
    case 6:
        return X87(1.0f) - y;
    case 3:
        if (y < x)
            return X87(1.0f) - x;
        return X87(1.0f) - y;
    case 4:
        if (!(x > y))       // a NaN returns x (lever be)
            return x;
    case 7:
        return y;
    case 8:
        return x;
    case 9:
        if (x < y)
            return X87(y) - x;
        break;
    case 10:
        if (y < x)
            return X87(x) - y;
        break;
    case 11:
        if (sum < 1.0f)
            return X87(1.0f) - sum;
        break;
    case 12:
        if (1.0f < sum)
            return X87(sum) - 1.0f;
        break;
    case 13:
        if (sum < 1.0f)
            return X87(1.0f) - x;
        return y;
    case 14:
        if (sum < 1.0f)
            return X87(1.0f) - y;
        return x;
    case 15:
        if (y < x)
            return x;
        return y;
    case 16:
        if (y < x)
            return X87(1.0f) - y;
        return X87(1.0f) - x;
    }
    return 0.0f;
}

// 0x85abc0
// Exact (/d2SSAOptimizer- gives 0.988 without this): the fog's
// test a ternary (the executable's cmove) and the map-visible test written
// in its sense, the return of `seen` in the else.
unsigned char TerrainMesh::getTileVisibility(int x, int y, WorldPlayer *player)
{
    ClampTo(x, 0, m_mapWidth - 1);
    ClampTo(y, 0, m_mapHeight - 1);
    unsigned int bits = g_unifiedVisMapRows[y][x];
    unsigned int explored = player->m_exploredBits & bits;
    unsigned char seen = explored != 0 ? 0x80 : 0;
    if ((player->m_visibleBits & bits) != 0)
        return 0xf;
    if (explored == 0) {
        if (m_map->m_mapVisibleFlag != 0)
            seen = 0x80;
        else
            return seen;
    }
    return m_map->m_fogFlag == 0 ? 0xf : seen;
}

// 0x85acc0
// 0.82 for the frame and the merging of tails only: the calls, their
// arguments, the tests and the stores match in order. The executable keeps
// each text in a slot of its own and so does not merge the getfps case's
// tail (the chat and String::Free) with the others' as this build does.
// 0.82 with setcamaccel's two texts made through
// OutOfLineText, as the executable calls String's formatting constructors
// there (0x53e030 with two arguments, 0x53e090 with one); getfps's text it
// expands (through OutOfLineText 0.80).
bool TerrainRenderer::HookCommand(const String &command)
{
    String name;
    String argument;
    if (!command.Split(' ', name, argument, true))
        name = command;
    if (name.EqualsNoCase("getfps")) {
        String text("getfps: maxfps(%d)", g_registryOptions->getNumberOption(0));
        g_chat->addMessage("FpsControl", text.cString(), g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
        return true;
    }
    if (name.EqualsNoCase("setmaxfps")) {
        int rate = argument.ToInt(g_defaultFrameRate);
        double frameTime = (double)rate != 0.0 ? 1.0 / (double)rate : (double)g_unlimitedFrameTime;
        String text;
        if (rate >= g_minimumFrameRate) {
            text.Format("setmaxfps %d:> MaxFps set to %d | %.4fms (default MaxFps is %d)", rate, rate, frameTime,
                        g_defaultFrameRate);
            g_chat->addMessage("FpsControl", text.cString(), g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
            g_fpsControl->setFrameTime(frameTime);
            g_registryOptions->setNumberOption(0, rate);
            return true;
        }
        text.Format("setmaxfps must be at least %d (default is %d)", g_minimumFrameRate, g_defaultFrameRate);
        g_chat->addMessage("FpsControl", text.cString(), g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
        return true;
    }
    if (name.EqualsNoCase("setcamaccel")) {
        unsigned int acceleration = argument.ToInt(g_defaultCameraAcceleration);
        if (acceleration <= 255) {
            OutOfLineText text("Camera Acceleration is set to %d. 0 = classic. Max is 255. Default is %d.", (int)acceleration,
                        g_defaultCameraAcceleration);
            g_chat->addMessage("FpsControl", text.cString(), g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
            g_registryOptions->setNumberOption(18, acceleration);
            return true;
        }
        OutOfLineText text("setcamaccel must range from 0 to 255. 0 = classic camera. Default is %d.",
                    g_defaultCameraAcceleration);
        g_chat->addMessage("FpsControl", text.cString(), g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
        return true;
    }
    return false;
}

// 0x85b110
// 0.82 for the compiler's inlining only: the executable calls String's
// formatting constructor out of line (0x53e090, a copy in
// game/basegame.cpp's code) and, with its six cases' tails alike, merges them
// into one call of the chat and one String::Free; this build expands the
// constructor in each case, so the tails differ and stay apart. The calls,
// their arguments, the tests and the stores match in order.
// 0.945 with __declspec(safebuffers): the executable has no
// stack cookie here (lever ak); the rest as above.
__declspec(safebuffers) bool TerrainRenderer::HookKey(int key, int unk1, int coarse, int unk3, int fine)
{
    if (DAT_00ddefb8 == 0)
        return false;
    float step = 1.0f;
    if (fine != 0)
        step = 0.2f;
    else if (coarse != 0)
        step = 5.0f;
    float direction = 1.0f;
    if (key == 0xdb)
        direction = -1.0f;
    else if (key != 0xdd)
        return false;
    switch (DAT_00ddefb8) {
    case 1: {
        g_waterNormalScale0 = powf(2.0f, direction * 0.1f * step) * g_waterNormalScale0;
        String text("NormalScale0 set to %f", g_waterNormalScale0);
        g_chat->addMessage("TerrainSystem", text.cString(), g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
        break;
    }
    case 2: {
        g_waterNormalScale1 = powf(2.0f, direction * 0.1f * step) * g_waterNormalScale1;
        String text("NormalScale1 set to %f", g_waterNormalScale1);
        g_chat->addMessage("TerrainSystem", text.cString(), g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
        break;
    }
    case 3: {
        g_waterNormalVelocity0 = powf(2.0f, direction * 0.1f * step) * g_waterNormalVelocity0;
        String text("NormalVelocity0 set to %f", g_waterNormalVelocity0);
        g_chat->addMessage("TerrainSystem", text.cString(), g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
        break;
    }
    case 4: {
        g_waterNormalVelocity1 = powf(2.0f, direction * 0.1f * step) * g_waterNormalVelocity1;
        String text("NormalVelocity1 set to %f", g_waterNormalVelocity1);
        g_chat->addMessage("TerrainSystem", text.cString(), g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
        break;
    }
    case 5: {
        g_waterNormalAzimuth0 += direction * 5.0f * step;
        g_waterNormalAzimuth0 = fmodf(g_waterNormalAzimuth0, 360.0f);
        String text("NormalAzimuth0 set to %f", g_waterNormalAzimuth0);
        g_chat->addMessage("TerrainSystem", text.cString(), g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
        break;
    }
    case 6: {
        g_waterNormalAzimuth1 += direction * 5.0f * step;
        g_waterNormalAzimuth1 = fmodf(g_waterNormalAzimuth1, 360.0f);
        String text("NormalAzimuth1 set to %f", g_waterNormalAzimuth1);
        g_chat->addMessage("TerrainSystem", text.cString(), g_nullCommPlayerIndexIncludingGaia, 0, 0, 0);
        break;
    }
    }
    return true;
}

// 0x85b4a0
void TerrainMeshGround::resize(int width, int height)
{
    m_heights.m_width = width;
    m_heights.m_height = height;
    m_heights.m_values.resize(width * height);
    m_normals.m_width = width;
    m_normals.m_height = height;
    m_normals.m_values.resize(width * height);
}

// 0x85b4f0
Result TerrainRenderer::setUpForView(RGE_View *view)
{
    Result result;
    m_view = view;
    m_mesh = std::make_unique<TerrainMesh>(&result);
    RESULT_CHECK(result);
    RESULT_CHECK(m_mesh->setUp());
    return Result();
}

// 0x85b7c0
// 0.83, as 0x85bfe0's.
void TerrainMesh::makeBlendVertex(float x, float y, float dx, float dy, float u, float v, TerrainVertex *vertex)
{
    float tileV = fmodf(y, 10.0f);
    float tileU = fmodf(x, 10.0f);
    x += dx;
    y += dy;
    int column = (int)x;
    int row = (int)y;
    ClampTo(column, 0, m_ground.m_heights.m_width - 1);
    ClampTo(row, 0, m_ground.m_heights.m_height - 1);
    float height = m_ground.m_heights.m_values[m_ground.m_heights.m_width * row + column];
    D3DVector *normal = m_ground.getNearestNormal(x, y);
    vertex->x = x;
    vertex->y = y;
    vertex->z = height;
    vertex->normal = *normal;
    vertex->u0 = (tileU + dx) / 10.0f;
    vertex->v0 = (tileV + dy) / 10.0f;
    vertex->u1 = u;
    vertex->v1 = v;
}

// 0x85b960
// The world's map and its size, then the three textures of the terrain: the
// visibility (a tile a texel), the lighting (three texels a tile) and the
// water's type; 0x85c380, a light of each tile, 0x8582c0 and 0x85beb0.
// 0.863 for the frame only: the calls, their arguments, the tests and the
// stores match in order (the first and last textures through make_unique's
// out-of-line instance, 0x856fb0, the second through an inlined one); the
// executable aligns its frame to 8 (an 8-byte local this build does not
// keep: the tile's light, most likely) and so keeps the locals in other
// slots.
Result TerrainMesh::setUp()
{
    m_map = g_game->world->m_map;
    m_mapWidth = m_map->m_width;
    m_mapHeight = m_map->m_height;
    m_visibilityTexture.reset();
    m_lightingTexture.reset();
    m_waterTypeTexture.reset();
    m_visibilityTexture = std::make_unique<Surface>("Terrain visibility texture", g_device, m_mapWidth, m_mapHeight,
                                                    0x20, false, true, 8);
    m_lightingTexture = std::make_unique<Surface>("Terrain lighting texture", g_device, m_mapWidth * 3,
                                                  m_mapHeight * 3, 0x20, false, true, 8);
    m_waterTypeTexture = std::make_unique<Surface>("Terrain Water Type texture", g_device, m_mapWidth, m_mapHeight,
                                                   8, false, true, 7);
    RESULT_CHECK_COPY(loadTerrainTextures());
    TYPE_mesh_light light = {0xffff00ff, 0};
    if (m_light != NULL)
        delete[] m_light;
    int count = m_mapHeight * m_mapWidth;
    m_light = new TYPE_mesh_light[count];
    for (int i = 0; i < count; i++)
        m_light[i] = light;
    RESULT_CHECK_COPY(makeVertexBuffer());
    makeChunks();
    return Result();
}

// 0x85beb0
// The map cut into blocks of s_chunkSize tiles a side, a column and a row
// more than fit whole (the last ones narrower, or empty).
void TerrainMesh::makeChunks()
{
    deleteChunks();
    m_chunkColumns = m_mapWidth / s_chunkSize + 1;
    m_chunkRows = m_mapHeight / s_chunkSize + 1;
    m_chunks.resize(m_chunkRows * m_chunkColumns);
    int y = 0;
    for (int row = 0; row < m_chunkRows; row++) {
        int x = 0;
        int bottom = y + s_chunkSize;
        for (int column = 0; column < m_chunkColumns; column++) {
            int index = m_chunkColumns * row + column;
            m_chunks[index].m_x = x;
            x += s_chunkSize;
            int right = x;
            m_chunks[index].m_y = y;
            m_chunks[index].m_width = Min(right, m_mapWidth) - m_chunks[index].m_x;
            m_chunks[index].m_height = Min(bottom, m_mapHeight) - m_chunks[index].m_y;
        }
        y += s_chunkSize;
    }
}

// 0x85bfe0
// 0.83: the executable divides the texture coordinates before the
// clamps and stores the place as a pair; computing them first, tried,
// scores lower (0.74; again with v's sum before the place's and
// u's after, as the executable orders them: 0.744).
// The terrain's texture repeats every ten tiles.
void TerrainMesh::makeVertex(float x, float y, float dx, float dy, TerrainVertex *vertex)
{
    float tileV = fmodf(y, 10.0f);
    float tileU = fmodf(x, 10.0f);
    x += dx;
    y += dy;
    int column = (int)x;
    int row = (int)y;
    ClampTo(column, 0, m_ground.m_heights.m_width - 1);
    ClampTo(row, 0, m_ground.m_heights.m_height - 1);
    float height = m_ground.m_heights.m_values[m_ground.m_heights.m_width * row + column];
    D3DVector *normal = m_ground.getNearestNormal(x, y);
    vertex->x = x;
    vertex->y = y;
    vertex->z = height;
    vertex->normal = *normal;
    vertex->u0 = (tileU + dx) / 10.0f;
    vertex->v0 = (tileV + dy) / 10.0f;
    vertex->u1 = 0.0f;
    vertex->v1 = 0.0f;
}

// 0x85c170
// The nine blend textures, each "blends\\<name>" in the terrain's storage
// point, read as 8-bit luminance in the managed pool; the first that fails
// stops it. TODO(decomp): the executable's error passes no argument for
// its "%s" (Result's formatting then reads what is on the stack), kept.
Result TerrainMesh::loadBlendTextures()
{
    const char *files[9] = {"WaterWater.png", "WaterShore.png", "LandLand.png",
                            "FarmLand.png",   "snowland.png",   "IceWater.png",
                            "RoadLand.png",   "ShallowsWater.png", "Reserved.png"};
    for (unsigned int i = 0; i < 9; i++) {
        String name("blends\\%s", files[i]);
        String path = g_modManager->getFilePath(StoragePoint::TERRAIN, name, 0);
        if (FAILED(D3DXCreateTextureFromFileExA(g_device, path.cString(), D3DX_DEFAULT, D3DX_DEFAULT, 1, 0,
                                                D3DFMT_L8, D3DPOOL_MANAGED, D3DX_FILTER_NONE, D3DX_FILTER_NONE, 0,
                                                NULL, NULL, m_blendTextures[i].getFillAddress())))
            return Result(0, "", 0, "Failed to create blend texture: %s");
    }
    return Result();
}

// 0x85c380
// The terrains' textures, each from the terrain's storage point (32-bit,
// no alpha); the first that fails stops it.
Result TerrainMesh::loadTerrainTextures()
{
    unsigned int count = m_map->mNumValidTerrainTypes;
    m_terrainTextures.clear();
    m_terrainTextures.resize(count, com_ptr<IDirect3DTexture9>());
    for (unsigned int i = 0; i < count; i++) {
        RGE_Tile_Set &terrain = m_map->m_terrainTypes[(unsigned char)i];
        if (terrain.m_terrainToDraw == -1) {
            String name("textures\\%s_00_COLOR.png", terrain.m_pictName);
            String path = g_modManager->getFilePath(StoragePoint::TERRAIN, name, 0);
            if (FAILED(D3DXCreateTextureFromFileExA(g_device, path.cString(), D3DX_DEFAULT, D3DX_DEFAULT, 1, 0,
                                                    D3DFMT_X8R8G8B8, D3DPOOL_MANAGED, D3DX_FILTER_NONE,
                                                    D3DX_FILTER_NONE, 0, NULL, NULL,
                                                    m_terrainTextures[i].getFillAddress())))
                return Result(0, "", 0, "Failed to load texture file: %s", path.cString());
        }
    }
    return Result();
}

// 0x85c5e0
// The water's four normal maps (V8U8) and the sky's texture (X8R8G8B8),
// each in the terrain's storage point; the first that fails stops it.
Result TerrainMesh::loadWaterTextures()
{
    const char *files[4] = {"water\\normal0.png", "water\\normal1.png", "water\\normal2.png", "water\\normal3.png"};
    m_waterNormals.clear();
    m_waterNormals.resize(4);
    String path;
    for (int i = 0; i < 4; i++) {
        path = g_modManager->getFilePath(StoragePoint::TERRAIN, String(files[i]), 0);
        if (FAILED(D3DXCreateTextureFromFileExA(g_device, path.cString(), D3DX_DEFAULT, D3DX_DEFAULT, 1, 0,
                                                D3DFMT_V8U8, D3DPOOL_MANAGED, D3DX_FILTER_NONE, D3DX_FILTER_NONE, 0,
                                                NULL, NULL, m_waterNormals[i].getFillAddress())))
            return Result(0, "", 0, "Failed to load texture: %s", path.cString());
    }
    path = g_modManager->getFilePath(StoragePoint::TERRAIN, String("water\\sky_hemisphere.png"), 0);
    if (FAILED(D3DXCreateTextureFromFileExA(g_device, path.cString(), D3DX_DEFAULT, D3DX_DEFAULT, 1, 0,
                                            D3DFMT_X8R8G8B8, D3DPOOL_MANAGED, D3DX_FILTER_NONE, D3DX_FILTER_NONE, 0,
                                            NULL, NULL, m_skyTexture.getFillAddress())))
        return Result(0, "", 0, "Failed to load texture: %s", path.cString());
    return Result();
}

// 0x85c850
void TerrainMesh::markChunkDirty(int x, int y, bool neighbours)
{
    getChunkAt(x, y)->m_dirty = 1;
    if (!neighbours)
        return;
    for (unsigned int i = 0; i < 8; i++) {
        int nx = s_neighbours[i].dx + x;
        if (nx >= 0 && nx < m_mapWidth) {
            int ny = s_neighbours[i].dy + y;
            if (ny >= 0 && ny < m_mapHeight)
                getChunkAt(nx, ny)->m_dirty = 1;
        }
    }
}

// 0x85c8c0
// 0.80: this build gives the function a stack cookie (the clamps take
// the address of their bounds), the executable none; the rest is frame
// slots. Clamped in locals instead, the cookie goes but the
// compiler then keeps the bounds in the parameters' slots (0.72): kept.
// Safebuffers removes the cookie but gives 0.732; not used.
// Copies of both in locals, either order: 0.721, 0.744.
D3DVector *TerrainMeshGround::getNormalAt(int x, int y)
{
    ClampTo(x, 0, m_normals.m_width - 1);
    ClampTo(y, 0, m_normals.m_height - 1);
    return &m_normals.m_values[m_normals.m_width * y + x];
}

// 0x85c940
D3DVector *TerrainMeshGround::getNearestNormal(float x, float y)
{
    return getNormalAt((int)floorf(x + 0.5f), (int)floorf(y + 0.5f));
}

// 0x85c9a0
// The device is lost: the two effects are told.
void TerrainMesh::ReleaseResources()
{
    m_terrainEffect->OnLostDevice();
    m_waterEffect->OnLostDevice();
}

// 0x85c9d0
// The tiles, each terrain's with its texture ("SolidTiles"), the blends
// (0x85d9f0), the water ("Water", while the options ask for it: its two
// normal maps scroll on with the time unless the game is held), the
// debugging light map, then the selections pulsing: the frame's and each
// outline's ("Selected").
void TerrainMesh::drawTerrain(const D3DVector *eye, const Matrix *worldViewProjection, float elapsed)
{
    g_device->SetVertexDeclaration(m_vertexDeclaration);
    m_terrainEffect->SetMatrix(m_terrainEffect->GetParameterByName(NULL, "g_mWorldViewProjection"),
                               worldViewProjection);
    m_terrainEffect->SetTexture(m_terrainEffect->GetParameterByName(NULL, "g_LightmapTexture"),
                                m_lightingTexture->m_texture);
    m_terrainEffect->SetInt(m_terrainEffect->GetParameterByName(NULL, "g_mapWidth"), m_mapWidth);
    m_terrainEffect->SetInt(m_terrainEffect->GetParameterByName(NULL, "g_mapHeight"), m_mapHeight);
    D3DXHANDLE tileTexture = m_terrainEffect->GetParameterByName(NULL, "g_TileTexture");
    if (DAT_00ab1f1c) {
        m_terrainEffect->SetTechnique(m_terrainEffect->GetTechniqueByName("SolidTiles"));
        g_device->SetStreamSource(0, m_vertexBuffer, 0, sizeof(TerrainVertex));
        UINT passes = 0;
        m_terrainEffect->Begin(&passes, 0);
        m_terrainEffect->BeginPass(0);
        for (unsigned int terrain = 0; terrain < m_map->mNumValidTerrainTypes; terrain++) {
            TerrainMeshIndexBuffer &buffer = m_terrainIndices[terrain];
            if (buffer.m_triangles != 0) {
                m_terrainEffect->SetTexture(tileTexture, m_terrainTextures[buffer.m_terrain]);
                m_terrainEffect->CommitChanges();
                g_device->SetIndices(buffer.m_indices);
                g_device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, m_vertexCount, 0, buffer.m_triangles);
            }
        }
        m_terrainEffect->EndPass();
        m_terrainEffect->End();
    }
    if (DAT_00ab1f1d)
        drawBlends(tileTexture);
    if (g_registryOptions->getNumberOption(9) != 0) {
        m_waterEffect->SetMatrix(m_waterEffect->GetParameterByName(NULL, "g_mWorldViewProjection"),
                                 worldViewProjection);
        m_waterEffect->SetFloatArray(m_waterEffect->GetParameterByName(NULL, "g_EyePos"), &eye->x, 3);
        m_waterEffect->SetTexture(m_waterEffect->GetParameterByName(NULL, "g_VisibilityTexture"),
                                  m_visibilityTexture->m_texture);
        m_waterEffect->SetTexture(m_waterEffect->GetParameterByName(NULL, "g_LightmapTexture"),
                                  m_lightingTexture->m_texture);
        m_waterEffect->SetTexture(m_waterEffect->GetParameterByName(NULL, "g_WaterDepthTexture"),
                                  m_waterTypeTexture->m_texture);
        m_waterEffect->SetInt(m_waterEffect->GetParameterByName(NULL, "g_mapWidth"), m_mapWidth);
        m_waterEffect->SetInt(m_waterEffect->GetParameterByName(NULL, "g_mapHeight"), m_mapHeight);
        m_waterEffect->SetTexture(m_waterEffect->GetParameterByName(NULL, "g_NormalTextureA"), m_waterNormals[0]);
        m_waterEffect->SetTexture(m_waterEffect->GetParameterByName(NULL, "g_NormalTextureB"), m_waterNormals[1]);
        m_waterEffect->SetTexture(m_waterEffect->GetParameterByName(NULL, "g_NormalTextureC"), m_waterNormals[2]);
        m_waterEffect->SetTexture(m_waterEffect->GetParameterByName(NULL, "g_NormalTextureD"), m_waterNormals[3]);
        m_waterEffect->SetTexture(m_waterEffect->GetParameterByName(NULL, "g_SkyHemisphereTexture"), m_skyTexture);
        if (!unk_0x124
            || (!PauseRequest::isGameHeld() && g_game->prog_mode.pointer->m_mode != 4
                && g_game->prog_mode.pointer->m_mode != 2)) {
            unk_0x124 = true;
            float along = cosf(PI / 180.0f * g_waterNormalAzimuth0);
            float scrollX = -along * g_waterNormalVelocity0 * elapsed * g_waterNormalScale0;
            float across = sinf(PI / 180.0f * g_waterNormalAzimuth0);
            float scrollY = g_waterNormalVelocity0 * across * elapsed * g_waterNormalScale0;
            g_waterScaleOffsetA[0] = fmodf(g_waterScaleOffsetA[0] + scrollX, 1.0f);
            g_waterScaleOffsetA[1] = fmodf(g_waterScaleOffsetA[1] + scrollY, 1.0f);
            g_waterScaleOffsetA[2] = g_waterNormalScale0;
            along = cosf(PI / 180.0f * g_waterNormalAzimuth1);
            scrollX = -along * g_waterNormalVelocity1 * elapsed * g_waterNormalScale1;
            across = sinf(PI / 180.0f * g_waterNormalAzimuth1);
            scrollY = g_waterNormalVelocity1 * across * elapsed * g_waterNormalScale1;
            g_waterScaleOffsetB[0] = fmodf(g_waterScaleOffsetB[0] + scrollX, 1.0f);
            g_waterScaleOffsetB[1] = fmodf(g_waterScaleOffsetB[1] + scrollY, 1.0f);
            g_waterScaleOffsetB[2] = g_waterNormalScale1;
        }
        m_waterEffect->SetVector(m_waterEffect->GetParameterByName(NULL, "g_ScaleOffsetA"),
                                 (const D3DXVECTOR4 *)g_waterScaleOffsetA);
        m_waterEffect->SetVector(m_waterEffect->GetParameterByName(NULL, "g_ScaleOffsetB"),
                                 (const D3DXVECTOR4 *)g_waterScaleOffsetB);
        g_device->SetStreamSource(0, m_vertexBuffer, 0, sizeof(TerrainVertex));
        UINT passes = 0;
        m_waterEffect->Begin(&passes, 0);
        m_waterEffect->BeginPass(0);
        g_device->SetIndices(m_tileIndices->m_indices);
        g_device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, m_vertexCount, 0, m_tileIndices->m_triangles);
        m_waterEffect->EndPass();
        m_waterEffect->End();
    }
    if (DAT_00ddefbc) {
        m_terrainEffect->SetTechnique(m_terrainEffect->GetTechniqueByName("DebugLightmap"));
        g_device->SetStreamSource(0, m_vertexBuffer, 0, sizeof(TerrainVertex));
        UINT passes = 0;
        m_terrainEffect->Begin(&passes, 0);
        m_terrainEffect->BeginPass(0);
        g_device->SetIndices(m_tileIndices->m_indices);
        g_device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, m_vertexCount, 0, m_tileIndices->m_triangles);
        m_terrainEffect->EndPass();
        m_terrainEffect->End();
    }
    g_selectionPulsePhase = fmodf(elapsed / 2.0f + g_selectionPulsePhase, 1.0f);
    if (m_frameIndices->m_triangles > 0) {
        m_terrainEffect->SetTechnique(m_terrainEffect->GetTechniqueByName("Selected"));
        float pulse = cosf(2.0f * PI * g_selectionPulsePhase);
        m_terrainEffect->SetFloat(m_terrainEffect->GetParameterByName(NULL, "g_SelectionIntensity"),
                                  pulse * 0.25f + 0.75f);
        g_device->SetStreamSource(0, m_vertexBuffer, 0, sizeof(TerrainVertex));
        UINT passes = 0;
        m_terrainEffect->Begin(&passes, 0);
        m_terrainEffect->BeginPass(0);
        g_device->SetIndices(m_frameIndices->m_indices);
        g_device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, m_vertexCount, 0, m_frameIndices->m_triangles);
        m_terrainEffect->EndPass();
        m_terrainEffect->End();
    }
    for (int i = 0; i < 16; i++) {
        float intensity = cosf(2.0f * PI * g_selectionPulsePhase) * 0.25f + 0.75f;
        TerrainMeshIndexBuffer &outline = m_outlineIndices[i];
        if (outline.m_triangles > 0) {
            m_terrainEffect->SetTechnique(m_terrainEffect->GetTechniqueByName("Selected"));
            m_terrainEffect->SetFloat(m_terrainEffect->GetParameterByName(NULL, "g_SelectionIntensity"), intensity);
            g_device->SetStreamSource(0, m_vertexBuffer, 0, sizeof(TerrainVertex));
            UINT passes = 0;
            m_terrainEffect->Begin(&passes, 0);
            m_terrainEffect->BeginPass(0);
            g_device->SetIndices(outline.m_indices);
            g_device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, m_vertexCount, 0, outline.m_triangles);
            m_terrainEffect->EndPass();
            m_terrainEffect->End();
        }
    }
}

// 0x85d480
// The time since the last draw, the mesh set up again for a new map and
// brought up to date (the visibility texture only when what the player sees
// changed); the camera: over the view's centre (the world's +0x110, +0x114)
// turned to look down, tilted, and thirty units back, seen in an orthogonal
// projection the size of the panel (a pixel is a 96th of the diagonal of a
// tile); then into the attribute surface the attributes, and into the
// terrain surface, cleared to black, the terrain.
void TerrainRenderer::drawMesh()
{
    static DWORD s_lastTick;
    DWORD now = GetTickCount();
    DWORD ticks = now - s_lastTick;
    s_lastTick = now;
    float elapsed = (float)ticks * 0.001f;
    m_mesh->setUpIfMapChanged();
    unsigned int explored = 0;
    unsigned int seen = computeSeenHash(&explored);
    if (seen != m_seenHash || m_exploredHash != explored) {
        m_mesh->makeVisibilityTexture(m_view->m_player);
        m_seenHash = seen;
        m_exploredHash = explored;
    }
    m_mesh->updateFromMap(m_view->m_player);
    WorldPlayer *player = m_view->m_player;
    Matrix camera;
    camera.withTranslation(player->m_viewX, player->m_viewY + 1.0f, 0.0f);
    camera.rotate(0.0f, PI / 180.0f * 90.0f, 0.0f);
    camera.rotate(PI / 180.0f * DAT_00ab1fd0, PI / 180.0f * DAT_00ab1fd4, 0.0f);
    camera.translate(0.0f, 0.0f, -30.0f);
    D3DVector eye(camera._41, camera._42, camera._43);
    Matrix view = camera.inverse();
    // sqrtf: the float's root through the double one, divided as floats
    // (rule 74: 0.987).
    static float s_pixel = sqrtf(2.0f) / 96.0f;
    Matrix projection;
    D3DXMatrixOrthoLH(&projection, (float)m_viewRect.Width * s_pixel, (float)m_viewRect.Height * s_pixel, 0.0f,
                      1000.0f);
    Matrix worldViewProjection = view * projection;
    g_device->BeginScene();
    g_device->SetRenderTarget(0, m_drawSystem->m_terrainAttributeSurface->m_surface);
    g_device->Clear(0, NULL, D3DCLEAR_TARGET, 0, 1.0f, 0);
    g_device->SetViewport(&m_viewRect);
    m_mesh->drawAttributes(&worldViewProjection);
    g_device->SetRenderTarget(0, m_drawSystem->m_terrainSurface->m_surface);
    g_device->Clear(0, NULL, D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
    g_device->SetViewport(&m_viewRect);
    m_mesh->drawTerrain(&eye, &worldViewProjection, elapsed);
    g_device->EndScene();
}

// 0x85d870
void TerrainMesh::drawAttributes(const Matrix *worldViewProjection)
{
    g_device->SetVertexDeclaration(m_vertexDeclaration);
    m_terrainEffect->SetMatrix(m_terrainEffect->GetParameterByName(NULL, "g_mWorldViewProjection"),
                               worldViewProjection);
    m_terrainEffect->SetTexture(m_terrainEffect->GetParameterByName(NULL, "g_VisibilityTexture"),
                                m_visibilityTexture->m_texture);
    m_terrainEffect->SetInt(m_terrainEffect->GetParameterByName(NULL, "g_mapWidth"), m_mapWidth);
    m_terrainEffect->SetInt(m_terrainEffect->GetParameterByName(NULL, "g_mapHeight"), m_mapHeight);
    g_device->SetStreamSource(0, m_vertexBuffer, 0, sizeof(TerrainVertex));
    m_terrainEffect->SetTechnique(m_terrainEffect->GetTechniqueByName("Attributes"));
    UINT passes = 0;
    m_terrainEffect->Begin(&passes, 0);
    m_terrainEffect->BeginPass(0);
    g_device->SetIndices(m_tileIndices->m_indices);
    g_device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, m_vertexCount, 0, m_tileIndices->m_triangles);
    m_terrainEffect->EndPass();
    m_terrainEffect->End();
}

// 0x85d9f0
// The blocks the main view may show: their pieces drawn ("BlendTiles"). By
// default the pieces go by rank (every block's first, then every block's
// second, ...), the blocks taken in an order that keeps those whose first
// piece is alike together and the textures set only when they change; with
// DAT_00ddefbd each block's pieces in turn. TODO(decomp): the last column
// is clamped to the map's height and the last row to its width, kept.
// The queue's tests of a block's pieces are `size() == 0` and `!= 0`, as the
// executable tests the bytes between the ends (0.952).
void TerrainMesh::drawBlends(D3DXHANDLE tileTexture)
{
    RGE_View *view = reinterpret_cast<RGE_View *>(g_game->getMainView());
    if (view == NULL || m_map == NULL)
        return;
    int zero = 0;
    int left = Max(zero, view->m_visibleTileBounds.x) / s_chunkSize;
    zero = 0;
    int top = Max(zero, view->m_visibleTileBounds.y) / s_chunkSize;
    int right = view->m_visibleTileBounds.width;
    right = Min(m_mapHeight, right) / s_chunkSize;
    int bottom = view->m_visibleTileBounds.height;
    bottom = Min(m_mapWidth, bottom) / s_chunkSize;
    if (DAT_00ddefbd) {
        D3DXHANDLE blendTexture = m_terrainEffect->GetParameterByName(NULL, "g_BlendTexture");
        m_terrainEffect->SetTechnique(m_terrainEffect->GetTechniqueByName("BlendTiles"));
        UINT passes = 0;
        m_terrainEffect->Begin(&passes, 0);
        m_terrainEffect->BeginPass(0);
        for (int y = top; y <= bottom; y++) {
            for (int x = left; x <= right; x++) {
                TerrainMeshChunk *chunk = &m_chunks[m_chunkColumns * y + x];
                for (int i = 0; i < (int)chunk->m_pieces.size(); i++) {
                    TerrainMeshPiece *piece = chunk->m_pieces[i];
                    if (piece->m_triangles != 0) {
                        g_device->SetStreamSource(0, piece->m_vertices, 0, sizeof(TerrainVertex));
                        g_device->SetIndices(piece->m_indices);
                        m_terrainEffect->SetTexture(tileTexture, m_terrainTextures[piece->m_terrain]);
                        m_terrainEffect->SetTexture(blendTexture, m_blendTextures[piece->m_blend]);
                        m_terrainEffect->CommitChanges();
                        g_device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, piece->m_vertexCount, 0,
                                                       piece->m_triangles);
                    }
                }
            }
        }
    }
    else {
        int queued = 0;
        int count = (bottom - top + 1) * (right - left + 1);
        while (queued < count) {
            int terrain = -1;
            int blend = -1;
            for (int y = top; y <= bottom; y++) {
                for (int x = left; x <= right; x++) {
                    TerrainMeshChunk *chunk = &m_chunks[m_chunkColumns * y + x];
                    if (chunk->m_queued == 0
                        && (terrain == -1 || chunk->m_pieces.size() == 0
                            || (chunk->m_pieces[0]->m_terrain == terrain && chunk->m_pieces[0]->m_blend == blend))) {
                        g_queuedChunks[queued++] = chunk;
                        chunk->m_queued = 1;
                        if (terrain == -1 && chunk->m_pieces.size() != 0) {
                            terrain = chunk->m_pieces[0]->m_terrain;
                            blend = chunk->m_pieces[0]->m_blend;
                        }
                    }
                }
            }
        }
        D3DXHANDLE blendTexture = m_terrainEffect->GetParameterByName(NULL, "g_BlendTexture");
        m_terrainEffect->SetTechnique(m_terrainEffect->GetTechniqueByName("BlendTiles"));
        UINT passes = 0;
        unsigned int rank = 0;
        m_terrainEffect->Begin(&passes, 0);
        m_terrainEffect->BeginPass(0);
        int lastTerrain = -1;
        int lastBlend = -1;
        int drawn;
        do {
            drawn = 0;
            for (int i = 0; i < count; i++) {
                TerrainMeshChunk *chunk = g_queuedChunks[i];
                if (rank < chunk->m_pieces.size()) {
                    TerrainMeshPiece *piece = chunk->m_pieces[rank];
                    g_device->SetStreamSource(0, piece->m_vertices, 0, sizeof(TerrainVertex));
                    g_device->SetIndices(piece->m_indices);
                    if (piece->m_terrain != lastTerrain || piece->m_blend != lastBlend) {
                        lastBlend = piece->m_blend;
                        m_terrainEffect->SetTexture(tileTexture, m_terrainTextures[piece->m_terrain]);
                        m_terrainEffect->SetTexture(blendTexture, m_blendTextures[lastBlend]);
                        m_terrainEffect->CommitChanges();
                        lastTerrain = piece->m_terrain;
                    }
                    g_device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, piece->m_vertexCount, 0,
                                                   piece->m_triangles);
                    chunk = g_queuedChunks[i];
                    drawn++;
                }
                chunk->m_queued = 0;
            }
            rank++;
        } while (drawn != 0);
    }
    m_terrainEffect->EndPass();
    m_terrainEffect->End();
}

// 0x85df10
void TerrainRenderer::setRect(int x, int y, int width, int height)
{
    m_viewRect.X = x;
    m_viewRect.Y = y;
    m_viewRect.Width = width;
    m_viewRect.Height = height;
    m_viewRect.MinZ = 0.0f;
    m_viewRect.MaxZ = 1.0f;
}

// 0x85df40
// tools/greedy/ehstates.py --summary: 6 states each, none diverge; 25 executable slots split
// (slotmap.py); the first divergence is a frame slot, not a state: the
// frame's sharing, as noted below.
// 0.83 (lever cc: the clamps' arguments passed to
// Min and Max as temporaries) for the frame and registers of the long float stretch; the
// generator's draws, the calls and the stores match in order. TODO(decomp):
// the order of the four cross products' sum is not settled (two tried).
// The blur's lower bound as a temporary, 0.835.
// The row's part (rule 74) converted to float as a signed int
// (cvtdq2ps), as the executable does, not as an unsigned one; 0.838.
// The light of the land: each tile cut three by three, each part's normal
// from the slope's heights at its corners and centre (with a little noise of
// a generator seeded the same each time, except on the terrains 24 to 27,
// 35 and 37 to 39), lit from a fixed direction; then blurred by a Gaussian
// of 0.8 over three by three parts into the lighting texture's red.
void TerrainMesh::makeLightingTexture()
{
    static D3DVector s_light(-1.0f, -1.4f, -1.2f);
    s_light.unitize();
    static MersenneTwister s_random;
    s_random.seed(0x50a55fd1);
    static float s_kernel[9];
    static bool s_kernelMade;
    if (!s_kernelMade) {
        float sum = 0.0f;
        float *weight = s_kernel;
        for (int row = 0; weight < s_kernel + 9; row++) {
            for (int column = 0; column < 3; column++) {
                float value = gaussian((float)(column - 1), (float)(row - 1), 0.8f);
                sum += value;
                *weight++ = value;
            }
        }
        for (int i = 0; i < 9; i++)
            s_kernel[i] /= sum;
        s_kernelMade = true;
    }
    static std::vector<float> s_shade;
    int columns = m_mapWidth * 3;
    int rows = m_mapHeight * 3;
    s_shade.resize(rows * columns);
    float third = 1.0f / 3.0f;
    for (int row = 0; row < rows; row++) {
        unsigned int tileY = (unsigned int)row / 3;
        float top = (float)(int)(row - tileY * 3) * third;
        float bottom = top + third;
        float middle = (bottom + top) / 2.0f;
        for (int column = 0; column < columns; column++) {
            float noiseX = randomRange(s_random, -DAT_00ab1f88, DAT_00ab1f88);
            float noiseY = randomRange(s_random, -DAT_00ab1f88, DAT_00ab1f88);
            unsigned int tileX = (unsigned int)column / 3;
            float left = (float)(int)(column - tileX * 3) * third;
            float right = left + third;
            unsigned char slope = m_map->tileSlope(tileX, tileY);
            float scale = m_lightingHeightScale;
            // x87: each height's product rounded once (slopeHeightAt's
            // X87Float).
            float topLeft = slopeHeightAt(slope, left, top) * scale;
            float topRight = slopeHeightAt(slope, right, top) * scale;
            float bottomLeft = slopeHeightAt(slope, left, bottom) * scale;
            float bottomRight = slopeHeightAt(slope, right, bottom) * scale;
            float centre = slopeHeightAt(slope, (right + left) / 2.0f, middle) * scale;
            D3DVector a(-third, -third, topLeft - centre);
            D3DVector b(third, -third, topRight - centre);
            D3DVector c(-third, third, bottomLeft - centre);
            D3DVector d(third, third, bottomRight - centre);
            a.unitize();
            b.unitize();
            c.unitize();
            d.unitize();
            D3DVector normal = cross(c, a) + cross(d, c) + cross(a, b) + cross(b, d);
            switch (m_map->tileTerrain(tileX, tileY)) {
            case 24:
            case 25:
            case 26:
            case 27:
            case 35:
            case 37:
            case 38:
            case 39:
                break;
            default:
                normal.x += noiseX;
                normal.y += noiseY;
                normal.z += 0.0f;
            }
            normal.unitize();
            D3DXVECTOR3 toLight = -s_light;
            s_shade[row * columns + column] = D3DXVec3Dot(&normal, &toLight);
        }
    }
    IDirect3DSurface9 *surface = m_lightingTexture->m_surface;
    D3DLOCKED_RECT locked;
    if (surface->LockRect(&locked, NULL, 0) != D3D_OK)
        return;
    for (int row = 0; row < m_mapHeight * 3; row++) {
        unsigned char *texel = (unsigned char *)locked.pBits + locked.Pitch * row + 3;
        int zeroY = 0;
        int zeroX = 0;
        int high = 0xff;
        int low = 0;
        for (int column = 0; column < m_mapWidth * 3; column++) {
            float sum = 0.0f;
            const float *weight = s_kernel;
            for (int dy = 0; weight < s_kernel + 9; dy++) {
                int lastRow = m_mapHeight * 3 - 1;
                int y = row - 1 + dy;
                y = Min(y, lastRow);
                y = Max(zeroY, +y);
                for (int dx = 0; dx < 3; dx++) {
                    int lastColumn = m_mapWidth * 3 - 1;
                    int x = column - 1 + dx;
                    x = Min(x, lastColumn);
                    x = Max(+zeroX, +x);
                    sum = s_shade[x + m_mapWidth * y * 3] * *weight++ + sum;
                }
            }
            int value = (int)floorf(sum * 255.0f + 0.5f);
            value = Max(value, +low);
            texel[-1] = (unsigned char)Min(+value, high);
            texel[0] = 0;
            texel += 4;
        }
    }
    surface->UnlockRect();
}

// 0x85ead0
void TerrainMesh::makeVertices()
{
    TerrainVertex *vertex = NULL;
    if (m_vertexBuffer->Lock(0, 0, (void **)&vertex, 0) != D3D_OK)
        return;
    for (int y = 0; y < m_mapHeight; y++) {
        for (int x = 0; x < m_mapWidth; x++) {
            makeVertex((float)x, (float)y, 0.0f, 0.0f, vertex++);
            makeVertex((float)x, (float)y, 1.0f, 0.0f, vertex++);
            makeVertex((float)x, (float)y, 0.0f, 1.0f, vertex++);
            makeVertex((float)x, (float)y, 1.0f, 1.0f, vertex++);
        }
    }
    m_vertexBuffer->Unlock();
}

// 0x85ec60
// The tiles whose terrain or height changed since the last time mark their
// blocks (and the neighbours'); a height changed makes the ground, the
// vertices, the whole map's indices and the lighting again; either the
// terrains' indices, the marked blocks' pieces and the water's texture. The
// player is not used.
void TerrainMesh::updateFromMap(WorldPlayer *player)
{
    bool terrainChanged = false;
    bool heightChanged = false;
    for (int y = 0; y < m_mapHeight; y++) {
        for (int x = 0; x < m_mapWidth; x++) {
            RGE_Tile *tile = &m_map->m_tileRows[y][x];
            unsigned char terrain = tile->m_terrain;
            TYPE_mesh_light *light = &m_light[m_mapWidth * y + x];
            if (light->m_terrain != terrain) {
                light->m_terrain = terrain;
                markChunkDirty(x, y, true);
                terrainChanged = true;
            }
            unsigned char height = tile->m_height;
            if (light->m_height != height) {
                light->m_height = height;
                markChunkDirty(x, y, true);
                heightChanged = true;
                m_lightingDirty = true;
            }
        }
    }
    if (heightChanged) {
        updateGround();
        makeVertices();
        makeTileIndices();
    }
    if (heightChanged || terrainChanged) {
        makeTerrainIndices();
        for (int row = 0; row < m_chunkRows; row++) {
            for (int column = 0; column < m_chunkColumns; column++) {
                TerrainMeshChunk *chunk = &m_chunks[m_chunkColumns * row + column];
                if (chunk->m_dirty != 0) {
                    for (int i = 0; i < (int)chunk->m_pieces.size(); i++) {
                        if (chunk->m_pieces[i] != NULL)
                            delete chunk->m_pieces[i];
                    }
                    chunk->m_pieces.clear();
                    makeChunkPieces(chunk);
                    chunk->m_dirty = 0;
                }
            }
        }
        makeWaterTypeTexture();
    }
    if (m_lightingDirty) {
        makeLightingTexture();
        unk_0x4b8 = true;
        m_lightingDirty = false;
    }
    ViewTileFrame frame;
    frame.left = g_viewFrame[0] < g_viewFrame[2] ? g_viewFrame[0] : g_viewFrame[2];
    frame.top = g_viewFrame[1] < g_viewFrame[3] ? g_viewFrame[1] : g_viewFrame[3];
    frame.right = (g_viewFrame[0] > g_viewFrame[2] ? g_viewFrame[0] : g_viewFrame[2]) + 1;
    frame.bottom = (g_viewFrame[1] > g_viewFrame[3] ? g_viewFrame[1] : g_viewFrame[3]) + 1;
    if (m_frame.left != frame.left || m_frame.top != frame.top || m_frame.right != frame.right
        || m_frame.bottom != frame.bottom) {
        m_frame = frame;
        makeFrameIndices();
    }
    if (m_drawnOutlineCount == g_outlinedAreaCount)
        return;
    int i;
    for (i = 0; i < g_outlinedAreaCount; i++) {
        if (i >= 18)
            break;
        if (m_drawnOutlines[i].m_left != g_outlinedAreas[i].m_left || m_drawnOutlines[i].m_top != g_outlinedAreas[i].m_top
            || m_drawnOutlines[i].m_right != g_outlinedAreas[i].m_right || m_drawnOutlines[i].m_bottom != g_outlinedAreas[i].m_bottom) {
            m_drawnOutlines[i] = g_outlinedAreas[i];
            makeOutlineIndices(i);
        }
    }
    for (i = g_outlinedAreaCount; i < m_drawnOutlineCount; i++) {
        TileRect none = {};
        m_drawnOutlines[i] = none;
        makeOutlineIndices(i);
    }
    m_drawnOutlineCount = g_outlinedAreaCount < 18 ? g_outlinedAreaCount : 18;
}

// 0x85f010
// A texel a tile: green where the player sees it, red where it has seen it.
void TerrainMesh::makeVisibilityTexture(WorldPlayer *player)
{
    IDirect3DSurface9 *surface = m_visibilityTexture->m_surface;
    D3DLOCKED_RECT locked;
    if (surface->LockRect(&locked, NULL, 0) != D3D_OK)
        return;
    for (int y = 0; y < m_mapHeight; y++) {
        unsigned char *texel = (unsigned char *)locked.pBits + locked.Pitch * y + 1;
        for (int x = 0; x < m_mapWidth; x++) {
            unsigned char seen = getTileVisibility(x, y, player);
            texel[1] = seen != 0 ? 0xff : 0;
            texel[0] = seen == 0xf ? 0xff : 0;
            texel += 4;
        }
    }
    surface->UnlockRect();
}

// 0x85f0d0
// For each tile, the water's depth in the visibility texture's blue and its
// alpha (land, shallows, medium and deep water: g_waterShades), and in the
// water texture 0xff, 0 for the shallows.
void TerrainMesh::makeWaterTypeTexture()
{
    IDirect3DSurface9 *visibility = m_visibilityTexture->m_surface;
    IDirect3DSurface9 *water = m_waterTypeTexture->m_surface;
    D3DLOCKED_RECT visibilityRect;
    D3DLOCKED_RECT waterRect;
    HRESULT visibilityResult = visibility->LockRect(&visibilityRect, NULL, 0);
    HRESULT waterResult = water->LockRect(&waterRect, NULL, 0);
    if (visibilityResult != D3D_OK || waterResult != D3D_OK)
        return;
    for (int y = 0; y < m_mapHeight; y++) {
        unsigned char *shades = (unsigned char *)visibilityRect.pBits + visibilityRect.Pitch * y;
        unsigned char *waters = (unsigned char *)waterRect.pBits + waterRect.Pitch * y;
        for (int x = 0; x < m_mapWidth; x++) {
            Terrain *terrain = getTerrainAt(x, y);
            waters[x] = 0xff;
            if (terrain->isWaterDeep()) {
                shades[x * 4] = (unsigned char)DAT_00ab1eec;
                shades[x * 4 + 3] = (unsigned char)DAT_00ab1ef0;
            }
            else if (terrain->isWaterMedium()) {
                shades[x * 4] = (unsigned char)DAT_00ab1ee4;
                shades[x * 4 + 3] = (unsigned char)DAT_00ab1ee8;
            }
            else if (terrain->isWaterShallow() || terrain->isWalkableShallows()) {
                shades[x * 4] = (unsigned char)DAT_00ab1edc;
                shades[x * 4 + 3] = (unsigned char)DAT_00ab1ee0;
                waters[x] = 0;
            }
            else {
                shades[x * 4] = (unsigned char)DAT_00ab1ed4;
                shades[x * 4 + 3] = (unsigned char)DAT_00ab1ed8;
            }
        }
    }
    visibility->UnlockRect();
    water->UnlockRect();
}
