// toolboxpanel.cpp: see toolboxpanel.h. The whole class is reconstructed;
// 0x6876d0, its deleting destructor, is the compiler's.

#include "game/ui/toolboxpanel.h"

#include <string.h>

#include "aspritelist.h"
#include "engine/render/drawarea.h"
#include "engine/render/sprite.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/dialogpanel.h"
#include "engine/ui/looks.h"
#include "engine/ui/styledpanel.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/world/worldplayer.h"
#include "map.h"
#include "pauserequest.h"
#include "rgedialoglist.h"
#include "stat_obj.h"
#include "tvw_main.h"

// 0x686cf0
ToolBoxPanel::ToolBoxPanel(TDrawArea *area, Panel *parent, int x, int y, int width, int height,
                           const ui::Font *font, ref_ptr<SoundTrigger> sound, StyledPanel *screen,
                           TRIBE_Main_View *view, TRIBE_Diamond_Map_View *map)
    : Panel(parent, PanelPosition(ui::Rect(x, y, width, height))), m_screen(screen), m_view(view), m_map(map),
      m_gameButton(NULL), m_objectButton(NULL), m_deleteButton(NULL), m_moveButton(NULL), m_turnButton(NULL),
      m_elevationButton(NULL), m_commandButton(NULL), m_dialog(NULL)
{
    m_gameButton = new ButtonPanel(this, ui::Rect(0, 0, 50, 30), ButtonLook(), sound, 0);
    m_gameButton->SetTextInfo("Game", font, -1, -1);
    m_gameButton->set_text(1, "<Game>");
    m_objectButton = new ButtonPanel(this, ui::Rect(52, 0, 50, 30), ButtonLook(), sound, 0);
    m_objectButton->SetTextInfo("Obj", font, -1, -1);
    m_objectButton->set_text(1, "<Obj>");
    m_moveButton = new ButtonPanel(this, ui::Rect(104, 0, 50, 30), ButtonLook(), sound, 0);
    m_moveButton->SetTextInfo("Move", font, -1, -1);
    m_moveButton->set_text(1, "<Move>");
    m_deleteButton = new ButtonPanel(this, ui::Rect(156, 0, 50, 30), ButtonLook(), sound, 0);
    m_deleteButton->SetTextInfo("Del", font, -1, -1);
    m_deleteButton->set_text(1, "<Del>");
    m_turnButton = new ButtonPanel(this, ui::Rect(208, 0, 50, 30), ButtonLook(), sound, 0);
    m_turnButton->SetTextInfo(" Turn", font, -1, -1);
    m_turnButton->set_text(1, "<Turn>");
    m_elevationButton = new ButtonPanel(this, ui::Rect(260, 0, 50, 30), ButtonLook(), sound, 0);
    m_elevationButton->SetTextInfo("Elev", font, -1, -1);
    m_elevationButton->set_text(1, "<Elev>");
    m_elevationButton->set_visible(0);

    ButtonPanel *modes[6] = {m_gameButton, m_objectButton, m_moveButton,
                             m_deleteButton, m_turnButton, m_elevationButton};
    m_gameButton->set_radio_info(modes, 6);
    m_objectButton->set_radio_info(modes, 6);
    m_moveButton->set_radio_info(modes, 6);
    m_deleteButton->set_radio_info(modes, 6);
    m_turnButton->set_radio_info(modes, 6);
    m_elevationButton->set_radio_info(modes, 6);

    m_commandButton = new ButtonPanel(this, ui::Rect(314, 0, 50, 30), ButtonLook(), sound, 0);
    m_commandButton->SetTextInfo("Cmd", font, -1, -1);
    m_commandButton->set_text(1, "<Cmd>");
    m_commandButton->set_face_count(2);

    setMode(g_game->game_mode, g_game->game_mode);
}

// 0x687600
ToolBoxPanel::~ToolBoxPanel()
{
    delete m_gameButton;
    delete m_objectButton;
    delete m_moveButton;
    delete m_deleteButton;
    delete m_turnButton;
    delete m_elevationButton;
    delete m_commandButton;
}

