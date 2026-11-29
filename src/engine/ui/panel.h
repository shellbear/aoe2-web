// panel.h: a panel of the interface (Panel, by RTTI), the base of every
// screen, dialog, button, label and list. A panel has a rectangle in the
// window, a parent and children drawn over it, and handles the window's
// messages: the input goes to the panel that holds the mouse, has the
// keyboard, or is under the pointer, the topmost child first.
//
// Original path: engine/ui/panel.h is provisional; the file of its functions
// is engine/ui/panel.cpp. The class is the TPanel of the original Age of
// Empires reworked: the same handlers and actions, the same mouse hold and
// tab order, kept in Strings, intrusive lists and handles. The names are
// ours: the handlers and actions are named as TPanel's were (snake_case,
// like the rest of the old engine's code in this tree), the members after
// what they hold. The order of the decorated names in panel.cpp fits most of
// them; where it does not, panel.cpp says so.
//
// Every panel is in the panel system's tree, by its name (panelsystem.h),
// from its constructor to its destructor. A panel is a HandleObject: the
// positions of other panels and the screens keep handles to it.

#pragma once

#include <stddef.h>

#include <utility>
#include <vector>

#include <windows.h>

#include "engine/core/handleobject.h"
#include "engine/core/intrusivelist.h"
#include "engine/core/intrusivetree.h"
#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"
#include "engine/ui/drawable.h"
#include "engine/ui/panelposition.h"

class Cursor;
class TDrawArea;
class PaletteResource;
class Palette;
class ScreenPanel;
class ResourceName;
namespace ui {
// The drawing context of the interface (engine/ui/drawcontext.h).
class DrawContext;
}

// The state of the mouse a message gives: where the pointer is, in the
// window, and which keys and buttons are down. 12 bytes.
struct MouseState {
    ui::Position position;          // +0x0
    bool control;                   // +0x8, MK_CONTROL
    bool shift;                     // +0x9, MK_SHIFT
    bool leftButton;                // +0xa, MK_LBUTTON
    bool rightButton;               // +0xb, MK_RBUTTON
};

// A turn of the mouse wheel, in notches (WHEEL_DELTA), and the state of the
// mouse. 16 bytes.
struct MouseWheel {
    MouseState state;               // +0x0
    short notches;                  // +0xc
};

// A text a panel shows when asked for its help, and its number. 16 bytes.
struct PanelHelp {
    PanelHelp() : id(-1) {}
    // A text copied in (String's copy assignment, 0x432970) and a number:
    // the screens build a String, then this, then copy it into the panel.
    // By value and moved, the copies the
    // executable makes are lost (main menu's addButton 0.857).
    PanelHelp(const String &text, int id)
    {
        this->text = text;
        this->id = id;
    }
    // A text and a number. Inline: the callers expand it, but for the game
    // screen's constructor, which runs out of its budget for inlining and
    // calls the copy the compiler kept (0x66ef00).
    PanelHelp(const char *text, int id) : text(text), id(id) {}
    // A text moved in (its three words copied, the temporary cleared): the
    // form the achievements screen's tabs have.
    struct MovedText {};
    PanelHelp(String text, int id, MovedText) : text(std::move(text)), id(id) {}

    // The text (taken) and the number set (0x7137f0, in
    // game/ui/tribepanelinven.cpp, its one user).
    void set(String text, int id);

    String text;                    // +0x0
    int id;                         // +0xc, -1 for none
};

class Panel : public HandleObject {
public:
    // A panel of a name (null for none, which a panel can be given later),
    // a child of `parent` when that is not null (and then drawn last, on
    // top of the others), drawing into the render area. Every panel is
    // added to the panel system.
    Panel(const char *name, Panel *parent, TDrawArea *renderArea, const PanelPosition &position); // 0x482b10
    // An unnamed child drawing into its parent's area.
    Panel(Panel *parent, const PanelPosition &position);                                          // 0x482aa0
    // Takes the panel out of the panel system, deletes its children, and
    // out of its parent and its screen: a panel the screen kept for the
    // mouse or the keyboard is forgotten, and the parent's next panel of
    // the focus gets it.
    virtual ~Panel();                                                       // slot 0, 0x482ee0

