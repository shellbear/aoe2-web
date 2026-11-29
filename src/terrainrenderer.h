// terrainrenderer.h: the terrain's renderer of a view (TerrainRenderer, by
// RTTI; 0x30 bytes, a class /sdl zeroes) and the mesh it draws the terrain
// with (TerrainMesh, by RTTI; 0x4c0 bytes). Every view (view.h) makes one
// renderer and sets it up for itself; the renderer sees the keys first (an
// IHookKeyAndCommands), which tune the terrain's normals while a debugging
// mode is on.
//
// Original path: not known; terrainrenderer.cpp, directly in the source
// directory, is provisional. The code of both classes lies together from
// about 0x8569b0 to 0x85fee0, between TRIBE_Effects's (teffects.cpp) and
// TRIBE_Map's (tmap.cpp): in a block linked in the order of the names that
// fits two files of the old engine's directory, terrainmesh.cpp and
// terrainrenderer.cpp, but the mesh's slot 1 (0x85c9a0) lies after the
// renderer's, so they are kept in one here. Every member name is ours.
//
// Partly reconstructed: the renderer's constructor, destructor, slots and
// setup (0x85b4f0); the mesh's constructor, destructor and setup
// (0x85b960) with what they call. The rest is declared.

#pragma once

#include <stddef.h>

#include <memory>
#include <vector>

#include "engine/render/drawsystem.h"
#include "engine/result.h"
#include "ihookkeyandcommands.h"
#include "matrix.h"
#include "x87.h"

class RGE_Map;
class RGE_View;
class WorldPlayer;
struct TerrainVertex;

// An index buffer of the mesh and what it draws (0xc bytes, class not
// known): the terrain whose texture it is drawn with and its triangles. Its
// implicit constructor (0x857180) and destructor (0x857d20) are the ones the
// mesh's array of them is made and unwound with.
struct TerrainMeshIndexBuffer {
    int m_terrain = 0;                  // +0x0
    com_ptr<IDirect3DIndexBuffer9> m_indices;   // +0x4
    int m_triangles = 0;                // +0x8
};

// A piece of a block of the mesh (0x1c bytes, class not known): the tiles of
// the block a terrain blends over with one of the blend textures, with
// vertices and indices of their own (0x858f60). Its constructor (0x8570a0)
// clears the first four numbers and the two buffers.
struct TerrainMeshPiece {
    int m_terrain = 0;                  // +0x0, the terrain drawn (its m_terrainToDraw, or itself)
    int m_blend = 0;                    // +0x4, the blend texture (0 to 8)
    int m_drawLevel = 0;                // +0x8, the terrain's
    int m_triangles = 0;                // +0xc
    int m_vertexCount;                  // +0x10
    com_ptr<IDirect3DVertexBuffer9> m_vertices; // +0x14
    com_ptr<IDirect3DIndexBuffer9> m_indices;   // +0x18
};

// A block of the mesh (0x30 bytes, class not known): a square of tiles
// (0x85beb0: s_chunkSize a side, less at the map's right and bottom edges)
// and its list of pieces. Its implicit constructor (0x857110, which the
// blocks' resize calls for each new one) makes it dirty and not queued.
struct TerrainMeshChunk {
    int m_x;                            // +0x0, in tiles
    int m_y;                            // +0x4
    int m_width;                        // +0x8
    int m_height;                       // +0xc
    int m_dirty = 1;                    // +0x10, its pieces to be made again (0x85c850)
    int m_queued = 0;                   // +0x14, while the blends' draw lists it (0x85d9f0)
    char unk_0x18[0x8];                 // +0x18
    std::vector<TerrainMeshPiece *> m_pieces; // +0x20
    int unk_0x2c;                       // +0x2c
};

// A grid of heights, one a tile (0x14 bytes).
struct TerrainHeightGrid {
    // Inline; 0x8577d0 is the copy kept out of line for unwinding.
    ~TerrainHeightGrid() {}

    int m_width = 0;                    // +0x0
    int m_height = 0;                   // +0x4
    std::vector<float> m_values;        // +0x8
};
// A grid of normals, one a tile (0x14 bytes).
struct TerrainNormalGrid {
    // Inline; 0x857820 is the copy kept out of line for unwinding.
    ~TerrainNormalGrid() {}

