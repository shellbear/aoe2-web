// tribesendmessagedialog.cpp: the chat dialogs (tribesendmessagedialog.h).
//
// Original path: not known (provisional, after the class). The whole file
// is reconstructed (0x683910 to 0x686cf0) but what the compiler writes: the
// deleting destructors (claimed at the destructors) and
// BaseWorld::getViewPlayer's copy kept out of line (0x6866b0). The two
// functions behind it, 0x686cf0 and 0x687600, are ToolBoxPanel's
// (toolboxpanel.cpp).

#include "game/ui/tribesendmessagedialog.h"

#include <stdlib.h>
#include <string.h>

#include <functional>
#include <vector>

#include "engine/filesystem.h"
#include "engine/filesystem/pathutils.h"
#include "engine/localization/localizationmanager.h"
#include "engine/render/drawarea.h"
#include "engine/render/shape.h"
#include "engine/strings/strings.h"
#include "engine/ui/bevelledborder.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/dialogpanel.h"
#include "engine/ui/editpanel.h"
#include "engine/ui/listpanel.h"
#include "engine/ui/panel.h"
#include "engine/ui/solidcolordrawable.h"
#include "engine/ui/styledpanel.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/uicolor.h"
#include "game/baseworld.h"
#include "game/comm/commhandler/commhandler.h"
#include "game/comm/commhandler/commplayer.h"
#include "game/dlc/civilization.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "game/sound/gamesoundeffectsmanager.h"
#include "game/ui/gamescreen.h"
#include "game/world.h"
#include "game/world/worldplayer.h"
#include "pauserequest.h"
#include "tchat.h"
#include "temporaryaddress.h"
#include "ucs2utf8.h"
#include "keptoutofline.h"

// Defined here.

unsigned char g_sendMessageLinesHidden;
bool g_sendMessageImeOpen;
bool g_sendQuickMessageImeOpen;

