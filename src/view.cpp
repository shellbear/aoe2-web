// view.cpp: the view of a world (view.h).
//
// Written here: the constructor and destructor, the world and the player, the
// frame of the map shown, whether the view draws apart, and the small
// functions they call; the views' shared tables read from the data files
// (0x876a50) and freed (0x875130), the neighbours' blending masks
// (0x8767b0), the tiles' edges (0x877980), the view's
// own drawing area (0x875080) and its size in tiles (0x878df0); the drawing
// (slot 15, 0x879700), the building placed (slot 60, 0x879f70),
// draw_view (0x87b900) and the whole drawing at level 10 (0x87e9b0) with what it calls: the records of what is drawn
// (DrawRecordList: frames, figures, their pool, reset and layers), the
// figures' spans and drawing, the tiles' edge shapes and boxes, the
// pointer's tile and object, the flashing objects, the areas' line tables;
// slot 61 (the objects near a point); its place (slot 59, 0x87ddb0); the
// scrolls of the records (0x8785f0) and of the terrain buffer (0x878810);
// the walk of the tiles at a level (0x87e150) and its picks
// (0x87c910, 0x87cad0); DrawRecordList's destructor, whose code lies in the file; a
// tile's terrain drawn (0x87ada0, which this build never reaches) with what
// it calls: the blends (0x874d40, 0x878030), the slopes' corner masks
// (0x875740 to 0x876550), a slope's shape made (0x878a00) and a tile's shape
// drawn (0x87abb0). Not reconstructed yet: the view's slots 54 to 57 and
// 60, and the functions in view.h marked so.

#include "view.h"

#include <stdlib.h>
#include <string.h>

#include "Decomp/Placeholders.h"
#include "aspritelist.h"
#include "comb_obj.h"
#include "engine/core/clamp.h"
#include "engine/core/errors.h"
#include "engine/core/timesystem.h"
#include "engine/core/rect.h"
#include "engine/filesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/render/drawarea.h"
#include "engine/render/drawsystem.h"
#include "engine/render/mousepointer.h"
#include "engine/render/sprite.h"
#include "engine/render/shape.h"
#include "engine/strings/strings.h"
#include "engine/ui/panelposition.h"
#include "engine/ui/standardcursors.h"
#include "game/game.h"
#include "game/world.h"
#include "game/world/worldplayer.h"
#include "m_s_obj.h"
#include "map.h"
#include "obstructionmanager.h"
#include "paletteresource.h"
#include "spanlist.h"
#include "stat_obj.h"
#include "t_b_obj.h"
#include "vw_main.h"

// The interface's colours (stat_obj.cpp declares them too).
extern unsigned char g_paletteLightGray;
extern unsigned char g_paletteRed;
extern unsigned char g_paletteYellow;

// Not reconstructed yet.

// The tile being drawn (0xddeed0, its row; 0xddeed4, its column), read by
// the records (DrawRecordList::addFrame); after the map's obstruction manager
// (0xddeecc, map.cpp's data).
extern int g_drawnTileY;
extern int g_drawnTileX;
// Two palette entries (0xab4cc3, src/Decomp/Data.cpp; 0xab4cc4): the
// outline and shadow colours of the frames drawn, a bar's colours.
extern unsigned char g_paletteRed;
extern unsigned char g_paletteGreen;

// Defined here.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }


// The frame of the map's tiles the views show (0xab4cb0, -1 for none).
int g_viewFrame[4] = {-1, -1, -1, -1};

// The views' shared state the constructor and the destructor reset (0xde0700
// to 0xde1168; what each holds is not known). The runs the constructor
// clears are kept apart: two words in them it leaves alone
// (0xddfc64, 0xddfcac).
int g_viewCornerPixelX;
int g_viewCornerPixelY;
int g_viewTablesLoaded;
unsigned char **g_loadedIcmTables;           // the VIEW_ICM.DAT blocks once read
int g_viewNotVisibleTiles;
int g_viewNotFogTiles;
// The frames the views drew (draw counts them; 0xde101c), and a number draw
// sets to 0 first (0xde1020).
int g_viewFramesDrawn;
int g_viewTerrainTilesDrawn;
// The terrain's pixels a slope's shape was last made from (0xde1024, by
// makeSlopeShape at 0x878a00).
unsigned char *g_slopeSourcePixels;
// The outlined areas (the treaty timer's town areas): tiles' rectangles.
// The views' shared tables (view.h; 0x876a50 reads them, 0x875130 frees
// them). The neighbours' blending masks 0x8767b0 makes: four numbers per
// combination (0xddfba8) and the same as bits (0xddfbac).
void *g_blendMaskIndices;
void *g_blendMaskBits;
unsigned char *g_viewIcmTables[10];
unsigned char *g_tileShapeTemplates[17];
TShape *g_flatTileShape;
// FilterMaps.dat: 17 blocks (0xddfc20).
unsigned char *g_filterMaps[17];
int g_outlinedAreaCount;
// LoqMaps.dat: 17 blocks (0xddfc68).
unsigned char *g_loqMaps[17];
int g_editorGridSpacing;
// LightMaps.dat: 18 blocks (0xddfcb0).
unsigned char *g_lightMaps[18];
// PatternMasks.dat: 40 blocks (0xddfcf8).
unsigned char *g_patternMasks[40];
// blendomatic_x1.dat: nine ways of blending one terrain into another
// (0xddfd98 to 0xde035c), 0xa4 bytes each.
struct TerrainBlendMode {
    int size;                       // +0x0, the bytes of each tile
    unsigned int *unk_0x4;          // +0x4, `size` numbers
    unsigned char *tiles[31];       // +0x8, null for none
    bool present[31];               // +0x84
};
TerrainBlendMode g_blendModes[9];
// The widths of the 49 rows of a tile's diamond: 1, 5, ... 97, ... 5, 1
// (0xde0360).
int g_tileRowWidths[49];
// The viewed player's explored and visible bits while a view draws
// (0xde035c, 0xde0424).
unsigned int g_viewExploredMask;
unsigned int g_viewVisibleMask;
// Whether the records keep their frames in order (0xde0428), with their
// shapes (0xde0429); the colour of a bar's edges (0xde042a); the outline
// colour a frame is recorded with (0xde042c, its owner's or flashing).
char g_drawsOccludedOutline;
char g_drawsAsOccluder;
unsigned char g_shadowColor;
int g_occludedOutlineColor;
PickCandidate g_pickedObjects[60];
// The depth of the views' drawing (0xde1010): 1 while one draws.
int g_viewDrawDepth;
// The word of the tile being drawn (0xde102c); where and when the pointer
// left the selection's target (0xde1030 to 0xde1038) and whether it was on
// one (0xde103c).
unsigned int g_drawnTileVisibility;
unsigned int g_recentTargetTime;
int g_recentTargetX;
int g_recentTargetY;
int g_pointerOnTarget;
TileRect g_outlinedAreas[18];
// The colours of the palette's entries the terrain's blends mix (0xad14a0,
// two words each: red in the high half and green in the low half of the
// first, blue in the second). It lies among the data of a file of
// the 0x44xxxx units, far from the views'; nothing in the executable writes it,
// so it stays zero. Defined here, its only readers' file.
unsigned int g_blendPaletteColors[256][2];

// 0x431a20 (the code the linker shares for a `return 0` of one argument)
int RGE_View::alwaysSeen(RGE_Static_Object *object)
{
    return 0;
}

// 0x873910
// TODO(decomp): the pool's tables of blocks are made by SpanPool::Resize,
// as growRecords grows them (the linker kept one copy for both pools).
DrawRecordList::DrawRecordList(int count, int growBy, int recordSize, int firstRow, int lastRow, int layers)
{
    m_growBy = growBy;
    m_recordSize = recordSize;
    m_blocks = NULL;
    m_rowOffset = -firstRow;
    m_blockSizes = NULL;
    m_blockCapacity = 8;
    m_layerCount = layers <= 40 ? layers : 40;
    m_blockCount = 0;
    m_free = NULL;
    m_block = -1;
    m_index = -1;
    m_total = 0;
    m_available = 0;
    m_rowCount = lastRow - firstRow + 1;
    setLayers(0, m_layerCount);
    m_rows = static_cast<DrawRecord **>(calloc(m_rowCount, sizeof(DrawRecord *)));
    m_layerFirst = static_cast<DrawRecord **>(calloc(m_layerCount + 1, sizeof(DrawRecord *)));
    m_layerLast = static_cast<DrawRecord **>(calloc(m_layerCount + 1, sizeof(DrawRecord *)));
    m_orderedCapacity = 100;
    m_orderedCount = 0;
    m_ordered = static_cast<DrawRecord **>(calloc(100, sizeof(DrawRecord *)));
    resetCounters();
    reinterpret_cast<SpanPool *>(this)->Resize(8);
    growRecords(count);
    m_pendingBox = NULL;
}

// 0x873a20
// 0.968: the stores and calls follow the executable; it zeroes five members
// through a register where this build writes the constant.
RGE_View::RGE_View(Panel *parent, const ui::Rect &rect, bool unk)
    : Panel(parent, PanelPosition(rect)), m_visibleTileBounds(0, 0, 0, 0), m_dragPointerHider(false)
{
    m_deviceMode = 0;
    m_terrainDrawMode = 1;
    m_drawsObjects = true;
    m_drawArea = NULL;
    m_deviceBuffers[0] = NULL;
    m_deviceBuffers[1] = NULL;
    m_deviceBuffers[2] = NULL;
    m_deviceBuffers[3] = NULL;
    m_tileWidth = 0;
    m_tileHeight = 0;
    m_tileHalfWidth = 0;
    m_tileHalfHeight = 0;
    m_elevHeight = 0;
    m_tileCount = ShortPoint();
    m_center = ShortPoint();
    m_viewPixel = ShortPoint();
    m_viewTile = ShortPoint();
    m_firstTileScreen = ShortPoint();
    m_firstTile = ShortPoint();
    m_cornerPixelX = 0;
    m_cornerPixelY = 0;
    m_deviceBufferIndex = 0;
    m_countsDrawnTerrains = 0;
    m_world = NULL;
    m_player = NULL;
    m_map = NULL;
    g_viewCornerPixelX = 0;
    g_viewCornerPixelY = m_cornerPixelY;
    m_lastX = -9999.0f;
    m_lastY = -9999.0f;
    m_drawLevel = 0;
    m_previousFrameKept = 0;
    m_dragMode = 0;
    m_dragX = -1;
    m_dragY = -1;
    m_movedObjects[0] = NULL;
    m_movedObjects[1] = NULL;
    m_movedObjects[2] = NULL;
    m_movedObjects[3] = NULL;
    m_movedObjects[4] = NULL;
    set_selected_area(-1, -1, -1, -1);
    m_changedSpans[0] = NULL;
    m_changedSpans[1] = NULL;
    m_changedSpans[2] = NULL;
    unk_0x36c = 0;
    m_areaLineStarts = NULL;
    m_areaLineCount = 0;
    unk_0x378 = 0;
    m_attributeLineStarts = NULL;
    m_attributeLineCount = 0;
    unk_0x384 = static_cast<unsigned char *>(malloc(0x100));
    unk_0x388 = static_cast<unsigned char *>(malloc(0x100));
    for (int i = 0; i < 0x100; i++) {
        unk_0x388[i] = static_cast<unsigned char>(i);
        unk_0x384[i] = static_cast<unsigned char>(i) | 0x20;
    }
    m_tileEdges = NULL;
    m_blockEdges = NULL;
    m_terrainOffsetX = 0;
    m_terrainOffsetY = 0;
    for (int i = 0; i < 5; i++) {
        m_pickCandidates[i] = NULL;
        m_pickCandidateCounts[i] = 0;
    }
    m_hasPointerObject = 0;
    m_pointerObjectId = 0x80000000;
    m_pointerHelpId = -2;
    m_animations = NULL;
    m_flashCount = 0;
    m_flashCapacity = 0x3d;
    m_flashes = static_cast<ObjectFlash *>(calloc(0x3d, 0x14));
    for (int i = 0; i < 10; i++)
        g_viewIcmTables[i] = NULL;
    for (int i = 0; i < 17; i++) {
        g_tileShapeTemplates[i] = NULL;
        g_filterMaps[i] = NULL;
        g_loqMaps[i] = NULL;
    }
    g_flatTileShape = NULL;
    for (int i = 0; i < 18; i++)
        g_lightMaps[i] = NULL;
    for (int i = 0; i < 40; i++)
        g_patternMasks[i] = NULL;
    m_ownArea = NULL;
    m_parentArea = NULL;
    m_drawsApart = false;
    setDrawsApart(false);
    g_viewNotVisibleTiles = 0;
    g_viewNotFogTiles = 0;
    m_terrainRenderer = new TerrainRenderer();
    for (TileRect *entry = g_outlinedAreas; entry < g_outlinedAreas + 18; entry++) {
        entry->m_left = 0;
        entry->m_top = 0;
        entry->m_right = 0;
        entry->m_bottom = 0;
    }
    if (g_game->draw_system->m_drawType == 3)
        m_deviceMode = 2;
    m_parentArea = parent->m_renderArea;
    m_countsDrawnTerrains = unk;
    m_drawArea = NULL;
    FatalOnFailure(loadTileEdges());
    for (int i = 0; i < 5; i++) {
        m_pickCandidates[i] = calloc(0x3c, 0x14);
        m_pickCandidateCounts[i] = 0;
    }
    loadSharedTables();
    FatalOnFailure(m_terrainRenderer->setUpForView(this));
    g_game->draw_system->LoadPalette("clf_pal", 1);
    g_game->draw_system->LoadPalette("pal_2", 2);
    g_game->draw_system->LoadPalette("pal_3", 3);
    g_game->draw_system->LoadPalette("pal_4", 4);
    g_game->draw_system->LoadPalette("pal_5", 5);
    g_game->draw_system->LoadPalette("pal_6", 6);
}

// 0x874260
DrawRecordList::~DrawRecordList()
{
    for (int i = 0; i < m_blockCount; i++) {
        if (m_blocks[i] != NULL) {
            free(m_blocks[i]);
            m_blocks[i] = NULL;
        }
    }
    if (m_blocks != NULL) {
        free(m_blocks);
        m_blocks = NULL;
    }
    if (m_blockSizes != NULL) {
        free(m_blockSizes);
        m_blockSizes = NULL;
    }
    if (m_rows != NULL) {
        free(m_rows);
        m_rows = NULL;
    }
    if (m_layerFirst != NULL) {
        free(m_layerFirst);
        m_layerFirst = NULL;
    }
    if (m_layerLast != NULL) {
        free(m_layerLast);
        m_layerLast = NULL;
    }
    if (m_ordered != NULL) {
        free(m_ordered);
        m_ordered = NULL;
    }
}

// 0x874350, 0x874660 (deleting)
RGE_View::~RGE_View()
{
    deleteDeviceBuffers();
    g_viewTablesLoaded = 0;
    g_loadedIcmTables = 0;
    if (m_terrainRenderer != NULL) {
        delete m_terrainRenderer;
        m_terrainRenderer = NULL;
    }
    freeSharedTables();
    if (m_areaLineStarts != NULL) {
        free(m_areaLineStarts);
        m_areaLineStarts = NULL;
    }
    if (m_attributeLineStarts != NULL) {
        free(m_attributeLineStarts);
        m_attributeLineStarts = NULL;
    }
    if (unk_0x384 != NULL) {
        free(unk_0x384);
        unk_0x384 = NULL;
    }
    if (unk_0x388 != NULL) {
        free(unk_0x388);
        unk_0x388 = NULL;
    }
    if (m_changedSpans[0] != NULL) {
        delete m_changedSpans[0];
        m_changedSpans[0] = NULL;
    }
    if (m_changedSpans[1] != NULL) {
        delete m_changedSpans[1];
        m_changedSpans[1] = NULL;
    }
    if (m_changedSpans[2] != NULL) {
        delete m_changedSpans[2];
        m_changedSpans[2] = NULL;
    }
    if (m_tileEdges != NULL) {
        free(m_tileEdges);
        m_tileEdges = NULL;
    }
    if (m_blockEdges != NULL) {
        free(m_blockEdges);
        m_blockEdges = NULL;
    }
    g_shapeRenderer = NULL;
    for (int i = 0; i < 5; i++) {
        if (m_pickCandidates[i] != NULL) {
            free(m_pickCandidates[i]);
            m_pickCandidates[i] = NULL;
        }
    }
    if (m_flashes != NULL) {
        free(m_flashes);
        m_flashes = NULL;
    }
    freeAnimations();
    if (m_ownArea != NULL) {
        delete m_ownArea;
        m_ownArea = NULL;
    }
}

// 0x874690
// A frame of an object in view (not a wall: class 0x22; a combat object
// counts only while its +0x188 is clear) drawn on a tile the viewed player
// does not see, while the view draws (g_viewDrawDepth), is counted
// (g_viewNotVisibleTiles). The frame goes at the end of its row's list; its box is
// the sprite's when it gave one (taken), else the frame's.
// TODO(decomp): the kind, the point count and +0x2e are cleared by one
// store of a word at +0x2c in the executable; three stores here.
void DrawRecordList::addFrame(SLPHeader *data, SLPFrame *frame, int row, int x, int y, int flags,
                           unsigned char *colorTable, int playerColor, int layer, int id, TShape *shape,
                           int frameIndex)
{
    if (layer > m_lastLayer || layer < m_firstLayer)
        return;
    if (g_viewDrawDepth != 0 && layer > 5 && (g_unifiedVisMapRows[g_drawnTileY][g_drawnTileX] & g_viewExploredMask) == 0 && id > 0) {
        RGE_Static_Object *object = static_cast<RGE_Static_Object *>(g_game->world->m_objects[id]);
        if (object != NULL && object->m_master->m_objectClass != 0x22
            && (object->m_master->m_masterType < 0x32 || static_cast<RGE_Combat_Object *>(object)->m_multiUnifiedPoints == 0))
            g_viewNotVisibleTiles++;
    }
    int hotspotX = frame->hotspotX + x;
    int hotspotY = frame->hotspotY + y;
    if (x > m_right || frame->width + x <= m_left || y > m_bottom || frame->height + y <= m_top)
        return;
    row += m_rowOffset;
    if (row < 0 || row >= m_rowCount)
        return;
    DrawRecord *record = newRecord();
    DrawRecord *last = m_rows[row];
    if (last != NULL) {
        for (DrawRecord *next = last->next; next != NULL; next = next->next)
            last = next;
        last->next = record;
    } else {
        m_rows[row] = record;
    }
    record->m_id = id;
    record->m_flags = flags;
    record->m_data = data;
    record->m_colorTable = colorTable;
    record->m_playerColor = playerColor;
    record->m_layer = layer;
    record->m_frame = frame;
    record->next = NULL;
    record->nextInLayer = NULL;
    record->x = x;
    record->y = y;
    record->m_kind = 0;
    record->m_pointCount = 0;
    record->unk_0x2e = 0;
    if (m_pendingBox != NULL) {
        record->m_shape.box[0] = m_pendingBox[0] + (short)hotspotX;
        record->m_shape.box[1] = m_pendingBox[1] + (short)hotspotY;
        record->m_shape.box[2] = m_pendingBox[2] + (short)hotspotX;
        record->m_shape.box[3] = m_pendingBox[3] + (short)hotspotY;
        m_pendingBox = NULL;
    } else {
        record->m_shape.box[0] = (short)x;
        record->m_shape.box[1] = (short)y;
        record->m_shape.box[2] = (short)frame->width + (short)x - 1;
        record->m_shape.box[3] = (short)frame->height + (short)y - 1;
    }
    record->m_shape.box[4] = (short)hotspotX;
    record->m_shape.box[5] = (short)hotspotY;
    record->m_shape.unk_0x3c = 0;
    if (g_drawsAsOccluder == 0) {
        shape = NULL;
        frameIndex = 0;
    }
    record->m_shape.shape = shape;
    record->m_shape.frameIndex = frameIndex;
    if (g_drawsOccludedOutline != 0) {
        if (m_orderedCount >= m_orderedCapacity) {
            m_orderedCapacity += 100;
            DrawRecord **ordered =
                static_cast<DrawRecord **>(calloc(m_orderedCapacity, sizeof(DrawRecord *)));
            unsigned char *from = reinterpret_cast<unsigned char *>(m_ordered);
            unsigned char *to = reinterpret_cast<unsigned char *>(ordered);
            for (int count = m_orderedCount * 4; count != 0; count--)
                *to++ = *from++;
            free(m_ordered);
            m_ordered = ordered;
        }
        record->m_shape.outlineColor = g_occludedOutlineColor;
        m_ordered[m_orderedCount] = record;
        m_orderedCount++;
    }
}

// 0x874920
DrawRecord *DrawRecordList::addFigure(char kind, int row, int p0, int p1, int p2, int p3, int p4, int p5,
                                           int p6, int p7, int layer, int flags, int id)
{
    if (layer > m_lastLayer || layer < m_firstLayer)
        return NULL;
    row += m_rowOffset;
    if (row < 0 || row >= m_rowCount)
        return NULL;
    DrawRecord *record = newRecord();
    record->next = m_rows[row];
    m_rows[row] = record;
    record->m_id = id;
    record->m_flags = flags;
    record->m_kind = kind;
    record->unk_0x2e = 0;
    record->m_points[0] = p0;
    record->m_points[1] = p1;
    record->m_points[2] = p2;
    record->m_points[3] = p3;
    record->m_points[4] = p4;
    record->m_points[5] = p5;
    record->m_points[6] = p6;
    record->m_layer = layer;
    record->m_points[7] = p7;
    record->nextInLayer = NULL;
    record->m_frame = NULL;
    record->x = 0;
    record->y = 0;
    record->m_data = NULL;
    record->m_colorTable = NULL;
    record->m_playerColor = 0;
    record->m_pointCount = 0;
    return record;
}

// 0x874a10
// Kind 1 a quadrangle's four sides, 2 and 3 the lines of the box filled
// (whole groups of four pixels), 4 the box's frame, 5 a line, 6 an
// octagon's eight sides, 7 a line through the points, 8 closed.
void RGE_View::addFigureSpans(DrawRecord *record, SpanList *spans)
{
    if (record == NULL || spans == NULL)
        return;
    short *p = record->m_points;
    if (record->m_kind == 1) {
        spans->AddLine(p[0], p[1], p[2], p[3]);
        spans->AddLine(p[2], p[3], p[4], p[5]);
        spans->AddLine(p[4], p[5], p[6], p[7]);
        spans->AddLine(p[6], p[7], p[0], p[1]);
    }
    if (record->m_kind == 2 || record->m_kind == 3) {
        int left = p[0] & ~3;
        int right = p[2] | 3;
        int top = p[1];
        int bottom = p[3];
        AscendingOrder(top, bottom);
        for (int line = top; line <= bottom; line++)
            spans->AddSpan(left, right, line);
    }
    if (record->m_kind == 4) {
        int left = p[0];
        int right = p[2];
        AscendingOrder(left, right);
        int leftStart = left & ~3;
        int leftEnd = left | 3;
        int rightStart = right & ~3;
        int rightEnd = right | 3;
        int top = p[1];
        int bottom = p[3];
        AscendingOrder(top, bottom);
        spans->AddSpan(leftStart, rightEnd, top);
        spans->AddSpan(leftStart, rightEnd, bottom);
        for (int line = top + 1; line < bottom; line++) {
            spans->AddSpan(leftStart, leftEnd, line);
            spans->AddSpan(rightStart, rightEnd, line);
        }
    }
    if (record->m_kind == 5)
        spans->AddLine(p[0], p[1], p[2], p[3]);
    if (record->m_kind == 6) {
        spans->AddLine(p[0], p[1], p[2], p[3]);
        spans->AddLine(p[2], p[3], p[4], p[5]);
        spans->AddLine(p[4], p[5], p[6], p[7]);
        spans->AddLine(p[6], p[7], p[8], p[9]);
        spans->AddLine(p[8], p[9], p[10], p[11]);
        spans->AddLine(p[10], p[11], p[12], p[13]);
        spans->AddLine(p[12], p[13], p[14], p[15]);
        spans->AddLine(p[14], p[15], p[0], p[1]);
    }
    if (record->m_kind == 7 || record->m_kind == 8) {
        unsigned int count = record->m_pointCount;
        for (unsigned int i = 0; i < count; i++)
            spans->AddLine(p[i], p[i + 8], p[i + 1], p[i + 9]);
        if (record->m_kind == 8)
            spans->AddLine(p[count], p[count + 8], p[0], p[8]);
    }
}

// 0x874d40
// A terrain blended over a tile's shape through the blend's cells of the
// sides it borders (the cells of a side 0 to 15 moved by the tile's parity):
// each pixel the lowest of the cells' weights (0x80 with none), the base's
// pixel at 0x80, the overlay's at 0, else the two mixed by their colours
// (g_blendPaletteColors) and the mix looked up in the last of the VIEW_ICM tables.
// The rows are the tile diamond's, each a single run of colours.
// TODO(decomp): the executable mixes the pixel in an __asm block (it saves
// ebx, esi and edi itself around it); the browser cannot compile it, so it
// is written as the C it does (layout of a block no source compiles to).
// The colours' table is never written by the executable: every mix is
// entry 0 of the table, kept. Same 0.716 for that: the cells' list, the
// rows' heads and the weights' search match in order; the block makes the
// executable keep its locals in the frame (0x5c bytes against 0x2c).
// The run's width test as `<= 0x3f`, the executable's constant
// (0.723).
bool RGE_View::blendWithCells(TShape *shape, int frame, TShape *baseShape, int baseFrame, TShape *overlayShape,
                            int overlayFrame, unsigned int borders, int blend, char parity)
{
    SLPFrame *target = &shape->m_frames[frame];
    unsigned char *commands = reinterpret_cast<unsigned char *>(shape->m_data) + target->commandTable;
    unsigned char *baseRows =
        reinterpret_cast<unsigned char *>(baseShape->m_data) + baseShape->m_frames[baseFrame].commandTable;
    unsigned char **tables = g_viewIcmTables;
    unsigned char *overlayRows = reinterpret_cast<unsigned char *>(overlayShape->m_data)
                                 + overlayShape->m_frames[overlayFrame].commandTable;
    unsigned char *cells = static_cast<unsigned char *>(g_blendMaskIndices) + borders * 4;
    unsigned char *weights[4];
    int count = 0;
    for (int i = 0; i < 4; i++) {
        unsigned char cell = cells[i];
        if (cell != 0xff) {
            if (cell < 16)
                cell += parity;
            weights[count++] = g_blendModes[blend].tiles[cell];
        }
    }
    int pixel = 0;
    for (int row = 0; row < shape->m_frames[frame].height; row++) {
        int width = g_tileRowWidths[row];
        unsigned char *out = reinterpret_cast<unsigned char *>(shape->m_data)
                             + reinterpret_cast<unsigned int *>(commands)[row];
        unsigned char *base = reinterpret_cast<unsigned char *>(baseShape->m_data)
                              + reinterpret_cast<unsigned int *>(baseRows)[row];
        unsigned char *over = reinterpret_cast<unsigned char *>(overlayShape->m_data)
                              + reinterpret_cast<unsigned int *>(overlayRows)[row];
        unsigned char *put = out + 1;
        if (width <= 0x3f) {
            base++;
            over++;
            *out = (unsigned char)(width << 2);
        } else {
            base += 2;
            *out = (unsigned char)((width >> 4) & 0xf0 | 2);
            *put = (unsigned char)width;
            put = out + 2;
            over += 2;
        }
        for (int column = 0; column < width; column++) {
            unsigned char weight = 0x80;
            for (int i = 0; i < count; i++) {
                if (weights[i][pixel] < weight)
                    weight = weights[i][pixel];
            }
            unsigned int baseShare = weight * 2;
            if (baseShare >= 0x100) {
                *put = *base;
            } else if (baseShare == 0) {
                *put = *over;
            } else {
                unsigned int overShare = 0x100 - baseShare;
                unsigned int red = g_blendPaletteColors[*base][0] * baseShare >> 16;
                unsigned int green = g_blendPaletteColors[*base][0] * baseShare & 0xffff;
                unsigned int blue = g_blendPaletteColors[*base][1] * baseShare;
                red += g_blendPaletteColors[*over][0] * overShare >> 16;
                green += g_blendPaletteColors[*over][0] * overShare & 0xffff;
                blue += g_blendPaletteColors[*over][1] * overShare;
                *put = tables[9][(red & 0xf800) >> 1 | (green & 0xf800) >> 6 | (blue & 0xf800) >> 11];
            }
            put++;
            base++;
            over++;
            pixel++;
        }
        *put = 0xf;
    }
    return true;
}

