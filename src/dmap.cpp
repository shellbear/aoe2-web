// dmap.cpp: the map seen from above as a diamond (dmap.h).
//
// Written here: the constructor, the destructor, the world and its lines,
// the player, the drawing area, the drawing (slot 15), the clearing of the
// diamond (0x831b20) and its copy onto the panel (0x831d10), the drawing of
// all its tiles (0x8320c0) and of the changed ones (0x832140), its own
// drawing area (0x831d70), slot 19 (parent_resized) and the rows read from
// a picture (0x832ae0), the marks of the objects (slot 56), the selected
// area (slot 53) and the view's frame (slot 57), the view dragged by the
// mouse (0x833210, 0x8328d0, 0x8328b0).

#include "dmap.h"

#include <stdlib.h>
#include <string.h>

#include "engine/render/drawarea.h"
#include "engine/ui/picturepanel.h"
#include "engine/ui/panelposition.h"
#include "game/game.h"
#include "game/ui/gamescreen.h"
#include "game/world.h"
#include "game/world/worldplayer.h"
#include "comb_obj.h"
#include "m_s_obj.h"
#include "map.h"
#include "view.h"

// Defined here.

// The explored bits of the player the map is drawn for, set by draw for the
// drawing of the tiles (0xddeec4).
int g_mapExploredMask;
// The tiles drawn in the explored part (0xddeec8), counted by the
// drawing of the tiles (slot 56, 0x86a0b0, 0x86b310); 0x832ae0 clears both.
int g_mapNotFogTiles;

// 0x831890
// 0.921: the same stores; the executable zeroes another group of them through
// a register.
RGE_Diamond_Map::RGE_Diamond_Map(Panel *parent) : Panel(parent, PanelPosition())
{
    unk_0x170 = RGE_Diamond_Map_Pair();
    m_rows = NULL;
    m_lines = NULL;
    m_rowCount = 0;
    m_lineCount = 0;
    m_linesPerRow = 0.0f;
    m_repeat = 0;
    m_pixelsPerRow = 0;
    m_meanRatio = 0.0f;
    m_rowsPerLine = 0.0f;
    m_area = NULL;
    m_ownsArea = 0;
    m_world = NULL;
    m_player = NULL;
    m_map = NULL;
    unk_0x14c = 0;
    unk_0x160 = 0;
    m_frameTileX = -1;
    m_frameTileY = -1;
    m_frameLeft = 0;
    m_frameTop = 0;
    m_frameRight = 0;
    m_frameBottom = 0;
    m_view = NULL;
    m_dragging = 0;
    m_redrawAll = 1;
    m_selectedColor = 0xff;
    m_drawPass = 0;
    m_viewedBit = 0;
}

// 0x831a50, 0x831af0 (deleting)
RGE_Diamond_Map::~RGE_Diamond_Map()
{
    releaseArea();
    if (m_lines != NULL) {
        free(m_lines);
        m_lines = NULL;
    }
    if (m_rows != NULL) {
        free(m_rows);
        m_rows = NULL;
    }
}

// A run of bytes set to a value one by one: the compiler makes the loop the
// executable's inline rep stosd of the byte made a word, then rep stosb.
static inline void fillBytes(unsigned char *bytes, int value, int count)
{
    for (int i = 0; i < count; i++)
        bytes[i] = (unsigned char)value;
}

// 0x831b20
// 0.897: the tests, the clipping, the fill (now a byte loop, rep stosd and
// rep stosb as in the executable) and the stores match; the executable keeps
// the bytes per pixel and the panel's rectangle in other frame slots and
// registers, and loads the rectangle for SetRect in another order.
void RGE_Diamond_Map::clear_image()
{
    if (m_area->Lock("diam_map::clear_image") == NULL)
        return;
    unsigned char *line;
    short pitch;
    if (m_area->m_orientation == 1) {
        pitch = (short)m_area->m_pitch;
        line = m_area->m_bits + m_area->m_pitch * unk_0x170.first;
    } else {
        line = m_area->m_bits + (m_area->m_height - unk_0x170.first - 1) * m_area->m_pitch;
        pitch = (short)-m_area->m_pitch;
    }
    int bytesPerPixel = m_area->m_bitsPerPixel / 8;
    RECT clip;
    SetRect(&clip, m_rect.x, m_rect.y, m_rect.x + m_rect.width, m_rect.y + m_rect.height);
    short first = unk_0x170.first + (short)m_rect.y;
    short last = first + m_rowCount;
    RGE_Diamond_Map_Row *row = m_rows;
    for (short y = first; y < last; y++) {
        if (y >= clip.top && y <= clip.bottom) {
            short offset = row->m_start;
            short left = (short)m_rect.x + offset;
            short right = row->m_width - 1 + left;
            if (left < clip.left) {
                offset += clip.left - left;
                left = (short)clip.left;
            }
            if (right > clip.right)
                right = (short)clip.right;
            if (left >= clip.left && right <= clip.right) {
                fillBytes(line + offset * bytesPerPixel, m_backgroundColor, (right - left + 1) * bytesPerPixel);
            }
        }
        row++;
        line += pitch;
    }
    m_area->Unlock("diam_map::clear_image");
}

