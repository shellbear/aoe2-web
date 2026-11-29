// tribepaneltime.cpp: the clock of the game (tribepaneltime.h).
//
// Original path: not known (provisional). The file lies at 0x71b1b0 to
// 0x71bbe0; the functions are in address order.

#include "game/ui/tribepaneltime.h"

#include <string.h>

#include <string.h>

#include "engine/core/strformat.h"
#include "engine/core/timesystem.h"
#include "engine/localization/localizationmanager.h"
#include "engine/strings/strings.h"
#include "engine/ui/font.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/panelposition.h"
#include "engine/ui/textstyle.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/comm/com_speed.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "game/world.h"
#include "game/world/worldplayer.h"
#include "keptoutofline.h"

// Defined here.

// 0xaf4178: the clock's text, which its text function returns.
static char s_clockText[0x1000];

// 0x71b1b0
TRIBE_Panel_Time::TRIBE_Panel_Time(Panel *parent)
    : Panel(parent, PanelPosition())
{
    m_handleMouseInput = 0;
    m_font = g_fontManager->GetFont(11);
    m_textColor = ui::Color(0xffffff, false);
    m_shadowColor = ui::Color(0, false);
    m_mode = 0;
    m_kind = 0;
    unk_0x148 = 0;
    unk_0x150 = 0;
    unk_0x154 = 0;
    m_world = NULL;
    m_player = NULL;
    m_startTime = 0;
    m_seconds = 0;
    unk_0x168 = 0;
}

// 0x71b390 (deleting)
// The compiler's destructor, left implicit (no declaration in the class):
// the executable has only the deleting one, scored against it. An empty one
// declared, even `inline` here (lever dv), stored the virtual table once
// more (0.98); the implicit one is exact.
KEPT_OUT_OF_LINE_CALLED(TRIBE_Panel_Time::~TRIBE_Panel_Time);

// 0x71b410
// The clock's text, outlined in the player's colour; kind 1 left, kind 2 on
// the right.
void TRIBE_Panel_Time::draw()
{
    const char *text = getClockText();
    int kind = m_kind;
    ui::DrawContext context(m_renderArea);
    context.SetFont(m_font);
    ui::TextStyle style(m_textColor, m_shadowColor, ui::TextStyle::Outlined);
    style.DrawStringInRect(&context, text, strlen(text), get_rect(), (kind != 1 ? DT_RIGHT : DT_LEFT) | DT_SINGLELINE);
    unk_0x148 = m_mode;
    unk_0x150 = m_kind;
}

// 0x71b550
int TRIBE_Panel_Time::getMode()
{
    return m_mode;
}

// 0x71b560
int TRIBE_Panel_Time::getPlayerIndex()
{
    if (m_player != NULL)
        return m_player->m_index;
    return 0;
}

// The clock's formats expanded where they are made, each argument a
// temporary of its own.
static __forceinline unsigned int formatClock(const char *format, FormatArgument a0)
{
    FormatArgument *arguments[] = {&a0};
    return FormatToBuffer(s_clockText, 0x1000, format, 1, arguments);
}

static __forceinline unsigned int formatClock(const char *format, FormatArgument a0, FormatArgument a1,
                                              FormatArgument a2, FormatArgument a3)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2, &a3};
    return FormatToBuffer(s_clockText, 0x1000, format, 4, arguments);
}

static __forceinline unsigned int formatClock(const char *format, FormatArgument a0, FormatArgument a1,
                                              FormatArgument a2, FormatArgument a3, FormatArgument a4)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2, &a3, &a4};
    return FormatToBuffer(s_clockText, 0x1000, format, 5, arguments);
}

