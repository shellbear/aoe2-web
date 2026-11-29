// tvw_main.cpp: the game's own main view (tvw_main.h).
//
// Written here: the constructor and the reset of its tables, its drawing
// (slot 15), its scroll keys (slot 68, 0x86c7c0) and smooth scrolling
// (0x86c560, 0x86cf00), its picks (slots 52, 53,
// 61 and 67, the farm under a point 0x86f6b0), the game modes' orders at a
// point and along kept places (0x86cc00, 0x86c670, 0x86c7a0, 0x86fc90,
// 0x86fd50, 0x86fe00), the smooth scroll's stop (0x86fc70) and the editor's
// line of objects (0x86fa90). Not reconstructed yet: its other slots.

#include "tvw_main.h"

#include <math.h>
#include <stdlib.h>

#include "Decomp/Placeholders.h"
#include "engine/core/timesystem.h"
#include "engine/render/drawarea.h"
#include "fpscontrol.h"
#include "game/game.h"
#include "game/settings/hotkeyhandler.h"
#include "game/ui/gamescreen.h"
#include "game/world/worldplayer.h"
#include "m_s_obj.h"
#include "map.h"
#include "stat_obj.h"
#include "terrain.h"
#include "tmap.h"
#include "game/baseworld.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/sound/gamesoundeffectsmanager.h"
#include "masterobject.h"
#include "t_b_obj.h"
#include "tcommand.h"
#include "tmasterobject.h"
#include "engine/render/shape.h"
#include "engine/render/sprite.h"
#include "keptoutofline.h"

// Defined here.

// A scroll of the view forced in a way (0xddfba0, and the way: 0 left, 1
// right, 2 up, 3 down, 0xddfba4): nothing sets them, so they stay 0; while
// set, every scroll key also counts as held.
int g_forcedScroll;
int g_forcedScrollDirection;

// 0x86c480
TRIBE_Main_View::TRIBE_Main_View(Panel *parent, const ui::Rect &rect, bool unk)
    : RGE_Main_View(parent, rect, unk), m_scrollSpeed(), m_scrollStart()
{
    clearTables();
}

// 0x86c560
// The result in a flag set in each branch, as the executable
// keeps it (lever yy, 0.946); left: the executable calls fabs in
// each sign's branch where this build shares one call (layout only).
bool TRIBE_Main_View::rampScrollSpeed(double target, double rate, double *speed, double *start)
{
    bool result = false;
    if (target != 0.0 && *speed != target) {
        result = true;
        double next = target * rate + *speed;
        *speed = next;
        if ((target < 0.0 && next < target) || (target > 0.0 && next > target)) {
            *speed = target;
            *start = target;
        }
    } else if (target == 0.0 && *speed != 0.0) {
        if (*start == 0.0)
            *start = *speed;
        double step = *start * rate;
        if (*speed > 0.0) {
            *speed = *speed - fabs(step);
            if (*speed < 0.0) {
                *speed = 0.0;
                *start = 0.0;
            }
        } else {
            *speed = *speed + fabs(step);
            if (*speed > 0.0) {
                *speed = 0.0;
                *start = 0.0;
            }
        }
        result = true;
    }
    return result;
}

// 0x86c670
void TRIBE_Main_View::addWaypoint(float x, float y)
{
    if (m_waypointCount < 9) {
        m_waypointX[m_waypointCount] = x;
        m_waypointY[m_waypointCount] = y;
        m_waypointCount++;
        addMarker(0xb92, x, y, 0, 0, 0);
    }
}

// 0x86c7a0
void TRIBE_Main_View::cancelWaypointMode()
{
    releaseFollowedObjects();
    g_game->set_game_mode(0, 0);
}

// 0x86c7c0
bool TRIBE_Main_View::isHotKeyHeld(int group, int index, const BYTE *keys)
{
    bool ctrl;
    bool alt;
    bool shift;
    unsigned char key = (unsigned char)g_game->m_hotKeyHandler->getKey(group, index, &ctrl, &alt, &shift);
    if (g_forcedScroll == 0 && keys[key] <= 1)
        return false;
    return true;
}

// 0x86c6d0
// The masters that count as one for a double click: the huskarl and the
// tarkan, and their elite, of the castle (41, 555, 886, 887) and of the
// barracks or the stable (759, 761, 755, 757). The copies' numbers are not
// read. One test of every pair, its result set in one place
// (exact).
bool TRIBE_Main_View::isTwinMaster(short id, short copyId, short otherId, short otherCopyId)
{
    bool twin = false;
    if ((id == 0x29 && otherId == 0x2f7) ||
        (id == 0x2f7 && otherId == 0x29) ||
        (id == 0x22b && otherId == 0x2f9) ||
        (id == 0x2f9 && otherId == 0x22b) ||
        (id == 0x2f3 && otherId == 0x376) ||
        (id == 0x376 && otherId == 0x2f3) ||
        (id == 0x2f5 && otherId == 0x377) ||
        (id == 0x377 && otherId == 0x2f5))
        twin = true;
    return twin;
}

// 0x86c830
// RGE_Main_View's.
int TRIBE_Main_View::orderSelection(int x, int y, int toPlace, short actionType, int mode)
{
    return RGE_Main_View::orderSelection(x, y, toPlace, actionType, mode);
}

// 0x86c840
// Unless the game is watched: a line of the master the game places from
// one tile to another. In a game, the player's villagers sent to build it
// (0x73ef70), and with `single` the mode ends; in the scenario editor
// (program mode 4) the line laid at once, in one piece when it is a
// diagonal, else the longer straight piece first and from the tile after
// its end the rest (0x86fa90). The views' frame of tiles forgotten; 1 when
// a line was made.
int TRIBE_Main_View::placeWall(int x1, int y1, int x2, int y2, int single)
{
    int result = 0;
    if (g_game->world->isWatching())
        return 0;
    short master = g_game->placed_master_id;
    if (g_game->prog_mode.pointer->m_mode == 4) {
        RGE_Master_Static_Object *wall;
        if (master != -1 && (wall = m_player->m_masterObjects[master]) != NULL) {
            int width = abs(x2 - x1);
            int height = abs(y2 - y1);
            if (height == width) {
                placeObjectLine(m_player, wall, x1, y1, x2, y2);
                result = 1;
            } else {
                if (height < width) {
                    placeObjectLine(m_player, wall, x1, y1, x2, y1);
                    if (y2 > y1)
                        placeObjectLine(m_player, wall, x2, y1 + 1, x2, y2);
                    else if (y2 < y1)
                        placeObjectLine(m_player, wall, x2, y1 - 1, x2, y2);
                } else {
                    placeObjectLine(m_player, wall, x1, y1, x1, y2);
                    if (x2 > x1)
                        placeObjectLine(m_player, wall, x1 + 1, y2, x2, y2);
                    else if (x2 < x1)
                        placeObjectLine(m_player, wall, x1 - 1, y2, x2, y2);
                }
                result = 1;
            }
        }
    } else {
        if (master != -1 && m_player->m_masterObjects[master] != NULL
            && m_player->buildWallWithSelection(master, x1, y1, x2, y2))
            result = 1;
        if (single != 0)
            g_game->set_game_mode(0, 0);
    }
    set_selected_area(-1, -1, -1, -1);
    return result;
}