// 0x831d10
void RGE_Diamond_Map::copy_to_render_area()
{
    RECT source;
    source.left = 0;
    source.top = 0;
    source.right = m_rect.width - 1;
    source.bottom = m_rect.height - 1;
    m_area->Copy(m_renderArea, m_rect.x, m_rect.y, &source, false);
}

// 0x831d70
int RGE_Diamond_Map::makeArea()
{
    if (m_area == NULL) {
        m_area = new TDrawArea("Diamond map (restored)", false);
        if (m_area == NULL)
            return 0;
        m_area->Init(g_game->draw_system, m_rect.width, m_rect.height, 1, 0);
        m_ownsArea = 1;
    } else if (m_ownsArea != 0) {
        m_area->SetSize(m_rect.width, m_rect.height);
    }
    return 1;
}

// 0x831e70
void RGE_Diamond_Map::releaseArea()
{
    TDrawArea *area = m_area;
    if (area != NULL && m_ownsArea != 0) {
        delete area;
        m_area = NULL;
        m_ownsArea = 0;
    }
}

// 0x831ec0
// The map, the player, the rows and the lines given: the whole map drawn
// again when asked for (copied from the screen's area behind it first when
// the map has a parent), else its changes; then the map's slots 53 (not
// while the game's mode is 0x15), 54 and 57 (into the screen's area), and
// the player's list of changes emptied. Without them, the rows alone are
// drawn, or the area cleared. 0.978: the
// rectangle copied into a one-element array, which /GS puts under the
// cookie where the executable has it (lever ag).
void RGE_Diamond_Map::draw()
{
    if (m_renderArea == NULL || m_area == NULL || m_visible == 0)
        return;
    if (m_map != NULL && m_player != NULL && m_rows != NULL && m_lines != NULL) {
        g_mapExploredMask = m_player->m_exploredBits;
        m_viewedBit = 1 << m_world->m_localPlayerIndex;
        if (m_redrawAll != 0) {
            if (m_parent != NULL) {
                ui::Rect rect = m_rect;
                RECT source[1] = {rect.toRECT()};
                m_renderArea->Copy(m_area, 0, 0, source, false);
                clear_image();
            } else {
                m_area->ClearIndex(NULL, m_backgroundColor, false);
            }
            draw_all_tiles();
            m_redrawAll = 0;
        } else {
            draw_explored_tiles();
        }
        copy_to_render_area();
        if (g_game->game_mode != 0x15)
            draw_selected_area();
        draw_objects();
        if (m_renderArea->Lock("diam_map::draw") != NULL) {
            draw_view_frame();
            m_renderArea->Unlock("diam_map::draw");
        }
        m_player->m_mapChangedTiles.clear();
    } else if (m_rows != NULL) {
        clear_image();
        copy_to_render_area();
    } else if (m_parent == NULL) {
        ui::Rect rect = m_rect;
        m_renderArea->ClearIndex(&rect, m_backgroundColor);
    }
}

// 0x8320c0
void RGE_Diamond_Map::draw_all_tiles()
{
    if (m_area->Lock("diam_map::draw_all_tiles") == NULL)
        return;
    for (short y = 0; y < m_mapHeight; y++) {
        for (short x = 0; x < m_mapWidth; x++)
            draw_tile(x, y, 0, 0);
    }
    m_area->Unlock("diam_map::draw_all_tiles");
}

