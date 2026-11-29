// view.h: the view of a world (RGE_View, by RTTI): a panel that draws the
// map, the objects on it and the player's selection into its own drawing
// area, from a world and the player it shows it to. RGE_Main_View
// (vw_main.h) is the game's main view, TRIBE_Main_View (tvw_main.h) the
// game's own.
//
// Original path: view.cpp is provisional. The old engine's files sit
// directly in the source tree; the code runs from 0x873a20 (the constructor)
// to about 0x87ddb0, in front of the next class's. Every name but the
// class's and Panel's slots' is ours, after the old Age of Empires' RGE_View
// where its use is plain (set_world, set_player).
//
// Partly reconstructed: the constructor and destructor, the world and the
// player, the frame of a view, the views' shared tables, the tiles' edges,
// the drawing (slot 15, draw_view and the level-10 drawing 0x87e9b0) with
// the records of what is drawn (DrawRecordList), the view's place (slot 59),
// slot 61, the scrolls of the records and of the terrain buffer, the walk of
// the tiles at a level (0x87e150) and the small functions they call. The
// view's other own slots (54 to 58, 60) are not. The view's terrain
// renderer is terrainrenderer.h's.

#pragma once

#include <stddef.h>

#include <memory>
#include <vector>

#include "engine/render/pointerhider.h"
#include "engine/result.h"
#include "engine/reflect/pending.h"
#include "engine/ui/panel.h"
#include "terrainrenderer.h"

class TDrawArea;
class SpanList;
class World;
class WorldPlayer;
class RGE_Map;
struct RGE_Tile;
class TShape;
struct SLPFrame;
struct SLPHeader;

// A record of what a view draws (0x50 bytes; class name not known): one of
// the lists of a row of the screen (+0x0), and of a layer (+0x4). Kind 0 is
// a frame of a shape (0x874690), the others figures drawn as lines
// (0x874920, 0x874a10, 0x8752d0).
struct DrawRecord {
    DrawRecord *next;       // +0x0, in its row
    DrawRecord *nextInLayer; // +0x4
    int m_id;                       // +0x8, the object's number, -1 for none
    SLPFrame *m_frame;              // +0xc, kind 0
    int m_layer;                    // +0x10
    // Kind 0: the place of the frame drawn.
    int x;                          // +0x14
    int y;                          // +0x18
    // The drawing's flags: 2 mirrored, 4 and 8 a hatching (the shade in
    // bits 4 to 11); of a figure, its colour.
    int m_flags;                    // +0x1c
    SLPHeader *m_data;              // +0x20, kind 0: the shape's file
    unsigned char *m_colorTable;    // +0x24, kind 0
    int m_playerColor;              // +0x28, kind 0
    unsigned char m_kind;           // +0x2c
    // Kinds 7 and 8: the number of points less one (the lines drawn).
    unsigned char m_pointCount;     // +0x2d
    short unk_0x2e;                 // +0x2e
    // The other kinds: places kept as shorts. Kinds 3 to 5 (and the first
    // of the others): two points (x, y); kind 2 adds the x of two more, 1
    // their y, 6 four more points; kinds 7 and 8: eight x and eight y.
    // Kind 0: the frame's box (left, top, right, bottom; m_points[0] to
    // [3]) and its hot spot ([4], [5]), then m_shape (+0x3c to +0x4c).
    union {
        short m_points[16];         // +0x30
        struct {
            short box[6];           // +0x30
            int unk_0x3c;           // +0x3c
            TShape *shape;          // +0x40
            int frameIndex;         // +0x44
            int outlineColor;       // +0x48, the outline colour (g_occludedOutlineColor)
            int unk_0x4c;           // +0x4c
        } m_shape;
    };
};

