// hotkeyscreen.cpp: the hotkeys' screen (hotkeyscreen.h).
//
// Original path: not known (provisional, after the class). The unit lies between
// the history screen's and the next file's, in the order: the constructor, the
// destructor and the deleting one (the compiler's), the action, the key given,
// then the slots.

#define _CRT_SECURE_NO_WARNINGS

#include "game/ui/hotkeyscreen.h"

#include <string.h>

#include <string>

#include <windows.h>

#include "Decomp/Placeholders.h"
#include "engine/core/strformat.h"
#include "engine/core/timesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/localization/localizationmanager.h"
#include "engine/render/drawarea.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/font.h"
#include "engine/ui/listpanel.h"
#include "engine/ui/panelsystem.h"
#include "engine/ui/scrollbarpanel.h"
#include "engine/ui/textpanel.h"
#include "engine/ui/uicolor.h"
#include "ucs2utf8.h"
#include "game/game.h"
#include "game/settings/hotkeyhandler.h"
#include "game/settings/playerprofile.h"
#include "game/settings/playerprofilemanager.h"
#include "game/sound/gamesoundeffectsmanager.h"
#include "game/ui/gamescreen.h"
#include "keyname.h"

// The text of a game text's number, "" when there is none.
static inline const char *localizedText(int id)
{
    _itoa_s(id, DAT_00ada368, 100, 10);
    const char *text = g_localization->GetString(DAT_00ada368);
    return text != NULL ? text : "";
}

// A result let go without a look (its flag set in place).
static inline void ignoreResult(const Result &result)
{
    result.inspected = true;
}

// A rollover help: the text and its number copied through a temporary, as the
// executable has them at each use.
struct RolloverHelp {
    RolloverHelp(const String &text, int id) : text(text), id(id) {}
    void applyTo(Panel *panel)
    {
        panel->m_rolloverHelp.text = text;
        panel->m_rolloverHelp.id = id;
    }
    String text;
    int id;
};