// 0x86c9d0
// Unless the game is watched: outside the game mode 7, RGE_Main_View's.
// In it, the building of the master the game places (+0xcc) put at the
// tile under the point, moved where it stands: when it may stand there the
// mode ends (with `single`, or for a town centre, 0x26d) and the player's
// villagers are sent to build it (0x73ea50); while the mode goes on (shift
// held) the next one gets a random frame of the building's standing sprite
// when it has several (its +0x78 bit 4). A place in the area a treaty keeps
// for another player (11) is told of (the game's notice 0x9b). 1 when the
// building was sent.
char TRIBE_Main_View::placeObject(int x, int y, int single)
{
    if (g_game->world->isWatching())
        return 0;
    if (g_game->game_mode != 7)
        return RGE_Main_View::placeObject(x, y, 1);
    PickResult pick;
    if (pickUnderPoint(0x28, 0, x, y, &pick, NULL, 1) != '3')
        return 0;
    clampToMap(&pick);
    short master = g_game->placed_master_id;
    if (master == -1)
        return 0;
    RGE_Master_Static_Object *building = m_player->m_masterObjects[master];
    if (building == NULL)
        return 0;
    building->adjustPlacement(&pick.x, &pick.y, m_world, 0);
    char blocked = building->checkPlacement(m_player, pick.x, pick.y, NULL, 1, building->m_hillMode, 0, 1, 1, 1, NULL, 0);
    if (blocked == 0) {
        if (single != 0 || master == 0x26d)
            g_game->set_game_mode(0, 0);
        if (!m_player->buildWithSelection(master, pick.x, pick.y, g_game->placed_facing))
            return 0;
        if (g_game->game_mode != 0) {
            RGE_Sprite *sprite = building->m_standingSprite;
            short frame = 0;
            if ((sprite->m_sequenceType & 4) != 0) {
                short count = sprite->m_frameCount;
                frame = (short)(debug_rand(__FILE__, 1400) * count / 0x7fff);
                if (frame >= count)
                    frame = count - 1;
            }
            g_game->setPlacedMaster(master, g_game->placed_ignore_selected, frame);
        }
        return 1;
    }
    if (blocked == 0xb)
        g_game->notify(0x9b, m_player->m_index, building->m_id, building->m_id, 0);
    return 0;
}

// 0x86cc00
int TRIBE_Main_View::FUN_0086cc00(int x, int y)
{
    releaseFollowedObjects();
    if (g_game->world->isWatching()) {
        g_game->set_game_mode(0, 0);
        return 0;
    }
    RGE_Master_Static_Object *master;
    PickResult pick;
    int masterId;
    if (m_player->m_selectedObject != NULL && (masterId = g_game->placed_master_id) != -1 && (master = m_player->m_masterObjects[masterId]) != NULL
        && pickUnderPoint(0x28, 0, x, y, &pick, NULL, 1) == '3') {
        clampToMap(&pick);
        master->adjustPlacement(&pick.x, &pick.y, m_world, 0);
        if (master->checkPlacement(m_player, pick.x, pick.y, NULL, 1, master->m_hillMode, 0, 1, 1, 1,
                            m_player->m_selectedObject, 0)
            == 0) {
            addMarker(0xb91, pick.x, pick.y, 0, -1, 1);
            RGE_Static_Object **units;
            short count;
            if (m_player->findSelectedObjects(&units, &count, -1, 0x33, -1, -1, 0, 0, 0)
                || m_player->findSelectedObjects(&units, &count, -1, -1, 0x6d, -1, 0, 0, 0))
                static_cast<TRIBE_Command *>(m_world->m_commands)
                    ->sendUnitOrder(units, count, 2, 0, NULL, pick.x, pick.y, -1);
            g_game->set_game_mode(0, 0);
            return 1;
        }
    }
    g_game->set_game_mode(0, 0);
    return 0;
}

// 0x86ce10
// The scenario editor's drag (RGE_View's); then, when a tile lies under the
// second point, in the game mode 0x7c with `apply` set the eraser drawn
// along the line from the last tile to it (the game's +0xd4 its width, the
// sub-mode's low byte the master class), and that tile kept as the last.
// TODO(decomp): the first point's tile is looked up again and not used.
int TRIBE_Main_View::applyEditorBrush(int x1, int y1, int x2, int y2, int apply)
{
    if (RGE_View::applyEditorBrush(x1, y1, x2, y2, apply) == 0)
        return 0;
    PickResult pick;
    if (pickAtPoint(0x28, 0, x2, y2, &pick, NULL) != '3')
        return 0;
    int tileX = (int)pick.x;
    int tileY = (int)pick.y;
    pickAtPoint(0x28, 0, x1, y1, &pick, NULL);
    if (g_game->game_mode == 0x7c && apply != 0)
        static_cast<TRIBE_Map *>(m_map)->eraseObjectsLine(m_lastBrushTile[0], m_lastBrushTile[1], tileX, tileY, g_game->brush_size,
                                                         (unsigned char)g_game->sub_game_mode);
    m_lastBrushTile[0] = tileX;
    m_lastBrushTile[1] = tileY;
    return 1;
}

// 0x86cf00
// The way is turned to the map's diamond: (x - y, x + y) on the player's
// view.
bool TRIBE_Main_View::scrollBy(float x, float y, bool reset)
{
    RGE_Prog_Info *info = g_game->prog_info;
    double frameTime = g_fpsControl->m_drawing ? g_fpsControl->m_lastFrameTime : g_fpsControl->m_lastFrameInterval;
    double scaled = (double)g_registryOptions->getNumberOption(0xc) * frameTime;
    double speed = info->maxScrollStep < scaled ? info->maxScrollStep : scaled;
    double dx = (double)x * speed;
    double dy = (double)y * speed;
    if (y != 0.0) {
        if (x != 0.0) {
            dx = dx * 0.8944;
            dy = dy * 0.8944;
        } else {
            dy = dy * 2.0;
        }
    }
    int smoothing = g_registryOptions->getNumberOption(0x12);
    smoothing = smoothing < 0xff ? smoothing : 0xff;
    if (smoothing > 0) {
        double rate = (double)(0xff - smoothing) / 255.0 * (0.19 - 0.04) + 0.04;
        if (!m_scrollReached[0])
            m_scrollReached[0] = rampScrollSpeed(dx, rate, &m_scrollSpeed[0], &m_scrollStart[0]);
        if (!m_scrollReached[1])
            m_scrollReached[1] = rampScrollSpeed(dy, rate, &m_scrollSpeed[1], &m_scrollStart[1]);
        m_player->setViewPosition((float)(m_scrollSpeed[0] - m_scrollSpeed[1]) + m_player->m_viewX,
                                  (float)(m_scrollSpeed[0] + m_scrollSpeed[1]) + m_player->m_viewY, 0);
        if (reset) {
            m_scrollReached[0] = false;
            m_scrollReached[1] = false;
        }
    } else {
        m_player->setViewPosition((float)(dx - dy) + m_player->m_viewX, (float)(dy + dx) + m_player->m_viewY, 0);
    }
    return speed > 0.0;
}

// 0x86d150
void TRIBE_Main_View::draw()
{
    if (m_renderArea != NULL) {
        RGE_Main_View::draw();
        if (g_game->game_mode == 0x7c)
            updateBrushArea();
    }
}