// 0x71b580
// The clock's text: of the kind 1, the time (hours, minutes and seconds) and
// the game's speed, and in a multiplayer game the turn and its length in
// milliseconds ("TURN_LAG_TIMER_FORMAT") and the pace's three numbers; of
// the kind 2, a countdown's text of its mode with the seconds rounded up to
// fives, in tens.
// The formats' arguments made as
// temporaries of an inline helper (formatClock), so that the branches share
// their slots as the executable's do. Screen code, checked in the browser.
// The countdown's text fetched in each case, which the
// compiler merges into one call pushing the case's number, as the
// executable's (0.947).
const char *TRIBE_Panel_Time::getClockText()
{
    if (m_kind == 1) {
        int totalMinutes = m_seconds / 60;
        int hours = totalMinutes / 60;
        int minutes = totalMinutes - hours * 60;
        int seconds = m_seconds - totalMinutes * 60;
        int multiplayer = g_game->getGameOptions().pointer->mMultiPlayerKind;
        if (multiplayer == 0) {
            formatClock("%02d:%02d:%02d (%.1f)", hours, minutes, seconds, (float)g_game->world->getTimeScale());
            return s_clockText;
        }
        float lag = g_commHandler->m_speed->getTurnSeconds() * 1000.0f;
        const char *format = g_localization->GetString("TURN_LAG_TIMER_FORMAT");
        String text(format != NULL ? format : "", g_syncLogger->m_turn,
                    (unsigned int)lag);
        text += String("(%d|%d|%d)", (unsigned int)g_commHandler->m_speed->getBufferFramesRemaining(),
                       g_commHandler->m_speed->getBufferFrames(),
                       g_commHandler->m_speed->getGranularity());
        // x87.h: the time scale rounded (fstps) before it is passed.
        formatClock("%02d:%02d:%02d (%.1f), %s", hours, minutes, seconds, (float)g_game->world->getTimeScale(),
                    text);
        return s_clockText;
    }
    const char *format;
    switch (m_mode) {
    case 4:
        format = get_text(0x2c25);
        break;
    case 5:
        format = get_text(0x2c26);
        break;
    case 6:
        format = get_text(0x2c27);
        break;
    default:
        format = get_text(0x2c24);
        break;
    }
    formatClock(format, (int)(((unsigned int)m_seconds + 4) / 5 * 5) / 10);
    return s_clockText;
}

// 0x71b950
// The seconds the mode counts: since start (1), of the world's time (2), of
// the world's own clock (3), of the player's countdown (4) and of its two
// other times (5 and 6, none while they are -1).
int TRIBE_Panel_Time::handle_update()
{
    Panel::handle_update();
    switch (m_mode) {
    case 0:
        return 0;
    case 1:
        m_seconds = (TimeSystem::GetMilliseconds() - m_startTime) / 1000;
        break;
    case 2:
        m_seconds = (unsigned int)m_world->m_worldTime / 1000;
        break;
    case 3:
        // A float, read through World (a raw +0x220 misses it in the
        // browser, whose World lies 4 bytes on from +0x190).
        m_seconds = (unsigned int)static_cast<World *>(m_world)->m_countdownClock;
        break;
    case 4:
        if (m_player != NULL) {
            int countdown;
            g_game->getCountdown(WorldPlayerIndexIncludingGaia(m_player->m_index), &countdown);
            m_seconds = countdown;
        } else {
            m_seconds = 0;
        }
        break;
    case 5:
        if (m_player != NULL && m_player->m_artifactHeldTime != -1.0f)
            m_seconds = (unsigned int)m_player->m_artifactHeldTime;
        else
            m_seconds = 0;
        break;
    case 6:
        if (m_player != NULL && m_player->m_ruinHeldTime != -1.0f)
            m_seconds = (unsigned int)m_player->m_ruinHeldTime;
        else
            m_seconds = 0;
        break;
    }
    if (m_seconds != unk_0x168)
        unk_0x168 = m_seconds;
    return 0;
}

// 0x71bac0
// The player and colour lookups and the
// visibility test in the executable's sense: 0.973.
void TRIBE_Panel_Time::setMode(int mode, int player)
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
    m_shadowColor = g_uiColors[ColorPreset::Black];
    m_textColor = ui::Color(m_player != NULL
                                ? g_uiPlayerColors[m_player->m_displayColor->m_statisticsText]
                                      .m_normal.m_colorOrIndex
                                : 0xffffff,
                            false);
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

// 0x71bbc0
void TRIBE_Panel_Time::start()
{
    m_world = g_game->world.get();
    m_startTime = TimeSystem::GetMilliseconds();
}
