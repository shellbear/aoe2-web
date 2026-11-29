// tribediplomacydialog.cpp: the diplomacy dialog (tribediplomacydialog.h).
//
// Original path: not known (provisional, after the class). The unit runs
// from 0x6a8630 to 0x6ac3a8, behind the credits screen's: the constructor
// (0x6a8630), the deleting destructor (0x6aad60), the members of the cancel
// button's lambda's std::function (0x6aae20, 0x6aae40), the action
// (0x6aae50), the four resources' buttons (0x6abfc0 to 0x6ac1a0) and the
// draw (0x6ac240).
//
// Not written here, as the compiler writes them: 0x6aae20 to 0x6aae40 (the
// deleting destructor is claimed, the destructor left implicit). The
// cancel button's lambda is folded with another `delete this` (0x6a5390).

#include "game/ui/tribediplomacydialog.h"

#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <functional>
#include <vector>

#include "engine/core/strformat.h"
#include "engine/localization/localizationmanager.h"
#include "engine/render/drawarea.h"
#include "engine/render/shape.h"
#include "engine/strings/strings.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/panel.h"
#include "engine/ui/styledpanel.h"
#include "engine/ui/textpanel.h"
#include "game/baseworld.h"
#include "game/dlc/civilization.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "game/ui/gamescreen.h"
#include "game/world/worldplayer.h"
#include "obj_list.h"
#include "tcommand.h"
#include "techtree.h"
#include "keptoutofline.h"

// A text of the string tables, "" when there is none. Inline: the binary
// expands it at every use.
static inline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// The formatting into a buffer the executable expands, with a size of 0x1000
// whatever the buffer's (as game/ui/gamescreen.cpp's).
static inline unsigned int formatText(char *buffer, const char *format, FormatArgument a0)
{
    FormatArgument *arguments[] = {&a0};
    return FormatToBuffer(buffer, 0x1000, format, 1, arguments);
}

// A button's hot key, without Shift, Control or Alt. Inline: the
// executable expands it, through one load of the button.
static inline void setHotKey(ButtonPanel *button, int key)
{
    button->m_hotKey = key;
    button->m_hotKeyShift = 0;
    button->m_hotKeyControl = 0;
    button->m_hotKeyAlt = 0;
}