// A text of the string tables, "" when there is none. Inline: the binary
// expands it at every use.
static inline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// 0x683910
// With the CRT's array templates out of line (compare.py) the gap is
// partly register choice; the calls are the same.
// The title; the four choices of whom to send to; a line for each player
// playing (its box to send to and its box to mute only for another
// computer's player); the chat so far, each line's tags skipped; the field;
// the two buttons of the list of texts (the second disabled in the game
// mode 5) and the list; OK (Escape) and cancel; and the players' lines shown
// or hidden as the last dialog left them.
// Same 0.86: the calls, their arguments, the tests and the stores are the
// executable's in order; its frame is 12 bytes larger and its loop over the
// players keeps the player's number in a register and steps two pointers
// where this build keeps the line's number, which moves the frame's slots
// (two attempts, layout only). The chat lines' vectors as
// temporaries whose address is passed (TEMPORARY_ADDRESS), zeroed once as
// in the executable.
// Tests in the executable's sense (ifflip/ifflip2).
TribeSendMessageDialog::TribeSendMessageDialog(Panel *parent, const ChatDialogLayout &layout,
                                               const std::function<void()> &onClose)
    : DialogPanel("Send Message Dialog", parent, layout.m_size), m_onClose(onClose), m_pause(1, 0)
{
    m_title = NULL;
    for (int i = 0; i < 8; i++) {
        m_names[i] = NULL;
        m_civilizations[i] = NULL;
        m_sendTo[i] = NULL;
        m_players[i] = g_nullCommPlayerIndexIncludingGaia;
        m_mute[i] = NULL;
    }
    m_sendToButtons[0] = NULL;
    m_sendToButtons[1] = NULL;
    m_sendToButtons[2] = NULL;
    m_showLinesButton = NULL;
    m_input = NULL;
    m_inputTitle = NULL;
    m_okButton = NULL;
    m_cancelButton = NULL;
    m_helpButton = NULL;
    unk_0x304 = 0;
    m_textListButtons[0] = NULL;
    m_textListButtons[1] = NULL;
    m_textList = NULL;
    m_textListScrollBar = NULL;
    m_linesHidden = g_sendMessageLinesHidden;
    m_colorBar = TShape::LoadShared("colbar.slp", 0xc668, StoragePoint(0x12));
    m_muteShape = TShape::LoadShared("btn_mute.slp", 0xc667, StoragePoint(0x12));
    setup(layout.m_infoName.cString(), layout.m_infoId);

    int left = layout.m_left;
    int top = layout.m_top;
    if (!create_text(this, &m_title, 0x2668, left, top, m_rect.width - 0x6e, 0x28, 1, true, true, false))
        return;
    int y = top + (layout.m_playerCount > 5 ? 0x32 : 0x3c);
    m_sendToButtons[0] = create_button(this, 0x2669, 0x2669, left + 8, y, 0x78, 0x1e, 0xa, 0, 0, std::function<void()>());
    m_sendToButtons[1] =
        create_button(this, 0x266a, 0x266a, left + 0x88, y, 0x78, 0x1e, 0xa, 0, 0, std::function<void()>());
    m_sendToButtons[2] =
        create_button(this, 0x266b, 0x266b, left + 0x109, y, 0x78, 0x1e, 0xa, 0, 0, std::function<void()>());
    m_sendToButtons[3] =
        create_button(this, 0x26de, 0x26de, left + 0x189, y, 0x78, 0x1e, 0xa, 0, 0, std::function<void()>());
    for (int i = 0; i < 4; i++)
        m_sendToButtons[i]->set_radio_info(m_sendToButtons, 4);
    m_sendToButtons[3]->set_state(1);
    m_sendToButtons[0]->set_help_info(PanelHelp(localizedText(0x7851), -1));
    m_sendToButtons[1]->set_help_info(PanelHelp(localizedText(0x7852), -1));
    m_sendToButtons[2]->set_help_info(PanelHelp(localizedText(0x7853), -1));
    m_sendToButtons[3]->set_help_info(PanelHelp(localizedText(0x7854), -1));

    // A line for each player playing, in order of their numbers.
    int lineY = y + 0x28;
    m_linesTop = lineY;
    int line = 0;
    for (unsigned int i = 1; i <= layout.m_lastPlayer; i++) {
        CommPlayer &commPlayer = g_commPlayers.m_players.m_items[i - 1];
        WorldPlayer *player = commPlayer.getWorldPlayer();
        if (player == NULL || !player->isPlaying())
            continue;
        m_players[line] = CommPlayerIndexIncludingGaia(i);
        player->isViewedPlayer();
        bool out = player->m_gameStatus == 2 ||
                   (g_game->getGameOptions().pointer->mMultiPlayerKind == 1 && !commPlayer.isPlaying());
        int font = out ? 8 : 0xb;
        if (!commPlayer.isHumanPlaying()) {
            create_text(this, &m_names[line], player->getName(0).cString(), left + 0x32, lineY, 0xbe, 0x1e, font,
                        false, true, false);
        } else {
            FontSetOf fonts(FontSet::Expanded{font});
            m_names[line] =
                create_text(this, g_commHandler->getPlayerName(CommPlayerIndexIncludingGaia(i)).m_name.cString(),
                            left + 0x32, lineY, 0xbe, 0x1e, fonts, false, true, false, -1, false);
        }
        create_text(this, &m_civilizations[line], player->m_civilization.pointer->getName(), left + 0x104, lineY,
                    0x78, 0x1e, 0xb, false, true, false);
        if (!commPlayer.isLocal() && commPlayer.isPlaying()) {
            m_sendTo[line] = create_check_box(this, left + 0xa, lineY, 0x1e, 0x1e, 0, 0);
            m_sendTo[line]->set_help_info(PanelHelp(localizedText(0x7855), -1));
            m_mute[line] = create_check_box(this, left + 0x1e0, lineY, 0x1e, 0x1e, 0, 0);
            m_mute[line]->set_picture(0, m_muteShape, 0);
            m_mute[line]->set_picture(1, m_muteShape, 2);
            if (g_chat->getOtherDestination(CommPlayerIndexIncludingGaia(i)))
                m_mute[line]->set_state(1);
            else
                m_mute[line]->set_state(0);
            if (g_chat->getDestination(CommPlayerIndexIncludingGaia(i)))
                m_sendTo[line]->set_state(1);
            else
                m_sendTo[line]->set_state(0);
        }
        line++;
        lineY += 0x1e;
    }

    // The chat so far, under the lines.
    lineY += 5;
    int rows = layout.m_playerCount - 1;
    int spare = 0x1e * ((rows <= 4 ? 4 : 8) - rows);
    m_chatTop = lineY;
    if (layout.m_playerCount <= 5)
        m_chatHeight = spare + 0x60;
    else
        m_chatHeight = spare + 0x50;
    if (!create_text(this, &m_chat, "", left + 0xa, lineY, 0x1f4, m_chatHeight, 0xa, false, false, false))
        return;
    TextPanel *chat = static_cast<TextPanel *>(m_chat);
    m_chatScrollBar = create_auto_scrollbar(chat);
    lineY += m_chatHeight + 4;
    chat->m_look.SetBorder(new ui::BevelledBorder(ui::BevelledBorder::Type(1), GetBevelColors()));
    static_cast<TextPanel *>(m_chat)->m_look.SetBackground(
        new ui::SolidColorDrawable(ui::Color(g_uiColors[ColorPreset::Black50])));
    static_cast<TextPanel *>(m_chat)->remove_all_lines();

    // The field, the button that shows or hides the lines, and the list of
    // texts with its two buttons.
    if (!create_text(this, &m_inputTitle, 0x2668, left, lineY, 0x63, 0x1e, 4, true, true, false))
        return;
    lineY += 5;
    m_input = create_input(this, reinterpret_cast<int>(static_cast<const char *>("")), 100, 0,
                           ui::Rect(left + 0x63, lineY, 0x183, 0x17), true, g_sendMessageImeOpen, true, false);
    m_input->set_help_info(PanelHelp(localizedText(0x7850), -1));
    m_showLinesButton =
        create_button(this, 0x266f, 0, left + 0x1e6, lineY, 0x17, 0x17, 0xa, 0, 0, std::function<void()>());
    int listY = lineY + 0x1e;
    m_textListButtons[0] = create_button(this, 0x26df, 0, left, listY, 0x63, 0x1e, 0xa, 0, 0, std::function<void()>());
    m_textListButtons[1] =
        create_button(this, 0x26e4, 0, left, lineY + 0x41, 0x63, 0x1e, 0xa, 0, 0, std::function<void()>());
    for (int i = 0; i < 2; i++)
        m_textListButtons[i]->set_radio_info(m_textListButtons, 2);
    m_textListButtons[0]->set_state(1);
    m_textListButtons[1]->set_state(0);
    m_textListButtons[0]->set_radio_button();
    if (g_game->getGameOptions().pointer->mGameMode == 5)
        m_textListButtons[1]->set_enabled(false);
    m_textList = create_list(this, left + 0x63, listY, 0x199, 0x5a, 0xb);
    m_textListScrollBar = create_auto_scrollbar(m_textList);
    m_textList->remove_all_lines();
    m_textList->unk_0x194 = 0;
    fillTextList();

    int buttonY = listY + 0x5a;
    m_okButton = create_button(this, 0x26e0, 0, left + 0x28, buttonY, 0xc8, 0x1e, 0, 0, 0, std::function<void()>());
    m_okButton->m_hotKey = 0x1b;
    m_okButton->m_hotKeyShift = 0;
    m_okButton->m_hotKeyControl = 0;
    m_okButton->m_hotKeyAlt = 0;
    m_cancelButton =
        create_button(this, 0x4e85, 0, left + 0x118, buttonY, 0xc8, 0x1e, 0, 0, 0, std::function<void()>());

    // The chat's lines, from the oldest: past the last one written first
    // when the lines went round.
    char buffer[0x200];
    unsigned char color;
    unsigned char background;
    if (g_chat->hasWrapped()) {
        unsigned int last = g_chat->GetLineCount();
        for (unsigned int i = last + 1; i < 50; i++) {
            char *text = buffer;
            char *lineText = g_chat->GetLine(i);
            if (lineText != NULL) {
                strcpy_s(buffer, lineText);
                chatLineColors(&text, &color, &background);
            } else {
                buffer[0] = '\0';
            }
            static_cast<TextPanel *>(m_chat)->wrap_text(text, TEMPORARY_ADDRESS(std::vector<TextFontChange>()), 0);
        }
        for (unsigned int i = 0; i <= last; i++) {
            char *text = buffer;
            char *lineText = g_chat->GetLine(i);
            if (lineText != NULL) {
                strcpy_s(buffer, lineText);
                chatLineColors(&text, &color, &background);
            } else {
                buffer[0] = '\0';
            }
            static_cast<TextPanel *>(m_chat)->wrap_text(text, TEMPORARY_ADDRESS(std::vector<TextFontChange>()), 0);
        }
    } else {
        unsigned int last = g_chat->GetLineCount();
        for (unsigned int i = 0; i <= last; i++) {
            char *text = buffer;
            char *lineText = g_chat->GetLine(i);
            if (lineText != NULL) {
                strcpy_s(buffer, lineText);
                chatLineColors(&text, &color, &background);
            } else {
                buffer[0] = '\0';
            }
            static_cast<TextPanel *>(m_chat)->wrap_text(text, TEMPORARY_ADDRESS(std::vector<TextFontChange>()), 0);
        }
    }
    showPlayerLines();
    static_cast<TextPanel *>(m_chat)->scroll(7, 0, true);
    set_use_bevels(false);
}