// What a view draws, kept by row of the screen and by layer (0x7c bytes;
// class not known): the records come from blocks of its own (a pool laid
// out as SpanPool, spanlist.h: +0x0 to +0x2c). The view owns two (+0x38c,
// +0x390): the one being filled while it draws (0x87e9b0, and the shapes
// drawn meanwhile: g_shapeRenderer, engine/render/shape.h) and the last
// frame's, which it compares; they swap at the end of each drawing.
class DrawRecordList {
public:
    // 0x873910: a first block of `count` records of `recordSize` bytes
    // (each later block has `growBy`), the rows from `firstRow` to
    // `lastRow`, the layers from 0 to `layers` (40 at most).
    DrawRecordList(int count, int growBy, int recordSize, int firstRow, int lastRow, int layers);
    // 0x874260: frees the blocks.
    ~DrawRecordList();
    // 0x874690: a frame of a shape drawn into the records instead (shape.h's
    // drawing while g_shapeDrawRenderer is set): in row `row`, at (x, y),
    // when its layer is among those kept and it lies in the bounds.
    void addFrame(SLPHeader *data, SLPFrame *frame, int row, int x, int y, int flags,
                  unsigned char *colorTable, int playerColor, int layer, int id, TShape *shape, int frameIndex);
    // 0x874920: a figure of `kind` with up to eight places, in row `row`;
    // null when the layer or the row is not kept.
    DrawRecord *addFigure(char kind, int row, int p0, int p1, int p2, int p3, int p4, int p5, int p6,
                                  int p7, int layer, int flags, int id);
    // 0x8756e0: a record from the pool: a free one, or the next of the
    // blocks; a new block first when none is left.
    DrawRecord *newRecord();
    // 0x876750: a block of `count` more records.
    void growRecords(int count);
    // 0x8785f0: the view scrolled by (dx, dy) pixels: the rows of lists
    // (+0x58, +0x68 of them) move by dy, and each record's places by the
    // scroll.
    void scroll(int dx, int dy);
    // 0x877fb0: the first record of an object's number and a kind in the
    // layers from `firstLayer` to `lastLayer` (either order, kept within
    // those it has); null for none.
    DrawRecord *findRecord(int id, int firstLayer, int lastLayer, unsigned int kind);
    // 0x878540: every row and layer emptied, the pool's records all free.
    void reset();
    // 0x8785d0: the pool's counters (+0x2c to +0x38) cleared.
    void resetCounters();
    // 0x878990: the layers kept, from `first` to `last` (in order, within
    // those it has).
    void setLayers(int first, int last);
    // 0x8789d0: the bounds of the frames kept, unless left lies right of
    // right or top below bottom.
    void setBounds(int left, int top, int right, int bottom);

    DrawRecord **m_blocks;  // +0x0, m_blockCount blocks
    int *m_blockSizes;              // +0x4
    int m_blockCount;               // +0x8
    int m_blockCapacity;            // +0xc
    DrawRecord *m_free;     // +0x10, linked by next
    int m_block;                    // +0x14, the block handed out from, -1 when all are
    int m_index;                    // +0x18, the next record of it
    int m_total;                    // +0x1c
    int m_available;                // +0x20
    int m_growBy;                   // +0x24
    int m_recordSize;               // +0x28, 0x50
    int unk_0x2c;                   // +0x2c
    int unk_0x30;                   // +0x30
    int m_grown;                    // +0x34, blocks added
    int m_resets;                   // +0x38, the times reset
    // The bounds of the frames kept.
    int m_left;                     // +0x3c
    int m_right;                    // +0x40
    int m_top;                      // +0x44
    int m_bottom;                   // +0x48
    int m_layerCount;               // +0x4c, the last layer
    int m_firstLayer;               // +0x50
    int m_lastLayer;                // +0x54
    DrawRecord **m_rows;    // +0x58, the records of each row
    // The records of each layer (m_layerCount + 1 of them), linked by
    // nextInLayer: the first and the last.
    DrawRecord **m_layerFirst; // +0x5c
    DrawRecord **m_layerLast;  // +0x60
    int m_rowOffset;                // +0x64, added to a row asked for
    int m_rowCount;                 // +0x68
    // The frames recorded while g_drawsOccludedOutline is set, in order.
    DrawRecord **m_ordered; // +0x6c
    int m_orderedCapacity;          // +0x70
    int m_orderedCount;             // +0x74
    // +0x78: the box of the sprite being drawn (its +0x36), none when they
    // are all 0 (RGE_Sprite::drawFrame sets it; the next frame takes it).
    short *m_pendingBox;
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(DrawRecord, m_playerColor) == 0x28, "");
static_assert(offsetof(DrawRecord, m_kind) == 0x2c, "");
static_assert(offsetof(DrawRecord, m_points) == 0x30, "");
static_assert(sizeof(DrawRecord) == 0x50, "");
static_assert(offsetof(DrawRecordList, m_resets) == 0x38, "");
static_assert(offsetof(DrawRecordList, m_rows) == 0x58, "");
static_assert(offsetof(DrawRecordList, m_rowCount) == 0x68, "");
static_assert(offsetof(DrawRecordList, m_pendingBox) == 0x78, "");
static_assert(sizeof(DrawRecordList) == 0x7c, "");
#endif