// 0x6a8630
// The titles; a line for each player of the world but Gaia (its name, grey
// when it is out or none of its comm players plays; its civilization; its
// stance toward the viewed player, hidden on the viewed player's own line);
// on the other players' lines, when the game is played rather than watched,
// the three stance buttons (disabled with the teams locked or in the
// program mode 2) and, when tributes may be paid to the player, its four
// tribute buttons; allied victory; OK and clear (not in the program mode 2),
// cancel (Escape) and help; what is left of each resource on the viewed
// player's line; and, without a market, the text that says so instead.
// Same 0.82 (FontSet::fill as std::array::fill, its
// count-down loop, in textpanel.h; the first ten pointers zeroed as one
// 40-byte block, a memset, as the executable stores them): the calls, their
// arguments, the tests and the stores are the executable's in order. The
// rest is layout: its frame is 0x7c bytes larger (a FontSet and a slot for
// each temporary), so every slot differs.
TribeDiplomacyDialog::TribeDiplomacyDialog(GameScreen *parent)
    : DialogPanel("Diplomacy Dialog", parent, ui::Position(0x31f, 0x211)), m_tributeShape(), m_playerButtonShape(),
      m_colorBar(), m_pause(1, 0)
{
    char text[100];
    memset(&m_title, 0, 10 * sizeof(Panel *));
    m_ourStanceTitle = NULL;
    for (int i = 0; i < 8; i++) {
        m_names[i] = NULL;
        unk_0x294[i] = NULL;
        m_civilizations[i] = NULL;
        m_stances[i] = NULL;
        m_goldButtons[i] = NULL;
        m_foodButtons[i] = NULL;
        m_woodButtons[i] = NULL;
        m_stoneButtons[i] = NULL;
        m_goldTributes[i] = 0.0f;
        m_foodTributes[i] = 0.0f;
        m_stoneTributes[i] = 0.0f;
        m_woodTributes[i] = 0.0f;
    }
    for (int i = 0; i < 24; i++)
        m_stanceButtons[i] = NULL;
    m_alliedVictory = NULL;
    m_okButton = NULL;
    m_cancelButton = NULL;
    m_clearButton = NULL;
    m_helpButton = NULL;
    m_needMarket = NULL;
    m_woodLeft = NULL;
    m_stoneLeft = NULL;
    m_goldLeft = NULL;
    m_foodLeft = NULL;
    m_woodSpent = 0.0f;
    m_stoneSpent = 0.0f;
    m_foodSpent = 0.0f;
    m_goldSpent = 0.0f;
    m_hasMarket = 0;
    setup("dlg_dip", 0xc35e);
    set_fixed_position(ui::Rect(parent->m_rect.width / 2 - 0x17a, parent->m_rect.height / 2 - 0xed, 0x31f, 0x211));
    m_tributeShape = TShape::Load("tradicon.shp", 0xc62c, (StoragePoint)0x12);
    m_playerButtonShape = TShape::LoadShared("dlg_plbn.shp", 0xc63a, StoragePoint(0x12));
    m_colorBar = TShape::LoadShared("colbar.slp", 0xc668, StoragePoint(0x12));
    if (m_playerButtonShape.pointer == NULL || m_colorBar.pointer == NULL)
        return;

    BaseWorld *world = g_game->world.get();
    m_title = create_text(this, 0x267b, 0x6e, 0x1f, 0x230, 0x1e, FontSetOf(1), true, true, false, -1, false);
    if (!world->isWatching())
        m_needMarket = create_text(this, 0x2687, 0x228, 0x88, 0xaf, 0x3c, FontSetOf(0xb), true, true, true, -1, false);
    m_theirStanceTitle = create_text(this, 0x2689, 0xf9, 0x60, 0x50, 0x14, FontSetOf(0xb), false, true, false, -1, false);
    m_ourStanceTitle = create_text(this, 0x2688, 0x14c, 0x60, 0xd2, 0x14, FontSetOf(0xb), true, true, false, -1, false);
    m_nameTitle = create_text(this, 0x2686, 0x25, 0x6f, 0x82, 0x14, FontSetOf(0xb), false, true, false, -1, false);
    m_civilizationTitle =
        create_text(this, 0x267c, 0x95, 0x6f, 0x64, 0x14, FontSetOf(0xb), false, true, false, -1, false);
    m_stanceTitle = create_text(this, 0x268a, 0xf9, 0x6f, 0x50, 0x14, FontSetOf(0xb), false, true, false, -1, false);
    m_allyTitle = create_text(this, 0x267d, 0x148, 0x6f, 0x50, 0x14, FontSetOf(0xb), true, true, false, -1, false);
    m_neutralTitle = create_text(this, 0x267e, 0x192, 0x6f, 0x46, 0x14, FontSetOf(0xb), true, true, false, -1, false);
    m_enemyTitle = create_text(this, 0x267f, 0x1d8, 0x6f, 0x46, 0x14, FontSetOf(0xb), true, true, false, -1, false);
    formatText(text, localizedText(0x2680), (int)(g_game->getViewedPlayer()->m_attributes[46] * 100.0f));
    m_feeText = create_text(this, text, 0x214, 0x6a, 0xbe, 0x1e, FontSetOf(0xb), true, true, false, -1, false);
    if (!world->isWatching())
        m_tributeTitle =
            create_text(this, 0x2681, 0x184, 0x182, 0x12c, 0x1e, FontSetOf(0xb), false, true, false, -1, false);

    // A line for each player but Gaia.
    m_viewedLine = -1;
    unsigned int count = world->m_players.size();
    for (unsigned int i = 1; i < count; i++) {
        WorldPlayer *player = world->m_players[i].get();
        WorldPlayer *viewPlayer = world->getViewPlayer();
        int watched = g_game->prog_mode.pointer->m_mode == 2 || player->isViewedPlayer() || player->m_gameStatus != 0 ||
                      world->isWatching();
        if (player->isViewedPlayer())
            m_viewedLine = i - 1;
        int y = 0x88 + (i - 1) * 0x1e;
        m_names[i - 1] =
            create_text(this, player->getName(0).cString(), 0x25, y, 0x82, 0x1e,
                        FontSetOf(FontSet::Expanded{player->m_gameStatus == 2 || !player->hasPlayingCommPlayer() ? 8 : 0xb}), false, true, false, -1,
                        false);
        m_civilizations[i - 1] = create_text(this, player->m_civilization.pointer->getName(), 0xa9, y, 0x50, 0x1e,
                                             FontSetOf(FontSet::Expanded{0xb}), false, true, false, -1, false);
        m_stances[i - 1] = create_text(this, -2, 0xf9, y, 0x50, 0x1e, FontSetOf(FontSet::Expanded{0xb}), false, true, false, -1, false);
        if (player != viewPlayer) {
            unsigned char relation = player->getRelationWith(viewPlayer);
            if (!player->isViewedPlayer() && relation != 0) {
                if (relation == 1)
                    static_cast<TextPanel *>(m_stances[i - 1])->set_text(0x267e);
                else
                    static_cast<TextPanel *>(m_stances[i - 1])->set_text(0x267f);
            } else {
                static_cast<TextPanel *>(m_stances[i - 1])->set_text(0x267d);
            }
        } else {
            m_stances[i - 1]->set_visible(0);
        }

        if (!player->isViewedPlayer() && !world->isWatching()) {
            int first = (i - 1) * 3;
            ButtonPanel **stances = &m_stanceButtons[first];
            stances[0] = create_picture_button(this, 0, 0x160, y, 0x1e, 0x1e, 0, 0);
            stances[0]->set_help_info(PanelHelp(localizedText(0x768e), -1));
            m_stanceButtons[first + 1] = create_picture_button(this, 0, 0x1a6, y, 0x1e, 0x1e, 0, 0);
            m_stanceButtons[first + 1]->set_help_info(PanelHelp(localizedText(0x768f), -1));
            m_stanceButtons[first + 2] = create_picture_button(this, 0, 0x1ec, y, 0x1e, 0x1e, 0, 0);
            m_stanceButtons[first + 2]->set_help_info(PanelHelp(localizedText(0x7690), -1));
            if (g_game->getGameOptions().pointer->mTeamsLocked) {
                stances[0]->set_enabled(false);
                m_stanceButtons[first + 1]->set_enabled(false);
                m_stanceButtons[first + 2]->set_enabled(false);
            }
            for (int j = first; j < first + 3; j++) {
                m_stanceButtons[j]->set_radio_info(stances, 3);
                if (g_game->prog_mode.pointer->m_mode == 2)
                    m_stanceButtons[j]->set_enabled(false);
            }
            unsigned char relation = viewPlayer->getRelationWith(player);
            if (player != viewPlayer && relation != 0) {
                if (relation == 1)
                    m_stanceButtons[first + 1]->set_radio_button();
                else
                    m_stanceButtons[first + 2]->set_radio_button();
            } else {
                stances[0]->set_radio_button();
            }
        }

        // Tributes: not to a player out or watched, nor in the game mode 7,
        // and in a game of the kind 1 with the teams locked only to allies.
        if (!watched && g_game->getGameOptions().pointer->mGameMode != 7 &&
            (g_game->getGameOptions().pointer->mMultiPlayerKind != 1 || !g_game->getGameOptions().pointer->mTeamsLocked ||
             viewPlayer->isAllyOf(player))) {
            m_woodButtons[i - 1] =
                create_button(this, -2, 0, 0x21c, y, 0x28, 0x1e, 0xb, 0, 0, std::function<void()>());
            m_foodButtons[i - 1] =
                create_button(this, -2, 0, 0x24d, y, 0x28, 0x1e, 0xb, 0, 0, std::function<void()>());
            m_goldButtons[i - 1] =
                create_button(this, -2, 0, 0x27c, y, 0x28, 0x1e, 0xb, 0, 0, std::function<void()>());
            m_stoneButtons[i - 1] =
                create_button(this, -2, 0, 0x2af, y, 0x28, 0x1e, 0xb, 0, 0, std::function<void()>());
            m_woodButtons[i - 1]->set_picture(0, m_tributeShape, 0);
            m_foodButtons[i - 1]->set_picture(0, m_tributeShape, 2);
            m_goldButtons[i - 1]->set_picture(0, m_tributeShape, 3);
            m_stoneButtons[i - 1]->set_picture(0, m_tributeShape, 1);
            m_woodButtons[i - 1]->m_drawType = 7;
            m_foodButtons[i - 1]->m_drawType = 7;
            m_goldButtons[i - 1]->m_drawType = 7;
            m_stoneButtons[i - 1]->m_drawType = 7;
            m_woodButtons[i - 1]->set_help_info(PanelHelp(localizedText(0x7691), -1));
            m_foodButtons[i - 1]->set_help_info(PanelHelp(localizedText(0x7692), -1));
            m_goldButtons[i - 1]->set_help_info(PanelHelp(localizedText(0x7693), -1));
            m_stoneButtons[i - 1]->set_help_info(PanelHelp(localizedText(0x7694), -1));
        }
    }

    if (!world->isWatching()) {
        m_alliedVictory = create_check_box(this, 0x160, 0x17f, 0x1e, 0x1e, 0, 0);
        m_alliedVictory->set_state(g_game->getViewedPlayer()->getAlliedVictory());
        m_alliedVictory->set_help_info(PanelHelp(localizedText(0x7696), -1));
        if (g_game->prog_mode.pointer->m_mode == 2)
            m_alliedVictory->set_enabled(false);
        if (g_game->getGameOptions().pointer->mTeamsLocked)
            m_alliedVictory->set_enabled(false);
        if (g_game->getGameOptions().pointer->mVictory.m_type == 0xb)
            m_alliedVictory->set_enabled(false);
    }
    if (g_game->prog_mode.pointer->m_mode != 2) {
        m_okButton = create_button(this, 0xfa1, 0, 0x2a, 0x1a7, 0xd9, 0x1e, 0, 0, 0, std::function<void()>());
        m_clearButton = create_button(this, 0x2683, 0, 0x112, 0x1a7, 0xd9, 0x1e, 0, 0, 0, std::function<void()>());
        m_clearButton->set_help_info(PanelHelp(localizedText(0x7695), -1));
    }
    m_cancelButton = create_button(this, 0xfa2, 0, 0x1fa, 0x1a7, 0xd9, 0x1e, 0, 0, 0, std::function<void()>());
    m_cancelButton->set_help_info(PanelHelp(localizedText(0xfa2), -1));
    setHotKey(m_cancelButton, 0x1b);
    m_cancelButton->set_on_click([this] { delete this; });
    m_helpButton = create_button(this, 0xfa9, 0, 0x2b4, 0x17f, 0x1e, 0x1e, 0, 0, 0, std::function<void()>());

    // What is left of each resource, on the viewed player's line.
    formatText(text, "%ld", (long)(g_game->getViewedPlayer()->m_attributes[1] - m_woodSpent));
    m_woodLeft = create_text(this, text, 0x218, 0x88 + m_viewedLine * 0x1e, 0x31, 0x1e, FontSetOf(0xb), false, true,
                             false, -1, false);
    formatText(text, "%ld", (long)(g_game->getViewedPlayer()->m_attributes[0] - m_foodSpent));
    m_foodLeft = create_text(this, text, 0x249, 0x88 + m_viewedLine * 0x1e, 0x31, 0x1e, FontSetOf(0xb), false, true,
                             false, -1, false);
    formatText(text, "%ld", (long)(g_game->getViewedPlayer()->m_attributes[3] - m_goldSpent));
    m_goldLeft = create_text(this, text, 0x27a, 0x88 + m_viewedLine * 0x1e, 0x31, 0x1e, FontSetOf(0xb), false, true,
                             false, -1, false);
    formatText(text, "%ld", (long)(g_game->getViewedPlayer()->m_attributes[2] - m_stoneSpent));
    m_stoneLeft = create_text(this, text, 0x2ab, 0x88 + m_viewedLine * 0x1e, 0x31, 0x1e, FontSetOf(0xb), false, true,
                              false, -1, false);

    // The tributes' texts only with a market (the master 0x54).
    if (world->isWatching()) {
        m_feeText->set_visible(0);
        m_woodLeft->set_visible(0);
        m_foodLeft->set_visible(0);
        m_goldLeft->set_visible(0);
        m_stoneLeft->set_visible(0);
    } else if (g_game->getViewedPlayer()->m_objects->findObject(0x54, -1.0f, -1.0f, 1, 2, NULL) != NULL) {
        m_hasMarket = 1;
        m_needMarket->set_visible(0);
        m_feeText->set_visible(1);
        m_woodLeft->set_visible(1);
        m_foodLeft->set_visible(1);
        m_goldLeft->set_visible(1);
        m_stoneLeft->set_visible(1);
    } else {
        m_hasMarket = 0;
        m_needMarket->set_visible(1);
        m_feeText->set_visible(0);
        m_woodLeft->set_visible(0);
        m_foodLeft->set_visible(0);
        m_goldLeft->set_visible(0);
        m_stoneLeft->set_visible(0);
    }
    // No fee once the technology 0x1e is researched.
    if (g_game->getViewedPlayer()->m_techTree->getTechState(0x1e) == 3)
        m_feeText->set_visible(0);
    updateGoldButtons();
    updateWoodButtons();
    updateFoodButtons();
    updateStoneButtons();
    set_focus_child(m_okButton);
    Panel *order[3];
    int orderCount = 0;
    if (m_okButton != NULL)
        order[orderCount++] = m_okButton;
    if (m_clearButton != NULL)
        order[orderCount++] = m_clearButton;
    if (m_cancelButton != NULL)
        order[orderCount++] = m_cancelButton;
    set_tab_order(order, orderCount);
    set_use_bevels(false);
}

