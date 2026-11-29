// playerprofilenamedialog.h: the dialog for a player's name
// (PlayerProfileNameDialog, by RTTI; "PlayerName Dialog"): a new name, the
// name in use changed, or the name in use deleted. The main menu's options
// open it.
//
// Original path: not known; game/ui/playerprofilenamedialog.cpp is
// provisional, after the class. The names are ours.

#pragma once

#include <stddef.h>

#include <functional>

#include "engine/core/handleobject.h"
#include "engine/ui/dialogpanel.h"

class ButtonPanel;
class EditPanel;
class Panel;
class StyledPanel;
class TextPanel;

// 0x2c0 bytes; /sdl zeroes it before its constructor runs.
class PlayerProfileNameDialog : public DialogPanel {
public:
    // What the dialog does with the name.
    enum Mode { MODE_DELETE = 0, MODE_NEW = 1, MODE_CHANGE = 2 };

    // Shows itself over a panel, with a title; `done` runs once it has done
    // what it is for, and not when it is cancelled.
    PlayerProfileNameDialog(StyledPanel *parent, int mode, const char *title, std::function<void()> done); // 0x6f8e40
    // The compiler's (0x6f97b0, the deleting one).
    ~PlayerProfileNameDialog() override;                                        // 0x6f9670

    // OK when deleting: the name in use goes.
    void deleteProfile();                                                       // 0x6f98f0
    // OK or Enter with a name: an empty name keeps the dialog, a name that is
    // already there closes it, another is added or becomes the name in use,
    // and the names are written.
    void confirm();                                                             // 0x6f99f0

    int m_mode;                     // +0x248, a Mode
    Handle<TextPanel> m_title;      // +0x24c
    Handle<TextPanel> m_nameLabel;  // +0x258
    Handle<TextPanel> m_question;   // +0x264
    Handle<ButtonPanel> m_ok;       // +0x270
    Handle<ButtonPanel> m_cancel;   // +0x27c, Escape
    Handle<EditPanel> m_nameEdit;   // +0x288
    std::function<void()> m_done;   // +0x298
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(PlayerProfileNameDialog, m_mode) == 0x248, "");
static_assert(offsetof(PlayerProfileNameDialog, m_nameEdit) == 0x288, "");
static_assert(offsetof(PlayerProfileNameDialog, m_done) == 0x298, "");
static_assert(sizeof(PlayerProfileNameDialog) == 0x2c0, "");
#endif