// 0x6adfb0, a helper of the executable folded with another file's: a
// member (`this` in ecx, unread), as its callers pass it.
void HotkeyScreen::deletePanel(TextPanel **panel)
{
    if (panel != NULL && *panel != NULL) {
        delete *panel;
        *panel = NULL;
    }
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

// 0x6cd950
// A panel that cannot be made leaves the constructor there.
// 0.83: the same calls, arguments and stores in order; frame slots and the
// order of the buttons' four hot-key stores are what is left.
HotkeyScreen::HotkeyScreen(int unused) : ScreenPanel("Options")
{
    m_buttons[0] = NULL;
    m_buttons[1] = NULL;
    m_buttons[2] = NULL;
    m_buttons[3] = NULL;
    unk_0x2a4 = NULL;
    m_commands = NULL;
    m_commandsScrollBar = NULL;
    m_handler = g_game->m_hotKeyHandler;
    m_assigning = false;
    m_title = NULL;
    unk_0x288 = NULL;
    m_groupsTitle = NULL;
    m_groups = NULL;
    m_groupsScrollBar = NULL;
    m_commandsTitle = NULL;
    m_help = NULL;
    unk_0x28c = 0;
    m_conflict = NULL;
    m_group = 0;
    m_caretOn = 0;
    m_caretTime = 0;
    m_caretBlink = GetCaretBlinkTime();
    setup("scr2p", 0xc3a4, 0);
    set_design_size(ui::Position(800, 600));
    set_margins(true, 0xd2, 0x19, 0xd2, 0x19);
    move_to_top();
    m_labelStyle = ui::TextStyle(ui::Color(), ui::Color(), ui::TextStyle::Normal);
    if (!create_text(this, reinterpret_cast<Panel **>(&m_title), 0x2454, 0x2d, 0xf, 0x2c6, 0x1e, 1, true, false, false))
        return;
    for (int i = 0; i < 4; i++)
        m_buttons[i] = create_button(this, "", NULL, 10, 100 + i * 0x2d, 200, 0x28, 0, 0, i);
    create_text(this, reinterpret_cast<Panel **>(&m_help), "", 0x188, 0x203, 0x189, 0x5e, 0xb, false, false, true);
    set_help_text(m_help, true);
    m_help->set_colors(m_textColor, m_textBackgroundColor);
    m_help->m_styles[0].m_style = ui::TextStyle::DropShadow;
    m_buttons[2]->set_text(0, 0x2457);
    m_buttons[2]->set_design_position(0x13e, 0x194, 0x1c4, 0x25);
    m_buttons[0]->set_text(0, 0x4d03);
    m_buttons[0]->set_design_position(0x13e, 0x1ba, 0x1c4, 0x25);
    m_buttons[3]->set_text(0, 0x4d04);
    m_buttons[3]->set_design_position(0x19, 0x170, 0x104, 0x25);
    m_buttons[1]->set_text(0, localizedText(0xfa1));
    m_buttons[1]->set_design_position(0x7f, 0x21e, 0xbf, 0x25);
    setHotKey(m_buttons[1], 0x1b);
    if (!create_text(this, reinterpret_cast<Panel **>(&m_groupsTitle), 0x2455, 0x19, 0x48, 0xcd, 0x17, 0, false, false,
                     false))
        return;
    m_groups = create_list(this, 0x19, 0x5f, 0x104, 0x109, 10);
    m_groupsScrollBar = create_auto_scrollbar(m_groups);
    if (!create_text(this, reinterpret_cast<Panel **>(&m_conflict), 0x4d15, 0x96, 0x2d, 500, 0x20, 0, true, false, false))
        return;
    m_conflict->set_visible(0);
    m_conflict->set_colors(ui::Color(0xff0000, false), ui::Color(0, false));
    if (!create_text(this, reinterpret_cast<Panel **>(&m_commandsTitle), 0x2454, 0x13e, 0x48, 200, 0x17, 0, false, false,
                     false))
        return;
    m_commands = create_list(this, 0x13e, 0x5f, 0x1c4, 0x131, 10);
    m_commandsScrollBar = create_auto_scrollbar(m_commands);
    m_commands->set_column(0, 300, "");
    m_commands->unk_0x194 = 0;
    m_commands->set_column_alignment(2, 1);
    RolloverHelp(String(localizedText(0x79e0)), 0x23).applyTo(m_buttons[0]);
    RolloverHelp(String(localizedText(0x79e1)), 0x23).applyTo(m_buttons[2]);
    RolloverHelp(String(localizedText(0x79e3)), 0x23).applyTo(m_buttons[3]);
    RolloverHelp(String(localizedText(0x79e4)), 0x23).applyTo(m_buttons[1]);
    RolloverHelp(String(localizedText(0x79e5)), 0x23).applyTo(m_groups);
    RolloverHelp(String(localizedText(0x79e6)), 0x23).applyTo(m_commands);
    loadKeys();
    Panel *tabOrder[6] = {m_groups, m_commands, m_buttons[2], m_buttons[0], m_buttons[3], m_buttons[1]};
    set_tab_order(tabOrder, 6);
    set_focus_child(m_groups);
    m_groups->set_selection(m_group);
    m_commands->set_selection(0);
}

// 0x6ce330, 0x6ce480 (deleting)
// The commands' list is deleted and its pointer kept.
HotkeyScreen::~HotkeyScreen()
{
    saveKeys();
    GameScreen *screen = static_cast<GameScreen *>(g_panelSystem->findPanel("Game Screen"));
    if (screen != NULL)
        screen->refreshHotKeys();
    deletePanel(&m_title);
    deletePanel(&unk_0x288);
    for (int i = 0; i < 4; i++)
        deletePanel(reinterpret_cast<TextPanel **>(&m_buttons[i]));
    deletePanel(&unk_0x2a4);
    if (m_commands != NULL)
        delete m_commands;
    if (m_groupsTitle != NULL) {
        delete m_groupsTitle;
        m_groupsTitle = NULL;
    }
    if (m_groups != NULL) {
        delete m_groups;
        m_groups = NULL;
    }
    if (m_groupsScrollBar != NULL)
        m_groupsScrollBar = NULL;
    if (m_commandsTitle != NULL) {
        delete m_commandsTitle;
        m_commandsTitle = NULL;
    }
    if (m_help != NULL) {
        delete m_help;
        m_help = NULL;
    }
}

// 0x6ce4b0
int HotkeyScreen::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    if (m_conflict != NULL)
        m_conflict->set_visible(0);
    if (action == 3) {
        if (from == m_commands) {
            m_assigning = true;
            return StyledPanel::action(from, action, value1, value2);
        }
    } else if (action == 2 && from == m_groups) {
        m_group = m_groups->m_selectedLine;
        showGroup(m_group);
        return StyledPanel::action(from, action, value1, value2);
    }
    const char *name = from->m_name.cString();
    if (name != NULL && strcmp(name, "YesNoDialog") == 0) {
        if (action == 0) {
            m_handler->assignDefaultKeys();
            showGroup(m_group);
        }
        return StyledPanel::action(from, action, value1, value2);
    }
    if (dynamic_cast<ButtonPanel *>(from) != NULL && action == 1) {
        switch (value1) {
        case 0: {
            unsigned int selected = m_commands->get_selected_value();
            int group = (int)selected >> 16;
            if (group > -1) {
                int key;
                unsigned char alt;
                unsigned char control;
                unsigned char shift;
                m_handler->getDefaultKey(group, selected & 0xff, &key, (bool *)&alt, (bool *)&control, (bool *)&shift);
                assignPressedKey(key, alt == 1, control == 1, shift == 1);
            }
            return 1;
        }
        case 1:
            delete this;
            return 1;
        case 2:
            m_assigning = true;
            return 1;
        case 3:
            SetLabelColors(ui::Color(0, false), ui::Color(0xffffff, false));
            popupYesNoDialog(get_text(0x4d16), (const char *)ui::Color(0, false).ToColorRef(), NULL);
            return 1;
        }
    }
    return StyledPanel::action(from, action, value1, value2);
}