// 0x832140
// The tiles of the player's list of changes (its +0x58), none while the
// list is held.
void RGE_Diamond_Map::draw_explored_tiles()
{
    TileListEntry *tiles;
    int count;
    m_player->m_mapChangedTiles.getPairs(&tiles, &count);
    if (count <= 0 || m_area->Lock("diam_map::draw_explored_tiles") == NULL)
        return;
    for (int i = 0; i < count; i++) {
        draw_tile((short)tiles->m_x, (short)tiles->m_y, 0, 0);
        tiles++;
    }
    m_area->Unlock("diam_map::draw_explored_tiles");
}

// 0x8321e0
// 0.995: one cmov's test is the other way round.
void RGE_Diamond_Map::plot_object(short x, short y, unsigned char color, short size, RGE_Static_Object *object)
{
    int line = m_mapWidth - x + y - 1;
    short along = x < y ? x : y;
    float position = m_lines[line].m_ratio < 1.0f ? along * m_lines[line].m_ratio
                                                  : along * m_lines[line].m_pixelsPerTile;
    short first = m_lines[line].m_first;
    short pixelX = m_rows[first].m_start + (short)m_rect.x + (short)position;
    short pixelY = unk_0x170.first + (short)m_rect.y + first;
    g_mapNotFogTiles += (g_unifiedVisMapRows[y][x] & g_mapExploredMask) == 0
                            && (object->m_master->m_masterType < 0x32
                                || static_cast<RGE_Combat_Object *>(object)->m_multiUnifiedPoints == 0)
                        ? 1
                        : 0;
    if (size == 1) {
        m_renderArea->FillRect(pixelX - 1, pixelY - 1, pixelX + 2, pixelY + 2, color);
        return;
    }
    if (size == 2) {
        m_renderArea->FillRect(pixelX, pixelY - 1, pixelX + 1, pixelY + 2, color);
        m_renderArea->FillRect(pixelX - 1, pixelY, pixelX + 2, pixelY + 1, color);
        return;
    }
    if (size == 3) {
        m_renderArea->FillRect(pixelX - 3, pixelY, pixelX + 4, pixelY + 2, color);
        m_renderArea->FillRect(pixelX - 2, pixelY - 1, pixelX + 3, pixelY + 3, color);
        return;
    }
    if (size == 4) {
        m_renderArea->DrawRect(pixelX - 1, pixelY - 1, pixelX + 4, pixelY + 4, 0);
        m_renderArea->FillRect(pixelX - 1, pixelY - 1, pixelX + 2, pixelY + 2, color);
        m_renderArea->DrawRect(pixelX - 2, pixelY - 2, pixelX + 3, pixelY + 3, 0xff);
    }
}

// 0x832420
void RGE_Diamond_Map::draw_selected_area()
{
    int x1;
    int y1;
    int x2;
    int y2;
    if (m_view != NULL && m_view->get_selected_area(&x1, &y1, &x2, &y2, 1) != 0
        && m_renderArea->Lock("diam_map::draw_selected_area") != NULL) {
        for (int y = y1; y <= y2; y++) {
            for (int x = x1; x <= x2; x++)
                draw_tile(x, y, 1, 0);
        }
        m_renderArea->Unlock("diam_map::draw_selected_area");
    }
}

