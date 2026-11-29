// screenpanel.cpp: a screen of the interface (screenpanel.h).
//
// Original path: not known (provisional, after the class). The unit runs from
// 0x489b90 to 0x48a1d0: TInputPanel's file ends in front of it (its last
// function, 0x4899f0, sets up a TInputPanel), the screen stack's begins
// behind it (0x48a1d0, the destructor of the stack's list). The compiler
// emitted the functions in the order of their decorated names: the
// constructors, the destructor of the list of modal panels, the destructor,
// the deleting destructor, the instances of the lists' templates the file is
// the first to use, then ScreenPanel's members.
//
// In the unit but not written here: 0x489e80, the deleting destructor
// (compiler-written), and 0x48a150, setup from a file (it takes the file's
// base name through FilePath's 0x43ab30, not reconstructed yet); nothing on
// the way to the main menu calls it.

#include "engine/ui/screenpanel.h"

#include "engine/filesystem/filepath.h"

#include <stddef.h>

#include <windows.h>

#include "engine/core/intrusivelist.h"
#include "engine/reflect/pending.h"
#include "engine/render/drawarea.h"
#include "engine/ui/panel.h"
#include "engine/ui/panelposition.h"
#include "engine/ui/screenstack.h"
#include "engine/ui/styledpanel.h"

// Defined here.

// The size the screens are designed for, 1366 by 768 (0xaace74;
// engine/ui/styledpanel.cpp has a copy of its own at 0xaace8c).
static const ui::Position s_designSize(1366, 768);

// 0x489b90
// The screen's area is as large as its design, or as the screen when it has
// none; it keeps the size it was given.
ScreenPanel::ScreenPanel(const ui::Position &size, const char *name)
    : StyledPanel(NULL,
                  PanelPosition(ui::Rect(ui::Position(0, 0),
                                         size.x == 0 && size.y == 0 ? g_screenStack->getScreenSize() : size)),
                  name),
      m_designSize(size),
      m_backText(9306),
      m_mousePanel(NULL),
      m_keyboardPanel(NULL),
      m_stacked(false)
{
    g_screenStack->registerScreen(this);
}

// 0x489d50
ScreenPanel::ScreenPanel(const char *name) : ScreenPanel(s_designSize, name)
{
}

// 0x489db0 (a jump to RemoveAll)
template
IntrusiveList<Panel, &Panel::m_modalLink>::~IntrusiveList();

// 0x489dc0, 0x489e80 (deleting)
ScreenPanel::~ScreenPanel()
{
    release_mouse();
    Panel *child;
    while ((child = m_children.GetFirst()) != NULL)
        delete child;
    g_screenStack->unregisterScreen(this);
}

// 0x489eb0
template
ScreenPanel *IntrusiveList<ScreenPanel, &ScreenPanel::m_stackLink>::GetPrevious(ScreenPanel *element);

// 0x489ed0
template
void IntrusiveList<Panel, &Panel::m_modalLink>::InsertHead(Panel *element);

// 0x489f20
template
void IntrusiveList<Panel, &Panel::m_modalLink>::RemoveAll();

// 0x489f70
template
IntrusiveListLink<ScreenPanel> *IntrusiveList<ScreenPanel, &ScreenPanel::m_stackLink>::ToLink(ScreenPanel *element);

// 0x489f80
void ScreenPanel::draw()
{
    m_renderArea->Clear(static_cast<const RECT *>(NULL), ui::Color(g_uiColors[ColorPreset::Black]));
    Panel::draw();
}

// 0x489fc0
Panel *ScreenPanel::get_dialog()
{
    return m_dialogs.GetFirst();
}

// 0x489fd0
Panel *ScreenPanel::get_keyboard_panel()
{
    return m_keyboardPanel;
}

// 0x489fe0
Panel *ScreenPanel::get_mouse_panel()
{
    return m_mousePanel;
}

// 0x48a000
ScreenPanel *ScreenPanel::get_previous_screen()
{
    if (!m_stacked)
        return NULL;
    return g_screenStack->m_screens.GetPrevious(this);
}

// 0x48a020
void ScreenPanel::parent_resized(const ui::Rect &area)
{
    set_fixed_position(ui::Rect(0, 0, area.width, area.height));
    Panel::parent_resized(area);
}

// 0x48a070
void ScreenPanel::pop_modal(Panel *panel)
{
    if (panel != NULL && m_dialogs.GetFirst() == panel) {
        m_dialogs.Remove(panel);
        panel->m_modal = false;
        panel->m_parent->pop_focus(panel);
        Panel *next = m_dialogs.GetFirst();
        if (next != NULL)
            next->set_focus(true);
    }
}

// 0x48a0d0
// A panel that is a modal panel already goes back on top.
void ScreenPanel::push_modal(Panel *panel)
{
    if (panel != NULL && panel->m_parent != NULL && panel != m_dialogs.GetFirst()) {
        if (panel->m_modal)
            m_dialogs.Remove(panel);
        m_dialogs.InsertHead(panel);
        panel->m_modal = true;
        panel->m_parent->push_focus(panel);
    }
}

// 0x48a130
void ScreenPanel::set_keyboard_panel(Panel *panel)
{
    m_keyboardPanel = panel;
}

// 0x48a140
void ScreenPanel::set_mouse_panel(Panel *panel)
{
    m_mousePanel = panel;
}

// 0x48a150
void ScreenPanel::setup(const FilePath &file)
{
    setup(file.getBaseName().cString(), 0, (int)file.m_storagePoint);
}

// 0x48a1c0
void ScreenPanel::setup(const char *name, int resourceId, int storagePoint)
{
    set_info_file(name, resourceId, storagePoint);
}