// 0x875080
void RGE_View::makeOwnArea()
{
    if (m_ownArea == NULL) {
        m_ownArea = new TDrawArea("Full Map Buffer", true);
        if (m_ownArea != NULL)
            m_ownArea->Init(g_game->draw_system, m_parentArea->m_width, m_parentArea->m_height, 7, 0);
    }
}

// 0x875130
// The blocks were made with new[] but most are freed with the scalar delete
// (operator delete(p, 1)): kept as the executable has it.
void RGE_View::freeSharedTables()
{
    for (int i = 0; i < 10; i++) {
        if (g_viewIcmTables[i] != NULL) {
            delete g_viewIcmTables[i];
            g_viewIcmTables[i] = NULL;
        }
    }
    for (int i = 0; i < 17; i++) {
        if (g_tileShapeTemplates[i] != NULL) {
            delete g_tileShapeTemplates[i];
            g_tileShapeTemplates[i] = NULL;
        }
    }
    for (int i = 0; i < 17; i++) {
        if (g_filterMaps[i] != NULL) {
            delete g_filterMaps[i];
            g_filterMaps[i] = NULL;
        }
    }
    for (int i = 0; i < 18; i++) {
        if (g_lightMaps[i] != NULL) {
            delete g_lightMaps[i];
            g_lightMaps[i] = NULL;
        }
    }
    for (int i = 0; i < 40; i++) {
        if (g_patternMasks[i] != NULL) {
            delete g_patternMasks[i];
            g_patternMasks[i] = NULL;
        }
    }
    for (int mode = 0; mode < 9; mode++) {
        for (int tile = 0; tile < 31; tile++) {
            if (g_blendModes[mode].tiles[tile] != NULL) {
                delete[] g_blendModes[mode].tiles[tile];
                g_blendModes[mode].tiles[tile] = NULL;
            }
            g_blendModes[mode].present[tile] = false;
        }
        if (g_blendModes[mode].unk_0x4 != NULL) {
            delete[] g_blendModes[mode].unk_0x4;
            g_blendModes[mode].unk_0x4 = NULL;
        }
    }
    if (g_blendMaskBits != NULL) {
        delete[] (unsigned char *)g_blendMaskBits;
        g_blendMaskBits = NULL;
    }
    if (g_blendMaskIndices != NULL) {
        delete[] (unsigned char *)g_blendMaskIndices;
        g_blendMaskIndices = NULL;
    }
    if (g_flatTileShape != NULL) {
        delete g_flatTileShape;
        g_flatTileShape = NULL;
    }
    for (int i = 0; i < 17; i++) {
        if (g_loqMaps[i] != NULL) {
            delete g_loqMaps[i];
            g_loqMaps[i] = NULL;
        }
    }
}

// Whether a side of a tile is drawn with a mask of its own: it is there and
// neither corner beside it is (inline: the executable has no copy).
inline bool sideShows(bool side, bool cornerA, bool cornerB)
{
    bool shown = !cornerA ? side : false;
    return !cornerB ? shown : false;
}

// 0x8752d0
// The figures as addFigureSpans has them; kind 2 is a bar: its rows from
// the box's top to its bottom, the part from the left to p[4] in one colour
// (g_paletteGreen) when p[5] is set and the part from p[6] to the right in
// another (g_paletteRed) when p[7] is, then its right side and its bottom
// (g_shadowColor); 0x80 for all three when erased.
// TODO(decomp): the bar's top and bottom are put in order into copies that
// nothing reads (the rows run from p[1] to p[3] as they are); kept.
void RGE_View::drawFigure(DrawRecord *record, TDrawArea *area, bool erase)
{
    if (record == NULL || area == NULL)
        return;
    unsigned char color = 0x80;
    if (!erase)
        color = (unsigned char)record->m_flags;
    short *p = record->m_points;
    if (record->m_kind == 1) {
        area->DrawLineSpans(p[0], p[1], p[2], p[3], color, &g_shapeDrawer);
        area->DrawLineSpans(p[2], p[3], p[4], p[5], color, &g_shapeDrawer);
        area->DrawLineSpans(p[4], p[5], p[6], p[7], color, &g_shapeDrawer);
        area->DrawLineSpans(p[6], p[7], p[0], p[1], color, &g_shapeDrawer);
    }
    if (record->m_kind == 2) {
        int top = p[1];
        int bottom = p[3];
        int orderedTop = top;
        int orderedBottom = bottom;
        AscendingOrder(orderedTop, orderedBottom);
        unsigned char rightColor;
        unsigned char edgeColor;
        unsigned char leftColor;
        if (erase) {
            rightColor = 0x80;
            edgeColor = 0x80;
            leftColor = 0x80;
        } else {
            rightColor = g_paletteRed;
            leftColor = g_paletteGreen;
            edgeColor = g_shadowColor;
        }
        for (int line = top; line <= bottom; line++) {
            if (p[5] != 0)
                area->DrawLineSpans(p[0], line, p[4], line, leftColor, &g_shapeDrawer);
            if (p[7] != 0)
                area->DrawLineSpans(p[6], line, p[2], line, rightColor, &g_shapeDrawer);
        }
        area->DrawLineSpans(p[2], p[1], p[2], p[3], edgeColor, &g_shapeDrawer);
        area->DrawLineSpans(p[0], p[3], p[2], p[3], edgeColor, &g_shapeDrawer);
    }
    if (record->m_kind == 4) {
        area->DrawLineSpans(p[0], p[1], p[2], p[1], color, &g_shapeDrawer);
        area->DrawLineSpans(p[0], p[3], p[2], p[3], color, &g_shapeDrawer);
        area->DrawLineSpans(p[0], p[1], p[0], p[3], color, &g_shapeDrawer);
        area->DrawLineSpans(p[2], p[1], p[2], p[3], color, &g_shapeDrawer);
    }
    if (record->m_kind == 5)
        area->DrawLineSpans(p[0], p[1], p[2], p[3], color, &g_shapeDrawer);
    if (record->m_kind == 6) {
        area->DrawLineSpans(p[0], p[1], p[2], p[3], color, &g_shapeDrawer);
        area->DrawLineSpans(p[2], p[3], p[4], p[5], color, &g_shapeDrawer);
        area->DrawLineSpans(p[4], p[5], p[6], p[7], color, &g_shapeDrawer);
        area->DrawLineSpans(p[6], p[7], p[8], p[9], color, &g_shapeDrawer);
        area->DrawLineSpans(p[8], p[9], p[10], p[11], color, &g_shapeDrawer);
        area->DrawLineSpans(p[10], p[11], p[12], p[13], color, &g_shapeDrawer);
        area->DrawLineSpans(p[12], p[13], p[14], p[15], color, &g_shapeDrawer);
        area->DrawLineSpans(p[14], p[15], p[0], p[1], color, &g_shapeDrawer);
    }
    if (record->m_kind == 7 || record->m_kind == 8) {
        unsigned int count = record->m_pointCount;
        for (unsigned int i = 0; i < count; i++)
            area->DrawLineSpans(p[i], p[i + 8], p[i + 1], p[i + 9], color, &g_shapeDrawer);
        if (record->m_kind == 8)
            area->DrawLineSpans(p[count], p[count + 8], p[0], p[8], color, &g_shapeDrawer);
    }
}

// 0x8756e0
DrawRecord *DrawRecordList::newRecord()
{
    if (m_available == 0)
        growRecords(m_growBy);
    DrawRecord *record = m_free;
    if (record != NULL) {
        m_available--;
        m_free = record->next;
        return record;
    }
    int index = m_index;
    int block = m_block;
    record = &m_blocks[block][index];
    m_available--;
    m_index = index + 1;
    if (index + 1 == m_blockSizes[block]) {
        block++;
        m_index = 0;
        if (block == m_blockCount)
            block = -1;
        m_block = block;
    }
    return record;
}

// The slopes' corner shapes (0x875740 to 0x876550): the masks of
// PatternMasks.dat (g_patternMasks, from 4 on) a slope of the tile gets by
// the slopes of its eight neighbours (s_viewNeighbours' order; -1 beyond the
// map, 0 a level tile), put in the list in order.
#define VIEW_PUT_MASK(index)              \
    {                                     \
        masks[*count] = g_patternMasks[index]; \
        (*count)++;                       \
    }

// 0x875740
void RGE_View::masksOfSlope13(int *slopes, unsigned char **masks, int *count)
{
    *count = 0;
    int level = (slopes[3] == 0) + (slopes[7] == 0) + (slopes[6] == 0);
    if (slopes[1] == 0)
        VIEW_PUT_MASK(30);
    if (level > 1)
        VIEW_PUT_MASK(31);
    if (slopes[6] == 0 || slopes[6] == 6 || slopes[6] == 14 || slopes[6] == 16)
        VIEW_PUT_MASK(9);
    if (slopes[7] == 0 || slopes[7] == 8 || slopes[6] == 14 || slopes[6] == 15)
        VIEW_PUT_MASK(6);
    if (slopes[3] == 1)
        VIEW_PUT_MASK(22);
    if (slopes[3] == 9)
        VIEW_PUT_MASK(22);
    if (slopes[7] == 1)
        VIEW_PUT_MASK(23);
    if (slopes[7] == 9)
        VIEW_PUT_MASK(23);
    if (slopes[4] == 1)
        VIEW_PUT_MASK(23);
    if (slopes[4] == 9)
        VIEW_PUT_MASK(23);
    if (slopes[5] == 1)
        VIEW_PUT_MASK(20);
    if (slopes[5] == 9)
        VIEW_PUT_MASK(20);
    if (slopes[6] == 1)
        VIEW_PUT_MASK(20);
    if (slopes[6] == 9)
        VIEW_PUT_MASK(20);
}

// 0x8758b0
void RGE_View::masksOfSlope14(int *slopes, unsigned char **masks, int *count)
{
    *count = 0;
    if ((slopes[1] == 0) + (slopes[5] == 0) + (slopes[4] == 0) > 1)
        VIEW_PUT_MASK(33);
    if (slopes[3] == 0)
        VIEW_PUT_MASK(32);
    if (slopes[4] == 0 || slopes[4] == 15 || slopes[4] == 13 || slopes[4] == 7)
        VIEW_PUT_MASK(4);
    if (slopes[5] == 0 || slopes[5] == 16 || slopes[5] == 13 || slopes[5] == 5)
        VIEW_PUT_MASK(11);
    if (slopes[2] == 0)
        VIEW_PUT_MASK(20);
    if (slopes[0] == 0)
        VIEW_PUT_MASK(23);
    if (slopes[7] == 2 || slopes[7] == 10)
        VIEW_PUT_MASK(23);
    if (slopes[4] == 2 || slopes[4] == 10)
        VIEW_PUT_MASK(23);
    if (slopes[6] == 2 || slopes[6] == 10)
        VIEW_PUT_MASK(20);
    if (slopes[5] == 2 || slopes[5] == 10)
        VIEW_PUT_MASK(20);
}

// 0x8759e0
void RGE_View::masksOfSlope15(int *slopes, unsigned char **masks, int *count)
{
    *count = 0;
    int level = (slopes[2] == 0) + (slopes[6] == 0) + (slopes[5] == 0);
    if (slopes[0] == 0)
        VIEW_PUT_MASK(26);
    if (level > 1)
        VIEW_PUT_MASK(27);
    if (slopes[0] == 3 || slopes[0] == 11 || slopes[0] == 5 || slopes[0] == 6)
        VIEW_PUT_MASK(26);
    if (slopes[5] == 0 || slopes[5] == 16 || slopes[5] == 13 || slopes[5] == 5) {
        VIEW_PUT_MASK(11);
    } else {
        if (slopes[1] == 0)
            VIEW_PUT_MASK(36);
        if (slopes[1] == 2 || slopes[1] == 10)
            VIEW_PUT_MASK(36);
        if (slopes[5] == 2 || slopes[5] == 10)
            VIEW_PUT_MASK(14);
    }
    if (slopes[6] == 0 || slopes[6] == 16 || slopes[6] == 14 || slopes[6] == 6) {
        VIEW_PUT_MASK(9);
    } else {
        if (slopes[3] == 0)
            VIEW_PUT_MASK(37);
        if (slopes[6] == 1 || slopes[6] == 9)
            VIEW_PUT_MASK(14);
    }
    if (slopes[4] == 14)
        VIEW_PUT_MASK(21);
    if (slopes[7] == 13)
        VIEW_PUT_MASK(26);
}

// 0x875b30
void RGE_View::masksOfSlope16(int *slopes, unsigned char **masks, int *count)
{
    *count = 0;
    int level = (slopes[0] == 0) + (slopes[7] == 0) + (slopes[4] == 0);
    if (slopes[2] == 0)
        VIEW_PUT_MASK(28);
    if (level > 1)
        VIEW_PUT_MASK(29);
    if (slopes[2] == 4 || slopes[2] == 12 || slopes[2] == 7 || slopes[2] == 8)
        VIEW_PUT_MASK(28);
    if (slopes[4] == 0 || slopes[4] == 15 || slopes[4] == 13 || slopes[4] == 7) {
        VIEW_PUT_MASK(4);
    } else {
        if (slopes[1] == 0)
            VIEW_PUT_MASK(34);
        if (slopes[1] == 2 || slopes[1] == 10)
            VIEW_PUT_MASK(34);
        if (slopes[4] == 2 || slopes[4] == 10)
            VIEW_PUT_MASK(12);
    }
    if (slopes[7] == 0 || slopes[7] == 15 || slopes[7] == 14 || slopes[7] == 8) {
        VIEW_PUT_MASK(6);
    } else {
        if (slopes[3] == 0)
            VIEW_PUT_MASK(35);
        if (slopes[7] == 1 || slopes[7] == 9)
            VIEW_PUT_MASK(12);
    }
    if (slopes[5] == 14)
        VIEW_PUT_MASK(22);
    if (slopes[6] == 13)
        VIEW_PUT_MASK(28);
}

// 0x875c80
void RGE_View::masksOfSlope1(int *slopes, unsigned char **masks, int *count)
{
    if (slopes == NULL || masks == NULL)
        return;
    *count = 0;
    int level = (slopes[1] == 0) + (slopes[5] == 0) + (slopes[4] == 0);
    if (slopes[3] == 0)
        VIEW_PUT_MASK(18);
    if (level > 1)
        VIEW_PUT_MASK(19);
    if (slopes[4] == 0 || slopes[4] == 2 || slopes[4] == 10 || slopes[4] == 6 || slopes[4] == 3 || slopes[4] == 11) {
        VIEW_PUT_MASK(8);
    } else if (slopes[0] == 0) {
        VIEW_PUT_MASK(26);
    }
    if (slopes[5] == 0 || slopes[5] == 4 || slopes[5] == 12 || slopes[5] == 8 || slopes[5] == 2 || slopes[5] == 10) {
        VIEW_PUT_MASK(7);
    } else if (slopes[2] == 0) {
        VIEW_PUT_MASK(28);
    }
    if (slopes[5] == 13)
        VIEW_PUT_MASK(22);
    if (slopes[6] == 13)
        VIEW_PUT_MASK(22);
    if (slopes[2] == 0)
        VIEW_PUT_MASK(22);
    if (slopes[4] == 13)
        VIEW_PUT_MASK(21);
    if (slopes[7] == 13)
        VIEW_PUT_MASK(21);
    if (slopes[0] == 0)
        VIEW_PUT_MASK(21);
}

// 0x875dd0
void RGE_View::masksOfSlope2(int *slopes, unsigned char **masks, int *count)
{
    *count = 0;
    int level = (slopes[3] == 0) + (slopes[7] == 0) + (slopes[6] == 0);
    if (slopes[1] == 0)
        VIEW_PUT_MASK(16);
    if (level > 1)
        VIEW_PUT_MASK(17);
    if (slopes[7] == 0 || slopes[7] == 1 || slopes[7] == 9 || slopes[7] == 5 || slopes[7] == 3 || slopes[7] == 11) {
        VIEW_PUT_MASK(10);
    } else if (slopes[0] == 0) {
        VIEW_PUT_MASK(26);
    }
    if (slopes[6] == 0 || slopes[6] == 1 || slopes[6] == 9 || slopes[6] == 7 || slopes[6] == 4 || slopes[6] == 12) {
        VIEW_PUT_MASK(5);
    } else if (slopes[2] == 0) {
        VIEW_PUT_MASK(28);
    }
    if (slopes[4] == 14)
        VIEW_PUT_MASK(21);
    if (slopes[7] == 14)
        VIEW_PUT_MASK(21);
    if (slopes[0] == 0)
        VIEW_PUT_MASK(21);
    if (slopes[6] == 14)
        VIEW_PUT_MASK(22);
    if (slopes[5] == 14)
        VIEW_PUT_MASK(22);
    if (slopes[2] == 0)
        VIEW_PUT_MASK(22);
}

// 0x875f10
void RGE_View::masksOfSlope3(int *slopes, unsigned char **masks, int *count)
{
    *count = 0;
    int level = (slopes[2] == 0) + (slopes[6] == 0) + (slopes[5] == 0);
    if (slopes[0] == 0)
        VIEW_PUT_MASK(12);
    if (level > 1)
        VIEW_PUT_MASK(13);
    if (slopes[5] == 0 || slopes[5] == 4 || slopes[5] == 12 || slopes[5] == 8 || slopes[5] == 2 || slopes[5] == 10) {
        VIEW_PUT_MASK(7);
    } else if (slopes[1] == 0) {
        VIEW_PUT_MASK(34);
    }
    if (slopes[6] == 0 || slopes[6] == 1 || slopes[6] == 9 || slopes[6] == 7 || slopes[6] == 4 || slopes[6] == 12) {
        VIEW_PUT_MASK(5);
    } else if (slopes[3] == 0) {
        VIEW_PUT_MASK(35);
    }
}

// 0x875ff0
void RGE_View::masksOfSlope4(int *slopes, unsigned char **masks, int *count)
{
    *count = 0;
    int level = (slopes[0] == 0) + (slopes[7] == 0) + (slopes[4] == 0);
    if (slopes[2] == 0)
        VIEW_PUT_MASK(14);
    if (level > 1)
        VIEW_PUT_MASK(15);
    if (slopes[7] == 0 || slopes[7] == 1 || slopes[7] == 9 || slopes[7] == 5 || slopes[7] == 3 || slopes[7] == 11) {
        VIEW_PUT_MASK(10);
    } else if (slopes[3] == 0) {
        VIEW_PUT_MASK(37);
    }
    if (slopes[4] == 0 || slopes[4] == 2 || slopes[4] == 10 || slopes[4] == 6 || slopes[4] == 3 || slopes[4] == 11) {
        VIEW_PUT_MASK(8);
    } else if (slopes[1] == 0) {
        VIEW_PUT_MASK(36);
    }
}

// 0x8760d0
void RGE_View::masksOfSlope5(int *slopes, unsigned char **masks, int *count)
{
    *count = 0;
    if (slopes[7] == 0 || slopes[7] == 8 || slopes[7] == 14 || slopes[7] == 15) {
        VIEW_PUT_MASK(6);
    } else {
        if (slopes[0] == 0)
            VIEW_PUT_MASK(12);
        if (slopes[3] == 0)
            VIEW_PUT_MASK(35);
    }
    if (slopes[5] == 0 || slopes[5] == 4 || slopes[5] == 12 || slopes[5] == 8 || slopes[5] == 2 || slopes[5] == 10) {
        VIEW_PUT_MASK(7);
    } else {
        if (slopes[1] == 0 || slopes[1] == 2 || slopes[1] == 10)
            VIEW_PUT_MASK(34);
        if (slopes[2] == 0 || slopes[2] == 4 || slopes[2] == 12)
            VIEW_PUT_MASK(28);
    }
    if ((slopes[3] == 1 || slopes[3] == 9) && (slopes[7] == 3 || slopes[7] == 11))
        VIEW_PUT_MASK(35);
    if ((slopes[7] == 1 || slopes[7] == 9) && (slopes[0] == 3 || slopes[0] == 11))
        VIEW_PUT_MASK(12);
    if (slopes[5] == 13)
        VIEW_PUT_MASK(22);
    if (slopes[6] == 13)
        VIEW_PUT_MASK(22);
    if (slopes[4] == 1)
        VIEW_PUT_MASK(23);
    if (slopes[4] == 9)
        VIEW_PUT_MASK(23);
    if (slopes[2] == 0)
        VIEW_PUT_MASK(28);
}

// 0x876250
void RGE_View::masksOfSlope6(int *slopes, unsigned char **masks, int *count)
{
    *count = 0;
    if (slopes[4] == 0 || slopes[4] == 7 || slopes[4] == 13 || slopes[4] == 15) {
        VIEW_PUT_MASK(4);
    } else {
        if (slopes[0] == 0)
            VIEW_PUT_MASK(12);
        if (slopes[1] == 0)
            VIEW_PUT_MASK(34);
    }
    if (slopes[6] == 0 || slopes[6] == 4 || slopes[6] == 12 || slopes[6] == 7 || slopes[6] == 1 || slopes[6] == 9) {
        VIEW_PUT_MASK(5);
    } else {
        if (slopes[3] == 0 || slopes[3] == 1 || slopes[3] == 9)
            VIEW_PUT_MASK(35);
        if (slopes[2] == 0 || slopes[2] == 4 || slopes[2] == 12)
            VIEW_PUT_MASK(28);
    }
    if (slopes[7] == 2)
        VIEW_PUT_MASK(23);
    if (slopes[7] == 10)
        VIEW_PUT_MASK(23);
    if (slopes[0] == 0)
        VIEW_PUT_MASK(12);
    if (slopes[5] == 14)
        VIEW_PUT_MASK(22);
    if (slopes[2] == 0)
        VIEW_PUT_MASK(28);
    if (slopes[1] == 0)
        VIEW_PUT_MASK(34);
    if ((slopes[0] == 3 || slopes[0] == 11) && (slopes[4] == 2 || slopes[4] == 10))
        VIEW_PUT_MASK(12);
    if ((slopes[4] == 3 || slopes[4] == 11) && (slopes[1] == 2 || slopes[1] == 10))
        VIEW_PUT_MASK(34);
}

// 0x8763d0
void RGE_View::masksOfSlope7(int *slopes, unsigned char **masks, int *count)
{
    *count = 0;
    if (slopes[4] == 0 || slopes[4] == 2 || slopes[4] == 10 || slopes[4] == 6 || slopes[4] == 3 || slopes[4] == 11) {
        VIEW_PUT_MASK(8);
    } else {
        if (slopes[0] == 0 || slopes[0] == 3 || slopes[0] == 11)
            VIEW_PUT_MASK(26);
        if (slopes[1] == 0 || slopes[1] == 2 || slopes[1] == 10)
            VIEW_PUT_MASK(36);
    }
    if (slopes[6] == 0 || slopes[6] == 14 || slopes[6] == 16 || slopes[6] == 6) {
        VIEW_PUT_MASK(9);
    } else {
        if (slopes[2] == 0)
            VIEW_PUT_MASK(14);
        if (slopes[3] == 0)
            VIEW_PUT_MASK(37);
    }
    if ((slopes[3] == 1 || slopes[3] == 9) && (slopes[6] == 4 || slopes[6] == 12))
        VIEW_PUT_MASK(37);
    if ((slopes[6] == 1 || slopes[6] == 9) && (slopes[2] == 4 || slopes[2] == 12))
        VIEW_PUT_MASK(14);
    if (slopes[5] == 1)
        VIEW_PUT_MASK(20);
    if (slopes[5] == 9)
        VIEW_PUT_MASK(20);
    if (slopes[0] == 1)
        VIEW_PUT_MASK(21);
    if (slopes[0] == 9)
        VIEW_PUT_MASK(21);
    if (slopes[4] == 13)
        VIEW_PUT_MASK(21);
}

// 0x876550
void RGE_View::masksOfSlope8(int *slopes, unsigned char **masks, int *count)
{
    *count = 0;
    if (slopes[7] == 0 || slopes[7] == 1 || slopes[7] == 9 || slopes[7] == 5 || slopes[7] == 11 || slopes[7] == 3) {
        VIEW_PUT_MASK(10);
    } else {
        if (slopes[0] == 0 || slopes[0] == 3 || slopes[0] == 11)
            VIEW_PUT_MASK(26);
        if (slopes[3] == 0 || slopes[3] == 1 || slopes[3] == 9)
            VIEW_PUT_MASK(37);
    }
    if (slopes[5] == 0 || slopes[5] == 5 || slopes[5] == 13 || slopes[5] == 16) {
        VIEW_PUT_MASK(11);
    } else {
        if (slopes[1] == 0)
            VIEW_PUT_MASK(36);
        if (slopes[2] == 0)
            VIEW_PUT_MASK(14);
    }
    if ((slopes[2] == 4 || slopes[2] == 12) && (slopes[5] == 2 || slopes[5] == 10))
        VIEW_PUT_MASK(14);
    if ((slopes[5] == 4 || slopes[5] == 12) && (slopes[1] == 2 || slopes[1] == 10))
        VIEW_PUT_MASK(36);
    if (slopes[6] == 2)
        VIEW_PUT_MASK(20);
    if (slopes[6] == 10)
        VIEW_PUT_MASK(20);
    if (slopes[4] == 14)
        VIEW_PUT_MASK(21);
    if (slopes[0] == 0)
        VIEW_PUT_MASK(26);
}

#undef VIEW_PUT_MASK

// 0x8766b0
int RGE_View::getPointerPlace(POINT *point, int dx, int dy)
{
    g_game->getCursorInWindow(point);
    point->x += dx;
    point->y += dy;
    RECT rect;
    SetRect(&rect, m_rect.x, m_rect.y, m_rect.x + m_rect.width, m_rect.y + m_rect.height);
    if (point->x >= rect.left && point->x <= rect.right && point->y >= rect.top && point->y <= rect.bottom)
        return 1;
    return 0;
}

// 0x876750
// TODO(decomp): the tables of blocks grow by SpanPool::Resize, which the
// linker kept for both pools (their first four members are laid out
// alike): called here on the records' pool as a SpanPool.
void DrawRecordList::growRecords(int count)
{
    int block = m_blockCount;
    if (block == m_blockCapacity) {
        reinterpret_cast<SpanPool *>(this)->Resize(block + 4);
        block = m_blockCount;
    }
    m_blockCount = block + 1;
    m_blockSizes[block] = count;
    m_blocks[block] = static_cast<DrawRecord *>(malloc(m_recordSize * count));
    m_total += count;
    m_available += count;
    m_grown++;
    if (m_block == -1) {
        m_block = block;
        m_index = 0;
    }
}