    int m_width = 0;                    // +0x0
    int m_height = 0;                   // +0x4
    std::vector<D3DVector> m_values;      // +0x8
};
// The land's shape under the mesh (0x28 bytes, class not known): the
// heights of the tiles' corners and the normals made from them.
struct TerrainMeshGround {
    // 0x85b4a0: both grids made width by height.
    void resize(int width, int height);
    // 0x85a190: each corner's normal from the heights of its four
    // neighbours (clamped to the grid).
    void computeNormals();
    // 0x85c8c0: the normal at a corner, clamped to the grid.
    D3DVector *getNormalAt(int x, int y);
    // 0x85c940: the normal at the corner nearest a place.
    D3DVector *getNearestNormal(float x, float y);

    TerrainHeightGrid m_heights;              // +0x0
    TerrainNormalGrid m_normals;              // +0x14
};

// A tile's light (8 bytes, aligned to 8; class not known): 0x85b960 makes
// one for each tile of the map, magenta and 0.
// Its third and fourth bytes are the tile's terrain and height as the mesh
// last took them (0x85ec60).
struct alignas(8) TYPE_mesh_light {
    union {
        unsigned int color;             // +0x0
        struct {
            unsigned char unk_0x0;
            unsigned char unk_0x1;
            unsigned char m_terrain;    // +0x2
            unsigned char m_height;     // +0x3
        };
    };
    int unk_0x4;                        // +0x4
};

// A rectangle of tiles: left, top, right and bottom (class not known; the
// views' outlines of what is selected, view.cpp's 0xde1040, are the same).
// The constructor's last loop clears 18.
struct TileRect {
    int m_left;
    int m_top;
    int m_right;
    int m_bottom;
};

// The same, as the mesh keeps the views' frame (each zero to begin with).
struct ViewTileFrame {
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
};

// A cell of the blend textures' 8 by 8 grid: its corners in texture
// coordinates (0x8586f0).
struct BlendTextureCell {
    float u0;   // +0x0
    float v0;   // +0x4
    float u1;   // +0x8
    float v1;   // +0xc
};

// The mesh of the terrain (0x4c0 bytes): it keeps resources of the device.
class TerrainMesh : public DeviceResourceUserBase {
public:
    // 0x8571e0: the effects "Terrain" and "Water", 0x85c170's and
    // 0x85c5e0's, then 0x8586f0; the first failure into *result stops it.
    explicit TerrainMesh(Result *result);
    // 0x857d70 (0x858260 deleting, slot 0): 0x858ba0, then the lights.
    ~TerrainMesh() override;
    void ReleaseResources() override;                           // slot 1, 0x85c9a0
    void AcquireResources() override;                           // slot 2, 0x858290