// 0x6aad60 (deleting)
// The compiler's destructor, left implicit (no declaration in the class): the
// executable has only the deleting one, with no virtual table store, scored
// against it.
KEPT_OUT_OF_LINE_CALLED(TribeDiplomacyDialog::~TribeDiplomacyDialog);

// 0x6aae50
// OK: allied victory and each stance changed sent as commands, then the
// tributes chosen (gold, wood, food, stone; not to an enemy in a game of
// the kind 0 with the teams locked), and the dialog closes. Help: the wait
// cursor. Clear: no tribute chosen. A tribute button: 100 of its resource
// more (500 with shift, 30000 with control), fee included, as much as is
// left when that is less.
int TribeDiplomacyDialog::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    char text[0x100];
    if (from != NULL && action == 1) {
        if (from == m_okButton) {
            TRIBE_Command *commands = static_cast<TRIBE_Command *>(g_game->world->m_commands);
            if (!g_game->world->isWatching()) {
                int state = m_alliedVictory->m_state;
                if (state != g_game->getViewedPlayer()->getAlliedVictory())
                    commands->sendAlliedVictory(WorldPlayerIndexIncludingGaia(g_game->getViewedPlayer()->m_index),
                                           m_alliedVictory->m_state);
            }
            for (unsigned int i = 1; i < g_game->world->m_players.size(); i++) {
                if (g_game->world->m_localPlayerIndex == (int)i || m_stanceButtons[(i - 1) * 3] == NULL)
                    continue;
                unsigned char relation;
                if (m_stanceButtons[(i - 1) * 3]->m_state == 1)
                    relation = 0;
                else
                    relation = m_stanceButtons[(i - 1) * 3 + 1]->m_state != 1 ? 3 : 1;
                if (g_game->world->isWatching())
                    continue;
                if (g_game->getViewedPlayer()->getRelation(WorldPlayerIndexIncludingGaia(i)) != relation)
                    commands->sendDiplomacy(WorldPlayerIndexIncludingGaia(g_game->getViewedPlayer()->m_index),
                                            (short)i, relation);
                if (g_game->getGameOptions().pointer->mMultiPlayerKind == 0 && g_game->getGameOptions().pointer->mTeamsLocked &&
                    relation == 3)
                    continue;
                if (m_goldTributes[i - 1] > 0.0f)
                    g_game->getViewedPlayer()->sendTribute(i, 3, m_goldTributes[i - 1],
                                                           g_game->getViewedPlayer()->m_attributes[46]);
                if (m_woodTributes[i - 1] > 0.0f)
                    g_game->getViewedPlayer()->sendTribute(i, 1, m_woodTributes[i - 1],
                                                           g_game->getViewedPlayer()->m_attributes[46]);
                if (m_foodTributes[i - 1] > 0.0f)
                    g_game->getViewedPlayer()->sendTribute(i, 0, m_foodTributes[i - 1],
                                                           g_game->getViewedPlayer()->m_attributes[46]);
                if (m_stoneTributes[i - 1] > 0.0f)
                    g_game->getViewedPlayer()->sendTribute(i, 2, m_stoneTributes[i - 1],
                                                           g_game->getViewedPlayer()->m_attributes[46]);
            }
            delete this;
            return 1;
        }
        if (from == m_helpButton) {
            set_wait_cursor();
            return 1;
        }
        if (from == m_clearButton) {
            m_foodSpent = 0.0f;
            m_goldSpent = 0.0f;
            m_stoneSpent = 0.0f;
            m_woodSpent = 0.0f;
            for (int i = 0; i < 8; i++) {
                if (m_goldButtons[i] != NULL)
                    m_goldButtons[i]->set_text(0, " ");
                if (m_foodButtons[i] != NULL)
                    m_foodButtons[i]->set_text(0, " ");
                if (m_woodButtons[i] != NULL)
                    m_woodButtons[i]->set_text(0, " ");
                if (m_stoneButtons[i] != NULL)
                    m_stoneButtons[i]->set_text(0, " ");
                m_goldTributes[i] = 0.0f;
                m_foodTributes[i] = 0.0f;
                m_stoneTributes[i] = 0.0f;
                m_woodTributes[i] = 0.0f;
            }
            formatText(text, "%ld", (long)g_game->getViewedPlayer()->m_attributes[3]);
            static_cast<TextPanel *>(m_goldLeft)->set_text(text, std::vector<TextFontChange>());
            formatText(text, "%ld", (long)g_game->getViewedPlayer()->m_attributes[0]);
            static_cast<TextPanel *>(m_foodLeft)->set_text(text, std::vector<TextFontChange>());
            formatText(text, "%ld", (long)g_game->getViewedPlayer()->m_attributes[1]);
            static_cast<TextPanel *>(m_woodLeft)->set_text(text, std::vector<TextFontChange>());
            formatText(text, "%ld", (long)g_game->getViewedPlayer()->m_attributes[2]);
            static_cast<TextPanel *>(m_stoneLeft)->set_text(text, std::vector<TextFontChange>());
            updateGoldButtons();
            updateWoodButtons();
            updateStoneButtons();
            updateFoodButtons();
            return 1;
        }

        float fee = 0.0f;
        float step = 100.0f;
        if (from->m_mouseDownShift)
            step = 500.0f;
        if (from->m_mouseDownControl)
            step = 30000.0f;
        if (g_game->getViewedPlayer()->m_attributes[46] > 0.0f)
            fee = g_game->getViewedPlayer()->m_attributes[46];
        float cost = step * fee + step;
        for (unsigned int i = 1; i < g_game->world->m_players.size(); i++) {
            if (from == m_goldButtons[i - 1]) {
                if (updateGoldButtons() == 0) {
                    if (cost > g_game->getViewedPlayer()->m_attributes[3] - m_goldSpent) {
                        float part = (g_game->getViewedPlayer()->m_attributes[3] - m_goldSpent) / (fee + 1.0f);
                        m_goldTributes[i - 1] += part;
                        m_goldSpent = part * fee + part + m_goldSpent;
                    } else {
                        m_goldTributes[i - 1] += step;
                        m_goldSpent = cost + m_goldSpent;
                    }
                    formatText(text, "%ld", (long)(g_game->getViewedPlayer()->m_attributes[3] - m_goldSpent));
                    static_cast<TextPanel *>(m_goldLeft)->set_text(text, std::vector<TextFontChange>());
                    formatText(text, "%ld", (long)m_goldTributes[i - 1]);
                    m_goldButtons[i - 1]->set_text(0, text);
                    updateGoldButtons();
                    return 1;
                }
                formatText(text, "%ld",
                           (long)(std::max)(g_game->getViewedPlayer()->m_attributes[3] - m_goldSpent, 0.0f));
                static_cast<TextPanel *>(m_goldLeft)->set_text(text, std::vector<TextFontChange>());
                updateGoldButtons();
                return 1;
            }
            if (from == m_woodButtons[i - 1]) {
                if (updateWoodButtons() == 0) {
                    if (cost > g_game->getViewedPlayer()->m_attributes[1] - m_woodSpent) {
                        float part = (g_game->getViewedPlayer()->m_attributes[1] - m_woodSpent) / (fee + 1.0f);
                        m_woodTributes[i - 1] += part;
                        m_woodSpent = part * fee + part + m_woodSpent;
                    } else {
                        m_woodTributes[i - 1] += step;
                        m_woodSpent += cost;
                    }
                    formatMessage(text, "%ld", (long)(g_game->getViewedPlayer()->m_attributes[1] - m_woodSpent));
                    static_cast<TextPanel *>(m_woodLeft)->set_text(text, std::vector<TextFontChange>());
                    formatMessage(text, "%ld", (long)m_woodTributes[i - 1]);
                    m_woodButtons[i - 1]->set_text(0, text);
                    updateWoodButtons();
                    return 1;
                }
                formatMessage(text, "%ld",
                              (long)(std::max)(g_game->getViewedPlayer()->m_attributes[1] - m_woodSpent, 0.0f));
                static_cast<TextPanel *>(m_woodLeft)->set_text(text, std::vector<TextFontChange>());
                updateWoodButtons();
                return 1;
            }
            if (from == m_foodButtons[i - 1]) {
                if (updateFoodButtons() == 0) {
                    if (cost > g_game->getViewedPlayer()->m_attributes[0] - m_foodSpent) {
                        float part = (g_game->getViewedPlayer()->m_attributes[0] - m_foodSpent) / (fee + 1.0f);
                        m_foodTributes[i - 1] += part;
                        m_foodSpent = part * fee + part + m_foodSpent;
                    } else {
                        m_foodTributes[i - 1] += step;
                        m_foodSpent += cost;
                    }
                    formatMessage(text, "%ld", (long)(g_game->getViewedPlayer()->m_attributes[0] - m_foodSpent));
                    static_cast<TextPanel *>(m_foodLeft)->set_text(text, std::vector<TextFontChange>());
                    formatMessage(text, "%ld", (long)m_foodTributes[i - 1]);
                    m_foodButtons[i - 1]->set_text(0, text);
                    updateFoodButtons();
                    return 1;
                }
                formatMessage(text, "%ld",
                              (long)(std::max)(g_game->getViewedPlayer()->m_attributes[0] - m_foodSpent, 0.0f));
                static_cast<TextPanel *>(m_foodLeft)->set_text(text, std::vector<TextFontChange>());
                updateFoodButtons();
                return 1;
            }
            if (from == m_stoneButtons[i - 1]) {
                if (updateStoneButtons() == 0) {
                    if (cost > g_game->getViewedPlayer()->m_attributes[2] - m_stoneSpent) {
                        float part = (g_game->getViewedPlayer()->m_attributes[2] - m_stoneSpent) / (fee + 1.0f);
                        m_stoneTributes[i - 1] += part;
                        m_stoneSpent = part * fee + part + m_stoneSpent;
                    } else {
                        m_stoneTributes[i - 1] += step;
                        m_stoneSpent += cost;
                    }
                    formatMessage(text, "%ld", (long)(g_game->getViewedPlayer()->m_attributes[2] - m_stoneSpent));
                    static_cast<TextPanel *>(m_stoneLeft)->set_text(text, std::vector<TextFontChange>());
                    formatMessage(text, "%ld", (long)m_stoneTributes[i - 1]);
                    m_stoneButtons[i - 1]->set_text(0, text);
                    updateStoneButtons();
                    return 1;
                }
                formatMessage(text, "%ld",
                              (long)(std::max)(g_game->getViewedPlayer()->m_attributes[2] - m_stoneSpent, 0.0f));
                static_cast<TextPanel *>(m_stoneLeft)->set_text(text, std::vector<TextFontChange>());
                updateStoneButtons();
                return 1;
            }
        }
    }
    return Panel::action(from, action, value1, value2);
}