// 0x8767b0
// For each of the 256 combinations of a tile's eight neighbours (bits 0 to
// 3 the sides, 4 to 7 the corners between them), up to four numbers of the
// blending masks it is drawn with (0xddfba8, four bytes each, 0xff for
// none) and the same numbers as bits of one word (0xddfbac): a side whose
// two corners are both clear gives a side's mask, then the corners together
// give one more. 0.949: the tests and stores match in order; the frame
// slots of the bits differ.
void RGE_View::makeBlendMasks()
{
    if (g_blendMaskBits != NULL) {
        operator delete[](g_blendMaskBits);
        g_blendMaskBits = NULL;
    }
    g_blendMaskBits = operator new[](0x400);
    if (g_blendMaskIndices != NULL) {
        operator delete[](g_blendMaskIndices);
        g_blendMaskIndices = NULL;
    }
    g_blendMaskIndices = operator new[](0x400);
    for (unsigned int combination = 0; (int)combination < 256; combination++) {
        unsigned char masks[4];
        masks[1] = 0xff;
        masks[2] = 0xff;
        masks[3] = 0xff;
        bool side1 = sideShows((combination >> 1 & 1) != 0, (combination >> 4 & 1) != 0, (combination >> 5 & 1) != 0);
        bool side2 = sideShows((combination >> 2 & 1) != 0, (combination >> 5 & 1) != 0, (combination >> 6 & 1) != 0);
        bool side3 = sideShows((combination >> 3 & 1) != 0, (combination >> 6 & 1) != 0, (combination >> 7 & 1) != 0);
        bool side0 = sideShows((combination & 1) != 0, (combination >> 4 & 1) != 0, (combination >> 7 & 1) != 0);
        masks[0] = side0 ? 0x13 : 0xff;
        unsigned int count = side0;
        if (side1)
            masks[count++] = 0x12;
        if (side2)
            masks[count++] = 0x10;
        if (side3)
            masks[count++] = 0x11;
        switch ((int)combination >> 4 & 0xf) {
        case 1: masks[count++] = 0x0c; break;
        case 2: masks[count++] = 0x04; break;
        case 3: masks[count++] = 0x17; break;
        case 4: masks[count++] = 0x00; break;
        case 5: masks[count++] = 0x15; break;
        case 6: masks[count++] = 0x19; break;
        case 7: masks[count++] = 0x1d; break;
        case 8: masks[count++] = 0x08; break;
        case 9: masks[count++] = 0x16; break;
        case 10: masks[count++] = 0x14; break;
        case 11: masks[count++] = 0x1c; break;
        case 12: masks[count++] = 0x18; break;
        case 13: masks[count++] = 0x1b; break;
        case 14: masks[count++] = 0x1a; break;
        case 15: masks[count++] = 0x1e; break;
        }
        unsigned int bits = 0;
        for (int i = 0; i < (int)count; i++)
            bits |= 1 << masks[i];
        static_cast<unsigned int *>(g_blendMaskBits)[combination] = bits;
        static_cast<unsigned char *>(g_blendMaskIndices)[combination * 4] = masks[0];
        static_cast<unsigned char *>(g_blendMaskIndices)[combination * 4 + 1] = masks[1];
        static_cast<unsigned char *>(g_blendMaskIndices)[combination * 4 + 2] = masks[2];
        static_cast<unsigned char *>(g_blendMaskIndices)[combination * 4 + 3] = masks[3];
    }
}

// A read of the file, forced inline: the executable expands each read with
// a flag on its returned Result (0x876a50).
static __forceinline Result readFile(TFile *file, void *data, unsigned int size)
{
    return file->Read(data, size);
}

// 0x876a50
// The views' shared tables, from seven files of the data (StoragePoint::DAT):
// VIEW_ICM.DAT's ten blocks of 0x8000 bytes, then STEMPLET.DAT's tile
// shapes, FilterMaps.dat, LightMaps.dat and PatternMasks.dat (a size, then
// that many bytes, for each block; a size of 0 for none), the blending
// modes of blendomatic_x1.dat and LoqMaps.dat; then the rows of a tile's
// diamond, 0x8767b0, and the first tile shape made a shape. A file that is
// not there, or a read that fails, stops it where it is.
// 0.948 (each read through readFile, an inline
// whose returned Result the executable keeps with a flag): what is left is
// the frame (the file's ref_ptr and the first Result in each other's slots).
void RGE_View::loadSharedTables()
{
    ref_ptr<TFile> file;
    int size;
    int count;
    int blendSize;
    char present;
    Result result = g_fileSystem->CreateFile(&file, "VIEW_ICM.DAT", StoragePoint::DAT, 0x1004);
    if (!result)
        goto done;
    for (int i = 0; i < 10; i++) {
        g_viewIcmTables[i] = new unsigned char[0x8000];
        if (!readFile(file.pointer, static_cast<void *>(g_viewIcmTables[i]), 0x8000))
            goto done;
    }
    file = NULL;
    result = g_fileSystem->CreateFile(&file, "STEMPLET.DAT", StoragePoint::DAT, 0x1004);
    if (!result)
        goto done;
    for (int i = 0; i < 17; i++) {
        if (!readFile(file.pointer, static_cast<void *>(&size), 4))
            goto done;
        if (size == 0) {
            g_tileShapeTemplates[i] = NULL;
        } else {
            g_tileShapeTemplates[i] = new unsigned char[size];
            if (!readFile(file.pointer, static_cast<void *>(g_tileShapeTemplates[i]), size))
                goto done;
            // The shape's tables are offsets in the block: made pointers.
            ShapeData *shape = reinterpret_cast<ShapeData *>(g_tileShapeTemplates[i]);
            shape->outlines = (const unsigned int *)((int)shape->outlines + (int)shape);
            shape->commands = (const unsigned int *)((int)shape->commands + (int)shape);
        }
    }
    file = NULL;
    result = g_fileSystem->CreateFile(&file, "FilterMaps.dat", StoragePoint::DAT, 0x1004);
    if (!result)
        goto done;
    for (int i = 0; i < 17; i++) {
        if (!readFile(file.pointer, static_cast<void *>(&size), 4))
            goto done;
        if (size == 0) {
            g_filterMaps[i] = NULL;
        } else {
            g_filterMaps[i] = new unsigned char[size];
            if (!readFile(file.pointer, static_cast<void *>(g_filterMaps[i]), size))
                goto done;
        }
    }
    file = NULL;
    result = g_fileSystem->CreateFile(&file, "LightMaps.dat", StoragePoint::DAT, 0x1004);
    if (!result)
        goto done;
    for (int i = 0; i < 18; i++) {
        if (!readFile(file.pointer, static_cast<void *>(&size), 4))
            goto done;
        if (size == 0) {
            g_lightMaps[i] = NULL;
        } else {
            g_lightMaps[i] = new unsigned char[size];
            if (!readFile(file.pointer, static_cast<void *>(g_lightMaps[i]), size))
                goto done;
        }
    }
    file = NULL;
    if (!g_fileSystem->CreateFile(&file, "PatternMasks.dat", StoragePoint::DAT, 0x1004))
        goto done;
    for (int i = 0; i < 40; i++) {
        if (!readFile(file.pointer, static_cast<void *>(&size), 4))
            goto done;
        if (size == 0) {
            g_patternMasks[i] = NULL;
        } else {
            g_patternMasks[i] = new unsigned char[size];
            if (!readFile(file.pointer, static_cast<void *>(g_patternMasks[i]), size))
                goto done;
        }
    }
    file = NULL;
    if (!g_fileSystem->CreateFile(&file, "blendomatic_x1.dat", StoragePoint::DAT, 0x1004))
        goto done;
    // Two numbers the file starts with, not kept.
    if (!readFile(file.pointer, static_cast<void *>(&count), 4))
        goto done;
    if (!readFile(file.pointer, static_cast<void *>(&count), 4))
        goto done;
    for (int mode = 0; mode < 9; mode++) {
        if (!readFile(file.pointer, static_cast<void *>(&blendSize), 4))
            goto done;
        g_blendModes[mode].size = blendSize;
        for (count = 0; count < 31; count++) {
            if (!readFile(file.pointer, static_cast<void *>(&present), 1))
                goto done;
            g_blendModes[mode].present[count] = present != 0;
            g_blendModes[mode].tiles[count] = NULL;
        }
        g_blendModes[mode].unk_0x4 = new unsigned int[blendSize];
        if (!readFile(file.pointer, static_cast<void *>(g_blendModes[mode].unk_0x4), blendSize * 4))
            goto done;
        for (count = 0; count < 31; count++) {
            if (g_blendModes[mode].present[count]) {
                g_blendModes[mode].tiles[count] = new unsigned char[blendSize];
                if (!readFile(file.pointer, static_cast<void *>(g_blendModes[mode].tiles[count]), blendSize))
                    goto done;
            }
        }
    }
    file = NULL;
    if (!g_fileSystem->CreateFile(&file, "LoqMaps.dat", StoragePoint::DAT, 0x1004))
        goto done;
    for (int i = 0; i < 17; i++) {
        if (!readFile(file.pointer, static_cast<void *>(&size), 4))
            goto done;
        if (size == 0) {
            g_loqMaps[i] = NULL;
        } else {
            g_loqMaps[i] = new unsigned char[size];
            if (!readFile(file.pointer, static_cast<void *>(g_loqMaps[i]), size))
                goto done;
        }
    }
    // The rows' widths, and their sum (the pixels of the diamond, not kept).
    count = 0;
    for (int row = 0, width = 1; row < 25; row++, width += 4) {
        g_tileRowWidths[row] = width;
        count += width * 2;
        g_tileRowWidths[48 - row] = width;
    }
    count -= 97;
    makeBlendMasks();
    g_flatTileShape = new TShape(*reinterpret_cast<ShapeData *>(g_tileShapeTemplates[0]));
    g_viewTablesLoaded = 1;
    g_loadedIcmTables = g_viewIcmTables;
done:
    file = NULL;
}

// 0x877980
// TileEdge.Dat and BlkEdge.Dat into blocks of their own (m_tileEdges,
// m_blockEdges), their offsets made pointers; then the numbers of the
// edges' shapes (m_edgeShapes).
// 0.81: the calls, their arguments, the tests and the stores match in order;
// the executable calls Result's destructor out of line (0x42bab0) after the
// second read where this build expands it, keeps the neighbours' bits in
// other frame slots, and the frame differs.
// Each side a corner does not cover set, then cleared when the
// other corner covers it (the executable's xor/cmove pairs): 0.850.
// The first block's copy as a while loop (loopwhile, the same copy):
// 0.884.
Result RGE_View::loadTileEdges()
{
    std::vector<char> data;
    RESULT_CHECK(g_fileSystem->loadFileToMemoryBuffer(data, FilePath(StoragePoint::DAT, "TileEdge.Dat")));
    void **tileEdges = &m_tileEdges;
    char *block = static_cast<char *>(calloc(1, data.size()));
    *tileEdges = block;
    const char *source = &data[0];
    unsigned int i = 0, size = data.size();
    while (i < size) {
        block[i] = source[i];
        i++;
    }
    RESULT_CHECK(g_fileSystem->loadFileToMemoryBuffer(data, FilePath(StoragePoint::DAT, "BlkEdge.Dat")));
    void **blockEdges = &m_blockEdges;
    block = static_cast<char *>(calloc(1, data.size()));
    *blockEdges = block;
    source = &data[0];
    for (unsigned int i = 0, size = data.size(); i < size; i++)
        block[i] = source[i];

    int base = (int)*tileEdges;
    for (int i = 0; i < 17; i++)
        ((int *)*tileEdges)[i] += base;
    for (int i = 0; i < 17; i++) {
        int *pairs = ((int **)m_tileEdges)[i];
        for (int j = 0; j < 47; j++) {
            if (pairs[j * 2] != 0)
                pairs[j * 2] += base;
            if (pairs[j * 2 + 1] != 0)
                pairs[j * 2 + 1] += base;
        }
    }
    base = (int)*blockEdges;
    for (int i = 0; i < 17; i++)
        ((int *)*blockEdges)[i] += base;
    for (int i = 0; i < 17; i++) {
        int *entries = ((int **)m_blockEdges)[i];
        for (int j = 0; j < 47; j++) {
            if (entries[j] != 0)
                entries[j] += base;
        }
    }

    // Bit 0 to 7: the neighbours. A combination is drawn when no corner
    // (bits 4 to 7) is set beside a side of it (bits 0 to 3) that is set.
    int number = 0;
    for (int i = 0; i < 256; i++)
        m_edgeShapes[i] = -1;
    for (int i = 0; i < 256; i++) {
        unsigned char bit0 = (unsigned int)i & 1;
        unsigned char bit1 = ((unsigned int)i >> 1) & 1;
        unsigned char bit2 = ((unsigned int)i >> 2) & 1;
        unsigned char bit3 = ((unsigned int)i >> 3) & 1;
        unsigned char bit4 = ((unsigned int)i >> 4) & 1;
        unsigned char bit5 = ((unsigned int)i >> 5) & 1;
        unsigned char bit6 = ((unsigned int)i >> 6) & 1;
        unsigned char bit7 = ((unsigned int)i >> 7) & 1;
        bool drawn = true;
        if (bit7 && (bit0 || bit3))
            drawn = false;
        if (bit6 && (bit2 || bit3))
            drawn = false;
        if (bit5 && (bit1 || bit2))
            drawn = false;
        if (bit4 && (bit0 || bit1))
            drawn = false;
        if (drawn) {
            m_edgeShapes[i] = (signed char)number;
            number++;
        }
    }
    // Every other combination is drawn as the one without the sides its
    // corners cover.
    for (int i = 0; i < 256; i++) {
        if (m_edgeShapes[i] == -1) {
            int corner4 = i & 0x10;
            int corner5 = i & 0x20;
            int corner7 = i & 0x80;
            int corner6 = i & 0x40;
            int side3 = 0;
            if (corner7 == 0)
                side3 = i & 8;
            if (corner6 != 0)
                side3 = 0;
            int side0 = 0;
            if (corner7 == 0)
                side0 = i & 1;
            if (corner4 != 0)
                side0 = 0;
            int side2 = 0;
            if (corner6 == 0)
                side2 = i & 4;
            if (corner5 != 0)
                side2 = 0;
            int side1 = 0;
            if (corner5 == 0)
                side1 = i & 2;
            if (corner4 != 0)
                side1 = 0;
            m_edgeShapes[i] = m_edgeShapes[side3 | side0 | side2 | side1 | corner7 | corner6 | corner5 | corner4];
        }
    }
    return Result();
}

// 0x877fb0
// The arguments are ordered in place and the clamped layers kept apart:
// a parameter whose address is taken and that the source changes again is
// copied into a local with a stack cookie, which the executable has not
// (0.86 so).
DrawRecord *DrawRecordList::findRecord(int id, int firstLayer, int lastLayer, unsigned int kind)
{
    AscendingOrder(firstLayer, lastLayer);
    int first = firstLayer < 0 ? 0 : firstLayer;
    int last = lastLayer > m_layerCount ? m_layerCount : lastLayer;
    if (first > m_layerCount || last < 0 || first > last)
        return NULL;
    DrawRecord **layer = &m_layerFirst[first];
    do {
        for (DrawRecord *record = *layer; record != NULL; record = record->nextInLayer) {
            if (record->m_id == id && record->m_kind == kind)
                return record;
        }
        first++;
        layer++;
    } while (first <= last);
    return NULL;
}

// 0x878030
// A terrain blended over a tile's shape without the blend's cells: each
// pixel the overlay's where the blend's bit of it (g_blendModes's +0x4)
// meets the sides' bits (g_blendMaskBits; the low half moved up by the tile's
// parity), else the base's.
// Same 0.915: the calls, the tests and the stores match; the frame's slots
// and some registers differ (layout only).
bool RGE_View::blendWithBits(TShape *shape, int frame, TShape *baseShape, int baseFrame, TShape *overlayShape,
                            int overlayFrame, unsigned int borders, int blend, int parity)
{
    SLPFrame *target = &shape->m_frames[frame];
    unsigned char *commands = reinterpret_cast<unsigned char *>(shape->m_data) + target->commandTable;
    unsigned char *baseRows =
        reinterpret_cast<unsigned char *>(baseShape->m_data) + baseShape->m_frames[baseFrame].commandTable;
    unsigned char *overlayRows = reinterpret_cast<unsigned char *>(overlayShape->m_data)
                                 + overlayShape->m_frames[overlayFrame].commandTable;
    unsigned int *bits = g_blendModes[blend].unk_0x4;
    unsigned int sides = static_cast<unsigned int *>(g_blendMaskBits)[borders];
    if (parity > 0 && (sides & 0xffff) != 0)
        sides = sides & 0xffff0000 | (sides & 0xffff) << parity;
    int pixel = 0;
    for (int row = 0; row < shape->m_frames[frame].height; row++) {
        unsigned char *out = reinterpret_cast<unsigned char *>(shape->m_data)
                             + reinterpret_cast<unsigned int *>(commands)[row];
        unsigned char *base = reinterpret_cast<unsigned char *>(baseShape->m_data)
                              + reinterpret_cast<unsigned int *>(baseRows)[row];
        unsigned char *over = reinterpret_cast<unsigned char *>(overlayShape->m_data)
                              + reinterpret_cast<unsigned int *>(overlayRows)[row];
        unsigned char *put = out + 1;
        int skip;
        if (g_tileRowWidths[row] <= 0x3f) {
            skip = 1;
            *out = (unsigned char)(g_tileRowWidths[row] << 2);
        } else {
            *out = (unsigned char)((g_tileRowWidths[row] >> 4) & 0xf0 | 2);
            skip = 2;
            *put = (unsigned char)g_tileRowWidths[row];
            put = out + 2;
        }
        for (int column = 0; column < g_tileRowWidths[row]; column++) {
            *put = (bits[pixel++] & sides) == 0 ? base[skip + column] : over[skip + column];
            put++;
        }
        *put = 0xf;
    }
    return true;
}

// 0x8781b0
bool RGE_View::isDrawn(int id, bool hatched)
{
    DrawRecord *record = m_lastFrameRecords->findRecord(id, 6, 0x28, 0);
    if (record != NULL && (hatched || !(record->m_flags & 1)))
        return true;
    return false;
}

// 0x8781f0
// The point in the map's pixels (from the view's corner, half a tile's
// height up) gives a first tile, moved along its column into the map, then
// along the column until the point lies within the tile's box from top to
// bottom; the tile's edge table (TileEdge.Dat, the first of the edge
// shapes) gives each of its lines' first and last pixel. Off the tile, the
// neighbour on the side of the tile's half the point is in is tried across,
// then down.
// 0.82: the calls, tests and stores follow the executable; it keeps the
// box's numbers and the walk's in other frame slots.
// Comparisons written with their operands in the executable's order
// (0.834); registers and frame otherwise.
int RGE_View::tileUnderPoint(int x, int y, int *tileX, int *tileY)
{
    int shape = 0;
    int left = 0;
    int top = 0;
    int right;
    int bottom;
    int width = m_map->m_width;
    int height = m_map->m_height;
    *tileX = -1;
    *tileY = -1;
    RECT rect;
    SetRect(&rect, m_rect.x, m_rect.y, m_rect.x + m_rect.width, m_rect.y + m_rect.height);
    int pixelX = m_cornerPixelX - rect.left + x;
    int pixelY = m_cornerPixelY - m_tileHalfHeight - rect.top + y;
    if (pixelX < 0)
        return 0;
    int tileWidth = m_tileWidth;
    if (pixelX >= tileWidth * width)
        return 0;
    int column = pixelX / tileWidth;
    int within = pixelX - tileWidth * column;
    int half = tileWidth >> 1;
    int row = pixelY / m_tileHeight;
    int across = column - row;
    int down = column + row;
    while (down < 0 || across >= width) {
        across--;
        down++;
    }
    while (down >= height || across < 0) {
        across++;
        down--;
    }
    for (;;) {
        getTileShapeBox(across, down, &shape, &left, &top, &right, &bottom);
        if (pixelY < top) {
            if (down == 0 || across == width - 1)
                goto aside;
            across++;
            down--;
            continue;
        }
        if (pixelY > bottom) {
            if (down == height - 1 || across == 0)
                goto aside;
            across--;
            down++;
            continue;
        }
        break;
    }
    {
        unsigned char *line = static_cast<unsigned char ***>(m_tileEdges)[shape][(unsigned char)m_edgeShapes[0] * 2]
                              + (pixelY - top) * 3;
        if (pixelX >= line[1] + left && pixelX <= line[2] + left) {
            *tileX = across;
            *tileY = down;
            return 1;
        }
    }
aside: {
    int otherDown = (within >= half) * 2 - 1 + down;
    int otherAcross = (half <= within) * 2 - 1 + across;
    if (getTileShapeBox(otherAcross, down, &shape, &left, &top, &right, &bottom) == 1 && pixelX >= left
        && pixelX <= right && pixelY >= top && pixelY <= bottom) {
        unsigned char *line = static_cast<unsigned char ***>(m_tileEdges)[shape][(unsigned char)m_edgeShapes[0] * 2]
                              + (pixelY - top) * 3;
        if (pixelX >= line[1] + left && pixelX <= line[2] + left) {
            *tileX = otherAcross;
            *tileY = down;
            return 1;
        }
    }
    if (getTileShapeBox(across, otherDown, &shape, &left, &top, &right, &bottom) == 1 && pixelX >= left
        && pixelX <= right && pixelY >= top && pixelY <= bottom) {
        unsigned char *line = static_cast<unsigned char ***>(m_tileEdges)[shape][(unsigned char)m_edgeShapes[0] * 2]
                              + (pixelY - top) * 3;
        if (pixelX >= line[1] + left && pixelX <= line[2] + left) {
            *tileX = across;
            *tileY = otherDown;
            return 1;
        }
    }
}
    return 0;
}

// A block cleared byte by byte: the compiler makes the loop the executable's
// inline rep stosd, rep stosb of the size's last two bits (memset calls).
static inline void clearBytes(void *block, unsigned int size)
{
    unsigned char *byte = static_cast<unsigned char *>(block);
    for (unsigned int i = 0; i < size; i++)
        byte[i] = 0;
}

// 0x878540
void DrawRecordList::reset()
{
    clearBytes(m_rows, m_rowCount * sizeof(DrawRecord *));
    clearBytes(m_layerFirst, (m_layerCount + 1) * sizeof(DrawRecord *));
    clearBytes(m_layerLast, (m_layerCount + 1) * sizeof(DrawRecord *));
    m_resets++;
    m_free = NULL;
    m_block = 0;
    m_index = 0;
    m_available = m_total;
    m_orderedCount = 0;
}

// 0x8785d0
void DrawRecordList::resetCounters()
{
    unk_0x2c = 0;
    unk_0x30 = 0;
    m_grown = 0;
    m_resets = 0;
}

// 0x8785f0
// The rows move up by dy (down for a negative one), those left open
// emptied; every record's places move by (-dx, -dy).
void DrawRecordList::scroll(int dx, int dy)
{
    if (dy > 0) {
        int row;
        for (row = 0; row < m_rowCount - dy; row++)
            m_rows[row] = m_rows[row + dy];
        for (row = m_rowCount - dy; row < m_rowCount; row++)
            m_rows[row] = NULL;
    }
    if (dy < 0) {
        int count = -dy;
        int row;
        for (row = m_rowCount - 1; row >= count; row--)
            m_rows[row] = m_rows[row + dy];
        for (row = 0; row < count; row++)
            m_rows[row] = NULL;
    }
    for (int row = 0; row < m_rowCount; row++) {
        for (DrawRecord *record = m_rows[row]; record != NULL; record = record->next) {
            switch (record->m_kind) {
            case 0:
                record->x -= dx;
                record->y -= dy;
                break;
            case 6:
                record->m_points[8] -= (short)dx;
                record->m_points[10] -= (short)dx;
                record->m_points[12] -= (short)dx;
                record->m_points[14] -= (short)dx;
                record->m_points[9] -= (short)dy;
                record->m_points[11] -= (short)dy;
                record->m_points[13] -= (short)dy;
                record->m_points[15] -= (short)dy;
            case 1:
                record->m_points[5] -= (short)dy;
                record->m_points[7] -= (short)dy;
            case 2:
                record->m_points[4] -= (short)dx;
                record->m_points[6] -= (short)dx;
            case 3:
            case 4:
            case 5:
                record->m_points[0] -= (short)dx;
                record->m_points[2] -= (short)dx;
                record->m_points[1] -= (short)dy;
                record->m_points[3] -= (short)dy;
                break;
            case 7:
            case 8:
                record->m_points[0] -= (short)dx;
                record->m_points[1] -= (short)dx;
                record->m_points[2] -= (short)dx;
                record->m_points[3] -= (short)dx;
                record->m_points[4] -= (short)dx;
                record->m_points[5] -= (short)dx;
                record->m_points[6] -= (short)dx;
                record->m_points[7] -= (short)dx;
                record->m_points[8] -= (short)dy;
                record->m_points[9] -= (short)dy;
                record->m_points[10] -= (short)dy;
                record->m_points[11] -= (short)dy;
                record->m_points[12] -= (short)dy;
                record->m_points[13] -= (short)dy;
                record->m_points[14] -= (short)dy;
                record->m_points[15] -= (short)dy;
                break;
            }
        }
    }
}

// 0x878810
// The buffer is drawn into as a ring: its first pixel moves by the scroll,
// wrapping by rows. A wrap across copies the pixels the last row runs on
// past its end to the start of the first (left), or back (right).
void RGE_View::ScrollTerrainBuffer(int dx, int dy)
{
    m_terrainOffsetX += dx;
    if (m_terrainOffsetX >= m_terrainBuffer->m_width) {
        if (m_terrainBuffer->Lock("view::ScrollTerrainBuffer") == NULL)
            goto locked;
        int count = m_terrainOffsetX - dx;
        TDrawArea *area = m_terrainBuffer.get();
        unsigned char *to = area->m_lines[0];
        unsigned char *from = area->m_lines[area->m_height - 1] + area->m_width;
        for (int i = 0; i < count; i++)
            to[i] = from[i];
        m_terrainOffsetY++;
        m_terrainOffsetX -= m_terrainBuffer->m_width;
        if (m_terrainOffsetY >= m_terrainBuffer->m_height)
            m_terrainOffsetY = 0;
    } else {
        if (m_terrainOffsetX >= 0 || m_terrainBuffer->Lock("view::ScrollTerrainBuffer") == NULL)
            goto locked;
        TDrawArea *area = m_terrainBuffer.get();
        int count = area->m_width + m_terrainOffsetX;
        m_terrainOffsetX = count;
        if (--m_terrainOffsetY < 0)
            m_terrainOffsetY = area->m_height - 1;
        unsigned char *to = area->m_lines[area->m_height - 1] + area->m_width;
        unsigned char *from = area->m_lines[0];
        for (int i = 0; i < count; i++)
            to[i] = from[i];
    }
    m_terrainBuffer->Unlock("view::ScrollTerrainBuffer");
locked:
    m_terrainOffsetY += dy;
    if (m_terrainOffsetY < 0)
        m_terrainOffsetY += m_terrainBuffer->m_height;
    if (m_terrainOffsetY >= m_terrainBuffer->m_height)
        m_terrainOffsetY -= m_terrainBuffer->m_height;
    m_terrainBuffer->SetFloatOffsets(m_terrainOffsetX, m_terrainOffsetY);
}

// 0x878990
void DrawRecordList::setLayers(int first, int last)
{
    AscendingOrder(first, last);
    if (first < 0)
        first = 0;
    m_firstLayer = first;
    if (last > m_layerCount)
        last = m_layerCount;
    m_lastLayer = last;
}

// 0x8789d0
void DrawRecordList::setBounds(int left, int top, int right, int bottom)
{
    if (left <= right && top <= bottom) {
        m_left = left;
        m_right = right;
        m_top = top;
        m_bottom = bottom;
    }
}

