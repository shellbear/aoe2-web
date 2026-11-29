// timelinepanel.cpp: the achievements screen's timeline (timelinepanel.h). A
// screen: bar 0.90 or checked in the browser (the tab's screenshot). The
// DC text goes through the platform's GDI like the other panels'.

#include "game/ui/timelinepanel.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <vector>

#include <windows.h>

#include "Decomp/Placeholders.h"
#include "engine/core/strformat.h"
#include "engine/render/drawarea.h"
#include "engine/render/drawsystem.h"
#include "engine/render/palette.h"
#include "engine/render/shape.h"
#include "engine/ui/drawable.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/font.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/nullborder.h"
#include "engine/ui/rectborder.h"
#include "engine/ui/textdrawable.h"
#include "engine/ui/uicolor.h"
#include "game/baseworld.h"
#include "game/dlc/civilization.h"
#include "game/game.h"
#include "game/world.h"
#include "game/world/worldplayer.h"
#include "playerhistory.h"
#include "ucs2utf8.h"

// A format into a buffer expanded where it is made, its argument a
// temporary (a size of 0x1000 whatever the buffer's).
static __forceinline unsigned int formatText(char *buffer, const char *format, FormatArgument a0)
{
    FormatArgument *arguments[] = {&a0};
    return FormatToBuffer(buffer, 0x1000, format, 1, arguments);
}

// 0x6adfb0, a helper of the executable folded with another file's: a
// member (`this` in ecx, unread), as its callers pass it.
void Time_Line_Panel::deletePanel(TextPanel **panel)
{
    if (panel != NULL && *panel != NULL) {
        delete *panel;
        *panel = NULL;
    }
}

// 0x71bbf0
TimeLineColumn::TimeLineColumn()
{
    m_point = -1;
    m_column = -1;
    m_total = 0;
    unk_0xc = -1;
    m_player = -1;
    m_amount = 0;
    m_firstAmount = 0;
    m_secondAmount = 0;
    m_band = NULL;
    m_capacity = 0;
    m_eventCount = 0;
    m_events = NULL;
    m_band = new TimeLineBand();
}

// 0x71bcb0
// The members set in the initialiser list, as the executable
// builds them (the colours made in place, not cleared then assigned), the
// icons' size last; m_deviceMode and unk_0x134 are not set (the executable
// leaves them to /sdl's clearing of the new panel).
Time_Line_Panel::Time_Line_Panel(Panel *parent)
    : Panel(parent, PanelPosition()), unk_0x148(2), m_textColor(0xffffff, false), m_textBackground(g_uiColors[3]),
      m_textFocus(g_uiColors[3]), m_color1(0xffffff, false), m_color2(g_uiColors[3]), m_color3(0xffffff, false),
      m_color4(g_uiColors[3]), m_stripes(NULL), m_stripesWidth(0), m_stripesHeight(0), m_icons(NULL),
      m_iconWidth(0), m_iconHeight(0), unk_0x198(NULL), unk_0x19c(0), m_fill(0), m_fillColor(0xff), m_border(0),
      m_borderColor(0), m_bevel(ui::g_nullBorder)
{
    m_drawn = 1;
    m_columnCount = 0;
    m_cellCount = 0;
    m_cells = NULL;
    m_markCount = 0;
    m_marks = NULL;
    m_handleMouseInput = 0;
    m_tickStep = 0xc;
    unk_0x1e8 = 0;
    m_twoColors = 1;
    for (int i = 0; i < 10; i++) {
        m_legendTexts[i] = NULL;
        m_legendTexts2[i] = NULL;
    }
    for (int i = 0; i < 8; i++) {
        m_playerCivs[i] = NULL;
        m_playerNames[i] = NULL;
    }
    m_iconWidth = 0x10;
    m_iconHeight = 0x10;
}

// 0x71c090
TimeLineBand::TimeLineBand()
{
    m_x = -1;
    m_y = -1;
    m_height = -1;
    m_firstHeight = -1;
    m_secondHeight = -1;
}

// 0x71c0c0
TimeLineEvent::TimeLineEvent(const TimeLineEvent &other)
{
    m_type = 0xff;
    m_point = -1;
    m_time = -1;
    m_first = -1.0f;
    m_value = -1.0f;
    unk_0x18 = -1.0f;
    m_column = -1;
    m_type = other.m_type;
    m_point = other.m_point;
    m_time = other.m_time;
    m_first = other.m_first;
    m_value = other.m_value;
    unk_0x18 = other.unk_0x18;
}

// 0x71c120
TimeLineEvent::TimeLineEvent()
{
    m_type = 0xff;
    m_point = -1;
    m_column = -1;
    m_time = -1;
    m_first = -1.0f;
    m_value = -1.0f;
    unk_0x18 = -1.0f;
}

// 0x71c150
TimeLineMark::TimeLineMark()
{
    m_event = NULL;
    m_column = -1;
    m_x = 0;
    m_y = 0;
    m_height = 0;
    m_civilization = 0;
    m_player = 0;
    m_total = 0;
    unk_0x1c = 0;
    unk_0x20 = 0;
    m_iconX = 0;
    m_iconY = 0;
    m_textX = 0;
    m_textY = 0;
    unk_0x34 = 0;
    unk_0x38 = 0;
    m_textLength = 0;
    m_text2Length = 0;
    m_shown = 0;
    m_text[0] = 0;
    m_text2[0] = 0;
}

// 0x71c1e0
TimeLineColumn::~TimeLineColumn()
{
    if (m_band != NULL) {
        delete m_band;
        m_band = NULL;
    }
    for (int i = 0; i < m_eventCount; i++) {
        TimeLineEvent *event = m_events[i];
        if (event != NULL) {
            delete event;
            m_events[i] = NULL;
        }
    }
    // The executable frees the array with the scalar, sized delete (4 bytes,
    // 0x71c232), as addEvent does when it grows it.
    if (m_eventCount > 0)
        delete m_events;
}

// 0x71c250, 0x71c4a0 (deleting)
Time_Line_Panel::~Time_Line_Panel()
{
    for (int i = 0; i < m_cellCount; i++) {
        if (m_cells[i] != NULL)
            delete m_cells[i];
        m_cells[i] = NULL;
    }
    if (m_cells != NULL) {
        delete[] m_cells;
        m_cells = NULL;
    }
    for (int i = 0; i < m_markCount; i++) {
        if (m_marks[i] != NULL)
            delete m_marks[i];
        m_marks[i] = NULL;
    }
    if (m_marks != NULL) {
        delete[] m_marks;
        m_marks = NULL;
    }
    if (m_stripes != NULL) {
        delete m_stripes;
        m_stripes = NULL;
    }
    if (m_icons != NULL) {
        delete m_icons;
        m_icons = NULL;
    }
    if (unk_0x198 != NULL) {
        delete unk_0x198;
        unk_0x198 = NULL;
    }
    for (int i = 0; i < 10; i++) {
        deletePanel(&m_legendTexts[i]);
        deletePanel(&m_legendTexts2[i]);
    }
    for (int i = 0; i < 8; i++) {
        deletePanel(&m_playerCivs[i]);
        deletePanel(&m_playerNames[i]);
    }
}

// 0x71c480
TimeLineMark::~TimeLineMark()
{
    if (m_event != NULL) {
        delete m_event;
        m_event = NULL;
    }
}

// 0x71c4d0
void Time_Line_Panel::setBevel(ui::Border *bevel)
{
    m_bevel = bevel;
}

// A byte copy, as the executable expands the table's copy (lever b).
static inline void copyBytes(void *to, const void *from, unsigned int size)
{
    unsigned char *target = (unsigned char *)to;
    const unsigned char *source = (const unsigned char *)from;
    for (unsigned int i = 0; i < size; i++)
        target[i] = source[i];
}