// 0x687700
// A mode's button sets the game's mode (1 objects, 18 moving, 14 deleting,
// 20 turning, 3 the land's height; "Game" the mode 0, "Cmd" switches
// between the program's modes 1 and 3). "Obj" opens the list of objects;
// the list's answer (1 chosen, 2 cancelled) closes it.
int ToolBoxPanel::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    if (from != NULL) {
        if (from == m_gameButton && action == 1) {
            g_game->set_game_mode(0, 0);
            return action;
        }
        if (from == m_objectButton && action == 1) {
            m_dialog = new RGE_Dialog_List("Object List Dialog", m_screen);
            if (m_dialog != NULL
                && !m_dialog->setup(m_screen->get_popup_info_name(), m_screen->get_popup_info_id(), 1,
                                    get_text(9002))) {
                delete m_dialog;
                m_dialog = NULL;
            }
            return 1;
        }
        if (from == m_moveButton && action == 1) {
            g_game->set_game_mode(18, 0);
            return action;
        }
        if (from == m_deleteButton && action == 1) {
            g_game->set_game_mode(14, 0);
            return action;
        }
        if (from == m_turnButton && action == 1) {
            g_game->set_game_mode(20, 0);
            return action;
        }
        if (from == m_elevationButton && action == 1) {
            g_game->set_game_mode(3, 0);
            return action;
        }
        if (from == m_commandButton && action == 1) {
            if (g_game->prog_mode.pointer->m_mode == action) {
                g_game->setProgramMode(3);
                return action;
            }
            g_game->setProgramMode(1);
            return 1;
        }
        if (from == m_dialog) {
            if (strcmp(m_dialog->m_name.cString(), "Object List Dialog") == 0) {
                if (action == 1) {
                    g_game->setPlacedMaster(m_dialog->getChoice(), 0, 0);
                    g_game->deletePanel(reinterpret_cast<Panel **>(&m_dialog));
                    g_game->set_game_mode(action, 0);
                    g_game->getViewedPlayer()->deselectAll();
                    return 1;
                }
            } else if (strcmp(m_dialog->m_name.cString(), "Terrain List Dialog") != 0) {
                return 1;
            } else if (action == 1) {
                // The terrain's number is +0xd0's high byte (its low one the master's).
                g_game->painted_terrain = (unsigned char)m_dialog->getChoice();
                g_game->deletePanel(reinterpret_cast<Panel **>(&m_dialog));
                g_game->set_game_mode(2, 0);
                return 1;
            }
            if (action != 2)
                return 1;
            g_game->deletePanel(reinterpret_cast<Panel **>(&m_dialog));
            setMode(g_game->game_mode, g_game->game_mode);
            return action - 1;
        }
    }
    return 0;
}

// 0x687ae0
// 0.77: the executable passes the address of a temporary copy
// (`&ui::Rect(m_rect)`, an extension of its compiler, which then sets no
// stack cookie; that form is exact), which the browser's compiler refuses;
// the named copy gets a cookie.
void ToolBoxPanel::draw()
{
    ui::Rect rect = m_rect;
    m_renderArea->ClearIndex(&rect, 0);
}

// 0x687b20
void ToolBoxPanel::setMode(int oldMode, int newMode)
{
    switch (oldMode) {
    case 1:
    case 18:
        g_game->getViewedPlayer()->deselectAll();
        break;
    case 2:
    case 3:
        m_view->set_selected_area(-1, -1, -1, -1);
        break;
    }
    switch (newMode) {
    case 1:
        m_objectButton->set_radio_button();
        return;
    case 18:
        m_moveButton->set_radio_button();
        return;
    case 14:
        m_deleteButton->set_radio_button();
        return;
    case 20:
        m_turnButton->set_radio_button();
        return;
    case 2:
        m_turnButton->set_radio_button();
        g_game->getViewedPlayer()->deselectAll();
        return;
    case 3:
        m_elevationButton->set_radio_button();
        g_game->getViewedPlayer()->deselectAll();
        return;
    default:
        m_gameButton->set_radio_button();
        return;
    }
}

// 0x687c50
// While the game may be suspended and the program is in one of its modes 1,
// 3 or 4: Delete deletes the selected object in the game's mode 18 (the one
// the "Move" button sets, not "Del"'s 14), and Page Up and Page Down raise
// and lower the land under the pointer in the mode of the land's height (3).
int ToolBoxPanel::key_down_action(int key, short count, int alt, int control, int shift)
{
    if (PauseRequest::isGameHeld())
        return 0;
    int mode = g_game->prog_mode.pointer->m_mode;
    if (mode != 1 && mode != 3 && mode != 4)
        return 0;
    int x1, y1, x2, y2;
    int change;
    switch (key) {
    case VK_DELETE: {
        if (g_game->game_mode != 18)
            return 0;
        WorldPlayer *player = g_game->getViewedPlayer();
        RGE_Static_Object *object = player->m_selectedObject;
        if (object == NULL)
            return 1;
        if (object->m_spriteList != NULL) {
            object->m_spriteList->getLowestLayer();
            object->flagForDeletion();
            return 1;
        }
        if (object->m_sprite != NULL)
            object->m_sprite->getLowestLayer();
        object->flagForDeletion();
        return 1;
    }
    case VK_NEXT:
        if (g_game->game_mode != 3)
            return 0;
        m_view->get_selected_area(&x1, &y1, &x2, &y2, 1);
        change = -1;
        break;
    case VK_PRIOR:
        if (g_game->game_mode != 3)
            return 0;
        m_view->get_selected_area(&x1, &y1, &x2, &y2, 1);
        change = 1;
        break;
    default:
        return 0;
    }
    g_game->world->m_map->setElevation(x1, y1, x2, y2, 0, change, 1);
    g_game->world->m_map->smoothElevation(x1, y1, x2, y2, 8);
    return 1;
}