// 0x878a00
// A slope's shape made in its tile's cache entry (the map's 0x8357d0) from
// the terrain's pixels (`pixels`, kept at g_slopeSourcePixels): row by row as its
// slope's filter (FilterMaps.dat) lays them out, each pixel the colours of
// some of the terrain's pixels mixed by their weights (g_blendPaletteColors), lit
// by the pattern's light (its byte over 4), which each corner mask not
// skipping the pixel (bit 0) raises (bit 1) or lowers to its own (its
// byte over 4), last mask first; the light's map (LightMaps.dat) picks the
// VIEW_ICM table the mix is looked up in.
// TODO(decomp): the executable's loop is an __asm block (it saves ebx, esi
// and edi itself and keeps the light in al, a mask's byte in ah, compared
// signed); the browser cannot compile it, so it is written as the C it does
// (layout of a block no source compiles to). The colours' table is never
// written by the executable (every mix is entry 0 of the table), kept.
// Same 0.593 for that; the C before the block (the cache's call, the
// shape's first row, g_slopeSourcePixels) matches.
bool RGE_View::makeSlopeShape(RGE_Tile *tile, unsigned char *pixels, unsigned char *pattern, unsigned char **masks,
                            int count)
{
    unsigned char slope = tile->m_type;
    m_map->takeTileCache(tile);
    TShape *shape = reinterpret_cast<TShape *>(tile->m_objects);
    unsigned char **tables = g_viewIcmTables;
    unsigned char **lights = g_lightMaps;
    SLPFrame *frame = shape->m_frames;
    unsigned char *data = reinterpret_cast<unsigned char *>(shape->m_data);
    unsigned char *commands = data + frame->commandTable;
    int rows = frame->height;
    unsigned char *filter = g_filterMaps[slope];
    g_slopeSourcePixels = pixels;
    unsigned char *out = data + *reinterpret_cast<unsigned int *>(commands);
    filter += 4;
    do {
        unsigned int width = *filter;
        filter++;
        if (width <= 0x3f) {
            *out = (unsigned char)(width << 2);
            out++;
        } else {
            out[1] = (unsigned char)width;
            out[0] = 2;
            out += 2;
        }
        do {
            unsigned int green = 0;
            unsigned int sources = *reinterpret_cast<unsigned short *>(filter) & 0xf;
            unsigned int place = (*reinterpret_cast<unsigned short *>(filter) & 0xfff0) >> 4;
            filter += 2;
            unsigned int red = 0;
            unsigned int blue = 0;
            do {
                unsigned int source = *reinterpret_cast<unsigned int *>(filter);
                unsigned char colour = pixels[(source >> 9) & 0x7fff];
                unsigned int mixed = g_blendPaletteColors[colour][0] * (source & 0x1ff);
                red += mixed >> 16;
                green += mixed & 0xffff;
                blue += (source & 0x1ff) * g_blendPaletteColors[colour][1];
                filter += 3;
            } while (--sources != 0);
            unsigned int mix = (red & 0xf800) >> 1 | (green & 0xf800) >> 6 | (blue & 0xf800) >> 11;
            char light = (char)(pattern[place] >> 2);
            for (int i = count - 1; i >= 0; i--) {
                unsigned char bits = masks[i][place];
                if ((bits & 1) != 0)
                    continue;
                char level = (char)(bits >> 2);
                if ((bits & 2) != 0) {
                    if (level > light)
                        light = level;
                } else {
                    if (light > level)
                        light = level;
                }
            }
            *out = tables[lights[light & 0x1f][place]][mix];
            out++;
        } while (--width != 0);
        *out = 0xf;
        out++;
    } while (--rows != 0);
    return true;
}

// 0x878bb0
// TODO(decomp): the area's bits are compared with +0x378, which nothing
// sets, and the count of lines with the panel area's (+0x374): the table
// is made again on each call; kept. The size is checked for overflow as
// new[] does (the executable's malloc).
void RGE_View::makeAttributeLineStarts()
{
    if (unk_0x378 != (int)m_deviceBuffers[m_deviceBufferIndex + 2]->m_bits || m_attributeLineCount != m_deviceBuffers[m_deviceBufferIndex + 2]->m_height) {
        RECT rect;
        SetRect(&rect, m_rect.x, m_rect.y, m_rect.x + m_rect.width, m_rect.y + m_rect.height);
        unsigned int lines = rect.bottom - rect.top + 1;
        if ((int)lines > 0 && m_deviceBuffers[m_deviceBufferIndex + 2]->m_bits != NULL) {
            if (lines != (unsigned int)m_areaLineCount || m_attributeLineStarts == NULL) {
                if (m_attributeLineStarts != NULL) {
                    free(m_attributeLineStarts);
                    m_attributeLineStarts = NULL;
                }
                m_attributeLineStarts = malloc(lines * sizeof(unsigned char *));
                m_attributeLineCount = lines;
            }
            for (int i = 0; i < (int)lines; i++)
                static_cast<unsigned char **>(m_attributeLineStarts)[i] =
                    m_deviceBuffers[m_deviceBufferIndex + 2]->m_lines[rect.top + i] + rect.left;
        }
    }
}

// 0x878ce0
// TODO(decomp): the area's bits are compared with +0x36c, which nothing
// sets: the table is made again on each call; kept.
void RGE_View::makeAreaLineStarts()
{
    RECT rect;
    SetRect(&rect, m_rect.x, m_rect.y, m_rect.x + m_rect.width, m_rect.y + m_rect.height);
    unsigned char *bits = m_renderArea->m_bits;
    if (unk_0x36c == (int)bits && m_areaLineCount == rect.bottom - rect.top + 1)
        return;
    unsigned int lines = rect.bottom - rect.top + 1;
    if ((int)lines <= 0 || bits == NULL)
        return;
    if (lines != (unsigned int)m_areaLineCount || m_areaLineStarts == NULL) {
        if (m_areaLineStarts != NULL) {
            free(m_areaLineStarts);
            m_areaLineStarts = NULL;
        }
        m_areaLineStarts = malloc(lines * sizeof(unsigned char *));
        m_areaLineCount = lines;
    }
    for (int i = 0; i < (int)lines; i++)
        static_cast<unsigned char **>(m_areaLineStarts)[i] = m_renderArea->m_lines[i + rect.top] + rect.left;
}

// 0x878df0
// The panel's size in tiles and the screen place of the map's centre, from
// the tile's size; all zero without one.
// 0.937: the same loads, divisions and stores; the executable keeps a frame
// of 16 bytes it does not use (get_rect's Rect, whose copy it drops). The
// pairs zeroed member by member, the executable's register zero
// (0.937); a named Rect, or one bound to a reference, moves the
// reads into the frame (0.763, 0.810).
void RGE_View::updateTileCount()
{
    if (m_tileWidth != 0 && m_tileHeight != 0) {
        int width = get_rect().width;
        int height = get_rect().height;
        m_tileCount.x = (short)(width / m_tileWidth);
        m_tileCount.y = (short)(height / m_tileHeight);
        m_center.x = (short)(width / 2) - m_tileHalfWidth + (short)get_rect().x;
        m_center.y = (short)(height / 2) - m_tileHalfHeight + (short)get_rect().y;
        m_viewPixel.x = 0;
        m_viewPixel.y = 0;
        return;
    }
    m_tileCount.x = 0;
    m_tileCount.y = 0;
    m_center.x = 0;
    m_viewTile.x = 0;
    m_viewTile.y = 0;
    m_center.y = 0;
    m_viewPixel.x = 0;
    m_viewPixel.y = 0;
}

// 0x878970
void RGE_View::setDrawsApart(bool own)
{
    m_drawsApart = own;
    if (own)
        makeOwnArea();
}

// 0x878ec0
// Through the device only (+0x130 is 2, draw type 3). The two records keep
// the rows from 200 above the panel to 249 below its height, in 40 layers,
// with a first block of a record for two of those rows. 0.915: the calls,
// their arguments and the stores match in order; the executable keeps the
// terrain buffer's temporary under a flag of its own (bit 4 of the flags
// the two names' strings use) where this build has a plain state.
// The terrain buffer made by std::make_unique, as the executable's
// flag word on the returned object shows: 0.941.
void RGE_View::makeBuffers()
{
    if (m_rect.width == 0 || m_rect.height == 0 || m_deviceMode != 2)
        return;
    if (!m_terrainBuffer) {
        m_terrainBuffer = std::make_unique<TDrawArea>("Legacy Terrain Buffer", false);
        m_terrainBuffer->Init(g_game->draw_system, m_rect.width, m_rect.height, 4, 0);
    }
    if (m_terrainBuffer) {
        m_terrainBuffer->SetSize(m_rect.width, m_rect.height);
        m_terrainOffsetX = 0;
        m_terrainOffsetY = 0;
        m_terrainBuffer->SetFloatOffsets(0, 0);
    }
    int rows = m_rect.height + 450;
    int count = rows * 2;
    m_lastFrameRecords = std::make_unique<DrawRecordList>(count, rows, (int)sizeof(DrawRecord), -200,
                                              m_rect.height + 249, 40);
    m_frameRecords = std::make_unique<DrawRecordList>(count, rows, (int)sizeof(DrawRecord), -200,
                                              m_rect.height + 249, 40);
    m_lastFrameRecords->setBounds(0, 0, m_rect.width, m_rect.height);
    m_frameRecords->setBounds(0, 0, m_rect.width, m_rect.height);
    for (int i = 0; i < 2; i++) {
        if (m_deviceBuffers[i] == NULL)
            m_deviceBuffers[i] = new TDrawArea(String("DX9 Game View Color buffer #%d", i + 1).cString(), false);
        if (m_deviceBuffers[i + 2] == NULL)
            m_deviceBuffers[i + 2] = new TDrawArea(String("DX9 Game View Attribute buffer #%d", i + 1).cString(), false);
        m_deviceBuffers[i]->Init(g_game->draw_system, get_area_size().x, get_area_size().y, 7, 0);
        m_deviceBuffers[i + 2]->Init(g_game->draw_system, get_area_size().x, get_area_size().y, 7, 0);
    }
    m_terrainRenderer->setRect(m_rect.x, m_rect.y, m_rect.width, m_rect.height);
}

// 0x8793c0
void RGE_View::deleteDeviceBuffers()
{
    if (m_deviceBuffers[0] != NULL) {
        delete m_deviceBuffers[0];
        m_deviceBuffers[0] = NULL;
    }
    if (m_deviceBuffers[1] != NULL) {
        delete m_deviceBuffers[1];
        m_deviceBuffers[1] = NULL;
    }
    if (m_deviceBuffers[2] != NULL) {
        delete m_deviceBuffers[2];
        m_deviceBuffers[2] = NULL;
    }
    if (m_deviceBuffers[3] != NULL) {
        delete m_deviceBuffers[3];
        m_deviceBuffers[3] = NULL;
    }
}

// 0x879470
void RGE_View::clearSharedRecords()
{
    for (int i = 0; i < g_outlinedAreaCount; i++) {
        g_outlinedAreas[i].m_left = 0;
        g_outlinedAreas[i].m_top = 0;
        g_outlinedAreas[i].m_right = 0;
        g_outlinedAreas[i].m_bottom = 0;
    }
    g_outlinedAreaCount = 0;
}

// 0x8794b0
void RGE_View::flashObject(int object, int duration, int bits, int kind)
{
    ObjectFlash *slot = NULL;
    bool found = false;
    for (int i = 0; i < m_flashCapacity; i++) {
        ObjectFlash *flash = m_flashes + i;
        if (flash->active == 0) {
            found = true;
            slot = flash;
        } else if (kind != 0 && flash->bits == kind) {
            flash->start -= flash->duration;
        }
    }
    if (found) {
        slot->active = 1;
        slot->object = object;
        slot->start = TimeSystem::GetMilliseconds();
        slot->duration = duration;
        slot->bits = bits;
        m_flashCount++;
    }
}

// 0x879540
// The scenario editor's drag from the panel's point (x1, y1) to (x2, y2):
// 0 unless a tile lies under the second; then, by the game's mode, the line
// from the last tile (+0x32c, +0x330) to it painted with the terrain (mode
// 9), the elevation (10, unless none is chosen), cliffs (0x13, removed in
// the sub-mode 1, at once) or the map's copy (0x16), the line's width the
// game's +0xd4; all but the cliffs only when `apply` is set. The tile is
// the last one after; 1.
// TODO(decomp): the first point's tile is looked up and not used; the
// terrain is the high byte of the game's +0xd0 (its +0xd1), as the
// executable reads them.
int RGE_View::applyEditorBrush(int x1, int y1, int x2, int y2, int apply)
{
    PickResult pick;
    if (pickAtPoint(0x28, 0, x2, y2, &pick, NULL) != '3')
        return 0;
    int tileY = (int)pick.y;
    int tileX = (int)pick.x;
    pickAtPoint(0x28, 0, x1, y1, &pick, NULL);
    short width = g_game->brush_size;
    switch (g_game->game_mode) {
    case 9:
        if (apply != 0)
            m_map->paintTerrainLine(m_lastBrushTile[0], m_lastBrushTile[1], tileX, tileY, width,
                                    g_game->painted_terrain);
        break;
    case 10:
        if (apply != 0 && g_game->painted_height != -1)
            m_map->paintHeightLine(m_lastBrushTile[0], m_lastBrushTile[1], tileX, tileY, width, (unsigned char)g_game->painted_height);
        break;
    case 0x13:
        if (g_game->sub_game_mode == 1)
            m_map->placeCliffLine(m_lastBrushTile[0], m_lastBrushTile[1], tileX, tileY, 0, true);
        else
            m_map->placeCliffLine(m_lastBrushTile[0], m_lastBrushTile[1], tileX, tileY, 0, false);
        break;
    case 0x16:
        if (apply != 0)
            m_map->pasteMapCopyLine(m_lastBrushTile[0], m_lastBrushTile[1], tileX, tileY);
        break;
    }
    m_lastBrushTile[0] = tileX;
    m_lastBrushTile[1] = tileY;
    return 1;
}

// A draw area's clipping rectangle as a corner and a size.
static inline ui::Rect clipRect(const TDrawArea *area)
{
    return ui::Rect(reinterpret_cast<const RECT &>(area->m_clipLeft));
}

// 0x879700
// The view drawn: nothing without its terrain buffer; without a world, its
// area cleared. With one, slot 59 places the view, and when the place moved
// since the last frame the two drawing areas' pixels that stay are copied
// to the other pair (which becomes the current one), the records and the
// terrain buffer scroll with them, and the strips left open are cleared;
// then the view is drawn into the terrain buffer (draw_view), and the
// terrain (two-dimensional, the mesh, or both side by side) onto the
// panel's area.
// 0.84: the calls, their arguments, the tests and the stores match in order;
// the executable places the scroll's copying (the overlap's branch) after
// the switch on the game's mode, jumping back, keeps a frame 16 bytes larger
// and loads the panel's rectangle for SetRect in another order.
void RGE_View::draw()
{
    if (nullptr == m_terrainBuffer)
        return;
    bool drawsTiles = m_terrainDrawMode == 0 || m_terrainDrawMode == 2;
    bool drawsMesh = m_terrainDrawMode == 1 || m_terrainDrawMode == 2;
    g_viewTerrainTilesDrawn = 0;
    if (g_game->prog_mode.pointer->m_mode == 4) {
        ui::Rect rect = get_rect();
        m_renderArea->Clear(&rect, ui::Color(0xff000000, false));
    }
    m_renderArea = m_drawsApart ? m_ownArea : m_deviceBuffers[m_deviceBufferIndex];
    if (m_world == NULL) {
        ui::Rect rect = get_rect();
        m_renderArea->ClearIndex(&rect, 0);
        ui::Rect bounds = get_rect();
        RECT area;
        SetRect(&area, bounds.x, bounds.y, bounds.x + bounds.width, bounds.y + bounds.height);
        m_deviceBuffers[m_deviceBufferIndex + 2]->ClearIndex(&area, 0, false);
        return;
    }
    short old190x = m_firstTile.x;
    short old190y = m_firstTile.y;
    short old18cx = m_firstTileScreen.x;
    short old18cy = m_firstTileScreen.y;
    m_changedSpans[0]->Reset();
    m_changedSpans[1]->Reset();
    m_changedSpans[2]->Reset();
    int oldX = m_cornerPixelX;
    int oldY = m_cornerPixelY;
    m_scrolledRows = false;
    m_scrolledColumns = false;
    place_view();
    g_game->draw_system->SetPalette(g_game->palette_resource.pointer->m_palette.pointer);
    if (m_previousFrameKept == 1
        && (m_firstTile.x != old190x || m_firstTile.y != old190y || m_firstTileScreen.x != old18cx
            || m_firstTileScreen.y != old18cy)) {
        int dx = m_cornerPixelX - oldX;
        int dy = m_cornerPixelY - oldY;
        if (dx != 0 || dy != 0) {
            RECT bounds = {0, 0, m_rect.width - 1, m_rect.height - 1};
            RECT moved = {dx, dy, m_rect.width - 1 + dx, dy - 1 + m_rect.height};
            if (!RectsOverlap(&bounds, &moved)) {
                m_previousFrameKept = 0;
            } else {
                RECT kept = bounds;
                RECT keptTo = bounds;
                Translate(&kept, dx, dy);
                Translate(&keptTo, -dx, -dy);
                Clip(kept, bounds);
                Clip(keptTo, bounds);
                ui::Rect rect = get_rect();
                RECT panel;
                SetRect(&panel, rect.x, rect.y, rect.x + rect.width, rect.y + rect.height);
                RECT source = {kept.left + panel.left, kept.top + panel.top, kept.right + 1 + panel.left,
                               kept.bottom + 1 + panel.top};
                int toX = keptTo.left + panel.left;
                int toY = keptTo.top + panel.top;
                int other = 1 - m_deviceBufferIndex;
                m_deviceBuffers[other]->CopyFrom(m_deviceBuffers[m_deviceBufferIndex], &source, toX, toY, false);
                m_deviceBuffers[other + 2]->CopyFrom(m_deviceBuffers[m_deviceBufferIndex + 2], &source, toX, toY, false);
                m_deviceBufferIndex = other;
                m_renderArea = m_deviceBuffers[other];
                m_lastFrameRecords->scroll(dx, dy);
                if (drawsTiles)
                    ScrollTerrainBuffer(dx, dy);
                if (dy != 0) {
                    RECT strip = bounds;
                    if (dy > 0)
                        strip.top = m_rect.height - dy;
                    else
                        strip.bottom = -dy - 1;
                    m_scrolledRows = true;
                    m_scrolledRowStrip = strip;
                    Translate(&strip, panel.left, panel.top);
                    if (drawsTiles)
                        m_terrainBuffer->PtrClear(&strip, 0, false);
                    m_deviceBuffers[m_deviceBufferIndex]->PtrClear(&strip, 0, false);
                    m_deviceBuffers[m_deviceBufferIndex + 2]->PtrClear(&strip, 0, false);
                }
                if (dx != 0) {
                    RECT strip = bounds;
                    if (dx > 0)
                        strip.left = m_rect.width - dx;
                    else
                        strip.right = -dx - 1;
                    m_scrolledColumns = true;
                    m_scrolledColumnStrip = strip;
                    Translate(&strip, panel.left, panel.top);
                    if (drawsTiles)
                        m_terrainBuffer->PtrClear(&strip, 0, false);
                    m_deviceBuffers[m_deviceBufferIndex]->PtrClear(&strip, 0, false);
                    m_deviceBuffers[m_deviceBufferIndex + 2]->PtrClear(&strip, 0, false);
                }
            }
        }
    }
    switch (g_game->game_mode) {
    case 9:
    case 10:
    case 0x13:
    case 0x16:
        updateBrushArea();
    }
    if (m_previousFrameKept == 0) {
        if (drawsTiles) {
            m_terrainOffsetX = 0;
            m_terrainOffsetY = 0;
            m_terrainBuffer->SetFloatOffsets(0, 0);
            ui::Rect clip = clipRect(m_terrainBuffer.get());
            m_terrainBuffer->PtrClear(&clip, 0, false);
        }
        ui::Rect clip = clipRect(m_deviceBuffers[m_deviceBufferIndex + 2]);
        m_deviceBuffers[m_deviceBufferIndex + 2]->PtrClear(&clip, 0, false);
    }
    draw_view(10, m_terrainBuffer.get());
    m_previousFrameKept = 1;
    g_viewFramesDrawn++;
    m_renderArea = m_parentArea;
    if (m_deviceMode == 2 && !m_drawsApart) {
        g_game->draw_system->SetDrawBuffers(m_deviceBuffers[m_deviceBufferIndex]->m_surface.get(),
                                            m_deviceBuffers[m_deviceBufferIndex + 2]->m_surface.get());
        switch (m_terrainDrawMode) {
        case 0: {
            RECT area = {m_rect.x, m_rect.y, m_rect.x + m_rect.width, m_rect.y + m_rect.height};
            m_terrainRenderer->clearRect(&area, 0);
            break;
        }
        case 1:
            if (drawsMesh)
                m_terrainRenderer->drawMesh();
            break;
        case 2: {
            RECT left = {m_rect.x, m_rect.y, m_rect.x + m_rect.width / 2, m_rect.y + m_rect.height};
            RECT right = {m_rect.x + m_rect.width / 2, m_rect.y, m_rect.x + m_rect.width, m_rect.y + m_rect.height};
            m_terrainRenderer->drawMesh();
            m_renderArea->ClearIndex(&left, 0, true);
            m_terrainRenderer->clearRect(&right, 0xff000000);
            m_renderArea->SetTrans(true, 0);
            m_renderArea->Copy(m_deviceBuffers[m_deviceBufferIndex], &right, &right);
            m_renderArea->SetTrans(false, 0xff);
            break;
        }
        }
    }
}

// 0x879f70
// tools/greedy/ehstates.py --summary: no states; 15 executable slots split
// (slotmap.py); the first divergence is a frame slot, not a state: the
// frame's sharing, as noted below.
// The building being placed (the game's +0xcc) drawn under the pointer:
// outside the scenario editor a gate (class 0x27) is first turned to the
// walls (class 0x1b) and gates around its tile, counted along four lines
// (across with wall frames 2 and 0, down with 2 and 1, the two diagonals
// with 2 and 4; each line tried at up to three offsets until one finds
// any), the gate of the line with the most taken in its place (the
// masters 0x1e7, 0x1ea, 0x299, 0x2a1, or 0x318, 0x31c, 0x320, 0x324; a tie
// keeps it). Then the place is snapped (not in the editor with its option 0x770
// set), and the kind drawn at the place's tile on the screen, tinted
// 5 where it may stand, else in the red of the world's time (the option's
// colour 2 in the editor, frames by the time for its result 9 in mode 8),
// at the angle of the game's +0xce, or as the object the editor's mode 8
// moves.
// Same 0.745: the calls, their arguments, the tests and the stores follow
// the executable's (read from its instructions, line by line for the four
// scans); it keeps each line's bounds and the counts in frame slots as
// zero-extended shorts and walks the tiles by index where this build keeps
// them in registers: layout only (two attempts).
// The comparisons with their operands in
// the executable's order (lever ll) and the two line starts clamped as
// `x = 0; if (left >= 0) x = left;` (lever jj; shorts, the same values):
// 0.792; 0.795 with the first diagonal's two starts the same way
// (the second diagonal's start so drops it, 0.788).
void RGE_View::drawBuildingPreview()
{
    RECT rect;
    SetRect(&rect, m_rect.x, m_rect.y, m_rect.width + m_rect.x, m_rect.height + m_rect.y);
    short placed = g_game->placed_master_id;
    if (placed == -1)
        return;
    RGE_Master_Static_Object *master = g_game->getViewedPlayer()->m_masterObjects[placed];
    if (master == NULL)
        return;
    POINT pointer;
    g_game->getCursorInWindow(&pointer);
    PickResult pick;
    if (pointer.x < rect.left || pointer.x > rect.right || pointer.y < rect.top || pointer.y > rect.bottom
        || pickAtPoint(0x28, 0, pointer.x - rect.left, pointer.y - rect.top, &pick, NULL) != '3')
        return;
    if (g_game->prog_mode.pointer->m_mode != 4 && master->m_objectClass == 0x27) {
        short tileX = (short)pick.x;
        short tileY = (short)pick.y;
        // Across: the rows y, y - 1 and y + 1, from x - 2 to x + 2.
        short left = tileX - 2;
        short right = tileX + 3;
        short across = 0;
        int pass = 0;
        do {
            short x = 0;
            if (left >= 0)
                x = left;
            short xEnd = right;
            if (m_map->m_width <= xEnd)
                xEnd = (short)m_map->m_width - 1;
            short y = tileY;
            if (pass == 1)
                y = tileY - 1;
            else if (pass == 2)
                y = tileY + 1;
            if (y >= 0 && y < m_map->m_height) {
                for (; x < xEnd; x++) {
                    RGE_Tile *tile = &m_map->m_tileRows[y][x];
                    for (int i = 0; i < tile->m_objectCount; i++) {
                        RGE_Static_Object *object = tile->m_objectArray[i];
                        short objectClass = object->m_master->m_objectClass;
                        if (objectClass == 0x1b ? object->m_frame == 2 || object->m_frame == 0 : objectClass == 0x27) {
                            across++;
                            break;
                        }
                    }
                }
            }
        } while (across < 1 && ++pass < 3);
        // Down: the columns x, x - 1 and x + 1, from y - 2 to y + 2.
        short top = tileY - 2;
        short bottom = tileY + 3;
        short down = 0;
        pass = 0;
        do {
            short y = 0;
            if (top >= 0)
                y = top;
            short yEnd = bottom;
            if (m_map->m_height <= yEnd)
                yEnd = (short)m_map->m_height - 1;
            short x = tileX;
            if (pass == 1)
                x = tileX - 1;
            else if (pass == 2)
                x = tileX + 1;
            if (x >= 0 && x < m_map->m_width) {
                for (; y < yEnd; y++) {
                    RGE_Tile *tile = &m_map->m_tileRows[y][x];
                    for (int i = 0; i < tile->m_objectCount; i++) {
                        RGE_Static_Object *object = tile->m_objectArray[i];
                        short objectClass = object->m_master->m_objectClass;
                        if (objectClass == 0x1b ? object->m_frame == 2 || object->m_frame == 1 : objectClass == 0x27) {
                            down++;
                            break;
                        }
                    }
                }
            }
        } while (down < 1 && ++pass < 3);
        // The diagonal of x and y rising together, from (x - 2, y - 2),
        // then (x - 2, y - 3) and (x - 3, y - 2).
        short diagonal = 0;
        for (pass = 0; pass < 3; pass++) {
            short startX = tileX - 2;
            short startY = tileY - 2;
            if (pass == 1)
                startY = tileY - 3;
            else if (pass == 2)
                startX = tileX - 3;
            short x = 0;
            short xEnd = startX + 5;
            if (startX >= 0)
                x = startX;
            if (xEnd >= m_map->m_width)
                xEnd = (short)m_map->m_width - 1;
            short y = 0;
            short yEnd = startY + 5;
            if (startY >= 0)
                y = startY;
            if (yEnd >= m_map->m_height)
                yEnd = (short)m_map->m_height - 1;
            if (x < xEnd) {
                for (; x < xEnd && y < yEnd; x++, y++) {
                    RGE_Tile *tile = &m_map->m_tileRows[y][x];
                    for (int i = 0; i < tile->m_objectCount; i++) {
                        RGE_Static_Object *object = tile->m_objectArray[i];
                        short objectClass = object->m_master->m_objectClass;
                        if (objectClass == 0x1b ? object->m_frame == 2 || object->m_frame == 4 : objectClass == 0x27) {
                            diagonal++;
                            break;
                        }
                    }
                }
                if (diagonal != 0)
                    break;
            }
        }
        // The other diagonal, x rising as y falls, from (x - 2, y + 2), then
        // (x - 3, y + 2) and (x - 2, y + 3).
        short antiDiagonal = 0;
        for (pass = 0; pass < 3; pass++) {
            short startX = tileX - 2;
            short startY = tileY + 2;
            if (pass == 1)
                startX = tileX - 3;
            else if (pass == 2)
                startY = tileY + 3;
            short x = startX;
            short xEnd = startX + 5;
            if (startX < 0)
                x = 0;
            if (xEnd >= m_map->m_width)
                xEnd = (short)m_map->m_width - 1;
            short yEnd = startY - 5;
            if (yEnd < 0)
                yEnd = 0;
            short y = startY;
            if (startY >= m_map->m_height)
                y = (short)m_map->m_height - 1;
            if (x < xEnd) {
                for (; x < xEnd && y > yEnd; x++, y--) {
                    RGE_Tile *tile = &m_map->m_tileRows[y][x];
                    for (int i = 0; i < tile->m_objectCount; i++) {
                        RGE_Static_Object *object = tile->m_objectArray[i];
                        short objectClass = object->m_master->m_objectClass;
                        if (objectClass == 0x1b ? object->m_frame == 2 || object->m_frame == 4 : objectClass == 0x27) {
                            antiDiagonal++;
                            break;
                        }
                    }
                }
                if (antiDiagonal != 0)
                    break;
            }
        }
        if (across > 0 || down > 0 || diagonal > 0 || antiDiagonal > 0) {
            short id = master->m_id;
            int gate;
            if (id == 0x1e7 || id == 0x1ea || id == 0x299 || id == 0x2a1) {
                if (down < across && across > diagonal && across > antiDiagonal)
                    gate = 0x1e7;
                else if (down > across && down > diagonal && down > antiDiagonal)
                    gate = 0x1ea;
                else if (diagonal > across && diagonal > down && diagonal > antiDiagonal)
                    gate = 0x299;
                else if (antiDiagonal > across && antiDiagonal > down && antiDiagonal > diagonal)
                    gate = 0x2a1;
                else
                    gate = -1;
            } else if (id == 0x318 || id == 0x31c || id == 0x320 || id == 0x324) {
                if (down < across && across > diagonal && across > antiDiagonal)
                    gate = 0x318;
                else if (down > across && down > diagonal && down > antiDiagonal)
                    gate = 0x31c;
                else if (diagonal > across && diagonal > down && diagonal > antiDiagonal)
                    gate = 0x320;
                else if (antiDiagonal > across && antiDiagonal > down && antiDiagonal > diagonal)
                    gate = 0x324;
                else
                    gate = -1;
            } else {
                gate = -1;
            }
            if (gate != -1) {
                g_game->setPlacedMaster((short)gate, 0, 0);
                master = g_game->getViewedPlayer()->m_masterObjects[gate];
                if (master == NULL)
                    return;
            }
        }
    }
    int editorOption = g_game->editor_placement_mode;
    int programMode = g_game->prog_mode.pointer->m_mode;
    char snap = programMode != 4 || editorOption == 0;
    master->adjustPlacement(&pick.x, &pick.y, m_world, snap);
    int screenX;
    int screenY;
    if (tile_screen_position((short)pick.x, (short)pick.y, &screenX, &screenY, 1) == 0)
        return;
    short x1, y1, x2, y2, x3, y3, x4, y4;
    master->getOutlineCorners(m_world, pick.x, pick.y, &x1, &y1, &x2, &y2, &x3, &y3, &x4, &y4);
    RGE_Static_Object *ignore = g_game->placed_ignore_selected != 0 ? m_player->m_selectedObject : NULL;
    unsigned char result = (unsigned char)master->checkPlacement(g_game->getViewedPlayer(), pick.x, pick.y, NULL, 1,
                                                          master->m_hillMode, 0, 1, 1, 1, ignore, 0);
    if (result == 0) {
        g_shapeDrawFlags = 5;
    } else {
        unsigned int colour;
        if (editorOption == 2 && programMode == 4) {
            colour = g_paletteYellow;
        } else {
            colour = ((unsigned int)m_world->m_worldTime >> 7) & 7;
            colour = colour < 4 ? colour + 0x22 : 0x2a - colour;
        }
        g_shapeDrawFlags = colour << 4 | 9;
        if (result == 9 && g_game->prog_mode.pointer->m_mode == 4 && g_game->game_mode == 8)
            g_shapeDrawFlags = ((((unsigned int)m_world->m_worldTime >> 8) & 3) + 0x33) << 4 | result;
    }
    int drawX = screenX + ((x1 - x3) / 2 + x3);
    int drawY = screenY + ((y2 - y4) / 2 + y4);
    if (master->m_standingSprite != NULL) {
        g_shapeDrawUnk1 = drawY;
        unsigned char selection = master->m_selectionEffect & 1;
        unsigned char tint = result == 0 ? g_paletteLightGray : g_paletteRed;
        RGE_Static_Object *moved;
        if (g_game->game_mode == 8 && g_game->sub_game_mode == 1 && (moved = m_movedObjects[0]) != NULL) {
            master->drawPlacement(m_renderArea, (short)drawX, (short)drawY, moved->m_owner->m_displayColor, moved->m_frame,
                             0, selection, tint);
        } else {
            int angle = 0;
            int frame = 0;
            RGE_Sprite *sprite = master->m_standingSprite;
            if (sprite != NULL && (sprite->m_sequenceType & 4) != 0) {
                if (sprite->m_angleCount == 1)
                    angle = g_game->placed_facing;
                else
                    frame = g_game->placed_facing;
            }
            master->drawPlacement(m_renderArea, (short)drawX, (short)drawY, g_game->getViewedPlayer()->m_displayColor,
                             frame, angle, selection, tint);
        }
    }
    g_shapeDrawFlags = 0;
}