// 0x71c510
// Returns an int (the executable sets eax to 1). The table's copy
// expanded as a byte copy and the old table freed with a scalar delete of a
// pointer's size, as the executable does (quirk kept: it was made with new[]).
int TimeLineColumn::addEvent(const TimeLineEvent *event)
{
    if (event == NULL)
        return 0;
    TimeLineEvent *copy = new TimeLineEvent(*event);
    if (m_eventCount >= m_capacity) {
        TimeLineEvent **events = new TimeLineEvent *[m_capacity + 10];
        copyBytes(events, m_events, m_capacity * 4);
        delete m_events;
        m_capacity += 10;
        m_events = events;
    }
    m_events[m_eventCount] = copy;
    m_eventCount++;
    return 1;
}

// 0x71c610
// A band's height at a step between two columns.
// The clamps as ternaries in the executable's sense, the second
// lift of the target under its own `>= 1` test (same 1.000).
float Time_Line_Panel::interpolate(int from, int to, int steps, int step)
{
    if (from < 1)
        return 0.0f;
    int target = to >= 1 ? to : 1;
    int start = from >= 2 ? from : 2;
    if (target >= 1)
        target = target < 2 ? 2 : target;
    float startValue = (float)start;
    float targetValue = (float)target;
    if (steps > 1) {
        if (step >= steps)
            return targetValue;
        startValue = (float)step / (float)steps * (targetValue - startValue) + startValue;
        if (startValue < 1.0)
            startValue += 1.0f;
    }
    return startValue;
}

// 0x71c6c0
// The fonts a named local, which gives the executable's stack
// cookie. The fonts go through FontSet::Filled (the
// held font, then std::array::fill: the executable's loop counting down over
// a pointer, where FontSet(ui::Font *) keeps the index loop textpanel.cpp
// needs), and the alignment's tests in the executable's order with a call
// per case (0.991).
void Time_Line_Panel::create_text(Panel *parent, TextPanel **out, const char *, int x, int y, int width, int height,
                                  int font, int alignment, int alignTop, int wordWrap)
{
    *out = new TextPanel(parent, ui::Rect(x, y, width, height));
    FontSet fonts(FontSet::Filled{g_fontManager->GetFont(font)});
    (*out)->set_fonts(fonts);
    if (alignment != 0) {
        if (alignTop != 0)
            (*out)->set_alignment(0, 0, 0);
        else
            (*out)->set_alignment(0, 1, 0);
    } else if (alignTop != 0) {
        (*out)->set_alignment(1, 0, 0);
    } else {
        (*out)->set_alignment(1, 1, 0);
    }
    (*out)->set_word_wrap(wordWrap != 0);
    (*out)->set_colors(m_textColor, m_textBackground);
    (*out)->m_styles[0].m_style = ui::TextStyle::Normal;
    (*out)->m_styles[1].m_forgroundColor = m_textFocus;
    (*out)->m_styles[1].m_backgroundColor = m_textBackground;
}

// 0x71c8d0
// The bevel drawn on a copy of the panel's rectangle, as the
// executable passes one (exact).
void Time_Line_Panel::draw()
{
    Palette *palette = m_renderArea->m_drawSystem->m_palette.pointer;
    m_black = (unsigned char)palette->findNearest(DAT_00adaa04);
    m_white = (unsigned char)palette->findNearest(g_rgbWhite);
    Panel::draw();
    drawBackground();
    {
        ui::DrawContext context(m_renderArea);
        m_bevel.pointer->Draw(&context, ui::Rect(m_rect));
    }
    drawAxis();
    drawBands();
    drawMarks();
    drawLegend();
}

// 0x71c9e0
// Each text's place computed first, its Position a temporary
// built at the call as in the executable. Left: the
// executable keeps SetTextColor's import in a register and calls through
// it, and lays the axis lines' sums out in another order (layout only).
void Time_Line_Panel::drawAxis()
{
    if (m_renderArea->Lock("tpnl_tml::draw_axis") != NULL) {
        int top = m_rect.y + 0x19;
        m_renderArea->FillRect(m_rect.x + 0x23, top, m_axisWidth + 0x22 + m_rect.x, top, m_black);
        int right = m_rect.x + m_axisWidth + 0x22;
        m_renderArea->FillRect(right, m_rect.y + 0x19, right, m_axisHeight + 0x19 + m_rect.y, m_black);
        int bottom = m_rect.y + m_axisHeight;
        m_renderArea->FillRect(m_rect.x + 0x23, bottom + 0x15, m_axisWidth + 0x22 + m_rect.x, bottom + 0x19, m_white);
        m_renderArea->FillRect(m_rect.x + 0x23, m_rect.y + 0x19, m_rect.x + 0x27, m_axisHeight + 0x19 + m_rect.y, m_white);
        m_renderArea->FillRect(m_rect.x + 10, m_rect.y + 0x19, m_rect.x + 0x23, m_rect.y + 0x1a, m_white);
        m_renderArea->Unlock("tpnl_tml::draw_axis");
    }
    ui::DrawContext context(m_renderArea);
    SetBkMode(m_renderArea->m_dc, 1);
    SelectObject(m_renderArea->m_dc, (HGDIOBJ)m_font1.pointer->m_font);
    char text[100];
    if (get_string(0x2c57, text, 100) != 0) {
        int x = m_rect.x + 8;
        int y = m_axisHeight + m_rect.y + 0x1d;
        SetTextColor(m_renderArea->m_dc, m_color1.ToColorRef());
        DrawString(&context, text, (unsigned int)strlen(text), ui::Position(x, y));
    }
    if (get_string(0x2c56, text, 100) != 0) {
        int x = m_rect.x + 8;
        int y = m_axisHeight + m_rect.y + 0x2c;
        SetTextColor(m_renderArea->m_dc, m_color1.ToColorRef());
        DrawString(&context, text, (unsigned int)strlen(text), ui::Position(x, y));
    }
    if (get_string(0x2c64, text, 100) != 0) {
        int x = m_rect.x + 10;
        int y = m_rect.y + 6;
        SetTextColor(m_renderArea->m_dc, m_color1.ToColorRef());
        DrawString(&context, text, (unsigned int)strlen(text), ui::Position(x, y));
    }
}

// 0x71cd80
// The stripes' branch first, the counts as shorts (exact).
void Time_Line_Panel::drawBackground()
{
    ShapeDrawOptions options;
    if (m_stripes != NULL) {
        if (m_renderArea->Lock("tpnl_tml::draw_background") == NULL)
            return;
        short across;
        if (m_stripesWidth >= m_rect.width) {
            across = 1;
        } else {
            across = m_rect.width / m_stripesWidth;
            if (across * m_stripesWidth < m_rect.width)
                across++;
        }
        short down;
        if (m_stripesHeight < m_rect.height) {
            short rows = m_rect.height / m_stripesHeight;
            down = rows * m_stripesHeight < m_rect.height ? rows + 1 : rows;
        } else {
            down = 1;
        }
        for (short row = 0; row < down; row++) {
            for (short column = 0; column < across; column++)
                m_stripes->shape_draw(m_renderArea, m_stripesWidth * column + m_rect.x, m_stripesHeight * row + m_rect.y, 0, 0, &options);
        }
        m_renderArea->Unlock("tpnl_tml::draw_background");
    } else if (m_fill != 0 && m_renderArea->Lock("tpnl_tml::draw_background2") != NULL) {
        m_renderArea->FillRect(m_rect.x, m_rect.y, m_rect.width - 1 + m_rect.x, m_rect.height - 1 + m_rect.y, m_fillColor);
        m_renderArea->Unlock("tpnl_tml::draw_background2");
    }
}

