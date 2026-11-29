// tribesendmessagedialog.h: the chat dialogs over the game's screen
// (TribeSendMessageDialog, "Send Message Dialog", and
// TribeSendQuickMessageDialog, "Send Quick Message Dialog", by RTTI): the
// text to send and to whom.
//
// Original path: not known; game/ui/tribesendmessagedialog.cpp is
// provisional, after the class. Its code lies from 0x683910 to 0x686cf0
// (ToolBoxPanel's follows). The functions in front of it, 0x683130 to
// 0x6838f0, are the scenario editor's (its map drop-down's
// ScenarioEditorMapDropDownInfo) and CopyText<101>'s instance, which this
// file calls too. Reconstructed: tribesendmessagedialog.cpp says what the
// compiler writes.

#pragma once

#include <stddef.h>

#include <functional>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/render/shape.h"
#include "engine/strings/strings.h"
#include "engine/ui/dialogpanel.h"
#include "pauserequest.h"

class ButtonPanel;
class ListPanel;
class Panel;
class ScrollBarPanel;
class StyledPanel;

// How the chat dialog is laid out (0x28 bytes): by the number of players
// playing, the small one (dlg_cha1, up to five) or the large one
// (dlg_cha2).
struct ChatDialogLayout {
    unsigned int m_lastPlayer;  // +0x0, the last player playing, 1 to 8 (0 for none)
    unsigned int m_playerCount; // +0x4, one more than the players playing
    ui::Position m_size = ui::Position(0, 0); // +0x8, 0x253 wide
    int m_top;                  // +0x10, of the first line of the dialog
    int m_left;                 // +0x14, of its first column
    int m_infoId;               // +0x18, of its interface file
    String m_infoName;          // +0x1c, its interface file
};

// The chat dialog (0x390 bytes; /sdl zeroes it before its constructor
// runs): a line for each player playing (a box to send to, the name, the
// civilization, a box to mute), the four choices of whom to send to (all,
// the allies, the enemies, those chosen), the chat so far, the text to
// send, and a list of texts (the two buttons under the field choose which).
class TribeSendMessageDialog : public DialogPanel {
public:
    // Shows itself over a panel, laid out as `layout` says, with what to do
    // when it closes (its cancel button, or Escape in the field).
    TribeSendMessageDialog(Panel *parent, const ChatDialogLayout &layout,
                           const std::function<void()> &onClose);       // 0x683910
    // Keeps whether the players' lines were hidden for the next one
    // (0x685290 deleting).
    ~TribeSendMessageDialog() override;                                 // 0x685160

    // The colour of each player's line (the "colbar.slp" frames 8 on), over
    // the panel.
    void draw() override;                                               // slot 15, 0x685df0
    // A press outside the dialog: as Enter in the field (the field's
    // action 1). Inside, the panel's.
    int handle_mouse_down(unsigned char button, int x, int y, int control, int shift) override; // slot 27, 0x6866d0
    // The buttons, the boxes, the field and the list.
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x6852f0

    // The players' boxes taken into the chat's destinations (send to) and
    // its other destinations (muted).
    void saveDestinations();                                            // 0x685a40
    // The chat's destinations taken into the comm handler's chat groups.
    void updateChatGroups();                                            // 0x685ac0
    // The tags a chat line starts with skipped: a colour's ("<BLUE>"), or
    // "@#" or "@$" and a player's number. The colour is 0xff on 0, whatever
    // the line.
    void chatLineColors(char **text, unsigned char *color, unsigned char *background); // 0x685cc0
    // Shows the players' lines and the chat under them, or hides the lines
    // and lets the chat take their place; the button says which.
    void showPlayerLines();                                             // 0x685f70
    // Told of a new line of the chat (by its number; Game's listener of the
    // chat): it is added to the chat shown, which scrolls to it when its
    // last line was shown; the first goes past 100 lines.
    void addChatLine(int line);                                         // 0x6860a0
    // The list of texts filled with the taunts (the "*.mp3" files of the
    // storage point 0x20, by their numbers): with the first button all but,
    // in the game mode 5, the numbers 3 to 6, 31 to 38 and 42; with the
    // second only those.
    void fillTextList();                                                // 0x686210
    // A text sent to the chat (the comm handler's 0x588390): one that
    // starts with ';' to the viewed player's allies, '#' to its enemies,
    // '*' to everyone, the chat's destinations put back after. The allies'
    // loop stops before the player 8 (the quick dialog's does not). It does
    // not use the dialog.
    void sendText(const char *text);                                    // 0x686790

