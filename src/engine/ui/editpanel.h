// editpanel.h: a field the player types a text into (EditPanel, by RTTI). It
// is a window of the system's "edit" class, a child of the game's window over
// the panel's rectangle, shown while the panel has the focus; without the
// focus the panel hides it and draws its text itself (with a shadow, as stars
// for a password). Enter and Escape call the panel's two functions, or tell
// the parent; the characters a field of numbers or of file names cannot take
// are refused with a beep. The input method (IME) of the system is opened and
// closed with the focus, and the Steam overlay hides the window while it is
// shown.
//
// Original path: not known; engine/ui/editpanel.h is provisional, after the
// class (no function of the file passes its path). Its functions lie from
// 0x486840 to 0x4887d0, behind PicturePanel's (engine/ui/picturepanel.cpp)
// and in front of TInputPanel's (0x4887d0). The member and function names but
// the slots' are ours.
//
// The class's own virtual table (0x9b22c4) overrides slots 0, 1, 4, 11, 15,
// 18, 19, 27 and 48; it adds none.

#pragma once

#include <stddef.h>

#include <functional>
#include <string>

#include <windows.h>
#include <imm.h>

#include <steam/steam_api.h>

#include "engine/core/refcounted.h"
#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"
#include "engine/ui/panel.h"
#include "engine/ui/uicolor.h"

namespace ui {
class Border;
class Font;
}

class EditPanel : public Panel {
public:
    // What the field takes (the setup's `kind`): the characters acceptChar
    // lets through.
    enum Kind {
        ANY = 0,
        NUMBER = 1,             // digits, a leading minus, a decimal point
        INTEGER = 2,            // digits, a leading minus
        UNSIGNED = 3,           // digits
        FILE_NAME = 4,          // no path separators; one dot
        FILE_TITLE = 5,         // no path separators, no dot
        PATH = 6,               // a drive's colon after the first character
        MULTILINE = 7,          // several lines; Enter is a character
        PERCENT = 8,            // a number to 100
    };

    // A field in its parent at a rectangle. The window is made by setup.
    EditPanel(Panel *parent, const ui::Rect &rect);                             // 0x486840
    // Closes the input method and the window, gives the game's window the
    // focus back. Slot 0 (0x486d70 deleting).
    ~EditPanel();                                                               // 0x486b80