    // The rectangle in the window, as it is: set_rect only stores it.
    virtual void set_rect(const ui::Rect &rect);                            // slot 1, 0x484e90
    // Places the panel at a fixed rectangle in its parent, and moves it
    // there.
    virtual void set_fixed_position(const ui::Rect &rect);                  // slot 2, 0x484bc0
    // Whether a point of the window is in the panel: never while it is not
    // visible, nor, with `needInput`, while it takes no mouse input.
    virtual bool is_inside(int x, int y, bool needInput);                   // slot 3, 0x484870
    // Shows or hides the panel; hiding it lets go of the mouse.
    virtual void set_visible(int visible);                                  // slot 4, 0x484f20
    // The panels Tab and Shift-Tab move to: around a list of panels, or
    // the two given; the panel then is a tab stop.
    virtual void set_tab_order(Panel **panels, short count);                // slot 6, 0x484fd0
    virtual void set_tab_order(Panel *previous, Panel *next);               // slot 5, 0x485020
    // Whether the mouse may press the panel.
    virtual void set_enabled(bool enabled) { m_enabled = enabled; }         // slot 7, 0x477440
    virtual TDrawArea *get_render_area() { return m_renderArea; }           // slot 8, 0x477430
    // The help of the topmost child under a point, or the panel's own.
    virtual bool get_help_info(PanelHelp &help, int x, int y);              // slot 9, 0x483df0
    virtual void vfunc_10() {}                                              // slot 10, 0x44a090 (folded)
    // The game was activated again: tells the children.
    virtual void handle_reactivate();                                       // slot 11, 0x4847b0
    // What the old help asked of a panel under a point: no text (-2), no
    // page. The game's views and panels answer it; the inventory panel also
    // gives the help's option (*option) there. `text2` is a buffer of a text
    // of its own (the game screen's help text, +0xdc0), which they empty;
    // its size is read by none of them (the executable's ret 0x20 counts
    // eight).
    virtual bool pick_help_info(int x, int y, int *text, int *page, int *option, int *id, char *text2,
                                int size);                                   // slot 12, 0x484a40
    // Whether the panel scales the rectangles of its children (a
    // StyledPanel can).
    virtual bool scales_children() { return false; }                        // slot 13, 0x428c50 (folded)
    // Places the panel at a fixed rectangle given in its parent's units,
    // which the parent scales when it scales its children.
    virtual void set_design_position(int x, int y, int width, int height);  // slot 14, 0x484f50
    // Draws the panel: makes a context of the render area, clipped to the
    // panel, and draws the background in it.
    virtual void draw();                                                    // slot 15, 0x483b40
    virtual void draw_background(ui::DrawContext &context);                     // slot 16, 0x483c00
    // The work of a frame: a mouse button held long enough is held, and
    // the children do theirs; the first that answers ends it.
    virtual int handle_update();                                            // slot 17, 0x4847e0
    // The window's messages: the keys go to the screen's keyboard panel or
    // modal panel, the mouse to the screen's mouse panel; the rest to the
    // children, then to the commands, timers and scrolling.
    virtual LRESULT wnd_proc(HWND window, UINT message, WPARAM wParam, LPARAM lParam); // slot 18, 0x485040
    // The area of the screen changed: the panel and its children work
    // their rectangles out again.
    virtual void parent_resized(const ui::Rect &area);                      // slot 19, 0x484a00
    // Paints the panel and its children into the render area, with the
    // palette of the panel.
    virtual int handle_paint();                                             // slot 20, 0x4845d0
    virtual int handle_key_down(int key, short count, int alt, int control, int shift); // slot 21, 0x483ff0
    virtual int handle_char(int key, short count);                          // slot 22, 0x483f80
    virtual int handle_command(WPARAM wParam, LPARAM lParam) { return 0; }  // slot 23, 0x4773c0 (folded)
    // Out of line (engine/ui/buttoncontrolpanel.cpp): the game's screen
    // jumps to it.
    virtual int handle_user_command(WPARAM wParam, LPARAM lParam);          // slot 24, 0x4773c0
    virtual int handle_timer_command(WPARAM wParam, LPARAM lParam) { return 0; } // slot 25, 0x4773c0
    virtual int handle_scroll(int code, int position) { return 0; }         // slot 26, 0x4773c0
    virtual int handle_mouse_down(unsigned char button, int x, int y, int control, int shift); // slot 27, 0x4841a0
    virtual int handle_mouse_move(int x, int y, int control, int shift);    // slot 28, 0x4842d0
    virtual int handle_mouse_up(unsigned char button, int x, int y, int control, int shift); // slot 29, 0x484480
    virtual int handle_mouse_dbl_click(unsigned char button, int x, int y, int control, int shift); // slot 30, 0x4840b0
    virtual int handleMouseWheel(const MouseWheel &wheel);                  // slot 31, 0x483f10
    virtual int mouseWheelAction(const MouseWheel &wheel) { return 0; }     // slot 32, 0x431a20 (folded)
    // The extra buttons of the mouse (WM_XBUTTONDOWN, WM_XBUTTONUP).
    virtual int handle_mouse_xbutton(UINT message, WPARAM wParam, LPARAM lParam); // slot 33, 0x484550
    virtual int mouse_xbutton_action(UINT message, WPARAM wParam, LPARAM lParam) { return 0; } // slot 34, 0x4773b0
    // What a panel does with the mouse: each returns whether it did
    // something (0x4773a0, folded).
    virtual int mouse_move_action(int x, int y, int control, int shift) { return 0; }            // slot 35
    virtual int mouse_left_down_action(int x, int y, int control, int shift) { return 0; }       // slot 36
    virtual int mouse_left_hold_action(int x, int y, int control, int shift) { return 0; }       // slot 37
    virtual int mouse_left_move_action(int x, int y, int control, int shift) { return 0; }       // slot 38
    virtual int mouse_left_up_action(int x, int y, int control, int shift) { return 0; }         // slot 39
    virtual int mouse_left_dbl_click_action(int x, int y, int control, int shift) { return 0; }  // slot 40
    virtual int mouse_right_down_action(int x, int y, int control, int shift) { return 0; }      // slot 41
    virtual int mouse_right_hold_action(int x, int y, int control, int shift) { return 0; }      // slot 42
    virtual int mouse_right_move_action(int x, int y, int control, int shift) { return 0; }      // slot 43
    virtual int mouse_right_up_action(int x, int y, int control, int shift) { return 0; }        // slot 44
    virtual int mouse_right_dbl_click_action(int x, int y, int control, int shift) { return 0; } // slot 45
    virtual int key_down_action(int key, short count, int alt, int control, int shift) { return 0; } // slot 46, 0x4773d0
    virtual int char_action(int key, short count) { return 0; }             // slot 47, 0x4773c0
    // The panel got or lost the focus.
    virtual void on_focus(unsigned char focused) {}                             // slot 48, 0x43a3d0 (folded)
    // What a child did (a button pressed, an item chosen): the parent hears
    // of it, and passes it up when it has nothing to do with it.
    virtual int action(Panel *from, int action, unsigned int value1, unsigned int value2); // slot 49, 0x4839c0
    // A child is being destroyed: passed up to the screen.
    virtual void child_destroyed(Panel *child);                             // slot 50, 0x483af0
    virtual void object_deleted(int unk) {}                                       // slot 51, 0x43a3d0 (folded)