// 0x6ce710
void HotkeyScreen::assignKey(int key, int unused, int alt, int control, int shift)
{
    char text[0x100];
    memset(text, 0, sizeof(text));
    if (m_assigning) {
        unsigned int selected = m_commands->get_selected_value();
        int index = selected & 0xff;
        int group = (int)selected >> 16;
        int otherGroup = group;
        int other = m_handler->findKeyUser(&otherGroup, key, alt, control, shift);
        if (other != -1) {
            unsigned int value = other & 0xff | otherGroup << 16;
            int line = m_commands->get_line_index_by_value(value);
            m_handler->setKey(otherGroup, other, 0, false, false, false, -1);
            if (line != -1)
                m_commands->set_line(line, m_commands->get_line_text(line, 0), "???", value);
            if (m_conflict != NULL)
                m_conflict->set_visible(1);
        }
        m_handler->setKey(group, index, key, control != 0, alt != 0, shift != 0, -1);
        CopyText(text, getKeyName(key, control != 0, alt != 0, shift != 0).c_str());
        const char *name = m_commands->m_selectedLine != -1 ? m_commands->get_line_text(m_commands->m_selectedLine, 0) : "";
        m_commands->set_line(m_commands->m_selectedLine, name, text, m_commands->get_selected_value());
        m_assigning = false;
    }
}

