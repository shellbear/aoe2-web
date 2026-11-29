// tribepanelinven.cpp: the panel of the player's resources and population
// (tribepanelinven.h).
//
// Original path: not known (provisional). The file lies at 0x712b70 to
// 0x713910; the functions are in address order.

#include "game/ui/tribepanelinven.h"

#include <string.h>

#include "engine/filesystem/storagepoint.h"
#include "engine/render/shape.h"
#include "engine/core/strformat.h"
#include "engine/render/drawarea.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/font.h"
#include "engine/ui/textdrawable.h"
#include "engine/core/timesystem.h"
#include "engine/ui/panelposition.h"
#include "game/basegame.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "Decomp/Placeholders.h"
#include "game/world/worldplayer.h"

// Defined here.

// The formatting into a buffer the executable expands, with a size of 0x1000
// whatever the buffer's (as game/ui/gamescreen.cpp's).
static inline unsigned int formatText(char *buffer, const char *format)
{
    return FormatToBuffer(buffer, 0x1000, format, 0, NULL);
}

static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0)
{
    FormatArgument *arguments[] = {&a0};
    return FormatToBuffer(buffer, 0x1000, format, 1, arguments);
}

static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0, FormatArgument a1)
{
    FormatArgument *arguments[] = {&a0, &a1};
    return FormatToBuffer(buffer, 0x1000, format, 2, arguments);
}

// 0xaf4170
TRIBE_Panel_Inven *g_inventoryPanel;

// 0x712b70
TRIBE_Panel_Inven::TRIBE_Panel_Inven(TDrawArea *area, Panel *parent, const ui::Font *font, WorldPlayer *player)
    : Panel(parent, PanelPosition()), m_font(font)
{
    g_inventoryPanel = this;
    m_resourceIcons = NULL;
    m_lastRefreshCheck = 0;
    m_refreshInterval = 500;
    m_player = NULL;
    for (int i = 0; i < 7; i++)
        m_resources[i] = 0;
    m_textColor = ui::Color(0xffffff, false);
    m_shadowColor = g_uiColors[ColorPreset::Black];
    memset(m_resourceBlinks, 0, sizeof m_resourceBlinks);
    m_blinkToggleTime = 0;
    m_isBlinking = false;
    m_blinkOn = false;
    m_populationIcon = NULL;
    for (int i = 0; i < 5; i++)
        SetRect(&m_rects[i], 0, 0, 0, 0);
    setPlayer(player);
    m_resourceIcons = TShape::Load("resico.shp", 50760, StoragePoint::SLP);
    m_populationIcon = TShape::Load("pocap.shp", 53002, StoragePoint::SLP);
}

// 0x712db0, 0x712e50 (deleting)
TRIBE_Panel_Inven::~TRIBE_Panel_Inven()
{
    g_inventoryPanel = NULL;
    if (m_resourceIcons != NULL)
        delete m_resourceIcons;
    if (m_populationIcon != NULL)
        delete m_populationIcon;
}

