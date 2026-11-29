// achievementsscreen.cpp: the end-of-game statistics screen
// (achievementsscreen.h). Its scale helpers are local to the file; the slot
// functions follow the vtable's order in the executable.
//
// A screen: bar 0.90 or checked in the browser (a Hard game lost and a game
// won, each tab clicked and shot, the exit leading to the main menu).
// The frame of 0x69dae0 and 0x6a08e0 differs from the
// executable's (locals for the arrays of the best; temporaries' slots).

#include "game/ui/achievementsscreen.h"

#include <string.h>

#include <algorithm>
#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/core/strformat.h"
#include "engine/localization/localizationmanager.h"
#include "engine/render/drawarea.h"
#include "engine/render/shape.h"
#include "engine/resource/resourcename.h"
#include "engine/filesystem/filepath.h"
#include "engine/sound/soundmanager.h"
#include "engine/ui/bevelledborder.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/font.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/looks.h"
#include "engine/ui/panelsystem.h"
#include "engine/ui/screenstack.h"
#include "engine/ui/uicolor.h"
#include "game/baseworld.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/comm/providers/icomm_provider.h"
#include "game/comm/providers/icomm_stats.h"
#include "game/dlc/gamedataset.h"
#include "game/game.h"
#include "game/settings/hotkeyhandler.h"
#include "game/settings/gameoptions.h"
#include "game/sound/gamesoundeffectsmanager.h"
#include "game/ui/helptext.h"
#include "game/ui/timelinepanel.h"
#include "game/world.h"
#include "game/world/worldplayer.h"
#include "techtree.h"
#include "ucs2utf8.h"
#include "victoryconditions.h"
#include "keptoutofline.h"

extern int g_quitRequested;