// 0x71cf70
void Time_Line_Panel::drawLegend()
{
    if (m_icons != NULL && m_icons->m_frameCount != 0) {
        int step = (m_rect.width - 0x1b) / 7;
        int y = m_rect.y + m_rect.height - 0x1a;
        int x = m_rect.x + 0x11;
        if (m_renderArea->Lock("Time_Line_Panel::draw_legend") != NULL) {
            ShapeDrawOptions options;
            m_icons->shape_draw(m_renderArea, x, y, 0, 0, &options);
            m_icons->shape_draw(m_renderArea, step + x, y, 1, 0, &options);
            m_icons->shape_draw(m_renderArea, x + step * 2, y, 2, 0, &options);
            m_icons->shape_draw(m_renderArea, x + step * 3, y, 7, 0, &options);
            m_icons->shape_draw(m_renderArea, x + step * 4, y, 8, 0, &options);
            m_icons->shape_draw(m_renderArea, x + step * 5, y, 3, 0, &options);
            m_icons->shape_draw(m_renderArea, x + step * 6, y, 9, 0, &options);
            m_renderArea->Unlock("Time_Line_Panel::draw_legend");
        }
    }
}

// 0x71d0e0
// 0.964 (the sign test, the switch, the third argument
// and the colour's bytes as the executable has them): the palette
// keeps a register the executable spills (layout only).
unsigned char Time_Line_Panel::playerPaletteIndex(int player, int which, int unused)
{
    Palette *palette = m_renderArea->m_drawSystem->m_palette.pointer;
    unsigned char white = (unsigned char)palette->findNearest(g_rgbWhite);
    if (player >= 0 && player <= m_playerCount) {
        WorldPlayer *worldPlayer = g_game->world->m_players[player].get();
        if (worldPlayer != NULL) {
            const ColorPlayerSet &set = g_uiPlayerColors[worldPlayer->m_displayColor->m_statisticsText];
            ui::Color color;
            switch (which) {
            case 0:
                color = set.m_timeline;
                break;
            case 1:
                color = set.m_timelineDark;
                break;
            default:
                color = set.m_timeline;
                break;
            }
            unsigned int value = color.ToD3DColor();
            unsigned int colorRef = (((unsigned int)(unsigned char)(value >> 0x10) << 8 | (unsigned char)(value >> 8)) << 8 |
                                     value & 0xff000000) | (unsigned char)value;
            return (unsigned char)palette->findNearest(colorRef);
        }
    }
    return white;
}

// A temporary's address, for a call that takes a draw context by pointer
// (the executable builds it last, as an argument).
static inline ui::DrawContext *temporary(ui::DrawContext &&context)
{
    return &context;
}

// 0x71d1e0
// Each measure's draw context a temporary argument, built after
// the text's length as the executable does; a named one is zeroed by /sdl
// first (a memset the executable lacks). The
// text's size zeroed once at the start, as the executable does (each mark
// starts from the last one's size, should a measure not set it): 0.849.
void Time_Line_Panel::drawMarks()
{
    ui::Position size(0, 0);
    if (m_drawn == 0)
        return;
    if (m_renderArea->Lock("tpnl_tml::new_draw_special_event") != NULL) {
        for (int i = 0; i < m_markCount; i++) {
            TimeLineMark *mark = m_marks[i];
            if (mark == NULL)
                continue;
            short frame;
            switch (mark->m_event->m_type) {
            case 0:
                m_renderArea->DrawVertLine(mark->m_x, mark->m_y, mark->m_height, m_black);
                frame = 0;
                break;
            case 1:
                m_renderArea->DrawVertLine(mark->m_x, mark->m_y, mark->m_height, m_black);
                frame = 1;
                break;
            case 2:
                m_renderArea->DrawVertLine(mark->m_x, mark->m_y, mark->m_height, m_black);
                frame = 2;
                break;
            case 3:
                frame = -1;
                break;
            case 4:
                frame = 7;
                break;
            case 5:
                frame = 8;
                break;
            case 8:
                frame = 0xd;
                break;
            case 10:
                frame = 1;
                break;
            case 0xb:
                frame = 3;
                break;
            case 0xe:
                frame = 10;
                break;
            case 0xf:
                frame = 0xb;
                break;
            case 0x13:
                frame = 0xc;
                break;
            case 0x14:
                frame = 9;
                break;
            default:
                frame = 0;
                break;
            }
            if (mark->m_shown == 1) {
                ShapeDrawOptions options;
                m_icons->shape_draw(m_renderArea, mark->m_iconX, mark->m_iconY, (int)frame, 0, &options);
            }
        }
        m_renderArea->Unlock("tpnl_tml::new_draw_special_event");
    }
    if (m_renderArea->AcquireDC("tpnl_tml::new_draw_special_event") != NULL) {
        SetBkMode(m_renderArea->m_dc, 1);
        HGDIOBJ oldFont = SelectObject(m_renderArea->m_dc, (HGDIOBJ)m_font2.pointer->m_font);
        for (int i = 0; i < m_markCount; i++) {
            TimeLineMark *mark = m_marks[i];
            if (mark == NULL || mark->m_event->m_type != 3 || mark->m_x <= m_rect.x + 0x78)
                continue;
            int y = m_axisHeight + m_rect.y + 0x1d;
            MeasureString(temporary(ui::DrawContext(m_renderArea)), mark->m_text, (unsigned int)strlen(mark->m_text), &size);
            RECT rect;
            rect.right = size.x / 2 + mark->m_x;
            rect.left = mark->m_x - size.x / 2;
            rect.bottom = size.y + y;
            rect.top = y;
            // m_color1 (+0x168, at 0x71d40a): the axis' light colour; not
            // m_color3, the black the setup gives at 0x71f854.
            SetTextColor(m_renderArea->m_dc, m_color1.ToColorRef());
            DrawTextA(m_renderArea->m_dc, mark->m_text, (int)strlen(mark->m_text), &rect, 0x101);
            y += 0xf;
            MeasureString(temporary(ui::DrawContext(m_renderArea)), mark->m_text2, (unsigned int)strlen(mark->m_text2), &size);
            rect.left = mark->m_x - size.x / 2;
            rect.top = y;
            rect.right = size.x / 2 + mark->m_x;
            rect.bottom = size.y + y;
            DrawTextA(m_renderArea->m_dc, mark->m_text2, (int)strlen(mark->m_text2), &rect, 0x101);
        }
        SelectObject(m_renderArea->m_dc, oldFont);
        m_renderArea->ReleaseDC("tpnl_tml::new_draw_special_event");
    }
}

