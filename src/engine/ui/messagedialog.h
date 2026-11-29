// messagedialog.h: a message box of the interface (MessageDialog, by RTTI): a
// dialog with a text and up to three buttons (OK; Yes and No; OK and Cancel;
// ...), which it deletes itself after one is pressed, and which holds a
// multiplayer game paused while it is shown.
//
// Original path: not known; engine/ui/messagedialog.h is provisional, after
// the class. The member names are ours.

#pragma once

#include <stddef.h>

#include <array>
#include <functional>

#include "engine/ui/dialogpanel.h"
#include "pauserequest.h"

class ButtonPanel;
class Panel;
class StyledPanel;
class TextPanel;

// 0x368 bytes.
class MessageDialog : public DialogPanel {
public:
    // A dialog of the name (the text StyledPanel::popupOKDialog shows) over a
    // parent, 512 by 150 at first.
    MessageDialog(const char *name, Panel *parent);                         // 0x8175b0
    // The destructor is the compiler's: the deleting one, 0x817700.

    // A press of one of its buttons calls the function given for it (after
    // the dialog is deleted) or tells the parent which button it was (and
    // deletes the dialog when it is to); anything else goes on as for a
    // styled panel.
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x8177c0

    // Sets the dialog up from its interface file, with the text and the
    // buttons of a kind: 0 OK, 1 Yes and No, 2 OK and Cancel, 3 two others,
    // 4 three, 5 none; false for another kind. The last two arguments are
    // not read.
    virtual int setup(const char *infoName, int infoId, unsigned char kind, const char *text, int unk5,
                      bool unk6);                                           // slot 60, 0x8178f0

    unsigned char m_kind;                               // +0x248
    TextPanel *m_text;                                  // +0x24c
    ButtonPanel *m_buttons[3];                          // +0x250
    int unk_0x25c;                                      // +0x25c, not set
    std::array<std::function<void()>, 3> unk_0x260;    // +0x260
    bool m_deleteOnClose;                               // +0x2d8, after a button the parent was told of
    PauseRequest m_pause;                                // +0x2dc
    std::array<std::function<void()>, 3> m_closed;      // +0x2f0, called when a button closes the dialog
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(MessageDialog, m_kind) == 0x248, "");
static_assert(offsetof(MessageDialog, m_buttons) == 0x250, "");
static_assert(offsetof(MessageDialog, unk_0x260) == 0x260, "");
static_assert(offsetof(MessageDialog, m_deleteOnClose) == 0x2d8, "");
static_assert(offsetof(MessageDialog, m_pause) == 0x2dc, "");
static_assert(offsetof(MessageDialog, m_closed) == 0x2f0, "");
static_assert(sizeof(MessageDialog) == 0x368, "");
#endif
