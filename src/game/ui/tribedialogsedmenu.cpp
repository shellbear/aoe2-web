// tribedialogsedmenu.cpp: the scenario editor's menu (tribedialogsedmenu.h).
//
// Original path: not known; provisional. Its code lies from 0x6adfb0 to
// 0x6ae7c0. In it but not written here: the deleting destructor (claimed at
// the destructor) and 0x6ae3a0 to 0x6ae3d0 (the two empty lambdas' std::function
// implementations), the compiler's.

#include "game/ui/tribedialogsedmenu.h"

#include <string.h>

#include <functional>

#include "engine/filesystem/filepath.h"
#include "engine/ui/buttonpanel.h"
#include "engine/ui/panelsystem.h"
#include "engine/ui/screenstack.h"
#include "game/game.h"
#include "game/ui/scenariocreatedialog.h"
#include "game/ui/scenarioeditorscreen.h"

// 0x6adfb0
// A panel deleted and its pointer emptied (none for an empty one).
static void deletePanel(ButtonPanel **panel)
{
    if (panel != NULL && *panel != NULL) {
        delete *panel;
        *panel = NULL;
    }
}

// 0x6adfe0
TRIBE_Dialog_Sed_Menu::TRIBE_Dialog_Sed_Menu(TRIBE_Screen_Sed *screen)
    : DialogPanel("Scenario Menu Dialog", screen, ui::Position(0x1cc, 0x1b8)), m_screen(screen), unk_0x24c(NULL),
      m_quitButton(NULL), m_saveButton(NULL), m_saveAsButton(NULL), m_editButton(NULL), m_createButton(NULL),
      m_testButton(NULL), m_cancelButton(NULL)
{
    if (setup(get_popup_info_name(), get_popup_info_id())) {
        m_quitButton = create_button(this, 0x2443, 0, 0x1e, 0x14, 400, 0x28, 0, 0, 0, std::function<void()>());
        m_saveButton = create_button(this, 0x2441, 0, 0x1e, 0x46, 400, 0x28, 0, 0, 0, std::function<void()>());
        m_saveAsButton = create_button(this, 0x2442, 0, 0x1e, 0x78, 400, 0x28, 0, 0, 0, std::function<void()>());
        m_editButton = create_button(this, 0x2445, 0, 0x1e, 0xaa, 400, 0x28, 0, 0, 0, std::function<void()>());
        m_createButton = create_button(this, 0x242e, 0, 0x1e, 0xdc, 400, 0x28, 0, 0, 0, std::function<void()>());
        m_testButton = create_button(this, 0x2446, 0, 0x1e, 0x10e, 400, 0x28, 0, 0, 0, std::function<void()>());
        m_cancelButton = create_button(this, 0x2444, 0, 0x1e, 0x186, 400, 0x28, 0, 0, 0, std::function<void()>());
        m_cancelButton->m_hotKey = 0x1b;
        m_cancelButton->m_hotKeyShift = 0;
        m_cancelButton->m_hotKeyControl = 0;
        m_cancelButton->m_hotKeyAlt = 0;
    }
}

// 0x6ae2c0, 0x6ae370 (deleting)
TRIBE_Dialog_Sed_Menu::~TRIBE_Dialog_Sed_Menu()
{
    g_panelSystem->deletePanel("Open Dialog");
    g_panelSystem->deletePanel("New Dialog");
    deletePanel(&unk_0x24c);
    ButtonPanel **buttons = &m_quitButton;
    for (int i = 0; i < 7; i++)
        deletePanel(&buttons[i]);
    m_screen = NULL;
}

// 0x6ae3e0, 0x44a090 (lambda), 0x44a090 (lambda)
// The two functions the saves run after are empty (the linker folded them).
int TRIBE_Dialog_Sed_Menu::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    TRIBE_Screen_Sed *screen = m_screen;
    if (action == 1) {
        if (from == m_quitButton) {
            g_screenStack->push("Scenario Editor Screen");
            g_panelSystem->deletePanel("Scenario Menu Dialog");
            screen->quitToMainMenu();
            return 1;
        }
        if (from == m_saveButton) {
            g_screenStack->push("Scenario Editor Screen");
            g_panelSystem->deletePanel("Scenario Menu Dialog");
            screen->saveScenario([]() {});
            return 1;
        }
        if (from == m_saveAsButton) {
            g_screenStack->push("Scenario Editor Screen");
            g_panelSystem->deletePanel("Scenario Menu Dialog");
            screen->saveScenarioAs([]() {});
            return 1;
        }
        if (from == m_editButton) {
            g_screenStack->push("Scenario Editor Screen");
            g_panelSystem->deletePanel("Scenario Menu Dialog");
            screen->editScenario();
            return 1;
        }
        if (from == m_createButton) {
            g_screenStack->push("Scenario Editor Screen");
            g_panelSystem->deletePanel("Scenario Menu Dialog");
            screen->createScenario();
            return 1;
        }
        if (from == m_testButton) {
            FilePath file = screen->saveTestScenario();
            if (file.m_fileName.Length() != 0) {
                g_screenStack->clear(NULL);
                g_game->testScenario(file);
            } else
                g_panelSystem->deletePanel("Scenario Menu Dialog");
            return 1;
        }
        if (from == m_cancelButton) {
            g_screenStack->push("Scenario Editor Screen");
            g_panelSystem->deletePanel("Scenario Menu Dialog");
            return 1;
        }
    }
    if (from == NULL || from->m_name.cString() == NULL)
        return 0;
    if (strcmp(from->m_name.cString(), "New Dialog") == 0) {
        g_screenStack->push("Scenario Editor Screen");
        g_panelSystem->deletePanel("New Dialog");
        g_panelSystem->deletePanel("Scenario Menu Dialog");
        if (action == 0)
            screen->saveBeforeNewOrOpen();
        if (action == 0 || action == 1) {
            g_panelSystem->deletePanel("Scenario Menu Dialog");
            g_game->showScenarioCreateDialog(this);
        }
    } else if (strcmp(from->m_name.cString(), "Open Dialog") == 0) {
        g_screenStack->push("Scenario Editor Screen");
        g_panelSystem->deletePanel("Open Dialog");
        g_panelSystem->deletePanel("Scenario Menu Dialog");
        if (action == 0)
            screen->saveBeforeNewOrOpen();
        if (action == 0 || action == 1)
            FUN_006ffdc0((int)g_screenStack->getTop());
    } else
        return 0;
    if (action == 2)
        g_panelSystem->deletePanel("Scenario Menu Dialog");
    return 1;
}