// 0x71d640
// 0.823 (m_twoColors read once for both palette calls, as the
// executable keeps it in a register across the first; playerPaletteIndex
// does not change it). The executable keeps two calls of interpolate for a band's height,
// one in each colour's branch, hoisting only their pushes; this build merges
// them into one call before the branch. The tests, the other calls and the
// stores match in order. Both columns' widths and the carry compare as
// doubles, as in the executable. Tried: the two calls stay apart when
// the second branch calls a second function with interpolate's body (as if
// the linker had folded two identical functions into 0x71c610): 0.819; not
// kept, the second function being a guess. The
// column width's and the colours' tests the other way round (ifflip), the width's
// as !(w <= 1.0) for its NaN.
void Time_Line_Panel::drawBands()
{
    if (m_drawn == 0 || m_renderArea->Lock("tpnl_tml::new_draw_timeline") == NULL)
        return;
    for (int column = 0; column < m_columnCount; column++) {
        int nextX;
        if (column >= m_columnCount - 1)
            nextX = m_graphWidth + m_graphX;
        else
            nextX = m_cells[column + 1]->m_band->m_x;
        int x = m_cells[column]->m_band->m_x;
        int width = nextX - x;
        if (width <= 0)
            width = column >= m_columnCount - 1;
        for (int step = 0; step < width; step++) {
            int y = m_graphY;
            int nextY = y;
            float carry = 0.0f;
            for (int player = 1; player < m_playerCount; player++) {
                int cell = (player - 1) * m_columnCount + column;
                TimeLineColumn *current = m_cells[cell];
                TimeLineColumn *next = current;
                if (column < m_columnCount - 1)
                    next = m_cells[cell + 1];
                int twoColors = m_twoColors;
                unsigned char first = playerPaletteIndex(player, -(twoColors != 1) & 2, 0);
                unsigned char second = playerPaletteIndex(player, (twoColors != 1) + 1, 0);
                int lineX;
                int lineY;
                int lineHeight;
                unsigned char lineColor = first;
                int after;
                if (!(m_columnWidth <= 1.0)) {
                    TimeLineBand *from = current->m_band;
                    TimeLineBand *to = next->m_band;
                    lineX = x;
                    if (m_twoColors != 1) {
                        float height = interpolate(from->m_height, to->m_height, width, step);
                        int whole = (int)height;
                        carry += height - (float)whole;
                        if (carry >= 1.0) {
                            carry -= 1.0f;
                            whole++;
                        }
                        int bottom = m_graphY + m_graphHeight;
                        lineHeight = bottom - nextY;
                        if (nextY + whole <= bottom)
                            lineHeight = whole;
                        if (player >= m_playerCount - 1 && lineHeight + nextY < bottom)
                            lineHeight = bottom - nextY;
                        lineY = nextY;
                        after = nextY + lineHeight;
                        y = after;
                    } else {
                        float height = interpolate(from->m_height, to->m_height, width, step);
                        int whole = (int)height;
                        carry += height - (float)whole;
                        if (carry >= 1.0) {
                            carry -= 1.0f;
                            whole++;
                        }
                        int bottom = m_graphY + m_graphHeight;
                        int total = bottom - nextY;
                        if (nextY + whole <= bottom)
                            total = whole;
                        if (player >= m_playerCount - 1 && total + nextY < bottom)
                            total = bottom - nextY;
                        int firstHeight = (int)interpolate(from->m_firstHeight, to->m_firstHeight, width, step);
                        if (firstHeight < 1 && to->m_firstHeight > 0)
                            firstHeight = 1;
                        m_renderArea->DrawVertLine(x, y, firstHeight, first);
                        lineY = firstHeight + y;
                        after = y + total;
                        lineHeight = total - firstHeight;
                        y = after;
                        lineColor = second;
                    }
                } else {
                    TimeLineBand *band = current->m_band;
                    after = nextY;
                    if (m_twoColors == 1) {
                        m_renderArea->DrawVertLine(band->m_x, band->m_y, band->m_firstHeight, first);
                        band = current->m_band;
                        lineHeight = band->m_secondHeight;
                        lineX = band->m_x;
                        lineY = band->m_firstHeight + band->m_y;
                        lineColor = second;
                    } else {
                        lineHeight = band->m_height;
                        lineX = band->m_x;
                        // TODO(decomp): the executable's quirk (0x71d7c5):
                        // the line's top is the band's x, not its y.
                        lineY = band->m_x;
                    }
                }
                m_renderArea->DrawVertLine(lineX, lineY, lineHeight, lineColor);
                nextY = after;
            }
            x++;
        }
    }
    m_renderArea->Unlock("tpnl_tml::new_draw_timeline");
}

// 0x71d9d0
// The points read through PlayerHistory's
// out-of-line getter (the executable calls the linker's folded copy,
// 0x4dddb0), the players counted against m_playerCount at each pass, the
// graph's width and height from the axis's (-6, -5), and the column width's
// test in the executable's sense (`ratio < 1.0f`, the shrinking branch
// first). TimeLineColumn declared `class`, so /sdl
// clears each new one (0x30 bytes) before its constructor as in the
// executable (a `struct` it leaves alone). Left: the old tables' loop keeps
// m_cells in a register where this build reloads it, and the constants'
// stores in another order: layout only.
void Time_Line_Panel::build()
{
    if (m_cells != NULL) {
        for (int i = 0; i < m_cellCount; i++) {
            if (m_cells[i] != NULL)
                delete m_cells[i];
            m_cells[i] = NULL;
        }
        // TODO(decomp): the tables are freed with the scalar delete (the
        // executable's operator delete(p, 4)), as the original has it.
        delete m_cells;
        m_cells = NULL;
    }
    if (m_marks != NULL) {
        for (int i = 0; i < m_markCount; i++) {
            // TODO(decomp): the executable clears the table, not the entry,
            // after the first mark (kept; it then frees 0): marks after the
            // first leak on a rebuild, which the screen never asks.
            TimeLineMark **marks = m_marks;
            if (marks == NULL)
                break;
            TimeLineMark *mark = marks[i];
            if (mark != NULL) {
                delete mark;
                m_marks = NULL;
            }
        }
        delete m_marks;
        m_marks = NULL;
    }
    int width = m_rect.width - 0x3d;
    int players = (int)g_game->world->m_players.size();
    m_graphX = m_rect.x + 0x28;
    m_axisWidth = m_rect.width - 0x37;
    m_graphY = m_rect.y + 0x1a;
    m_playerCount = players;
    m_axisHeight = m_rect.height - 0x62;
    m_graphHeight = m_axisHeight - 5;
    m_bestTotal = 0;
    m_bestPoint = 0;
    m_graphWidth = m_axisWidth - 6;
    m_pointCount = 0;
    int points = 0;
    for (int i = 1; i < m_playerCount; i++) {
        WorldPlayer *player = g_game->world->m_players[i].get();
        points = player->m_history->getPointCount();
        int current = m_pointCount;
        if (current < points)
            m_pointCount = points;
        else
            points = current;
    }
    if (points == 0) {
        m_drawn = 0;
        points = 1;
        m_pointCount = 1;
    }
    float ratio = (float)width / (float)points;
    m_columnWidth = ratio;
    if (ratio < 1.0f) {
        m_columnWidth = 1.0f;
        m_columnsToFit = width;
        m_pointsToSkip = points - width;
        m_skipStep = (float)points / (float)(points - width);
        points = width;
    } else {
        m_columnsToFit = points;
        m_pointsToSkip = 0;
        m_skipStep = 0.0f;
    }
    m_columnCount = points;
    m_columnsMax = points;
    m_cellCount = (m_playerCount - 1) * points;
    m_cells = new TimeLineColumn *[m_cellCount];
    for (int i = 0; i < m_cellCount; i++)
        m_cells[i] = new TimeLineColumn();
    buildColumns();
    placeNames();
}