    // 0x85b960: what the renderer's setup calls last: the map's size and
    // the three textures of the terrain, then 0x85c380, the light block
    // (+0x380) and 0x8582c0.
    Result setUp();
    // 0x85c170: the nine blend textures (m_blendTextures) from the
    // terrain's storage point; the first that fails stops it.
    Result loadBlendTextures();
    // 0x85c5e0: the four normal maps of the water (m_waterNormals) and
    // the sky's texture, from the terrain's storage point.
    Result loadWaterTextures();
    // 0x8586f0: the corners of the 31 blend cells, each a cell of an 8 by
    // 8 grid (a table of the grid's cells gives each cell's index).
    void makeBlendCells();
    // 0x85c380: a texture for each terrain the map draws as itself (its
    // m_terrainToDraw -1): "textures\\<picture>_00_COLOR.png".
    Result loadTerrainTextures();
    // 0x8582c0: the vertex buffer (four vertices a tile) and the vertex
    // declaration.
    Result makeVertexBuffer();
    // 0x85beb0: the blocks (m_chunks) cut again for the map's size.
    void makeChunks();
    // 0x858ba0: the blocks' pieces deleted, then the blocks.
    void deleteChunks();
    // 0x8585b0: set up again (0x85b960) when the world's map is another or
    // of another size; a failure ends the program.
    void setUpIfMapChanged();
    // 0x858b50: the six indices of a tile's two triangles (its four
    // vertices from `first`), split along the other diagonal when `flip`.
    static void makeTileTriangles(int *indices, int first, char flip);
    // 0x858d80: the index buffer of every tile (m_tileIndices).
    void makeTileIndices();
    // 0x858f60: a block's pieces: for each terrain, the tiles of other
    // terrains next to it that it blends over, a piece for each blend
    // texture; then the pieces sorted.
    void makeChunkPieces(TerrainMeshChunk *chunk);
    // 0x859d90: the index buffer of the outline of a selection rectangle
    // (m_drawnOutlines[index]) into m_outlineIndices[index].
    void makeOutlineIndices(int index);
    // 0x85a0c0: the heights of the tiles' corners, then their normals.
    void updateGround();
    // 0x85a530: the index buffer of the tiles in the rectangle m_frame
    // (m_frameIndices).
    void makeFrameIndices();
    // 0x85a750: the index buffers of each terrain's tiles (m_terrainIndices).
    void makeTerrainIndices();
    // 0x85a9d0: the block a tile is in.
    TerrainMeshChunk *getChunkAt(int x, int y);
    // 0x85aa10: 1 when a tile of a slope splits along its other diagonal,
    // else 0.
    static int slopeFlipsDiagonal(int slope);
    // 0x85aa50: how far up a place inside a tile of a slope is (0 to 1),
    // unrounded (x87.h).
    static X87Float slopeHeightAt(int slope, float x, float y);
    // 0x85abc0: how the player sees a tile (clamped to the map): 0xf in
    // sight, 0x80 explored, 0 not.
    unsigned char getTileVisibility(int x, int y, WorldPlayer *player);
    // 0x85b7c0: a vertex of a tile's corner with the blend texture's
    // coordinates.
    void makeBlendVertex(float x, float y, float dx, float dy, float u, float v, TerrainVertex *vertex);
    // 0x85bfe0: a vertex of a tile's corner (x + dx, y + dy).
    void makeVertex(float x, float y, float dx, float dy, TerrainVertex *vertex);
    // 0x85c850: the block of a tile marked to be made again, and with
    // `neighbours` the blocks of its eight neighbours too.
    void markChunkDirty(int x, int y, bool neighbours);
    // 0x85c9d0: the terrain drawn: the tiles, the blends, the water, the
    // debugging light map and the selections.
    void drawTerrain(const D3DVector *eye, const Matrix *worldViewProjection, float elapsed);
    // 0x85d870: the attributes of the terrain drawn (into the attribute
    // surface).
    void drawAttributes(const Matrix *worldViewProjection);
    // 0x85d9f0: the blends of the blocks in view drawn.
    void drawBlends(D3DXHANDLE tileTexture);
    // 0x85df40: the lighting texture made: the slopes' shading, three
    // texels a tile, with a little noise, blurred.
    void makeLightingTexture();
    // 0x85ead0: the vertices of every tile (four each).
    void makeVertices();
    // 0x85ec60: what changed on the map taken into the mesh: the tiles'
    // terrains and heights, the lighting, the selection rectangle and the
    // treaty timer's town areas' outlines.
    void updateFromMap(WorldPlayer *player);
    // 0x85f010: the visibility texture made from what the player sees.
    void makeVisibilityTexture(WorldPlayer *player);
    // 0x85f0d0: the water's texture and the visibility's alpha made from
    // the tiles' terrains.
    void makeWaterTypeTexture();