// 0x86d180
// While a wall is placed (the game mode 0x15): its pieces drawn along the
// frame dragged on the map (or at the tile under the pointer, kept inside
// the map, when there is none), clipped to the view. A diagonal frame is
// drawn as a diagonal (facets 3 and 4 between the two ends, 2); otherwise
// as a straight run along the longer side, from the first corner (facet 0
// across, 1 down; 2 at the corners' rows or columns), and a shorter run
// that turns at the second corner's row or column, drawn first when it
// lies before the first corner.
// TODO(decomp): the clip rectangle is left set when the pointer is off
// the view or over no tile; kept.
// Same 0.91 (order 0.61): the same calls and tests; the compiler lays the
// branches and their loops out in another order and keeps other values in
// registers.
// The column's pieces drawn by a call per branch (0.918).
void TRIBE_Main_View::drawWallPreview()
{
    short placed = g_game->placed_master_id;
    if (placed == -1)
        return;
    RGE_Master_Static_Object *master = m_player->m_masterObjects[placed];
    if (master == NULL)
        return;
    RECT rect;
    SetRect(&rect, m_rect.x, m_rect.y, m_rect.x + m_rect.width, m_rect.y + m_rect.height);
    RECT view = rect;
    m_renderArea->SetClipRect(&rect);
    int x1, y1, x2, y2;
    if (get_selected_area(&x1, &y1, &x2, &y2, 0) == 0) {
        POINT pointer;
        g_game->getCursorInWindow(&pointer);
        if (!is_inside(pointer.x, pointer.y, true))
            return;
        PickResult pick;
        if (pickUnderPoint(0x28, 0, pointer.x - view.left, pointer.y - view.top, &pick, NULL, 1) != '3')
            return;
        clampToMap(&pick);
        y1 = y2 = (int)pick.y;
        x1 = x2 = (int)pick.x;
    }
    int columnX = -1;
    int columnStart = 0;
    int columnEnd = 0;
    int rowY = -1;
    int rowStart = 0;
    int rowEnd = 0;
    if (y1 == y2 && x1 == x2) {
        drawWallPiece(x1, y1, master, 2);
    } else {
        int width = abs(x2 - x1);
        int height = abs(y2 - y1);
        if (height == width) {
            if (x2 < x1) {
                if (y2 < y1) {
                    drawWallPiece(x2, y2, master, 2);
                    for (int x = x2 + 1, y = y2 + 1; x < x1; x++, y++)
                        drawWallPiece(x, y, master, 3);
                    drawWallPiece(x1, y1, master, 2);
                } else {
                    drawWallPiece(x1, y1, master, 2);
                    for (int x = x1 - 1, y = y1 + 1; x > x2; x--, y++)
                        drawWallPiece(x, y, master, 4);
                    drawWallPiece(x2, y2, master, 2);
                }
            } else if (y1 > y2) {
                drawWallPiece(x2, y2, master, 2);
                for (int x = x2 - 1, y = y2 + 1; x > x1; x--, y++)
                    drawWallPiece(x, y, master, 4);
                drawWallPiece(x1, y1, master, 2);
            } else {
                drawWallPiece(x1, y1, master, 2);
                for (int x = x1 + 1, y = y1 + 1; x < x2; x++, y++)
                    drawWallPiece(x, y, master, 3);
                drawWallPiece(x2, y2, master, 2);
            }
        } else if (height < width) {
            int left;
            int right;
            if (x2 > x1) {
                left = x1;
                right = x2;
            } else {
                right = x1;
                left = x2;
            }
            if (y2 > y1) {
                columnX = x2;
                columnStart = y1 + 1;
                columnEnd = y2;
            } else if (y2 < y1) {
                columnX = x2;
                columnStart = y2;
                columnEnd = y1 - 1;
            }
            if (columnX != -1 && columnStart <= y1) {
                for (int y = columnStart; y <= columnEnd; y++)
                    drawWallPiece(columnX, y, master, y == y1 || y == y2 ? 2 : 1);
                for (int x = right; x >= left; x--)
                    drawWallPiece(x, y1, master, x == x1 || x == x2 ? 2 : 0);
            } else {
                for (int x = right; x >= left; x--)
                    drawWallPiece(x, y1, master, x == x1 || x == x2 ? 2 : 0);
                if (columnX != -1) {
                    for (int y = columnStart; y <= columnEnd; y++) {
                        if (y == y1 || y == y2)
                            drawWallPiece(columnX, y, master, 2);
                        else
                            drawWallPiece(columnX, y, master, 1);
                    }
                }
            }
        } else {
            int top;
            int bottom;
            if (y2 > y1) {
                bottom = y2;
                top = y1;
            } else {
                top = y2;
                bottom = y1;
            }
            if (x2 > x1) {
                rowY = y2;
                rowStart = x2;
                rowEnd = x1 + 1;
            } else if (x1 > x2) {
                rowY = y2;
                rowStart = x1 - 1;
                rowEnd = x2;
            }
            if (rowY != -1 && rowStart >= x1) {
                for (int x = rowStart; x >= rowEnd; x--)
                    drawWallPiece(x, rowY, master, x == x1 || x == x2 ? 2 : 0);
                for (int y = top; y <= bottom; y++)
                    drawWallPiece(x1, y, master, y == y1 || y == y2 ? 2 : 1);
            } else {
                for (int y = top; y <= bottom; y++)
                    drawWallPiece(x1, y, master, y == y1 || y == y2 ? 2 : 1);
                if (rowY != -1) {
                    for (int x = rowStart; x >= rowEnd; x--)
                        drawWallPiece(x, rowY, master, x == x1 || x == x2 ? 2 : 0);
                }
            }
        }
    }
    m_renderArea->SetClipRect((const RECT *)NULL);
}

// 0x86d720
// While a building is placed: RGE_View's preview, then its annexes drawn
// around it, each at its place from the building (in tiles, turned into the
// view's pixels), tinted as the building is (5 where it can stand, else the
// red of the world's facing).
void TRIBE_Main_View::drawBuildingPreview()
{
    RGE_View::drawBuildingPreview();
    RECT rect;
    SetRect(&rect, m_rect.x, m_rect.y, m_rect.x + m_rect.width, m_rect.y + m_rect.height);
    short placed = g_game->placed_master_id;
    if (placed == -1)
        return;
    TRIBE_Master_Building_Object *master =
        (TRIBE_Master_Building_Object *)g_game->getViewedPlayer()->m_masterObjects[placed];
    if (master == NULL || master->m_masterType != 'P')
        return;
    short *annex = master->m_annexUnits;
    for (int i = 0; i < 4; i++) {
        if (master->m_annexUnits[i] != -1)
            break;
    }
    POINT pointer;
    g_game->getCursorInWindow(&pointer);
    PickResult pick;
    if (pointer.x < rect.left || pointer.x > rect.right || pointer.y < rect.top || pointer.y > rect.bottom ||
        pickAtPoint(0x28, 0, pointer.x - rect.left, pointer.y - rect.top, &pick, NULL) != '3')
        return;
    master->adjustPlacement(&pick.x, &pick.y, m_world, 1);
    int screenX;
    int screenY;
    if (tile_screen_position((short)pick.x, (short)pick.y, &screenX, &screenY, 1) == 0)
        return;
    short x1, y1, x2, y2, x3, y3, x4, y4;
    master->getOutlineCorners(m_world, pick.x, pick.y, &x1, &y1, &x2, &y2, &x3, &y3, &x4, &y4);
    short blocked = (unsigned char)master->checkPlacement(g_game->getViewedPlayer(), pick.x, pick.y, NULL, 1,
                                                   master->m_hillMode, 0, 1, 1, 1, NULL, 0);
    g_shapeDrawFlags = 1;
    if (blocked == 0) {
        g_shapeDrawFlags = 5;
    } else {
        unsigned int facing = ((unsigned int)m_world->m_worldTime >> 7) & 7;
        g_shapeDrawFlags = (facing < 4 ? facing + 0x24 : 0x2c - facing) << 4 | 9;
    }
    screenX += (x1 - x3) / 2 + x3;
    screenY += (y2 - y4) / 2 + y4;
    float *offset = master->m_annexMisplacementY;
    for (int i = 4; i != 0; i--) {
        if (*annex != -1) {
            RGE_Master_Static_Object *part = g_game->getViewedPlayer()->m_masterObjects[*annex];
            if (part != NULL && part->m_standingSprite != NULL) {
                short partX = (short)((float)m_tileHalfWidth * offset[-4] + (float)screenX +
                                      (float)m_tileHalfWidth * *offset);
                short partY = (short)((float)screenY - (float)m_tileHalfHeight * offset[-4] +
                                      (float)m_tileHalfHeight * *offset);
                g_shapeDrawUnk1 = partY;
                part->drawPlacement(m_renderArea, partX, partY, g_game->getViewedPlayer()->m_displayColor, 0, 0, 0, 0);
            }
        }
        annex++;
        offset++;
    }
    g_shapeDrawFlags = 0;
}