// 0x6abfc0
// Same 0.85 (the four alike): the executable keeps the flag in a register
// through the loop and stores it at each pass, this build reads it from
// its slot (two attempts, layout only). Tried: a bool flag (0.828), the
// branches the other way round (0.832) and a named flag in the else (0.850)
// do not part the merged set_enabled calls. The flag as one
// `||` expression, int (0.850) or bool (0.828): the executable keeps it in
// eax across the loop and negates it per call; this build hoists it.
// A pointer walk over the buttons, a local per button, the tests
// the other way round, the flag as one expression: 0.850 at best. This
// build loads set_enabled's slot once before the two calls (`call R`); the
// executable calls through the slot in each branch. Layout only.
int TribeDiplomacyDialog::updateFoodButtons()
{
    int none;
    if (g_game->prog_mode.pointer->m_mode == 2 || g_game->getViewedPlayer()->m_attributes[0] - m_foodSpent <= 0.0f)
        none = 1;
    else
        none = 0;
    for (int i = 0; i < 8; i++) {
        if (m_foodButtons[i] != NULL) {
            if (i == m_viewedLine)
                m_foodButtons[i]->set_enabled(false);
            else
                m_foodButtons[i]->set_enabled(!none);
            if (m_hasMarket != 0)
                m_foodButtons[i]->set_visible(1);
            else
                m_foodButtons[i]->set_visible(0);
        }
    }
    return none;
}