// 0x87aa30
void RGE_View::updateBrushArea()
{
    set_selected_area(-1, -1, -1, -1);
    RECT rect;
    SetRect(&rect, m_rect.x, m_rect.y, m_rect.x + m_rect.width, m_rect.y + m_rect.height);
    POINT point;
    g_game->getCursorInWindow(&point);
    if (point.x >= rect.left && point.x <= rect.right && point.y >= rect.top && point.y <= rect.bottom) {
        PickResult found;
        if (pickAtPoint(0x28, 0, point.x, point.y, &found, NULL) == '3') {
            short size;
            if (g_game->game_mode == 0x13) {
                size = 3;
                found.x = (float)((int)(found.x / 3.0f) * 3) + 1.0f;
                found.y = (float)((int)(found.y / 3.0f) * 3) + 1.0f;
            } else {
                size = g_game->brush_size;
            }
            int half = size >> 1;
            set_selected_area((int)found.x - half, (int)found.y - half, half + (int)found.x, half + (int)found.y);
        }
    }
}

// 0x87ab80
// The records are the selections' rectangles of tiles (TileRect), the
// same four ints as a Bounds: the area is copied whole.
void RGE_View::addSharedRecord(const Bounds *area)
{
    if (g_outlinedAreaCount < 18)
        g_outlinedAreas[g_outlinedAreaCount++] = *reinterpret_cast<const TileRect *>(area);
}

// The words drawTileShape copies into the shape options, sixteen bytes at a
// time as the executable does (its compiler's constants).
struct DrawWords {
    unsigned int w[4];
};
static const DrawWords kHatchWords = {{0xff00ff, 0xff00ff00, 0xff00ff, 0xff00ff00}};
static const DrawWords kGreyWords = {{0x28002800, 0x280028, 0x28002800, 0x280028}};
static const DrawWords kGridWords = {{0x56005600, 0x560056, 0x56005600, 0x560056}};
static __forceinline void copyWords(unsigned int *to, const DrawWords &from)
{
    *reinterpret_cast<DrawWords *>(to) = from;
}

// 0x87abb0
// A tile's shape put on the view's area at (x, y): hatched in grey from its
// corner for a tile the editor marks (+0xe bit 4); else, counting a tile the
// viewed player does not know (g_viewNotFogTiles), hatched for the grid's marks
// (bit 5) or shaded by the low bits (bit 7), drawn through the second spans
// (unseen ones, 0x80, as a mask) and the first, counting a tile drawn first
// that it does not see (g_viewNotVisibleTiles). The default options after.
// Same 0.832: the calls, tests and stores match in order; the executable
// stores each run of four option words with one 16-byte copy from a constant
// (as in TDrawSystem's constructor, 0x451940). Copied so through
// copyWords (0.912); the executable loads its compiler's aligned
// constants with movaps, this build ours with movups (a constant struct
// built in place goes through the frame: 0.832).
void RGE_View::drawTileShape(int x, int y, TShape *shape, int frame, char seen, unsigned char flags, int drawFirst,
                            int drawSecond)
{
    if (shape == NULL)
        return;
    int left = x - shape->m_frames[frame].hotspotX;
    int top = y - shape->m_frames[frame].hotspotY;
    if ((flags & 0x10) != 0) {
        copyWords(g_shapeDrawOptions.m_hatch, kHatchWords);
        g_shapeDrawFlags = 1;
        copyWords(g_shapeDrawOptions.m_hatchFill, kGreyWords);
        shape->shape_draw(m_drawArea, left, top, frame, NULL, &g_shapeDrawOptions);
    } else {
        if ((g_unifiedVisMapRows[g_drawnTileY][g_drawnTileX] & g_viewExploredMask) == 0)
            g_viewNotFogTiles++;
        if ((flags & 0x20) != 0) {
            copyWords(g_shapeDrawOptions.m_hatch, kHatchWords);
            copyWords(g_shapeDrawOptions.m_hatchFill, kGridWords);
        }
        if ((char)flags < 0) {
            copyWords(g_shapeDrawOptions.m_hatch, kHatchWords);
            unsigned int shade = (flags & 0xf) * 0x10001000 + 0x4000400;
            g_shapeDrawOptions.m_hatchFill[0] = shade;
            g_shapeDrawOptions.m_hatchFill[1] = shade;
            g_shapeDrawOptions.m_hatchFill[2] = shade;
            g_shapeDrawOptions.m_hatchFill[3] = shade;
        }
        if (seen == (char)0x80)
            g_shapeDrawFlags = 1;
        if (drawSecond != 0) {
            m_drawArea->m_currentSpans = m_changedSpans[1];
            g_shapeDrawFlags = 1;
            shape->shape_draw(m_drawArea, x, y, frame, NULL, &g_shapeDrawOptions);
            g_shapeDrawFlags = 0;
        }
        if ((flags & 0xa0) != 0)
            g_shapeDrawFlags = 1;
        if (drawFirst != 0) {
            m_drawArea->m_currentSpans = m_changedSpans[0];
            shape->shape_draw(m_drawArea, x, y, frame, NULL, &g_shapeDrawOptions);
            if ((g_unifiedVisMapRows[g_drawnTileY][g_drawnTileX] & g_viewVisibleMask) == 0)
                g_viewNotVisibleTiles++;
        }
        m_drawArea->m_currentSpans = m_drawArea->m_spans;
    }
    g_shapeDrawOptions.m_hatch[0] = 0xff00ff;
    g_shapeDrawOptions.m_hatch[1] = 0xff00ff00;
    g_shapeDrawOptions.m_hatch[2] = 0xff00ff;
    g_shapeDrawOptions.m_hatch[3] = 0xff00ff00;
    g_shapeDrawFlags = 0;
    g_shapeDrawOptions.m_hatchFill[0] = 0;
    g_shapeDrawOptions.m_hatchFill[1] = 0;
    g_shapeDrawOptions.m_hatchFill[2] = 0;
    g_shapeDrawOptions.m_hatchFill[3] = 0;
}

// The eight neighbours of a tile and each one's bit in a blend's sides
// (0xab4d70).
static const struct {
    int dx;
    int dy;
    int bit;
} s_viewNeighbours[8] = {{-1, -1, 1}, {1, -1, 2}, {1, 1, 4}, {-1, 1, 8},
                         {0, -1, 16}, {1, 0, 32}, {0, 1, 64}, {-1, 0, 128}};

// The blend of a terrain over another by their draw classes, the one blended
// over first (0xab4bb0; terrainrenderer.cpp keeps its own copy).
static const int s_viewBlendOfClasses[8][8] = {
    {2, 3, 2, 1, 1, 6, 5, 4}, {3, 3, 3, 1, 1, 6, 5, 4}, {2, 3, 2, 1, 1, 6, 1, 4}, {1, 1, 1, 0, 7, 6, 5, 4},
    {1, 1, 1, 7, 7, 6, 5, 4}, {6, 6, 6, 6, 6, 6, 5, 4}, {5, 5, 1, 5, 5, 5, 5, 4}, {4, 3, 4, 4, 4, 4, 4, 4},
};

// 0x87ada0
// 0.87 (two attempts): the calls, their arguments, the tests, the stores and
// their order match the executable's (the search for the lowest overlay is
// vectorised alike); it lays its frame out otherwise (the overlays' list at
// its bottom, the arguments copied to more slots) and picks some values
// with the other cmov condition (layout only). Never reached in the browser
// (its terrain is drawn by the renderer). The executable's slope
// switch has a case 0 in its table (0 to 16); a `case 0` storing the -1
// again gives that table but the same score, so it is left out.
// TODO(decomp): with no neighbour to blend, the passes are still two and
// pick from the list's first two words, never set (-1 for the one picked
// when both are past the highest), as the executable does; the slope of a
// value above 16 leaves the pattern at -1 (g_patternMasks[-1]), kept.
// The grid marks' tests `== 0` first (ifflip):
// 0.874. Left: frame and registers.
// `shape` declared at the top (declup.py: 0.913).
int RGE_View::drawTileTerrain(RGE_Tile *tile, unsigned char terrain, int x, int y, int tileX, int tileY, char seen,
                           int drawFirst, int drawSecond)
{
    TShape *shape = NULL;
    if (seen == 0)
        return 0;
    unsigned char flags = tile->m_redrawFlags;
    int bordered = tile->unk_0xf & 1;
    if (drawFirst != 0 && (m_player->m_visibleBits & g_unifiedVisMapRows[tileY][tileX]) == 0)
        g_viewNotVisibleTiles++;
    if (bordered != 0 && tile->m_objects == NULL) {
        unsigned char base = tile->m_terrain;
        if (m_map->m_terrainTypes[base].m_terrainToDraw != -1)
            base = (unsigned char)m_map->m_terrainTypes[base].m_terrainToDraw;
        int baseLevel = m_map->m_terrainTypes[base].m_drawLevel;
        if (tile->m_type != 0) {
            shape = g_flatTileShape;
        } else {
            m_map->takeTileCache(tile);
            shape = reinterpret_cast<TShape *>(tile->m_objects);
        }
        int slopes[8];
        int overlays[10];
        int count = 0;
        for (int i = 0; i < 8; i++) {
            int ny = s_viewNeighbours[i].dy + tileY;
            int nx;
            if (ny < 0 || (nx = s_viewNeighbours[i].dx + tileX) < 0 || nx >= m_map->m_width || ny >= m_map->m_height) {
                slopes[i] = 0;
                continue;
            }
            RGE_Tile *neighbour = &m_map->m_tileRows[ny][nx];
            unsigned char other = neighbour->m_terrain;
            slopes[i] = neighbour->m_type;
            if (m_map->m_terrainTypes[other].m_terrainToDraw != -1)
                other = (unsigned char)m_map->m_terrainTypes[other].m_terrainToDraw;
            if (other != base) {
                int level = m_map->m_terrainTypes[other].m_drawLevel;
                if (level >= baseLevel) {
                    int key = level * 0x100 + other;
                    for (int j = 0; j < count; j++) {
                        if (overlays[j] == key)
                            goto listed;
                    }
                    overlays[count++] = key;
                listed:;
                }
            }
        }
        int passes = count >= 1 ? count : 2 - count;
        int parity = (tileY + tileX) & 3;
        for (int pass = 0; pass < passes; pass++) {
            unsigned int borders = 0;
            int best = 0x7fffffff;
            int bestIndex = -1;
            for (int i = 0; i < passes; i++) {
                if (overlays[i] < best) {
                    best = overlays[i];
                    bestIndex = i;
                }
            }
            int *chosen = &overlays[bestIndex];
            unsigned char overlay = (unsigned char)*chosen;
            for (int i = 0; i < 8; i++) {
                int ny = s_viewNeighbours[i].dy + tileY;
                int nx;
                if (ny >= 0 && (nx = s_viewNeighbours[i].dx + tileX) >= 0 && nx < m_map->m_width && ny < m_map->m_height) {
                    unsigned char other = m_map->m_tileRows[ny][nx].m_terrain;
                    unsigned char drawn = (unsigned char)m_map->m_terrainTypes[other].m_terrainToDraw;
                    if (drawn == 0xff)
                        drawn = other;
                    if (drawn == overlay)
                        borders |= s_viewNeighbours[i].bit;
                }
            }
            TShape *baseShape;
            int baseFrame;
            if (pass == 0) {
                baseShape = m_map->m_terrainTypes[base].m_shape;
                baseFrame = getTerrainFrame(base, 0, (short)tileX, (short)tileY);
            } else {
                baseShape = shape;
                baseFrame = 0;
            }
            TShape *overlayShape = m_map->m_terrainTypes[overlay].m_shape;
            int overlayFrame = getTerrainFrame(overlay, 0, (short)tileX, (short)tileY);
            int blend = s_viewBlendOfClasses[m_map->m_terrainTypes[base].m_drawClass]
                                            [m_map->m_terrainTypes[overlay].m_drawClass];
            unsigned char *cells = static_cast<unsigned char *>(g_blendMaskIndices) + borders * 4;
            bool withCells = false;
            for (int i = 0; i < 4; i++) {
                if (cells[i] == 0xff)
                    break;
                if (g_blendModes[blend].present[cells[i]])
                    withCells = true;
            }
            if (withCells)
                blendWithCells(shape, 0, baseShape, baseFrame, overlayShape, overlayFrame, borders, blend, parity);
            else
                blendWithBits(shape, 0, baseShape, baseFrame, overlayShape, overlayFrame, borders, blend, parity);
            *chosen = 0x7fffffff;
        }
    }
    if (tile->m_type != 0 && tile->m_objects == NULL) {
        int pattern = -1;
        int frame;
        if (shape == NULL) {
            shape = m_map->m_terrainTypes[terrain].m_shape;
            frame = getTerrainFrame(terrain, 0, tileX, tileY);
        } else {
            frame = 0;
        }
        unsigned char *data = reinterpret_cast<unsigned char *>(shape->m_data);
        unsigned char *commands = data + *reinterpret_cast<unsigned int *>(data + shape->m_frames[frame].commandTable);
        int corners[8];
        for (int i = 0; i < 8; i++) {
            int nx = s_viewNeighbours[i].dx + tileX;
            int ny = s_viewNeighbours[i].dy + tileY;
            if (ny < 0 || nx < 0 || nx >= m_map->m_width || ny >= m_map->m_height)
                corners[i] = -1;
            else
                corners[i] = m_map->m_tileRows[ny][nx].m_type;
        }
        unsigned char *masks[16];
        int maskCount = 0;
        switch (tile->m_type) {
        case 1:
        case 9:
            pattern = 2;
            masksOfSlope1(corners, masks, &maskCount);
            break;
        case 2:
        case 10:
            pattern = 2;
            masksOfSlope2(corners, masks, &maskCount);
            break;
        case 3:
        case 11:
            pattern = 0;
            masksOfSlope3(corners, masks, &maskCount);
            break;
        case 4:
        case 12:
            pattern = 1;
            masksOfSlope4(corners, masks, &maskCount);
            break;
        case 5:
            pattern = 0;
            masksOfSlope5(corners, masks, &maskCount);
            break;
        case 6:
            pattern = 0;
            masksOfSlope6(corners, masks, &maskCount);
            break;
        case 7:
            pattern = 1;
            masksOfSlope7(corners, masks, &maskCount);
            break;
        case 8:
            pattern = 1;
            masksOfSlope8(corners, masks, &maskCount);
            break;
        case 13:
            pattern = 3;
            masksOfSlope13(corners, masks, &maskCount);
            break;
        case 14:
            pattern = 3;
            masksOfSlope14(corners, masks, &maskCount);
            break;
        case 15:
            pattern = 1;
            masksOfSlope15(corners, masks, &maskCount);
            break;
        case 16:
            pattern = 0;
            masksOfSlope16(corners, masks, &maskCount);
            break;
        }
        // The list made unique: a later copy of an earlier mask gives its
        // place to the list's last.
        for (int i = 1; i <= maskCount - 1; i++) {
            for (int j = i; j < maskCount; j++) {
                if (masks[i - 1] == masks[j]) {
                    maskCount--;
                    if (j < maskCount)
                        masks[j] = masks[maskCount];
                    j--;
                }
            }
        }
        makeSlopeShape(tile, commands, g_patternMasks[pattern], masks, maskCount);
    } else if (shape != NULL) {
        tile->m_objects = reinterpret_cast<RGE_Object_List *>(shape);
    }
    g_viewNotFogTiles += (g_viewExploredMask & g_drawnTileVisibility) == 0;
    if (g_editorGridSpacing > 0 && (flags & ~0x20) == 0 && g_game->prog_mode.pointer->m_mode == 4) {
        unsigned char marked = tileX % g_editorGridSpacing == 0 ? flags | 0x20 : flags;
        marked = tileY % g_editorGridSpacing == 0 ? marked | 0x20 : marked;
        flags = marked;
        if ((marked & 0xa0) == 0 && ((tileX + tileY) & 1) != 0)
            flags = marked | 0x81;
    }
    TShape *drawShape = reinterpret_cast<TShape *>(tile->m_objects);
    int frame;
    if (drawShape == NULL) {
        drawShape = m_map->m_terrainTypes[terrain].m_shape;
        frame = getTerrainFrame(terrain, tile->m_type, tileX, tileY);
    } else {
        frame = 0;
    }
    int drawn;
    if (drawShape != NULL && frame != -1) {
        drawTileShape(x, y, drawShape, frame, seen, flags, drawFirst, drawSecond);
        drawn = 1;
    } else {
        drawn = 0;
    }
    if (m_map->m_disableTileCaching != 0)
        tile->m_objects = NULL;
    return drawn;
}

// 0x87b900
// TODO(decomp): drawing into another area than the terrain buffer, the
// executable passes the level-10 drawing a rectangle it never set (the
// panel's corners are kept only for the terrain buffer; its slots hold
// whatever they held); kept.
void RGE_View::draw_view(char level, TDrawArea *area)
{
    RECT rect;
    SetRect(&rect, m_rect.x, m_rect.y, m_rect.x + m_rect.width, m_rect.y + m_rect.height);
    if (area == NULL)
        area = m_renderArea;
    m_drawArea = area;
    if (area == NULL)
        return;
    int left;
    int top;
    int right;
    int bottom;
    if (area == m_terrainBuffer.get()) {
        left = rect.left;
        top = rect.top;
        right = rect.right;
        bottom = rect.bottom;
        m_firstTileScreen.x -= (short)left;
        m_firstTileScreen.y -= (short)top;
        rect.right = right - left;
        m_cornerPixelX += left;
        g_viewCornerPixelX = m_cornerPixelX;
        rect.bottom = bottom - top;
        m_cornerPixelY += top;
        g_viewCornerPixelY = m_cornerPixelY;
        rect.left = 0;
        rect.top = 0;
    }
    if (m_drawArea->Lock("view::draw_view") != NULL) {
        if (m_renderArea->Lock("view::draw_view") != NULL) {
            if (level == 10) {
                RECT drawRect = {left, top, right, bottom};
                drawFrame(10, &drawRect);
            } else {
                walkTiles(level, 0, 0, 0, 0, 0, 0, 0, 0);
            }
            m_renderArea->Unlock("view::draw_view");
        }
        m_drawArea->Unlock("view::draw_view");
    }
    if (m_drawArea == m_terrainBuffer.get()) {
        m_firstTileScreen.x += (short)left;
        m_cornerPixelX -= left;
        m_firstTileScreen.y += (short)top;
        m_cornerPixelY -= top;
        g_viewCornerPixelX = m_cornerPixelX;
        g_viewCornerPixelY = m_cornerPixelY;
    }
    m_drawArea = NULL;
    g_shapeRenderer = NULL;
}

// 0x87bac0
// The drag ended: the pointer put back where the button went down (1, 6
// to 8), the box from there to the drag's last place selected (2,
// through 0x87cc60), or slot 57 told of the point (9); the pointer shown again
// after the drags that hid it, the mouse let go.
void RGE_View::endDrag()
{
    switch (m_dragMode) {
    case 1:
    case 6:
    case 7:
    case 8: {
        POINT point;
        point.x = m_mouseDownPosition.x;
        point.y = m_mouseDownPosition.y;
        ClientToScreen(m_renderArea->m_window, &point);
        SetCursorPos(point.x, point.y);
        break;
    }
    case 2:
        selectBox(4, m_mouseDownPosition.x <= m_dragX ? m_mouseDownPosition.x : m_dragX,
                  m_mouseDownPosition.y <= m_dragY ? m_mouseDownPosition.y : m_dragY,
                  m_mouseDownPosition.x <= m_dragX ? m_dragX : m_mouseDownPosition.x,
                  m_mouseDownPosition.y <= m_dragY ? m_dragY : m_mouseDownPosition.y);
        break;
    case 9:
        applyEditorBrush(m_mouseDownPosition.x, m_mouseDownPosition.y, m_mouseDownPosition.x, m_mouseDownPosition.y, 0);
        break;
    }
    if (m_dragMode == 1 || m_dragMode == 2 || m_dragMode == 6 || m_dragMode == 7 || m_dragMode == 8)
        m_dragPointerHider.Show();
    release_mouse();
    m_dragMode = 0;
}

// 0x87bbe0
void RGE_View::get_tile_count(short *width, short *height)
{
    if (width != NULL)
        *width = m_tileCount.x;
    if (height != NULL)
        *height = m_tileCount.y;
}

// 0x87bc10
int RGE_View::get_selected_area(int *x1, int *y1, int *x2, int *y2, int ordered)
{
    *x1 = g_viewFrame[0];
    *y1 = g_viewFrame[1];
    *x2 = g_viewFrame[2];
    *y2 = g_viewFrame[3];
    if (*x1 == -1 && *y1 == -1 && *x2 == -1 && *y2 == -1)
        return 0;
    if (*x1 < 0)
        *x1 = 0;
    else if (*x1 >= m_map->m_width)
        *x1 = m_map->m_width - 1;
    if (*y1 < 0)
        *y1 = 0;
    else if (*y1 >= m_map->m_height)
        *y1 = m_map->m_height - 1;
    if (*x2 < 0)
        *x2 = 0;
    else if (*x2 >= m_map->m_width)
        *x2 = m_map->m_width - 1;
    if (*y2 < 0)
        *y2 = 0;
    else if (*y2 >= m_map->m_height)
        *y2 = m_map->m_height - 1;
    if (ordered != 0) {
        int left = *x1;
        int top = *y1;
        int right = *x2;
        int bottom = *y2;
        *x1 = left < right ? left : right;
        *y1 = top < bottom ? top : bottom;
        *x2 = left > right ? left : right;
        *y2 = top > bottom ? top : bottom;
    }
    return 1;
}

// 0x87bd30
// The box of a tile in the map's pixels: from its screen place, half a
// tile's height up, as wide as its shape; as tall as a tile, half a tile for
// the slopes 1, 5, 7, 9 and 13, a tile and a half for 2, 6, 8, 10 and 14,
// none for the others. Out of the map: 0xffff.
int RGE_View::getTileShapeBox(int tileX, int tileY, int *shape, int *left, int *top, int *right, int *bottom)
{
    if (tileX >= 0 && tileY >= 0 && tileX < m_map->m_width && tileY < m_map->m_height) {
        RGE_Tile *tile = &m_map->m_tileRows[tileY][tileX];
        unsigned int type = tile->m_type;
        *shape = type;
        *left = tile->m_screenX;
        *right = tile->m_screenX - 1 + m_map->m_tileSizes[type].m_width;
        int y = tile->m_screenY - m_tileHalfHeight;
        *top = y;
        switch (type) {
        case 0:
        case 3:
        case 4:
        case 0xb:
        case 0xc:
        case 0xf:
        case 0x10:
            *bottom = m_tileHeight + y;
            return 1;
        case 1:
        case 5:
        case 7:
        case 9:
        case 0xd:
            *bottom = m_tileHalfHeight + y;
            return 1;
        case 2:
        case 6:
        case 8:
        case 10:
        case 0xe:
            *bottom = m_tileHalfHeight + m_tileHeight + y;
            return 1;
        default:
            *bottom = y;
            return 1;
        }
    }
    *shape = 0;
    *left = 0xffff;
    *top = 0xffff;
    *right = *left;
    *bottom = *top;
    return 0;
}

