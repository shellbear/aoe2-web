// panel.cpp: a panel of the interface (panel.h).
//
// Original path: not known (provisional, after the class). The unit runs from
// 0x482aa0 to 0x4855a0 (the window procedure's jump table ends it): ListPanel's
// file lies in front, the placing of panels (engine/ui/panelposition.cpp)
// behind. The compiler emitted its functions in the order of their decorated
// names: the constructors, the destructors of the lists, the destructor, the
// position's assignment, the deleting destructor, the instances of the
// templates of the tree and the lists, then Panel's members, those with a
// capital initial first. The names here are chosen to fit that order, with
// three exceptions: the lists' function that puts an element at the end,
// which intrusivelist.h calls Append and which sorts here between the tree's
// InsertHelp and Remove (InsertTail would fit); and set_design_position and
// the two virtual set_tab_order, which sort here after set_visible, behind
// the set_tab_order that takes a vector, which no one name for both explains.
//
// The instances of the templates the file is the first to use: the panel
// system's tree of panels (Find, FromLink, Insert, InsertHelp, Remove,
// ToLink) and the three lists a panel is in (its children, its parent's chain
// of focus, its screen's modal panels).
//
// In the unit but not written here: 0x483240, the deleting destructor
// (compiler-written). PanelPosition's assignment (0x4830e0, inline in
// panelposition.h) is claimed with KEPT_OUT_OF_LINE_CALLED.

#include "engine/ui/panel.h"

#include <stddef.h>
#include <string.h>

#include <vector>

#include <windows.h>

#include "engine/core/handleobject.h"
#include "engine/core/intrusivelist.h"
#include "engine/core/intrusivetree.h"
#include "engine/core/refcounted.h"
#include "engine/core/timesystem.h"
#include "engine/render/cliprect.h"
#include "engine/render/cursor.h"
#include "engine/render/drawarea.h"
#include "engine/render/drawsystem.h"
#include "engine/render/mousepointer.h"
#include "engine/render/palette.h"
#include "engine/render/scopedpalette.h"
#include "engine/resource/resourcename.h"
#include "engine/strings/strings.h"
#include "engine/ui/drawable.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/nulldrawable.h"
#include "engine/ui/panelposition.h"
#include "engine/ui/panelsystem.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/standardcursors.h"
#include "engine/ui/styledpanel.h"
#include "game/game.h"
#include "paletteresource.h"
#include "keptoutofline.h"

// Defined here.

// 0x482aa0
Panel::Panel(Panel *parent, const PanelPosition &position)
    : Panel(NULL, parent, parent->m_renderArea, position)
{
}

// 0x482b10
Panel::Panel(const char *name, Panel *parent, TDrawArea *renderArea, const PanelPosition &position)
    : m_parent(NULL),
      m_tabPrevious(NULL),
      m_tabNext(NULL),
      m_visible(1),
      m_tabStop(0),
      m_handleMouseInput(1),
      m_paintChildren(1),
      m_mousePosition(0, 0),
      m_mouseHoldInterval(250),
      m_mouseDownPosition(0, 0),
      m_mouseDownControl(false),
      m_mouseDownShift(false),
      m_mouseDownTime(0),
      m_mouseAction(0),
      m_mouseButton(0),
      m_background(ui::g_nullDrawable),
      m_name(name),
      m_position(position),
      m_rect(0, 0, 0, 0),
      m_hasFocus(false),
      m_enabled(true),
      m_rolloverHelp(),
      m_help(String(""), -1),
      m_cursor(StandardCursors::Get()->GetCursor(0)),
      m_modal(false),
      m_inFocusChain(false)
{
    g_panelSystem->m_panels.Insert(this);
    m_renderArea = renderArea;
    m_parent = parent;
    adjust_position();
    if (parent != NULL)
        parent->m_children.Append(this);
}

// 0x482ec0
template
IntrusiveList<Panel, &Panel::m_childLink>::~IntrusiveList();

// 0x482ed0
template
IntrusiveList<Panel, &Panel::m_focusLink>::~IntrusiveList();