// An object flashed for a time (0x14 bytes; class not known): the view's
// +0x3a4 holds +0x3ac of them (0x8794b0 adds one, 0x87e0b0 runs them).
struct ObjectFlash {
    int active;                     // +0x0
    int object;                     // +0x4, its number
    unsigned int start;             // +0x8, the time it started
    unsigned int duration;          // +0xc
    int bits;                       // +0x10, of the object's +0x3a (its low byte); 0x8794b0 compares the whole word
};

// A shape played at a place of the map (0x28 bytes; class not known): the
// view's list at +0x3a0, drawn by 0x87e9b0 (mode 1 loops, mode 2 plays
// once, then the list is freed: 0x87d880).
struct ViewAnimation {
    ViewAnimation *next;      // +0x0
    TShape *shape;                  // +0x4
    int frame;                      // +0x8
    int x;                          // +0xc, in the map's pixels
    int y;                          // +0x10
    int layer;                      // +0x14
    int mode;                       // +0x18
    unsigned int time;              // +0x1c, of the last frame, 0 before the first
    unsigned int interval;          // +0x20
    unsigned char *colorTable;      // +0x24
};

// Two numbers kept as one word (class not known).
struct ShortPoint {
    short x;
    short y;
};

// The views' shared tables, read by 0x876a50 and freed by 0x875130; each
// block is made with new[] (the scalar delete frees it).
// VIEW_ICM.DAT: ten blocks of 0x8000 bytes (0xddfbb0).
extern unsigned char *g_viewIcmTables[10];
// STEMPLET.DAT: the 17 shapes of a tile (0xddfbd8), each a ShapeData and
// its tables (engine/render/shape.h), null for none.
extern unsigned char *g_tileShapeTemplates[17];
// The first of them made a shape (0xddfc1c).
extern TShape *g_flatTileShape;
// The frame of the map's tiles the views show (0xab4cb0, -1 for none).
extern int g_viewFrame[4];
// What slot 61 found near a point (0xc bytes; class not known): the
// table at 0xde0430, 60 of them.
struct PickCandidate {
    int id;                         // +0x0, the object's number
    short pickClass;                // +0x4, 1 to 4
    short order;                    // +0x6, the frame's hot spot's row
    short x;                        // +0x8, the frame's place
    short y;                        // +0xa
};
extern PickCandidate g_pickedObjects[60];
// The viewed player's explored bits while a view draws (0xde035c; its
// visible ones: g_viewVisibleMask, game/world/worldplayerbase.h).
extern unsigned int g_viewExploredMask;
// Where (the window's place) and when the pointer left the selection's
// target (0xde1030 to 0xde1038; the object's id: g_recentTargetId).
extern unsigned int g_recentTargetTime;
extern int g_recentTargetX;
extern int g_recentTargetY;

class RGE_View : public Panel {
public:
    // 0x873a20: a view in `parent`, at `rect`; `unk` is kept at +0x170.
    // It loads the view's shared resources and the six palettes of the
    // cliffs and the players.
    RGE_View(Panel *parent, const ui::Rect &rect, bool unk);
    // 0x874350; slot 0 (0x874660).
    ~RGE_View() override;

    void set_rect(const ui::Rect &rect) override;                           // slot 1, 0x87d8b0
    // The view's own drawing area while it draws apart, else the panel's.
    TDrawArea *get_render_area() override;                                  // slot 8, 0x87d860
    bool pick_help_info(int x, int y, int *text, int *page, int *option, int *id, char *text2, int size) override; // slot 12, 0x87d7e0
    void draw() override;                                                   // slot 15, 0x879700

