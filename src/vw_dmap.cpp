// vw_dmap.cpp: the diamond map that moves a view (vw_dmap.h).
//
// Written here: the constructor, its own slots (the selection sent to a
// tile), the drawing and the mouse: a press on the diamond moves the
// player's view there and drags it while the button is held (dmap.cpp's
// 0x833210); with the hotkey option 3 on, the left button drags only
// outside the command modes and the right button orders, as on the main
// view; a release in game mode 0, 4 or 5 sends the selection.

#include "vw_dmap.h"

#include "game/game.h"
#include "game/ui/gamescreen.h"
#include "game/world/worldplayer.h"
#include "Decomp/Placeholders.h"
#include "keptoutofline.h"

// 0x8837d0
RGE_Diamond_Map_View::RGE_Diamond_Map_View(Panel *parent) : RGE_Diamond_Map(parent)
{
}

// 0x883890
int RGE_Diamond_Map_View::order_units_at(int x, int y)
{
    if (g_game->world->isWatching())
        return 0;
    int sent = 0;
    short tileX;
    short tileY;
    RGE_Tile *tile;
    if (tile_at(x, y, &tileX, &tileY, &tile) != 0)
        sent = m_player->orderSelection(NULL, (float)tileX + 0.5f, (float)tileY + 0.5f);
    return sent;
}

// 0x883950
// The game mode back to 0 after it.
int RGE_Diamond_Map_View::move_units_at(int x, int y)
{
    if (g_game->world->isWatching())
        return 0;
    int sent = 0;
    short tileX;
    short tileY;
    RGE_Tile *tile;
    if (tile_at(x, y, &tileX, &tileY, &tile) != 0)
        sent = m_player->moveSelection(NULL, (float)tileX + 0.5f, (float)tileY + 0.5f);
    g_game->set_game_mode(0, 0);
    return sent;
}

// 0x883a20
// The game mode back to 0 after it.
int RGE_Diamond_Map_View::work_units_at(int x, int y)
{
    if (g_game->world->isWatching())
        return 0;
    int sent = 0;
    short tileX;
    short tileY;
    RGE_Tile *tile;
    if (tile_at(x, y, &tileX, &tileY, &tile) != 0)
        sent = m_player->sendSelectionToWork(NULL, (float)tileX + 0.5f, (float)tileY + 0.5f);
    g_game->set_game_mode(0, 0);
    return sent;
}

// 0x883af0
// The diamond map's drawing, as it is.
void RGE_Diamond_Map_View::draw()
{
    RGE_Diamond_Map::draw();
}

// 0x883b00
// A press on the diamond, as a panel takes it; none off it.
int RGE_Diamond_Map_View::handle_mouse_down(unsigned char button, int x, int y, int control, int shift)
{
    short tileX;
    short tileY;
    RGE_Tile *tile;
    if (tile_at(x, y, &tileX, &tileY, &tile) == 0)
        return 0;
    return Panel::handle_mouse_down(button, x, y, control, shift);
}

// 0x883b70
// Only in the program modes 1 to 4 and while the main view may scroll: the
// view dragged without the hotkey option 3, the mouse captured with it.
int RGE_Diamond_Map_View::mouse_right_down_action(int x, int y, int control, int shift)
{
    if (g_gameScreen->canTakeOrders()) {
        int mode = g_game->prog_mode.pointer->m_mode;
        if (mode == 1 || mode == 3 || mode == 4 || mode == 2) {
            if (g_registryOptions->getNumberOption(3) != 0) {
                mode = g_game->prog_mode.pointer->m_mode;
                if (mode == 1 || mode == 3 || mode == 4) {
                    capture_mouse();
                    return 1;
                }
            } else {
                start_dragging(x, y);
            }
            return 1;
        }
    }
    return 0;
}

// 0x883c10
// The view let go of when dragged; otherwise, after a press on the panel:
// without the hotkey option 3, a command mode ended (or the selection
// emptied in mode 0) but in the program mode 4; with it, in game mode 0,
// the selection sent to the tile (moved there with shift).
int RGE_Diamond_Map_View::mouse_right_up_action(int x, int y, int control, int shift)
{
    int mode = g_game->prog_mode.pointer->m_mode;
    if (mode == 1 || mode == 3 || mode == 4 || mode == 2) {
        if (m_dragging != 0) {
            stop_dragging();
            return 1;
        }
        release_mouse();
        if (g_gameScreen->canTakeOrders() && m_mouseAction >= 1) {
            if (g_registryOptions->getNumberOption(3) != 0) {
                if (g_game->game_mode == 0 && g_game->prog_mode.pointer->m_mode != 2) {
                    if (shift == 0) {
                        if (order_units_at(x, y) != 0)
                            return 1;
                    } else {
                        short tileX;
                        short tileY;
                        RGE_Tile *tile;
                        if (tile_at(x, y, &tileX, &tileY, &tile) != 0)
                            m_player->addSelectionWaypoint((float)tileX + 0.5f, (float)tileY + 0.5f, 1.0f);
                        return 1;
                    }
                }
            } else if (g_game->prog_mode.pointer->m_mode != 4) {
                if (g_game->game_mode != 0) {
                    g_game->set_game_mode(0, 0);
                    return 0;
                }
                m_player->deselectAll();
            }
        }
    }
    return 0;
}