// 0x86da80
// One piece of a wall being placed at a tile (x, y), when the tile is on
// the view: tinted as a building being placed is (5 where the master can
// stand for the player, else the red of the world's facing), and drawn
// when the master has a standing sprite, its facet `facet` + 1, its frame
// 0, in the viewed player's colour.
void TRIBE_Main_View::drawWallPiece(int x, int y, RGE_Master_Static_Object *master, int facet)
{
    int screenX;
    int screenY;
    if (tile_screen_position(x, y, &screenX, &screenY, 0) != 0) {
        short x1, y1, x2, y2, x3, y3, x4, y4;
        master->getOutlineCorners(m_world, (float)x + 0.5f, (float)y + 0.5f, &x1, &y1, &x2, &y2, &x3, &y3, &x4,
                                  &y4);
        if (master->checkPlacement(m_player, (float)x + 0.5f, (float)y + 0.5f, NULL, 1, master->m_hillMode, 0, 1, 1, 1,
                            NULL, 0) == 0) {
            g_shapeDrawFlags = 5;
        } else {
            unsigned int facing = ((unsigned int)m_world->m_worldTime >> 7) & 7;
            g_shapeDrawFlags = (facing < 4 ? facing + 0x24 : 0x2c - facing) << 4 | 9;
        }
        if (master->m_standingSprite != NULL) {
            screenX += (x1 - x3) / 2 + x3;
            screenY += (y2 - y4) / 2 + y4;
            g_shapeDrawUnk1 = screenY;
            master->drawPlacement(m_renderArea, screenX, screenY, g_game->getViewedPlayer()->m_displayColor, facet + 1, 0,
                             0, 0);
        }
    }
    g_shapeDrawFlags = 0;
}

// 0x86dc20
// The view scrolled by the hot keys of group 2 (0 to 3: left, right, up,
// down) while the game's screen allows it, a game of the main modes is on
// and the view and the window have the focus: by the time since the last
// move, at most the options' speed (twice that down), unless the frame
// control scrolls smoothly.
// Returns 1 when the view moved.
int TRIBE_Main_View::keyScroll()
{
    if (g_gameScreen->canTakeOrders()
        && (g_game->prog_mode.pointer->m_mode == 1 || g_game->prog_mode.pointer->m_mode == 3
            || g_game->prog_mode.pointer->m_mode == 4 || g_game->prog_mode.pointer->m_mode == 2)
        && get_focus() && m_renderArea->m_window == GetForegroundWindow()) {
        BYTE keys[256];
        GetKeyboardState(keys);
        int moved = 0;
        setScrollX(0);
        setScrollY(0);
        RGE_Prog_Info *info = g_game->prog_info;
        if (m_player != NULL) {
            if (isHotKeyHeld(2, 0, keys))
                setScrollX(-1);
            else if (isHotKeyHeld(2, 1, keys))
                setScrollX(1);
            if (isHotKeyHeld(2, 2, keys))
                setScrollY(-1);
            else if (isHotKeyHeld(2, 3, keys))
                setScrollY(1);
            if (g_forcedScroll != 0) {
                switch (g_forcedScrollDirection) {
                case 0:
                    setScrollX(-1);
                    break;
                case 1:
                    setScrollX(1);
                    break;
                case 2:
                    setScrollY(-1);
                    break;
                case 3:
                    setScrollY(1);
                    break;
                }
            }
            if ((m_scrollX != 0 || m_scrollY != 0) && !g_fpsControl->unk_0x100) {
                unsigned int now = TimeSystem::GetMilliseconds();
                unsigned int elapsed = now - m_lastKeyScrollTime;
                double step;
                if (m_keyScrolling == 0) {
                    setKeyScrolling(1);
                    step = 1.0;
                } else {
                    if (elapsed == 0)
                        goto done;
                    step = (float)g_registryOptions->getNumberOption(12) * (float)elapsed * 0.001f;
                }
                double speed = info->maxScrollStep;
                if (step > speed)
                    step = speed;
                if (step > 0.0) {
                    double stepDown = step * 2.0;
                    if (stepDown > speed)
                        stepDown = speed;
                    if (m_scrollX == -1)
                        m_player->setViewPosition(m_player->m_viewX - step, m_player->m_viewY - step, 0);
                    else if (m_scrollX == 1)
                        m_player->setViewPosition(m_player->m_viewX + step, m_player->m_viewY + step, 0);
                    if (m_scrollY == -1)
                        m_player->setViewPosition(m_player->m_viewX + stepDown, m_player->m_viewY - stepDown, 0);
                    else if (m_scrollY == 1)
                        m_player->setViewPosition(m_player->m_viewX - stepDown, m_player->m_viewY + stepDown, 0);
                    moved = 1;
                    m_lastKeyScrollTime = now;
                }
            }
        }
    done:
        if (m_scrollX == 0 && m_scrollY == 0)
            setKeyScrolling(0);
        return moved;
    }
    setKeyScrolling(0);
    return 0;
}

// 0x86dfd0
// Only in the program modes 1 to 4: the game's own handling first
// (0x86e330), RGE_Main_View's when it does not take it.
int TRIBE_Main_View::mouse_right_up_action(int x, int y, int control, int shift)
{
    int mode = g_game->prog_mode.pointer->m_mode;
    if (mode != 1 && mode != 3 && mode != 4 && mode != 2)
        return 0;
    int result = commandMode(1, x, y, control, shift);
    if (result == 0)
        result = RGE_Main_View::mouse_right_up_action(x, y, control, shift);
    return result;
}