    // The view's own slots: not reconstructed yet (their meaning is not
    // known; the argument counts are the executable's).
    // Slot 52 (0x431a20, a `return 0` the linker shares; out of line, as
    // TRIBE_Main_View's override jumps to it): whether an object counts as
    // seen whatever the player sees (none here).
    virtual int alwaysSeen(class RGE_Static_Object *object);
    // Slot 53, 0x87d730: how well an object found by slot 61 with a class
    // (1 to 4) suits a pick, by its master's selection level; 5 for the
    // object under the pointer at the last frame (+0x394, +0x398), 0 for
    // none.
    virtual int pickScore(class RGE_Static_Object *object, int pickClass);
    // Slot 54, 0x87dc00 (a drag begun), 55 (0x87c230, it moved), 56
    // (0x87bac0, it ended): m_dragMode.
    virtual int beginDrag(int mode, int x, int y, int control, int shift);
    virtual int dragTo(int x, int y);                                       // slot 55, 0x87c230
    virtual void endDrag();                                                // slot 56, 0x87bac0
    // Slot 57, 0x879540: the scenario editor's drag from one point of the
    // panel to another (terrain, elevation, cliffs or the map's copy along
    // the line from the last tile); 0 without a tile under the second.
    virtual int applyEditorBrush(int x1, int y1, int x2, int y2, int apply);
    virtual void drawWallPreview() {}                                              // slot 58, 0x44a090 (folded)
    // Slot 59, 0x87ddb0: the view placed where its player looks (the
    // player's view place, +0x110): the tile, the screen places and the
    // tiles to draw, when the place moved since the last frame.
    virtual void place_view();
    // Slot 60 (0x879f70): the building being placed drawn under the
    // pointer (a gate first turned to the walls around it).
    virtual void drawBuildingPreview();
    // Slot 61, 0x87d110: the objects whose frames the last frame drew
    // near the panel's point (x, y) (within `margin`, by layers from
    // `last` down to `first`), each once, best first: on a drawn pixel
    // (class 1), its outline or shadow (2), its box (3), near it (4), to
    // `maxClass`; with a number only when `needId` is set; into the table
    // g_pickedObjects (60 at most); their count.
    virtual int findObjectsNearPoint(int x, int y, int first, int last, int margin, int maxClass, int needId);

    // 0x87db40: the world it shows (null for none), and its map's sizes of
    // a tile.
    void set_world(World *world);
    // 0x87da80: the player it shows the world to; forgets the last place
    // the pointer was over.
    void set_player(WorldPlayer *player);
    // 0x87dab0: the frame of the map's tiles it shows (four numbers), kept
    // for every view (0xab4cb0); the map is told of the old and the new
    // one.
    void set_selected_area(int x1, int y1, int x2, int y2);
    // 0x87bbe0: its size in tiles (+0x17c), into either pointer not null.
    void get_tile_count(short *width, short *height);
    // 0x87bc10: the frame of the map's tiles the views show (0xab4cb0),
    // within the map, its corners in order when `ordered`; 0 when there is
    // none.
    int get_selected_area(int *x1, int *y1, int *x2, int *y2, int ordered);
    // 0x878970: whether it draws into a drawing area of its own (+0x35c).
    void setDrawsApart(bool own);
    // 0x8794b0: an object (its number) flashed for a time (ms) with bits
    // of its +0x3a, in the last free entry of +0x3a4 (none when all are in
    // use); a kind other than 0 first ends the flashes of those bits (their
    // start moved back by their time).
    void flashObject(int object, int duration, int bits, int kind);
    // 0x8793c0: deletes its four drawing areas (+0x140 to +0x14c).
    void deleteDeviceBuffers();
    // 0x87d880: frees its list of blocks (+0x3a0).
    void freeAnimations();