// 0x712e80
// The amounts of wood, food, gold and stone and the population against its
// limit (the houses' room, at most the most there may be), in the panel's
// font, right aligned (shifted 2 left and 6 down on a 1280-wide screen with
// the icons); then, while the blink is on, the population's icon over each
// resource that blinks. TODO(decomp): the icons' place moves 0x43 left for
// each one drawn before it (the executable's running offset), kept.
void TRIBE_Panel_Inven::draw()
{
    if (m_player == NULL)
        return;
    int y = 0;
    int x = 0;
    int left = 0;
    int top = 0;
    if (m_resourceIcons != NULL && m_parent->m_rect.width == 1280) {
        x = -2;
        y = 6;
        left = -2;
        top = 6;
    }
    if (m_renderArea->AcquireDC("tpnl_inv::draw") != NULL) {
        HGDIOBJ oldFont = SelectObject(m_renderArea->m_dc, m_font.pointer->m_font);
        UINT oldAlign = SetTextAlign(m_renderArea->m_dc, TA_RIGHT);
        SetBkMode(m_renderArea->m_dc, TRANSPARENT);
        y += 4;
        drawAmount(1, x + 0x4b, y, 1, (int)m_player->m_attributes[1], 0);
        drawAmount(0, x + 0x98, y, 1, (int)m_player->m_attributes[0], 0);
        drawAmount(2, x + 0xe5, y, 1, (int)m_player->m_attributes[3], 0);
        drawAmount(3, x + 0x132, y, 1, (int)m_player->m_attributes[2], 0);
        float *attributes = m_player->m_attributes;
        float population = attributes[11];
        float limit = attributes[32];
        if ((int)limit >= (int)(attributes[4] + population))
            limit = attributes[4] + population;
        drawAmount(4, x + 0x17f, y, 2, (int)population, (int)limit);
        SelectObject(m_renderArea->m_dc, oldFont);
        SetTextAlign(m_renderArea->m_dc, oldAlign);
        SelectClipRgn(m_renderArea->m_dc, NULL);
        m_renderArea->ReleaseDC("tpnl_inv::draw");
    }
    if (m_renderArea->Lock("tpnl_inv::draw2") != NULL) {
        if (m_isBlinking && m_blinkOn) {
            int at = left + 0x98;
            for (int resource = 0; resource < 7; resource++) {
                if (m_resourceBlinks[resource] && m_populationIcon != NULL) {
                    at -= 0x43;
                    switch (resource) {
                    case 0:
                    case 1:
                        m_populationIcon->shape_draw(m_renderArea, at + 0xe7, top + 4, 0, NULL, &g_shapeDrawOptions);
                        break;
                    case 2:
                        m_populationIcon->shape_draw(m_renderArea, at, top + 4, 0, NULL, &g_shapeDrawOptions);
                        break;
                    case 3:
                        m_populationIcon->shape_draw(m_renderArea, at - 0x4d, top + 4, 0, NULL, &g_shapeDrawOptions);
                        break;
                    case 4:
                        m_populationIcon->shape_draw(m_renderArea, at + 0x9a, top + 4, 0, NULL, &g_shapeDrawOptions);
                        break;
                    case 5:
                        m_populationIcon->shape_draw(m_renderArea, at + 0x4d, top + 4, 0, NULL, &g_shapeDrawOptions);
                        break;
                    }
                }
            }
        }
        m_renderArea->Unlock("tpnl_inv::draw2");
    }
}

// 0x713150
void TRIBE_Panel_Inven::drawAmount(int index, int x, int y, char kind, int value, int limit)
{
    char text[20];
    x += m_rect.x;
    y += m_rect.y;
    if (kind == 0)
        formatText(text, " ");
    else if (kind == 1)
        formatText(text, "%ld", value);
    else
        formatText(text, "%ld/%d", value, limit);
    ui::DrawContext context(m_renderArea);
    SetTextColor(context.GetHDC(), m_shadowColor.ToColorRef());
    DrawString(&context, text, strlen(text), ui::Position(x - 1, y + 1));
    SetTextColor(context.GetHDC(), m_textColor.ToColorRef());
    DrawString(&context, text, strlen(text), ui::Position(x, y));
    SetRect(&m_rects[index], x - 0x43, y, x + 2, y + 15);
}

// 0x713310
// Over the panel while it is shown: the help of the resource under the
// point (wood, food, gold, then stone, from the left, each a text of the
// amount the player has).
// Same 0.96 with the amounts passed to String's formatting constructor as
// plain values (0.86 with explicit FormatArguments). The amounts
// converted to long, the executable's argument kind 3 (Long, not Int's 2):
// 0.992.
bool TRIBE_Panel_Inven::get_help_info(PanelHelp &help, int x, int y)
{
    if (!m_visible || !is_inside(x, y, true))
        return false;
    if (x < m_rect.x + 0x37)
        help.set(String(get_text(0x1d4ee), (long)m_player->m_attributes[1]), -1);
    else if (x < m_rect.x + 0x6e)
        help.set(String(get_text(0x1d4ed), (long)m_player->m_attributes[0]), -1);
    else if (x < m_rect.x + 0xa5)
        help.set(String(get_text(0x1d4ef), (long)m_player->m_attributes[3]), -1);
    else
        help.set(String(get_text(0x1d4f0), (long)m_player->m_attributes[2]), -1);
    return true;
}

// 0x7134b0
// The help's text of the resource under a point: one of five (in the
// second set of texts when the option is on), -2 for none.
// 0.88: the executable walks the rectangles from their right edges' member
// (+0x188); the tests and their order match.
int TRIBE_Panel_Inven::getHelpTextAt(int x, int y, int option)
{
    for (int i = 0; i < 5; i++) {
        if (x >= m_rects[i].left && y >= m_rects[i].top && x < m_rects[i].right && y < m_rects[i].bottom)
        {
            if (option != 0)
                return i + 43201;
            return i + 42201;
        }
    }
    return -2;
}