// 0x482ee0, 0x483240 (deleting)
Panel::~Panel()
{
    g_panelSystem->m_panels.Remove(this);
    release_mouse();
    delete_children();
    if (m_parent != NULL) {
        m_parent->child_destroyed(this);
        if (m_inFocusChain) {
            Panel *first = m_parent->m_focusChain.GetFirst();
            m_parent->m_focusChain.Remove(this);
            if (first == this) {
                Panel *next = m_parent->m_focusChain.GetFirst();
                if (next != NULL && m_parent->get_focus())
                    next->set_focus(true);
            }
        }
        m_parent->m_children.Remove(this);
        ScreenPanel *screen = get_screen();
        if (screen != NULL) {
            if (m_modal) {
                get_screen()->m_dialogs.Remove(this);
                Panel *dialog = get_screen()->m_dialogs.GetFirst();
                if (dialog != NULL)
                    dialog->set_focus(true);
            }
            if (screen->m_mousePanel == this)
                screen->set_mouse_panel(NULL);
            if (screen->m_keyboardPanel == this)
                screen->set_keyboard_panel(NULL);
        }
    }
}

// 0x4830e0
// PanelPosition's assignment (inline in panelposition.h), kept out of line
// here.
KEPT_OUT_OF_LINE_CALLED(PanelPosition::operator=);

// 0x483270
template
Panel *IntrusiveTree<Panel, &Panel::m_panelSystemLink, PanelNameOrder>::Find<String>(const String &key);

// 0x4833a0
template
Panel *IntrusiveTree<Panel, &Panel::m_panelSystemLink, PanelNameOrder>::FromLink(IntrusiveTreeLink *link);

// 0x4833b0
bool Panel::GetDebugOutlines()
{
    return g_panelSystem->isDebugEnabled();
}

// 0x4833d0
template
Panel *IntrusiveList<Panel, &Panel::m_childLink>::GetNext(Panel *element);

// 0x4833f0
template
Panel *IntrusiveList<Panel, &Panel::m_focusLink>::GetNext(Panel *element);

// 0x483410
template
Panel *IntrusiveList<Panel, &Panel::m_childLink>::GetPrevious(Panel *element);

// 0x483430
template
void IntrusiveTree<Panel, &Panel::m_panelSystemLink, PanelNameOrder>::Insert(Panel *element);

// 0x483520
template
void IntrusiveList<Panel, &Panel::m_childLink>::InsertHead(Panel *element);

// 0x483570
template
void IntrusiveList<Panel, &Panel::m_focusLink>::InsertHead(Panel *element);

// 0x4835c0
template
void IntrusiveTree<Panel, &Panel::m_panelSystemLink, PanelNameOrder>::InsertHelp(IntrusiveTreeLink *z);

// 0x4836b0
template
void IntrusiveList<Panel, &Panel::m_childLink>::Append(Panel *element);

// 0x483700
template
void IntrusiveList<Panel, &Panel::m_childLink>::Remove(Panel *element);

// 0x483760
template
void IntrusiveList<Panel, &Panel::m_focusLink>::Remove(Panel *element);

// 0x4837c0
template
void IntrusiveList<Panel, &Panel::m_modalLink>::Remove(Panel *element);

// 0x483820
template
void IntrusiveTree<Panel, &Panel::m_panelSystemLink, PanelNameOrder>::Remove(Panel *element);

// 0x4838e0
template
void IntrusiveList<Panel, &Panel::m_childLink>::RemoveAll();

// 0x483930
template
void IntrusiveList<Panel, &Panel::m_focusLink>::RemoveAll();

// 0x483980
template
IntrusiveListLink<Panel> *IntrusiveList<Panel, &Panel::m_childLink>::ToLink(Panel *element);

// 0x483990
template
IntrusiveListLink<Panel> *IntrusiveList<Panel, &Panel::m_focusLink>::ToLink(Panel *element);

// 0x4839a0
template
IntrusiveListLink<Panel> *IntrusiveList<Panel, &Panel::m_modalLink>::ToLink(Panel *element);

// 0x4839b0
template
IntrusiveTreeLink *IntrusiveTree<Panel, &Panel::m_panelSystemLink, PanelNameOrder>::ToLink(Panel *element);

