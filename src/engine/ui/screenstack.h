// screenstack.h: the screens of the interface. Every screen is known by its
// name; those shown form a stack, the one on top first.
//
// Original path: not known; engine/ui/screenstack.h is provisional. The
// class name is from RTTI (Singleton<ScreenStack>); the member names are
// ours, and fit the order the compiler emitted the file's functions in
// (clear, getTop, pop, push, ...).

#pragma once

#include <stddef.h>

#include <functional>

#include "engine/core/intrusivelist.h"
#include "engine/core/intrusivetree.h"
#include "engine/result.h"
#include "engine/ui/panelsystem.h"
#include "engine/ui/screenpanel.h"

// Defined here.

class ScreenStack;
// The stack (0xada4b4).
extern ScreenStack *g_screenStack;

class ScreenStack {
public:
    // Deletes every screen on the stack.
    ~ScreenStack();                             // 0x48a1f0

    static Result create()
    {
        g_screenStack = new ScreenStack();
        return Result("", 0);
    }
    static Result destroy()
    {
        delete g_screenStack;
        g_screenStack = NULL;
        return Result("", 0);
    }

    // Takes every screen off the stack and deletes it, except `keep`, which
    // goes back on top alone. Nothing happens when `keep` is on top.
    void clear(ScreenPanel *keep);              // 0x48a830
    // The size of the area the screens are drawn in (the code is the same
    // as Panel::get_screen_size's, with which the linker folded it: 0x483eb0).
    ui::Position getScreenSize();
    // The screen on top, null for none (a jump to IntrusiveList's GetFirst).
    ScreenPanel *getTop();                      // 0x48a8b0
    // Deletes the screen on top (its destructor takes it off).
    void pop();                                 // 0x48a8c0
    // Puts a screen on top, the one there losing the focus; and the screen
    // of a name, false when there is none.
    void push(ScreenPanel *screen);             // 0x48a8e0
    bool push(const char *name);                // 0x48a930
    // Every screen is known by its name from its constructor to its
    // destructor; a screen taken out from the top leaves the next one there.
    void registerScreen(ScreenPanel *screen);   // 0x48a9e0
    void unregisterScreen(ScreenPanel *screen); // 0x48a9f0
    // Gives the draw system the size a screen is designed for (the area of
    // the screen for 0, 0).
    void updateDrawSize(const ui::Position &designSize);    // 0x48aa50
    // Lays a screen out for the draw system's size and gives it the focus.
    void updateScreen(ScreenPanel *screen);     // 0x48aad0
    // Deletes the screens on top until one of the class T is on top; with
    // none left, puts a new T on. Its instances lie with their first caller
    // (0x62c3b0, for the main menu, in game/game.cpp's span).
    template <class T>
    void show();

    IntrusiveList<ScreenPanel, &ScreenPanel::m_stackLink> m_screens;                    // +0x0, the top first
    IntrusiveTree<ScreenPanel, &ScreenPanel::m_nameLink, PanelNameOrder> m_screensByName; // +0x8
};

template <class T>
void ScreenStack::show()
{
    for (ScreenPanel *top = m_screens.GetFirst(); top != NULL; top = m_screens.GetFirst()) {
        if (dynamic_cast<T *>(top) != NULL)
            return;
        pop();
    }
    push(new T());
}

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ScreenStack, m_screensByName) == 0x8, "");
static_assert(sizeof(ScreenStack) == 0x28, "");
#endif