// 0x8324c0
// The frame is worked out again when the player's view has moved to
// another tile (none when that tile is off the map): around the view's
// tile's place on the diamond, as wide and tall as the view in tiles. Its
// top and bottom are lines, its sides a pixel on each row, within the
// diamond's rows, each in white (0xff) over a black shadow a pixel down
// and to the right. 0.933: the calls, tests and stores match in order; the
// registers and the frame's slots differ.
void RGE_Diamond_Map::draw_view_frame()
{
    short tileX = (short)m_player->m_viewX;
    short tileY = (short)m_player->m_viewY;
    if (tileX != m_frameTileX || tileY != m_frameTileY) {
        if (tileX < 0 || tileX >= m_map->m_width || tileY < 0 || tileY >= m_map->m_height)
            return;
        int index = m_mapWidth - tileX + tileY;
        short along = tileX;
        if (tileY <= tileX)
            along = tileY;
        float position = m_lines[index - 1].m_ratio < 1.0f ? along * m_lines[index - 1].m_ratio
                                                           : along * m_lines[index - 1].m_pixelsPerTile;
        short first = m_lines[index - 1].m_first;
        short x = m_rows[first].m_start + (short)m_rect.x + (short)position;
        short y = unk_0x170.first + (short)m_rect.y + first;
        short width;
        short height;
        m_view->get_tile_count(&width, &height);
        m_frameLeft = (int)(x - (float)(width / 2) * m_meanRatio);
        m_frameTop = (int)(y - (float)height * m_rowsPerLine);
        m_frameRight = (int)((float)(width / 2 + 2) * m_meanRatio + x);
        m_frameBottom = (int)((float)(height + 4) * m_rowsPerLine + y);
        m_frameTileX = tileX;
        m_frameTileY = tileY;
    }
    for (int y = m_frameTop; y <= m_frameBottom; y++) {
        if (y < m_rect.y + unk_0x170.first || y > m_rowCount - 1 + m_rect.y + unk_0x170.first)
            continue;
        int right = m_frameRight;
        RGE_Diamond_Map_Row *row = &m_rows[y - m_rect.y - unk_0x170.first];
        int left = m_frameLeft;
        if (y == m_frameTop || y == m_frameBottom) {
            int rowLeft = row->m_start;
            int rowEnd = row->m_width + rowLeft + m_rect.x;
            if (left < rowEnd) {
                rowLeft += m_rect.x;
                if (rowLeft <= right) {
                    int start = rowLeft <= left ? left : rowLeft;
                    int end = right;
                    if (end >= rowEnd)
                        end = rowEnd - 1;
                    int length = end - start + 1;
                    m_renderArea->DrawHorzLine(start + 1, y + 1, length, 0);
                    m_renderArea->DrawHorzLine(start, y, length, 0xff);
                }
            }
        } else {
            if (left < row->m_width + row->m_start + m_rect.x && m_rect.x + row->m_start <= left) {
                m_renderArea->SetPixel(left + 1, y + 1, 0);
                m_renderArea->SetPixel(left, y, 0xff);
            }
            if (right < row->m_width + m_rect.x + row->m_start && m_rect.x + row->m_start <= right) {
                m_renderArea->SetPixel(right + 1, y + 1, 0);
                m_renderArea->SetPixel(right, y, 0xff);
            }
        }
    }
}

// 0x8328b0
void RGE_Diamond_Map::stop_dragging()
{
    m_dragging = 0;
    release_mouse();
}

// 0x8328c0
void RGE_Diamond_Map::redrawAll()
{
    m_redrawAll = 1;
}

// 0x8328d0
void RGE_Diamond_Map::drag_to(int x, int y)
{
    short tileX;
    short tileY;
    RGE_Tile *tile;
    if (tile_at(x, y, &tileX, &tileY, &tile) != 0) {
        m_player->setViewPosition((float)tileX + 0.5f, (float)tileY + 0.5f, 0);
        m_dragX = x;
        m_dragY = y;
    }
}

// 0x832950
// Inside the panel and on the diamond.
// Score 0.952: the executable keeps the tile's row in needInput's slot of
// the frame once it is read (layout only).
bool RGE_Diamond_Map::is_inside(int x, int y, bool needInput)
{
    if (!Panel::is_inside(x, y, needInput))
        return false;
    short tileX;
    short tileY;
    RGE_Tile *tile;
    return tile_at(x, y, &tileX, &tileY, &tile) != 0;
}

// 0x8329a0
void RGE_Diamond_Map::parent_resized(const ui::Rect &area)
{
    Panel::parent_resized(area);
    m_frameTileX = -1;
    m_frameTileY = -1;
    makeArea();
}

// 0x8329d0
// The diamond's row under the point, and its line's step across it.
int RGE_Diamond_Map::tile_at(int x, int y, short *tileX, short *tileY, RGE_Tile **tile)
{
    if (m_map != NULL) {
        RGE_Diamond_Map_Row *rows = m_rows;
        if (rows != NULL) {
            y -= m_rect.y;
            int first = unk_0x170.first;
            if (y >= first && y <= m_rowCount - 1 + first) {
                y -= first;
                int start = rows[y].m_start;
                x -= m_rect.x;
                if (x >= start && x <= rows[y].m_width - 1 + start) {
                    RGE_Diamond_Map_Line *line = &m_lines[rows[y].m_line];
                    short offset = (short)(int)((float)(x - start) * line->m_step + line->m_offset);
                    short column = line->m_skipBefore + offset;
                    short row = line->m_skipAfter + offset;
                    if (tileX != NULL)
                        *tileX = column;
                    if (tileY != NULL)
                        *tileY = row;
                    if (tile != NULL)
                        *tile = &m_map->m_tileRows[row][column];
                    return 1;
                }
            }
        }
    }
    return 0;
}