// 0x4839c0
int Panel::action(Panel *from, int action, unsigned int value1, unsigned int value2)
{
    if (m_parent != NULL)
        return m_parent->action(from, action, value1, value2);
    return 0;
}

// 0x4839e0
void Panel::adjust_position()
{
    ui::Rect rect;
    m_position.getRect(&rect, this);
    if (rect.x != m_rect.x || rect.y != m_rect.y || rect.width != m_rect.width || rect.height != m_rect.height) {
        set_rect(rect);
        for (Panel *child = m_children.GetFirst(); child != NULL; child = m_children.GetNext(child))
            child->adjust_position();
    }
}

// 0x483a80
bool Panel::capture_mouse()
{
    if (get_screen()->get_mouse_panel() != NULL && get_screen()->get_mouse_panel() != this)
        return false;
    if (get_screen()->get_mouse_panel() != this) {
        SetCapture(m_renderArea->m_window);
        get_screen()->set_mouse_panel(this);
        m_mouseCaptured = true;
    }
    return true;
}

// 0x483af0
void Panel::child_destroyed(Panel *child)
{
    if (m_parent != NULL)
        m_parent->child_destroyed(child);
}

// 0x483b10
void Panel::delete_children()
{
    Panel *child;
    while ((child = m_children.GetFirst()) != NULL)
        delete child;
}

// 0x483b40
void Panel::draw()
{
    ui::DrawContext context(m_renderArea);
    context.SetClip(get_rect());
    draw_background(context);
}

// 0x483c00
void Panel::draw_background(ui::DrawContext &context)
{
    m_background.pointer->Draw(&context, get_rect());
}

// 0x483c50
MouseState Panel::fill_mouse_state(HWND window, WPARAM wParam, LPARAM lParam, bool toClient)
{
    POINT point;
    point.x = (short)LOWORD(lParam);
    point.y = (short)HIWORD(lParam);
    if (toClient)
        ScreenToClient(window, &point);
    g_game->draw_system->ToScreenPoint(&point);
    MouseState state;
    state.position.x = point.x;
    state.position.y = point.y;
    state.control = (wParam & MK_CONTROL) > 0;
    state.shift = (wParam & MK_SHIFT) > 0;
    state.leftButton = (wParam & MK_LBUTTON) > 0;
    state.rightButton = (wParam & MK_RBUTTON) > 0;
    return state;
}

// 0x483cf0
ref_ptr<Palette> *Panel::find_palette()
{
    for (Panel *panel = this; panel != NULL; panel = panel->m_parent) {
        if (panel->m_palette.pointer != NULL)
            return &panel->m_palette.pointer->m_palette;
    }
    // The panel system keeps the game's palette as a RefCounted.
    return reinterpret_cast<ref_ptr<Palette> *>(&g_panelSystem->unk_0x0);
}

// 0x483d10
ui::Position Panel::get_area_size() const
{
    const Panel *root = this;
    while (root != NULL && root->m_parent != NULL)
        root = root->m_parent;
    ui::Position size;
    size.x = root->m_rect.width;
    size.y = root->m_rect.height;
    return size;
}

// 0x483d40
Panel *Panel::get_child_at(const ui::Position &point)
{
    for (Panel *child = m_children.GetLast(); child != NULL; child = m_children.GetPrevious(child)) {
        Panel *found;
        if (child->m_visible && (found = child->get_child_at(point)) != NULL)
            return found;
    }
    if (is_inside(point.x, point.y, true))
        return this;
    return NULL;
}

// 0x483db0
Panel *Panel::get_child_under_mouse()
{
    if (!m_visible)
        return NULL;
    return get_child_at(get_screen()->m_mousePosition);
}

// 0x483dd0
bool Panel::get_focus()
{
    return m_hasFocus;
}

// 0x483de0
PanelHelp &Panel::get_help()
{
    return m_help;
}

// 0x483df0
bool Panel::get_help_info(PanelHelp &help, int x, int y)
{
    if (m_visible && is_inside(x, y, true)) {
        for (Panel *child = m_children.GetLast(); child != NULL; child = m_children.GetPrevious(child)) {
            if (child->get_help_info(help, x, y))
                return true;
        }
        if (m_help.text.Length() != 0) {
            help.text = m_help.text;
            help.id = m_help.id;
            return true;
        }
    }
    return false;
}