// 0x86e030
// The view scrolled one step in a direction (0 left, 1 right, 2 up, 3
// down; the mouse wheel's, game/ui/gamescreen.cpp) while the game's screen
// allows it, a game of the main modes is on and the window and the view
// have the focus; 1 when it moved. The step: a tile the first time, then
// the time since the last move over the option 12, its fraction from a
// half kept as a half, at most the options' speed (twice that up and
// down). The steps made a double before the whole part is taken
// (cvttsd2si, as the executable converts): 0.990.
int TRIBE_Main_View::scrollOneStep(int direction)
{
    if (!g_gameScreen->canTakeOrders()
        || (g_game->prog_mode.pointer->m_mode != 1 && g_game->prog_mode.pointer->m_mode != 3
            && g_game->prog_mode.pointer->m_mode != 4 && g_game->prog_mode.pointer->m_mode != 2)
        || m_renderArea->m_window != GetForegroundWindow() || !get_focus()) {
        setKeyScrolling(0);
        return 0;
    }
    int moved = 0;
    RGE_Prog_Info *info = g_game->prog_info;
    if (m_player != NULL) {
        switch (direction) {
        case 0:
            setScrollX(-1);
            break;
        case 1:
            setScrollX(1);
            break;
        case 2:
            setScrollY(-1);
            break;
        case 3:
            setScrollY(1);
            break;
        }
        if ((m_scrollX != 0 || m_scrollY != 0) && !g_fpsControl->unk_0x100) {
            unsigned int now = TimeSystem::GetMilliseconds();
            unsigned int elapsed = now - m_lastKeyScrollTime;
            double step;
            if (m_keyScrolling == 0) {
                setKeyScrolling(1);
                step = 1.0;
            } else {
                float steps = (float)elapsed / (float)g_registryOptions->getNumberOption(12);
                double exact = steps;
                double whole = (double)(int)exact;
                step = (exact - whole < 0.5 ? 0.0 : 0.5) + whole;
            }
            double speed = info->maxScrollStep;
            if (step > speed)
                step = speed;
            if (step > 0.0) {
                double stepDown = step * 2.0;
                if (stepDown > speed)
                    stepDown = speed;
                if (m_scrollX == -1)
                    m_player->setViewPosition(m_player->m_viewX - step, m_player->m_viewY - step, 0);
                else if (m_scrollX == 1)
                    m_player->setViewPosition(m_player->m_viewX + step, m_player->m_viewY + step, 0);
                if (m_scrollY == -1)
                    m_player->setViewPosition(m_player->m_viewX + stepDown, m_player->m_viewY - stepDown, 0);
                else if (m_scrollY == 1)
                    m_player->setViewPosition(m_player->m_viewX - stepDown, m_player->m_viewY + stepDown, 0);
                m_lastKeyScrollTime = now;
                moved = 1;
            }
        }
    }
    if (m_scrollX == 0 && m_scrollY == 0)
        setKeyScrolling(0);
    return moved;
}