// A text of the string tables, "" when there is none. Inline: the binary
// expands it at every use.
static inline const char *localizedText(int id)
{
    if (id == -2)
        return "";
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// The colour of a player's set at the place the screen reads (+0x28).
static inline const ui::Color &playerColor(int index)
{
    return *reinterpret_cast<const ui::Color *>(reinterpret_cast<const char *>(&g_uiPlayerColors[index]) + 0x28);
}

// From the design's 800 by 600 to the screen's 1024 by 768 and the area of a
// wider one.

// 0x69f5a0
int scaleWidth(int value)
{
    return (int)((768.0f / 600.0f) * (float)value);
}

// 0x69f5d0
int scaleHeight(int value)
{
    return (int)((1025.0f / 800.0f) * (float)value);
}

// 0x69f600
int scaleX(int value)
{
    return (int)((float)value * (1025.0f / 800.0f) + 171.0f);
}

// 0x69f630
int scaleY(int value)
{
    return (int)((float)value * (768.0f / 600.0f));
}

// 0x5437e0
AchievementsSequenceItem::AchievementsSequenceItem(const String &title, int unk) : m_title(title), unk_0x14(unk)
{
}

// 0x5438f0
void AchievementsSequenceItem::play(std::function<void()> onDone, std::shared_ptr<void> keep)
{
    g_screenStack->push(new AchievementsScreen(*this, onDone));
}

// 0x543880 (deleting)
KEPT_OUT_OF_LINE_CALLED(AchievementsSequenceItem::~AchievementsSequenceItem);

// A value assigned as the executable assigns it: copied (String's 0x432970),
// never moved.
template <class T>
static __forceinline void copyAssign(T &to, const T &from)
{
    to = from;
}

// A format expanded where it is made, its arguments temporaries of their
// own.
static __forceinline unsigned int formatTime(char *buffer, const char *format, FormatArgument a0)
{
    FormatArgument *arguments[] = {&a0};
    return FormatToBuffer(buffer, 0x1000, format, 1, arguments);
}

static __forceinline unsigned int formatTime(char *buffer, const char *format, FormatArgument a0, FormatArgument a1)
{
    FormatArgument *arguments[] = {&a0, &a1};
    return FormatToBuffer(buffer, 0x1000, format, 2, arguments);
}

static __forceinline unsigned int formatTime(char *buffer, const char *format, FormatArgument a0, FormatArgument a1,
                                             FormatArgument a2)
{
    FormatArgument *arguments[] = {&a0, &a1, &a2};
    return FormatToBuffer(buffer, 0x1000, format, 3, arguments);
}

// 0x69dae0
// Below the bar: the calls, their arguments and the stores in order; the
// screen's name is copied by CopyText<260> (0x485fb0), and the
// temporaries take other frame slots (the early clearing
// of the panels and the cells' rep stosd follow the executable).
// The time's three numbers are longs (the
// format's arguments of type 3), the names' and teams' colours copies of
// the globals, the player's name copied in (copyAssign);
// the time's format through formatTime. Left: the colour mixing loop's
// pointer and bound, the frame. Nullscan's double null in the
// names' loop is playerName's zero fill, which this build makes too (with
// immediates where the executable keeps 0 in edx for getName's argument):
// a register, not a source form.
// 0.874 with the column helps' text moved in from a
// String temporary (state 0x3f, the MovedText form) and the exit button
// kept in a local for its hot key (the executable loads it once).
// `hours` is declared after `minutes` and `seconds` (declup.py),
// just above its first use.
AchievementsScreen::AchievementsScreen(const AchievementsSequenceItem &item, const std::function<void()> &onClose)
    : ScreenPanel("Achievements Screen"), m_item(item), m_onClose(onClose), m_pause(1, 0)
{
    m_tabHovered = 0;
    m_hoveredTab = NULL;
    m_title = NULL;
    m_time = NULL;
    m_tabTitle = NULL;
    m_panelBack = NULL;
    m_timeLine = NULL;
    m_timeLineHelp = NULL;
    unk_0x724 = -1;
    m_decalWidth = 0;
    m_decalHeight = 0;
    m_banner1Width = 0;
    m_banner1Height = 0;
    m_banner2Width = 0;
    m_banner2Height = 0;
    m_tabsWidth = 0;
    m_tabsHeight = 0;
    m_musicStarted = 0;
    g_quitRequested = 0;
    m_charWidth = 7;
    m_columnChars = 0xc;
    const ui::Font *font = g_fontManager->GetFont(0x1d);
    if (font != NULL) {
        int width = font->m_width;
        m_charWidth = width;
        m_columnChars = 0x4b / width;
    }
    for (int i = 0; i < 6; i++)
        m_tabs[i] = NULL;
    // An inline rep stosd in the executable, where memset would be a call
    // in this build: a loop over the cells.
    for (int i = 0; i < 8 * 8; i++)
        (&m_cells[0][0])[i] = NULL;
    m_exitButton = NULL;
    m_restartButton = NULL;
    for (int i = 0; i < 8; i++) {
        m_columnHelps[i] = NULL;
        m_names[i] = NULL;
        m_teams[i] = NULL;
        m_columnTitles[i] = NULL;
    }
    m_namesHelp = NULL;
    m_playersTitle = NULL;
    m_teamsTitle = NULL;
    char name[0x104];
    CopyText(name, "scr10");
    setup(name, 0xc38d, 0);
    set_use_bevels(false);
    ui::Position designSize(0x320, 0x258);
    set_design_size(designSize);
    set_margins(true, 0xab, 0, 0xab, 0);
    m_decal = TShape::LoadShared("AchDecal.slp", 0xc64e, (StoragePoint)0x12);
    m_decal.pointer->shape_bounds(0, &m_decalWidth, &m_decalHeight);
    m_banner1 = TShape::LoadShared("PNBnr1.slp", 0xc64a, (StoragePoint)0x12);
    m_banner1.pointer->shape_bounds(0, &m_banner1Width, &m_banner1Height);
    m_banner2 = TShape::LoadShared("PNBnr2.slp", 0xc64f, (StoragePoint)0x12);
    m_banner2.pointer->shape_bounds(0, &m_banner2Width, &m_banner2Height);
    m_tabShapes = TShape::LoadShared("sat_tabs.slp", 0xc64d, (StoragePoint)0x12);
    m_tabShapes.pointer->shape_bounds(0, &m_tabsWidth, &m_tabsHeight);
    m_buttonShapes = TShape::LoadShared("sat_btn.slp", 0xc650, (StoragePoint)0x12);
    m_teamShapes = TShape::LoadShared("AchTeam.slp", 0xc651, (StoragePoint)0x12);

    // The time the game took.
    long minutes = 0;
    long seconds = static_cast<BaseWorld *>(g_game->world.get())->m_worldTime / 1000;
    long hours = 0;
    if (seconds > 0x3b) {
        minutes = seconds / 0x3c;
        seconds %= 0x3c;
        if (minutes > 0x3b) {
            hours = minutes / 0x3c;
            minutes %= 0x3c;
        }
    }
    char timeText[64];
    formatTime(timeText, "%02ld:%02ld:%02ld", hours, minutes, seconds);
    create_text(this, reinterpret_cast<Panel **>(&m_time), timeText, 0x276, 0x10, 0x64, 0x19, 0xb, false, false, false);
    m_time->set_alignment(2, 1, 0);
    create_text(this, &m_title, 0x26d0, 0x113, 1, 0x12c, 0x23, 1, true, true, true);
    create_text(this, reinterpret_cast<Panel **>(&m_tabTitle), 0x26d2, 0x140, 0x1c, 0xc8, 0x19, 4, true, true, true);
    create_text(this, reinterpret_cast<Panel **>(&m_panelBack), "", 0x41, 0x1e7, 0x1c2, 0x37, 0x1d, false, false, true);
    create_time_line(this, reinterpret_cast<Panel **>(&m_timeLine), scaleX(0x1e), scaleY(0x23), scaleHeight(0x2ee),
                     scaleWidth(0x1c3), 0xd, 0xd, 0xd, 0xd, 0x320, 0x258);
    m_timeLine->setBevel(new ui::BevelledBorder((ui::BevelledBorder::Type)1, GetBevelColors()));
    m_timeLine->setLegendIcons("AchDecal.slp", 0xc64e);
    m_timeLine->setStripes("tml_bck.slp", 0xc64b);
    m_timeLine->set_visible(0);
    m_timeLine->move_to_top();
    create_text(this, reinterpret_cast<Panel **>(&m_timeLineHelp), "", 0x21, 0x26, 0x2d4, 0x1c1, 0x1d, false, false, false);
    m_timeLineHelp->set_visible(1);
    m_timeLineHelp->set_help_info(PanelHelp(localizedText(0xa597), -1));
    // The six tabs: the labels 0x268f on and the helps 0xa4ec on.
    int x = 0x50;
    int textId = 0xa4ec;
    for (int i = 0; i < 6; i++) {
        create_text(this, reinterpret_cast<Panel **>(&m_tabs[i]), "", x, 0x217, 0x64, 0x3c, 0xb, true, true, true);
        m_tabs[i]->set_formatted_text(FormatHelpText(localizedText(textId - 0x7e5d), 0, false));
        m_tabs[i]->set_help_info(PanelHelp(localizedText(textId), -1));
        m_tabs[i]->set_alignment(0, 0, 0);
        m_tabs[i]->move_to_top();
        m_tabs[i]->set_visible(1);
        x += 0x6c;
        textId++;
    }
    unk_0x724 = 1;
    m_clickSound = g_gameSoundEffectsManager->GetSound(1);
    m_exitButton = create_button(this, localizedText(0xfa1), NULL, 0x282, 0x1ee, 0x89, 0x28, 0x1e, 0, 0);
    m_exitButton->m_drawType = 3;
    m_exitButton->SetStateBorders(FUN_00470a30());
    m_exitButton->set_picture(0, m_buttonShapes, 0);
    m_exitButton->set_picture(1, m_buttonShapes, 1);
    AchievementsScreen *self = this;
    m_exitButton->set_on_click(std::function<void()>([self] {
        // 0x69f680
        self->stopMusic();
        std::function<void()> onClose = self->m_onClose;
        delete self;
        if (onClose)
            onClose();
    }));
    if (m_item.unk_0x14 != 0 && g_game->getGameOptions().pointer->mMultiPlayerKind == 0) {
        m_restartButton = create_button(this, 0x26da, 0, 0x1fe, 0x1ee, 0x89, 0x28, 0x1e, 0, 0, std::function<void()>());
        m_restartButton->m_drawType = 3;
        m_restartButton->SetStateBorders(FUN_00470a30());
        m_restartButton->set_picture(0, m_buttonShapes, 0);
        m_restartButton->set_picture(1, m_buttonShapes, 1);
        m_restartButton->set_help_info(PanelHelp(localizedText(0xa4f2), -1));
    }
    static_cast<BaseWorld *>(g_game->world.get())->m_playerKinds->getPlayers(&m_players, &m_playerCount);
    // A line for each player, its name in a colour.
    int top = 0x55;
    for (int i = 0; i < 8; i++) {
        String playerName;
        if (i + 1 < m_playerCount)
            copyAssign(playerName, m_players[i + 1]->getName(0));
        create_text(this, reinterpret_cast<Panel **>(&m_names[i]), playerName.cString(), 0x19, top - 7, 0x64, 0x2d, 0x1d,
                    true, false, true);
        m_names[i]->set_colors(ui::Color(g_uiColors[4]), ui::Color(g_uiColors[3]));
        m_names[i]->set_alignment(1, 0, 0);
        create_text(this, reinterpret_cast<Panel **>(&m_teams[i]), "", 0x2da, top, 0x1e, 0x14, 0x1d, true, true, false);
        m_teams[i]->set_colors(ui::Color(g_uiColors[4]), ui::Color(g_uiColors[3]));
        top += 0x34;
    }
    create_text(this, reinterpret_cast<Panel **>(&m_namesHelp), "", 5, 0x55, 0x7d, 0x186, 0x1d, false, false, false);
    m_namesHelp->set_visible(1);
    m_namesHelp->set_help_info(PanelHelp(localizedText(0xa596), -1));
    create_text(this, reinterpret_cast<Panel **>(&m_playersTitle), 0x26d1, 0x19, 0x37, 0x64, 0x37, 0x1d, true, false, false);
    m_playersTitle->set_alignment(1, 1, 0);
    create_text(this, reinterpret_cast<Panel **>(&m_teamsTitle), 0x26d9, 0x2d5, 0x38, 0x50, 0x19, 0x1d, true, false, false);
    m_teamsTitle->set_alignment(1, 1, 0);
    // The columns' titles and, by player, the cells.
    x = 0x7d;
    for (int i = 0; i < 8; i++) {
        create_text(this, reinterpret_cast<Panel **>(&m_columnTitles[i]), "", x, 0x3a, 0x7d, 0x32, 0x1d, true, true, true);
        m_columnTitles[i]->set_formatted_text(FormatHelpText(localizedText(i < 5 ? 0x269e + i : -2), 0, false));
        m_columnTitles[i]->set_alignment(0, 1, 0);
        x += 0x5f;
    }
    top = 0x5a;
    TextPanel **cell = &m_cells[0][0];
    for (int row = 0; row < 8; row++) {
        ui::Color color = g_uiColors[4];
        if (row + 1 < m_playerCount) {
            WorldPlayer *player = static_cast<BaseWorld *>(g_game->world.get())->m_players[row + 1].get();
            const ui::Color &set = playerColor(player->m_displayColor->m_statisticsText);
            ui::Color black = g_uiColors[3];
            unsigned int mixed = ((((black.ToD3DColor() >> 16) & 0xff) + ((set.ToD3DColor() >> 16) & 0xff)) << 15 & 0xffff00ff
                                  | (((black.ToD3DColor() >> 8) & 0xff) + ((set.ToD3DColor() >> 8) & 0xff)) << 7)
                    & 0xffffff00
                | ((black.ToD3DColor() & 0xff) + (set.ToD3DColor() & 0xff)) >> 1;
            ui::Color mix(mixed, false);
            unsigned char limit = 0x3c;
            unsigned char red = (unsigned char)mix.ToD3DColor();
            unsigned char green = (unsigned char)(mix.ToD3DColor() >> 8);
            unsigned char blue = (unsigned char)(mix.ToD3DColor() >> 16);
            color = ui::Color((unsigned int)(std::min)(blue, limit) << 16 | (unsigned int)(std::min)(green, limit) << 8
                                  | (std::min)(red, limit),
                              false);
        }
        for (x = 0x8f; x < 0x387; x += 0x5f) {
            create_text(this, reinterpret_cast<Panel **>(cell), "", x, top, 0x5f, 0x19, 0x1d, true, true, true);
            (*cell)->set_colors(color, g_uiColors[3]);
            (*cell)->set_alignment(0, 1, 0);
            (*cell)->m_styles[0].m_style = ui::TextStyle::Normal;
            cell++;
        }
        top += 0x34;
    }
    x = 0x8f;
    TextPanel **help = m_columnHelps;
    for (; x < 0x387; x += 0x5f) {
        create_text(this, reinterpret_cast<Panel **>(help), "", x, 0x3a, 0x5f, 0x1a4, 0x1d, false, false, false);
        (*help)->set_visible(1);
        (*help)->set_help_info(PanelHelp(String(""), -1, PanelHelp::MovedText()));
        help++;
    }
    m_exitButton->move_to_top();
    ButtonPanel *exit = m_exitButton;
    exit->m_hotKey = 0x1b;
    exit->m_hotKeyShift = 0;
    exit->m_hotKeyControl = 0;
    exit->m_hotKeyAlt = 0;
    if (m_restartButton != NULL)
        m_restartButton->move_to_top();
    Panel *order[2];
    order[0] = m_exitButton;
    if (m_restartButton != NULL)
        order[1] = m_restartButton;
    set_tab_order(order, m_restartButton != NULL ? 2 : 1);
    set_focus_child(m_exitButton);
    showTab(1);
}

// 0x69f400, 0x69f570 (deleting)
// The lambda's members at 0x69f660 and 0x69f740 are the compiler's.
// The destructor is the compiler's, left implicit (no declaration in the
// class): the executable's has no virtual table store, which an empty one
// declared gives (0.99; the implicit one is exact). The compiler emits it
// out of line, as the executable has it, for the deleting one's call.
KEPT_OUT_OF_LINE_CALLED(AchievementsScreen::~AchievementsScreen);

// 0x69f750
int AchievementsScreen::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    if (action == 1 && from == m_restartButton) {
        g_game->restartGame();
        return 1;
    }
    if (from->m_name.cString() != NULL && strcmp(from->m_name.cString(), "YesNoDialog") == 0) {
        g_panelSystem->deletePanel("YesNoDialog");
        from = NULL;
        if (action == 0)
            g_commHandler->m_provider->m_stats->vfunc_28();
    }
    return StyledPanel::action(from, action, value1, value2);
}

