// tribedialogsedmenu.h: the scenario editor's menu (TRIBE_Dialog_Sed_Menu, by
// RTTI; vtable 0x9d49dc, 60 slots; "Scenario Menu Dialog"): Quit to Main
// Menu, Save, Save As, Edit Scenario, Create Scenario, Test and Cancel, the
// editor screen's work for each.
//
// Original path: not known; game/ui/tribedialogsedmenu.cpp is provisional,
// after the class. The members' names are ours.

#pragma once

#include <stddef.h>

#include "engine/ui/dialogpanel.h"

class ButtonPanel;
class Panel;
class TRIBE_Screen_Sed;

// 0x26c bytes.
class TRIBE_Dialog_Sed_Menu : public DialogPanel {
public:
    // A dialog of 0x1cc by 0x1b8 over the editor's screen, its look read
    // from the panel's popup info, and its seven buttons in a column.
    TRIBE_Dialog_Sed_Menu(TRIBE_Screen_Sed *screen);                           // 0x6adfe0
    // The "Open Dialog" and the "New Dialog" deleted, the buttons too.
    ~TRIBE_Dialog_Sed_Menu() override;                                          // 0x6ae2c0 (0x6ae370 deleting)

    // A button pressed: the editor's screen brought back on top, the menu
    // deleted, then the screen's work for the button; the answers of the
    // New and Open dialogs too.
    int action(Panel *from, int action, unsigned int value1, unsigned int value2) override; // slot 49, 0x6ae3e0

    TRIBE_Screen_Sed *m_screen;                 // +0x248
    ButtonPanel *unk_0x24c;                     // +0x24c, never made
    ButtonPanel *m_quitButton;                  // +0x250, "Quit to Main Menu"
    ButtonPanel *m_saveButton;                  // +0x254, "Save"
    ButtonPanel *m_saveAsButton;                // +0x258, "Save As"
    ButtonPanel *m_editButton;                  // +0x25c, "Edit Scenario"
    ButtonPanel *m_createButton;                // +0x260, "Create Scenario"
    ButtonPanel *m_testButton;                  // +0x264, "Test"
    ButtonPanel *m_cancelButton;                // +0x268, "Cancel" (Escape)
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(TRIBE_Dialog_Sed_Menu, m_screen) == 0x248, "");
static_assert(offsetof(TRIBE_Dialog_Sed_Menu, m_cancelButton) == 0x268, "");
static_assert(sizeof(TRIBE_Dialog_Sed_Menu) == 0x26c, "");
#endif
