// hotkeyscreen.h: the screen that edits the hotkeys (HotkeyScreen, by RTTI;
// "Options", in "scr2p"; 0x2dc bytes): the main menu's options and the in-game
// options dialog open it. A list of the groups of commands, a list of the
// commands of the chosen group with their keys, and buttons: the default key
// of a command, back, assign a key, and all the default keys (asked first). A
// key pressed while assigning goes to the chosen command; a command that had
// it loses it, and a text says so. The keys go to the profile's hotkey file
// when the screen closes.
//
// Original path: not known; game/ui/hotkeyscreen.cpp is provisional, after the
// class. The names are ours.

#pragma once

#include <stddef.h>

#include "engine/ui/screenpanel.h"

class ButtonPanel;
class HotKeyHandler;
class ListPanel;
class ScrollBarPanel;
class TextPanel;

class HotkeyScreen : public ScreenPanel {
public:
    HotkeyScreen(int unused);                                           // 0x6cd950
    // The keys saved, the game screen's buttons told, the children deleted
    // (0x6ce480 the deleting one).
    ~HotkeyScreen() override;                                           // 0x6ce330

    // The screen's, then the blinking caret at the end of the chosen line
    // while a key is awaited.
    void draw() override;                                               // slot 15, 0x6ce960
    // The caret's blinking.
    int handle_update() override;                                       // slot 17, 0x6cec00
    // Enter starts assigning; while assigning, a key other than Ctrl, Alt
    // and Shift is the key, Escape or one refused gives a sound.
    int handle_key_down(int key, short count, int alt, int control, int shift) override; // slot 21, 0x6ceab0
    // While assigning, the middle button is a key too.
    int handle_mouse_down(unsigned char button, int x, int y, int control, int shift) override; // slot 27, 0x6ceb60
    // The wheel and the side buttons go to the two slots after them while
    // assigning.
    int handleMouseWheel(const MouseWheel &wheel) override;             // slot 31, 0x6cea70
    int mouseWheelAction(const MouseWheel &wheel) override;             // slot 32, 0x6cf130
    int handle_mouse_xbutton(UINT message, WPARAM wParam, LPARAM lParam) override; // slot 33, 0x6cebb0
    int mouse_xbutton_action(UINT message, WPARAM wParam, LPARAM lParam) override; // slot 34, 0x6cf0d0
    // The lists, the question's answer and the buttons.
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x6ce4b0

    // The key that a mouse button or the wheel gives the chosen command.
    void assignKey(int key, int unused, int alt, int control, int shift); // 0x6ce710
    // The lines of a group of commands.
    void showGroup(int group);                                          // 0x6cec60
    // The groups' lines, the commands' lines emptied.
    void fillGroups();                                                  // 0x6cef30
    // The hotkeys read from the profile's file, and shown.
    void loadKeys();                                                    // 0x6cf000
    // The hotkeys written to the profile's file.
    void saveKeys();                                                    // 0x6cf180
    // The key that a press gives the chosen command: 1 when taken, else 0
    // (F10, the same key it had, or a key without a name).
    int assignPressedKey(int key, int alt, int control, int shift);     // 0x6cf240
    // A child deleted and its pointer cleared (a member that does not read
    // the screen, folded in the executable with TribePopUpHelp::deleteChild).
    void deletePanel(TextPanel **panel);

    bool m_assigning;                   // +0x27c
    TextPanel *m_title;                 // +0x280
    TextPanel *m_help;                  // +0x284
    TextPanel *unk_0x288;               // +0x288, not made
    int unk_0x28c;                      // +0x28c
    // Tell the action their number: 0 the default key, 1 back, 2 assign, 3
    // all the default keys.
    ButtonPanel *m_buttons[4];          // +0x290
    int unk_0x2a0;                      // +0x2a0
    TextPanel *unk_0x2a4;               // +0x2a4, not made
    TextPanel *m_groupsTitle;           // +0x2a8
    ListPanel *m_groups;                // +0x2ac
    ScrollBarPanel *m_groupsScrollBar;  // +0x2b0
    TextPanel *m_commandsTitle;         // +0x2b4
    ListPanel *m_commands;              // +0x2b8
    ScrollBarPanel *m_commandsScrollBar; // +0x2bc
    TextPanel *m_conflict;              // +0x2c0, a command lost its key
    bool unk_0x2c4;                     // +0x2c4
    int m_group;                        // +0x2c8, the chosen one
    HotKeyHandler *m_handler;           // +0x2cc
    int m_caretOn;                      // +0x2d0
    unsigned int m_caretTime;           // +0x2d4, of its last change
    unsigned int m_caretBlink;          // +0x2d8, in milliseconds
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(HotkeyScreen, m_assigning) == 0x27c, "");
static_assert(offsetof(HotkeyScreen, m_buttons) == 0x290, "");
static_assert(offsetof(HotkeyScreen, m_groupsTitle) == 0x2a8, "");
static_assert(offsetof(HotkeyScreen, m_conflict) == 0x2c0, "");
static_assert(offsetof(HotkeyScreen, m_caretBlink) == 0x2d8, "");
static_assert(sizeof(HotkeyScreen) == 0x2dc, "");
#endif