    // Finds where the panel's rectangle is now, and when it moved, moves it
    // and lets the children find theirs.
    void adjust_position();                                                 // 0x4839e0
    // Takes the mouse for the panel, unless another panel of the screen has
    // it.
    bool capture_mouse();                                                   // 0x483a80
    // Deletes every child.
    void delete_children();                                                 // 0x483b10
    // The state of the mouse a message gives, in the window when `toClient`.
    MouseState fill_mouse_state(HWND window, WPARAM wParam, LPARAM lParam, bool toClient); // 0x483c50
    // The palette the panel is drawn with: its own, or its nearest
    // ancestor's, or the panel system's.
    ref_ptr<Palette> *find_palette();                                       // 0x483cf0
    // The size of the root's rectangle.
    ui::Position get_area_size() const;                                     // 0x483d10
    // The deepest visible child under a point, or the panel itself, or null.
    Panel *get_child_at(const ui::Position &point);                         // 0x483d40
    // The deepest child under the mouse.
    Panel *get_child_under_mouse();                                         // 0x483db0
    bool get_focus();                                                       // 0x483dd0
    PanelHelp &get_help();                                                  // 0x483de0
    // The screen the panel is on: its root, when that is a screen.
    ScreenPanel *get_screen();                                              // 0x483e80
    // The size of the area the screens are drawn in.
    ui::Position get_screen_size();                                         // 0x483eb0
    // A text of the game's string tables, into a buffer, and as a pointer.
    int get_string(int id, char *buffer, int size);                         // 0x483ed0
    const char *get_text(int id);                                           // 0x483f00
    // Whether PANELDEBUG asks for outlines around the panels.
    static bool GetDebugOutlines();                                         // 0x4833b0
    bool is_mouse_captured();                                               // 0x4848d0
    // Gives the panel a palette of its own.
    void load_palette(const ResourceName &name);                                   // 0x4848e0
    // Moves the panel under or over its brothers.
    void move_to_bottom();                                                  // 0x4849a0
    void move_to_top();                                                     // 0x4849d0
    // Takes a child out of the panel's chain of focus, and puts one at its
    // head.
    void pop_focus(Panel *child);                                           // 0x484a90
    void push_focus(Panel *child);                                          // 0x484af0
    // Lets go of the mouse, when the panel has it.
    void release_mouse();                                                   // 0x484b80
    // Gives the panel the focus or takes it away, and so to the panels of
    // its chain of focus.
    void set_focus(unsigned char focused);                                           // 0x484c30
    // Makes `child` the one panel of the chain of focus (null for none).
    void set_focus_child(Panel *child);                                     // 0x484c90
    void set_help_info(PanelHelp help);                                     // 0x484d60
    // Renames the panel, which moves it in the panel system's tree.
    void set_name(const char *name);                                        // 0x484df0
    // Moves the panel, keeping its size; and resizes it, keeping its corner.
    void set_position(const ui::Position &position);                        // 0x484e30
    // Places the panel and moves it.
    void set_positioning(const PanelPosition &position);                    // 0x484e70
    void set_size(const ui::Position &size);                                // 0x484eb0
    void set_tab_order(const std::vector<Panel *> &panels);                 // 0x484ef0