    com_ptr<IDirect3DVertexBuffer9> m_vertexBuffer;             // +0x4, 0x8582c0
    int m_vertexCount = 0;                                      // +0x8, four a tile
    std::vector<TerrainMeshIndexBuffer> m_terrainIndices;                           // +0xc
    std::unique_ptr<TerrainMeshIndexBuffer> m_tileIndices;                      // +0x18
    std::unique_ptr<TerrainMeshIndexBuffer> unk_0x1c;                      // +0x1c
    std::unique_ptr<TerrainMeshIndexBuffer> m_frameIndices;                      // +0x20
    TerrainMeshIndexBuffer m_outlineIndices[16];                                   // +0x24
    com_ptr<IDirect3DVertexDeclaration9> m_vertexDeclaration;   // +0xe4, 0x8582c0
    com_ptr<ID3DXEffect> m_terrainEffect;                       // +0xe8, "Terrain"
    com_ptr<ID3DXEffect> m_waterEffect;                         // +0xec, "Water"
    RGE_Map *m_map = NULL;                                      // +0xf0, the world's (0x85b960)
    int m_mapWidth = 0;                                         // +0xf4
    int m_mapHeight = 0;                                        // +0xf8
    int m_chunkColumns = 0;                                     // +0xfc
    int m_chunkRows = 0;                                        // +0x100
    std::vector<TerrainMeshChunk> m_chunks;                      // +0x104, m_chunkColumns by m_chunkRows
    std::unique_ptr<Surface> m_visibilityTexture;               // +0x110, "Terrain visibility texture"
    std::unique_ptr<Surface> m_lightingTexture;                 // +0x114, "Terrain lighting texture"
    std::unique_ptr<Surface> m_waterTypeTexture;                // +0x118, "Terrain Water Type texture"
    float m_heightScale;                                            // +0x11c
    float m_lightingHeightScale;                                            // +0x120
    bool unk_0x124 = false;                                     // +0x124
    std::vector<com_ptr<IDirect3DTexture9>> m_terrainTextures;  // +0x128, one a terrain (0x85c380)
    com_ptr<IDirect3DTexture9> m_blendTextures[9];              // +0x134, "blends\\*.png" (0x85c170)
    std::vector<com_ptr<IDirect3DTexture9>> m_waterNormals;     // +0x158, "water\\normal0-3.png" (0x85c5e0)
    com_ptr<IDirect3DTexture9> m_skyTexture;                    // +0x164, "water\\sky_hemisphere.png"
    BlendTextureCell m_blendCells[31];                              // +0x168, 0x8586f0
    TerrainMeshGround m_ground;                                  // +0x358
    TYPE_mesh_light *m_light = NULL;                            // +0x380, one a tile (new[])
    ViewTileFrame m_frame;                                    // +0x384, the views' frame of tiles, as drawn
    TileRect m_drawnOutlines[18];                               // +0x394, the town areas' outlines, as drawn
    int m_drawnOutlineCount;                                              // +0x4b4, how many of them
    bool unk_0x4b8 = true;                                      // +0x4b8
    bool m_lightingDirty = true;                                      // +0x4b9
    int unk_0x4bc = 0;                                          // +0x4bc
};

class TerrainRenderer : public IHookKeyAndCommands {
public:
    TerrainRenderer();                                          // 0x857730
    ~TerrainRenderer();                                         // 0x857fc0

    // 0x85b110: while a debugging mode is on (g_terrainDebugMode), '[' and
    // ']' (0xdb, 0xdd) lower and raise the value the mode tunes; `fine`
    // makes the step a fifth, else `coarse` five times. True: taken.
    bool HookKey(int key, int unk1, int coarse, int unk3, int fine) override;  // slot 0
    // 0x85acc0: the chat's commands "getfps", "setmaxfps <rate>" and
    // "setcamaccel <0 to 255>", answered in the chat. True: taken.
    bool HookCommand(const String &command) override;           // slot 1

    // 0x85b4f0: sets itself up for a view: its mesh.
    Result setUpForView(RGE_View *view);
    // 0x8586c0: a rectangle of the terrain surface filled with opaque black
    // through the device (the colour given is not used).
    void clearRect(const RECT *rect, unsigned int color);
    // 0x858470: a number that changes when what the view's player sees of
    // the map does (two halves of counts, and a running mix), and in
    // *explored a second one for what it has explored.
    unsigned int computeSeenHash(unsigned int *explored);
    // 0x85d480: the terrain drawn with the mesh: the mesh brought up to
    // date, the camera, then the attributes and the terrain.
    void drawMesh();
    // 0x85df10: the view's panel in the window; +0x18 to 0 and +0x1c to 1.
    void setRect(int x, int y, int width, int height);

