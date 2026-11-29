// screenstack.cpp: the screens of the interface (screenstack.h).
//
// The unit runs from 0x48a1d0 to 0x48ab60, between ScreenPanel's file and
// ScrollBarPanel's (whose first function, 0x48ab60, makes a ui::Rect of a
// RECT); it has no statics, and its global is the stack (0xada4b4). The
// compiler emitted the instances of the list's and the tree's templates
// first, then ScreenStack's members in the order of their names.
// getScreenSize is written here but lies at 0x483eb0: the linker kept one
// copy of it and of Panel::get_screen_size, the same code, in Panel's file.

#include "engine/ui/screenstack.h"

#include <stddef.h>

#include "engine/core/intrusivelist.h"
#include "engine/core/intrusivetree.h"
#include "engine/reflect/pending.h"
#include "engine/render/drawsystem.h"
#include "engine/strings/strings.h"
#include "engine/ui/panel.h"
#include "engine/ui/screenpanel.h"
#include "game/game.h"

// Defined here.

ScreenStack *g_screenStack;

// 0x48a1d0
template
IntrusiveList<ScreenPanel, &ScreenPanel::m_stackLink>::~IntrusiveList();

// 0x48a1e0
template
IntrusiveTree<ScreenPanel, &ScreenPanel::m_nameLink, PanelNameOrder>::~IntrusiveTree();

// 0x48a1f0
ScreenStack::~ScreenStack()
{
    clear(NULL);
    // TODO(decomp): the screens of the tree are walked through and nothing is
    // done with them (a check compiled out?).
    for (ScreenPanel *screen = m_screensByName.GetFirst(); screen != NULL; screen = m_screensByName.GetNext(screen)) {
    }
}

// 0x48a270
template
ScreenPanel *IntrusiveTree<ScreenPanel, &ScreenPanel::m_nameLink, PanelNameOrder>::Find<String>(const String &key);

// 0x48a3a0
template
ScreenPanel *IntrusiveTree<ScreenPanel, &ScreenPanel::m_nameLink, PanelNameOrder>::FromLink(IntrusiveTreeLink *link);

// 0x48a3b0
template
ScreenPanel *IntrusiveTree<ScreenPanel, &ScreenPanel::m_nameLink, PanelNameOrder>::GetFirst();

// 0x48a3f0
template
ScreenPanel *IntrusiveTree<ScreenPanel, &ScreenPanel::m_nameLink, PanelNameOrder>::GetNext(ScreenPanel *element);

// 0x48a430
template
void IntrusiveTree<ScreenPanel, &ScreenPanel::m_nameLink, PanelNameOrder>::Insert(ScreenPanel *element);

// 0x48a520
template
void IntrusiveList<ScreenPanel, &ScreenPanel::m_stackLink>::InsertHead(ScreenPanel *element);

// 0x48a570
template
void IntrusiveTree<ScreenPanel, &ScreenPanel::m_nameLink, PanelNameOrder>::InsertHelp(IntrusiveTreeLink *z);

// 0x48a660
template
void IntrusiveList<ScreenPanel, &ScreenPanel::m_stackLink>::Remove(ScreenPanel *element);

// 0x48a6c0
template
void IntrusiveTree<ScreenPanel, &ScreenPanel::m_nameLink, PanelNameOrder>::Remove(ScreenPanel *element);

// 0x48a780
template
void IntrusiveList<ScreenPanel, &ScreenPanel::m_stackLink>::RemoveAll();

// 0x48a7d0
template
void IntrusiveTree<ScreenPanel, &ScreenPanel::m_nameLink, PanelNameOrder>::RemoveAll();

// 0x48a820
template
IntrusiveTreeLink *IntrusiveTree<ScreenPanel, &ScreenPanel::m_nameLink, PanelNameOrder>::ToLink(ScreenPanel *element);

// 0x48a830
void ScreenStack::clear(ScreenPanel *keep)
{
    ScreenPanel *top = m_screens.GetFirst();
    if (top == keep)
        return;
    if (top != NULL)
        top->set_focus(false);
    for (ScreenPanel *screen = m_screens.GetFirst(); screen != NULL; screen = m_screens.GetFirst()) {
        if (screen == keep) {
            m_screens.Remove(keep);
            keep->m_stacked = false;
        }
        else {
            m_screens.Remove(screen);
            screen->m_stacked = false;
            delete screen;
        }
    }
    if (keep != NULL)
        push(keep);
}

// 0x483eb0 (folded with Panel::get_screen_size)
ui::Position ScreenStack::getScreenSize()
{
    return g_game->draw_system->getClientSize();
}

// 0x48a8b0
ScreenPanel *ScreenStack::getTop()
{
    return m_screens.GetFirst();
}

// 0x48a8c0
void ScreenStack::pop()
{
    ScreenPanel *top = m_screens.GetFirst();
    if (top != NULL)
        delete top;
}

// 0x48a8e0
void ScreenStack::push(ScreenPanel *screen)
{
    ScreenPanel *top = m_screens.GetFirst();
    if (screen == top)
        return;
    if (top != NULL)
        top->set_focus(false);
    if (screen->m_stacked)
        m_screens.Remove(screen);
    m_screens.InsertHead(screen);
    screen->m_stacked = true;
    updateScreen(screen);
}

// 0x48a930
bool ScreenStack::push(const char *name)
{
    ScreenPanel *screen = m_screensByName.Find(String(name));
    if (screen == NULL)
        return false;
    push(screen);
    return true;
}

// 0x48a9e0
void ScreenStack::registerScreen(ScreenPanel *screen)
{
    m_screensByName.Insert(screen);
}

// 0x48a9f0
void ScreenStack::unregisterScreen(ScreenPanel *screen)
{
    m_screensByName.Remove(screen);
    if (screen->m_stacked) {
        ScreenPanel *top = g_screenStack->getTop();
        g_screenStack->m_screens.Remove(screen);
        if (top == screen) {
            ScreenPanel *next = g_screenStack->m_screens.GetFirst();
            if (next != NULL)
                updateScreen(next);
        }
    }
}

// 0x48aa50
void ScreenStack::updateDrawSize(const ui::Position &designSize)
{
    TDrawSystem *drawSystem = g_game->draw_system;
    ui::Position current = drawSystem->getSize();
    POINT size = {designSize.x, designSize.y};
    if (size.x == 0 && size.y == 0) {
        const ui::Position &screen = getScreenSize();
        size.x = screen.x;
        size.y = screen.y;
    }
    if (size.x != current.x || size.y != current.y)
        drawSystem->setSize(size);
}

// 0x48aad0
void ScreenStack::updateScreen(ScreenPanel *screen)
{
    TDrawSystem *drawSystem = g_game->draw_system;
    updateDrawSize(screen->m_designSize);
    ui::Rect area(drawSystem->getClientSize(), drawSystem->getSize());
    screen->set_size(area.getSize());
    screen->parent_resized(area);
    screen->set_focus(true);
}