// 0x71dcf0
// Comparisons written with their operands in the executable's order;
// frame slots and registers otherwise. The two
// halves of each cell's point stored at +0x18 and +0x1c as the executable
// does, the player's point read through the players'
// table and the player fetched again for its events; this
// build copies `column` into the frame where the executable reads the
// parameter (layout). The event's lookup tested against true
// (the executable's `cmp al, 1`). Left besides: the
// executable tests the value of a kind 0xb and of a kind 0xc event against
// 1.0 apart, where this build shares one test (written as two separate
// `continue`s, it still shares it). The count's lookup tested
// `== true` too. The two tests clearing a flag
// apart, so that each has its own compare as in the executable
// (0.880); the first's jump is inverted (jnp/jmp against jp): layout.
// The time mark's cell by the point, a behaviour fix (0.886).
void Time_Line_Panel::buildColumn(int point, int column, int withTime)
{
    TimeLineEvent event;
    int total = 0;
    float first;
    float second;
    for (int player = 1; player < m_playerCount; player++) {
        g_game->world->m_players[player].get()->m_history->getPoint(0, point, &first, &second);
        total += (int)(first + second);
    }
    if (total > m_bestTotal) {
        m_bestTotal = total;
        m_bestPoint = point;
    }
    for (int player = 1; player < m_playerCount; player++) {
        TimeLineColumn *cell = m_cells[(player - 1) * m_columnCount + column];
        g_game->world->m_players[player].get()->m_history->getPoint(0, point, &first, &second);
        cell->m_column = column;
        cell->m_point = point;
        cell->m_total = total;
        cell->unk_0xc = -1;
        cell->m_amount = (int)(first + second);
        cell->m_firstAmount = (int)first;
        cell->m_player = player;
        cell->m_secondAmount = (int)second;
        WorldPlayer *worldPlayer = g_game->world->m_players[player].get();
        int index;
        char count;
        if (worldPlayer != NULL && worldPlayer->m_history->countEventsAtPoint(point, &index, &count) == true) {
            for (int i = 0; i < (int)(unsigned char)count; i++) {
                PlayerHistoryEvent *found;
                if (worldPlayer->m_history->getEvent(index + i, &found) != true)
                    continue;
                char type = found->m_type;
                bool shown = true;
                if (type == 0xb && found->m_value != 1.0f)
                    shown = false;
                if (type == 0xc && found->m_value != 1.0f)
                    shown = false;
                if (shown) {
                    event.m_type = type;
                    event.m_first = found->m_first;
                    event.m_column = column;
                    event.m_time = found->m_time;
                    event.m_value = found->m_value;
                    event.m_point = point;
                    cell->addEvent(&event);
                }
            }
        }
    }
    if (withTime == 1) {
        event.m_first = (float)total;
        event.m_column = column;
        event.m_type = 3;
        event.m_point = point;
        event.m_time = 0;
        event.m_value = 0.0f;
        // The cell indexed by the point (0x71df21: `[ecx + edi*4]`,
        // edi the point), not cell 0: with cell 0 every time mark sat at
        // the first column, where drawMarks leaves them out, and the
        // timeline lost its population and time labels. TODO(decomp): the
        // executable's quirk, kept: the point, not the column, so with
        // points skipped a mark goes to a later column (or past the first
        // player's row).
        m_cells[point]->addEvent(&event);
    }
}

// 0x71df60
void Time_Line_Panel::setFont1(ui::Font *font)
{
    m_font1 = font;
}

// 0x71dfa0
void Time_Line_Panel::setColor1(ui::Color color)
{
    m_color1 = color;
}

// 0x71dfc0
// The stripes' shape from a file: none for no name; 1 when it is loaded
// (the shape's frame 0 measured), else 0.
int Time_Line_Panel::setStripesFile(const char *name)
{
    if (m_stripes != NULL) {
        delete m_stripes;
        m_stripes = NULL;
        m_stripesWidth = 0;
        m_stripesHeight = 0;
    }
    if (name == NULL || *name == 0)
        return 0;
    m_stripes = TShape::Load(name, 0, (StoragePoint)0x12);
    int left;
    int top;
    int right;
    int bottom;
    m_stripes->shape_minmax(&left, &top, &right, &bottom, 0);
    m_stripesWidth = (short)(right - left + 1);
    m_stripesHeight = (short)(bottom - top + 1);
    return 1;
}

// 0x71e080
// The stripes' shape of a name (".shp" added to one without an extension)
// and a resource; "none" or no name loads the resource alone, if there is
// one. 1 when a shape is there (its frame 0 measured), else 0.
// 0.962 (0.554 with helpers the compiler kept out of line): the
// two formats are two calls the compiler merges, as in the executable (a
// ternary on the format scores 0.915); the formatting's argument and its
// list sit in other frame slots (layout only).
int Time_Line_Panel::setStripes(const char *name, int resourceId)
{
    if (m_stripes != NULL) {
        delete m_stripes;
        m_stripes = NULL;
        m_stripesWidth = 0;
        m_stripesHeight = 0;
    }
    if (name != NULL && *name != 0 && _stricmp(name, "none") != 0) {
        char buffer[260];
        if (strchr(name, '.') == NULL) {  // strchr as the executable
            formatText(buffer, "%s.shp", name);
        } else {
            formatText(buffer, "%s", name);
        }
        m_stripes = TShape::Load(buffer, resourceId, (StoragePoint)0x12);
    } else if (resourceId != -1) {
        m_stripes = TShape::Load("", resourceId, (StoragePoint)0x12);
    }
    if (m_stripes == NULL)
        return 0;
    int left;
    int top;
    int right;
    int bottom;
    m_stripes->shape_minmax(&left, &top, &right, &bottom, 0);
    m_stripesWidth = (short)(right - left + 1);
    m_stripesHeight = (short)(bottom - top + 1);
    return 1;
}

// 0x71e1e0
void Time_Line_Panel::setFont2(ui::Font *font)
{
    m_font2 = font;
}

// 0x71e220
void Time_Line_Panel::setColor3(ui::Color color)
{
    m_color3 = color;
}

// 0x71e240
void Time_Line_Panel::placeNames()
{
    for (int player = 1; player < m_playerCount; player++) {
        char civilization[128];
        char name[128];
        civilization[0] = 0;
        name[0] = 0;
        WorldPlayer *worldPlayer = g_game->world->m_players[player].get();
        if (worldPlayer == NULL)
            continue;
        g_game->getTypedStringWithValue(0x69, (int)worldPlayer->m_civilization.pointer->m_id, 0, civilization, 0x80);
        CopyText(name, worldPlayer->getName(0).cString());
        TimeLineBand *band = m_cells[(player - 1) * m_columnCount]->m_band;
        int height = band->m_height;
        int y = band->m_y - m_rect.y;
        if (height > 0) {
            m_playerNames[player - 1]->set_text(name, std::vector<TextFontChange>());
            m_playerNames[player - 1]->set_visible(1);
            m_playerCivs[player - 1]->set_text(civilization, std::vector<TextFontChange>());
            m_playerCivs[player - 1]->set_visible(1);
            int top = (height * 2) / 5 + y;
            m_playerNames[player - 1]->set_fixed_position(ui::Rect(0x29, top - 0x10, 500, 0x10));
            m_playerCivs[player - 1]->set_fixed_position(ui::Rect(0x29, top, 500, 0x10));
        }
    }
}

// 0x71e4b0
void Time_Line_Panel::setFont3(ui::Font *font)
{
    m_font3 = font;
}

