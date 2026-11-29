// tribepanelperformance.cpp: the performance figures
// (tribepanelperformance.h).
//
// Original path: not known (provisional). The file lies at 0x71a030 to
// 0x71ab20; the functions are in address order.

#include "game/ui/tribepanelperformance.h"

#include <stdio.h>
#include <string.h>

#include "colortable.h"
#include "engine/core/strformat.h"
#include "engine/core/timesystem.h"
#include "engine/render/drawsystem.h"
#include "engine/ui/font.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/panelposition.h"
#include "engine/ui/textstyle.h"
#include "fpscontrol.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/world.h"
#include "game/world/worldplayer.h"
#include "keptoutofline.h"

// Not reconstructed yet.

// Defined here.

// 0x71a030
TRIBE_Panel_Performance::TRIBE_Panel_Performance(TDrawArea *area, Panel *parent)
    : Panel(parent, PanelPosition(ui::Rect(0, 0, 0, 0))), m_frameTimeSum(0.0)
{
    m_handleMouseInput = 0;
    m_font = g_fontManager->GetFont(11);
    m_textColor = ui::Color(0xffffff, false);
    m_mode = 0;
    m_kind = 0;
    unk_0x140 = 0;
    unk_0x148 = 0;
    unk_0x14c = 0;
    m_world = NULL;
    m_player = NULL;
    m_startTime = 0;
    m_figure = 0;
    unk_0x160 = 0;
    unk_0x168 = -1;
}

// 0x71a230 (deleting)
// The compiler's destructor, left implicit (no declaration in the class):
// the executable has only the deleting one, scored against it. An empty one
// declared, even `inline` here (lever dv), stored the virtual table once
// more (0.98); the implicit one is exact.
KEPT_OUT_OF_LINE_CALLED(TRIBE_Panel_Performance::~TRIBE_Panel_Performance);

// 0x71a2c0
// The figure's text into +0x16c: of the kind 1, the time it counts (hours,
// minutes, seconds and tenths) and the game's speed; of the kind 2, by its
// mode: a countdown's text (4 to 6: the panel's texts 1 to 3) with the
// figure rounded up to fives, in tens, or the frames a second measured and
// a tenth of the figure (7), with the longest frame and the screen's
// refresh rate (8). Nothing for another mode.
void TRIBE_Panel_Performance::updateText()
{
    unsigned int figure = m_figure;
    if (m_kind == 1) {
        int seconds = figure / 1000;
        int tenths = (int)(figure % 1000) / 100;
        int minutes = seconds / 60;
        seconds = seconds % 60;
        int hours = minutes / 60;
        minutes = minutes % 60;
        m_text = String("PERF: %02ld:%02ld:%02ld.%1ld (%3.1f)", hours, minutes, seconds, tenths,
                           (float)g_game->world->getTimeScale()); // x87.h: fstps
        return;
    }
    int rounded = (figure + 4) / 5 * 5;
    char text[256];
    switch (m_mode) {
    case 4:
        m_text = String(get_text(1), rounded / 10);
        break;
    case 5:
        m_text = String(get_text(2), rounded / 10);
        break;
    case 6:
        m_text = String(get_text(3), rounded / 10);
        break;
    case 7:
        sprintf_s(text, "FPS: %.1f (Avg), %.1f (Discrete)", g_fpsControl->m_framesPerSecond,
                  (double)((float)figure * 0.1f));
        m_text = text;
        break;
    case 8:
        sprintf_s(text, "FPS: %.1f (Avg), %.1f (Discrete), Worst Frame Delta: %.4f, Refresh: %d",
                  g_fpsControl->m_framesPerSecond, (double)((float)figure * 0.1f),
                  g_fpsControl->m_longestFrameTime, g_game->draw_system->m_refreshRate);
        m_text = text;
        break;
    }
}