// 0x6ce960
void HotkeyScreen::draw()
{
    ScreenPanel::draw();
    if (m_assigning == true && m_caretOn != 0) {
        HDC dc = m_renderArea->AcquireDC("HotkeyScreen::draw");
        if (dc != NULL) {
            HGDIOBJ old = SelectObject(dc, m_commands->m_fonts.m_fonts[0].pointer->m_font);
            ui::Rect rect = m_commands->get_line_rect(m_commands->m_selectedLine);
            SelectObject(dc, old);
            m_renderArea->ReleaseDC("HotkeyScreen::draw");
            if (m_renderArea->Lock("HotkeyScreen::draw") != NULL) {
                int x = rect.width - 0xe + rect.x;
                int y = rect.height + rect.y;
                m_renderArea->DrawHorzLine(x, y, 0xe, m_caretOn != 0 ? 0xff : 0);
                m_renderArea->DrawHorzLine(x, y + 1, 0xe, m_caretOn != 0 ? 0xff : 0);
                m_renderArea->Unlock("HotkeyScreen::draw");
            }
        }
    }
}

// 0x6cea70
int HotkeyScreen::handleMouseWheel(const MouseWheel &wheel)
{
    if (!get_focus())
        return 0;
    if (!m_assigning)
        return Panel::handleMouseWheel(wheel);
    return mouseWheelAction(wheel);
}

// 0x6ceab0
int HotkeyScreen::handle_key_down(int key, short count, int alt, int control, int shift)
{
    if (key == 0xd) {
        if (!m_assigning) {
            m_assigning = true;
            return 1;
        }
    } else if (key == 0x1b) {
        if (!m_assigning)
            goto notTaken;
        goto refused;
    } else if (!m_assigning) {
        goto notTaken;
    }
    if (key == 0x11 || key == 0x12 || key == 0x10)
        goto notTaken;
    if (assignPressedKey(key, alt, control, shift) != 0) {
        m_assigning = false;
        return -1;
    }
refused:
    g_gameSoundEffectsManager->cueSound(3, 0, 0);
    m_assigning = false;
    return 1;
notTaken:
    return Panel::handle_key_down(key, count, alt, control, shift);
}

// 0x6ceb60
int HotkeyScreen::handle_mouse_down(unsigned char button, int x, int y, int control, int shift)
{
    if (m_assigning && button == 3)
        assignKey(0xfd, 0, 0, control, shift);
    m_assigning = false;
    return StyledPanel::handle_mouse_down(button, x, y, control, shift);
}

// 0x6cebb0
int HotkeyScreen::handle_mouse_xbutton(UINT message, WPARAM wParam, LPARAM lParam)
{
    if (!get_focus())
        return 0;
    if (!m_assigning)
        return Panel::handle_mouse_xbutton(message, wParam, lParam);
    return mouse_xbutton_action(message, wParam, lParam);
}

// 0x6cec00
// 0.93: the executable has the base's call once on each path; the same tests.
int HotkeyScreen::handle_update()
{
    if (!m_assigning) {
        if (m_caretOn != 0)
            m_caretOn = 0;
    } else if (TimeSystem::GetMilliseconds() - m_caretTime >= m_caretBlink) {
        m_caretOn = m_caretOn == 0;
        m_caretTime = TimeSystem::GetMilliseconds();
        return StyledPanel::handle_update();
    }
    return StyledPanel::handle_update();
}

// 0x6cec60
// 0.995 with the selection set by a call per branch (lever
// u), and the key's three flags passed as `!= 0`, as at the other two calls
// (`+flag` scores the same).
void HotkeyScreen::showGroup(int group)
{
    char text[0x100];
    memset(text, 0, sizeof(text));
    int selection = m_commands->m_selectedLine;
    m_commands->remove_all_lines();
    int count = m_handler->getCommandCount(group);
    for (int i = 0; i < count; i++) {
        String name = m_handler->getCommandName(group, i);
        if (name.Length() != 0) {
            int value = group * 0x10000 + i;
            bool control;
            bool alt;
            bool shift;
            unsigned int key = m_handler->getKey(group, i, &control, &alt, &shift);
            if (key == 0 && !control && !alt && !shift) {
                FormatToBuffer(text, 0x1000, "???", 0, NULL);
            } else {
                if (control)
                    key &= 0xbfffffff;
                if (alt)
                    key &= 0xdfffffff;
                if (shift)
                    key &= 0xefffffff;
                CopyText(text, getKeyName(key, control != 0, alt != 0, shift != 0).c_str());
            }
            int line = m_commands->get_line_index_by_value(value);
            if (line < 0)
                m_commands->add_line(name.cString(), text, value);
            else
                m_commands->set_line(line, name.cString(), text, value);
        }
    }
    int lines = (int)m_commands->m_lines.size();
    if (selection < lines)
        m_commands->set_selection(selection);
    else
        m_commands->set_selection(lines - 1);
}