// 0x483e80
ScreenPanel *Panel::get_screen()
{
    Panel *root = this;
    while (root != NULL && root->m_parent != NULL)
        root = root->m_parent;
    return dynamic_cast<ScreenPanel *>(root);
}

// 0x483eb0
ui::Position Panel::get_screen_size()
{
    return g_game->draw_system->getClientSize();
}

// 0x483ed0
int Panel::get_string(int id, char *buffer, int size)
{
    g_game->get_string(id, buffer, size);
    return buffer != NULL;
}

// 0x483f00
const char *Panel::get_text(int id)
{
    return g_game->getStringText(id);
}

// 0x483f10
int Panel::handleMouseWheel(const MouseWheel &wheel)
{
    for (Panel *child = m_children.GetLast(); child != NULL; child = m_children.GetPrevious(child)) {
        if (child->is_inside(wheel.state.position.x, wheel.state.position.y, true) && child->m_visible &&
            child->handleMouseWheel(wheel))
            return 1;
    }
    return mouseWheelAction(wheel);
}

// 0x483f80
int Panel::handle_char(int key, short count)
{
    if (!m_hasFocus)
        return 0;
    for (Panel *child = m_children.GetLast(); child != NULL; child = m_children.GetPrevious(child)) {
        int handled = child->handle_char(key, count);
        if (handled)
            return handled;
    }
    return char_action(key, count);
}

// 0x483ff0
// Tab and Shift-Tab move the focus along the tab order.
int Panel::handle_key_down(int key, short count, int alt, int control, int shift)
{
    if (m_hasFocus) {
        for (Panel *child = m_children.GetLast(); child != NULL; child = m_children.GetPrevious(child)) {
            int handled = child->handle_key_down(key, count, alt, control, shift);
            if (handled)
                return handled;
        }
        int handled = key_down_action(key, count, alt, control, shift);
        if (handled)
            return handled;
        if (alt == 0 && control == 0 && key == VK_TAB && m_tabStop && m_parent != NULL) {
            Panel *next = shift ? m_tabPrevious : m_tabNext;
            if (next != NULL) {
                m_parent->set_focus_child(next);
                return 1;
            }
        }
    }
    return 0;
}

// 0x4840b0
// A double click the panel does nothing with is a click.
int Panel::handle_mouse_dbl_click(unsigned char button, int x, int y, int control, int shift)
{
    if (!m_visible || !m_enabled)
        return 0;
    if (!m_mouseCaptured) {
        if (!is_inside(x, y, true))
            return 0;
        for (Panel *child = m_children.GetLast(); child != NULL; child = m_children.GetPrevious(child)) {
            int handled = child->handle_mouse_dbl_click(button, x, y, control, shift);
            if (handled)
                return handled;
        }
    }
    if (!m_handleMouseInput)
        return 0;
    int handled;
    if (button == 1)
        handled = mouse_left_dbl_click_action(x, y, control, shift);
    else if (button == 2)
        handled = mouse_right_dbl_click_action(x, y, control, shift);
    else
        return handle_mouse_down(button, x, y, control, shift);
    if (handled)
        return handled;
    return handle_mouse_down(button, x, y, control, shift);
}

// 0x4841a0
// Remembers the button, where and when it went down; a tab stop pressed with
// the left button takes the focus (the button of the last press decides).
int Panel::handle_mouse_down(unsigned char button, int x, int y, int control, int shift)
{
    if (!m_visible)
        return 0;
    if (!m_enabled)
        return 0;
    if (!m_mouseCaptured) {
        if (!is_inside(x, y, true))
            return 0;
        for (Panel *child = m_children.GetLast(); child != NULL; child = m_children.GetPrevious(child)) {
            int handled = child->handle_mouse_down(button, x, y, control, shift);
            if (handled)
                return handled;
        }
        if (!m_handleMouseInput)
            return 0;
        if (m_tabStop && m_parent != NULL && m_mouseButton == 1)
            m_parent->set_focus_child(this);
    }
    m_mouseButton = button;
    m_mouseDownControl = control != 0;
    m_mouseDownPosition.x = x;
    m_mouseDownPosition.y = y;
    m_mouseDownShift = shift != 0;
    m_mouseDownTime = TimeSystem::GetMilliseconds();
    m_mouseAction = 1;
    if (!m_handleMouseInput)
        return 0;
    if (m_mouseButton == 1)
        return mouse_left_down_action(x, y, control, shift);
    if (m_mouseButton == 2)
        return mouse_right_down_action(x, y, control, shift);
    return 0;
}