// 0x684fd0
TribeSendQuickMessageDialog::TribeSendQuickMessageDialog(StyledPanel *parent, int toAll)
    : DialogPanel("Send Quick Message Dialog", parent, ui::Position(0x21c, 0x23)), m_toAll(toAll), m_pause(1, 0)
{
    setup(parent->get_popup_info_name(), parent->get_popup_info_id());
    if (create_text(this, &m_title, m_toAll != 0 ? 0x266d : 0x2668, 5, 5, 0x78, 0x19, 4, true, true, false)) {
        m_input = create_input(this, reinterpret_cast<int>(static_cast<const char *>("")), 100, 0,
                               ui::Rect(0x82, 5, 0x195, 0x19), true, g_sendQuickMessageImeOpen, true, false);
        set_focus_child(m_input);
    }
}

// 0x685160, 0x685290 (deleting)
TribeSendMessageDialog::~TribeSendMessageDialog()
{
    g_sendMessageLinesHidden = m_linesHidden;
}

// 0x685230, 0x6852c0 (deleting)
TribeSendQuickMessageDialog::~TribeSendQuickMessageDialog()
{
}

// 0x6852f0
// The button of the lines shows or hides them. Any press, release or
// double click (1 to 3) is noted by the game's screen (+0xd58). A double
// click in the list sends its line as Enter in the field does; a click puts
// it in the field. Enter sends the text (unless it was a cheat; with a
// sound in a game of one player) and empties the field; Escape and cancel
// close; OK keeps the boxes, closes, then sends the text. A player's box
// chooses "the players chosen"; the first two choices tick the allies (this
// computer's player with them) or the enemies of the player seen from, the
// third every box.
int TribeSendMessageDialog::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    int kind;
    if (from != NULL) {
        if (from == m_showLinesButton) {
            m_linesHidden = m_linesHidden == 0;
            showPlayerLines();
            return 1;
        }
        if ((unsigned int)(action - 1) <= 2)
            g_gameScreen->m_needsRedraw = 1;
        if (from == m_textList && action == 3) {
            int selected = m_textList->m_selectedLine;
            static_cast<EditPanel *>(m_input)
                ->setText(selected != -1 ? m_textList->get_line_text(selected, 0) : "");
            from = m_input;
            action = 0;
        }
        if (from == m_textList && action == 2) {
            int selected = m_textList->m_selectedLine;
            static_cast<EditPanel *>(m_input)
                ->setText(selected != -1 ? m_textList->get_line_text(selected, 0) : "");
        } else if (action == 1 && (from == m_textListButtons[0] || from == m_textListButtons[1])) {
            fillTextList();
        }
        if (from == m_input) {
            if (action == 0) {
                if (static_cast<EditPanel *>(m_input)->currentText() != NULL &&
                    *static_cast<EditPanel *>(m_input)->currentText() != '\0') {
                    char text[0x65];
                    CopyText(text, static_cast<EditPanel *>(m_input)->currentText());
                    if (text[0] != '\0') {
                        if (g_game->tryCommandOrCheat(WorldPlayerIndexIncludingGaia(g_game->world->m_localPlayerIndex), text) == 0) {
                            kind = g_game->getGameOptions().pointer->mMultiPlayerKind;
                            if (kind != 1)
                                g_gameSoundEffectsManager->cueSound(2, 0, 0);
                            sendText(text);
                        }
                        static_cast<EditPanel *>(m_input)->setText("");
                        return 1;
                    }
                }
            } else if (action == 1) {
                updateChatGroups();
                g_sendMessageImeOpen = static_cast<EditPanel *>(m_input)->isImeOpen();
                m_onClose();
                delete this;
            }
            return 1;
        }
        if (from == m_cancelButton) {
            updateChatGroups();
            g_sendMessageImeOpen = static_cast<EditPanel *>(m_input)->isImeOpen();
            m_onClose();
            delete this;
            return 1;
        }
        if (from == m_okButton) {
            if (action == 1) {
                saveDestinations();
                char text[0x65];
                if (static_cast<EditPanel *>(m_input)->currentText() != NULL &&
                    *static_cast<EditPanel *>(m_input)->currentText() != '\0')
                    CopyText(text, static_cast<EditPanel *>(m_input)->currentText());
                else
                    text[0] = '\0';
                updateChatGroups();
                g_sendMessageImeOpen = static_cast<EditPanel *>(m_input)->isImeOpen();
                delete this;
                if (text[0] != '\0' &&
                    g_game->tryCommandOrCheat(WorldPlayerIndexIncludingGaia(g_game->world->m_localPlayerIndex), text) == 0) {
                    kind = g_game->getGameOptions().pointer->mMultiPlayerKind;
                    sendText(text);
                }
                return 1;
            }
        } else if (from == m_helpButton) {
            set_wait_cursor();
            return 1;
        } else if (from == m_sendTo[0] || from == m_sendTo[1] || from == m_sendTo[2] || from == m_sendTo[3] ||
                   from == m_sendTo[4] || from == m_sendTo[5] || from == m_sendTo[6] || from == m_sendTo[7]) {
            m_sendToButtons[0]->set_state(0);
            m_sendToButtons[1]->set_state(0);
            m_sendToButtons[2]->set_state(0);
            m_sendToButtons[3]->set_state(1);
        } else if (from == m_sendToButtons[0]) {
            WorldPlayer *viewed = g_game->world->getViewPlayer();
            for (int i = 0; i < 8; i++) {
                if (m_sendTo[i] != NULL) {
                    WorldPlayerIndexIncludingGaia index = g_game->getWorldPlayerIndex(m_players[i]);
                    if (viewed->m_index == index.m_value || viewed->isAlly(index))
                        m_sendTo[i]->set_state(1);
                    else
                        m_sendTo[i]->set_state(0);
                }
            }
            saveDestinations();
            return 1;
        } else if (from == m_sendToButtons[1]) {
            WorldPlayer *viewed = g_game->world->getViewPlayer();
            for (int i = 0; i < 8; i++) {
                if (m_sendTo[i] != NULL) {
                    WorldPlayerIndexIncludingGaia index = g_game->getWorldPlayerIndex(m_players[i]);
                    if (viewed->m_index != index.m_value && viewed->isEnemy(index))
                        m_sendTo[i]->set_state(1);
                    else
                        m_sendTo[i]->set_state(0);
                }
            }
            saveDestinations();
            return 1;
        } else if (from == m_sendToButtons[2] && action == 1) {
            for (int i = 0; i < 8; i++) {
                if (m_sendTo[i] != NULL)
                    m_sendTo[i]->set_state(1);
            }
            saveDestinations();
            return 1;
        }
        saveDestinations();
        return 1;
    }
    return Panel::action(NULL, action, value1, value2);
}