// 0x87be80
// A bit for each neighbour that `mask` does not see: 1 up-left, 2
// down-left, 4 down-right, 8 up-right, 0x10 left, 0x20 down, 0x40 right, 0x80
// up (the rows of g_unifiedVisMapRows are the map's). Inside the map's edge
// all eight are read; on it, those out of the map count as unseen when
// `outsideSeen` is set.
// 0.865 (int return as the callers read eax, the
// inner test first, the rows indexed at each read): the tests and their
// order match; the executable makes some bits with neg/sbb where this
// build uses cmov, and keeps other registers (two attempts, layout).
// Tests in the executable's sense (ifflip/ifflip2): 0.896.
int RGE_View::edgeShape(int x, int y, int width, int height, unsigned int mask, bool outsideSeen)
{
    unsigned int bits;
    if (x > 0 && y > 0 && x < width - 1 && y < height - 1) {
        bits = (g_unifiedVisMapRows[y - 1][x] & mask) != 0 ? 0 : 0x80;
        if ((g_unifiedVisMapRows[y][x + 1] & mask) == 0)
            bits |= 0x40;
        if ((g_unifiedVisMapRows[y + 1][x] & mask) == 0)
            bits |= 0x20;
        if ((g_unifiedVisMapRows[y][x - 1] & mask) == 0)
            bits |= 0x10;
        if ((g_unifiedVisMapRows[y - 1][x + 1] & mask) == 0)
            bits |= 8;
        if ((g_unifiedVisMapRows[y + 1][x + 1] & mask) == 0)
            bits |= 4;
        if ((g_unifiedVisMapRows[y + 1][x - 1] & mask) == 0)
            bits |= 2;
        if ((g_unifiedVisMapRows[y - 1][x - 1] & mask) == 0)
            bits |= 1;
        return (unsigned char)m_edgeShapes[bits];
    }
    if (x <= 0)
        bits = outsideSeen ? 0x10 : 0;
    else
        bits = (g_unifiedVisMapRows[y][x - 1] & mask) != 0 ? 0 : 0x10;
    if (x < width - 1) {
        if ((g_unifiedVisMapRows[y][x + 1] & mask) == 0)
            bits |= 0x40;
    } else if (outsideSeen) {
        bits |= 0x40;
    }
    if (y >= 1) {
        if ((g_unifiedVisMapRows[y - 1][x] & mask) == 0)
            bits |= 0x80;
    } else {
        if (outsideSeen)
            bits |= 0x80;
    }
    if (y < height - 1) {
        if ((g_unifiedVisMapRows[y + 1][x] & mask) == 0)
            bits |= 0x20;
    } else if (outsideSeen) {
        bits |= 0x20;
    }
    if (x > 0) {
        if (y > 0 && (g_unifiedVisMapRows[y - 1][x - 1] & mask) == 0)
            bits |= 1;
        if (y < height - 1 && (g_unifiedVisMapRows[y + 1][x - 1] & mask) == 0)
            bits |= 2;
    }
    if (x < width - 1) {
        if (y > 0 && (g_unifiedVisMapRows[y - 1][x + 1] & mask) == 0)
            bits |= 8;
        if (y < height - 1 && (g_unifiedVisMapRows[y + 1][x + 1] & mask) == 0)
            bits |= 4;
    }
    return (unsigned char)m_edgeShapes[bits];
}

// 0x87c080
// A slope's entry of a terrain gives the count of its frames, the frames
// between two places of the pattern and the first frame (as the width,
// height and drop of a tile's size); a terrain with a pattern of rows and
// columns (+0xc2, +0xc4) takes the frame of the place in it, the first one
// past the count.
short RGE_View::getTerrainFrame(unsigned char terrain, unsigned char type, short x, short y)
{
    RGE_Tile_Set *set = &m_map->m_terrainTypes[terrain];
    if (set == NULL || set->m_shape == NULL)
        return -1;
    RGE_Tile_Size *frames = &set->m_tiles[type];
    if (frames == NULL)
        return -1;
    int count = frames->m_width;
    if (count == 0)
        return -1;
    int place = 0;
    if (count > 1) {
        int rows = set->m_rows;
        int columns = set->m_cols;
        if (rows > 1 || columns > 1) {
            int row = rows > 0 ? y % rows : 0;
            int column = columns > 0 ? x % columns : 0;
            place = row * columns + column;
        }
    }
    short index = place <= count - 1 ? (short)place : 0;
    return index * frames->m_height + frames->m_deltaY;
}

// 0x87c140
int RGE_View::tile_screen_position(short x, short y, int *screenX, int *screenY, int elevated)
{
    if (screenX != NULL)
        *screenX = 0;
    if (screenY != NULL)
        *screenY = 0;
    if (x >= 0 && x < m_map->m_width && y >= 0 && y < m_map->m_height) {
        RGE_Tile *tile = &m_map->m_tileRows[y][x];
        if (tile != NULL) {
            int left = tile->m_screenX - m_cornerPixelX;
            unsigned char type = tile->m_type;
            int top = m_map->m_tileSizes[type].m_deltaY - m_cornerPixelY + tile->m_screenY;
            if (elevated) {
                if (type != 0)
                    top += m_elevHeight / 2;
                if (type == 6 || type == 5 || type == 3 || type == 0xb)
                    top -= m_elevHeight;
            }
            *screenX = (short)left;
            *screenY = (short)top;
            return 1;
        }
    }
    return 0;
}

// 0x87c230
// The drag moved to the panel's point (x, y), by m_dragMode: a box (2)
// keeps its corner inside the panel and returns 0; 6 moves the player's
// view to the tile under a point inside the panel; 7 turns the player's map
// place (its +0x118, +0x11a) by half the move and returns 1; 8 moves the
// view by half the move in tiles; the others (1, 3, 4, 9...) move the view
// by a 16th of the move (3, 4 and 9 only while the pointer goes past an
// edge of the panel, by the tile size, outward). 1 and 6 to 8 keep the
// pointer within 8 pixels of where the button went down (put back there);
// 3, 4, 9 without scrolling take the point as that place instead. Then 3
// makes the views' frame of tiles reach the tile under the point, 4 puts
// the selected object there (the editor's move) and 9 tells slot 57 of
// the move. Returns whether the player's view moved (0 when the point did
// not).
// Score 0.897: the calls, arguments, tests and stores match in order; the
// rest is frame slots and the compiler's form of the second range test
// (two compares where the source has the first one's unsigned test).
// Tests in the executable's sense (ifflip/ifflip2): 0.899.
int RGE_View::dragTo(int x, int y)
{
    int marginX = m_tileWidth;
    int marginY = m_tileHeight;
    if (x == m_dragX && y == m_dragY)
        return 0;
    float viewX = m_player->m_viewX;
    float viewY = m_player->m_viewY;
    PickResult pick;
    switch (m_dragMode) {
    case 2: {
        m_dragX = x;
        m_dragY = y;
        ui::Rect area = m_rect;
        ui::Position point(x, y);
        ui::Position inside = area.constrain(point);
        m_dragX = inside.x;
        m_dragY = inside.y;
        return 0;
    }
    default: {
        RECT area;
        SetRect(&area, m_rect.x, m_rect.y, m_rect.x + m_rect.width, m_rect.y + m_rect.height);
        int scrolls;
        if (m_dragMode == 3 || m_dragMode == 4 || m_dragMode == 9) {
            if ((x < area.left + marginX && x < m_dragX) || (x > area.right - marginX && x > m_dragX)
                || (y < area.top + marginY && y < m_dragY) || (y > area.bottom - marginY && y > m_dragY))
                scrolls = 1;
            else
                scrolls = 0;
        } else {
            scrolls = 1;
        }
        int dy = y - m_dragY;
        if (dy != 0 && dy > -200 && dy < 200 && scrolls != 0)
            m_player->setViewPosition(m_player->m_viewX - (float)dy * 0.0625f,
                                      (float)dy * 0.0625f + m_player->m_viewY, 0);
        int lastX = m_dragX;
        int dx = x - lastX;
        if (dx != 0 && dx < 200 && dx > -200 && scrolls != 0) {
            m_player->setViewPosition((float)dx * 0.0625f + m_player->m_viewX,
                                      (float)dx * 0.0625f + m_player->m_viewY, 0);
            lastX = m_dragX;
        }
        int lastY = m_dragY;
        m_dragX = x;
        m_dragY = y;
        if (scrolls != 0) {
            if (abs(y - m_mouseDownPosition.y) > 8 || abs(x - m_mouseDownPosition.x) > 8) {
                POINT point;
                point.x = m_mouseDownPosition.x;
                point.y = m_mouseDownPosition.y;
                ClientToScreen(m_renderArea->m_window, &point);
                SetCursorPos(point.x, point.y);
                m_dragX = m_mouseDownPosition.x;
                m_dragY = m_mouseDownPosition.y;
            }
        } else {
            m_mouseDownPosition.x = x;
            m_mouseDownPosition.y = y;
        }
        if (m_dragMode == 3) {
            if (pickAtPoint(0x28, 0, x, y, &pick, NULL) == '3' && m_player != NULL)
                set_selected_area(g_viewFrame[0], g_viewFrame[1], (int)pick.x, (int)pick.y);
        } else if (m_dragMode == 4) {
            if (m_player->m_selectedObject != NULL && pickAtPoint(0x28, 0, x, y, &pick, NULL) == '3') {
                m_player->m_selectedObject->new_location(pick.x, pick.y, 0.0f);
                RGE_Static_Object *object = m_player->m_selectedObject;
                if (object->m_spriteList != NULL)
                    object->m_spriteList->getLowestLayer();
                else if (object->m_sprite != NULL)
                    object->m_sprite->getLowestLayer();
            }
        } else if (m_dragMode == 9) {
            applyEditorBrush(lastX, lastY, x, y, 2);
        }
        break;
    }
    case 6:
        if (is_inside(x, y, true) && pickAtPoint(0x28, 0, x, y, &pick, NULL) == '3')
            m_player->setViewPosition(pick.x + 0.5f, pick.y + 0.5f, 0);
        m_dragX = x;
        m_dragY = y;
        break;
    case 7: {
        int dy = y - m_dragY;
        if (dy != 0 && dy < 100 && dy > -100) {
            m_player->m_mapY += (short)(int)((float)dy * 0.5f);
            m_player->m_mapX += (short)(int)((float)dy * -0.5f);
        }
        int dx = x - m_dragX;
        if (dx != 0 && dx < 100 && dx > -100) {
            short step = (short)(int)((float)dx * -0.5f);
            m_player->m_mapY -= step;
            m_player->m_mapX -= step;
        }
        if (abs(y - m_mouseDownPosition.y) > 8 || abs(x - m_mouseDownPosition.x) > 8) {
            POINT point;
            point.x = m_mouseDownPosition.x;
            point.y = m_mouseDownPosition.y;
            ClientToScreen(m_renderArea->m_window, &point);
            SetCursorPos(point.x, point.y);
            y = m_mouseDownPosition.y;
            x = m_mouseDownPosition.x;
        }
        m_dragX = x;
        m_dragY = y;
        return 1;
    }
    case 8: {
        int dy = y - m_dragY;
        if (dy != 0 && dy < 100 && dy > -100)
            m_player->setViewPosition(viewX - (float)(int)((float)dy * 0.5f),
                                      (float)(int)((float)dy * 0.5f) + viewY, 0);
        int dx = x - m_dragX;
        if (dx != 0 && dx < 100 && dx > -100)
            m_player->setViewPosition((float)(int)((float)dx * 0.5f) + m_player->m_viewX,
                                      (float)(int)((float)dx * 0.5f) + m_player->m_viewY, 0);
        if (abs(y - m_mouseDownPosition.y) > 8 || abs(x - m_mouseDownPosition.x) > 8) {
            POINT point;
            point.x = m_mouseDownPosition.x;
            point.y = m_mouseDownPosition.y;
            ClientToScreen(m_renderArea->m_window, &point);
            SetCursorPos(point.x, point.y);
            y = m_mouseDownPosition.y;
            x = m_mouseDownPosition.x;
        }
        m_dragX = x;
        m_dragY = y;
        break;
    }
    }
    if (viewX != m_player->m_viewX || viewY != m_player->m_viewY)
        return 1;
    return 0;
}

// 0x87c910
// The objects on the tile in order; each one alive (state below 7), seen
// as the fog lets it be (its master's +0x6d when fogged), of a selection
// level at least the walk's second one (+0x1ad), and the viewed player's
// own at the levels 0x2b and 0x2c. At 0x2c each in the box is added to the
// player's selection (addToSelection 0x754a20, not selectObject:
// callscan), until it is full (the last one added is returned);
// otherwise the best under the point: the first, or one the player owns
// over another's, or one of a higher level, `previous` only when nothing
// else was found; its screen place is given.
RGE_Static_Object *RGE_View::pickTileObject(RGE_Tile *tile, short screenX, short screenY, short x, short y,
                                          POINT *point, POINT *corner, short *outScreenX, short *outScreenY,
                                          RGE_Static_Object *previous, char fogged)
{
    RGE_Static_Object *best = NULL;
    for (int i = 0; i < tile->m_objectCount; i++) {
        RGE_Static_Object *object = tile->m_objectArray[i];
        if (object->m_state >= 7)
            continue;
        if (fogged && object->m_master->m_fogVisibility == 0)
            continue;
        if (object->m_master->m_selectLevel < (unsigned char)m_pickMinSelectLevel)
            continue;
        if ((m_drawLevel == 0x2b || m_drawLevel == 0x2c) && object->m_owner != (WorldPlayerBase *)m_player)
            continue;
        if (m_drawLevel == 0x2c) {
            if (object->inBox(screenX, screenY, (short)corner->x, (short)corner->y, (short)point->x,
                              (short)point->y)) {
                if (m_player->addToSelection(object, 0) == 0)
                    return best;
                best = object;
            }
            continue;
        }
        if (!object->isUnderPoint(screenX, screenY, (short)point->x, (short)point->y, 5))
            continue;
        if (previous != NULL && object == previous) {
            if (best != NULL)
                return best;
        } else if (best != NULL
                   && (object->m_owner != (WorldPlayerBase *)m_player && best->m_owner == (WorldPlayerBase *)m_player
                       || object->m_master->m_selectLevel < best->m_master->m_selectLevel)) {
            continue;
        }
        short dx;
        short dy;
        short right;
        short bottom;
        best = object;
        if (object->getDrawBounds(&dx, &dy, &right, &bottom) == 0) {
            dx = 0;
            dy = 0;
        }
        *outScreenX = object->m_drawX + (short)dx + screenX;
        *outScreenY = object->m_drawY + (short)dy + screenY;
    }
    return best;
}

// 0x87cad0
// Within the box of the tile's slope; with the map's terrain 7 (its
// pattern of tiles) loaded, on a pixel of its frame for the tile.
// TODO(decomp): the tile's +0x14 is read as the shape its terrain is drawn
// with (map.h has it as the tile's object list); kept.
int RGE_View::isPointOnTile(RGE_Tile *tile, short screenX, short screenY, short x, short y, POINT *point)
{
    unsigned char type = tile != NULL ? tile->m_type : 0;
    int pointX = point->x;
    if (pointX < screenX || pointX >= m_map->m_tileSizes[type].m_width + screenX)
        return 0;
    int pointY = point->y;
    if (pointY < screenY || pointY >= m_map->m_tileSizes[type].m_height + screenY)
        return 0;
    if ((unsigned int)m_map->mNumValidTerrainTypes > 7 && m_map->m_terrainTypes[7].m_enabled != 0) {
        TShape *shape;
        short frame;
        if (tile != NULL && (shape = reinterpret_cast<TShape *>(tile->m_objects)) != NULL) {
            frame = 0;
        } else {
            shape = m_map->m_terrainTypes[7].m_shape;
            frame = getTerrainFrame(7, type, x, y);
        }
        if (shape != NULL && frame != -1 && !shape->shape_check(pointX - screenX, pointY - screenY, frame, false,
                                                                 false, false))
            return 0;
    }
    return 1;
}

// 0x87cbd0
// The walk at a level from the point (x, y), the same point as the box's
// other corner; at 0x28 (a tile) without `previous`, which the walk then
// replaces by the object or the tile it found.
// The walk's thing is a local of its own: the parameter, changed and then
// its address taken, was copied into a local with a stack cookie, which the
// executable has not (0.844 so).
char RGE_View::pickAtPoint(char level, unsigned char selectLevel, int x, int y, PickResult *found,
                            void *previous)
{
    void *thing = level == 0x28 ? NULL : previous;
    POINT point = {x, y};
    POINT corner = {x, y};
    *found = PickResult();
    char result = (char)walkTiles(level, (char)selectLevel, &point, &corner, &thing,
                                     &found->x, &found->y, &found->screenX, &found->screenY);
    if (result == '4') {
        found->object = static_cast<RGE_Static_Object *>(thing);
        return '4';
    }
    if (result == '3')
        found->tile = static_cast<RGE_Tile *>(thing);
    return result;
}

// 0x87cc60
// The box select: each object the box holds (0x87cee0, the player's own of
// at least `minLevel`) added to the selection (an annex's head building
// instead), the selection emptied first when the selected object is not the
// player's or of another level, until one cannot be added. With none, the
// best object near the box's centre (slot 61 within half its smaller side,
// 50 at most; its pickScore, 5 more for the player's own; of level 2 at
// least and seen) is added the same way.
bool RGE_View::selectBox(int minLevel, int left, int top, int right, int bottom)
{
    bool selected = false;
    bool first = true;
    int count = findObjectsInBox(left, top, right, bottom, 10, 0x14, m_player->m_index, minLevel, 1);
    for (int i = 0; i < count; i++) {
        if (g_pickedObjects[i].id == -1)
            continue;
        RGE_Static_Object *object = static_cast<RGE_Static_Object *>(m_world->m_objects[g_pickedObjects[i].id]);
        if (object == NULL || object->m_state >= 7)
            continue;
        if (object->m_master->m_masterType == 0x50 && static_cast<TRIBE_Building_Object *>(object)->m_headBuilding != NULL)
            object = static_cast<TRIBE_Building_Object *>(object)->m_headBuilding;
        if (first) {
            RGE_Static_Object *selectedObject = m_player->m_selectedObject;
            if (selectedObject != NULL
                && (selectedObject->m_owner != (WorldPlayerBase *)m_player
                    || m_player->getLowestSelectLevel() != object->m_master->m_selectLevel))
                m_player->deselectAll();
            first = false;
        }
        if (m_player->addToSelection(object, 0) == 0)
            break;
        selected = true;
    }
    if (selected)
        return true;
    int width = right - left;
    int height = bottom - top;
    int side = width >= height ? height : width;
    int margin = side < 0x32 ? side : 0x32;
    count = findObjectsNearPoint(width / 2 + left, height / 2 + top, 10, 0x14, margin, 4, 1);
    if (count == 0)
        return false;
    RGE_Static_Object *best = NULL;
    int bestScore = 0;
    PickCandidate *pick = g_pickedObjects;
    for (; count != 0; count--, pick++) {
        if (pick->id < 0)
            continue;
        RGE_Static_Object *object = static_cast<RGE_Static_Object *>(m_world->m_objects[pick->id]);
        if (object == NULL || object->m_state >= 7 || object->m_master->m_selectLevel < 2)
            continue;
        if (m_map->m_mapVisibleFlag == 0 && alwaysSeen(object) == 0
            && m_player->m_visibleMap->get_visible((int)object->m_x, (int)object->m_y) != 0xf)
            continue;
        int score = pickScore(object, pick->pickClass);
        if (object->m_owner == (WorldPlayerBase *)m_player)
            score += 5;
        if (score > bestScore) {
            best = object;
            bestScore = score;
        }
    }
    if (best == NULL)
        return false;
    if (best->m_master->m_masterType == 0x50 && static_cast<TRIBE_Building_Object *>(best)->m_headBuilding != NULL)
        best = static_cast<TRIBE_Building_Object *>(best)->m_headBuilding;
    RGE_Static_Object *selectedObject = m_player->m_selectedObject;
    if (selectedObject != NULL
        && (selectedObject->m_owner != (WorldPlayerBase *)m_player
            || m_player->getLowestSelectLevel() != best->m_master->m_selectLevel))
        m_player->deselectAll();
    if (m_player->addToSelection(best, 0) == 0)
        return false;
    return true;
}

// 0x87cee0
// The objects whose frames the last drawing put in the box (left, top,
// right, bottom) of the panel, from layer `last` (40 at most) down to
// `first`: those of a player (its index; -1 for any) that are alive
// (state 2), of a selection level of at least `minLevel`, each once, into
// g_pickedObjects (class 1, order 1, the frame's place); their count, 60 when
// the table filled, 0 for a box outside the panel or no layers.
// The table indexed by the count (the executable's signed jge on its entry
// pointer is the count test strength-reduced: 0.988); the rest
// is the order of the rectangle's loads and the frame slots.
int RGE_View::findObjectsInBox(int left, int top, int right, int bottom, int first, int last, int player,
                               unsigned char minLevel, int unused)
{
    int count = 0;
    RECT rect;
    SetRect(&rect, m_rect.x, m_rect.y, m_rect.x + m_rect.width, m_rect.y + m_rect.height);
    if (right < rect.left || left > rect.right || bottom < rect.top || top > rect.bottom || first > 0x28 || last < 0)
        return 0;
    int from = first >= 0 ? first : 0;
    top -= rect.top;
    bottom -= rect.top;
    left -= rect.left;
    right -= rect.left;
    for (int layer = last <= 0x28 ? last : 0x28; layer >= from; layer--) {
        DrawRecord *record = m_lastFrameRecords->m_layerFirst[layer];
        if (record == NULL)
            continue;
        do {
            int id;
            RGE_Static_Object *object;
            if (record->m_kind == 0 && (id = record->m_id) >= 0 && left <= record->m_shape.box[2]
                && right >= record->m_shape.box[0] && top <= record->m_shape.box[3]
                && bottom >= record->m_shape.box[1]
                && (object = static_cast<RGE_Static_Object *>(m_world->m_objects[id])) != NULL
                && (player == -1 || object->m_owner->m_index == player) && object->m_state == 2
                && object->m_master->m_selectLevel >= minLevel) {
                for (int i = 0; i < count; i++) {
                    if (g_pickedObjects[i].id == id) {
                        if (g_pickedObjects[i].pickClass > 1)
                            g_pickedObjects[i].pickClass = 1;
                        goto full;
                    }
                }
                g_pickedObjects[count].id = id;
                g_pickedObjects[count].pickClass = 1;
                g_pickedObjects[count].order = 1;
                g_pickedObjects[count].x = (short)record->x;
                g_pickedObjects[count].y = (short)record->y;
                count++;
            full:
                if (count >= 60)
                    return 0x3c;
            }
            record = record->nextInLayer;
        } while (record != NULL);
    }
    return count;
}

// 0x87d110
// The candidates (0x14 bytes each) come from the view's pools of each
// class (+0x334, +0x348 used), kept in a list per class in the order of
// their rows, lowest first; an object met again keeps its better class (a
// lower one, or the same with a lower row), the other going back to its
// class's free list.
// 0.87: the tests, the calls and the lists' stores follow the executable;
// the local tables and counters lie in other frame slots and registers.
// The clamps written as the executable's cmovns/cmovle test them
// and the box tests with the point first (0.87); a switch on the
// pixel (0.860) and the mirrored flag as an int (0.850) do worse, and
// the flag's test inside the call's arguments, with the switch (0.857) or
// without (0.861), worse too.
// Tests in the executable's sense (ifflip/ifflip2): 0.879.
// The table's end tested on the addresses as ints, the
// executable's signed jge (same result: the table lies below 2 GB in both
// builds): 0.882.
int RGE_View::findObjectsNearPoint(int x, int y, int first, int last, int margin, int maxClass, int needId)
{
    struct Candidate {
        int id;                     // +0x0
        short pickClass;            // +0x4
        short order;                // +0x6
        short x;                    // +0x8
        short y;                    // +0xa
        Candidate *next;            // +0xc
        Candidate *previous;        // +0x10
    };
    int foundClass = 0;
    int count = 0;
    if (margin < 0 || last < first)
        return 0;
    RECT rect;
    SetRect(&rect, m_rect.x, m_rect.y, m_rect.x + m_rect.width, m_rect.y + m_rect.height);
    if (x < rect.left || x > rect.right || y < rect.top || y > rect.bottom || first > 0x28 || last < 0)
        return 0;
    Candidate *heads[5];
    Candidate *tails[5];
    Candidate *freeLists[5];
    heads[1] = NULL;
    tails[1] = NULL;
    freeLists[1] = NULL;
    int from = first >= 0 ? first : 0;
    heads[2] = NULL;
    x -= rect.left;
    y -= rect.top;
    int layer = last <= 0x28 ? last : 0x28;
    tails[2] = NULL;
    freeLists[2] = NULL;
    m_pickCandidateCounts[1] = 0;
    m_pickCandidateCounts[2] = 0;
    m_pickCandidateCounts[3] = 0;
    heads[3] = NULL;
    tails[3] = NULL;
    freeLists[3] = NULL;
    m_pickCandidateCounts[4] = 0;
    heads[4] = NULL;
    tails[4] = NULL;
    freeLists[4] = NULL;
    for (; layer >= from; layer--) {
        for (DrawRecord *record = m_lastFrameRecords->m_layerFirst[layer]; record != NULL;
             record = record->nextInLayer) {
            if (record->m_kind != 0 || needId != 0 && record->m_id < 0)
                continue;
            int left = record->m_shape.box[0];
            int right = record->m_shape.box[2];
            int top = record->m_shape.box[1];
            if (x < left - margin || y < top - margin || x > margin + right || y > margin + record->m_shape.box[3])
                continue;
            int pickClass = 4;
            if (x >= left && y >= top && x <= right && y <= record->m_shape.box[3]) {
                pickClass = 3;
                bool mirrored = (record->m_flags & 2) != 0;
                int pixelX = !mirrored ? x - left : right - x;
                int pixel = shape_check_pixel(record->m_data, record->m_frame, pixelX, y - top, mirrored, false);
                if (pixel == 2)
                    pickClass = 2;
                else if (pixel == 3)
                    pickClass = 1;
            }
            if (pickClass > maxClass)
                continue;
            Candidate *found = NULL;
            int id = record->m_id;
            short order = record->m_shape.box[5];
            for (int i = 1; i < 5 && found == NULL; i++) {
                for (Candidate *candidate = heads[i]; candidate != NULL; candidate = candidate->next) {
                    if (candidate->id == id) {
                        foundClass = i;
                        found = candidate;
                        break;
                    }
                }
            }
            if (found != NULL) {
                if (foundClass < pickClass || foundClass == pickClass && order < found->order)
                    continue;
                if (heads[foundClass] == found)
                    heads[foundClass] = found->next;
                if (tails[foundClass] == found)
                    tails[foundClass] = found->previous;
                if (found->next != NULL)
                    found->next->previous = found->previous;
                if (found->previous != NULL)
                    found->previous->next = found->next;
                found->previous = NULL;
                found->next = freeLists[foundClass];
                freeLists[foundClass] = found;
            }
            Candidate *candidate = freeLists[pickClass];
            if (candidate != NULL) {
                freeLists[pickClass] = candidate->next;
            } else {
                int used = m_pickCandidateCounts[pickClass];
                if (used == 0x3c)
                    continue;
                candidate = static_cast<Candidate *>(m_pickCandidates[pickClass]) + used;
                m_pickCandidateCounts[pickClass] = used + 1;
            }
            candidate->order = order;
            candidate->id = id;
            candidate->pickClass = (short)pickClass;
            candidate->x = (short)record->x;
            candidate->y = (short)record->y;
            candidate->next = NULL;
            candidate->previous = NULL;
            Candidate *at = heads[pickClass];
            if (at == NULL) {
                heads[pickClass] = candidate;
                tails[pickClass] = candidate;
                continue;
            }
            for (;;) {
                if (order >= at->order) {
                    candidate->next = at;
                    candidate->previous = at->previous;
                    if (at->previous == NULL)
                        heads[pickClass] = candidate;
                    else
                        at->previous->next = candidate;
                    at->previous = candidate;
                    break;
                }
                if (at->next == NULL) {
                    at->next = candidate;
                    candidate->previous = at;
                    tails[pickClass] = candidate;
                    break;
                }
                at = at->next;
            }
        }
    }
    for (int i = 1; i <= 4; i++) {
        for (Candidate *candidate = heads[i]; candidate != NULL; candidate = candidate->next) {
            PickCandidate *pick = &g_pickedObjects[count];
            count++;
            pick->id = candidate->id;
            pick->pickClass = candidate->pickClass;
            pick->order = candidate->order;
            pick->x = candidate->x;
            pick->y = candidate->y;
            if ((int)(pick + 1) >= (int)(g_pickedObjects + 60))
                return 0x3c;
        }
    }
    return count;
}