    Panel *m_title;                         // +0x248, the text 0x2668
    Panel *m_names[8];                      // +0x24c, the players' names, by line
    Panel *m_civilizations[8];              // +0x26c
    ButtonPanel *m_sendTo[8];               // +0x28c, null for this computer's player
    ButtonPanel *m_mute[8];                 // +0x2ac
    // +0x2cc: all, the allies, the enemies, the players chosen (radio
    // buttons).
    ButtonPanel *m_sendToButtons[4];
    ScrollBarPanel *m_chatScrollBar;        // +0x2dc
    ButtonPanel *m_showLinesButton;         // +0x2e0, shows or hides the players' lines
    int m_linesHidden;                      // +0x2e4, kept in g_sendMessageLinesHidden
    int unk_0x2e8;                          // +0x2e8
    Panel *m_input;                         // +0x2ec, an EditPanel: the text to send
    Panel *m_inputTitle;                    // +0x2f0, the text 0x2668
    Panel *m_chat;                          // +0x2f4, a TextPanel: the chat so far
    ButtonPanel *m_okButton;                // +0x2f8, sends the text and closes (Escape)
    ButtonPanel *m_cancelButton;            // +0x2fc
    ButtonPanel *m_helpButton;              // +0x300, never made
    int unk_0x304;                          // +0x304
    ListPanel *m_textList;                  // +0x308
    ScrollBarPanel *m_textListScrollBar;    // +0x30c
    ButtonPanel *m_textListButtons[2];      // +0x310, which texts the list shows (radio buttons)
    ref_ptr<TShape> m_colorBar;             // +0x318, "colbar.slp"
    ref_ptr<TShape> m_muteShape;            // +0x31c, "btn_mute.slp"
    CommPlayerIndexIncludingGaia m_players[8];  // +0x320, the player of each line
    int m_linesTop;                         // +0x340
    int m_chatTop;                          // +0x344
    int m_chatHeight;                       // +0x348
    int unk_0x34c;                          // +0x34c
    std::function<void()> m_onClose;        // +0x350
    PauseRequest m_pause;                    // +0x378, holds a multiplayer game
    int unk_0x38c;                          // +0x38c
};

// The quick chat dialog (0x268 bytes; /sdl zeroes it before its
// constructor runs): only a field; the game screen's command 0x14 opens it.
class TribeSendQuickMessageDialog : public DialogPanel {
public:
    // Over a panel, in its interface file; `toAll` chooses the title
    // (0x266d, else 0x2668) and what Enter does with the text.
    TribeSendQuickMessageDialog(StyledPanel *parent, int toAll);       // 0x684fd0
    ~TribeSendQuickMessageDialog() override;                            // 0x685230 (0x6852c0 deleting)

    // As the chat dialog's.
    int handle_mouse_down(unsigned char button, int x, int y, int control, int shift) override; // slot 27, 0x686730
    // Enter sends the text, Escape does not; either closes the dialog.
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x685890

    // As the chat dialog's sendText, its allies' loop to the player 8.
    void sendText(const char *text);                                    // 0x686a40

    Panel *m_input;                         // +0x248, an EditPanel
    Panel *m_title;                         // +0x24c
    int m_toAll;                            // +0x250
    PauseRequest m_pause;                    // +0x254, holds a multiplayer game
};

// Opens the chat dialog over a panel, laid out for the players playing, with
// what to do when it closes (0x685ae0).
TribeSendMessageDialog *openChatDialog(Panel *parent, const std::function<void()> &onClose);

// What the dialogs keep of themselves when they close: whether the players'
// lines were hidden (0xaf3a98; a game's screen clears it when it is made),
// and the input method's state of each one's field (0xaf3a99, 0xaf3a9a).
extern unsigned char g_sendMessageLinesHidden;
extern bool g_sendMessageImeOpen;
extern bool g_sendQuickMessageImeOpen;

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ChatDialogLayout, m_size) == 0x8, "");
static_assert(offsetof(ChatDialogLayout, m_infoName) == 0x1c, "");
static_assert(sizeof(ChatDialogLayout) == 0x28, "");
static_assert(offsetof(TribeSendMessageDialog, m_title) == 0x248, "");
static_assert(offsetof(TribeSendMessageDialog, m_sendToButtons) == 0x2cc, "");
static_assert(offsetof(TribeSendMessageDialog, m_linesHidden) == 0x2e4, "");
static_assert(offsetof(TribeSendMessageDialog, m_textList) == 0x308, "");
static_assert(offsetof(TribeSendMessageDialog, m_players) == 0x320, "");
static_assert(offsetof(TribeSendMessageDialog, m_onClose) == 0x350, "");
static_assert(offsetof(TribeSendMessageDialog, m_pause) == 0x378, "");
static_assert(sizeof(TribeSendMessageDialog) == 0x390, "");
static_assert(offsetof(TribeSendQuickMessageDialog, m_toAll) == 0x250, "");
static_assert(offsetof(TribeSendQuickMessageDialog, m_pause) == 0x254, "");
static_assert(sizeof(TribeSendQuickMessageDialog) == 0x268, "");
#endif
