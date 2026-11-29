// dmap.h: the map seen from above, drawn as a diamond (RGE_Diamond_Map, by
// RTTI): a panel that draws a world's map and its objects small, for a
// player, into a drawing area. The game's map in the corner is a
// TRIBE_Diamond_Map_View (tvw_dmap.h) through RGE_Diamond_Map_View
// (vw_dmap.h).
//
// Original path: dmap.cpp is provisional (no function passes a source path);
// the code runs from 0x831890 (the constructor) to about 0x8331b0, behind
// asprite.cpp's and in front of map.cpp's. The class name is from RTTI; every
// other name is ours. Partly reconstructed: the constructor, the destructor,
// the world, the player, the drawing area and the lines of the diamond the
// world gives, the drawing (slot 15), slot 19 and the rows of a picture
// (0x832ae0), the map's own slots 53, 56 and 57, slot 3 and the view
// dragged by the mouse (0x833210, 0x8328d0, 0x8328b0).

#pragma once

#include <stddef.h>

#include "engine/ui/panel.h"

class RGE_Static_Object;
class RGE_View;
class TDrawArea;
class WorldPlayer;
class RGE_Map;
class World;

// A line of the diamond (0x24 bytes): where it starts among the map's
// lines, how many tiles it spans and the steps to draw it.
struct RGE_Diamond_Map_Line {
    short m_first;                      // +0x0, the map's line it starts at
    bool m_used;                        // +0x2, false for a copy of the last used one
    short m_tiles;                      // +0x4
    float m_step;                       // +0x8, tiles per pixel
    float m_offset;                     // +0xc
    short m_skipBefore;                 // +0x10
    short m_skipAfter;                  // +0x12
    short m_repeat;                     // +0x14, pixels per tile, rounded up
    float m_pixelsPerTile;              // +0x18
    short m_pixels;                     // +0x1c
    float m_ratio;                      // +0x20, pixels for the tiles
};

// A row of pixels of the diamond (6 bytes): the map's line it draws and its
// width.
// Two shorts kept as one word (class not known).
struct RGE_Diamond_Map_Pair {
    short first;                        // +0x0
    short second;                       // +0x2
};

struct RGE_Diamond_Map_Row {
    short m_line;                       // +0x0
    short m_start;                      // +0x2, where it starts (0x832ae0)
    short m_width;                      // +0x4
};

class RGE_Diamond_Map : public Panel {
public:
    // 0x831890: a map in `parent`, placed by its parent later (set_area).
    RGE_Diamond_Map(Panel *parent);
    // 0x831a50; slot 0 (0x831af0).
    ~RGE_Diamond_Map() override;

    bool is_inside(int x, int y, bool needInput) override;                  // slot 3, 0x832950
    void draw() override;                                                   // slot 15, 0x831ec0
    void parent_resized(const ui::Rect &area) override;                     // slot 19, 0x8329a0

    // The map's own slots: not reconstructed yet but for the empty ones
    // (their meaning is not known; the argument counts are the
    // executable's).
    // Slot 52 (0x73e3a0, folded): draws the tile at (x, y), in its
    // colour, or `color` (onto the screen's area in the selection's colour
    // when `selected`).
    virtual void draw_tile(short x, short y, int selected, char color) {}
    // Slot 53, 0x832420: the tiles of the view's selected area
    // ("diam_map::draw_selected_area").
    virtual void draw_selected_area();
    // Slot 54 (0x44a090, folded): the objects (TRIBE_Diamond_Map_View's
    // "diam_map_view::draw_objects").
    virtual void draw_objects() {}
    virtual void vfunc_55(int unk1, int unk2, int unk3) {}                  // slot 55, 0x43c7a0 (folded)
    // Slot 56, 0x8321e0: an object's mark at a tile, in a colour: a size 1
    // to 4 (a square of 3, a cross of 4, a wider one, a framed square);
    // counted (0xddeec8) when its tile is not explored by the bits draw
    // gives.
    virtual void plot_object(short x, short y, unsigned char color, short size, RGE_Static_Object *object);
    // Slot 57, 0x8324c0: the frame of the view, onto the screen's area.
    virtual void draw_view_frame();

