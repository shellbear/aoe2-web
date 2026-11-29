// helpdialog.cpp: the context help's dialog (helpdialog.h).
//
// Original path: not known (provisional, after the class). The unit runs
// from 0x6ad4e0 to 0x6adb60, behind the in-game options dialog's
// (configdialog.cpp) and in front of the list dialog's (listdialog.cpp): the
// constructor, the destructor, the deleting destructor (0x6ad610, the
// compiler's), the action, the press and the setting up.

#include "game/ui/helpdialog.h"

#include <stdlib.h>

#include <windows.h>

#include "engine/reflect/pending.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/dialogpanel.h"
#include "engine/ui/font.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/panelsystem.h"
#include "engine/ui/screenstack.h"
#include "engine/ui/styledpanel.h"
#include "engine/ui/textpanel.h"
#include "game/game.h"
#include "game/settings/gameoptions.h"
#include "ucs2utf8.h"

// 0x6ad4e0
THelpDialog::THelpDialog(StyledPanel *parent, const char *name, const char *text, int id, int x, int y)
    : DialogPanel("Help Dialog", parent, ui::Position(0x154, 0x190))
{
    setup_help(parent, name, text, id, x, y);
}

// 0x6ad570, 0x6ad610 (deleting)
THelpDialog::~THelpDialog()
{
    delete m_okButton;
    delete m_helpButton;
    delete m_text;
    delete unk_0x34c;
}

// 0x6ad640
int THelpDialog::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    int id = m_helpId;
    const char *name = m_name;
    if (action == 1) {
        if (from == m_okButton) {
            g_screenStack->push(name);
            g_panelSystem->deletePanel("Help Dialog");
            return 1;
        }
        if (from == m_helpButton) {
            g_screenStack->push(name);
            g_panelSystem->deletePanel("Help Dialog");
            HWND window = g_game->prog_window;
            WinHelpA(window, "empires.hlp", HELP_KEY, (ULONG_PTR)get_text(id));
            return 1;
        }
    }
    return StyledPanel::action(from, action, value1, value2);
}

// 0x6ad700
int THelpDialog::handle_mouse_down(unsigned char button, int x, int y, int control, int shift)
{
    if (!is_inside(x, y, true)) {
        this->action(m_okButton, 1, 0, 0);
        return 1;
    }
    return StyledPanel::handle_mouse_down(button, x, y, control, shift);
}

// 0x6ad760
// The dialog is 340 wide and as high as its text and the buttons: right of
// the point pressed when it fits in the parent, else left of it, else
// centred; below the point when it fits, else above it, else centred.
// 0.87, layout only: the calls, their arguments, the tests and the stores
// are the executable's in order; this build keeps the test of the game's
// kind in a byte of the frame (one slot more) where the executable keeps it
// in a register, and computes two of the distances in another order.
// The options' test goes into a named int before the id's (the
// counted temporary released before the branch).
// Tests in the executable's sense (ifflip/ifflip2): 0.898.
// The executable tests the id too while the options' counted
// copy lives (a flag word on it, cleared before its release); the whole
// `&&` in the named int, a bool or the if gives 0.884-0.890: kept.
void THelpDialog::setup_help(StyledPanel *parent, const char *name, const char *text, int id, int x, int y)
{
    m_okButton = NULL;
    m_helpButton = NULL;
    unk_0x34c = NULL;
    m_text = NULL;
    CopyText(m_name, name);
    m_helpId = id;
    ui::Font *font = g_fontManager->GetFont(11);
    if (setup(parent->get_popup_info_name(), parent->get_popup_info_id()) == 0)
        return;
    create_text(this, reinterpret_cast<Panel **>(&m_text), text, 10, 10, 320, 390, 11, false, false, true);
    int lines = m_text->get_last_shown_line() + 3;
    int textHeight = lines * font->m_height;
    int height = textHeight + 55;

    int dialogX;
    if (parent->m_rect.x + parent->m_rect.width < x + 355) {
        if (parent->m_rect.x + 10 <= x - 345)
            dialogX = abs(x - parent->m_rect.x - 345);
        else
            dialogX = parent->m_rect.width / 2 - 170;
    } else {
        dialogX = abs(parent->m_rect.x - x - 5);
    }
    if (dialogX < 0)
        dialogX = 0;

    int dialogY;
    if (parent->m_rect.y <= y - height - 10)
        dialogY = abs(y - parent->m_rect.y - height - 10);
    else if (height + 10 + y <= parent->m_rect.y + parent->m_rect.height)
        dialogY = abs(y - parent->m_rect.y + 10);
    else
        dialogY = parent->m_rect.height / 2 - height / 2;
    if (dialogY < 0)
        dialogY = 0;

    set_fixed_position(ui::Rect(dialogX, dialogY, 0x154, height));
    set_design_size(ui::Position(0x154, height));
    m_text->set_fixed_position(ui::Rect(10, 10, 320, textHeight));

    int single = g_game->getGameOptions().pointer->mMultiPlayerKind == 0;
    if (single && id >= 0) {
        const char *topic = get_text(id);
        if (topic != NULL && *topic != '\0')
            m_helpButton = create_button(this, 0x243d, 0, 25, lines * font->m_height + 20, 120, 25, 11, 0, 0,
                                         std::function<void()>());
    }
    ButtonPanel *ok;
    if (m_helpButton == NULL)
        ok = create_button(this, 0xfa1, 0, 110, lines * font->m_height + 20, 120, 25, 11, 0, 0,
                           std::function<void()>());
    else
        ok = create_button(this, 0xfa1, 0, 195, lines * font->m_height + 20, 120, 25, 11, 0, 0,
                           std::function<void()>());
    m_okButton = ok;
    ok->m_hotKey = VK_ESCAPE;
    ok->m_hotKeyShift = 0;
    ok->m_hotKeyControl = 0;
    ok->m_hotKeyAlt = 0;
    set_focus_child(m_okButton);
    Panel *order[2];
    order[0] = m_okButton;
    if (m_helpButton != NULL)
        order[1] = m_helpButton;
    set_tab_order(order, m_helpButton != NULL ? 2 : 1);
}