// 0x685890
// The text is sent to everyone (unless it was a cheat), or, with `toAll`,
// only logged in a game of several players' kind other than 1.
int TribeSendQuickMessageDialog::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    if (from != NULL && from == m_input) {
        EditPanel *input = static_cast<EditPanel *>(m_input);
        if (action == 0) {
            if (input->currentText() != NULL && *static_cast<EditPanel *>(m_input)->currentText() != '\0') {
                char text[0x65];
                CopyText(text, static_cast<EditPanel *>(m_input)->currentText());
                if (m_toAll == 0) {
                    if (g_game->tryCommandOrCheat(WorldPlayerIndexIncludingGaia(g_game->world->m_localPlayerIndex), text) == 0) {
                        g_game->getGameOptions().pointer->mMultiPlayerKind;
                        sendText(text);
                    }
                } else if (g_game->getGameOptions().pointer->mMultiPlayerKind != 1) {
                    FUN_0044a090(g_game->unk_0xac, "%s", text);
                }
            }
            g_sendQuickMessageImeOpen = static_cast<EditPanel *>(m_input)->isImeOpen();
            delete this;
            return 1;
        }
        if (action == 1) {
            g_sendQuickMessageImeOpen = input->isImeOpen();
            delete this;
            return 1;
        }
    }
    return StyledPanel::action(from, action, value1, value2);
}