    // What the constructor and the destructor call.
    // 0x875080: its own drawing area ("Full Map Buffer", the parent's size).
    void makeOwnArea();
    // 0x875130: frees the views' shared tables (a method that does not use
    // the view: the destructor passes it).
    void freeSharedTables();
    // 0x878df0: the panel's size in tiles and the map's centre (the world
    // was set).
    void updateTileCount();
    // 0x878ec0: the view's buffers for the panel's size, when it has one
    // and draws through the device (+0x130 is 2): the terrain buffer
    // (+0x368), the two records of what is drawn (+0x38c, +0x390), the
    // device's colour and attribute buffers (+0x140 to +0x14c), the
    // terrain renderer's rectangle.
    void makeBuffers();
    // 0x877980: reads the tiles' edges.
    Result loadTileEdges();
    // 0x876a50: reads the views' shared tables.
    static void loadSharedTables();
    // 0x8767b0: the blending masks of each combination of a tile's
    // neighbours (0xddfba8, 0xddfbac); 0x876a50 calls it last.
    static void makeBlendMasks();
    // 0x879470: empties the shared table of records at 0xde1040 (its count
    // at 0xddfc64); the treaty timer's destructor calls it.
    static void clearSharedRecords();
    // 0x87ab80: a rectangle added to that table, 18 at most (the treaty's
    // town areas, game/world.cpp).
    static void addSharedRecord(const struct Bounds *area);

    // What draw calls.
    // 0x878810: the terrain buffer (+0x368) scrolled by (dx, dy): its float
    // offsets move, the row it wraps copied ("view::ScrollTerrainBuffer").
    void ScrollTerrainBuffer(int dx, int dy);
    // 0x87aa30: in the editors' modes, the frame of tiles under the pointer
    // (the brush's size) shown.
    void updateBrushArea();
    // 0x87b900: draws the view into an area (the panel's for null) at a
    // level of detail ("view::draw_view"); into the terrain buffer, with the
    // view's place moved by the panel's corner meanwhile.
    void draw_view(char level, TDrawArea *area);
    // 0x87e9b0: the whole drawing at a level (10) with the panel's corner
    // (the left and top of *corner, the terrain buffer's offset; draw_view
    // passes the panel's rectangle): the tiles seen and their
    // terrain, the records of what lies on them, the pointer's object and
    // cursor, then the records drawn where they changed since the last
    // frame; returns 0.
    int drawFrame(char level, RECT *corner);