    // 0x831b20: the diamond's rows filled with the background colour
    // (+0x1a4), within the panel ("diam_map::clear_image").
    void clear_image();
    // 0x831d10: its drawing area copied onto the panel's, at the panel.
    void copy_to_render_area();
    // What draw calls: 0x8320c0, every tile drawn ("draw_all_tiles");
    // 0x832140, the tiles the player's list of changes holds
    // ("draw_explored_tiles").
    void draw_all_tiles();
    void draw_explored_tiles();
    // 0x831d70: makes its own drawing area at its size when it has none
    // ("Diamond map (restored)"; 0 when it cannot), or sizes the one it
    // made.
    int makeArea();
    // 0x831e70: deletes the drawing area when the map made it.
    void releaseArea();
    // 0x8328b0: the view let go of: the mouse released.
    void stop_dragging();
    // 0x8328c0: asks for a redraw of the whole map.
    void redrawAll();
    // 0x8329d0: the tile under a point of the screen (its place and the
    // tile itself, each when asked); 0 when the point is off the diamond.
    int tile_at(int x, int y, short *tileX, short *tileY, struct RGE_Tile **tile);
    // 0x8328d0: the player's view moved to the middle of the tile under a
    // point (when there is one), as the mouse drags it.
    void drag_to(int x, int y);
    // 0x832ae0: the diamond's rows read from a picture of a file or a
    // resource: each row's first run of pixels 0xff (where it starts and
    // its width); the first row with one, the widest; the lines made
    // again for the world. 0 when the picture is not there.
    int load_shape(const char *file, int resourceId);
    // 0x832d60: the player it shows the world to.
    void set_player(WorldPlayer *player);
    // 0x832d70: the world it shows, and the diamond's lines for its map's
    // size.
    void set_world(World *world);
    // 0x8331b0: its place, the colour index it clears to (+0x1a4; the
    // scenario editor's map gives 0xa1) and the drawing area it draws into
    // (not its own). Always true.
    int set_area(int x, int y, int width, int height, unsigned char color, int unused, TDrawArea *area);
    // 0x833210: a press on the diamond: the mouse captured, the player's
    // view moved to the middle of the tile under it (not remembered) and
    // the game screen's interface redrawn; nothing off the diamond.
    void start_dragging(int x, int y);

    World *m_world;                     // +0x130
    WorldPlayer *m_player;              // +0x134
    RGE_Map *m_map;                     // +0x138, the world's
    int unk_0x13c;                      // +0x13c
    int m_redrawAll;                    // +0x140, 1
    // Where the mouse last moved the view from (0x833210, 0x8328d0).
    int m_dragX;                        // +0x144
    int m_dragY;                        // +0x148
    int unk_0x14c;                      // +0x14c
    // The frame of the view on the map, in the screen's pixels (slot 57
    // works it out again when the player's view moves to another tile).
    int m_frameLeft;                    // +0x150
    int m_frameTop;                     // +0x154
    int m_frameRight;                   // +0x158
    int m_frameBottom;                  // +0x15c
    int unk_0x160;                      // +0x160
    RGE_Diamond_Map_Row *m_rows;        // +0x164
    RGE_Diamond_Map_Line *m_lines;      // +0x168
    short m_mapWidth;                   // +0x16c, the map's +0x8
    short m_mapHeight;                  // +0x16e, the map's +0xc
    // The first row of the diamond in the panel (+0x170), and a number
    // kept with it (+0x172); the constructor zeroes both at once.
    RGE_Diamond_Map_Pair unk_0x170;     // +0x170
    short m_rowCount;                   // +0x174
    short m_lineCount;                  // +0x176, width + height - 1
    float m_linesPerRow;                // +0x178
    float m_meanRatio;                  // +0x17c
    float m_rowsPerLine;                // +0x180
    short m_repeat;                     // +0x184
    short m_pixelsPerRow;               // +0x186
    short m_frameTileX;                 // +0x188, the tile of the player's view the frame is for, -1
    short m_frameTileY;                 // +0x18a, -1
    RGE_View *m_view;                   // +0x18c, the view it moves
    int m_dragging;                     // +0x190, the button holds the view (0x833210)
    unsigned char m_selectedColor;      // +0x194, 0xff: the selected area's tiles
    int m_drawPass;                     // +0x198, what slot 54 draws (1 to 4, 100)
    int m_viewedBit;                    // +0x19c, the viewed player's bit (draw)
    int m_ownsArea;                     // +0x1a0
    int m_backgroundColor;                      // +0x1a4, the background colour index (clear_image)
    TDrawArea *m_area;                  // +0x1a8
};

// The explored bits of the player the map is drawn for (0xddeec4, set by
// draw) and the count of the tiles drawn outside them (0xddeec8).
extern int g_mapExploredMask;
extern int g_mapNotFogTiles;

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(RGE_Diamond_Map_Line) == 0x24, "");
static_assert(sizeof(RGE_Diamond_Map_Row) == 0x6, "");
static_assert(offsetof(RGE_Diamond_Map, m_world) == 0x130, "");
static_assert(offsetof(RGE_Diamond_Map, m_rows) == 0x164, "");
static_assert(offsetof(RGE_Diamond_Map, m_view) == 0x18c, "");
static_assert(offsetof(RGE_Diamond_Map, m_area) == 0x1a8, "");
static_assert(sizeof(RGE_Diamond_Map) == 0x1ac, "");
#endif