// 0x4842d0
// The panel under the mouse gives the pointer its cursor.
int Panel::handle_mouse_move(int x, int y, int control, int shift)
{
    if (m_visible && m_enabled) {
        if (!m_mouseCaptured) {
            if (is_inside(x, y, true)) {
                g_mousePointer->setCursor(m_cursor);
                for (Panel *child = m_children.GetLast(); child != NULL; child = m_children.GetPrevious(child)) {
                    int handled = child->handle_mouse_move(x, y, control, shift);
                    if (handled)
                        return handled;
                }
                g_mousePointer->refresh();
                if (m_handleMouseInput)
                    return mouse_move_action(x, y, control, shift);
            }
        }
        else if (m_handleMouseInput) {
            m_mouseAction = 3;
            if (m_mouseButton == 1) {
                mouse_left_move_action(x, y, control, shift);
                return 1;
            }
            if (m_mouseButton == 2) {
                mouse_right_move_action(x, y, control, shift);
                return 1;
            }
            mouse_move_action(x, y, control, shift);
            return 1;
        }
    }
    return 0;
}

// 0x484480
int Panel::handle_mouse_up(unsigned char button, int x, int y, int control, int shift)
{
    if (m_visible && m_enabled) {
        if (!m_mouseCaptured) {
            if (is_inside(x, y, true)) {
                for (Panel *child = m_children.GetLast(); child != NULL; child = m_children.GetPrevious(child)) {
                    int handled = child->handle_mouse_up(button, x, y, control, shift);
                    if (handled)
                        return handled;
                }
            }
        }
        else if (m_handleMouseInput) {
            int handled;
            if (m_mouseButton == 1)
                handled = mouse_left_up_action(x, y, control, shift);
            else
                handled = mouse_right_up_action(x, y, control, shift);
            if (!handled) {
                if (button == m_mouseButton) {
                    m_mouseButton = 0;
                    m_mouseAction = 0;
                }
                return 1;
            }
        }
    }
    return 0;
}

// 0x484550
int Panel::handle_mouse_xbutton(UINT message, WPARAM wParam, LPARAM lParam)
{
    if (!m_hasFocus)
        return 0;
    for (Panel *child = m_children.GetLast(); child != NULL; child = m_children.GetPrevious(child)) {
        int handled = child->handle_mouse_xbutton(message, wParam, lParam);
        if (handled)
            return handled;
    }
    return mouse_xbutton_action(message, wParam, lParam);
}

// 0x4845d0
// With PANELDEBUG, an outline is drawn around each panel.
int Panel::handle_paint()
{
    if (m_renderArea != NULL && m_visible && !IsIconic(m_renderArea->m_window)) {
        ref_ptr<Palette> *palette;
        if (m_palette.pointer != NULL)
            palette = &m_palette.pointer->m_palette;
        else
            palette = &g_game->draw_system->m_palette;
        ScopedPalette paletteScope(g_game->draw_system, *palette);
        ClipRect clipScope(m_renderArea, get_rect());
        draw();
        if (GetDebugOutlines()) {
            ui::DrawContext context(m_renderArea);
            context.DrawRect(get_rect(), ui::Color(0x80ffffff, false), 1);
        }
        if (m_paintChildren) {
            for (Panel *child = m_children.GetFirst(); child != NULL; child = m_children.GetNext(child))
                child->handle_paint();
        }
    }
    return 0;
}

// 0x4847b0
void Panel::handle_reactivate()
{
    for (Panel *child = m_children.GetFirst(); child != NULL; child = m_children.GetNext(child))
        child->handle_reactivate();
}