    // What it calls.
    // 0x874a10: the spans a figure covers added to `spans` (the view is not
    // used).
    void addFigureSpans(DrawRecord *record, SpanList *spans);
    // 0x8752d0: a figure drawn into an area through the drawer's spans
    // (g_shapeDrawer), in its colour or, `erase` set, in 0x80.
    void drawFigure(DrawRecord *record, TDrawArea *area, bool erase);
    // 0x8766b0: the pointer's place in the window moved by (dx, dy), and
    // whether it lies on the panel.
    int getPointerPlace(POINT *point, int dx, int dy);
    // 0x8781b0: whether an object's number was drawn in the last frame (a
    // frame of its in the layers 6 to 40), not hatched unless `hatched`.
    bool isDrawn(int id, bool hatched);
    // 0x8781f0: the tile under the panel's point (x, y), -1 for none;
    // whether there is one.
    int tileUnderPoint(int x, int y, int *tileX, int *tileY);
    // 0x878bb0, 0x878ce0: the first pixel of each of the panel's lines in
    // the back area (+0x148 + 4 * +0x150; kept at +0x37c, +0x380 of them)
    // and in the panel's area (+0x370, +0x374 of them), made again when the
    // area or its lines changed.
    void makeAttributeLineStarts();
    void makeAreaLineStarts();
    // 0x87ada0: a tile's terrain drawn (nothing unless seen), with the
    // terrain it is drawn as: a level tile a neighbour of a higher draw
    // level borders (+0xf bit 0) gets, into its cached shape (the map's
    // 0x8357d0; a slope's the shared one), each such neighbouring terrain
    // blended over it in order of level, through the masks of the sides it
    // lies on (0x874d40 when a blend's cell is there, else 0x878030); a
    // slope without a cached shape gets its corners' shapes (one of twelve
    // makers by the slope, the list made unique) and a pattern mask
    // (0x878a00); then the grid's marks (the editor's, every g_editorGridSpacing
    // tiles) and the shape drawn (0x87abb0). 1 when it was drawn. Counts the
    // tiles the viewed player does not see (g_viewNotVisibleTiles) and does not know
    // (g_viewNotFogTiles).
    int drawTileTerrain(RGE_Tile *tile, unsigned char terrain, int x, int y, int tileX, int tileY, char seen,
                     int drawFirst, int drawSecond);
    // What 0x87ada0 calls: a terrain blended over a tile's shape, with
    // blend cells (0x874d40) and without (0x878030); a slope's corner masks
    // by its eight neighbours' slopes (twelve makers, 0x875740 to 0x876550,
    // by the slope they are for: the list of masks and its count); the
    // slope's shape made through the pattern and the masks (0x878a00); the
    // tile's shape put on the view (0x87abb0).
    bool blendWithCells(TShape *shape, int frame, TShape *baseShape, int baseFrame, TShape *overlayShape,
                        int overlayFrame, unsigned int borders, int blend, char parity);
    bool blendWithBits(TShape *shape, int frame, TShape *baseShape, int baseFrame, TShape *overlayShape,
                       int overlayFrame, unsigned int borders, int blend, int parity);
    void masksOfSlope13(int *slopes, unsigned char **masks, int *count);
    void masksOfSlope14(int *slopes, unsigned char **masks, int *count);
    void masksOfSlope15(int *slopes, unsigned char **masks, int *count);
    void masksOfSlope16(int *slopes, unsigned char **masks, int *count);
    void masksOfSlope1(int *slopes, unsigned char **masks, int *count);
    void masksOfSlope2(int *slopes, unsigned char **masks, int *count);
    void masksOfSlope3(int *slopes, unsigned char **masks, int *count);
    void masksOfSlope4(int *slopes, unsigned char **masks, int *count);
    void masksOfSlope5(int *slopes, unsigned char **masks, int *count);
    void masksOfSlope6(int *slopes, unsigned char **masks, int *count);
    void masksOfSlope7(int *slopes, unsigned char **masks, int *count);
    void masksOfSlope8(int *slopes, unsigned char **masks, int *count);
    bool makeSlopeShape(RGE_Tile *tile, unsigned char *pixels, unsigned char *pattern, unsigned char **masks,
                        int count);
    void drawTileShape(int x, int y, TShape *shape, int frame, char seen, unsigned char flags, int drawFirst,
                       int drawSecond);
    // 0x87bd30: a tile's shape and box in the map's pixels; 1 when it is
    // in the map.
    int getTileShapeBox(int tileX, int tileY, int *shape, int *left, int *top, int *right, int *bottom);
    // 0x87c080: the frame of a terrain's shape for a tile's slope at a
    // place of the map, -1 for none.
    short getTerrainFrame(unsigned char terrain, unsigned char type, short x, short y);
    // 0x87c140: where a tile of the map is on the view (its screen place
    // less the view's corner, +0x174, +0x178, with its slope's drop); raised
    // by half an elevation for a slope, and an elevation for the slopes 3,
    // 5, 6 and 11, when `elevated`. False (and 0, 0) for a tile off the map.
    int tile_screen_position(short x, short y, int *screenX, int *screenY, int elevated);
    // 0x87be80: the shape of the edge of a tile seen by `mask` among its
    // eight neighbours (m_edgeShapes); out of the map, `outsideSeen` says
    // whether a missing neighbour counts as seen.
    int edgeShape(int x, int y, int width, int height, unsigned int mask, bool outsideSeen);
    // 0x87cbd0: the walk's pick at a level (0x87e150 through the main
    // view's pick, 0x887660).
    char pickAtPoint(char level, unsigned char selectLevel, int x, int y, struct PickResult *found,
                      void *previous);
    // 0x87cc60: the objects in the box (left, top, right, bottom) of the
    // panel selected (the player's own first, by 0x87cee0), else the best
    // one near its centre; whether any was.
    bool selectBox(int minLevel, int left, int top, int right, int bottom);
    // 0x87cee0: the objects the last drawing put in a box of the panel,
    // into g_pickedObjects; their count.
    int findObjectsInBox(int left, int top, int right, int bottom, int first, int last, int player,
                         unsigned char minLevel, int unused);
    // 0x87d5b0: the object whose frame is drawn under (x, y), in the layers
    // from `first` to `last` (the last one first), kept in *id; whether
    // there was one.
    int objectUnderPoint(DrawRecordList *records, int x, int y, int first, int last, int *id);
    // 0x87e0b0: the flashing objects (+0x3a4) turned on and off, those whose
    // time is up or that are gone forgotten.
    void updateFlashes();
    // 0x87e150: the tiles the view shows walked at a level: 10 counts the
    // terrains drawn; 0x28 to 0x2c and 0x3c pick what lies under a point
    // (0x29 to 0x2c an object, 0x28 and 0x2a a tile, 0x3c the tile at the
    // place *x, *y; 0x2c selects what lies in the box from `point` to
    // `corner`): its place in tiles, its screen place and itself. The
    // result: '2' nothing, '3' a tile, '4' an object.
    int walkTiles(char level, char minSelectLevel, POINT *point, POINT *corner, void **found, float *x, float *y,
                     short *screenX, short *screenY);
    // What it calls: the object of a tile under the point (0x87c910),
    // better than `previous` unless it is `previous` (level 0x2c: those in
    // the box of `point` and `corner` selected); whether the
    // point is on the tile (0x87cad0).
    class RGE_Static_Object *pickTileObject(struct RGE_Tile *tile, short screenX, short screenY, short x, short y,
                                          POINT *point, POINT *corner, short *outScreenX, short *outScreenY,
                                          class RGE_Static_Object *previous, char fogged);
    int isPointOnTile(struct RGE_Tile *tile, short screenX, short screenY, short x, short y, POINT *point);