// 0x87d5b0
// Within the panel and the layers 0 to 0x28, the frames of objects (kind
// 0 with a number) whose pixel under the point is drawn (3); the last such
// of a layer wins.
// 0.83: frame slots and registers only (the executable keeps the
// arguments in other slots).
// The layer clamps written as the executable's cmovns/cmovle test
// them (0.929).
int RGE_View::objectUnderPoint(DrawRecordList *records, int x, int y, int first, int last, int *id)
{
    *id = 0;
    if (last < first)
        return 0;
    RECT rect;
    SetRect(&rect, m_rect.x, m_rect.y, m_rect.x + m_rect.width, m_rect.y + m_rect.height);
    if (x < rect.left || x > rect.right || y < rect.top || y > rect.bottom || first > 0x28 || last < 0)
        return 0;
    int from = first >= 0 ? first : 0;
    int layer = last <= 0x28 ? last : 0x28;
    for (; layer >= from; layer--) {
        bool found = false;
        for (DrawRecord *record = records->m_layerFirst[layer]; record != NULL; record = record->nextInLayer) {
            if (record->m_kind != 0 || record->m_id == -1)
                continue;
            bool mirrored;
            int pixelX;
            if (record->m_flags & 2) {
                pixelX = record->m_shape.box[2] - x;
                mirrored = true;
            } else {
                pixelX = x - record->m_shape.box[0];
                mirrored = false;
            }
            if (shape_check_pixel(record->m_data, record->m_frame, pixelX, y - record->m_shape.box[1], mirrored,
                                  false) == 3) {
                found = true;
                *id = record->m_id;
            }
        }
        if (found)
            return 1;
    }
    return 0;
}

// 0x87d730
int RGE_View::pickScore(RGE_Static_Object *object, int pickClass)
{
    unsigned char level = object->m_master->m_selectLevel;
    bool underPointer = m_hasPointerObject != 0 && m_pointerObjectId == object->m_id;
    switch (level) {
    case 2:
        if (underPointer)
            return 5;
        if (pickClass == 1 || pickClass == 2)
            return 3;
        if (pickClass == 3)
            return 2;
        return 0;
    case 3:
        if (underPointer)
            return 5;
        if (pickClass == 1)
            return 3;
        return 0;
    case 4:
        if (underPointer)
            return 5;
        if (pickClass == 1 || pickClass == 2)
            return 4;
        return (pickClass == 3) + 2;
    default:
        return 1;
    }
}

// 0x87d7e0
// The help of the view: the help text the last frame found under the
// pointer (+0x39c, its number +0x398 for both the text and the page; none
// with -2); the option is not given.
bool RGE_View::pick_help_info(int x, int y, int *text, int *page, int *option, int *id, char *text2, int size)
{
    if (!is_inside(x, y, true))
        return false;
    int help;
    if (m_pointerHelpId == -2) {
        *text = 0;
        help = -2;
        *page = 0;
    } else {
        *text = m_pointerObjectId;
        *page = m_pointerObjectId;
        help = m_pointerHelpId;
    }
    *id = help;
    if (text2 != NULL)
        *text2 = '\0';
    return true;
}

// 0x87d860
TDrawArea *RGE_View::get_render_area()
{
    if (m_drawsApart && m_ownArea != NULL)
        return m_ownArea;
    return m_renderArea;
}

// 0x87d880
void RGE_View::freeAnimations()
{
    ViewAnimation *block = m_animations;
    while (block != NULL) {
        ViewAnimation *next = block->next;
        free(block);
        block = next;
    }
    m_animations = NULL;
}

// 0x87d8b0
void RGE_View::set_rect(const ui::Rect &rect)
{
    Panel::set_rect(rect);
    updateTileCount();
    makeBuffers();
    m_lastX = -9999.0f;
    m_lastY = -9999.0f;
    if (m_changedSpans[0] != NULL) {
        delete m_changedSpans[0];
        m_changedSpans[0] = NULL;
    }
    if (m_changedSpans[1] != NULL) {
        delete m_changedSpans[1];
        m_changedSpans[1] = NULL;
    }
    if (m_changedSpans[2] != NULL) {
        delete m_changedSpans[2];
        m_changedSpans[2] = NULL;
    }
    m_changedSpans[0] = new SpanList(rect.width, rect.height);
    m_changedSpans[1] = new SpanList(rect.width, rect.height);
    m_changedSpans[2] = new SpanList(rect.width, rect.height);
}

// 0x87da80
void RGE_View::set_player(WorldPlayer *player)
{
    m_player = player;
    m_lastX = -9999.0f;
    m_lastY = -9999.0f;
}

// 0x87dab0
void RGE_View::set_selected_area(int x1, int y1, int x2, int y2)
{
    if (m_map != NULL && g_game->game_mode != 0x15)
        m_map->requestRedraw(g_viewFrame[0], g_viewFrame[1], g_viewFrame[2], g_viewFrame[3], 0);
    g_viewFrame[0] = x1;
    g_viewFrame[1] = y1;
    g_viewFrame[2] = x2;
    g_viewFrame[3] = y2;
    if (m_map != NULL && g_game->game_mode != 0x15)
        m_map->requestRedraw(x1, y1, x2, y2, 0x10);
}

// 0x87db40
void RGE_View::set_world(World *world)
{
    m_world = world;
    if (world != NULL) {
        m_map = world->m_map;
        m_map->setAllTileScreenPositions();
        m_map->createTileCache(this);
        m_tileWidth = m_map->m_tileWidth;
        m_tileHeight = m_map->m_tileHeight;
        m_tileHalfWidth = m_map->m_tileHalfWidth;
        m_tileHalfHeight = m_map->m_tileHalfHeight;
        m_elevHeight = m_map->m_elevHeight;
        updateTileCount();
        return;
    }
    m_map = NULL;
    m_tileWidth = 0;
    m_tileHeight = 0;
    m_tileHalfWidth = 0;
    m_tileHalfHeight = 0;
    m_elevHeight = 0;
    updateTileCount();
}

// 0x87dc00
// A drag begun at the panel's point (x, y): for 3 only on a tile (the
// view's frame of tiles made that tile), for 9 only when slot 57 takes the
// point (the tile kept at +0x32c). The mouse captured, the pointer hidden
// for 1, 2 and 6 to 8; a box selection (2) empties the selection unless
// control or shift is held and the selected object is not busy with its
// group (0x8b5890). 6 and 8 move the player's view to the tile under the
// point at once (1); 0 otherwise.
int RGE_View::beginDrag(int mode, int x, int y, int control, int shift)
{
    PickResult pick;
    if (mode == 3) {
        if (pickAtPoint(0x28, 0, x, y, &pick, NULL) != '3')
            return 0;
        set_selected_area((int)pick.x, (int)pick.y, (int)pick.x, (int)pick.y);
    } else if (mode == 9) {
        pickAtPoint(0x28, 0, x, y, &pick, NULL);
        m_lastBrushTile[0] = (int)pick.x;
        m_lastBrushTile[1] = (int)pick.y;
        if (applyEditorBrush(x, y, x, y, 1) == 0)
            return 0;
    }
    m_dragMode = mode;
    m_dragX = x;
    m_dragY = y;
    capture_mouse();
    if (m_dragMode == 1 || m_dragMode == 2 || m_dragMode == 6 || m_dragMode == 7 || m_dragMode == 8)
        m_dragPointerHider.Hide();
    if (m_dragMode == 2) {
        if ((shift == 0 && control == 0)
            || (m_player->m_selectedObject != NULL && m_player->m_selectedObject->isInFormation() != 0))
            m_player->deselectAll();
    }
    if (m_dragMode == 6 || m_dragMode == 8) {
        if (pickAtPoint(0x28, 0, x, y, &pick, NULL) == '3') {
            m_player->setViewPosition(pick.x + 0.5f, pick.y + 0.5f, 0);
            return 1;
        }
    }
    return 0;
}

// 0x87ddb0
// The player's view place split into the tile and the part of a tile; the
// screen place of the panel's centre less that part, the map's pixel at the
// panel's corner, the view's place in the map's pixels; then the first tile
// drawn (half the panel's tiles and two across, one down, from the view's)
// and the tiles the view may show.
// 0.91: the loads, the float sums and the stores match in order; the
// executable keeps other values in registers and frame slots.
void RGE_View::place_view()
{
    WorldPlayer *player = m_player;
    if (player == NULL || (player->m_viewX == m_lastX && player->m_viewY == m_lastY))
        return;
    m_viewTile.x = (short)player->m_viewX;
    m_viewTile.y = (short)player->m_viewY;
    float partX = player->m_viewX - (float)m_viewTile.x;
    float partY = player->m_viewY - (float)m_viewTile.y;
    m_lastX = player->m_viewX;
    m_lastY = player->m_viewY;
    RECT rect;
    SetRect(&rect, m_rect.x, m_rect.y, m_rect.x + m_rect.width, m_rect.y + m_rect.height);
    int halfWidth = m_tileHalfWidth;
    int halfHeight = m_tileHalfHeight;
    short offsetX = (short)((float)halfWidth * partY + (float)halfWidth * partX);
    short offsetY = (short)((float)halfHeight * partY - (float)halfHeight * partX) + m_tileHalfHeight;
    m_center.x = (short)rect.left + ((short)(m_rect.width / 2) - m_tileHalfWidth - offsetX);
    m_center.y = (short)rect.top + ((short)(m_rect.height / 2) - m_tileHalfHeight - offsetY);
    m_cornerPixelX = (m_viewTile.x + m_viewTile.y) * halfWidth - m_center.x;
    m_cornerPixelY = (m_viewTile.y - m_viewTile.x) * halfHeight - m_center.y;
    g_viewCornerPixelX = m_cornerPixelX;
    g_viewCornerPixelY = m_cornerPixelY;
    short tileX = m_viewTile.x;
    short tileY = m_viewTile.y;
    m_viewPixel.x = (tileX + tileY) * m_tileHalfWidth - offsetX;
    m_viewPixel.y = (tileY - tileX) * m_tileHalfHeight - offsetY;
    short across = m_tileCount.x / 2 + 2;
    m_firstTileScreen.x = m_center.x - m_tileHalfWidth * across * 2;
    short down = m_tileCount.y / 2 + 1;
    m_firstTile.x = tileX - across + down;
    m_firstTile.y = tileY - across - down;
    m_firstTileScreen.y = m_center.y - m_tileHalfHeight * down * 2;
    m_visibleTileBounds.x = tileX - across - down;
    m_visibleTileBounds.width = tileX + across + down;
    m_visibleTileBounds.height = down + m_viewTile.y + across;
    m_visibleTileBounds.y = m_firstTile.y;
}

// 0x87e0b0
// Each flash (+0x3a4, +0x3ac of them, +0x3a8 in use): an object's bits
// (its +0x3a) set and cleared every 0x100 ms until its time is up, then
// cleared; one whose object is gone is forgotten.
void RGE_View::updateFlashes()
{
    unsigned int now = TimeSystem::GetMilliseconds();
    for (int i = 0; i < m_flashCapacity; i++) {
        ObjectFlash *flash = m_flashes + i;
        if (flash->active == 0)
            continue;
        RGE_Static_Object *object;
        if (flash->object < 0 || (object = static_cast<RGE_Static_Object *>(m_world->m_objects[flash->object])) == NULL) {
            flash->active = 0;
            m_flashCount--;
            continue;
        }
        if (now - flash->start > flash->duration) {
            flash->active = 0;
            m_flashCount--;
        } else if (((now - flash->start) & 0x100) == 0) {
            object->m_selectionFlags |= flash->bits;
            continue;
        }
        object->m_selectionFlags &= ~flash->bits;
    }
}

// 0x87e150
// The rows of tiles from the first drawn (m_firstTileScreen, m_firstTile), half a
// tile down each, the row's tiles a tile across each (x and y one more).
// A tile out of the map counts only for the levels that pick tiles; one in
// it is seen as the player sees it (all explored when the map is visible),
// its screen place raised by its elevation (and a step for the slopes 2,
// 6, 8, 10, 14 to 16). At level 10 the terrain drawn of each tile on the
// panel is counted (+0x4d, when the view counts them: +0x170); the picks
// take the best object under the point of the tiles seen (by its master's
// +0x95), then the tile.
// TODO(decomp): the player's list of explored tiles (+0x40) is asked for
// its pairs and they are not used; the rows' step starts at 4 and only
// alternates 3 and 4, so that the steps 1 and 2 (rows growing, then
// shrinking) never come; kept.
// 0.86: the calls, their arguments, the tests and the stores match in
// order; the executable keeps the arguments and the row's values in other
// frame slots and registers.
// `result` declared just above its first use (declup.py:
// 0.864).
int RGE_View::walkTiles(char level, char minSelectLevel, POINT *point, POINT *corner, void **found, float *x, float *y,
                           short *screenX, short *screenY)
{
    char step = 4;
    m_drawLevel = level;
    m_pickMinSelectLevel = minSelectLevel;
    short wantX = 0;
    short wantY = 0;
    RGE_Static_Object *previous = NULL;
    RECT rect;
    SetRect(&rect, m_rect.x, m_rect.y, m_rect.x + m_rect.width, m_rect.y + m_rect.height);
    if (m_drawLevel == 10 && m_countsDrawnTerrains != 0) {
        for (unsigned int i = 0; i < (unsigned int)m_map->mNumValidTerrainTypes; i++)
            m_map->m_terrainTypes[(unsigned char)i].m_drawn = 0;
    }
    TileListEntry *explored;
    int exploredCount;
    m_player->m_exploredTiles.getPairs(&explored, &exploredCount);
    if (m_drawLevel == 0x28 || m_drawLevel == 0x3c || m_drawLevel == 0x29 || m_drawLevel == 0x2a
        || m_drawLevel == 0x2b || m_drawLevel == 0x2c) {
        if (m_drawLevel == 0x3c) {
            wantX = (short)*x;
            wantY = (short)*y;
        }
        *x = 0.0f;
        *y = 0.0f;
        *screenX = 0;
        *screenY = 0;
        if (m_drawLevel == 0x29 || m_drawLevel == 0x2a || m_drawLevel == 0x2b || m_drawLevel == 0x2c)
            previous = static_cast<RGE_Static_Object *>(*found);
        *found = NULL;
    }
    short rowScreenX = m_firstTileScreen.x;
    short rowScreenY = m_firstTileScreen.y;
    short rowX = m_firstTile.x;
    short rowY = m_firstTile.y;
    short firstColumns = m_tileCount.x + 4;
    short columns = firstColumns;
    short rows = (m_tileCount.y + 6) * 2;
    RGE_Static_Object *best = NULL;
    char result = '2';
    for (short row = 0; row < rows; row++) {
        short tileX = rowX;
        short tileY = rowY;
        short tileScreenX = rowScreenX;
        for (short column = 0; column < columns; column++) {
            bool inMap;
            unsigned char seen;
            RGE_Tile *tile;
            unsigned char type;
            unsigned char height;
            if (tileX < 0 || tileX >= m_map->m_width || tileY < 0 || tileY >= m_map->m_height) {
                inMap = false;
                if (m_drawLevel != 0x28 && m_drawLevel != 0x2a)
                    goto next;
                seen = 0;
                goto picked;
            }
            inMap = true;
            if (m_player->m_visibleMap != NULL && m_map->m_mapVisibleFlag == 0) {
                seen = m_player->m_visibleMap->get_visible(tileX, tileY);
            } else {
                seen = m_player->m_visibleMap->get_visible(tileX, tileY);
                if (seen == 0) {
                    seen = 0x80;
                    goto onTile;
                }
            }
            if (seen != 0xf && seen != 0x80) {
                seen = 0;
                goto picked;
            }
            if (seen != 0)
                goto onTile;
        picked:
            if (m_drawLevel != 0x28 && m_drawLevel != 0x3c && m_drawLevel != 0x2a)
                goto next;
            if (inMap)
                goto onTile;
            type = 0;
            tile = NULL;
            height = 0;
            goto placed;
        onTile:
            tile = &m_map->m_tileRows[tileY][tileX];
            type = tile->m_type;
            height = tile->m_height;
            if (type >= 0x13)
                type = 0;
        placed: {
            short tileScreenY = rowScreenY - (short)height * m_elevHeight;
            switch (type) {
            case 2:
            case 6:
            case 8:
            case 10:
            case 14:
            case 15:
            case 16:
                tileScreenY -= m_elevHeight;
            }
            bool outside = !(tileScreenX <= rect.right && tileScreenY <= rect.bottom
                             && m_map->m_tileSizes[type].m_width + tileScreenX > rect.left
                             && m_map->m_tileSizes[type].m_height + tileScreenY > rect.top);
            if (m_drawLevel == 10) {
                if (!outside) {
                    unsigned char terrain = tile->m_terrain;
                    short drawn = m_map->m_terrainTypes[terrain].m_terrainToDraw;
                    unsigned char drawnTerrain = drawn == -1 ? terrain : (unsigned char)drawn;
                    if (m_countsDrawnTerrains != 0 && drawnTerrain < (unsigned int)m_map->mNumValidTerrainTypes)
                        m_map->m_terrainTypes[drawnTerrain].m_drawn++;
                }
                goto next;
            }
            if ((seen == 0xf || seen == 0x80)
                && (m_drawLevel == 0x29 || m_drawLevel == 0x2a || m_drawLevel == 0x2b || m_drawLevel == 0x2c)) {
                char fogged = !(seen == 0xf || seen == 0x80 && m_map->m_fogFlag == 0);
                RGE_Static_Object *object = pickTileObject(tile, tileScreenX, rowScreenY, tileX, tileY, point, corner,
                                                         screenX, screenY, previous, fogged);
                if (object != NULL) {
                    if (m_drawLevel == 0x2c) {
                        result = '4';
                    } else {
                        if (previous != NULL && object == previous && result == '4') {
                            *found = best;
                            return '4';
                        }
                        if (best == NULL || object->m_master->m_selectLevel >= best->m_master->m_selectLevel
                            || best == previous && object != previous) {
                            *x = object->m_x;
                            *y = object->m_y;
                            best = object;
                            result = '4';
                        }
                    }
                }
            }
            if (m_drawLevel == 0x28)
                goto pickTile;
            if (m_drawLevel == 0x2a) {
                if (result == '2')
                    goto pickTile;
                goto next;
            }
            if (m_drawLevel == 0x3c && tileX == wantX && tileY == wantY) {
                *x = (float)tileX;
                *y = (float)tileY;
                *screenX = tileScreenX;
                *screenY = tileScreenY;
                *found = tile;
                return '3';
            }
            goto next;
        pickTile:
            if (isPointOnTile(tile, tileScreenX, tileScreenY, tileX, tileY, point) != 0) {
                if (tile != NULL) {
                    m_map->screenToTilePoint((short)point->x - tileScreenX, (short)point->y - tileScreenY, tile, x, y);
                    *x = (float)tileX + *x;
                    *y = (float)tileY + *y;
                } else {
                    *x = (float)tileX;
                    *y = (float)tileY;
                }
                result = '3';
                *screenX = tileScreenX;
                *screenY = tileScreenY;
                *found = tile;
            }
        }
        next:
            tileScreenX += m_tileWidth;
            tileX++;
            tileY++;
        }
        if (step == 1 && columns == firstColumns)
            step = 2;
        switch (step) {
        case 1:
            columns++;
            rowScreenX -= m_tileHalfWidth;
            rowX--;
            break;
        case 2:
            columns--;
            rowScreenX += m_tileHalfWidth;
            rowY++;
            break;
        case 3:
            step = 4;
            rowScreenX -= m_tileHalfWidth;
            rowX--;
            break;
        case 4:
            step = 3;
            rowScreenX += m_tileHalfWidth;
            rowY++;
            break;
        }
        rowScreenY += m_tileHalfHeight;
    }
    if (m_drawLevel == 10) {
        for (unsigned int i = 0; i < (unsigned int)m_map->mNumValidTerrainTypes; i++)
            m_map->m_terrainTypes[(unsigned char)i].m_frameChanged = 0;
    }
    if ((m_drawLevel == 0x29 || m_drawLevel == 0x2a || m_drawLevel == 0x2b) && result == '4')
        *found = best;
    return (unsigned char)result;
}