    // The rectangle, as a copy.
    ui::Rect get_rect() const { return m_rect; }

    TDrawArea *m_renderArea;                        // +0xc
    Panel *m_parent;                                // +0x10
    Panel *m_tabPrevious;                           // +0x14
    Panel *m_tabNext;                               // +0x18
    int m_visible;                                  // +0x1c, 1
    int m_tabStop;                                  // +0x20
    int m_handleMouseInput;                         // +0x24, 1
    // +0x28, 1: set_visible sets it when the panel is shown; while it is
    // clear the children are not painted.
    int m_paintChildren;
    ui::Position m_mousePosition;                   // +0x2c, where the window procedure last saw the mouse
    int m_mouseHoldInterval;                        // +0x34, 250 ms
    ui::Position m_mouseDownPosition;               // +0x38
    bool m_mouseDownControl;                        // +0x40
    bool m_mouseDownShift;                          // +0x41
    DWORD m_mouseDownTime;                          // +0x44
    // +0x48: 0, then 1 when a button went down, 2 once it is held, 3 while
    // the mouse moves with it.
    int m_mouseAction;
    int m_mouseButton;                              // +0x4c, the button down: 1 left, 2 right, 3 middle
    ref_ptr<ui::Drawable> m_background;             // +0x50, the null drawable at first
    ref_ptr<PaletteResource> m_palette;             // +0x54, null for the parent's
    String m_name;                                  // +0x58
    PanelPosition m_position;                       // +0x64
    ui::Rect m_rect;                                // +0xb8, in the window
    bool m_hasFocus;                                // +0xc8
    bool m_enabled;                                 // +0xc9, true
    bool m_mouseCaptured;                           // +0xca
    PanelHelp m_rolloverHelp;                       // +0xcc, the text StyledPanel shows for the panel under the mouse
    PanelHelp m_help;                               // +0xdc, empty
    ref_ptr<Cursor> m_cursor;                       // +0xec, the mouse cursor over the panel
    IntrusiveListLink<Panel> m_childLink;           // +0xf0, in m_parent->m_children
    IntrusiveList<Panel, &Panel::m_childLink> m_children; // +0xf8, drawn first to last
    bool m_modal;                                   // +0x100, while in the screen's modal panels
    IntrusiveListLink<Panel> m_modalLink;           // +0x104, in ScreenPanel::m_modalPanels
    IntrusiveTreeLink m_panelSystemLink;            // +0x10c, in PanelSystem::m_panels
    bool m_inFocusChain;                            // +0x11c, while in m_parent->m_focusChain
    IntrusiveListLink<Panel> m_focusLink;           // +0x120, in m_parent->m_focusChain
    // +0x128: the children that have the focus when the panel has it, the
    // first one first.
    IntrusiveList<Panel, &Panel::m_focusLink> m_focusChain;
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(MouseState) == 0xc, "");
static_assert(offsetof(MouseWheel, notches) == 0xc, "");
static_assert(sizeof(MouseWheel) == 0x10, "");
static_assert(sizeof(PanelHelp) == 0x10, "");
static_assert(offsetof(Panel, m_renderArea) == 0xc, "");
static_assert(offsetof(Panel, m_visible) == 0x1c, "");
static_assert(offsetof(Panel, m_mousePosition) == 0x2c, "");
static_assert(offsetof(Panel, m_mouseDownControl) == 0x40, "");
static_assert(offsetof(Panel, m_mouseButton) == 0x4c, "");
static_assert(offsetof(Panel, m_background) == 0x50, "");
static_assert(offsetof(Panel, m_name) == 0x58, "");
static_assert(offsetof(Panel, m_position) == 0x64, "");
static_assert(offsetof(Panel, m_rect) == 0xb8, "");
static_assert(offsetof(Panel, m_hasFocus) == 0xc8, "");
static_assert(offsetof(Panel, m_rolloverHelp) == 0xcc, "");
static_assert(offsetof(Panel, m_help) == 0xdc, "");
static_assert(offsetof(Panel, m_cursor) == 0xec, "");
static_assert(offsetof(Panel, m_childLink) == 0xf0, "");
static_assert(offsetof(Panel, m_children) == 0xf8, "");
static_assert(offsetof(Panel, m_modal) == 0x100, "");
static_assert(offsetof(Panel, m_modalLink) == 0x104, "");
static_assert(offsetof(Panel, m_panelSystemLink) == 0x10c, "");
static_assert(offsetof(Panel, m_inFocusChain) == 0x11c, "");
static_assert(offsetof(Panel, m_focusLink) == 0x120, "");
static_assert(offsetof(Panel, m_focusChain) == 0x128, "");
static_assert(sizeof(Panel) == 0x130, "");
#endif