// 0x6cef30
void HotkeyScreen::fillGroups()
{
    m_commands->remove_all_lines();
    int count = m_handler->getGroupCount();
    m_groups->remove_all_lines();
    for (int i = 0; i < count; i++) {
        String name = m_handler->getGroupName(i);
        m_groups->add_line(name.cString(), "", i);
    }
    unk_0x2c4 = false;
}

// The profile in use.
static inline PlayerProfile *currentProfile()
{
    return g_playerProfileManager->m_profiles.pointer->m_profiles[g_playerProfileManager->m_profiles.pointer->m_current]
        .pointer;
}

// 0x6cf000
void HotkeyScreen::loadKeys()
{
    ignoreResult(m_handler->load(currentProfile()->getHotkeyFilePath()));
    fillGroups();
    showGroup(m_group);
}

// 0x6cf0d0
// Exact with the constant first in the 16-bit tests, as the executable's
// `mov ecx, 0x20; cmp cx, ax`.
int HotkeyScreen::mouse_xbutton_action(UINT message, WPARAM wParam, LPARAM lParam)
{
    if (m_assigning) {
        short buttons = (short)wParam;
        if (0x20 == buttons) {
            assignKey(0xfc, 0, 0, 0, 0);
            return 1;
        }
        if (0x40 == buttons) {
            assignKey(0xfb, 0, 0, 0, 0);
            return 1;
        }
    }
    return 0;
}

// 0x6cf130
int HotkeyScreen::mouseWheelAction(const MouseWheel &wheel)
{
    if (m_assigning && wheel.notches != 0) {
        assignKey((wheel.notches > 0) - 2, 0, 0, wheel.state.control, wheel.state.shift);
        return 1;
    }
    return 0;
}

// 0x6cf180
void HotkeyScreen::saveKeys()
{
    ignoreResult(m_handler->save(currentProfile()->getHotkeyFilePath()));
}

// 0x6cf240
// 0.88: the same calls and tests in order; the executable keeps copies of its
// arguments in the frame (flags pushed as bytes to hasKey).
int HotkeyScreen::assignPressedKey(int key, int alt, int control, int shift)
{
    unsigned int selected = m_commands->get_selected_value();
    int group = (int)selected >> 16;
    int index = selected & 0xff;
    if (key == 0x79)
        return 0;
    if (m_handler->hasKey(group, index, key, alt, control, shift))
        return 0;
    std::string name = getKeyName(key, control != 0, alt != 0, shift != 0);
    if (name.length() == 0)
        return 0;
    int other = m_handler->findKeyUser(&group, key, alt, control, shift);
    if (other != -1) {
        unsigned int value = other & 0xff | group << 16;
        int line = m_commands->get_line_index_by_value(value);
        m_handler->setKey(group, other, 0, false, false, false, -1);
        if (line != -1)
            m_commands->set_line(line, m_commands->get_line_text(line, 0), "???", value);
        if (m_conflict != NULL) {
            m_conflict->set_visible(1);
            g_gameSoundEffectsManager->cueSound(3, 0, 0);
        }
    }
    m_handler->setKey((int)selected >> 16, index, key, control != 0, alt != 0, shift != 0, -1);
    const char *text = m_commands->m_selectedLine != -1 ? m_commands->get_line_text(m_commands->m_selectedLine, 0) : "";
    m_commands->set_line(m_commands->m_selectedLine, text, name.c_str(), m_commands->get_selected_value());
    return 1;
}