    int m_deviceMode;                      // +0x130, 0 (2 when the draw system's +0x74 is 3)
    int m_terrainDrawMode;                      // +0x134, 1
    bool m_drawsObjects;                     // +0x138, true
    TDrawArea *m_drawArea;              // +0x13c, the area draw_view draws into while it does
    TDrawArea *m_deviceBuffers[4];            // +0x140
    int m_deviceBufferIndex;                      // +0x150
    TerrainRenderer *m_terrainRenderer; // +0x154
    World *m_world;                     // +0x158
    WorldPlayer *m_player;              // +0x15c
    RGE_Map *m_map;                     // +0x160, the world's
    // The map's sizes of a tile, copied by set_world.
    short m_tileWidth;                  // +0x164
    short m_tileHeight;                 // +0x166
    short m_tileHalfWidth;              // +0x168
    short m_tileHalfHeight;             // +0x16a
    short m_elevHeight;                 // +0x16c
    int m_countsDrawnTerrains;                      // +0x170, the constructor's flag
    // The map's pixel at the panel's corner (place_view; draw_view moves it
    // by the panel's corner while it draws into the terrain buffer).
    int m_cornerPixelX;                      // +0x174
    int m_cornerPixelY;                      // +0x178
    // The panel's size in tiles, and where the map's centre falls in it:
    // set by 0x878df0 from the tile's size.
    ShortPoint m_tileCount;         // +0x17c
    ShortPoint m_center;            // +0x180
    // Where the view looks (place_view): its place in the map's pixels,
    // and the tile it is on.
    ShortPoint m_viewPixel;         // +0x184
    ShortPoint m_viewTile;          // +0x188
    // The first tile drawn: its screen place (+0x18c) and the tile (+0x190);
    // draw compares them before and after place_view, draw_view moves the
    // first by the panel's corner while it draws into the terrain buffer.
    ShortPoint m_firstTileScreen;           // +0x18c
    ShortPoint m_firstTile;           // +0x190
    // The tiles the view may show (place_view): TODO(decomp): kept as a
    // RECT's left, top, right and bottom in the fields of a ui::Rect (x,
    // y, width, height); whether the original's type is RECT is not known.
    ui::Rect m_visibleTileBounds;                 // +0x194
    float m_lastX;                      // +0x1a4, -9999 for none
    float m_lastY;                      // +0x1a8, -9999 for none
    char m_drawLevel;                   // +0x1ac, the level of the walk (0x87e150, 0x87e9b0)
    char m_pickMinSelectLevel;                     // +0x1ad
    int m_previousFrameKept;                      // +0x1b0
    // The drag the mouse is doing (slots 54 to 56): 0 none, 2 a box
    // selection, 6 to 8 the view moved; 1, 3, 4 and 9 others. And the
    // pointer's last place in it (-1 before any).
    int m_dragMode;                     // +0x1b4
    int m_dragX;                        // +0x1b8
    int m_dragY;                        // +0x1bc
    // +0x1c0: the object the scenario editor's mode 0xf picked up to move
    // (the main view's 0x886320), then its annexes; each set to state 7.
    class RGE_Static_Object *m_movedObjects[5];
    SpanList *m_changedSpans[3];             // +0x1d4
    std::vector<char> unk_0x1e0;        // +0x1e0
    // TileEdge.Dat, as read (0x877980): 17 tables, each of 47 pairs of
    // pointers into the block (offsets in the file, made pointers).
    void *m_tileEdges;                  // +0x1ec, a block
    std::vector<char> unk_0x1f0;        // +0x1f0
    // BlkEdge.Dat: 17 tables of 47 pointers each.
    void *m_blockEdges;                 // +0x1fc, a block
    // For each of the 256 combinations of a tile's eight neighbours (a bit
    // each), the number of its shape: the combinations that can be drawn
    // are numbered in turn, each other one takes the number of the one it
    // is drawn as.
    signed char m_edgeShapes[256];      // +0x200
    // The strips a scroll of the view left to draw (draw): a row (+0x304)
    // and a column (+0x314), in the panel.
    bool m_scrolledRows;                // +0x300
    bool m_scrolledColumns;             // +0x301
    RECT m_scrolledRowStrip;            // +0x304
    RECT m_scrolledColumnStrip;         // +0x314
    // The terrain buffer's (+0x368) float offsets: where its first pixel
    // lies after the scrolls (ScrollTerrainBuffer).
    int m_terrainOffsetX;               // +0x324
    int m_terrainOffsetY;               // +0x328
    int m_lastBrushTile[2];                   // +0x32c
    void *m_pickCandidates[5];                 // +0x334, five blocks of 0x3c * 0x14 bytes
    int m_pickCandidateCounts[5];                   // +0x348
    bool m_drawsApart;                  // +0x35c
    TDrawArea *m_ownArea;               // +0x360
    TDrawArea *m_parentArea;            // +0x364, the parent's when made
    std::unique_ptr<TDrawArea> m_terrainBuffer; // +0x368
    int unk_0x36c;                      // +0x36c
    void *m_areaLineStarts;                    // +0x370, a block
    int m_areaLineCount;                      // +0x374
    int unk_0x378;                      // +0x378
    void *m_attributeLineStarts;                    // +0x37c, a block
    int m_attributeLineCount;                      // +0x380
    unsigned char *unk_0x384;           // +0x384, 256 entries: each number with bit 0x20
    unsigned char *unk_0x388;           // +0x388, 256 entries: each number
    std::unique_ptr<DrawRecordList> m_lastFrameRecords; // +0x38c
    std::unique_ptr<DrawRecordList> m_frameRecords; // +0x390
    int m_hasPointerObject;                      // +0x394
    int m_pointerObjectId;                      // +0x398, 0x80000000
    int m_pointerHelpId;                      // +0x39c, -2
    ViewAnimation *m_animations;        // +0x3a0, the shapes played, a list by their next
    ObjectFlash *m_flashes;             // +0x3a4, m_flashCapacity (0x3d) of them
    int m_flashCount;                      // +0x3a8
    int m_flashCapacity;                      // +0x3ac, 0x3d
    PointerHider m_dragPointerHider;             // +0x3b0, not hiding
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RGE_View, m_deviceMode) == 0x130, "");
static_assert(offsetof(RGE_View, unk_0x1e0) == 0x1e0, "");
static_assert(offsetof(RGE_View, m_terrainOffsetX) == 0x324, "");
static_assert(offsetof(RGE_View, m_drawsApart) == 0x35c, "");
static_assert(offsetof(RGE_View, m_dragPointerHider) == 0x3b0, "");
static_assert(sizeof(RGE_View) == 0x3b8, "");
#endif