    TDrawSystem *m_drawSystem = NULL;                           // +0x4, the game's
    // +0x8: the view's panel in the window (setRect), the device's
    // viewport; zeroed as one.
    D3DVIEWPORT9 m_viewRect = {};
    std::unique_ptr<TerrainMesh> m_mesh;                        // +0x20
    unsigned int m_seenHash = 0;                                // +0x24, 0x858470's
    unsigned int m_exploredHash = 0;                            // +0x28
    RGE_View *m_view = NULL;                                    // +0x2c
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TerrainRenderer, m_mesh) == 0x20, "");
static_assert(offsetof(TerrainRenderer, m_view) == 0x2c, "");
static_assert(sizeof(TerrainRenderer) == 0x30, "");
static_assert(sizeof(TerrainMeshIndexBuffer) == 0xc, "");
static_assert(sizeof(TerrainMeshChunk) == 0x30, "");
static_assert(offsetof(TerrainMesh, m_outlineIndices) == 0x24, "");
static_assert(offsetof(TerrainMesh, m_map) == 0xf0, "");
static_assert(offsetof(TerrainMesh, m_visibilityTexture) == 0x110, "");
static_assert(offsetof(TerrainMesh, unk_0x124) == 0x124, "");
static_assert(offsetof(TerrainMesh, m_skyTexture) == 0x164, "");
static_assert(offsetof(TerrainMesh, m_blendCells) == 0x168, "");
static_assert(offsetof(TerrainMesh, m_ground) == 0x358, "");
static_assert(sizeof(TerrainMeshGround) == 0x28, "");
static_assert(sizeof(TerrainMeshPiece) == 0x1c, "");
static_assert(offsetof(TerrainMesh, m_light) == 0x380, "");
static_assert(offsetof(TerrainMesh, m_drawnOutlines) == 0x394, "");
static_assert(offsetof(TerrainMesh, unk_0x4b8) == 0x4b8, "");
static_assert(sizeof(TerrainMesh) == 0x4c0, "");
#endif

// What the terrain draws (0xab1f1c, 0xab1f1d: the tiles and the blends, both
// on), the debugging light map (0xddefbc) and the blends block by block
// (0xddefbd, rather than rank by rank).
extern bool DAT_00ab1f1c;
extern bool DAT_00ab1f1d;
extern bool DAT_00ddefbc;
extern bool DAT_00ddefbd;
// The camera's turn and tilt in degrees (0xab1fd0, 0xab1fd4: 45 and 30).
extern float DAT_00ab1fd0;
extern float DAT_00ab1fd4;
// The noise of the lighting's normals (0xab1f88, 0.5).
extern float DAT_00ab1f88;
// The water's shades, a depth and an alpha for land, the shallows, medium
// and deep water (0xab1ed4 to 0xab1ef0).
extern int DAT_00ab1ed4;
extern int DAT_00ab1ed8;
extern int DAT_00ab1edc;
extern int DAT_00ab1ee0;
extern int DAT_00ab1ee4;
extern int DAT_00ab1ee8;
extern int DAT_00ab1eec;
extern int DAT_00ab1ef0;
// The water's two normal maps' offsets and scale, as the effect takes them
// (0xddefc0, 0xddefd0), and the selections' pulse, 0 to 1 (0xddefe0).
extern float g_waterScaleOffsetA[4];
extern float g_waterScaleOffsetB[4];
extern float g_selectionPulsePhase;
// The blocks the blends' draw takes in turn (0xddefe8).
extern TerrainMeshChunk *g_queuedChunks[100];

// What the debugging keys tune (0 for nothing, 1 to 6 the values below;
// 0xddefb8).
extern int DAT_00ddefb8;
// The terrain's normals: two scales, two velocities and two azimuths in
// degrees (0xab1ebc to 0xab1ed0).
extern float g_waterNormalScale0;          // NormalScale0
extern float g_waterNormalVelocity0;          // NormalVelocity0
extern float g_waterNormalAzimuth0;          // NormalAzimuth0
extern float g_waterNormalScale1;          // NormalScale1
extern float g_waterNormalVelocity1;          // NormalVelocity1
extern float g_waterNormalAzimuth1;          // NormalAzimuth1