// 0x4847e0
int Panel::handle_update()
{
    if (m_visible && m_mouseAction == 1 &&
        (int)(TimeSystem::GetMilliseconds() - m_mouseDownTime) >= m_mouseHoldInterval) {
        m_mouseAction = 2;
        if (m_mouseButton == 1)
            mouse_left_hold_action(m_mouseDownPosition.x, m_mouseDownPosition.y, m_mouseDownControl,
                                   m_mouseDownShift);
        else
            mouse_right_hold_action(m_mouseDownPosition.x, m_mouseDownPosition.y, m_mouseDownControl,
                                    m_mouseDownShift);
    }
    for (Panel *child = m_children.GetLast(); child != NULL; child = m_children.GetPrevious(child)) {
        int handled = child->handle_update();
        if (handled)
            return handled;
    }
    return 0;
}

// 0x484870
bool Panel::is_inside(int x, int y, bool needInput)
{
    if (!m_visible || (!m_handleMouseInput && needInput))
        return false;
    ui::Rect rect = get_rect();
    return x >= rect.x && y >= rect.y && x < rect.x + rect.width && y < rect.y + rect.height;
}

// 0x4848d0
bool Panel::is_mouse_captured()
{
    return m_mouseCaptured;
}

// 0x4848e0
void Panel::load_palette(const ResourceName &name)
{
    m_palette = PaletteResource::Load(name);
}

// 0x4849a0
void Panel::move_to_bottom()
{
    if (m_parent != NULL) {
        m_parent->m_children.Remove(this);
        m_parent->m_children.InsertHead(this);
    }
}

// 0x4849d0
void Panel::move_to_top()
{
    if (m_parent != NULL) {
        m_parent->m_children.Remove(this);
        m_parent->m_children.Append(this);
    }
}

// 0x484a00
void Panel::parent_resized(const ui::Rect &area)
{
    adjust_position();
    for (Panel *child = m_children.GetFirst(); child != NULL; child = m_children.GetNext(child))
        child->parent_resized(area);
}

// 0x484a40
bool Panel::pick_help_info(int x, int y, int *text, int *page, int *option, int *id, char *text2, int size)
{
    if (!is_inside(x, y, true))
        return false;
    *text = 0;
    *page = 0;
    *id = -2;
    if (text2 != NULL)
        *text2 = '\0';
    return true;
}

// 0x484a90
void Panel::pop_focus(Panel *child)
{
    m_focusChain.Remove(child);
    child->m_inFocusChain = false;
    Panel *first = m_focusChain.GetFirst();
    if (m_hasFocus) {
        child->set_focus(false);
        if (first != NULL)
            first->set_focus(true);
    }
}

// 0x484af0
void Panel::push_focus(Panel *child)
{
    Panel *first;
    if (child != NULL && (first = m_focusChain.GetFirst()) != child) {
        if (child->m_inFocusChain) {
            m_focusChain.Remove(child);
            child->m_inFocusChain = false;
            child->set_focus(false);
        }
        if (first != NULL && m_hasFocus)
            first->set_focus(false);
        m_focusChain.InsertHead(child);
        child->m_inFocusChain = true;
        if (m_hasFocus)
            child->set_focus(true);
    }
}

// 0x484b80
void Panel::release_mouse()
{
    if (m_mouseCaptured) {
        if (get_screen()->get_mouse_panel() == this) {
            get_screen()->set_mouse_panel(NULL);
            ReleaseCapture();
        }
        m_mouseCaptured = false;
    }
}

// 0x484bc0
void Panel::set_fixed_position(const ui::Rect &rect)
{
    m_position = PanelPosition(rect);
    adjust_position();
}

// 0x484c30
// The panels of the chain of focus follow, the first of each chain.
// The flag is a byte, not a bool (0.903): the executable
// compares it as it is, stores it normalised (setne) and hands it to
// on_focus unchanged, so on_focus takes the byte too. 0.903: in the loop the
// executable compares the normalised flag with the next panel's as ints,
// this build the bytes; the same result (m_hasFocus is a bool). Layout only.
void Panel::set_focus(unsigned char focused)
{
    Panel *panel = this;
    while (focused != panel->m_hasFocus) {
        panel->m_hasFocus = focused;
        panel->on_focus(focused);
        Panel *next = panel->m_focusChain.GetFirst();
        if (next == NULL)
            return;
        focused = panel->m_hasFocus;
        panel = next;
    }
}