// 0x71e4f0
// The result as two returns
// (retflag).
// Checked against the instructions: the tests, the stores and the
// returned `shown` match; the text of kind 9 sits under its icon (not at
// 0, which scores higher but is wrong; 0.742 returning an int). The executable keeps these locals in its frame
// and writes the three text cases out with a jump table (layout only).
// Comparisons are written with their operands in the executable's
// order.
// The locals set before the test of the mark, and the icon's switch
// with a case 0 and a body per case, as the executable's one-level table
// (a jump table). Its text switch has the bodies of the kinds 0 and 2 twice
// (two copies of the same code); written twice here the compiler merges them
// (0.768), so they stay one body. The icon's
// and the texts' place tests the other way round (ifflip).
// boolscan's setne on +0x1c is the executable's too (through a
// frame copy of the frame count): no bool field. The icon's test is
// `shown == 1` as the executable's cmp (same 0.781).
// `iconX` declared at the top (declup.py; 0.784).
int Time_Line_Panel::placeMark(TimeLineMark *mark)
{
    int iconX = 0;
    int width = 0;
    int height = 0;
    int shown = 0;
    int iconY = 0;
    if (mark == NULL)
        return 0;
    short frame;
    switch (mark->m_event->m_type) {
    case 0:
        frame = 0;
        break;
    case 1:
        frame = 1;
        break;
    case 10:
        frame = 1;
        break;
    case 2:
        frame = 2;
        break;
    case 3:
        frame = -1;
        break;
    case 4:
        frame = 7;
        break;
    case 5:
        frame = 8;
        break;
    case 8:
        frame = 0xd;
        break;
    case 0xb:
        frame = 3;
        break;
    case 0xe:
        frame = 10;
        break;
    case 0xf:
        frame = 0xb;
        break;
    case 0x13:
        frame = 0xc;
        break;
    case 0x14:
        frame = 9;
        break;
    default:
        frame = 0;
        break;
    }
    if (m_icons == NULL) {
        width = 0x10;
        height = 0x10;
    } else {
        int frames = m_icons->m_frameCount;
        shown = frames != 0;
        if (frames > frame && frame >= 0) {
            if (frames != 0) {
                m_icons->shape_bounds((int)frame, &width, &height);
                if (width <= 0 || height <= 0)
                    shown = 0;
                if (shown == 1) {
                    if (height > mark->m_height + 2)
                        shown = 0;
                    else
                        iconY = mark->m_height / 2 + mark->m_y - height / 2;
                    if (width / 2 + mark->m_x <= m_graphWidth + m_graphX && mark->m_x - width / 2 >= m_graphX)
                        iconX = mark->m_x - width / 2;
                    else
                        shown = 0;
                }
            }
        } else {
            shown = 0;
        }
    }
    int textX = 0;
    int textY = 0;
    int length;
    switch (mark->m_event->m_type) {
    case 0:
    case 2:
        length = (int)strlen(mark->m_text);
        mark->m_textLength = length;
        length *= m_font2.pointer->m_width;
        if (mark->m_x + 2 + length >= m_graphWidth + m_graphX)
            textX = m_graphX - length + m_graphWidth - 3;
        else
            textX = mark->m_x + 2;
        {
            int fontHeight = m_font2.pointer->m_height;
            int top = mark->m_y - fontHeight + mark->m_height - 2;
            if (m_graphY >= top)
                textY = m_graphY + 2;
            else if (top < m_graphHeight + m_graphY)
                textY = mark->m_height - 2 + (mark->m_y - fontHeight);
            else
                textY = m_graphHeight - fontHeight + m_graphY - 3;
        }
        break;
    case 1:
        length = (int)strlen(mark->m_text);
        mark->m_textLength = length;
        length *= m_font2.pointer->m_width;
        if (mark->m_x + 2 + length >= m_graphWidth + m_graphX)
            textX = m_graphX - length + m_graphWidth - 8;
        else
            textX = mark->m_x + 2;
        if (mark->m_y + 2 + m_font2.pointer->m_height >= m_graphY + m_graphHeight)
            textY = m_graphHeight - m_font2.pointer->m_height + m_graphY - 2;
        else
            textY = mark->m_y + 2;
        break;
    case 9: {
        int charWidth = m_font2.pointer->m_width;
        int fits;
        if (m_graphWidth + m_graphX < charWidth * (int)strlen(mark->m_text) + mark->m_x)
            fits = (m_graphX - mark->m_x + m_graphWidth) / charWidth;
        else
            fits = (int)strlen(mark->m_text);
        mark->m_textLength = fits;
        if (fits > 2)
            mark->m_textLength = 2;
        int fontHeight = m_font2.pointer->m_height;
        if (m_graphHeight + m_graphY < height + 1 + fontHeight + iconY)
            iconY = m_graphHeight - fontHeight - height - 1 + m_graphY;
        textY = height + 1 + iconY;
        textX = iconX;
        break;
    }
    }
    mark->m_iconX = iconX;
    mark->m_iconY = iconY;
    mark->m_textY = textY;
    mark->m_textX = textX;
    if (shown != 0)
        return 1;
    return 0;
}

// 0x71e9e0
void Time_Line_Panel::setColor2(ui::Color color)
{
    m_color2 = color;
}

// 0x71ea00
void Time_Line_Panel::setFont4(ui::Font *font)
{
    m_font4 = font;
}

// 0x71ea40
void Time_Line_Panel::setColor4(ui::Color color)
{
    m_color4 = color;
}

// 0x71ea60
// The legend's icons from a file, as setStripesFile; the marks' texts set
// again after.
int Time_Line_Panel::setLegendIconsFile(const char *name)
{
    if (m_icons != NULL) {
        delete m_icons;
        m_icons = NULL;
        m_iconWidth = 0;
        m_iconHeight = 0;
    }
    if (name == NULL || *name == 0)
        return 0;
    m_icons = TShape::Load(name, 0, (StoragePoint)0x12);
    int left;
    int top;
    int right;
    int bottom;
    m_icons->shape_minmax(&left, &top, &right, &bottom, 0);
    m_iconWidth = (short)(right - left + 1);
    m_iconHeight = (short)(bottom - top + 1);
    for (int i = 0; i < m_markCount; i++) {
        if (m_marks[i] != NULL)
            setMarkText(m_marks[i]);
    }
    return 1;
}

// 0x71eb50
// The legend's icons of a name and a resource, as setStripes; the marks'
// texts set again after.
int Time_Line_Panel::setLegendIcons(const char *name, int resourceId)
{
    if (m_icons != NULL) {
        delete m_icons;
        m_icons = NULL;
        m_iconWidth = 0;
        m_iconHeight = 0;
    }
    if (name != NULL && *name != 0 && _stricmp(name, "none") != 0) {
        char buffer[260];
        if (strchr(name, '.') == NULL) {  // strchr as the executable
            formatText(buffer, "%s.shp", name);
        } else {
            formatText(buffer, "%s", name);
        }
        m_icons = TShape::Load(buffer, resourceId, (StoragePoint)0x12);
    } else if (resourceId != -1) {
        m_icons = TShape::Load("", resourceId, (StoragePoint)0x12);
    }
    if (m_icons == NULL)
        return 0;
    int left;
    int top;
    int right;
    int bottom;
    m_icons->shape_minmax(&left, &top, &right, &bottom, 0);
    m_iconWidth = (short)(right - left + 1);
    m_iconHeight = (short)(bottom - top + 1);
    for (int i = 0; i < m_markCount; i++) {
        if (m_marks[i] != NULL)
            setMarkText(m_marks[i]);
    }
    return 1;
}