    // The panel moved: the window and the rectangle of the text with it.
    void set_rect(const ui::Rect &rect) override;                               // slot 1, 0x487830
    void set_visible(int visible) override;                                     // slot 4, 0x487930
    // The game was activated again: the window takes the focus back.
    void handle_reactivate() override;                                          // slot 11, 0x4875e0
    // Draws the background and the border, and, while the panel does not
    // have the focus, the text (the window is hidden then).
    void draw() override;                                                       // slot 15, 0x487110
    // The colours of the window's text (WM_CTLCOLOREDIT) and its repaint.
    LRESULT wnd_proc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) override; // slot 18, 0x488450
    void parent_resized(const ui::Rect &area) override;                         // slot 19, 0x487800
    // A press in the field gives it the focus, through each parent's chain.
    int handle_mouse_down(unsigned char button, int x, int y, int control, int shift) override; // slot 27, 0x487510
    // Shows the window and opens the input method, or hides them; the
    // parent hears of it (action 3 or 4).
    void on_focus(unsigned char focused) override;                                       // slot 48, 0x487630

    // Reads the window's text into m_wideText and m_text.
    void readWindowText();                                                      // 0x486da0
    // The window's rectangle in the game's window: the panel's, inside its
    // border.
    void getWindowRect(POINT *topLeft, POINT *bottomRight);                     // 0x486e20
    void setBorder(ui::Border *border);                                         // 0x486ed0
    // Sets the text and the window's, whatever they are.
    void replaceText(const char *text);                                         // 0x486f40
    // Moves the window over the panel.
    void moveWindow();                                                          // 0x487080
    // The text, as a String and as the panel keeps it.
    String getText();                                                           // 0x487460
    const char *getTextNow();                                                   // 0x4874f0
    // getTextNow again, as a jump (the game's screens call this one; its
    // name is not known).
    const char *currentText();                                                  // 0x487100
    // The Steam overlay was opened or closed: the window is hidden under it.
    void onGameOverlayActivated(GameOverlayActivated_t *event);                 // 0x487570
    // Whether the input method is open.
    bool isImeOpen();                                                           // 0x487610
    // The most characters the window takes (EM_LIMITTEXT); 1.
    int setMaxLength(int length);                                               // 0x487970
    // Whether the field uses the input method, opens it with the focus, and
    // remembers whether it was open when it loses it.
    void setImeOptions(int useIme, int imeOpen, int rememberImeOpen);           // 0x4879a0
    // Sets the text when it differs from the field's; a null text empties
    // it. No selection is left.
    void setText(const char *text);                                             // 0x4879d0
    void setColors(const ui::Color &text, const ui::Color &shadow);             // 0x487aa0
    // Makes the window: in a font, taking at most `maxLength` characters, of
    // a kind, with a first text; the whole text selected each time it takes
    // the focus, and hidden as stars for a password.
    void setup(ui::Font *font, short maxLength, const char *text, int kind, int selectAllOnFocus,
               int password);                                                   // 0x487ad0
    // Opens or closes the status window of the input method of a window.
    static void showImeStatus(HWND window, int show);                           // 0x487cd0
    // The timer that opens the status window once the field has the focus.
    static void CALLBACK imeTimer(HWND window, UINT message, UINT_PTR id, DWORD time); // 0x487d00
    // The window procedure the window is given (GWL_WNDPROC): its panel's.
    static LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam); // 0x487810
    // The window's messages: Tab, Enter and Escape and the characters go to
    // the panel first; the rest to the system's procedure, after which the
    // window is repainted when its selection moved, and the mouse's buttons
    // are passed to the screen.
    LRESULT editWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam); // 0x487d30
    // Reads the text and the length of the selection.
    void readSelection();                                                       // 0x488180
    // Whether the field takes a character (1), or refuses it with a beep (0).
    int acceptChar(int character);                                              // 0x4881f0

    std::function<void()> m_onEnter;                // +0x130, else the parent hears of Enter (action 0)
    std::function<void()> m_onEscape;               // +0x158, else the parent (action 1), else undo
    HWND m_window;                                  // +0x180
    int m_maxLength;                                // +0x184
    std::string m_text;                             // +0x188, in UTF-8
    std::wstring m_wideText;                        // +0x1a0, the window's
    int m_windowHidden;                             // +0x1b8, 1 at first
    HBRUSH m_brush;                                 // +0x1bc, the window's background (the stock black brush)
    WNDPROC m_editProc;                             // +0x1c0, the system's procedure of the window
    ui::Color m_textColor;                          // +0x1c4
    ui::Color m_shadowColor;                        // +0x1cc
    ui::Color m_windowTextColor;                    // +0x1d4
    ui::Color unk_0x1dc;                            // +0x1dc
    ui::Color m_backgroundColor;                    // +0x1e4
    int m_kind;                                     // +0x1ec, a Kind
    int unk_0x1f0;                                  // +0x1f0
    RECT m_textRect;                                // +0x1f4, where the text is drawn
    unsigned int m_textFormat;                      // +0x204, DrawText's flags
    int m_selectAllOnFocus;                         // +0x208
    int m_selectionLength;                          // +0x20c
    ref_ptr<ui::Border> m_border;                   // +0x210, the null border at first
    HIMC m_imeContext;                              // +0x214
    int m_useIme;                                   // +0x218
    int m_imeOpen;                                  // +0x21c
    int m_rememberImeOpen;                          // +0x220
    int m_password;                                 // +0x224
    CCallback<EditPanel, GameOverlayActivated_t, false> m_overlayCallback; // +0x228
    int m_overlayActive;                            // +0x23c
    ref_ptr<const ui::Font> m_font;                 // +0x240
    HFONT m_windowFont;                             // +0x244
};

// Set while Tab passes from the window to the panel: the focus moves on
// without hiding the window (0xada4ac).
extern int g_editPanelTabbing;
// Set when a lead byte of a double-byte character did not fit: its second
// byte is refused without a beep (0xada4b0).
extern int g_editPanelSkipChar;
// What the last opening of an input method returned (0xada4a8).
extern BOOL g_editPanelImeOpenResult;

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(EditPanel, m_onEnter) == 0x130, "");
static_assert(offsetof(EditPanel, m_onEscape) == 0x158, "");
static_assert(offsetof(EditPanel, m_window) == 0x180, "");
static_assert(offsetof(EditPanel, m_text) == 0x188, "");
static_assert(offsetof(EditPanel, m_wideText) == 0x1a0, "");
static_assert(offsetof(EditPanel, m_windowHidden) == 0x1b8, "");
static_assert(offsetof(EditPanel, m_textColor) == 0x1c4, "");
static_assert(offsetof(EditPanel, m_backgroundColor) == 0x1e4, "");
static_assert(offsetof(EditPanel, m_textRect) == 0x1f4, "");
static_assert(offsetof(EditPanel, m_selectionLength) == 0x20c, "");
static_assert(offsetof(EditPanel, m_border) == 0x210, "");
static_assert(offsetof(EditPanel, m_password) == 0x224, "");
static_assert(offsetof(EditPanel, m_overlayCallback) == 0x228, "");
static_assert(offsetof(EditPanel, m_overlayActive) == 0x23c, "");
static_assert(offsetof(EditPanel, m_windowFont) == 0x244, "");
static_assert(sizeof(EditPanel) == 0x248, "");
#endif