// 0x685a40
// Same 0.94: the executable passes the player to the chat's two setters as a
// typed index, copied onto the stack (tchat.h declares an int).
void TribeSendMessageDialog::saveDestinations()
{
    for (int i = 0; i < 8; i++) {
        if (!(g_nullCommPlayerIndexIncludingGaia == m_players[i]) && m_sendTo[i] != NULL) {
            if (m_sendTo[i]->m_state == 0)
                g_chat->setDestination(m_players[i], false);
            else
                g_chat->setDestination(m_players[i], true);
            if (m_mute[i]->m_state == 0)
                g_chat->setOtherDestination(m_players[i], false);
            else
                g_chat->setOtherDestination(m_players[i], true);
        }
    }
}

// 0x685ac0
void TribeSendMessageDialog::updateChatGroups()
{
    ::updateChatGroups(g_commHandler, g_chat);
}

// 0x685ae0
// The comm players walked with a pointer,
// which gives the executable's loop (the number compared with 9): the
// calls, tests and stores are the executable's in order; the rest is the
// frame (where the help String temporary lies; layout only).
// The layout as a one-element array (lever ag: the executable keeps
// it right under the cookie) and each interface name a bound temporary
// (lever bl: no /sdl clearing of a named String): 0.862. Left: the
// temporary's slot below the two counts, where this build puts it above
// (declaring the counts first changes nothing; layout only).
TribeSendMessageDialog *openChatDialog(Panel *parent, const std::function<void()> &onClose)
{
    ChatDialogLayout layouts[1] = {ChatDialogLayout()};
    ChatDialogLayout &layout = layouts[0];
    int last = 0;
    int count = 1;
    CommPlayer *commPlayer = g_commPlayers.m_players.m_items.data();
    for (unsigned int i = 1; i < 9; i++, commPlayer++) {
        WorldPlayer *player = commPlayer->getWorldPlayer();
        if (player != NULL && player->isPlaying()) {
            count++;
            last = i;
        }
    }
    layout.m_lastPlayer = last;
    layout.m_playerCount = count;
    layout.m_size.x = 0x253;
    if (count <= 5) {
        layout.m_size.y = 0x224;
        layout.m_infoId = 0xc361;
        {
            // A copy of a named text, freed at once.
            const String &name = String("dlg_cha1");
            layout.m_infoName = name;
        }
        layout.m_left = 8;
        layout.m_top = 0x14;
    } else {
        layout.m_size.y = 0x275;
        layout.m_infoId = 0xc363;
        {
            // A copy of a named text, freed at once.
            const String &name = String("dlg_cha2");
            layout.m_infoName = name;
        }
        layout.m_left = 0x1c;
        layout.m_top = 0xa;
    }
    return new TribeSendMessageDialog(parent, layout, onClose);
}