// 0x6ac060
// Same 0.85, as updateFoodButtons.
int TribeDiplomacyDialog::updateGoldButtons()
{
    int none;
    if (g_game->prog_mode.pointer->m_mode == 2 || g_game->getViewedPlayer()->m_attributes[3] - m_goldSpent <= 0.0f)
        none = 1;
    else
        none = 0;
    for (int i = 0; i < 8; i++) {
        if (m_goldButtons[i] != NULL) {
            if (i == m_viewedLine)
                m_goldButtons[i]->set_enabled(false);
            else
                m_goldButtons[i]->set_enabled(!none);
            if (m_hasMarket != 0)
                m_goldButtons[i]->set_visible(1);
            else
                m_goldButtons[i]->set_visible(0);
        }
    }
    return none;
}

// 0x6ac100
// Same 0.85, as updateFoodButtons.
int TribeDiplomacyDialog::updateStoneButtons()
{
    int none;
    if (g_game->prog_mode.pointer->m_mode == 2 || g_game->getViewedPlayer()->m_attributes[2] - m_stoneSpent <= 0.0f)
        none = 1;
    else
        none = 0;
    for (int i = 0; i < 8; i++) {
        if (m_stoneButtons[i] != NULL) {
            if (i == m_viewedLine)
                m_stoneButtons[i]->set_enabled(false);
            else
                m_stoneButtons[i]->set_enabled(!none);
            if (m_hasMarket != 0)
                m_stoneButtons[i]->set_visible(1);
            else
                m_stoneButtons[i]->set_visible(0);
        }
    }
    return none;
}

