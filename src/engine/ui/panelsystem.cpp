// panelsystem.cpp: the interface's panels as one system (panelsystem.h).
// Partly reconstructed.
//
// The unit runs from 0x485ab0 to 0x485fb0, between the code that places a
// panel by its constraints (0x4855e0 to 0x485840) and PicturePanel's file.
// Its statics are the 153rd and 154th initialisers (0x411ba0, 0x411c60), the
// category "Panel System" and its option PANELDEBUG; the category is not
// added to the command line in this build (Engine::create adds no category
// of this file), so the option is never given. Its data runs from the
// system's global (0xada3f0) to the option (0xada438 to 0xada4a8).
//
// inputEnabled is written here, but the executable keeps one copy of it and
// of the other getters of a member at +0x18 (0x43eaf0, in the JSON's file).

#include "engine/ui/panelsystem.h"

#include <stddef.h>

#include <windows.h>
#include <imm.h>

#include "Decomp/Placeholders.h"
#include "engine/core/commandline.h"
#include "engine/core/intrusivetree.h"
#include "engine/localization/localizationmanager.h"
#include "engine/render/drawsystem.h"
#include "engine/strings/strings.h"
#include "engine/ui/panel.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/screenstack.h"
#include "game/game.h"

// Defined here.

PanelSystem *g_panelSystem;

// 0x411ba0 (static initialiser 153)
// The system's options. PANELDEBUG draws outlines around the panels.
static CommandLineCategory s_options("Panel System");
// 0x411c60 (static initialiser 154)
static FlagCommandLineHandler s_debugOption(&s_options, "PANELDEBUG", "Draw Outlines around panel boxes");

// 0x485ab0
PanelSystem::PanelSystem()
    : m_inputContext(NULL),
      m_imeEnabled(TRUE),
      unk_0xc(0),
      m_imeUiSaved(FALSE),
      m_showImeUi(FALSE),
      m_inputEnabled(1),
      unk_0x1c(false)
{
}

// 0x485b40
// The tree's destructor: a jump to RemoveAll.
template
IntrusiveTree<Panel, &Panel::m_panelSystemLink, PanelNameOrder>::~IntrusiveTree();

// 0x485b50
// Each panel takes itself out of the tree when it is deleted.
PanelSystem::~PanelSystem()
{
    EnableIme();
    while (m_panels.GetFirst() != NULL)
        delete m_panels.GetFirst();
}

// 0x485bf0
void PanelSystem::DisableIme()
{
    if (m_imeEnabled) {
        m_inputContext = ImmAssociateContext(g_mainWindow, NULL);
        m_imeEnabled = FALSE;
    }
}

// 0x485c20
void PanelSystem::EnableIme()
{
    if (m_inputContext != NULL && !m_imeEnabled) {
        ImmAssociateContext(g_mainWindow, m_inputContext);
        m_inputContext = NULL;
        m_imeEnabled = TRUE;
    }
}

// 0x485c50
template
Panel *IntrusiveTree<Panel, &Panel::m_panelSystemLink, PanelNameOrder>::GetFirst();

// 0x485c90
template
Panel *IntrusiveTree<Panel, &Panel::m_panelSystemLink, PanelNameOrder>::GetNext(Panel *element);

// 0x485cd0
template
void IntrusiveTree<Panel, &Panel::m_panelSystemLink, PanelNameOrder>::RemoveAll();

// 0x485d20
void PanelSystem::RestoreImeUi()
{
    if (m_imeUiSaved) {
        MSG message;
        m_imeUiSaved = FALSE;
        while (PeekMessageW(&message, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        SystemParametersInfoW(SPI_SETSHOWIMEUI, m_showImeUi, NULL, 0);
    }
}

// 0x485db0
void PanelSystem::SaveImeUi()
{
    if (!m_imeUiSaved) {
        _itoa_s(100, DAT_00ada368, 100, 10);
        const char *text = g_localization->GetString(DAT_00ada368);
        if (text != NULL && *text == '1') {
            SystemParametersInfoW(SPI_GETSHOWIMEUI, 0, &m_showImeUi, 0);
            m_imeUiSaved = TRUE;
        }
    }
}

// 0x485e00
void PanelSystem::deletePanel(const char *name)
{
    Panel *panel = m_panels.Find(String(name));
    delete panel;
}

// 0x485e90
Panel *PanelSystem::findPanel(const char *name)
{
    return m_panels.Find(String(name));
}

// 0x485f10
bool PanelSystem::isDebugEnabled()
{
    return s_debugOption.m_set;
}

// 0x485f20
bool PanelSystem::paint()
{
    ScreenPanel *top = g_screenStack->getTop();
    if (top == NULL || top->get_render_area() == NULL)
        return false;
    top->handle_paint();
    g_game->draw_system->Paint(top->m_designSize.x == 0 && top->m_designSize.y == 0, 0);
    return true;
}

// 0x485f90
void PanelSystem::update()
{
    ScreenPanel *top = g_screenStack->getTop();
    if (top != NULL)
        top->handle_update();
}

// 0x43eaf0 (folded with the other getters of a member at +0x18)
int PanelSystem::inputEnabled()
{
    return m_inputEnabled;
}
