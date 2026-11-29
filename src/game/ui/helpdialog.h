// helpdialog.h: the context help's dialog (THelpDialog, by RTTI): the help
// of a panel, shown in help mode (StyledPanel::show_help), in a text over the
// screen next to the place pressed, with an OK button and, outside a
// multiplayer game, a button to the help file's topic of the help.
//
// Original path: not known; game/ui/helpdialog.cpp is provisional, after the
// class. The member names are ours.

#pragma once

#include <stddef.h>

#include "engine/ui/dialogpanel.h"

class ButtonPanel;
class Panel;
class StyledPanel;
class TextPanel;

// 0x35c bytes; /sdl zeroes it before its constructor runs.
class THelpDialog : public DialogPanel {
public:
    // A dialog of a parent's skin showing `text`, the help of the panel
    // `name` of the help's number `id`, placed by the point pressed.
    THelpDialog(StyledPanel *parent, const char *name, const char *text, int id, int x, int y); // 0x6ad4e0
    ~THelpDialog() override;                                                    // 0x6ad570 (0x6ad610 deleting)

    // A press outside the dialog closes it as OK does.
    int handle_mouse_down(unsigned char button, int x, int y, int control, int shift) override; // slot 27, 0x6ad700
    // OK closes it and brings the panel of its name back; the help button
    // does too and opens the help file at the help's topic.
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x6ad640

    // The constructor's work: the skin, the text, the size and place, and
    // the buttons.
    void setup_help(StyledPanel *parent, const char *name, const char *text, int id, int x, int y); // 0x6ad760

    int m_helpId;                   // +0x248, the help's number (its topic's text)
    char m_name[0x100];             // +0x24c, the panel's name
    Panel *unk_0x34c;               // +0x34c, not set
    TextPanel *m_text;              // +0x350
    ButtonPanel *m_okButton;        // +0x354
    ButtonPanel *m_helpButton;      // +0x358, none in a multiplayer game
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(THelpDialog, m_helpId) == 0x248, "");
static_assert(offsetof(THelpDialog, m_name) == 0x24c, "");
static_assert(offsetof(THelpDialog, m_text) == 0x350, "");
static_assert(offsetof(THelpDialog, m_helpButton) == 0x358, "");
static_assert(sizeof(THelpDialog) == 0x35c, "");
#endif