// 0x713510
// While the game runs (the program's modes 1 to 4): the blink's state
// flips each 750 milliseconds, and the resources are read again when they
// changed, every half second (a single player game's pace slows to 750 and
// 1000 milliseconds as the game's timing per frame grows).
// The pace's test as the executable's `> 80` (cmp 0x50, jbe),
// the 1000 first: 0.993. The options read
// through g_game (0xaf2c58) as the executable does, not g_baseGame.
int TRIBE_Panel_Inven::handle_update()
{
    Panel::handle_update();
    int mode = g_baseGame->prog_mode.pointer->m_mode;
    if ((mode == 1 || mode == 3 || mode == 4 || mode == 2) && m_player != NULL) {
        DWORD now = TimeSystem::GetMilliseconds();
        if (m_isBlinking) {
            if (!m_blinkOn) {
                if (now - m_blinkToggleTime >= 750) {
                    m_blinkOn = true;
                    m_blinkToggleTime = now;
                }
            } else if (now - m_blinkToggleTime >= 750) {
                m_blinkOn = false;
                m_blinkToggleTime = now;
            }
        }
        if (now - m_lastRefreshCheck >= (unsigned int)m_refreshInterval) {
            if (g_game->getGameOptions().pointer->mMultiPlayerKind == 0) {
                unsigned int frames = g_baseGame->getUpdateCount();
                if (frames == 0)
                    frames = 1;
                unsigned int time = g_baseGame->getTimingLastSecond(1);
                if (time / frames > 80)
                    m_refreshInterval = 1000;
                else
                    m_refreshInterval = time / frames > 40 ? 750 : 500;
            }
            float *attributes = m_player->m_attributes;
            if (m_resources[0] != attributes[0] || m_resources[1] != attributes[1] || m_resources[2] != attributes[2]
                || m_resources[3] != attributes[3] || m_resources[4] != attributes[56]
                || m_resources[5] != attributes[11] || m_resources[6] != attributes[4])
                refresh();
            m_lastRefreshCheck = now;
        }
    }
    return 0;
}

// 0x713710
bool TRIBE_Panel_Inven::pick_help_info(int x, int y, int *text, int *page, int *option, int *id, char *text2, int size)
{
    if (!is_inside(x, y, true))
        return false;
    int value = g_registryOptions->getNumberOption(11);
    *option = value;
    int help = getHelpTextAt(x, y, value);
    *id = help;
    *text = help == -2 ? 0 : help;
    *page = 0;
    if (text2 != NULL)
        *text2 = '\0';
    return true;
}

// 0x713780
// The food, wood, stone and gold, the population's room, its headroom and
// the population (the player's attributes 0 to 3, 56, 11 and 4).
void TRIBE_Panel_Inven::refresh()
{
    WorldPlayer *player = m_player;
    if (player != NULL) {
        m_resources[0] = player->m_attributes[0];
        m_resources[1] = player->m_attributes[1];
        m_resources[2] = player->m_attributes[2];
        m_resources[3] = player->m_attributes[3];
        m_resources[4] = player->m_attributes[56];
        m_resources[5] = player->m_attributes[11];
        m_resources[6] = player->m_attributes[4];
    }
}

// 0x7137f0
void PanelHelp::set(String text, int id)
{
    this->text = std::move(text);
    this->id = id;
}

// 0x713870
// A resource's blink on or off (its byte of m_resourceBlinks); the panel blinks
// (+0x17c) while any of the seven does.
void TRIBE_Panel_Inven::setResourceBlink(unsigned char resource, char on)
{
    if (m_resourceBlinks[resource] == on)
        return;
    m_resourceBlinks[resource] = on;
    if (on == 0) {
        m_isBlinking = false;
        for (int i = 0; i < 7; i++)
            if (m_resourceBlinks[i] != 0) {
                m_isBlinking = true;
                return;
            }
        return;
    }
    m_isBlinking = true;
}

// 0x7138c0
void TRIBE_Panel_Inven::setPlayer(WorldPlayer *player)
{
    m_player = player;
    refresh();
}

// 0x7138e0
void TRIBE_Panel_Inven::setTextColors(ui::Color text, ui::Color shadow)
{
    m_textColor = text;
    m_shadowColor = shadow;
}