// 0x484c90
// Giving the focus to the child that has it already drops the rest of the
// chain behind it.
void Panel::set_focus_child(Panel *child)
{
    Panel *first = m_focusChain.GetFirst();
    if (child == NULL || first != child) {
        if (first != NULL) {
            if (m_hasFocus)
                first->set_focus(false);
            do {
                first->m_inFocusChain = false;
                m_focusChain.Remove(first);
                first = m_focusChain.GetFirst();
            } while (first != NULL);
        }
        if (child != NULL) {
            m_focusChain.InsertHead(child);
            child->m_inFocusChain = true;
            if (m_hasFocus)
                child->set_focus(m_hasFocus);
        }
    }
    else {
        Panel *next = m_focusChain.GetNext(first);
        while (next != NULL) {
            Panel *after = m_focusChain.GetNext(next);
            next->m_inFocusChain = false;
            m_focusChain.Remove(next);
            next = after;
        }
    }
}

// 0x484d60
void Panel::set_help_info(PanelHelp help)
{
    m_help.text = std::move(help.text);
    m_help.id = help.id;
}

// 0x484df0
void Panel::set_name(const char *name)
{
    g_panelSystem->m_panels.Remove(this);
    m_name = name;
    g_panelSystem->m_panels.Insert(this);
}

// 0x484e30
void Panel::set_position(const ui::Position &position)
{
    set_rect(ui::Rect(position.x, position.y, m_rect.width, m_rect.height));
}

// 0x484e70
void Panel::set_positioning(const PanelPosition &position)
{
    m_position = position;
    adjust_position();
}

// 0x484e90
void Panel::set_rect(const ui::Rect &rect)
{
    m_rect = rect;
}

// 0x484eb0
void Panel::set_size(const ui::Position &size)
{
    set_rect(ui::Rect(m_rect.x, m_rect.y, size.x, size.y));
}

// 0x484ef0
// Exact: the count an int, made a short by the call
// (a short local, or a cast at the call, extends it first).
void Panel::set_tab_order(const std::vector<Panel *> &panels)
{
    int count = (int)panels.size();
    if (count == 0)
        set_tab_order((Panel **)NULL, 0);
    else
        set_tab_order(const_cast<Panel **>(panels.data()), count);
}

// 0x484f20
void Panel::set_visible(int visible)
{
    if (m_visible != visible) {
        m_visible = visible;
        if (!visible) {
            release_mouse();
            return;
        }
        m_paintChildren = 1;
    }
}

// 0x484f50
void Panel::set_design_position(int x, int y, int width, int height)
{
    ui::Rect rect(x, y, width, height);
    if (m_parent != NULL && m_parent->scales_children())
        rect = static_cast<StyledPanel *>(m_parent)->scale_rect(rect);
    set_fixed_position(rect);
}

// 0x484fd0
// Each panel of the list is a tab stop between its neighbours, the last
// one's next being the first.
void Panel::set_tab_order(Panel **panels, short count)
{
    for (int i = 0; i < count; i++) {
        Panel *previous = i == 0 ? panels[count - 1] : panels[i - 1];
        Panel *next = i == count - 1 ? panels[0] : panels[i + 1];
        panels[i]->set_tab_order(previous, next);
    }
}

// 0x485020
void Panel::set_tab_order(Panel *previous, Panel *next)
{
    m_tabPrevious = previous;
    m_tabNext = next;
    m_tabStop = 1;
}