// 0x6ac1a0
// Same 0.85, as updateFoodButtons.
int TribeDiplomacyDialog::updateWoodButtons()
{
    int none;
    if (g_game->prog_mode.pointer->m_mode == 2 || g_game->getViewedPlayer()->m_attributes[1] - m_woodSpent <= 0.0f)
        none = 1;
    else
        none = 0;
    for (int i = 0; i < 8; i++) {
        if (m_woodButtons[i] != NULL) {
            if (i == m_viewedLine)
                m_woodButtons[i]->set_enabled(false);
            else
                m_woodButtons[i]->set_enabled(!none);
            if (m_hasMarket != 0)
                m_woodButtons[i]->set_visible(1);
            else
                m_woodButtons[i]->set_visible(0);
        }
    }
    return none;
}

// 0x6ac240
// The frame of each player's colour in the order 0, 1, 2, 6, 3, 7, 4, 5
// (as the chat dialog's), 8 on without a market, beside its line.
void TribeDiplomacyDialog::draw()
{
    Panel::draw();
    if (m_playerButtonShape.pointer == NULL)
        return;
    BaseWorld *world = g_game->world.get();
    for (int i = 0; i < (int)world->m_players.size() - 1; i++) {
        RGE_Color_Table *colors = world->m_players[i + 1]->m_displayColor;
        if (colors == NULL)
            continue;
        int x = m_rect.x + 0x24;
        int y = m_rect.y + 0x8b + i * 0x1e;
        int frame = 0;
        switch (colors->m_statisticsText) {
        case 0:
            frame = 0;
            break;
        case 1:
            frame = 1;
            break;
        case 2:
            frame = 2;
            break;
        case 3:
            frame = 4;
            break;
        case 4:
            frame = 6;
            break;
        case 5:
            frame = 7;
            break;
        case 6:
            frame = 3;
            break;
        case 7:
            frame = 5;
            break;
        }
        int hasMarket = m_hasMarket;
        if (m_colorBar.pointer != NULL && m_renderArea->Lock("TribeDiplomacyDialog::draw") != NULL) {
            m_colorBar.pointer->shape_draw(m_renderArea, x, y, hasMarket != 0 ? frame : frame + 8, NULL,
                                           &g_shapeDrawOptions);
            m_renderArea->Unlock("TribeDiplomacyDialog::draw");
        }
    }
}