// 0x86e330
// Only in the program modes 1 to 4 and while the main view may scroll. By
// the game mode (the command button's): the mouse let go, and unless the
// button went down elsewhere the followed objects too; then an order of
// the selection to the tile under the point (0x64: its units told first
// of a place too close or out of reach, 0xbfb and 0xbfc; 0x69, 0x7d; 0x6c,
// the player's slot 59; 0x82, 0x83: an unload of the selection, 0x83 of
// the sub-mode's kind; 0x84 to 0x87: the selected object's unload of kinds
// 3 to 6) with a marker there, or on the object slot 67 finds there for an
// action (0x66: 0x69, 0x65: 0x68, 0x67: 7 through slot 63; 0x6e, 0x68, 0x6b,
// 0x6a, 0x71 through the player's orders) that flashes 1.5 s; the gather
// point (0x6f) of the selected building on the object the unit it trains
// would act on (or the building itself), else on the tile, with the flag
// put there and the sound 0x1a; a flare (0x88). A failed order plays the
// sound 3; most modes end (the game mode 0). Returns 1 when a mode took
// the point, 0 otherwise.
// Score 0.878: the calls, their arguments, the tests and the stores follow
// the executable case by case; it shares the tails the source repeats
// differently (one call of slot 63 for the modes 0x65 to 0x67, one flash
// per mode, one epilogue for the returns of 1), and the frame differs.
// The unload's last two arguments picked by ternaries
// in one call, as the executable pushes them (pushjmp: 0.890).
int TRIBE_Main_View::commandMode(int unused, int x, int y, int control, int shift)
{
    int mode = g_game->prog_mode.pointer->m_mode;
    if (mode != 1 && mode != 3 && mode != 4 && mode != 2)
        return 0;
    if (!g_gameScreen->canTakeOrders())
        return 0;
    int gameMode = g_game->game_mode;
    PickResult pick;
    RGE_Static_Object *target;
    bool sent;
    switch (gameMode) {
    case 7:
        if (g_game->sub_game_mode != 0x65)
            return 0;
    case 0x70:
        release_mouse();
        FUN_0086cc00(x, y);
        return 1;
    case 0x64:
        g_game->set_game_mode(0, 0);
        release_mouse();
        if (m_mouseAction < 1)
            return 1;
        releaseFollowedObjects();
        if (pickUnderPoint(0x28, 0, x, y, &pick, NULL, 1) == '3') {
            clampToMap(&pick);
            for (int i = 0; i < m_player->m_selectionCount; i++) {
                RGE_Static_Object *unit = m_player->m_selection[i];
                if (unit == NULL || unit->m_master->m_masterType < 0x46 || unit->getUnitAI() == NULL)
                    continue;
                RGE_Master_Combat_Object *master = static_cast<RGE_Master_Combat_Object *>(unit->m_master);
                float y2 = pick.y;
                float dx = (float)fabs((double)(pick.x - unit->m_x));
                float dy = (float)fabs((double)(y2 - unit->m_y));
                dx -= unit->m_master->m_radiusX;
                dy -= unit->m_master->m_radiusY;
                float edgeX = 0.0f > dx ? 0.0f : dx;
                float edgeY = 0.0f > dy ? 0.0f : dy;
                float distance = edgeY * edgeY + edgeX * edgeX;
                if (distance < master->m_minRange * master->m_minRange) {
                    g_game->showPlayerMessage(0xbfb, WorldPlayerIndexIncludingGaia(m_player->m_index));
                    break;
                }
                if (distance > master->m_maxRange * master->m_maxRange && unit->getSpeed() == 0.0f) {
                    g_game->showPlayerMessage(0xbfc, WorldPlayerIndexIncludingGaia(m_player->m_index));
                    break;
                }
            }
            if (m_player->attackGroundWithSelection(pick.x, pick.y)) {
                addMarker(0xb91, pick.x, pick.y, 0, -1, 1);
                return 1;
            }
        }
        g_gameSoundEffectsManager->cueSound(3, 0, 0);
        return 1;
    case 0x66:
        release_mouse();
        if (m_mouseAction < 1)
            return 1;
        releaseFollowedObjects();
        if (orderSelection(x, y, 0, 0x69, 0) == 0)
            goto failed;
        goto done;
    case 0x65:
        release_mouse();
        if (m_mouseAction < 1)
            return 1;
        releaseFollowedObjects();
        if (orderSelection(x, y, 0, 0x68, 0) == 0)
            goto failed;
        goto done;
    case 0x67:
        release_mouse();
        if (m_mouseAction < 1)
            return 1;
        releaseFollowedObjects();
        if (orderSelection(x, y, 0, 7, 0) == 0)
            goto failed;
        goto done;
    case 0x6e:
        release_mouse();
        if (m_mouseAction < 1)
            return 1;
        releaseFollowedObjects();
        target = findSelectionTarget(x, y, NULL, -1, 0, NULL, NULL, 0);
        if (target == NULL || !m_player->FUN_0073f140(target))
            goto failed;
        flashObject(target->m_master->m_masterType == 0x50
                            && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL
                        ? static_cast<TRIBE_Building_Object *>(target)->m_headBuilding->m_id
                        : target->m_id,
                    1500, 2, 2);
        goto done;
    case 0x68:
        release_mouse();
        if (m_mouseAction < 1)
            return 1;
        releaseFollowedObjects();
        target = findSelectionTarget(x, y, NULL, 0x6a, 0, NULL, NULL, 0);
        if (target == NULL || !m_player->repairWithSelection(target))
            goto failed;
        flashObject(target->m_master->m_masterType == 0x50
                            && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL
                        ? static_cast<TRIBE_Building_Object *>(target)->m_headBuilding->m_id
                        : target->m_id,
                    1500, 2, 2);
        goto done;
    case 0x71:
        release_mouse();
        if (m_mouseAction < 1)
            return 1;
        releaseFollowedObjects();
        target = findSelectionTarget(x, y, NULL, 3, 0, NULL, NULL, 0);
        if (target == NULL)
            goto failed;
        if (target->m_master->m_masterType == 0x50 && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
            target = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding;
        if (!m_player->FUN_0073ec70(target))
            goto failed;
        flashObject(target->m_id, 1500, 2, 2);
        goto done;
    case 0x69:
    case 0x7d:
        release_mouse();
        if (m_mouseAction < 1)
            return 1;
        releaseFollowedObjects();
        if (pickUnderPoint(0x28, 0, x, y, &pick, NULL, 1) != '3')
            goto failed;
        clampToMap(&pick);
        sent = m_player->unloadSelection(pick.x, pick.y);
    marked:
        if (!sent)
            goto failed;
        addMarker(0xb91, pick.x, pick.y, 0, -1, 1);
        goto done;
    case 0x6c:
        release_mouse();
        if (m_mouseAction < 1)
            return 1;
        releaseFollowedObjects();
        if (pickUnderPoint(0x28, 0, x, y, &pick, NULL, 1) != '3')
            goto failed;
        clampToMap(&pick);
        sent = m_player->scoutWithSelection(pick.x, pick.y);
        goto marked;
    case 0x82:
    case 0x83: {
        release_mouse();
        if (m_mouseAction < 1)
            return 1;
        releaseFollowedObjects();
        if (pickUnderPoint(0x28, 0, x, y, &pick, NULL, 1) != '3')
            goto failed;
        clampToMap(&pick);
        RGE_Static_Object **units;
        short count;
        if (!m_player->findSelectedObjects(&units, &count, -1, -1, -1, -1, 0, gameMode == 0x83, 0))
            goto failed;
        static_cast<TRIBE_Command *>(m_world->m_commands)
            ->sendUnload(units, count, pick.x, pick.y, gameMode == 0x83 ? 1 : 0,
                         gameMode == 0x83 ? g_game->sub_game_mode : -1);
        addMarker(0xb91, pick.x, pick.y, 0, -1, 1);
        goto done;
    }
    case 0x84:
    case 0x85:
    case 0x86:
    case 0x87:
        release_mouse();
        if (m_mouseAction >= 1) {
            releaseFollowedObjects();
            if (m_player->m_selectedObject != NULL && pickUnderPoint(0x28, 0, x, y, &pick, NULL, 1) == '3') {
                clampToMap(&pick);
                char kind = 0;
                switch (gameMode) {
                case 0x84:
                    kind = 3;
                    break;
                case 0x85:
                    kind = 4;
                    break;
                case 0x86:
                    kind = 5;
                    break;
                case 0x87:
                    kind = 6;
                    break;
                }
                static_cast<TRIBE_Command *>(m_world->m_commands)
                    ->sendUnload(&m_player->m_selectedObject, 1, pick.x, pick.y, kind, g_game->sub_game_mode);
                addMarker(0xb91, pick.x, pick.y, 0, -1, 1);
            } else {
                g_gameSoundEffectsManager->cueSound(3, 0, 0);
            }
        }
        g_game->set_game_mode(0, 0);
        return 1;
    case 0x6b:
        release_mouse();
        if (m_mouseAction < 1)
            return 1;
        releaseFollowedObjects();
        target = findSelectionTarget(x, y, NULL, 0xd, 0, NULL, NULL, 0);
        if (target == NULL || !m_player->guardWithSelection(target))
            goto failed;
        flashObject(target->m_master->m_masterType == 0x50
                            && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL
                        ? static_cast<TRIBE_Building_Object *>(target)->m_headBuilding->m_id
                        : target->m_id,
                    1500, 2, 2);
        goto done;
    case 0x6a:
        release_mouse();
        if (m_mouseAction < 1)
            return 1;
        releaseFollowedObjects();
        target = findSelectionTarget(x, y, NULL, 2, 1, NULL, NULL, 0);
        if (target == NULL || !m_player->followWithSelection(target))
            goto failed;
        flashObject(target->m_master->m_masterType == 0x50
                            && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL
                        ? static_cast<TRIBE_Building_Object *>(target)->m_headBuilding->m_id
                        : target->m_id,
                    1500, 2, 2);
        goto done;
    case 0x89:
        release_mouse();
        if (m_mouseAction < 1)
            return 1;
        if (pickUnderPoint(0x29, 0, x, y, &pick, NULL, 1) == '4' && m_player->isEnemyOf(pick.object->m_owner)
            && pick.object->m_state <= 2) {
            orderAttackMoveOnObject(pick.object);
            return 1;
        }
        if (shift != 0 && m_waypointCount < 9)
            goto kept;
        if (pickUnderPoint(0x28, 0, x, y, &pick, NULL, 1) == '3') {
            clampToMap(&pick);
            orderAttackMove(pick.x, pick.y);
            return 1;
        }
        goto noTile;
    case 0x6d:
        release_mouse();
        if (m_mouseAction < 1)
            return 1;
        if (shift != 0 && m_waypointCount < 9) {
        kept:
            if (pickUnderPoint(0x28, 0, x, y, &pick, NULL, 1) != '3') {
                g_gameSoundEffectsManager->cueSound(3, 0, 0);
                return 1;
            }
            clampToMap(&pick);
            addWaypoint(pick.x, pick.y);
            return 1;
        }
        if (pickUnderPoint(0x28, 0, x, y, &pick, NULL, 1) == '3') {
            clampToMap(&pick);
            orderPatrol(pick.x, pick.y);
            return 1;
        }
    noTile:
        g_gameSoundEffectsManager->cueSound(3, 0, 0);
        cancelWaypointMode();
        return 1;
    case 0x6f: {
        release_mouse();
        if (m_mouseAction < 1)
            return 1;
        RGE_Static_Object *building = m_player->m_selectedObject;
        if (building == NULL)
            return 1;
        // The unit the building trains, as whose target the gather point is
        // found (a dock's three ships in turn).
        RGE_Master_Static_Object *second = NULL;
        RGE_Master_Static_Object *third = NULL;
        RGE_Master_Static_Object *unit;
        switch (building->m_master->m_id) {
        case 0x6d:
            unit = m_player->m_masterObjects[0x53];
            break;
        case 0x2d:
            second = m_player->m_masterObjects[0x15];
            unit = m_player->m_masterObjects[0xd];
            third = m_player->m_masterObjects[0x11];
            break;
        case 0x68:
            unit = m_player->m_masterObjects[0x7d];
            break;
        case 0x65:
            unit = m_player->m_masterObjects[0x1c0];
            break;
        case 0x57:
            unit = m_player->m_masterObjects[4];
            break;
        case 0x31:
            unit = m_player->m_masterObjects[0x23];
            break;
        case 0x52:
            unit = m_player->m_masterObjects[8];
            break;
        case 0x54:
            unit = m_player->m_masterObjects[0x80];
            break;
        case 0xc:
            unit = m_player->m_masterObjects[0x4a];
            break;
        default:
            unit = m_player->m_masterObjects[0x4a];
            break;
        }
        int taskFlag;
        target = findSelectionTarget(x, y, &taskFlag, -1, 0, unit, building, 1);
        if (target == NULL && second != NULL) {
            target = findSelectionTarget(x, y, &taskFlag, -1, 0, second, m_player->m_selectedObject, 1);
            if (target == NULL && third != NULL)
                target = findSelectionTarget(x, y, &taskFlag, -1, 0, third, m_player->m_selectedObject, 1);
        }
        if (target != NULL) {
            if (target->m_master->m_masterType == 0x50 && static_cast<TRIBE_Building_Object *>(target)->m_headBuilding != NULL)
                target = static_cast<TRIBE_Building_Object *>(target)->m_headBuilding;
        } else {
            // The building itself, when it is under the point.
            int count = findObjectsNearPoint(x, y, 10, 0x1e, 0xf, 4, 1);
            if (count > 0) {
                int selectedId = m_player->m_selectedObject->m_id;
                PickCandidate *found = g_pickedObjects;
                for (int i = 0; i < count; i++, found++) {
                    int id = found->id;
                    RGE_Static_Object *object = m_world->getObject(id);
                    if (object != NULL && object->m_master->m_masterType == 0x50
                        && static_cast<TRIBE_Building_Object *>(object)->m_headBuilding != NULL)
                        id = static_cast<TRIBE_Building_Object *>(object)->m_headBuilding->m_id;
                    if (id == selectedId) {
                        if (g_pickedObjects[i].pickClass == 1 || g_pickedObjects[i].pickClass == 2)
                            target = m_player->m_selectedObject;
                        break;
                    }
                }
            }
        }
        // TODO(decomp): with a target the pick is not made, and the place
        // clamped below is whatever the frame held (it is then not used).
        if (target == NULL && pickUnderPoint(0x28, 0, x, y, &pick, NULL, 1) != '3')
            goto done;
        clampToMap(&pick);
        RGE_Static_Object **units;
        short count;
        if (!m_player->findSelectedObjects(&units, &count, 3, -1, -1, -1, 0, 0, 0))
            goto failed;
        if (target != NULL && taskFlag != 0 && target->getSpeed() > 0.0f) {
            pick.x = target->m_x;
            pick.y = target->m_y;
            target = NULL;
        }
        TRIBE_Command *command = static_cast<TRIBE_Command *>(m_world->m_commands);
        if (target != NULL) {
            command->sendSetGatherPoint(units, count, target->m_id, target->m_x, target->m_y);
            flashObject(target->m_id, 1500, 2, 2);
            if (g_gatherPointFlag != NULL) {
                m_world->m_particleSystem->moveParticle(g_gatherPointFlag, target->m_x, target->m_y, target->m_z);
                m_world->m_particleSystem->setParticleShown(g_gatherPointFlag, 1);
            }
        } else {
            command->sendSetGatherPoint(units, count, -1, pick.x, pick.y);
            addMarker(0xb91, pick.x, pick.y, 0, -1, 1);
            if (g_gatherPointFlag != NULL) {
                m_world->m_particleSystem->moveParticle(g_gatherPointFlag, pick.x, pick.y, -1.0f);
                m_world->m_particleSystem->setParticleShown(g_gatherPointFlag, 1);
            }
        }
        g_gameSoundEffectsManager->cueSound(0x1a, 0, 0);
        goto done;
    }
    case 0x88:
        release_mouse();
        if (m_mouseAction < 1)
            return 1;
        releaseFollowedObjects();
        if (pickUnderPoint(0x28, 0, x, y, &pick, NULL, 1) != '3')
            goto failed;
        clampToMap(&pick);
        static_cast<TRIBE_Command *>(m_world->m_commands)
            ->sendFlare(WorldPlayerIndexIncludingGaia(m_player->m_index), g_commHandler->getLocalPlayerNumber(),
                           -1, pick.x, pick.y);
        addMarker(0xb91, pick.x, pick.y, 0, -1, 1);
        goto done;
    default:
        return 0;
    }
failed:
    g_gameSoundEffectsManager->cueSound(3, 0, 0);
done:
    g_game->set_game_mode(0, 0);
    return 1;
}

// 0x86f3f0
// Out of the game modes, a double click on one of the player's units
// (selection level 3 or 4; not a wall, class 0x1b): the selection emptied
// unless Control or Shift is held, then the unit, and each of the player's
// objects drawn in the last frame (not hatched) of the same master, copy,
// unit level (when the unit's is 3) or twin master, added; the unit last.
// In the game mode 5 the parent is told (action 0) and the game mode ends.
int TRIBE_Main_View::mouse_left_dbl_click_action(int x, int y, int control, int shift)
{
    if (g_game->game_mode != 0)
        return 0;
    PickResult pick;
    if (pickUnderPoint(0x29, 1, x, y, &pick, NULL, 1) != '4')
        return 0;
    RGE_Master_Static_Object *master = pick.object->m_master;
    if (master->m_selectLevel != 4 && master->m_selectLevel != 3)
        return 0;
    if (pick.object->m_owner != m_player || master->m_objectClass == 0x1b)
        return 0;
    if (control == 0 && shift == 0)
        m_player->deselectAll();
    m_player->addToSelection(pick.object, 0);
    master = pick.object->m_master;
    short copyId = master->m_copyId;
    short id = master->m_id;
    unsigned char unitLevel = master->m_unitLevel;
    if (unitLevel != 3)
        unitLevel = 0xff;
    RGE_Player_Object_List *objects = m_player->m_objects;
    RGE_Static_Object **list = objects->m_list;
    int count = objects->m_count;
    for (int i = 0; i < count; i++) {
        RGE_Static_Object *object = list[i];
        RGE_Master_Static_Object *other = object->m_master;
        if ((other->m_id == id || other->m_copyId == copyId || other->m_unitLevel == unitLevel ||
             isTwinMaster(id, copyId, other->m_id, other->m_copyId)) &&
            isDrawn(object->m_id, false))
            m_player->addToSelection(object, 0);
    }
    m_player->addToSelection(pick.object, 0);
    if (g_game->sub_game_mode == 5) {
        if (m_parent != NULL)
            m_parent->action(this, 0, 0, 0);
        g_game->set_game_mode(0, 5);
    }
    return 1;
}

// 0x86f5b0
// Only in the program modes 1 to 4 and while the main view may scroll; in
// the game mode 0x7c the selection is emptied (when there is one) and slot
// 54 told of the press (9) before the main view's own.
int TRIBE_Main_View::mouse_left_down_action(int x, int y, int control, int shift)
{
    int mode = g_game->prog_mode.pointer->m_mode;
    if ((mode == 1 || mode == 3 || mode == 4 || mode == 2) && g_gameScreen->canTakeOrders()) {
        if (g_game->game_mode == 0x7c) {
            if (m_player->m_selectedObject != NULL)
                m_player->deselectAll();
            beginDrag(9, x, y, control, shift);
        }
        return RGE_Main_View::mouse_left_down_action(x, y, control, shift);
    }
    return 0;
}

// 0x86f640
// As the right button's (0x86dfd0), for the left.
int TRIBE_Main_View::mouse_left_up_action(int x, int y, int control, int shift)
{
    int mode = g_game->prog_mode.pointer->m_mode;
    if (mode != 1 && mode != 3 && mode != 4 && mode != 2)
        return 0;
    int result = commandMode(1, x, y, control, shift);
    if (result == 0)
        result = RGE_Main_View::mouse_left_up_action(x, y, control, shift);
    return result;
}

// 0x86f6a0
RGE_Static_Object *TRIBE_Main_View::findSelectionTarget(int x, int y, int *taskFlag, short actionType, int scoreOnly,
                                             RGE_Master_Static_Object *master, RGE_Static_Object *actor, int mode)
{
    return RGE_Main_View::findSelectionTarget(x, y, taskFlag, actionType, scoreOnly, master, actor, mode);
}

// 0x86f6b0
// TODO(decomp): the rows are walked to the map's height included (the
// columns stop before its width); kept.
RGE_Static_Object *TRIBE_Main_View::farmUnderPoint(int x, int y)
{
    PickResult pick;
    if (pickUnderPoint(0x28, 0, x, y, &pick, NULL, 0) != '3')
        return NULL;
    int tileX = (int)pick.x;
    int tileY = (int)pick.y;
    if (tileX < 0 || tileX >= m_map->m_width || tileY < 0 || tileY >= m_map->m_height)
        return NULL;
    if (!g_terrains[m_map->m_tileRows[tileY][tileX].m_terrain].pointer->isFarm())
        return NULL;
    for (int row = tileY - 2; row <= tileY + 2; row++) {
        for (int column = tileX - 2; column <= tileX + 2; column++) {
            if (column < 0 || column >= m_map->m_width || row < 0 || row > m_map->m_height)
                continue;
            RGE_Tile *tile = &m_map->m_tileRows[row][column];
            int count = tile->m_objectCount;
            for (int i = 0; i < count; i++) {
                RGE_Static_Object *object = tile->m_objectArray[i];
                short id = object->m_master->m_id;
                if ((id == 0x32 || id == 0x4a3 || id == 0x165 || id == 0x4a4) && tileX >= (int)object->m_x - 2
                    && tileX <= (int)object->m_x + 1 && tileY >= (int)object->m_y - 2
                    && tileY <= (int)object->m_y + 1)
                    return object;
            }
        }
    }
    return NULL;
}

// 0x86f880
int TRIBE_Main_View::findObjectsNearPoint(int x, int y, int first, int last, int margin, int maxClass, int needId)
{
    int count = RGE_View::findObjectsNearPoint(x, y, first, last, margin, maxClass, needId);
    if (count < 60) {
        RGE_Static_Object *farm = farmUnderPoint(x, y);
        if (farm != NULL) {
            g_pickedObjects[count].id = farm->m_id;
            g_pickedObjects[count].pickClass = 4;
            g_pickedObjects[count].order = 10;
            g_pickedObjects[count].x = 0;
            g_pickedObjects[count].y = 0;
            return count + 1;
        }
    }
    return count;
}

// 0x86f8f0
int TRIBE_Main_View::alwaysSeen(RGE_Static_Object *object)
{
    if (m_map->m_fogFlag != 0
        && (object == NULL || object->m_master->m_id != 0x2d && object->m_master->m_id != 0x54))
        return RGE_View::alwaysSeen(object);
    return 1;
}

// 0x86f930
// A result as two returns (retflag: 0.907).
int TRIBE_Main_View::pickScore(RGE_Static_Object *object, int pickClass)
{
    RGE_Master_Static_Object *master = object->m_master;
    short id = master->m_id;
    if (id == 0x32 || id == 0x4a3 || id == 0x165 || id == 0x4a4)
        return 2;
    unsigned char level = master->m_selectLevel;
    if (id == 0x4f || id == 0xea || id == 0xeb || id == 0xec)
        level = 3;
    switch (level) {
    case 2:
        if (object->m_state < 3) {
            if (pickClass == 1)
                return 2;
            if (pickClass == 2)
                return 2;
            if (pickClass == 3)
                return 1;
            return 0;
        }
        if (pickClass == 1)
            return 4;
        if (pickClass == 2)
            return 3;
        if (pickClass == 3)
            return 2;
        return 0;
    case 3:
        if (object->m_state == 0 || id == 199) {
            if (pickClass == 1)
                return 4;
            if (pickClass == 2)
                return 4;
            if (pickClass == 3)
                return 1;
            return 0;
        }
        if (pickClass == 1 || pickClass == 2)
            return 2;
        return 0;
    case 4:
        if (pickClass == 1 || pickClass == 2)
            return 5;
    {
        unsigned int trait = master->m_traits & 1;
        if (pickClass == 3)
            return (trait ^ 1) << 2;
        if (trait == 0)
            return 3;
        return 0;
    }
    default:
        return 1;
    }
}

// 0x86fa90
void TRIBE_Main_View::placeObjectLine(WorldPlayer *player, RGE_Master_Static_Object *master, int x1, int y1, int x2,
                                   int y2)
{
    int stepX = 0;
    if (x1 != x2)
        stepX = (x1 < x2) * 2 - 1;
    int stepY;
    if (y1 == y2)
        stepY = 0;
    else
        stepY = (y1 < y2) * 2 - 1;
    int x = x1;
    int y = y1;
    while (true) {
        float placeX = (float)x + 0.5f;
        float placeY = (float)y + 0.5f;
        if (master->checkPlacement(player, placeX, placeY, NULL, 1, master->m_hillMode, 0, 1, 1, 1, NULL, 0) == 0)
            player->createObject(master->m_id, placeX, placeY, 0.0f, 1);
        if (x == x2 && y == y2)
            break;
        x += stepX;
        y += stepY;
    }
}

// 0x86fb90
void TRIBE_Main_View::clearTables()
{
    for (int i = 0; i < 10; i++) {
        m_waypointX[i] = 0.0f;
        m_waypointY[i] = 0.0f;
    }
    m_waypointCount = 0;
}

// 0x86fc70
// The two speeds back at their targets' start: reached cleared (one store
// of a short here) and both speeds and their starts zeroed.
void TRIBE_Main_View::stopSmoothScroll()
{
    m_scrollReached[0] = false;
    m_scrollReached[1] = false;
    m_scrollSpeed[0] = 0.0;
    m_scrollSpeed[1] = 0.0;
    m_scrollStart[0] = 0.0;
    m_scrollStart[1] = 0.0;
}

// 0x86fc90
void TRIBE_Main_View::orderAttackMove(float x, float y)
{
    m_waypointX[m_waypointCount] = x;
    m_waypointY[m_waypointCount] = y;
    m_waypointCount++;
    releaseFollowedObjects();
    if (m_player->attackMoveWithSelection((unsigned char)m_waypointCount, m_waypointX, m_waypointY))
        addMarker(0xb91, x, y, 0, -1, 1);
    else
        g_gameSoundEffectsManager->cueSound(3, 0, 0);
    g_game->set_game_mode(0, 0);
}

// 0x86fd50
void TRIBE_Main_View::orderAttackMoveOnObject(RGE_Static_Object *object)
{
    if (object == NULL)
        return;
    releaseFollowedObjects();
    if (m_player->attackMoveTargetWithSelection(object, (unsigned char)m_waypointCount, m_waypointX, m_waypointY))
        addMarker(0xb91, object->m_x, object->m_y, 0, -1, 1);
    else
        g_gameSoundEffectsManager->cueSound(3, 0, 0);
    g_game->set_game_mode(0, 0);
    flashObject(object->m_id, 1500, 2, 4);
}

// 0x86fe00
void TRIBE_Main_View::orderPatrol(float x, float y)
{
    m_waypointX[m_waypointCount] = x;
    m_waypointY[m_waypointCount] = y;
    m_waypointCount++;
    releaseFollowedObjects();
    if (m_player->patrolWithSelection((unsigned char)m_waypointCount, m_waypointX, m_waypointY))
        addMarker(0xb91, x, y, 0, -1, 1);
    else
        g_gameSoundEffectsManager->cueSound(3, 0, 0);
    g_game->set_game_mode(0, 0);
}

// 0x86c500 (deleting)
// The compiler's destructor, left implicit (no declaration in the class):
// the executable has only the deleting one, scored against it. An empty one
// declared, even `inline` here (lever dv), stored the virtual table once
// more (0.98); the implicit one is exact.
KEPT_OUT_OF_LINE_CALLED(TRIBE_Main_View::~TRIBE_Main_View);