// 0x685cc0
// The tag's length chosen by each test and added once at the end
// (the executable's shared `add [text], length` tail; 0.990).
void TribeSendMessageDialog::chatLineColors(char **text, unsigned char *color, unsigned char *background)
{
    *color = 0xff;
    *background = 0;
    if (text == NULL)
        return;
    if (**text == '<') {
        size_t length;
        if (strstr(*text, "<BLUE>") != NULL)
            length = strlen("<BLUE>");
        else if (strstr(*text, "<RED>") != NULL)
            length = strlen("<RED>");
        else if (strstr(*text, "<GREEN>") != NULL)
            length = strlen("<GREEN>");
        else if (strstr(*text, "<YELLOW>") != NULL)
            length = strlen("<YELLOW>");
        else if (strstr(*text, "<ORANGE>") != NULL)
            length = strlen("<ORANGE>");
        else if (strstr(*text, "<PURPLE>") != NULL)
            length = strlen("<PURPLE>");
        else if (strstr(*text, "<AQUA>") != NULL)
            length = strlen("<AQUA>");
        else if (strstr(*text, "<GREY>") != NULL)
            length = strlen("<GREY>");
        else if (strstr(*text, "<WHITE>") != NULL)
            length = strlen("<WHITE>");
        else
            return;
        *text += length;
    } else if (**text == '@') {
        if ((*text)[1] == '#' || (*text)[1] == '$')
            *text += 3;
    }
}

// 0x685df0
// Each line's player's colour: the frame 8 on of "colbar.slp" for the
// colours 0 to 7 in the order 0, 1, 2, 6, 3, 7, 4, 5, beside the line.
void TribeSendMessageDialog::draw()
{
    Panel::draw();
    if (m_colorBar.pointer == NULL)
        return;
    BaseWorld *world = g_game->world.get();
    if (m_linesHidden != 0)
        return;
    for (int i = 0; i < 8; i++) {
        if (g_nullCommPlayerIndexIncludingGaia == m_players[i])
            continue;
        RGE_Color_Table *colors =
            world->m_players[g_game->getWorldPlayerIndex(m_players[i]).m_value]->m_displayColor;
        if (colors == NULL)
            continue;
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
        int x = m_rect.x;
        int y = m_linesTop + 3 + m_rect.y + i * 0x1e;
        if (m_colorBar.pointer != NULL && m_renderArea->Lock("TribeSendMessageDialog::draw") != NULL) {
            m_colorBar.pointer->shape_draw(m_renderArea, x + 0x26, y, frame + 8, NULL, &g_shapeDrawOptions);
            m_renderArea->Unlock("TribeSendMessageDialog::draw");
        }
    }
}

// 0x685f70
void TribeSendMessageDialog::showPlayerLines()
{
    int textId;
    if (m_linesHidden == 0) {
        for (int i = 0; i < 8; i++) {
            if (m_names[i] != NULL)
                m_names[i]->set_visible(1);
            if (m_civilizations[i] != NULL)
                m_civilizations[i]->set_visible(1);
            if (m_sendTo[i] != NULL)
                m_sendTo[i]->set_visible(1);
            if (m_mute[i] != NULL)
                m_mute[i]->set_visible(1);
        }
        m_chat->set_fixed_position(ui::Rect(0x26, m_chatTop, 0x1f4, m_chatHeight));
        textId = 0x266f;
    } else {
        for (int i = 0; i < 8; i++) {
            if (m_names[i] != NULL)
                m_names[i]->set_visible(0);
            if (m_civilizations[i] != NULL)
                m_civilizations[i]->set_visible(0);
            if (m_sendTo[i] != NULL)
                m_sendTo[i]->set_visible(0);
            if (m_mute[i] != NULL)
                m_mute[i]->set_visible(0);
        }
        m_chat->set_fixed_position(ui::Rect(0x26, m_linesTop, 0x1f4, m_chatHeight + m_chatTop - m_linesTop));
        textId = 0x2670;
    }
    m_showLinesButton->set_text(0, textId);
}