// 0x69f800
// The tabs' places and frames are the executable's two switches (the place
// kept from the turn before for a tab past the sixth, none is). A cell's text
// is that of its chosen line (TextPanel::get_selected_line_text expanded).
// Same 0.89: register and spill choices; the calls, tests and stores are the
// executable's. Two attempts. The team's cap (a branch in the
// executable, cmova here) as `team <= 3 ? team : 4` or a clamp first: no gain.
// 0.899 with the winner flag an int tested `== 1` (the executable's cmove and
// cmp 1); the team's two calls apart: 0.889, not kept.
void AchievementsScreen::draw()
{
    ScreenPanel::draw();
    int count = m_playerCount;
    if (m_renderArea->Lock("scr_ach::draw") == NULL)
        return;
    if (m_tabShapes.pointer != NULL) {
        int x = 0;
        int y = 0;
        for (unsigned int i = 0; i < 6; i++) {
            switch (i) {
            case 0:
                x = 0x52;
                y = 0x206;
                break;
            case 1:
                x = 0xbe;
                y = 0x209;
                break;
            case 2:
                x = 0x12a;
                y = 0x209;
                break;
            case 3:
                x = 0x196;
                y = 0x209;
                break;
            case 4:
                x = 0x203;
                y = 0x208;
                break;
            case 5:
                x = 0x26e;
                y = 0x207;
                break;
            }
            int frame = i;
            switch (i) {
            case 0:
                frame = m_tab != 1;
                break;
            case 1:
                frame = (m_tab != 2) + 2;
                break;
            case 2:
                frame = (m_tab != 3) + 4;
                break;
            case 3:
                frame = (m_tab != 4) + 6;
                break;
            case 4:
                frame = (m_tab != 5) + 8;
                break;
            case 5:
                frame = (m_tab != 6) + 10;
                break;
            }
            int top = scaleY(y);
            m_tabShapes.pointer->shape_draw(m_renderArea, scaleX(x), top, frame, NULL, &g_shapeDrawOptions);
        }
    }
    if (m_banner1.pointer != NULL && m_tab != 6) {
        int y = 0x52;
        for (int i = 1; i < count; i++) {
            WorldPlayer *player = m_players[i];
            if (player != NULL && player->m_displayColor != NULL) {
                int colour = player->m_displayColor->m_statisticsText;
                int top = scaleY(y - 2);
                m_banner1.pointer->shape_draw(m_renderArea, scaleX(0), top, colour, 0, &g_shapeDrawOptions);
                unsigned int team = static_cast<World *>(g_game->world.get())
                                        ->getPlayerTeam(WorldPlayerIndexIncludingGaia(player->m_index))
                    - 2;
                top = scaleY(y);
                int left = scaleX(0x2da);
                m_teamShapes.pointer->shape_draw(m_renderArea, left, top, team > 3 ? 4 : team, 0, &g_shapeDrawOptions);
            }
            y += 0x34;
        }
    }
    if (m_decal.pointer != NULL) {
        for (int row = 1; row < count; row++) {
            WorldPlayer *player = m_players[row];
            int winner = 0;
            if (player != NULL && m_tab != 6) {
                if (m_item.unk_0x14 != 0 && player->m_gameStatus == 1)
                    winner = 1;
                int top = m_rows[row - 1].m_topOfTeam;
                if (winner == 1) {
                    m_decal.pointer->shape_draw(m_renderArea, scaleX(8), m_names[row - 1]->m_rect.y, 5, 0, &g_shapeDrawOptions);
                    if (top == 1) {
                        int y = m_names[row - 1]->m_rect.y + 0x18;
                        m_decal.pointer->shape_draw(m_renderArea, scaleX(8), y, 4, 0, &g_shapeDrawOptions);
                    }
                } else if (top == 1) {
                    int y = m_names[row - 1]->m_rect.y;
                    m_decal.pointer->shape_draw(m_renderArea, scaleX(8), y, 4, 0, &g_shapeDrawOptions);
                }
            }
            for (int column = 0; column < 8; column++) {
                if (m_best[row - 1][column].m_best == 1) {
                    int offset;
                    int y;
                    int left;
                    if (m_tab == 3 && column == 6) {
                        TextPanel *cellPanel = m_cells[row - 1][5];
                        const char *text = cellPanel->m_selectedLine != -1 ? cellPanel->get_line_text(cellPanel->m_selectedLine, 0) : "";
                        int half = (int)strlen(text) / 2;
                        if (half >= 1)
                            offset = m_charWidth * half + 0x3e;
                        else
                            offset = 0xf;
                        y = m_cells[row - 1][6]->m_rect.y;
                        left = m_cells[row - 1][5]->m_rect.x;
                    } else {
                        offset = 0;
                        TextPanel *cellPanel = m_cells[row - 1][column];
                        const char *text = cellPanel->m_selectedLine != -1 ? cellPanel->get_line_text(cellPanel->m_selectedLine, 0) : "";
                        int half = (m_columnChars - (int)strlen(text)) / 2;
                        if (half > 0)
                            offset = m_charWidth * half;
                        offset -= 0xf;
                        left = m_cells[row - 1][column]->m_rect.x;
                        y = m_cells[row - 1][column]->m_rect.y;
                    }
                    m_decal.pointer->shape_draw(m_renderArea, left + offset, y, 6, 0, &g_shapeDrawOptions);
                }
            }
        }
    }
    m_renderArea->Unlock("scr_ach::draw");
}