// 0x71a6d0
// The figure (kind 2 rounded up to fives) as its text, outlined, 600 by 40
// a pixel in from the panel's corner.
void TRIBE_Panel_Performance::draw()
{
    if (m_mode == 0)
        return;
    unk_0x164 = m_kind == 1 ? m_figure : ((unsigned int)m_figure + 4) / 5 * 5;
    updateText();
    ui::DrawContext context(m_renderArea);
    context.SetFont(m_font);
    ui::TextStyle style(m_textColor, g_uiColors[ColorPreset::Black], ui::TextStyle::Outlined);
    style.DrawStringInRect(&context, m_text.cString(), strlen(m_text.cString()),
                           ui::Rect(m_rect.x + 1, m_rect.y + 1, 600, 40), DT_WORDBREAK);
}

// 0x71a820
int TRIBE_Panel_Performance::getMode()
{
    return m_mode;
}

// 0x71a830
// The figure of the mode: milliseconds since start (1), the world's time
// (2) and own clock (3), the player's countdown and times (4 to 6), and
// for 7 and 8 the frames a second, measured each fifth of a second.
// The cases in the executable's layout order, 7 and 8 after 1
// (lever bi; the tails then stay apart as there): 0.979. Left: the
// two terms of the frame time's sum loaded the other way round.
int TRIBE_Panel_Performance::handle_update()
{
    Panel::handle_update();
    switch (m_mode) {
    case 0:
        return 0;
    case 1:
        m_figure = TimeSystem::GetMilliseconds() - m_startTime;
        break;
    case 7:
    case 8:
        m_frameTimeSum += g_fpsControl->m_lastFrameTime;
        if (m_frameTimeSum > 0.2) {
            m_frameTimeSum = 0.0;
            m_figure = (unsigned int)(1.0 / (g_fpsControl->m_lastFrameTime * 60.0) * 600.0);
        }
        break;
    case 2:
        m_figure = m_world->m_worldTime;
        break;
    case 3:
        // A float, read through World (a raw +0x220 misses it in the
        // browser, whose World lies 4 bytes on from +0x190).
        m_figure = (unsigned int)static_cast<World *>(m_world)->m_countdownClock;
        break;
    case 4:
        if (m_player != NULL) {
            int countdown;
            g_game->getCountdown(WorldPlayerIndexIncludingGaia(m_player->m_index), &countdown);
            m_figure = countdown;
        } else {
            m_figure = 0;
        }
        break;
    case 5:
        if (m_player != NULL && m_player->m_artifactHeldTime != -1.0f)
            m_figure = (unsigned int)m_player->m_artifactHeldTime;
        else
            m_figure = 0;
        break;
    case 6:
        if (m_player != NULL && m_player->m_ruinHeldTime != -1.0f)
            m_figure = (unsigned int)m_player->m_ruinHeldTime;
        else
            m_figure = 0;
        break;
    }
    if (m_figure != unk_0x160)
        unk_0x160 = m_figure;
    return 0;
}

// 0x71aa00
// The player lookup and the visibility test in the executable's
// sense (as setMode of the time panel): 0.985.
void TRIBE_Panel_Performance::setMode(int mode, int player)
{
    if (m_mode == mode) {
        if (m_player == NULL) {
            if (player < 1)
                return;
        }
        else if (m_player->m_index == player) {
            return;
        }
    }
    m_mode = mode;
    m_player = player > 0 ? m_world->m_players[player].get() : NULL;
    m_textColor = g_uiColors[ColorPreset::White];
    if (m_player != NULL)
        m_textColor = g_uiPlayerColors[m_player->m_displayColor->m_statisticsText].m_normal;
    m_kind = mode == 1 || mode == 2 ? 1 : 2;
    if (mode == 0) {
        set_visible(0);
        m_parent->handle_update();
    }
    else {
        set_visible(1);
        m_parent->handle_update();
    }
}

// 0x71aaf0
void TRIBE_Panel_Performance::start()
{
    m_world = g_game->world.get();
    m_startTime = TimeSystem::GetMilliseconds();
    m_frameTimeSum = 0.0;
}