// 0x71ece0
// 1, or 0 for no mark (no caller reads it).
int Time_Line_Panel::setMarkText(TimeLineMark *mark)
{
    if (mark == NULL)
        return 0;
    char text[50];
    switch (mark->m_event->m_type) {
    case 0:
        if (get_string(0x106a, text, 0x32) != 0)
            formatMessage(mark->m_text, "%s", (const char *)text);
        else
            mark->m_text[0] = 0;
        break;
    case 1:
        if (get_string(0x106b, text, 0x32) != 0)
            formatMessage(mark->m_text, "%s", (const char *)text);
        else
            mark->m_text[0] = 0;
        break;
    case 2:
        if (get_string(0x106c, text, 0x32) != 0)
            formatMessage(mark->m_text, "%s", (const char *)text);
        else
            mark->m_text[0] = 0;
        break;
    case 3: {
        formatMessage(mark->m_text, "%ld", (long)mark->m_total);
        mark->m_textLength = (int)strlen(mark->m_text);
        int minutes = 0;
        int hours = 0;
        int seconds = static_cast<World *>(g_game->world.get())->m_timeSlice * mark->m_column;
        if (seconds > 0x3b) {
            minutes = seconds / 0x3c;
            if (minutes > 0x3b) {
                hours = minutes / 0x3c;
                minutes %= 0x3c;
            }
        }
        formatMessage(text, "%1ld:%02ld", (long)hours, (long)minutes);
        formatMessage(mark->m_text2, "%s", (const char *)text);
        mark->m_text2Length = (int)strlen(mark->m_text2);
        break;
    }
    case 0xd:
    case 0x10:
    case 0x11:
    case 0x12:
        mark->m_text2[0] = 0;
        // fallthrough
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 0xb:
    case 0xc:
        mark->m_text[0] = 0;
        break;
    case 0xe:
    case 0xf:
    case 0x13:
    case 0x14:
        break;
    default:
        mark->m_text2[0] = 0;
        mark->m_text[0] = 0;
        break;
    }
    mark->m_shown = placeMark(mark);
    char type = mark->m_event->m_type;
    if (type == 6 || type == 7 || type == 0xc)
        mark->m_shown = 0;
    return 1;
}

// 0x71ef00
// Below the bar: the calls and tests in order; frame slots and registers
// (the flags as ints and the two fractions computed before the
// loop, as the executable has them).
// Comparisons written with their operands in the executable's order;
// the skip branch first under the inverted test
// (as the executable lays it out), both carries compared with the double
// 1.0 and the column's carry less 1.0 in double (the executable's
// cvtss2sd/comisd and subsd; the same values, both exact), the threshold
// `>= 1`, the time count as a ternary (0.966).
void Time_Line_Panel::buildColumns()
{
    int skipped = 0;
    float skipStep = 0.0f;
    float skipCarry = 0.0f;
    int toSkip = m_pointsToSkip;
    if (toSkip > 0)
        skipStep = m_skipStep;
    float columnWidth = m_columnWidth;
    int sinceSkip = 0;
    int sinceTime = 0;
    int withTime = 1;
    int threshold = (int)skipStep - 1;
    int baseThreshold = 1;
    if (threshold >= 1)
        baseThreshold = threshold;
    int x = m_graphX;
    int whole = (int)columnWidth;
    float skipFraction = skipStep - (float)(int)skipStep;
    float columnFraction = columnWidth - (float)whole;
    float carry = 0.0f;
    if (m_columnsToFit < 0xc)
        m_tickStep = 1;
    else
        m_tickStep = (int)((float)(m_columnsToFit - 1) / 12.0f);
    int point = 0;
    int column = 0;
    int currentThreshold = baseThreshold;
    for (; point < m_pointCount && column < m_columnsMax; point++) {
        int hasEvent = 0;
        for (int player = 1; player < m_playerCount; player++) {
            PlayerHistoryEvent *event;
            if (g_game->world->m_players[player].get()->m_history->findEventAtPoint(point, &event))
                hasEvent = 1;
        }
        if (toSkip > 0 && hasEvent != 1 && skipped < m_pointsToSkip && sinceSkip >= currentThreshold) {
            skipCarry += skipFraction;
            currentThreshold = baseThreshold;
            if (skipCarry >= 1.0) {
                skipCarry -= 1.0f;
                currentThreshold = baseThreshold + 1;
            }
            skipped++;
            sinceSkip = 0;
        } else {
            buildColumn(point, column, withTime);
            placeColumn(column, x);
            carry += columnFraction;
            int step = whole;
            if (carry >= 1.0) {
                step = whole + 1;
                carry -= 1.0;
            }
            x += step;
            int next = sinceTime + 1;
            sinceSkip++;
            column++;
            sinceTime = next < m_tickStep ? next : 0;
            withTime = next >= m_tickStep;
        }
    }
    buildMarks();
}

// 0x71f170
// 0.990 (its tests, the carry's double compare
// and the band's stores through the cell as the executable has them).
int Time_Line_Panel::placeColumn(int column, int x)
{
    if (column < 0 || column >= m_columnCount)
        return 0;
    float graphHeight = (float)m_graphHeight;
    float carry = 0.0f;
    int y = 0;
    int players = m_playerCount;
    for (int player = 1; player < players; player++) {
        TimeLineColumn *cell = m_cells[(player - 1) * m_columnCount + column];
        int height;
        if (cell->m_amount <= 0) {
            height = 0;
        } else {
            float exact = (float)cell->m_amount / (float)cell->m_total * graphHeight;
            height = (int)exact;
            if (height < 2) {
                height = 2;
            } else {
                carry += exact - (float)height;
                if (carry >= 1.0) {
                    carry -= 1.0f;
                    height++;
                }
            }
            if (y + height > m_graphHeight) {
                height = m_graphHeight - y;
                if (height < 0)
                    height = 0;
            }
        }
        int last = players - 1;
        if (player == last && last >= 1) {
            for (int other = last; other >= 1; other--) {
                if (m_cells[(other - 1) * m_columnCount + column]->m_amount > 0) {
                    height = m_graphHeight - y;
                    break;
                }
            }
        }
        cell->m_band->m_x = x;
        cell->m_band->m_y = m_graphY + y;
        cell->m_band->m_height = height;
        cell->m_band->m_firstHeight = 0;
        cell->m_band->m_secondHeight = 0;
        if (cell->m_amount > 0) {
            if (cell->m_firstAmount >= 0) {
                int first = (int)((float)height * ((float)cell->m_firstAmount / (float)cell->m_amount) + 0.5);
                if (first < 1)
                    first = 1;
                cell->m_band->m_firstHeight = first;
                cell->m_band->m_secondHeight = height - first;
            } else {
                cell->m_band->m_firstHeight = 0;
                cell->m_band->m_secondHeight = height;
            }
        }
        y += height;
        players = m_playerCount;
    }
    return 1;
}

// 0x71f380
// 0.996: TimeLineMark declared `class`, for /sdl's
// clearing after `new` (see 0x71d9d0).
bool Time_Line_Panel::buildMarks()
{
    unsigned int count = 0;
    for (int column = 0; column < m_columnCount; column++) {
        for (int player = 1; player < m_playerCount; player++) {
            TimeLineColumn *cell = m_cells[(player - 1) * m_columnCount + column];
            for (int i = 0; i < cell->m_eventCount; i++) {
                if (cell->m_events[i] != NULL)
                    count++;
            }
        }
    }
    m_markCount = count;
    m_marks = new TimeLineMark *[count];
    for (int i = 0; i < m_markCount; i++)
        m_marks[i] = NULL;
    int next = 0;
    for (int column = 0; column < m_columnCount; column++) {
        for (int player = 1; player < m_playerCount; player++) {
            TimeLineColumn *cell = m_cells[(player - 1) * m_columnCount + column];
            WorldPlayer *worldPlayer = g_game->world->m_players[player].get();
            for (int i = 0; i < cell->m_eventCount; i++) {
                TimeLineEvent *event = cell->m_events[i];
                if (event == NULL)
                    continue;
                TimeLineMark *mark = new TimeLineMark();
                mark->m_column = event->m_point;
                mark->m_x = cell->m_band->m_x;
                mark->m_y = cell->m_band->m_y;
                mark->m_height = cell->m_band->m_height;
                mark->m_civilization = (unsigned char)worldPlayer->m_civilization.pointer->m_id;
                mark->m_player = (unsigned char)player;
                mark->m_total = cell->m_total;
                mark->m_event = event;
                cell->m_events[i] = NULL;
                setMarkText(mark);
                m_marks[next] = mark;
                next++;
            }
        }
    }
    return false;
}