// 0x69fcf0
int AchievementsScreen::handle_mouse_down(unsigned char button, int x, int y, int control, int shift)
{
    if (button == 1) {
        for (int i = 0; i < 8; i++) {
            if (m_columnHelps[i]->is_inside(x, y, true))
                break;
        }
        if (m_tabs[0]->is_inside(x, y, true)) {
            showTab(1);
            playClick();
        } else if (m_tabs[1]->is_inside(x, y, true)) {
            showTab(2);
            playClick();
        } else if (m_tabs[2]->is_inside(x, y, true)) {
            showTab(3);
            playClick();
        } else if (m_tabs[3]->is_inside(x, y, true)) {
            showTab(4);
            playClick();
        } else if (m_tabs[4]->is_inside(x, y, true)) {
            showTab(5);
            playClick();
        } else if (m_tabs[5]->is_inside(x, y, true)) {
            showTab(6);
            playClick();
        }
    }
    return StyledPanel::handle_mouse_down(button, x, y, control, shift);
}

// 0x69fe00
// Each tab's test is written out (the executable has the six in turn, their
// common end shared), and each help is set in the line under the panels in
// place (a helper for it is kept out of line past the budget for inlining).
// The texts are copied through CopyText's array instances, CopyText<512>
// (0x663a30) and CopyText<256> (0x488530), as the executable calls them
// (callscan).
int AchievementsScreen::handle_mouse_move(int x, int y, int control, int shift)
{
    char text[512];
    char first[256];
    char second[256];
    if (m_tabs[0]->is_inside(x, y, true)) {
        if (m_hoveredTab != m_tabs[0]) {
            lightTab(1);
            m_panelBack->set_formatted_text(FormatHelpText(m_tabs[0]->get_help().text.cString(), 0, false));
            m_hoveredTab = m_tabs[0];
            m_tabHovered = 1;
        }
    } else if (m_tabs[1]->is_inside(x, y, true)) {
        if (m_hoveredTab != m_tabs[1]) {
            lightTab(2);
            m_panelBack->set_formatted_text(FormatHelpText(m_tabs[1]->get_help().text.cString(), 0, false));
            m_hoveredTab = m_tabs[1];
            m_tabHovered = 1;
        }
    } else if (m_tabs[2]->is_inside(x, y, true)) {
        if (m_hoveredTab != m_tabs[2]) {
            lightTab(3);
            m_panelBack->set_formatted_text(FormatHelpText(m_tabs[2]->get_help().text.cString(), 0, false));
            m_hoveredTab = m_tabs[2];
            m_tabHovered = 1;
        }
    } else if (m_tabs[3]->is_inside(x, y, true)) {
        if (m_hoveredTab != m_tabs[3]) {
            lightTab(4);
            m_panelBack->set_formatted_text(FormatHelpText(m_tabs[3]->get_help().text.cString(), 0, false));
            m_hoveredTab = m_tabs[3];
            m_tabHovered = 1;
        }
    } else if (m_tabs[4]->is_inside(x, y, true)) {
        if (m_hoveredTab != m_tabs[4]) {
            lightTab(5);
            m_panelBack->set_formatted_text(FormatHelpText(m_tabs[4]->get_help().text.cString(), 0, false));
            m_hoveredTab = m_tabs[4];
            m_tabHovered = 1;
        }
    } else if (m_tabs[5]->is_inside(x, y, true)) {
        if (m_hoveredTab != m_tabs[5]) {
            lightTab(6);
            m_panelBack->set_formatted_text(FormatHelpText(m_tabs[5]->get_help().text.cString(), 0, false));
            m_hoveredTab = m_tabs[5];
            m_tabHovered = 1;
        }
    } else {
        if (m_tabHovered == 1) {
            lightTab(0);
            m_panelBack->set_formatted_text(FormatHelpText("", 0, false));
            m_hoveredTab = NULL;
            m_tabHovered = 1;
        }
        m_panelBack->set_formatted_text(FormatHelpText("", 0, false));
        bool shown = false;
        for (int i = 0; i < 8; i++) {
            if (!m_columnHelps[i]->is_inside(x, y, true))
                continue;
            text[0] = 0;
            switch (m_tab) {
            case 1:
                if (i < 5)
                    CopyText(text, m_columnHelps[i]->get_help().text.cString());
                break;
            case 2:
            case 4:
            case 5:
                if (i < 6)
                    CopyText(text, m_columnHelps[i]->get_help().text.cString());
                break;
            case 3:
                if (i < 6) {
                    CopyText(text, m_columnHelps[i]->get_help().text.cString());
                    if (i == 5) {
                        first[0] = 0;
                        second[0] = 0;
                        CopyText(first, m_columnHelps[5]->get_help().text.cString());
                        CopyText(second, m_columnHelps[6]->get_help().text.cString());
                        formatMessage(text, "%s / %s", first, second);
                    }
                }
                break;
            }
            m_panelBack->set_formatted_text(FormatHelpText(text, 0, false));
            shown = true;
            break;
        }
        (void)shown;
        TextPanel *panel = NULL;
        if (m_namesHelp->is_inside(x, y, true))
            panel = m_namesHelp;
        else if (m_timeLineHelp->is_inside(x, y, true))
            panel = m_timeLineHelp;
        if (panel != NULL) {
            CopyText(text, panel->get_help().text.cString());
            m_panelBack->set_formatted_text(FormatHelpText(text, 0, false));
        } else if (m_exitButton->is_inside(x, y, true)) {
            CopyText(text, m_exitButton->get_help().text.cString());
            m_panelBack->set_formatted_text(FormatHelpText(text, 0, false));
        } else if (m_restartButton != NULL && m_restartButton->is_inside(x, y, true)) {
            CopyText(text, m_restartButton->get_help().text.cString());
            m_panelBack->set_formatted_text(FormatHelpText(text, 0, false));
        }
    }
    return StyledPanel::handle_mouse_move(x, y, control, shift);
}