// 0x87e9b0
// tools/greedy/ehstates.py --summary: 6 states each, none diverge; 20 executable slots split
// (slotmap.py); the first divergence is a frame slot, not a state: the
// frame's sharing, as noted below.
// In turn:
// - the rows of tiles from the first drawn (m_firstTile), half a tile down
//   each, the tiles of a row one across and one down each, as far as the
//   map goes; a tile on the panel that the player has explored (0x80) or
//   sees (0xf) is drawn (0x87ada0) when it changed since the last frame
//   (its edge shapes against the sight and the exploration, +0xc and
//   +0x12), or in the strips a scroll left; its edges' masks go into the
//   spans of the two layers (+0x1d4, +0x1d8). The objects and particles on
//   every tile are drawn into the records (g_shapeDrawRenderer: the layers
//   to 0x28, to 5 on a tile not explored).
// - the selection's box, the editors' and the scenario's own figures
//   (slots 60 and 58), the timed shapes (+0x3a0), the obstructions' boxes.
// - each record linked into its layer's list; the frames of layers 0 to 5
//   drawn into the terrain buffer through the two layers' spans.
// - in the game with the focus, what the pointer is over: the object
//   (through the main view's slot 67 while the player has a selection, its
//   pick 0x887660, else the frames drawn), the tile; the player's slot 41
//   gives the cursor.
// - each visible child's box, a figure of layer 0x1e.
// - the spans to draw again (+0x1dc): all of the buffer on a first frame
//   (+0x1b0 clear), else the two layers', the scrolled strips, and every
//   record of a row that is not in the last frame's (+0x38c) and the
//   reverse; the terrain buffer copied to the panel's area through them
//   (or the two areas cleared when the view does not draw objects).
// - the records of the layers (from 6 unless all are drawn) drawn into the
//   panel's area and the back area: the frames (hatched with flags 4 and 8;
//   the frames recorded in order masked by those in front), the figures.
// - the records swapped with the last frame's.
// In this build the view's mode (+0x134) is always 1 (the constructor's;
// nothing else sets it): the terrain renderer draws the ground, so the
// tiles' own drawing (0x87ada0), the frames of layers 0 to 5 into the
// terrain buffer, the children's boxes and the copy of the buffer are
// never reached; the two areas are cleared through the spans instead.
// TODO(decomp): the walk's step down is g_viewDrawDepth (the depth of the
// drawing, 1) rather than one; a record matched in the last frame's is
// marked (kind 0xff), which then keeps it from matching the other way;
// kept. The options' m_outline and unk_0x2 are set together, the
// executable's one word store: written as two bytes (lever ck,
// 0.845; a tile's object count tested `> 0`, its `ja`: 0.846).
// The view
// is taken for the main view where it calls the main view's slot 67 and
// pick (0x887660).
// 0.82: the calls, their arguments, the tests and the stores follow the
// executable in order; it keeps the tile walk's values and the masks in
// other frame slots and registers (two attempts; layout only).
// Comparisons written with their operands in the executable's order
// (0.844).
// Tests in the executable's sense (ifflip/ifflip2): 0.852.
// The record's mirror bit shifted unsigned, the executable's shr
// (same value): 0.853. The outline options' high bits chosen as
// bytes (both arms and the flags' test cast to unsigned char; the store is
// a byte, same value): the executable's byte dec/neg/sbb/and/add, 0.860.
int RGE_View::drawFrame(char level, RECT *corner)
{
    RECT rect;
    SetRect(&rect, m_rect.x, m_rect.y, m_rect.x + m_rect.width, m_rect.y + m_rect.height);
    bool drawsObjects = m_terrainDrawMode == 0 || m_terrainDrawMode == 2;
    bool drawsAll = m_terrainDrawMode == 1 || m_terrainDrawMode == 2;
    if (m_flashCount > 0)
        updateFlashes();
    int rowX = m_firstTile.x;
    int rowY = m_firstTile.y;
    int columns = m_tileCount.x;
    int rows = m_tileCount.y * 2;
    if (m_drawsApart)
        rows += 0xc;
    int mapWidth = m_map->m_width;
    int mapHeight = m_map->m_height;
    g_viewDrawDepth++;
    m_drawLevel = level;
    for (unsigned int i = 0; i < (unsigned int)m_map->mNumValidTerrainTypes; i++)
        m_map->m_terrainTypes[(unsigned char)i].m_drawn = 0;
    unsigned int exploredMask = m_player->m_exploredBits;
    unsigned int visibleMask = m_player->m_visibleBits;
    g_viewExploredMask = exploredMask;
    g_viewVisibleMask = visibleMask;
    g_shapeRenderer = m_frameRecords.get();
    m_frameRecords->reset();
    rowY -= 8;
    columns += 0xd;
    rows += 0x18;
    int lastClip = -1;
    for (int row = 0; row < rows;) {
        for (int column = 0, x = rowX; column < columns; column++, x++) {
            int y = rowY + (x - rowX);
            if (y < 0 || x < 0)
                continue;
            if (y >= mapHeight || x >= mapWidth)
                break;
            unsigned int *visibility = &g_unifiedVisMapRows[y][x];
            g_drawnTileVisibility = *visibility;
            g_drawnTileY = y;
            g_drawnTileX = x;
            RGE_Tile *tile = &m_map->m_tileRows[y][x];
            int screenX = tile->m_screenX - m_cornerPixelX;
            int screenY = tile->m_screenY - m_cornerPixelY;
            int right = m_tileWidth + screenX;
            int bottom = m_map->m_tileSizes[tile->m_type].m_height + screenY;
            unsigned char seen;
            if ((*visibility & visibleMask) != 0 && (*visibility & exploredMask) != 0) {
                seen = 0xf;
            } else if ((*visibility & exploredMask) != 0) {
                seen = 0x80;
            } else {
                seen = 0;
                tile->m_lastDrawnSeen = 0;
                goto objects;
            }
            if (screenX > rect.right || screenY > rect.bottom || right <= rect.left || bottom <= rect.top)
                goto objects;
            {
                if (m_countsDrawnTerrains != 0 && tile->m_terrain < (unsigned int)m_map->mNumValidTerrainTypes)
                    m_map->m_terrainTypes[tile->m_terrain].m_drawn++;
                int edge = -1;
                int blend = -1;
                int clip = 0;
                bool alsoColumns = false;
                if (m_previousFrameKept != 0 && tile->m_lastDrawnSeen == seen) {
                    if (seen == 0xf) {
                        edge = edgeShape(x, y, mapWidth, mapHeight, visibleMask, false);
                        if ((unsigned char)tile->m_lastDrawnEdge != edge)
                            goto changed;
                        goto explored;
                    }
                    if (seen == 0x80) {
                    explored:
                        blend = edgeShape(x, y, mapWidth, mapHeight, exploredMask, true);
                        if ((unsigned char)tile->m_lastDrawnBlend != blend)
                            goto changed;
                    }
                    if (!m_scrolledRows && !m_scrolledColumns)
                        goto objects;
                    if (m_scrolledColumns) {
                        alsoColumns = false;
                        if (screenX <= m_scrolledColumnStrip.right && right >= m_scrolledColumnStrip.left
                            && screenY <= m_scrolledColumnStrip.bottom) {
                            alsoColumns = true;
                            if (bottom < m_scrolledColumnStrip.top)
                                alsoColumns = false;
                        }
                    }
                    if (m_scrolledRows && screenX <= m_scrolledRowStrip.right && right >= m_scrolledRowStrip.left
                        && screenY <= m_scrolledRowStrip.bottom && bottom >= m_scrolledRowStrip.top) {
                        clip = 1;
                    } else {
                        if (!alsoColumns)
                            goto objects;
                        alsoColumns = false;
                        clip = 2;
                    }
                }
            changed:
                void **edges = static_cast<void ***>(m_tileEdges)[tile->m_type];
                void **blocks = static_cast<void ***>(m_blockEdges)[tile->m_type];
                if (edge == -1) {
                    if (seen == 0xf)
                        edge = edgeShape(x, y, mapWidth, mapHeight, visibleMask, false);
                    else
                        edge = 0;
                }
                if (blend == -1)
                    blend = edgeShape(x, y, mapWidth, mapHeight, exploredMask, true);
                unsigned char *seenMask = static_cast<unsigned char *>(edges[edge * 2]);
                unsigned char *exploredEdge = static_cast<unsigned char *>(edges[edge * 2 + 1]);
                unsigned char *block = static_cast<unsigned char *>(blocks[blend]);
                int drawFirst;
                int drawSecond;
                if (seen == 0x80) {
                    exploredEdge = static_cast<unsigned char *>(edges[0]);
                    drawFirst = 0;
                    drawSecond = 1;
                } else {
                    drawFirst = seenMask != NULL;
                    drawSecond = exploredEdge != NULL;
                }
                int subtract = blend > 0 && block != NULL;
                if (clip != lastClip) {
                    if (clip == 0) {
                        m_changedSpans[0]->SetBounds(rect.left, rect.top, rect.right, rect.bottom);
                        m_changedSpans[1]->SetBounds(rect.left, rect.top, rect.right, rect.bottom);
                    } else if (clip == 1) {
                        m_changedSpans[0]->SetBounds(m_scrolledRowStrip.left, m_scrolledRowStrip.top, m_scrolledRowStrip.right,
                                                m_scrolledRowStrip.bottom);
                        m_changedSpans[1]->SetBounds(m_scrolledRowStrip.left, m_scrolledRowStrip.top, m_scrolledRowStrip.right,
                                                m_scrolledRowStrip.bottom);
                    } else if (clip == 2) {
                        m_changedSpans[0]->SetBounds(m_scrolledColumnStrip.left, m_scrolledColumnStrip.top,
                                                m_scrolledColumnStrip.right, m_scrolledColumnStrip.bottom);
                        m_changedSpans[1]->SetBounds(m_scrolledColumnStrip.left, m_scrolledColumnStrip.top,
                                                m_scrolledColumnStrip.right, m_scrolledColumnStrip.bottom);
                    }
                    lastClip = clip;
                }
                if (drawFirst)
                    m_changedSpans[0]->AddMask(seenMask, screenX, screenY);
                if (drawSecond)
                    m_changedSpans[1]->AddMask(exploredEdge, screenX, screenY);
                if (subtract) {
                    if (drawFirst)
                        m_changedSpans[0]->SubtractMask(block, screenX, screenY);
                    if (drawSecond)
                        m_changedSpans[1]->SubtractMask(block, screenX, screenY);
                }
                if (alsoColumns) {
                    m_changedSpans[0]->SetBounds(m_scrolledColumnStrip.left, m_scrolledColumnStrip.top,
                                            m_scrolledColumnStrip.right, m_scrolledColumnStrip.bottom);
                    m_changedSpans[1]->SetBounds(m_scrolledColumnStrip.left, m_scrolledColumnStrip.top,
                                            m_scrolledColumnStrip.right, m_scrolledColumnStrip.bottom);
                    lastClip = 2;
                    if (drawFirst)
                        m_changedSpans[0]->AddMask(seenMask, screenX, screenY);
                    if (drawSecond)
                        m_changedSpans[1]->AddMask(exploredEdge, screenX, screenY);
                    if (subtract) {
                        if (drawFirst)
                            m_changedSpans[0]->SubtractMask(block, screenX, screenY);
                        if (drawSecond)
                            m_changedSpans[1]->SubtractMask(block, screenX, screenY);
                    }
                }
                unsigned char terrain = tile->m_terrain;
                short drawn = m_map->m_terrainTypes[terrain].m_terrainToDraw;
                unsigned char drawnTerrain = drawn != -1 ? (unsigned char)drawn : terrain;
                tile->m_redrawFlags &= ~0x40;
                tile->m_lastDrawnEdge = (char)edge;
                tile->m_lastDrawnSeen = seen;
                tile->m_lastDrawnBlend = (char)blend;
                tile->m_seen = seen;
                if (m_terrainDrawMode != 1) {
                    drawTileTerrain(tile, drawnTerrain, screenX, screenY, x, y, seen, drawFirst, drawSecond);
                    g_viewTerrainTilesDrawn++;
                }
            }
        objects:
            if (m_drawsObjects && (tile->m_objectCount > 0 || tile->m_particles != NULL)) {
                g_shapeDrawRenderer = 1;
                m_frameRecords->setLayers(0, seen != 0 ? 0x28 : 5);
                g_shapeDrawFlags = seen != 0xf;
                m_map->drawTileObjects(tile, m_terrainBuffer.get(), screenX,
                                    (short)(tile->m_height * m_tileHalfHeight + (short)screenY), m_frameRecords.get(), seen);
                m_frameRecords->setLayers(0, 0x28);
                if (tile->m_particles != NULL)
                    m_world->m_particleSystem->drawParticles(tile->m_particles, screenX,
                                                     m_tileHalfHeight * tile->m_height + screenY, m_terrainBuffer.get(), seen);
                g_shapeDrawRenderer = 0;
            }
        }
        int step = row;
        row += g_viewDrawDepth;
        if (step & 1)
            rowY++;
        else
            rowX--;
    }
    m_frameRecords->setLayers(0, 0x28);
    g_viewDrawDepth--;
    g_shapeDrawFlags = 0;
    rect.left += corner->left;
    rect.top += corner->top;
    rect.right += corner->left;
    rect.bottom += corner->top;
    g_shapeDrawRenderer = 1;
    if (m_dragMode == 2) {
        m_frameRecords->addFigure(4, 0x14, m_mouseDownPosition.x - corner->left + 1, m_mouseDownPosition.y - corner->top + 1,
                             m_dragX - corner->left + 1, m_dragY - corner->top + 1, 0, 0, 0, 0, 0x27, 0, 0);
        m_frameRecords->addFigure(4, 0x14, m_mouseDownPosition.x - corner->left, m_mouseDownPosition.y - corner->top,
                             m_dragX - corner->left, m_dragY - corner->top, 0, 0, 0, 0, 0x28, 0xff, 0);
    }
    if (g_game->game_mode == 1 || (unsigned int)(g_game->game_mode - 7) <= 1)
        drawBuildingPreview();
    if (g_game->game_mode == 0x15)
        drawWallPreview();
    int finished = 0;
    if (m_animations != NULL) {
        unsigned int now = TimeSystem::GetMilliseconds();
        for (ViewAnimation *animation = m_animations; animation != NULL;
             animation = animation->next) {
            TShape *shape = animation->shape;
            if (shape == NULL)
                continue;
            if (animation->time == 0) {
                animation->time = now;
            } else if (animation->mode == 1 || animation->mode == 2) {
                unsigned int elapsed = now - animation->time;
                if (elapsed >= animation->interval) {
                    do {
                        animation->frame++;
                        if (animation->frame >= shape->m_frameCount) {
                            animation->frame = 0;
                            if (animation->mode == 2)
                                finished = 1;
                        }
                        elapsed -= animation->interval;
                        animation->time += animation->interval;
                    } while (elapsed >= animation->interval);
                }
            }
            g_shapeDrawUnk2 = animation->layer;
            g_shapeDrawUnk3 = -1;
            shape->shape_draw(m_renderArea, animation->x - m_cornerPixelX, animation->y - m_cornerPixelY, animation->frame,
                              animation->colorTable, &g_shapeDrawOptions);
        }
        if (finished)
            freeAnimations();
    }
    for (int kind = 0; kind < 8; kind++) {
        for (int i = 0; i < g_obstructionManager->m_debugLineCounts[kind]; i++) {
            ObstructionDebugLine *box = &g_obstructionManager->m_debugLines[kind][i];
            int left = box->m_x1 - g_viewCornerPixelX;
            int top = box->m_y1 - g_viewCornerPixelY;
            int boxRight = box->m_x2 - g_viewCornerPixelX;
            int boxBottom = box->m_y2 - g_viewCornerPixelY;
            g_shapeRenderer->addFigure(5, (boxBottom + top) >> 1, left, top, boxRight, boxBottom, 0, 0, 0, 0, 0xb,
                                       g_obstructionManager->m_debugLineColors[kind][i], -1);
        }
    }
    g_shapeDrawRenderer = 0;
    rect.left -= corner->left;
    rect.right -= corner->left;
    rect.top -= corner->top;
    rect.bottom -= corner->top;
    for (int row = 0; row < m_frameRecords->m_rowCount; row++) {
        for (DrawRecord *record = m_frameRecords->m_rows[row]; record != NULL; record = record->next) {
            int layer = record->m_layer;
            if (m_frameRecords->m_layerLast[layer] == NULL)
                m_frameRecords->m_layerFirst[layer] = record;
            else
                m_frameRecords->m_layerLast[layer]->nextInLayer = record;
            m_frameRecords->m_layerLast[layer] = record;
        }
    }
    if (drawsObjects) {
        if (lastClip != 0) {
            m_changedSpans[0]->SetBounds(rect.left, rect.top, rect.right, rect.bottom);
            m_changedSpans[1]->SetBounds(rect.left, rect.top, rect.right, rect.bottom);
        }
        g_shapeDrawer.m_colorTable = m_world->m_colorTables[10].pointer->m_shadows;
        // Layers 0 to 5 (intcmpscan; not 0 to 0x14): the
        // executable steps the list's byte offset by 4 to 0x14 (0x87f8c0).
        for (int layer = 0; layer <= 5; layer++) {
            for (DrawRecord *record = m_frameRecords->m_layerFirst[layer]; record != NULL;
                 record = record->nextInLayer) {
                if (record->m_kind != 0)
                    continue;
                SpanList *spans = m_changedSpans[0];
                g_shapeDrawer.setLinesAndSpans(m_terrainBuffer->m_currentLines, spans->m_lineFirst, spans->m_lineLast,
                                          spans->m_left, spans->m_top, spans->m_right, spans->m_bottom);
                g_shapeDrawOptions.m_playerColor = (unsigned char)record->m_playerColor;
                SLPFrame *frame = record->m_frame;
                g_shapeDrawer.drawFrame(record->m_data, record->x, record->y, frame->width, frame->height,
                                          frame->commandTable, frame->outlineTable, record->m_flags & ~1);
                spans = m_changedSpans[1];
                g_shapeDrawer.setLinesAndSpans(m_terrainBuffer->m_currentLines, spans->m_lineFirst, spans->m_lineLast,
                                          spans->m_left, spans->m_top, spans->m_right, spans->m_bottom);
                g_shapeDrawer.drawFrame(record->m_data, record->x, record->y, frame->width, frame->height,
                                          frame->commandTable, frame->outlineTable, record->m_flags | 1);
            }
        }
    }
    int object = 0;
    int cursorIndex = 0;
    int unk = -2;
    ref_ptr<Cursor> cursor;
    if (g_game->prog_mode.pointer->m_mode == 1 && get_focus()) {
        unsigned int start = TimeSystem::GetMilliseconds();
        POINT point;
        if (getPointerPlace(&point, -corner->left, -corner->top)) {
            int tileX;
            int tileY;
            int overTile = tileUnderPoint(point.x, point.y, &tileX, &tileY);
            int found = 0;
            unsigned int pickStart = TimeSystem::GetMilliseconds();
            if (m_player->m_selectionCount > 0) {
                int taskFlag;
                RGE_Static_Object *target =
                    static_cast<RGE_Main_View *>(this)->findSelectionTarget(point.x, point.y, &taskFlag, -1, 0, NULL, NULL, 1);
                if (target != NULL) {
                    object = target->m_id;
                    g_pointerOnTarget = 1;
                    goto foundObject;
                }
                if (g_pointerOnTarget != 0) {
                    g_recentTargetId = m_pointerObjectId;
                    g_recentTargetTime = start;
                    g_recentTargetX = corner->left + point.x;
                    g_recentTargetY = corner->top + point.y;
                    g_pointerOnTarget = 0;
                }
            }
            {
                PickResult pick;
                if (static_cast<RGE_Main_View *>(this)->pickUnderPoint(0x29, 2, point.x, point.y, &pick, NULL, 0) == '4') {
                    object = pick.object->m_id;
                foundObject:
                    found = 1;
                }
            }
            g_game->addTiming(0x11, TimeSystem::GetMilliseconds() - pickStart);
            if (!found)
                found = objectUnderPoint(m_frameRecords.get(), point.x, point.y, 10, 0x28, &object);
            m_player->getPointerCursorAndHelp(found, object, overTile, tileX, tileY, &cursorIndex, &unk);
            cursor = StandardCursors::Get()->GetCursor(cursorIndex);
            m_cursor = cursor;
            g_mousePointer->setCursor(cursor);
            g_mousePointer->refresh();
            m_pointerHelpId = unk;
            m_hasPointerObject = found;
            m_pointerObjectId = found ? object : 0x80000000;
        }
    }
    if (drawsObjects) {
        for (Panel *child = m_children.GetFirst(); child != NULL; child = m_children.GetNext(child)) {
            if (child->m_visible == 0)
                continue;
            RECT box;
            SetRect(&box, child->m_rect.x, child->m_rect.y, child->m_rect.x + child->m_rect.width,
                    child->m_rect.y + child->m_rect.height);
            int left = box.left - corner->left;
            int top = box.top - corner->top;
            int boxRight = box.right - corner->left;
            int boxBottom = box.bottom - corner->top;
            DrawRecord *record = m_frameRecords->addFigure(3, boxBottom, left < 0 ? 0 : left, top < 0 ? 0 : top,
                                                              boxRight, boxBottom, 0, 0, 0, 0, 0x1e, 0, 0);
            if (record != NULL) {
                if (m_frameRecords->m_layerLast[0x1e] == NULL)
                    m_frameRecords->m_layerFirst[0x1e] = record;
                else
                    m_frameRecords->m_layerLast[0x1e]->nextInLayer = record;
                m_frameRecords->m_layerLast[0x1e] = record;
            }
        }
    }
    if (m_previousFrameKept == 0) {
        for (int line = 0; line < m_terrainBuffer->m_height; line++)
            m_changedSpans[2]->AddSpan(0, m_terrainBuffer->m_width - 1, line);
        m_lastFrameRecords->reset();
    } else {
        if (drawsObjects)
            m_changedSpans[2]->Merge(m_changedSpans[0], m_changedSpans[1]);
        if (m_scrolledRows) {
            for (int line = m_scrolledRowStrip.top; line <= m_scrolledRowStrip.bottom; line++)
                m_changedSpans[2]->AddSpan(m_scrolledRowStrip.left, m_scrolledRowStrip.right, line);
        }
        if (m_scrolledColumns) {
            for (int line = m_scrolledColumnStrip.top; line <= m_scrolledColumnStrip.bottom; line++)
                m_changedSpans[2]->AddSpan(m_scrolledColumnStrip.left, m_scrolledColumnStrip.right, line);
        }
        int firstLayer = drawsAll ? 0 : 6;
        for (int row = 0; row < m_frameRecords->m_rowCount; row++) {
            for (DrawRecord *record = m_frameRecords->m_rows[row]; record != NULL; record = record->next) {
                if (record->m_layer < firstLayer)
                    continue;
                DrawRecord *last;
                for (last = m_lastFrameRecords->m_rows[row]; last != NULL; last = last->next) {
                    if (memcmp(&record->m_frame, &last->m_frame, record->m_kind == 0 ? 0x24 : 0x44) == 0)
                        break;
                }
                if (last != NULL) {
                    last->m_kind = 0xff;
                    continue;
                }
                if (record->m_kind == 0)
                    m_changedSpans[2]->AddShape(reinterpret_cast<unsigned char *>(record->m_data), record->m_frame,
                                           record->x, record->y, ((unsigned int)record->m_flags >> 1) & 1);
                else
                    addFigureSpans(record, m_changedSpans[2]);
            }
            for (DrawRecord *record = m_lastFrameRecords->m_rows[row]; record != NULL; record = record->next) {
                if (record->m_layer < firstLayer)
                    continue;
                DrawRecord *now;
                for (now = m_frameRecords->m_rows[row]; now != NULL; now = now->next) {
                    if (memcmp(&record->m_frame, &now->m_frame, record->m_kind == 0 ? 0x24 : 0x44) == 0)
                        break;
                }
                if (now != NULL)
                    continue;
                if (record->m_kind == 0)
                    m_changedSpans[2]->AddShape(reinterpret_cast<unsigned char *>(record->m_data), record->m_frame,
                                           record->x, record->y, ((unsigned int)record->m_flags >> 1) & 1);
                else
                    addFigureSpans(record, m_changedSpans[2]);
            }
        }
    }
    rect.left += corner->left;
    rect.top += corner->top;
    rect.right += corner->left;
    rect.bottom += corner->top;
    if (drawsObjects) {
        ui::Rect source(m_terrainBuffer->m_clipLeft, m_terrainBuffer->m_clipTop, m_terrainBuffer->m_clipRight - m_terrainBuffer->m_clipLeft,
                        m_terrainBuffer->m_clipBottom - m_terrainBuffer->m_clipTop);
        m_terrainBuffer->PtrSpanCopy(m_renderArea, rect.left, rect.top, &source, m_changedSpans[2]->m_lineFirst);
    } else {
        m_deviceBuffers[m_deviceBufferIndex + 2]->Lock("Attribute Clear");
        makeAttributeLineStarts();
        SpanList *spans = m_changedSpans[2];
        g_shapeDrawer.setLinesAndSpans(static_cast<unsigned char **>(m_attributeLineStarts), spans->m_lineFirst, spans->m_lineLast,
                                  spans->m_left, spans->m_top, spans->m_right, spans->m_bottom);
        int last = m_deviceBuffers[m_deviceBufferIndex + 2]->m_width - 1;
        for (int line = 0; line < m_attributeLineCount; line++)
            g_shapeDrawer.fillLine(0, last, line, 0);
        m_deviceBuffers[m_deviceBufferIndex + 2]->Unlock("Attribute Clear");
        m_deviceBuffers[m_deviceBufferIndex]->Lock("Color Clear");
        makeAreaLineStarts();
        spans = m_changedSpans[2];
        g_shapeDrawer.setLinesAndSpans(static_cast<unsigned char **>(m_areaLineStarts), spans->m_lineFirst, spans->m_lineLast,
                                  spans->m_left, spans->m_top, spans->m_right, spans->m_bottom);
        last = m_deviceBuffers[m_deviceBufferIndex]->m_width - 1;
        for (int line = 0; line < m_areaLineCount; line++)
            g_shapeDrawer.fillLine(0, last, line, 0);
        m_deviceBuffers[m_deviceBufferIndex]->Unlock("Color Clear");
    }
    makeAreaLineStarts();
    m_deviceBuffers[m_deviceBufferIndex + 2]->Lock("view::view_function_terrain");
    makeAttributeLineStarts();
    rect.top -= corner->top;
    rect.bottom -= corner->top;
    rect.left -= corner->left;
    rect.right -= corner->left;
    m_renderArea->m_currentSpans = m_changedSpans[2];
    SpanList *spans = m_changedSpans[2];
    g_shapeDrawer.setSpans(spans->m_lineFirst, spans->m_lineLast, spans->m_left, spans->m_top, spans->m_right,
                              spans->m_bottom);
    g_shapeDrawOptions.m_outlineColor = g_paletteRed;
    g_shapeDrawOptions.m_shadowColor = g_paletteGreen;
    g_shapeDrawOptions.m_outline = false;
    g_shapeDrawOptions.unk_0x2 = 0;
    for (int layer = drawsAll ? 0 : 6; layer <= 0x28; layer++) {
        for (DrawRecord *record = m_frameRecords->m_layerFirst[layer]; record != NULL;
             record = record->nextInLayer) {
            if (record->m_kind != 0) {
                g_shapeDrawer.setLines(static_cast<unsigned char **>(m_areaLineStarts));
                drawFigure(record, m_renderArea, false);
                g_shapeDrawer.setLines(static_cast<unsigned char **>(m_attributeLineStarts));
                drawFigure(record, m_deviceBuffers[m_deviceBufferIndex + 2], true);
                continue;
            }
            SLPFrame *frame = record->m_frame;
            int flags = record->m_flags & 2;
            if (record->m_flags & 4) {
                g_shapeDrawOptions.m_hatch[0] = 0xffffff;
                flags |= 1;
                g_shapeDrawOptions.m_hatch[1] = 0xffff00ff;
                g_shapeDrawOptions.m_hatch[2] = 0xffffff;
                g_shapeDrawOptions.m_hatch[3] = 0xffff00ff;
                g_shapeDrawOptions.m_hatchFill[0] = 0;
                g_shapeDrawOptions.m_hatchFill[1] = 0;
                g_shapeDrawOptions.m_hatchFill[2] = 0;
                g_shapeDrawOptions.m_hatchFill[3] = 0;
            }
            if (record->m_flags & 8) {
                flags |= 1;
                unsigned int shade = (record->m_flags >> 4) & 0xff;
                shade = shade << 16 | shade;
                g_shapeDrawOptions.m_hatch[0] = 0xff00ff00;
                g_shapeDrawOptions.m_hatch[1] = 0xff00ff;
                g_shapeDrawOptions.m_hatch[2] = 0xff00ff00;
                g_shapeDrawOptions.m_hatch[3] = 0xff00ff;
                g_shapeDrawOptions.m_hatchFill[0] = shade;
                g_shapeDrawOptions.m_hatchFill[1] = shade << 8;
                g_shapeDrawOptions.m_hatchFill[2] = shade;
                g_shapeDrawOptions.m_hatchFill[3] = shade << 8;
            }
            g_shapeDrawOptions.m_playerColor = (unsigned char)record->m_playerColor;
            // Layers to 5 get 0x40 (not to 0x14; the
            // executable compares the byte offset with 0x14, 0x8802d9).
            g_shapeDrawOptions.unk_0x28 =
                (layer <= 5 ? (unsigned char)0x40
                               : (unsigned char)((unsigned char)(record->m_flags & 0xd) == 1 ? 0xc0 : 0x80))
                | (frame->properties >> 16 & 0xf);
            g_shapeDrawer.setLines(static_cast<unsigned char **>(m_areaLineStarts));
            g_shapeDrawer.drawFrame(record->m_data, record->x, record->y, frame->width, frame->height,
                                      frame->commandTable, frame->outlineTable, flags);
            g_shapeDrawer.setLines(static_cast<unsigned char **>(m_attributeLineStarts));
            g_shapeDrawer.drawFrame(record->m_data, record->x, record->y, frame->width, frame->height,
                                      frame->commandTable, frame->outlineTable, record->m_flags & 2 | 0x100);
            if (record->m_shape.shape == NULL)
                continue;
            int frameBottom = frame->hotspotY + record->y;
            int recordLayer = record->m_layer;
            int left = record->m_shape.box[0] + 4;
            int boxRight = record->m_shape.box[2] - 4;
            int top = record->m_shape.box[1] + 4;
            int boxBottom = record->m_shape.box[3] - 4;
            for (int i = 0; i < m_frameRecords->m_orderedCount; i++) {
                g_shapeDrawer.setMaskSpans(record->m_shape.shape->GetDrawSpans(record->m_shape.frameIndex), record->x,
                                          record->y);
                DrawRecord *other = m_frameRecords->m_ordered[i];
                if (other == NULL)
                    continue;
                int otherFlags = other->m_flags & 2;
                SLPFrame *otherFrame = other->m_frame;
                if (otherFrame->hotspotY + other->y > frameBottom || other->m_layer > recordLayer
                    || other->m_shape.box[3] <= top || other->m_shape.box[1] >= boxBottom
                    || other->m_shape.box[2] <= left || boxRight <= other->m_shape.box[0])
                    continue;
                g_shapeDrawOptions.m_outlineColor = (unsigned char)other->m_shape.outlineColor;
                g_shapeDrawOptions.m_shadowColor = (unsigned char)other->m_shape.outlineColor;
                // As above (0x88049c): layers to 5.
                g_shapeDrawOptions.unk_0x28 =
                    (layer <= 5 ? (unsigned char)0x40
                                   : (unsigned char)((unsigned char)(record->m_flags & 0xd) == 1 ? 0xc0 : 0x80))
                    | (otherFrame->properties >> 16 & 0xf);
                g_shapeDrawer.setLines(static_cast<unsigned char **>(m_areaLineStarts));
                g_shapeDrawer.drawCoveredOutline(other->m_data, other->x, other->y, otherFrame->width,
                                                otherFrame->height, otherFrame->commandTable,
                                                otherFrame->outlineTable, otherFlags);
                g_shapeDrawer.setLines(static_cast<unsigned char **>(m_attributeLineStarts));
                g_shapeDrawer.drawCoveredOutline(other->m_data, other->x, other->y, otherFrame->width,
                                                otherFrame->height, otherFrame->commandTable,
                                                otherFrame->outlineTable, otherFlags | 0x100);
            }
        }
    }
    spans = m_changedSpans[2];
    g_shapeDrawer.setLinesAndSpans(static_cast<unsigned char **>(m_areaLineStarts), spans->m_lineFirst, spans->m_lineLast,
                              spans->m_left, spans->m_top, spans->m_right, spans->m_bottom);
    g_shapeDrawOptions.m_hatch[0] = 0xff00ff;
    g_shapeDrawOptions.m_hatch[1] = 0xff00ff00;
    g_shapeDrawOptions.m_hatch[2] = 0xff00ff;
    g_shapeDrawOptions.m_hatch[3] = 0xff00ff00;
    g_shapeDrawOptions.m_hatchFill[0] = 0;
    g_shapeDrawOptions.m_hatchFill[1] = 0;
    g_shapeDrawOptions.m_hatchFill[2] = 0;
    g_shapeDrawOptions.m_hatchFill[3] = 0;
    g_shapeDrawOptions.m_outline = true;
    g_shapeDrawOptions.unk_0x2 = 1;
    m_deviceBuffers[m_deviceBufferIndex + 2]->Unlock("view::view_function_terrain");
    m_renderArea->m_currentSpans = m_renderArea->m_spans;
    m_lastFrameRecords.swap(m_frameRecords);
    return 0;
}