// 0x832ae0
// The picture's rows run from its top when its +0x1c is 1, else from its
// bottom. The counts of the tiles drawn (0xddeec4 and 0xddeec8) start
// again.
// TODO(decomp): the original's quirk, kept. DibPicture::load copies the
// picture's width times its height of pixels into rows of the padded
// width (map1024.bmp: 326 x 164, rows of 328), so the last row in memory,
// the first one read here (a bottom-up picture), is never written: heap
// garbage. A 0xff byte in it makes a row 0 of the diamond (164 rows from
// y 0, a pixel somewhere on it) and none makes 163 rows from y 1, which
// moves the lines, the mean ratio and the view frame (by a pixel or two)
// and the tiles a click on the map finds. The original itself varies
// (row 0 at x 27 or 43 at the game's start; no row 0 after
// the game screen is laid out again on leaving the tech tree), and so
// does this build. The layout (GameScreen 0x6c4470) asks for no full
// redraw after it, so the tiles drawn before stay where the old rows put
// them, under the changed tiles drawn after, until the next full redraw.
int RGE_Diamond_Map::load_shape(const char *file, int resourceId)
{
    if (m_rows != NULL) {
        free(m_rows);
        m_rows = NULL;
    }
    if (m_lines != NULL) {
        free(m_lines);
        m_lines = NULL;
    }
    DibPicture *picture = new DibPicture(file, StoragePoint::DRS, resourceId, 0, NULL, 0);
    if (picture == NULL)
        return 0;
    if (picture->m_bitmapInfo == NULL) {
        delete picture;
        return 0;
    }
    short width = (short)picture->m_width;
    short height = (short)picture->m_height;
    m_rows = (RGE_Diamond_Map_Row *)calloc(height, 6);
    unsigned char *line;
    short step;
    if ((short)picture->m_orientation == 1) {
        line = picture->m_bits;
        step = (short)picture->getRowBytes();
    } else {
        line = picture->m_bits + picture->getRowBytes() * (height - 1);
        step = (short)-picture->getRowBytes();
    }
    unk_0x170.first = -1;
    unk_0x170.second = 0;
    m_rowCount = 0;
    for (short y = 0; y < height; y++) {
        unsigned char *pixel = line;
        for (short x = 0; x < width; x++, pixel++) {
            if (*pixel == 0xff) {
                short start = x;
                if (start != -1) {
                    short count = 0;
                    for (; x < width && *pixel == 0xff; x++, pixel++)
                        count++;
                    m_rows[m_rowCount].m_start = start;
                    m_rows[m_rowCount].m_width = count;
                    m_rowCount++;
                    if (unk_0x170.second < count)
                        unk_0x170.second = count;
                    if (unk_0x170.first == -1)
                        unk_0x170.first = y;
                }
                break;
            }
        }
        line += step;
    }
    delete picture;
    if (m_world != NULL)
        set_world(m_world);
    g_mapExploredMask = 0;
    g_mapNotFogTiles = 0;
    return 1;
}

// 0x832d60
void RGE_Diamond_Map::set_player(WorldPlayer *player)
{
    m_player = player;
}