// 0x6a0530
int AchievementsScreen::handle_update()
{
    if (m_musicStarted == 0 && get_focus() && m_item.unk_0x14 != 0) {
        startMusic();
        const String &message = g_game->getLeftMessage();
        if (message.m_Length > 0) {
            popupOKDialog(message.cString(), NULL, std::function<void()>());
            static String s_none;
            g_game->setLeftMessage(s_none);
        }
    }
    g_commHandler->m_provider->vfunc_10();
    return StyledPanel::handle_update();
}

// 0x6a06b0
// Leaving through a hot key.
int AchievementsScreen::key_down_action(int key, short count, int alt, int control, int shift)
{
    if (g_game->getHotKeyHandler()->resolveKey(1, key, control, alt, shift) == 0x2c) {
        if (m_item.unk_0x14 != 0) {
            stopMusic();
            g_game->returnToMenus();
        }
        delete this;
        return 1;
    }
    return 0;
}

// 0x6a0710
void AchievementsScreen::playClick()
{
    if (m_clickSound.pointer != NULL)
        m_clickSound.pointer->play();
}

// 0x6a0720
void AchievementsScreen::lightTab(int tab)
{
    m_tabs[0]->set_colors(ui::Color(g_uiColors[4]), ui::Color(g_uiColors[3]));
    m_tabs[1]->set_colors(ui::Color(g_uiColors[4]), ui::Color(g_uiColors[3]));
    m_tabs[2]->set_colors(ui::Color(g_uiColors[4]), ui::Color(g_uiColors[3]));
    m_tabs[3]->set_colors(ui::Color(g_uiColors[4]), ui::Color(g_uiColors[3]));
    m_tabs[4]->set_colors(ui::Color(g_uiColors[4]), ui::Color(g_uiColors[3]));
    m_tabs[5]->set_colors(ui::Color(g_uiColors[4]), ui::Color(g_uiColors[3]));
    // TODO(decomp): the executable's jump table takes the tab to the same
    // colour (the player set's at 0xada8b8) for each of the six.
    TextPanel *lit = NULL;
    switch (tab) {
    case 1:
        lit = m_tabs[0];
        break;
    case 2:
        lit = m_tabs[1];
        break;
    case 3:
        lit = m_tabs[2];
        break;
    case 4:
        lit = m_tabs[3];
        break;
    case 5:
        lit = m_tabs[4];
        break;
    case 6:
        lit = m_tabs[5];
        break;
    default:
        return;
    }
    lit->set_colors(*reinterpret_cast<const ui::Color *>(reinterpret_cast<const char *>(&g_uiPlayerColors[3]) + 0x10), ui::Color(g_uiColors[3]));
}