// 0x71f6c0
// The legend's texts formatted through
// formatText, its argument a temporary. The last
// column's two texts are formatted from " " without arguments, as the
// executable does (a behaviour fix: they were shown); 0.999.
// The legend's twenty texts start as " " (0x9ae410), not "" (a
// behaviour fix).
void Time_Line_Panel::setup(int x, int y, int width, int height, ui::Font *font1, ui::Font *font2, ui::Font *font3,
                            ui::Font *font4, const char *background, const char *legend, int, int fill,
                            int fillColor, int border, int borderColor)
{
    set_fixed_position(ui::Rect(x, y, width, height));
    m_fill = fill;
    m_fillColor = (unsigned char)fillColor;
    m_border = border;
    m_borderColor = (unsigned char)borderColor;
    if (border != 0)
        m_bevel = new ui::RectBorder(ui::Color((unsigned int)m_borderColor, true), 1);
    setFont1(font1);
    setFont2(font2);
    setFont3(font3);
    setFont4(font4);
    setColor1(ui::Color(0xffffff, false));
    setColor2(ui::Color(0, false));
    setColor3(ui::Color(0, false));
    setColor4(ui::Color(0xffffff, false));
    setStripesFile(background);
    setLegendIconsFile(legend);
    for (int i = 0; i < 10; i++) {
        create_text(this, &m_legendTexts[i], NULL, 0, 0, 0, 0, 0xd, 0, 0, 0);
        m_legendTexts[i]->set_text(" ", std::vector<TextFontChange>());
        m_legendTexts[i]->set_colors(m_textColor, m_textBackground);
        m_legendTexts[i]->set_visible(1);
        create_text(this, &m_legendTexts2[i], NULL, 0, 0, 0, 0, 0xd, 0, 0, 0);
        m_legendTexts2[i]->set_text(" ", std::vector<TextFontChange>());
        m_legendTexts2[i]->set_colors(m_textColor, m_textBackground);
        m_legendTexts2[i]->set_visible(1);
    }
    ui::Color shadow(0xe0e0e0, false);
    for (int i = 0; i < 8; i++) {
        create_text(this, &m_playerCivs[i], NULL, 0, 0, 0, 0, 0x11, 0, 0, 0);
        m_playerCivs[i]->set_text("", std::vector<TextFontChange>());
        m_playerCivs[i]->set_colors(m_textBackground, shadow);
        m_playerCivs[i]->set_visible(0);
        m_playerCivs[i]->m_styles[0].m_style = ui::TextStyle::DropShadow;
        create_text(this, &m_playerNames[i], NULL, 0, 0, 0, 0, 0x11, 0, 0, 0);
        m_playerNames[i]->set_text("", std::vector<TextFontChange>());
        m_playerNames[i]->set_colors(m_textBackground, shadow);
        m_playerNames[i]->set_visible(0);
        m_playerNames[i]->m_styles[0].m_style = ui::TextStyle::DropShadow;
    }
    int step = (m_rect.width - 0x1b) / 7;
    int panelHeight = m_rect.height;
    // The legend's seven columns, each a text of the string table over a
    // second, written out one by one (the executable has no loop here),
    // each text copied through "%s" first.
    char text[50];
    char formatted[50];
#define TIMELINE_LEGEND_TEXT(id, label)                                    \
    if (get_string(id, text, 0x32) == 1) {                                 \
        formatText(formatted, "%s", text);                                 \
        (label)->set_text(formatted, std::vector<TextFontChange>());       \
    }
    TIMELINE_LEGEND_TEXT(0x2c60, m_legendTexts[0]);
    TIMELINE_LEGEND_TEXT(0x2c63, m_legendTexts2[0]);
    TIMELINE_LEGEND_TEXT(0x2c61, m_legendTexts[1]);
    TIMELINE_LEGEND_TEXT(0x2c63, m_legendTexts2[1]);
    TIMELINE_LEGEND_TEXT(0x2c62, m_legendTexts[2]);
    TIMELINE_LEGEND_TEXT(0x2c63, m_legendTexts2[2]);
    TIMELINE_LEGEND_TEXT(0x2c58, m_legendTexts[3]);
    TIMELINE_LEGEND_TEXT(0x2c5b, m_legendTexts2[3]);
    TIMELINE_LEGEND_TEXT(0x2c58, m_legendTexts[4]);
    TIMELINE_LEGEND_TEXT(0x2c5c, m_legendTexts2[4]);
    TIMELINE_LEGEND_TEXT(0x2c59, m_legendTexts[5]);
    TIMELINE_LEGEND_TEXT(0x2c5d, m_legendTexts2[5]);
    // TODO(decomp): the last column's two texts are read but formatted from
    // " " with no argument (0x7201de, 0x72024b), so the original shows them
    // blank.
#define TIMELINE_LEGEND_BLANK(id, label)                                   \
    if (get_string(id, text, 0x32) == 1) {                                 \
        FormatToBuffer(formatted, 0x1000, " ", 0, NULL);                   \
        (label)->set_text(formatted, std::vector<TextFontChange>());       \
    }
    TIMELINE_LEGEND_BLANK(0x2c5a, m_legendTexts[6]);
    TIMELINE_LEGEND_BLANK(0x2c5e, m_legendTexts2[6]);
#undef TIMELINE_LEGEND_BLANK
#undef TIMELINE_LEGEND_TEXT
    m_legendTexts[0]->set_fixed_position(ui::Rect(0x1f, panelHeight - 0x20, step - 0x10, 0x10));
    m_legendTexts2[0]->set_fixed_position(ui::Rect(0x1f, panelHeight - 0x14, step - 0x10, 0x10));
    m_legendTexts[1]->set_fixed_position(ui::Rect(step + 0x1f, panelHeight - 0x20, step - 0x10, 0x10));
    m_legendTexts2[1]->set_fixed_position(ui::Rect(step + 0x1f, panelHeight - 0x14, step - 0x10, 0x10));
    m_legendTexts[2]->set_fixed_position(ui::Rect(step * 2 + 0x1f, panelHeight - 0x20, step - 0x10, 0x10));
    m_legendTexts2[2]->set_fixed_position(ui::Rect(step * 2 + 0x1f, panelHeight - 0x14, step - 0x10, 0x10));
    m_legendTexts[3]->set_fixed_position(ui::Rect(step * 3 + 0x1f, panelHeight - 0x20, step - 0x10, 0x10));
    m_legendTexts2[3]->set_fixed_position(ui::Rect(step * 3 + 0x1f, panelHeight - 0x14, step - 0x10, 0x10));
    m_legendTexts[4]->set_fixed_position(ui::Rect(step * 4 + 0x1f, panelHeight - 0x20, step - 0x10, 0x10));
    m_legendTexts2[4]->set_fixed_position(ui::Rect(step * 4 + 0x1f, panelHeight - 0x14, step - 0x10, 0x10));
    m_legendTexts[5]->set_fixed_position(ui::Rect(step * 5 + 0x1f, panelHeight - 0x20, step - 0x10, 0x10));
    m_legendTexts2[5]->set_fixed_position(ui::Rect(step * 5 + 0x1f, panelHeight - 0x14, step - 0x10, 0x10));
    m_legendTexts[6]->set_fixed_position(ui::Rect(step * 6 + 0x1f, panelHeight - 0x20, step - 0x10, 0x10));
    m_legendTexts2[6]->set_fixed_position(ui::Rect(step * 6 + 0x1f, panelHeight - 0x14, step - 0x10, 0x10));
}
