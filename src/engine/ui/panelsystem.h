// panelsystem.h: the interface's panels as one system: every panel by its
// name, and the input method editor of the game's window, which the
// interface turns off while no text field wants it.
//
// Original path: not known; engine/ui/panelsystem.h is provisional. The
// class name is from RTTI (Singleton<PanelSystem>), and the category of its
// options is "Panel System"; the member names are ours. Partly reconstructed
// (panelsystem.cpp says what is left).

#pragma once

#include <stddef.h>
#include <string.h>

#include <windows.h>
#include <imm.h>

#include "engine/core/intrusivetree.h"
#include "engine/core/refcounted.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "engine/ui/panel.h"

// Not reconstructed yet.

// The game's main window (0xaeefb0, game/basegame.cpp).
extern HWND g_mainWindow;

// Orders the panels by their names, as strcmp does.
struct PanelNameOrder {
    int operator()(const Panel &panel, const Panel &other) const
    {
        return strcmp(panel.m_name.cString(), other.m_name.cString());
    }
    int operator()(const Panel &panel, const String &name) const
    {
        return strcmp(panel.m_name.cString(), name.cString());
    }
};

// Defined here.

class PanelSystem;
// The panel system (0xada3f0).
extern PanelSystem *g_panelSystem;

class PanelSystem {
public:
    PanelSystem();                          // 0x485ab0
    // Gives the window its input method back and deletes every panel left.
    ~PanelSystem();                         // 0x485b50

    static Result create()
    {
        g_panelSystem = new PanelSystem();
        return Result("", 0);
    }
    // The pointer is not cleared.
    static Result destroy()
    {
        delete g_panelSystem;
        return Result("", 0);
    }

    // Takes the input method editor from the game's window, keeping its
    // context, and gives it back.
    void DisableIme();                      // 0x485bf0
    void EnableIme();                       // 0x485c20
    // Restores the setting of the input method's window, once the
    // messages waiting are handed on; and saves it, when the language asks
    // for it (its text 100 is "1").
    void RestoreImeUi();                    // 0x485d20
    void SaveImeUi();                       // 0x485db0
    // Deletes the panel of that name, if there is one; and finds it.
    void deletePanel(const char *name);     // 0x485e00
    Panel *findPanel(const char *name);     // 0x485e90
    // Whether the PANELDEBUG option was given (outlines around the panels).
    bool isDebugEnabled();                  // 0x485f10
    // Whether the panels take the window's input (the linker kept one copy
    // of this getter and of the others of a member at +0x18: 0x43eaf0).
    int inputEnabled();
    // Paints the screen on top and has the draw system show the frame (the
    // world under it for a screen as large as the window); false when there
    // is no screen or it has nothing to draw into.
    bool paint();                           // 0x485f20
    // The work of a frame of the screen on top.
    void update();                          // 0x485f90

    ref_ptr<RefCounted> unk_0x0;            // +0x0
    HIMC m_inputContext;                    // +0x4, the window's while DisableIme holds it
    BOOL m_imeEnabled;                      // +0x8
    int unk_0xc;                            // +0xc
    // +0x10: set by 0x485db0 when it saved the setting of the input
    // method's window (+0x14), which 0x485d20 restores.
    BOOL m_imeUiSaved;
    BOOL m_showImeUi;                       // +0x14
    int m_inputEnabled;                     // +0x18, 1
    bool unk_0x1c;                          // +0x1c
    IntrusiveTree<Panel, &Panel::m_panelSystemLink, PanelNameOrder> m_panels;  // +0x20
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(Panel, m_name) == 0x58, "");
static_assert(offsetof(Panel, m_panelSystemLink) == 0x10c, "");
static_assert(offsetof(PanelSystem, m_inputContext) == 0x4, "");
static_assert(offsetof(PanelSystem, m_imeUiSaved) == 0x10, "");
static_assert(offsetof(PanelSystem, unk_0x1c) == 0x1c, "");
static_assert(offsetof(PanelSystem, m_panels) == 0x20, "");
static_assert(sizeof(PanelSystem) == 0x40, "");
#endif