// Each player's numbers, the most (or the fewest) of a column marked.
struct ColumnBest {
    int best;
    int values[8];
};

static inline void noteMost(ColumnBest &column, int row, int value)
{
    column.values[row] = value;
    if (value > column.best)
        column.best = value;
}

// Whether a row has a column's most (there is some).
static inline int isMost(const ColumnBest &column, int row)
{
    return column.best > 0 && column.values[row] == column.best;
}

// Whether a row has a column's earliest time (there is one).
static inline int isEarliest(const ColumnBest &column, int row)
{
    return column.best < 0x7fffffff && column.values[row] == column.best;
}

// 0x6a08e0
// Each tab keeps its own columns' bests (separate locals, zeroed or filled
// where the tab starts) and writes each column out; the executable has every
// call, test and store of this in order (calls 15 short and 0.68 with the
// columns as one array in a loop). Same 0.74: the frame only (the executable
// gives the empty help texts' String a slot of its own and spills more; with
// the texts made in place, PanelHelp's other constructor, it scores 0.82
// with an instruction pattern that is not the executable's). Two attempts.
// PanelHelp's String constructor
// copies its text in (engine/ui/panel.h), as the setup and main menu
// screens' builds of it do; here the executable moves the empty String
// into the help in the argument's slot (its three words copied and the
// temporary cleared): that form is
// PanelHelp's MovedText constructor, used here (0.741);
// the done/of format through formatTime (its arguments by value): 0.825.
// The executable picks each column title's id first (-2 past the
// tab's columns) and then tests it for -2, where this build jumps straight
// to the empty text; an id computed then replaced, or a default replaced,
// in an inline helper changes nothing (0.825 both).
void AchievementsScreen::showTab(int tab)
{
    int count = m_playerCount;
    char text[64];
    text[0] = 0;
    m_tab = tab;
    m_timeLine->set_visible(0);
    m_tabTitle->set_visible(1);
    m_playersTitle->set_visible(1);
    m_namesHelp->set_visible(1);
    m_timeLineHelp->set_visible(0);
    m_time->set_visible(1);
    for (int row = 0; row < 8; row++) {
        m_rows[row].m_team = -1;
        m_rows[row].m_total = 0;
        m_rows[row].m_topOfTeam = 0;
        unk_0x538[row] = 0;
        for (int column = 0; column < 8; column++) {
            m_best[row][column].m_best = 0;
            m_best[row][column].unk_0x4 = 0;
        }
    }
    for (unsigned int i = 1; i < (unsigned int)count; i++) {
        m_rows[i - 1].m_total = static_cast<World *>(g_game->world.get())->getPlayerStatTotal(WorldPlayerIndexIncludingGaia(i));
        int team = static_cast<World *>(g_game->world.get())->getPlayerTeam(WorldPlayerIndexIncludingGaia(i));
        m_rows[i - 1].m_team = team;
        if (team > 1) {
            char text[50];
            text[0] = 0;
            _itoa_s(team - 1, text, 0x32, 10);
            m_teams[i - 1]->set_text(text, std::vector<TextFontChange>());
        } else {
            m_teams[i - 1]->set_text("", std::vector<TextFontChange>());
        }
        m_rows[i - 1].m_topOfTeam = static_cast<World *>(g_game->world.get())->isTopOfTeam(WorldPlayerIndexIncludingGaia(i));
    }
    switch (tab) {
    case 1: {
        m_columnCount = 5;
        m_tabTitle->set_text(0x26d2);
        for (int i = 0; i < 8; i++)
            m_columnTitles[i]->set_formatted_text(FormatHelpText(localizedText(i < 5 ? 0x269e + i : -2), 0, false));
        for (int i = 0; i < 8; i++) {
            m_columnHelps[i]->set_help_info(PanelHelp(String(""), -1, PanelHelp::MovedText()));
            if (i < 5)
                m_columnHelps[i]->set_help_info(PanelHelp(localizedText(0xa53c + i), -1));
        }
        ColumnBest total = {};
        for (int row = 0; row < count - 1; row++) {
            WorldPlayer *player = m_players[row + 1];
            setCellNumber(row, 0, player->m_victoryConditions->getEntriesScore(0));
            setCellNumber(row, 1, player->m_victoryConditions->getEntriesScore(1));
            setCellNumber(row, 2, player->m_victoryConditions->getEntriesScore(3));
            setCellNumber(row, 3, player->m_victoryConditions->getEntriesScore(5));
            int value = player->m_victoryConditions->getScore();
            setCellNumber(row, 4, value);
            noteMost(total, row, value);
        }
        for (int row = 0; row < 8; row++)
            m_best[row][4].m_best = isMost(total, row);
        break;
    }
    case 2: {
        m_columnCount = 6;
        m_tabTitle->set_text(0x26d3);
        for (int i = 0; i < 8; i++) {
            m_columnHelps[i]->set_help_info(PanelHelp(String(""), -1, PanelHelp::MovedText()));
            if (i < 6)
                m_columnHelps[i]->set_help_info(PanelHelp(localizedText(0xa546 + i), -1));
        }
        for (int i = 0; i < 8; i++)
            m_columnTitles[i]->set_formatted_text(FormatHelpText(localizedText(i < 6 ? 0x26a8 + i : -2), 0, false));
        ColumnBest column0 = {}, column1 = {}, column2 = {}, column3 = {}, column4 = {}, column5 = {};
        for (int row = 0; row < count - 1; row++) {
            WorldPlayer *player = m_players[row + 1];
            int value;
            value = player->m_victoryConditions->getEntryAmount(0);
            setCellNumber(row, 0, value);
            noteMost(column0, row, value);
            value = player->m_victoryConditions->getEntryAmount(0x58);
            setCellNumber(row, 1, value);
            noteMost(column1, row, value);
            value = player->m_victoryConditions->getEntryAmount(1);
            setCellNumber(row, 2, value);
            noteMost(column2, row, value);
            value = player->m_victoryConditions->getEntryAmount(0x59);
            setCellNumber(row, 3, value);
            noteMost(column3, row, value);
            value = player->m_victoryConditions->getEntryAmount(0xa);
            setCellNumber(row, 4, value);
            noteMost(column4, row, value);
            value = player->m_victoryConditions->getEntryAmount(3);
            setCellNumber(row, 5, value);
            noteMost(column5, row, value);
        }
        for (int row = 0; row < 8; row++) {
            m_best[row][0].m_best = isMost(column0, row);
            m_best[row][1].m_best = isMost(column1, row);
            m_best[row][2].m_best = isMost(column2, row);
            m_best[row][3].m_best = isMost(column3, row);
            m_best[row][4].m_best = isMost(column4, row);
            m_best[row][5].m_best = isMost(column5, row);
        }
        break;
    }
    case 3: {
        m_columnCount = 6;
        m_tabTitle->set_text(0x26d4);
        for (int i = 0; i < 8; i++) {
            m_columnHelps[i]->set_help_info(PanelHelp(String(""), -1, PanelHelp::MovedText()));
            if (i < 6)
                m_columnHelps[i]->set_help_info(PanelHelp(localizedText(0xa550 + i), -1));
            if (i == 6)
                // TODO(decomp): the seventh's help is the sixth text's past
                // its first six characters (0xa550, plus 6), as written.
                m_columnHelps[i]->set_help_info(PanelHelp(localizedText(0xa550) + 6, -1));
        }
        for (int i = 0; i < 8; i++)
            m_columnTitles[i]->set_formatted_text(FormatHelpText(localizedText(i < 6 ? 0x26b2 + i : -2), 0, false));
        ColumnBest column0 = {}, column1 = {}, column2 = {}, column3 = {}, column4 = {}, done = {}, of = {};
        for (int row = 0; row < count - 1; row++) {
            WorldPlayer *player = m_players[row + 1];
            int value;
            value = player->m_victoryConditions->getEntryAmount(0x54);
            setCellNumber(row, 0, value);
            noteMost(column0, row, value);
            value = player->m_victoryConditions->getEntryAmount(0x55);
            setCellNumber(row, 1, value);
            noteMost(column1, row, value);
            value = player->m_victoryConditions->getEntryAmount(0x56);
            setCellNumber(row, 2, value);
            noteMost(column2, row, value);
            value = player->m_victoryConditions->getEntryAmount(0x57);
            setCellNumber(row, 3, value);
            noteMost(column3, row, value);
            value = player->m_victoryConditions->getEntryAmount(0x1c);
            setCellNumber(row, 4, value);
            noteMost(column4, row, value);
            int doneValue = player->m_victoryConditions->getEntryAmount(0x5b);
            noteMost(done, row, doneValue);
            int ofValue = player->m_victoryConditions->getEntryAmount(0x20);
            noteMost(of, row, ofValue);
            // Kind 8 (unsigned long) for both, as the executable stores them.
            formatTime(text, "%d/%d", (unsigned long)doneValue, (unsigned long)ofValue);
            m_cells[row][5]->set_text(text, std::vector<TextFontChange>());
        }
        for (int row = 0; row < 8; row++) {
            m_best[row][0].m_best = isMost(column0, row);
            m_best[row][1].m_best = isMost(column1, row);
            m_best[row][2].m_best = isMost(column2, row);
            m_best[row][3].m_best = isMost(column3, row);
            m_best[row][4].m_best = isMost(column4, row);
            m_best[row][5].m_best = isMost(done, row);
            m_best[row][6].m_best = isMost(of, row);
        }
        break;
    }
    case 4: {
        m_columnCount = 6;
        m_tabTitle->set_text(0x26d5);
        for (int i = 0; i < 8; i++) {
            m_columnHelps[i]->set_help_info(PanelHelp(String(""), -1, PanelHelp::MovedText()));
            if (i < 6)
                m_columnHelps[i]->set_help_info(PanelHelp(localizedText(0xa55a + i), -1));
        }
        for (int i = 0; i < 8; i++)
            m_columnTitles[i]->set_formatted_text(FormatHelpText(localizedText(i < 6 ? 0x26bc + i : -2), 0, false));
        // The earliest of the ages (never reached: 0 and not marked), the most
        // of the rest.
        ColumnBest feudal = {0x7fffffff, {0x7fffffff, 0x7fffffff, 0x7fffffff, 0x7fffffff, 0x7fffffff, 0x7fffffff, 0x7fffffff, 0x7fffffff}};
        ColumnBest castle = {0x7fffffff, {0x7fffffff, 0x7fffffff, 0x7fffffff, 0x7fffffff, 0x7fffffff, 0x7fffffff, 0x7fffffff, 0x7fffffff}};
        ColumnBest imperial = {0x7fffffff, {0x7fffffff, 0x7fffffff, 0x7fffffff, 0x7fffffff, 0x7fffffff, 0x7fffffff, 0x7fffffff, 0x7fffffff}};
        ColumnBest explored = {}, researched = {};
        for (int row = 0; row < count - 1; row++) {
            WorldPlayer *player = m_players[row + 1];
            int feudalTime = 0;
            int castleTime = 0;
            int imperialTime = 0;
            if (player->m_history != NULL) {
                PlayerHistoryEvent *event = player->m_history->findEvent(0);
                if (event != NULL)
                    feudalTime = event->m_time;
                event = player->m_history->findEvent(1);
                if (event != NULL)
                    castleTime = event->m_time;
                event = player->m_history->findEvent(2);
                if (event != NULL)
                    imperialTime = event->m_time;
            }
            setCellTime(row, 0, feudalTime);
            feudal.values[row] = feudalTime;
            if (feudalTime > 0 && feudalTime < feudal.best)
                feudal.best = feudalTime;
            setCellTime(row, 1, castleTime);
            castle.values[row] = castleTime;
            if (castleTime > 0 && castleTime < castle.best)
                castle.best = castleTime;
            setCellTime(row, 2, imperialTime);
            imperial.values[row] = imperialTime;
            if (imperialTime > 0 && imperialTime < imperial.best)
                imperial.best = imperialTime;
            int exploredValue = player->m_victoryConditions->getEntryAmount(7);
            setCellPercent(row, 3, exploredValue);
            noteMost(explored, row, exploredValue);
            int researchedValue = player->m_victoryConditions->getEntryAmount(0x11);
            setCellNumber(row, 4, researchedValue);
            noteMost(researched, row, researchedValue);
            int researchable = player->m_techTree->countResearchable();
            int percent = 0;
            if (researchable != 0)
                percent = (int)((float)(unsigned int)researchedValue / (float)(unsigned int)researchable * 100.0f);
            setCellPercent(row, 5, percent);
        }
        for (int row = 0; row < 8; row++) {
            m_best[row][0].m_best = isEarliest(feudal, row);
            m_best[row][1].m_best = isEarliest(castle, row);
            m_best[row][2].m_best = isEarliest(imperial, row);
            m_best[row][3].m_best = isMost(explored, row);
            m_best[row][4].m_best = isMost(researched, row);
        }
        break;
    }
    case 5: {
        m_columnCount = 6;
        m_tabTitle->set_text(0x26d6);
        for (int i = 0; i < 8; i++) {
            m_columnHelps[i]->set_help_info(PanelHelp(String(""), -1, PanelHelp::MovedText()));
            if (i < 6)
                m_columnHelps[i]->set_help_info(PanelHelp(localizedText(0xa564 + i), -1));
        }
        for (int i = 0; i < 8; i++)
            m_columnTitles[i]->set_formatted_text(FormatHelpText(localizedText(i < 6 ? 0x26c6 + i : -2), 0, false));
        ColumnBest column0 = {}, column1 = {}, column2 = {}, column3 = {}, column4 = {};
        for (int row = 0; row < count - 1; row++) {
            WorldPlayer *player = m_players[row + 1];
            int value;
            value = player->m_victoryConditions->getEntryAmount(0x53);
            setCellNumber(row, 0, value);
            noteMost(column0, row, value);
            value = player->m_victoryConditions->getEntryAmount(0x51);
            setCellNumber(row, 1, value);
            noteMost(column1, row, value);
            value = player->m_victoryConditions->getEntryAmount(0xd);
            setCellNumber(row, 2, value);
            noteMost(column2, row, value);
            value = player->m_victoryConditions->getEntryAmount(0x1b);
            setCellNumber(row, 3, value);
            noteMost(column3, row, value);
            value = player->m_victoryConditions->getEntryAmount(5);
            setCellNumber(row, 4, value);
            noteMost(column4, row, value);
            if (player->m_victoryConditions->getEntryAmount(0x16) > 0)
                m_cells[row][5]->set_text(0xfa3);
            else
                m_cells[row][5]->set_text("", std::vector<TextFontChange>());
        }
        for (int row = 0; row < 8; row++) {
            m_best[row][0].m_best = isMost(column0, row);
            m_best[row][1].m_best = isMost(column1, row);
            m_best[row][2].m_best = isMost(column2, row);
            m_best[row][3].m_best = isMost(column3, row);
            m_best[row][4].m_best = isMost(column4, row);
        }
        break;
    }
    case 6:
        m_columnCount = 0;
        for (int i = 0; i < 8; i++)
            m_columnHelps[i]->set_help_info(PanelHelp(String(""), -1, PanelHelp::MovedText()));
        m_timeLine->set_visible(1);
        m_tabTitle->set_visible(0);
        m_namesHelp->set_visible(0);
        m_timeLineHelp->set_visible(1);
        break;
    case 7:
        // TODO(decomp): no caller passes 7; without the game over the
        // executable deletes the screen twice, as written.
        if (m_item.unk_0x14 != 0) {
            stopMusic();
            g_game->returnToMenus();
            delete this;
        } else {
            delete this;
            delete this;
        }
        return;
    }
    m_teamsTitle->set_visible(0);
    m_playersTitle->set_visible(0);
    for (int row = 0; row < 8; row++) {
        m_teams[row]->set_visible(0);
        m_names[row]->set_visible(0);
        for (int column = 0; column < 8; column++) {
            m_cells[row][column]->set_visible(0);
            m_columnTitles[column]->set_visible(0);
        }
    }
    if (tab != 6) {
        m_teamsTitle->set_visible(1);
        m_playersTitle->set_visible(1);
    }
    for (int row = 1; row < count; row++) {
        if (tab != 6) {
            m_teams[row - 1]->set_visible(1);
            m_names[row - 1]->set_visible(1);
            for (int column = 0; column < m_columnCount && column < 8; column++) {
                m_cells[row - 1][column]->set_visible(1);
                m_columnTitles[column]->set_visible(1);
            }
        }
    }
}