// 0x6860a0
// Exact: the vector of colours as a temporary whose
// address is passed (TEMPORARY_ADDRESS), zeroed with three stores as in the
// executable, where a named local is zeroed twice.
void TribeSendMessageDialog::addChatLine(int line)
{
    char buffer[0x200];
    char *text = buffer;
    TextPanel *chat = static_cast<TextPanel *>(m_chat);
    int count = (int)chat->m_lines.size();
    int atEnd;
    if (count > 0 && (chat->m_firstLine != -1 ? chat->m_shownLines - 1 + chat->m_firstLine : -1) == count - 1)
        atEnd = 1;
    else
        atEnd = 0;
    if (count >= 100)
        chat->remove_line(0);
    char *lineText = g_chat->GetLine(line);
    if (lineText != NULL) {
        unsigned char color;
        unsigned char background;
        CopyText(buffer, 0x200, lineText);
        chatLineColors(&text, &color, &background);
    } else {
        buffer[0] = '\0';
    }
    static_cast<TextPanel *>(m_chat)->wrap_text(text, TEMPORARY_ADDRESS(std::vector<TextFontChange>()), 0);
    if (atEnd)
        static_cast<TextPanel *>(m_chat)->scroll(7, 0, true);
}

// 0x686210
// Each taunt's line: its number (the file's name read as a number) and its
// text, "%3d: %S" (the string 0x1bc5 on for the numbers to 38, 0x1edc on
// for 39 to 41, 0x1bec for 42, else the file's name past its first three
// characters, one more character dropped).
void TribeSendMessageDialog::fillTextList()
{
    m_textList->remove_all_lines();
    std::vector<TFileInfo> files;
    g_fileSystem->FindAllMatchingFiles("*.mp3", (StoragePoint)0x20, &files, (FindFlags)0x41);
    for (unsigned int i = 0; i < files.size(); i++) {
        String name = GetBaseName(files[i].name);
        int id = name.ToInt(0);
        bool special = g_game->getGameOptions().pointer->mGameMode == 5 &&
                       ((id >= 0x1f && id <= 0x26) || (id >= 3 && id <= 6) || id == 0x2a);
        if (special)
            continue;
        char text[0x100];
        if (id <= 0x26) {
            get_string(id + 0x1bc5, text, 0x100);
        } else if (id <= 0x29) {
            get_string(id + 0x1edc, text, 0x100);
        } else if (id == 0x2a) {
            get_string(0x1bec, text, 0x100);
        } else {
            CopyText(text, &name[3], name.Length() - 3);
            text[name.Length() - 2] = '\0';
        }
        String line("%3d: %S", id, text);
        if (m_textListButtons[0]->m_state == 1)
            m_textList->add_line(line.cString(), id, std::vector<TextFontChange>());
        else if ((id >= 0x1f && id <= 0x26) || (id >= 3 && id <= 6) || id == 0x2a)
            m_textList->add_line(line.cString(), id, std::vector<TextFontChange>());
    }
}

// 0x6866b0
// BaseWorld::getViewPlayer (baseworld.h), the copy the compiler kept out of
// line here; two calls in this file and two in the world's
// code reach it.
KEPT_OUT_OF_LINE(BaseWorld::getViewPlayer);

// 0x6866d0
int TribeSendMessageDialog::handle_mouse_down(unsigned char button, int x, int y, int control, int shift)
{
    if (!is_inside(x, y, true)) {
        action(m_input, 1, 0, 0);
        return 1;
    }
    return StyledPanel::handle_mouse_down(button, x, y, control, shift);
}

// 0x686730
int TribeSendQuickMessageDialog::handle_mouse_down(unsigned char button, int x, int y, int control, int shift)
{
    if (!is_inside(x, y, true)) {
        action(m_input, 1, 0, 0);
        return 1;
    }
    return StyledPanel::handle_mouse_down(button, x, y, control, shift);
}

// The chat's first destinations, put back when it goes.
class SavedChatDestinations {
public:
    SavedChatDestinations(TChat *chat) : m_chat(chat), m_destinations(chat->m_chatGroup) {}
    ~SavedChatDestinations() { m_chat->m_chatGroup = m_destinations; }

