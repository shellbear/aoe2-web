// toolwindow.cpp: the developer tools' windows (ToolWindow, by RTTI; its slot
// 1 at 0x77d810). Partly reconstructed: only what the file's static
// initialisers make; the tools are replaced (docs/reconstruction.md: the
// browser has none).
//
// Original path: not known; toolwindow.cpp, directly in the source
// directory, is provisional. The file lies in front of unit.cpp's (which
// starts at about 0x77e8e0): the tree's instances (0x77d5a0 to 0x77dac0),
// the windows' class registration (0x77dbe0, the atom at 0xaf5448) and their
// window procedure (0x77dce0, which finds a window by its HWND in the tree).
// Its static initialisers are 484 and 485 (0x424ef0, 0x424f10), between
// terrain.cpp's and unit.cpp's.

#include <windows.h>

#include <string>

#include "engine/core/intrusivetree.h"

// A tool window, as far as its tree needs: the window procedure keeps its
// HWND at +0xc, the tree's link is at +0x20 (the folded ToLink 0x42c0f0).
// It counts references (+0x4, which the window procedure raises). The rest
// of the class, its virtual table first, is not reconstructed.
class ToolWindow {
public:
    char unk_0x0[0xc];          // +0x0
    HWND unk_0xc;               // +0xc
    char unk_0x10[0x10];        // +0x10
    IntrusiveTreeLink m_link;   // +0x20
};

// Orders the windows by their HWND (Find 0x77d840 takes one); not written.
struct ToolWindowOrder;

// 0x424ef0 (static initialiser 484)
// A path's separator, a std::string (0xaae5d8), which nothing reads; the same
// as game/filetypes/scenario/scenariofiletype.cpp's (TODO(decomp): most
// likely a header's static).
static std::string s_pathSeparator("\\");

// 0x424f10 (static initialiser 485)
// The windows by their HWND (0xaf5428); its destructor is 0x77d5a0.
// TODO(decomp): whether the tree counts its windows' references (Remove,
// 0x77dac0, is not read).
static IntrusiveTree<ToolWindow, &ToolWindow::m_link, ToolWindowOrder> s_toolWindows;