// 0x6a2aa0
void AchievementsScreen::setCellNumber(int row, int column, long value)
{
    char text[64];
    _itoa_s(value, text, 0x40, 10);
    m_cells[row][column]->set_text(text, std::vector<TextFontChange>());
}

// 0x6a2b50
void AchievementsScreen::setCellPercent(int row, int column, int value)
{
    char text[64];
    formatTime(text, "%d%%", value);
    m_cells[row][column]->set_text(text, std::vector<TextFontChange>());
}

// 0x6a2c10
// The arguments made in each branch and the executable's `> 0x3b`
// tests; the formats through an inline helper
// taking the arguments by value (formatTime). The parts
// are int, the executable's argument kind 2 (the
// formats say %ld all the same): exact.
void AchievementsScreen::setCellTime(int row, int column, int milliseconds)
{
    if (milliseconds == 0) {
        m_cells[row][column]->set_text("", std::vector<TextFontChange>());
        return;
    }
    char text[64];
    int hours = 0;
    int minutes = 0;
    int seconds = milliseconds / 1000;
    if (seconds > 0x3b) {
        minutes = seconds / 0x3c;
        seconds %= 0x3c;
        if (minutes > 0x3b) {
            hours = minutes / 0x3c;
            minutes %= 0x3c;
        }
    }
    if (hours >= 10) {
        formatTime(text, "%2ld:%02ld:%02ld", hours, minutes, seconds);
    } else if (hours > 0) {
        formatTime(text, "%1ld:%02ld:%02ld", hours, minutes, seconds);
    } else {
        formatTime(text, "%02ld:%02ld", minutes, seconds);
    }
    m_cells[row][column]->set_text(text, std::vector<TextFontChange>());
}

// 0x6a2e00
// The music's path made empty first, then assigned its entry
// (the first two picked by an index), as the executable does.
void AchievementsScreen::startMusic()
{
    if (m_musicStarted != 0)
        return;
    m_soundManager = g_soundManager;
    if (m_soundManager != NULL) {
        const DlcOptions *options = g_game->getGameOptions().pointer->mrefDlcOptions.pointer;
        const GameDataSet *dataSet = options->m_dataSet.pointer;
        FilePath path;
        if (g_game->getViewedPlayer()->m_gameStatus == 1) {
            char victory = static_cast<BaseWorld *>(g_game->world.get())->m_victoryKind;
            path = dataSet->m_endMusic[victory == 'd' || victory == 'e' ? 1 : 0];
        } else {
            path = dataSet->m_endMusic[2];
        }
        // The sound manager read again from g_soundManager (0xada234 at
        // 0x6a2f5e), the value just kept (argsrcscan.py).
        m_music = g_soundManager->createStreamingSound(ResourceName(0, path, 0), 0, 0);
        m_music.pointer->start();
    }
    m_musicStarted = 1;
}

// 0x6a3020
void AchievementsScreen::stopMusic()
{
    m_music = NULL;
    m_musicStarted = 0;
}