// 0x485040
// A message of the mouse goes to the panel that has the mouse, or the one
// that has the keyboard, or the topmost modal panel, or this one; a key to
// the panel that has the keyboard, or the topmost modal panel, or this one.
// Only messages of the panel's own window count, and only while the panel
// system takes input. What the mouse's cases leave (WM_XBUTTONDBLCLK) falls
// through to the keys'.
LRESULT Panel::wnd_proc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (!m_visible)
        return 0;
    switch (message) {
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
    case WM_MBUTTONDBLCLK:
    case WM_MOUSEWHEEL:
    case WM_XBUTTONDOWN:
    case WM_XBUTTONUP:
    case WM_XBUTTONDBLCLK: {
        if (window != m_renderArea->m_window || !g_panelSystem->inputEnabled())
            return 0;
        Panel *target;
        if (get_screen()->get_mouse_panel() != NULL)
            target = get_screen()->get_mouse_panel();
        else if (get_screen()->get_keyboard_panel() != NULL)
            target = get_screen()->get_keyboard_panel();
        else if (get_screen()->get_dialog() != NULL)
            target = get_screen()->get_dialog();
        else
            target = this;
        MouseState state = fill_mouse_state(window, wParam, lParam, false);
        m_mousePosition = state.position;
        switch (message) {
        case WM_MOUSEMOVE:
            return target->handle_mouse_move(state.position.x, state.position.y, state.control, state.shift);
        case WM_LBUTTONDOWN:
            return target->handle_mouse_down(1, state.position.x, state.position.y, state.control, state.shift);
        case WM_LBUTTONUP:
            return target->handle_mouse_up(1, state.position.x, state.position.y, state.control, state.shift);
        case WM_LBUTTONDBLCLK:
            return target->handle_mouse_dbl_click(1, state.position.x, state.position.y, state.control,
                                                  state.shift);
        case WM_RBUTTONDOWN:
            return target->handle_mouse_down(2, state.position.x, state.position.y, state.control, state.shift);
        case WM_RBUTTONUP:
            return target->handle_mouse_up(2, state.position.x, state.position.y, state.control, state.shift);
        case WM_RBUTTONDBLCLK:
            return target->handle_mouse_dbl_click(2, state.position.x, state.position.y, state.control,
                                                  state.shift);
        case WM_MBUTTONDOWN:
            return target->handle_mouse_down(3, state.position.x, state.position.y, state.control, state.shift);
        case WM_MBUTTONUP:
            return target->handle_mouse_up(3, state.position.x, state.position.y, state.control, state.shift);
        case WM_MBUTTONDBLCLK:
            return target->handle_mouse_dbl_click(3, state.position.x, state.position.y, state.control,
                                                  state.shift);
        case WM_MOUSEWHEEL: {
            state = fill_mouse_state(window, wParam, lParam, true);
            MouseWheel wheel;
            wheel.state = fill_mouse_state(window, wParam, lParam, true);
            wheel.notches = GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA;
            return target->handleMouseWheel(wheel);
        }
        case WM_XBUTTONDOWN:
        case WM_XBUTTONUP:
            return target->handle_mouse_xbutton(message, wParam, lParam);
        }
    }
    case WM_KEYDOWN:
    case WM_CHAR:
    case WM_SYSKEYDOWN: {
        if (window != m_renderArea->m_window || !g_panelSystem->inputEnabled())
            return 0;
        Panel *target = this;
        if (get_screen()->get_keyboard_panel() != NULL)
            target = get_screen()->get_keyboard_panel();
        else if (get_screen()->get_dialog() != NULL)
            target = get_screen()->get_dialog();
        if (message != WM_KEYDOWN && message != WM_SYSKEYDOWN)
            return target->handle_char(wParam, lParam);
        SHORT alt = GetKeyState(VK_MENU);
        SHORT control = GetKeyState(VK_CONTROL);
        SHORT shift = GetKeyState(VK_SHIFT);
        return target->handle_key_down(wParam, lParam, alt < 0, control < 0, shift < 0);
    }
    }
    for (Panel *child = m_children.GetLast(); child != NULL; child = m_children.GetPrevious(child)) {
        LRESULT handled = child->wnd_proc(window, message, wParam, lParam);
        if (handled)
            return handled;
    }
    switch (message) {
    case WM_COMMAND:
        return handle_command(wParam, lParam);
    case WM_TIMER:
        return handle_timer_command(wParam, lParam);
    case WM_HSCROLL:
    case WM_VSCROLL:
        return handle_scroll(LOWORD(wParam), HIWORD(wParam));
    case WM_USER:
        return handle_user_command(wParam, lParam);
    }
    return 0;
}