// 0x883dd0
// Only in the program modes 1 to 4 and while the main view may scroll: the
// view dragged with the hotkey option 3 outside the command modes (0x6d,
// 0x6f, 0x82 to 0x89); otherwise the mouse captured, but in the program
// mode 2.
int RGE_Diamond_Map_View::mouse_left_down_action(int x, int y, int control, int shift)
{
    if (!g_gameScreen->canTakeOrders())
        return 0;
    int mode = g_game->prog_mode.pointer->m_mode;
    if (mode != 1 && mode != 3 && mode != 4 && mode != 2)
        return 0;
    int gameMode = g_game->game_mode;
    if (gameMode != 0x6f && gameMode != 0x6d && gameMode != 0x89 && gameMode != 0x82 && gameMode != 0x83
        && gameMode != 0x84 && gameMode != 0x85 && gameMode != 0x86 && gameMode != 0x87 && gameMode != 0x88
        && g_registryOptions->getNumberOption(3) != 0) {
        start_dragging(x, y);
        return 1;
    }
    mode = g_game->prog_mode.pointer->m_mode;
    if (mode == 1 || mode == 3 || mode == 4)
        capture_mouse();
    return 1;
}

// 0x883ec0
// The view dragged along while the button is held and the main view may
// scroll; let go of (or the mouse released) when it may not.
int RGE_Diamond_Map_View::mouse_left_move_action(int x, int y, int control, int shift)
{
    int mode = g_game->prog_mode.pointer->m_mode;
    if (mode == 1 || mode == 3 || mode == 4 || mode == 2) {
        if (!g_gameScreen->canTakeOrders()) {
            if (m_dragging != 0)
                stop_dragging();
            else
                release_mouse();
            return 0;
        } else if (m_dragging != 0) {
            drag_to(x, y);
            return 1;
        }
    }
    return 0;
}

// 0x883f40
// The view let go of when dragged; otherwise the mouse released and, on
// the diamond and but in the program mode 2, the selection sent to the
// tile by the game mode: an order in mode 0 (without the hotkey option 3),
// a move in mode 4, work in mode 5.
int RGE_Diamond_Map_View::mouse_left_up_action(int x, int y, int control, int shift)
{
    int mode = g_game->prog_mode.pointer->m_mode;
    if (mode == 1 || mode == 3 || mode == 4 || mode == 2) {
        if (m_dragging != 0) {
            stop_dragging();
            return 1;
        }
        release_mouse();
        if (g_gameScreen->canTakeOrders() && g_game->prog_mode.pointer->m_mode != 2) {
            short tileX;
            short tileY;
            RGE_Tile *tile;
            if (tile_at(x, y, &tileX, &tileY, &tile) != 0) {
                switch (g_game->game_mode) {
                case 0:
                    if (g_registryOptions->getNumberOption(3) == 0 && order_units_at(x, y) != 0)
                        return 1;
                    break;
                case 4:
                    move_units_at(x, y);
                    return 1;
                case 5:
                    work_units_at(x, y);
                    return 1;
                }
            }
        }
    }
    return 0;
}

// Slot 43: the executable's is slot 38's code (folded into 0x883ec0).
int RGE_Diamond_Map_View::mouse_right_move_action(int x, int y, int control, int shift)
{
    int mode = g_game->prog_mode.pointer->m_mode;
    if (mode == 1 || mode == 3 || mode == 4 || mode == 2) {
        if (!g_gameScreen->canTakeOrders()) {
            if (m_dragging != 0)
                stop_dragging();
            else
                release_mouse();
            return 0;
        } else if (m_dragging != 0) {
            drag_to(x, y);
            return 1;
        }
    }
    return 0;
}

// 0x883830 (deleting)
// The compiler's destructor, left implicit (no declaration in the class):
// the executable has only the deleting one, scored against it. An empty one
// declared, even `inline` here (lever dv), stored the virtual table once
// more (0.98); the implicit one is exact.
KEPT_OUT_OF_LINE_CALLED(RGE_Diamond_Map_View::~RGE_Diamond_Map_View);