// 0x832d70
// 0.936: the calls, tests and stores match; the registers and the frame's
// slots differ. 0.951 with the last drawn line's index declared
// at the function's top (declup.py, top): its frame slot follows.
// Each row of pixels of the diamond draws one line of the map's tiles (a
// line runs across the diamond, from the left edge to the bottom one): the
// rows share the lines out evenly, and a line no row draws copies the last
// one drawn before it.
void RGE_Diamond_Map::set_world(World *world)
{
    short last = 0;
    m_world = world;
    if (world == NULL || m_rows == NULL) {
        m_map = NULL;
        return;
    }
    RGE_Map *map = world->m_map;
    m_map = map;
    m_mapWidth = static_cast<short>(map->m_width);
    m_mapHeight = static_cast<short>(map->m_height);
    m_lineCount = m_mapHeight + m_mapWidth - 1;
    if (m_lines != NULL)
        free(m_lines);
    m_lines = static_cast<RGE_Diamond_Map_Line *>(calloc(m_lineCount, sizeof(RGE_Diamond_Map_Line)));
    float position = 0.0f;
    float linesPerRow = static_cast<float>(m_lineCount) / static_cast<float>(m_rowCount);
    m_linesPerRow = linesPerRow;
    if (m_rowCount < m_lineCount)
        position = linesPerRow / 2.0f;
    short pixels = 0;
    int repeats = 0;
    float ratios = 0.0f;
    for (short row = 0; row < m_rowCount; row++) {
        short width = m_rows[row].m_width;
        short line = static_cast<short>(position);
        if (line >= m_lineCount)
            line = m_lineCount - 1;
        m_rows[row].m_line = line;
        short tiles;
        if (line < m_mapWidth)
            tiles = line < m_mapHeight ? line + 1 : m_mapHeight;
        else
            tiles = m_mapWidth - line - 1 + m_mapHeight;
        float step = static_cast<float>(tiles) / static_cast<float>(width);
        float pixelsPerTile = 1.0f / step;
        unsigned short repeat = static_cast<unsigned short>(static_cast<int>(pixelsPerTile));
        if (static_cast<float>(static_cast<short>(pixelsPerTile)) != pixelsPerTile)
            repeat++;
        m_lines[line].m_first = row;
        m_lines[line].m_used = true;
        m_lines[line].m_tiles = tiles;
        m_lines[line].m_step = step;
        m_lines[line].m_repeat = repeat;
        m_lines[line].m_pixelsPerTile = pixelsPerTile;
        m_lines[line].m_pixels = static_cast<short>(static_cast<float>(width) / pixelsPerTile);
        m_lines[line].m_ratio = static_cast<float>(width) / static_cast<float>(tiles);
        m_lines[line].m_offset = 1.0f > m_lines[line].m_ratio ? step / 2.0f : 0.0f;   // a NaN gives 0 (lever be)
        short skip;
        if (line < m_mapWidth) {
            m_lines[line].m_skipAfter = 0;
            skip = m_mapWidth - line - 1;
        } else {
            skip = 0;
            m_lines[line].m_skipAfter = line - m_mapWidth + 1;
        }
        repeats += repeat;
        pixels = static_cast<short>(repeats);
        m_lines[line].m_skipBefore = skip;
        linesPerRow = m_linesPerRow;
        position += linesPerRow;
        ratios += m_lines[line].m_ratio;
    }
    m_repeat = static_cast<short>(1.0f / linesPerRow);
    if (static_cast<float>(m_repeat) != 1.0f / linesPerRow)
        m_repeat++;
    m_pixelsPerRow = pixels / m_rowCount;
    if (pixels / m_rowCount == 0)
        m_pixelsPerRow = 1;
    m_meanRatio = ratios / static_cast<float>(m_rowCount);
    m_rowsPerLine = static_cast<float>(m_rowCount) / static_cast<float>(m_lineCount);
    for (short line = 0; line < m_lineCount; line++) {
        short drawn = line;
        if (!m_lines[line].m_used) {
            m_lines[line].m_first = m_lines[last].m_first;
            m_lines[line].m_tiles = m_lines[last].m_tiles;
            m_lines[line].m_step = m_lines[last].m_step;
            m_lines[line].m_repeat = m_lines[last].m_repeat;
            m_lines[line].m_pixelsPerTile = m_lines[last].m_pixelsPerTile;
            m_lines[line].m_pixels = m_lines[last].m_pixels;
            m_lines[line].m_ratio = m_lines[last].m_ratio;
            m_lines[line].m_offset = m_lines[last].m_offset;
            drawn = last;
        }
        last = drawn;
    }
    m_frameTileX = -1;
    m_frameTileY = -1;
}

// 0x8331b0
int RGE_Diamond_Map::set_area(int x, int y, int width, int height, unsigned char color, int unused, TDrawArea *area)
{
    m_area = area;
    m_ownsArea = 0;
    Panel::set_rect(ui::Rect(x, y, width, height));
    m_backgroundColor = color;
    return 1;
}

// 0x833210
void RGE_Diamond_Map::start_dragging(int x, int y)
{
    short tileX;
    short tileY;
    RGE_Tile *tile;
    if (tile_at(x, y, &tileX, &tileY, &tile) != 0) {
        capture_mouse();
        m_dragging = 1;
        m_player->setViewPosition((float)tileX + 0.5f, (float)tileY + 0.5f, 0);
        if (g_gameScreen != NULL)
            g_gameScreen->m_needsRedraw = 1;
        m_dragX = x;
        m_dragY = y;
    }
}