    TChat *m_chat;
    ChatDestinationMap m_destinations;
};

// Whether a world player's index is one of the world's players but Gaia.
static inline bool isWorldPlayer(WorldPlayerIndexIncludingGaia player)
{
    return player.m_value != 0 && !(player == g_nullWorldPlayerIndex) && player.m_value < 9;
}

// 0x686790
// Same 0.81 (0.80 for the quick dialog's): the calls, the tests and the
// stores are the executable's. It passes the player to setDestination as
// a 4-byte structure (pushed by a store, as a CommPlayerIndexIncludingGaia
// would be; tchat.h takes an int), keeps the game in a slot where this
// build keeps a register, and sends the text at the end of each branch
// where this build merges the four sends.
void TribeSendMessageDialog::sendText(const char *text)
{
    if (text == NULL)
        return;
    BaseGame *game = g_game;
    if (text[0] == ';') {
        SavedChatDestinations saved(g_chat);
        for (unsigned int i = 0; i < 8; i++) {
            WorldPlayerIndexIncludingGaia player = game->getWorldPlayerIndex(CommPlayerIndexIncludingGaia(i));
            if (isWorldPlayer(player))
                g_chat->setDestination(CommPlayerIndexIncludingGaia(i), static_cast<World *>(game->world.get())->areAllies(
                                              WorldPlayerIndexIncludingGaia(game->getViewedPlayer()->m_index), player));
        }
        g_commHandler->sendChatFromLocal(text);
    } else if (text[0] == '#') {
        SavedChatDestinations saved(g_chat);
        for (unsigned int i = 0; i < 9; i++) {
            WorldPlayerIndexIncludingGaia player = game->getWorldPlayerIndex(CommPlayerIndexIncludingGaia(i));
            if (isWorldPlayer(player))
                g_chat->setDestination(CommPlayerIndexIncludingGaia(i), !static_cast<World *>(game->world.get())->areAllies(
                                              WorldPlayerIndexIncludingGaia(game->getViewedPlayer()->m_index), player));
        }
        g_commHandler->sendChatFromLocal(text);
    } else if (text[0] == '*') {
        SavedChatDestinations saved(g_chat);
        for (unsigned int i = 0; i < 9; i++) {
            WorldPlayerIndexIncludingGaia player = game->getWorldPlayerIndex(CommPlayerIndexIncludingGaia(i));
            if (isWorldPlayer(player))
                g_chat->setDestination(CommPlayerIndexIncludingGaia(i), true);
        }
        g_commHandler->sendChatFromLocal(text);
    } else {
        g_commHandler->sendChatFromLocal(text);
    }
}

// 0x686a40
// Same 0.80: as the chat dialog's.
void TribeSendQuickMessageDialog::sendText(const char *text)
{
    if (text == NULL)
        return;
    BaseGame *game = g_game;
    if (text[0] == ';') {
        SavedChatDestinations saved(g_chat);
        for (unsigned int i = 0; i < 9; i++) {
            WorldPlayerIndexIncludingGaia player = game->getWorldPlayerIndex(CommPlayerIndexIncludingGaia(i));
            if (isWorldPlayer(player))
                g_chat->setDestination(CommPlayerIndexIncludingGaia(i), static_cast<World *>(game->world.get())->areAllies(
                                              WorldPlayerIndexIncludingGaia(game->getViewedPlayer()->m_index), player));
        }
        g_commHandler->sendChatFromLocal(text);
    } else if (text[0] == '#') {
        SavedChatDestinations saved(g_chat);
        for (unsigned int i = 0; i < 9; i++) {
            WorldPlayerIndexIncludingGaia player = game->getWorldPlayerIndex(CommPlayerIndexIncludingGaia(i));
            if (isWorldPlayer(player))
                g_chat->setDestination(CommPlayerIndexIncludingGaia(i), !static_cast<World *>(game->world.get())->areAllies(
                                              WorldPlayerIndexIncludingGaia(game->getViewedPlayer()->m_index), player));
        }
        g_commHandler->sendChatFromLocal(text);
    } else if (text[0] == '*') {
        SavedChatDestinations saved(g_chat);
        for (unsigned int i = 0; i < 9; i++) {
            WorldPlayerIndexIncludingGaia player = game->getWorldPlayerIndex(CommPlayerIndexIncludingGaia(i));
            if (isWorldPlayer(player))
                g_chat->setDestination(CommPlayerIndexIncludingGaia(i), true);
        }
        g_commHandler->sendChatFromLocal(text);
    } else {
        g_commHandler->sendChatFromLocal(text);
    }
}
