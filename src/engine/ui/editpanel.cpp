// editpanel.cpp: see editpanel.h.
//
// Written here: every function of the class from 0x486840 to 0x4886e0. The
// deleting destructor (0x486d70) is the compiler's. Not written: the two
// Run slots of the overlay's callback (0x486eb0, 0x486ec0), which are
// CCallback's template (steam_api.h). 0x488530 copies a text into a buffer
// of 256 characters (CopyText's array form, ucs2utf8.h): the template's
// instance, claimed at the end.

#include "engine/ui/editpanel.h"

#include <string.h>

#include <functional>
#include <string>

#include <windows.h>
#include <imm.h>

#include <steam/steam_api.h>

#include "engine/core/refcounted.h"
#include "engine/localization/common/utf8conversion.h"
#include "engine/reflect/pending.h"
#include "engine/render/drawarea.h"
#include "engine/render/drawsystem.h"
#include "engine/strings/strings.h"
#include "engine/ui/border.h"
#include "engine/ui/drawcontext.h"
#include "engine/ui/font.h"
#include "engine/ui/fontmanager.h"
#include "engine/ui/nullborder.h"
#include "engine/ui/panel.h"
#include "engine/ui/panelposition.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/screenstack.h"
#include "engine/ui/textdrawable.h"
#include "engine/ui/uicolor.h"
#include "game/game.h"
#include "ucs2utf8.h"

// Defined here.

BOOL g_editPanelImeOpenResult;          // 0xada4a8
int g_editPanelTabbing;                 // 0xada4ac
int g_editPanelSkipChar;                // 0xada4b0

// 0x486840
EditPanel::EditPanel(Panel *parent, const ui::Rect &rect)
    : Panel(parent, PanelPosition(rect)), m_border(ui::g_nullBorder),
      m_overlayCallback(this, &EditPanel::onGameOverlayActivated)
{
    m_handleMouseInput = 1;
    m_window = NULL;
    m_maxLength = 0;
    m_windowHidden = 1;
    m_brush = NULL;
    m_editProc = NULL;
    m_selectionLength = 0;
    m_imeContext = NULL;
    m_useIme = 0;
    m_imeOpen = 0;
    m_rememberImeOpen = 0;
    m_overlayActive = 0;
}

// 0x486b80, 0x486d70 (deleting)
EditPanel::~EditPanel()
{
    DeleteObject(m_windowFont);
    if (m_window != NULL && !m_windowHidden) {
        ShowWindow(m_window, SW_HIDE);
        m_windowHidden = 1;
    }
    if (m_window != NULL) {
        if (m_imeContext != NULL) {
            ImmNotifyIME(m_imeContext, NI_COMPOSITIONSTR, CPS_CANCEL, 0);
            showImeStatus(m_window, 0);
            if (m_useIme)
                ImmReleaseContext(m_window, m_imeContext);
            m_imeContext = NULL;
        }
        if (IsWindow(m_window))
            DestroyWindow(m_window);
        m_window = NULL;
    }
    SetFocus(m_renderArea->m_window);
}

// 0x486da0
void EditPanel::readWindowText()
{
    unsigned int length = GetWindowTextLengthW(m_window);
    m_wideText.resize(length);
    GetWindowTextW(m_window, &m_wideText[0], length + 1);
    WideToUtf8(m_wideText.c_str(), &m_text);
}

// 0x486e20
void EditPanel::getWindowRect(POINT *topLeft, POINT *bottomRight)
{
    ui::Rect insets = m_border.pointer->GetInsets();
    topLeft->x = m_rect.x + insets.x;
    topLeft->y = m_rect.y + insets.width;
    bottomRight->x = m_rect.width - insets.y + topLeft->x;
    bottomRight->y = m_rect.height - insets.height + topLeft->y;
    g_game->draw_system->ToWindowPoint(topLeft);
    g_game->draw_system->ToWindowPoint(bottomRight);
}

// 0x486ed0
void EditPanel::setBorder(ui::Border *border)
{
    m_border = border;
    set_rect(get_rect());
}

// 0x486f40
// 0.47: the executable expands std::string's assignment (its reallocation
// included) here; this build's library calls it out of line.
void EditPanel::replaceText(const char *text)
{
    m_text = text;
    Utf8ToWide(text, &m_wideText);
    SetWindowTextW(m_window, m_wideText.c_str());
}

// 0x487080
void EditPanel::moveWindow()
{
    POINT topLeft;
    POINT bottomRight;
    getWindowRect(&topLeft, &bottomRight);
    if (m_window != NULL)
        MoveWindow(m_window, topLeft.x, topLeft.y, bottomRight.x - topLeft.x, bottomRight.y - topLeft.y,
                   !m_windowHidden && m_visible);
}

// 0x487100
const char *EditPanel::currentText()
{
    return getTextNow();
}

// 0x487110
// 0.79: the calls and the stores match; the executable keeps the rectangle's
// copies below the drawing context in its frame and saves one more register.
void EditPanel::draw()
{
    if (m_overlayActive)
        return;
    if (!get_focus())
        Panel::draw();
    if (m_brush == NULL || !m_visible || !get_focus()) {
        if (m_parent == NULL) {
            ui::Rect area(m_rect);
            m_renderArea->ClearIndex(&area, 0);
        }
    } else {
        ui::Rect area(m_rect);
        m_renderArea->Clear(&area, m_backgroundColor);
    }
    ui::DrawContext context(m_renderArea);
    m_border.pointer->Draw(&context, get_rect());
    if (m_window != NULL && m_visible) {
        if (get_focus()) {
            if (m_windowHidden) {
                ShowWindow(m_window, SW_SHOW);
                InvalidateRect(m_window, NULL, TRUE);
                m_windowHidden = 0;
            }
        } else {
            if (!m_windowHidden) {
                ShowWindow(m_window, SW_HIDE);
                m_windowHidden = 1;
            }
            context.SetClip(get_rect());
            context.SetFont(m_font);
            context.SetTextColor(m_shadowColor);
            ui::Rect textArea(m_textRect.left, m_textRect.top, m_textRect.right - m_textRect.left,
                              m_textRect.bottom - m_textRect.top);
            ui::Rect shadowArea(textArea.x - 1, textArea.y + 1, textArea.width, textArea.height);
            std::string stars;
            const std::string *shown = &m_text;
            if (m_password) {
                stars.resize(m_text.size(), '*');
                shown = &stars;
            }
            DrawStringInRect(&context, shown->c_str(), shown->size(), shadowArea, DT_WORDBREAK);
            context.SetTextColor(m_textColor);
            DrawStringInRect(&context, shown->c_str(), shown->size(), textArea, DT_WORDBREAK);
        }
    }
}

// 0x487460
String EditPanel::getText()
{
    readWindowText();
    return String(m_text.c_str());
}

// 0x4874f0
const char *EditPanel::getTextNow()
{
    readSelection();
    return m_text.c_str();
}

// 0x487510
int EditPanel::handle_mouse_down(unsigned char button, int x, int y, int control, int shift)
{
    if (!is_inside(x, y, true))
        return Panel::handle_mouse_down(button, x, y, control, shift);
    Panel *child = this;
    for (Panel *parent = m_parent; parent != NULL; parent = parent->m_parent) {
        parent->push_focus(child);
        child = parent;
    }
    return 1;
}

// 0x487570
void EditPanel::onGameOverlayActivated(GameOverlayActivated_t *event)
{
    m_overlayActive = event->m_bActive;
    if (m_window == NULL)
        return;
    if (!event->m_bActive && m_visible && get_focus() && !m_windowHidden) {
        ShowWindow(m_window, SW_SHOW);
        InvalidateRect(m_window, NULL, TRUE);
        return;
    }
    ShowWindow(m_window, SW_HIDE);
}

// 0x4875e0
void EditPanel::handle_reactivate()
{
    if (m_window != NULL && get_focus() && GetFocus() != m_window)
        SetFocus(m_window);
}

// 0x487610
bool EditPanel::isImeOpen()
{
    if (m_imeContext != NULL)
        return ImmGetOpenStatus(m_imeContext) != FALSE;
    return false;
}

// 0x487630
void EditPanel::on_focus(unsigned char focused)
{
    readSelection();
    if (!focused && m_imeContext != NULL && m_useIme && m_rememberImeOpen)
        m_imeOpen = ImmGetOpenStatus(m_imeContext);
    if (m_window != NULL) {
        HWND focus = GetFocus();
        if (focused) {
            if (focus != m_window)
                SetFocus(m_window);
            if (m_imeContext == NULL)
                m_imeContext = m_useIme ? ImmGetContext(m_window) : ImmAssociateContext(m_window, NULL);
            if (m_imeContext != NULL && m_useIme) {
                g_editPanelImeOpenResult = ImmSetOpenStatus(m_imeContext, m_imeOpen != 0);
                SetTimer(m_window, 0xf029, 1, imeTimer);
                ImmNotifyIME(m_imeContext, NI_COMPOSITIONSTR, CPS_CANCEL, 0);
            }
        } else {
            if (focus == m_window && focus != m_renderArea->m_window) {
                if (m_imeContext != NULL && m_useIme) {
                    ImmNotifyIME(m_imeContext, NI_COMPOSITIONSTR, CPS_CANCEL, 0);
                    showImeStatus(m_window, 0);
                }
                SetFocus(m_renderArea->m_window);
            }
        }
    }
    if (m_window != NULL && focused && m_selectAllOnFocus)
        SendMessageW(m_window, EM_SETSEL, 0, -1);
    if (!g_editPanelTabbing && m_window != NULL && !focused && !m_windowHidden) {
        ShowWindow(m_window, SW_HIDE);
        m_windowHidden = 1;
    }
    if (focused) {
        g_editPanelSkipChar = 0;
        m_parent->action(this, 3, 0, 0);
    } else {
        m_parent->action(this, 4, 0, 0);
    }
}

// 0x487800
void EditPanel::parent_resized(const ui::Rect &area)
{
    moveWindow();
}

// 0x487810
LRESULT CALLBACK EditPanel::windowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    EditPanel *panel = reinterpret_cast<EditPanel *>(GetWindowLongW(window, GWL_USERDATA));
    if (panel != NULL)
        return panel->editWindowProc(window, message, wParam, lParam);
    return 0;
}

// 0x487830
// 0.90: the same, but for the registers the sums are made in.
void EditPanel::set_rect(const ui::Rect &rect)
{
    Panel::set_rect(rect);
    moveWindow();
    ui::Rect insets = m_border.pointer->GetInsets();
    RECT area;
    SetRect(&area, m_rect.x, m_rect.y, m_rect.width + m_rect.x, m_rect.height + m_rect.y);
    if (m_kind == MULTILINE) {
        m_textRect.left = insets.x + area.left + 1;
        m_textRect.top = insets.width + area.top;
        m_textRect.right = area.right - insets.y - GetSystemMetrics(SM_CXHSCROLL) - 1;
        m_textRect.bottom = area.bottom - insets.height;
    } else {
        m_textRect.left = insets.x + area.left + 8;
        m_textRect.top = insets.width + area.top;
        m_textRect.right = area.right - insets.y;
        m_textRect.bottom = area.bottom - insets.height;
    }
}

// 0x487930
void EditPanel::set_visible(int visible)
{
    Panel::set_visible(visible);
    if (m_window != NULL && !m_visible) {
        ShowWindow(m_window, SW_HIDE);
        m_windowHidden = 1;
    }
}

// 0x487970
int EditPanel::setMaxLength(int length)
{
    SendMessageW(m_window, EM_LIMITTEXT, length, 0);
    return 1;
}

// 0x4879a0
void EditPanel::setImeOptions(int useIme, int imeOpen, int rememberImeOpen)
{
    m_useIme = useIme;
    m_imeOpen = imeOpen;
    m_rememberImeOpen = rememberImeOpen;
}

// 0x4879d0
void EditPanel::setText(const char *text)
{
    if (m_window == NULL)
        return;
    if (text == NULL) {
        replaceText("");
        m_selectionLength = 0;
        return;
    }
    if (m_text != text)
        replaceText(text);
    m_selectionLength = 0;
}

// 0x487aa0
void EditPanel::setColors(const ui::Color &text, const ui::Color &shadow)
{
    m_textColor = text;
    m_shadowColor = shadow;
}

// 0x487ad0
void EditPanel::setup(ui::Font *font, short maxLength, const char *text, int kind, int selectAllOnFocus,
                      int password)
{
    m_kind = kind;
    m_maxLength = maxLength;
    m_font = font;
    m_selectAllOnFocus = selectAllOnFocus;
    DWORD style = m_kind != MULTILINE ? WS_CHILD | ES_AUTOHSCROLL
                                      : WS_CHILD | WS_VSCROLL | ES_AUTOVSCROLL | ES_MULTILINE;
    POINT topLeft;
    POINT bottomRight;
    getWindowRect(&topLeft, &bottomRight);
    m_window = CreateWindowExW(0, L"edit", NULL, password ? style | ES_PASSWORD : style, topLeft.x, topLeft.y,
                               bottomRight.x - topLeft.x, bottomRight.y - topLeft.y, m_renderArea->m_window,
                               (HMENU)1, m_renderArea->GetWindowInstance(), NULL);
    SetWindowLongW(m_window, GWL_USERDATA, (LONG)this);
    m_windowFont = g_fontManager->CreateFontByIndex(10);
    SendMessageW(m_window, WM_SETFONT, (WPARAM)m_windowFont, 0);
    setMaxLength(maxLength);
    m_editProc = (WNDPROC)GetWindowLongW(m_window, GWL_WNDPROC);
    SetWindowLongW(m_window, GWL_WNDPROC, (LONG)windowProc);
    if (text != NULL && *text != '\0')
        setText(text);
    m_password = password;
    m_brush = (HBRUSH)GetStockObject(BLACK_BRUSH);
    // The interface's colours of a text input (UiColors.txt; g_uiColors is
    // at 0xada4e8, so these are 0xada5d0 to 0xada5f0).
    m_backgroundColor = g_uiColors[ColorPreset::TextInputBackground];
    m_textColor = g_uiColors[ColorPreset::TextInputColor1];
    m_shadowColor = g_uiColors[ColorPreset::TextInputColor2];
    m_windowTextColor = g_uiColors[ColorPreset::TextInputHighlight1];
    unk_0x1dc = g_uiColors[ColorPreset::TextInputHighlight2];
    m_textFormat = DT_EDITCONTROL;
    m_textFormat = m_kind != MULTILINE ? DT_EDITCONTROL | DT_SINGLELINE : DT_EDITCONTROL | DT_WORDBREAK;
}

// 0x487cd0
void EditPanel::showImeStatus(HWND window, int show)
{
    HWND imeWindow = ImmGetDefaultIMEWnd(window);
    if (imeWindow != NULL)
        SendMessageW(imeWindow, WM_IME_NOTIFY, show ? IMN_OPENSTATUSWINDOW : IMN_CLOSESTATUSWINDOW, 0);
}

// 0x487d00
void CALLBACK EditPanel::imeTimer(HWND window, UINT message, UINT_PTR id, DWORD time)
{
    if (id == 0xf029) {
        KillTimer(window, 0xf029);
        showImeStatus(window, 1);
    }
}

// 0x487d30
LRESULT EditPanel::editWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (m_window != NULL && m_visible && !m_windowHidden) {
        switch (message) {
        case WM_ERASEBKGND:
            if (m_brush != NULL) {
                SelectObject((HDC)wParam, m_brush);
                RECT client;
                GetClientRect(window, &client);
                FillRect((HDC)wParam, &client, m_brush);
                return 1;
            }
            break;
        case WM_PAINT:
            InvalidateRect(window, NULL, TRUE);
            break;
        case WM_KEYDOWN:
            if (m_parent == NULL) {
                if (wParam == VK_ESCAPE) {
                    SendMessageW(m_window, EM_UNDO, 0, 0);
                    return 0;
                }
                break;
            }
            if (m_parent->wnd_proc(window, WM_KEYDOWN, wParam, lParam) != 0)
                return 0;
            if (wParam == VK_TAB) {
                int alt = GetKeyState(VK_MENU) < 0;
                int control = GetKeyState(VK_CONTROL) < 0;
                int shift = GetKeyState(VK_SHIFT) < 0;
                g_editPanelTabbing = 1;
                handle_key_down(VK_TAB, (short)lParam, alt, control, shift);
                g_editPanelTabbing = 0;
                return 0;
            }
            if (wParam == VK_RETURN) {
                if (m_onEnter) {
                    m_onEnter();
                    return 0;
                }
                m_parent->action(this, 0, 0, 0);
                return 0;
            }
            if (wParam == VK_ESCAPE) {
                if (m_onEscape) {
                    m_onEscape();
                    return 0;
                }
                if (m_parent->action(this, 1, 0, 0) != 0)
                    return 0;
                SendMessageW(m_window, EM_UNDO, 0, 0);
                return 0;
            }
            break;
        case WM_KEYUP:
            if (wParam == VK_TAB)
                return 0;
            break;
        case WM_CHAR:
            if (!acceptChar((int)wParam))
                return 0;
            break;
        case WM_SYSKEYDOWN:
            if (m_imeContext == NULL || !m_useIme) {
                SetFocus(m_renderArea->m_window);
                PostMessageW(m_renderArea->m_window, WM_SYSKEYDOWN, wParam, lParam);
            }
            return 0;
        case WM_MOUSEMOVE:
            if (m_parent != NULL) {
                MouseState mouse = fill_mouse_state(window, wParam, lParam, false);
                m_parent->handle_mouse_move(m_rect.x + mouse.position.x, m_rect.y + mouse.position.y, mouse.control,
                                            mouse.shift);
            }
            break;
        }
    }
    DWORD startBefore = 0;
    DWORD endBefore = 0;
    DWORD startAfter = 0;
    DWORD endAfter = 0;
    bool watchSelection;
    if (m_window != NULL && message != EM_GETSEL) {
        watchSelection = true;
        SendMessageW(m_window, EM_GETSEL, (WPARAM)&startBefore, (LPARAM)&endBefore);
    } else {
        watchSelection = false;
    }
    LRESULT result = CallWindowProcW(m_editProc, window, message, wParam, lParam);
    if (watchSelection) {
        SendMessageW(m_window, EM_GETSEL, (WPARAM)&startAfter, (LPARAM)&endAfter);
        if (startAfter != startBefore || endAfter != endBefore) {
            InvalidateRect(m_window, NULL, TRUE);
            UpdateWindow(m_window);
        }
    }
    if (message == WM_PASTE) {
        readSelection();
    } else if (message == WM_LBUTTONDOWN || message == WM_LBUTTONUP || message == WM_RBUTTONDOWN ||
               message == WM_RBUTTONUP) {
        int x = m_rect.x;
        int y = m_rect.y;
        result = g_screenStack->getTop()->wnd_proc(m_renderArea->m_window, message, wParam,
                                                   MAKELPARAM(LOWORD(lParam) + x, HIWORD(lParam) + y));
    }
    return result;
}

// 0x488180
void EditPanel::readSelection()
{
    if (m_window != NULL) {
        readWindowText();
        DWORD start = 0;
        DWORD end = 0;
        SendMessageW(m_window, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
        m_selectionLength = end - start;
    }
}

// 0x4881f0
// A field of numbers looks at the first character only for its minus and
// its point, as the binary does.
int EditPanel::acceptChar(int character)
{
    if (g_editPanelSkipChar) {
        g_editPanelSkipChar = 0;
        return 0;
    }
    if (character == '\t')
        return 0;
    if (character == '\r') {
        if (m_kind != MULTILINE)
            return 0;
    } else if (character == '\b') {
        return 1;
    }
    readSelection();
    bool refuse;
    if (m_selectionLength == 0) {
        if (m_wideText.size() >= (unsigned int)m_maxLength) {
            refuse = true;
            goto done;
        }
        if (m_wideText.size() >= (unsigned int)m_maxLength - 2 && IsDBCSLeadByte((BYTE)character)) {
            g_editPanelSkipChar = 1;
            refuse = true;
            goto done;
        }
    }
    switch (m_kind) {
    case NUMBER:
    case INTEGER:
    case UNSIGNED:
        readSelection();
        if (character >= '0' && character <= '9')
            return 1;
        if (character == '-') {
            refuse = m_wideText[0] != 0 || m_kind == UNSIGNED;
            break;
        }
        if (character == '.' && m_wideText[0] == '.') {
            if (m_kind == NUMBER)
                return 1;
            MessageBeep(0xffffffff);
            return 0;
        }
        refuse = true;
        break;
    case FILE_NAME:
    case FILE_TITLE:
        readSelection();
        if (character == '.') {
            refuse = m_kind != FILE_NAME || m_wideText[0] == '.';
            break;
        }
        if (character == '\\' || character == ':') {
            refuse = true;
            break;
        }
        goto reserved;
    case PATH:
        readSelection();
        if (character == ':') {
            if (m_wideText.size() == 1)
                return 1;
            refuse = true;
            break;
        }
    reserved:
        // The characters no file name takes.
        refuse = character == '/' || character == '"' || character == '*' || character == '?' ||
                 character == '>' || character == '<' || character == '|';
        break;
    case PERCENT:
        if (m_wideText.size() <= 1 && character >= '0' && character <= '9')
            return 1;
        if (m_wideText.size() == 2 && character == '0' && m_wideText == L"10")
            return 1;
        refuse = true;
        break;
    default:
        return 1;
    }
done:
    if (refuse) {
        MessageBeep(0xffffffff);
        return 0;
    }
    return 1;
}

// 0x488450
LRESULT EditPanel::wnd_proc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (m_window != NULL && m_visible && !m_windowHidden) {
        switch (message) {
        case WM_SETFOCUS:
            return Panel::wnd_proc(window, WM_SETFOCUS, wParam, lParam);
        case WM_COMMAND:
            if ((HWND)lParam == m_window && HIWORD(wParam) == EN_UPDATE)
                InvalidateRect(m_window, NULL, TRUE);
            break;
        case WM_CTLCOLOREDIT:
            if (m_brush != NULL && (HWND)lParam == m_window) {
                SetBkColor((HDC)wParam, m_backgroundColor.ToD3DColor());
                SetBkMode((HDC)wParam, OPAQUE);
                SetTextColor((HDC)wParam, m_windowTextColor.ToD3DColor());
                return (LRESULT)m_brush;
            }
            break;
        }
    }
    return Panel::wnd_proc(window, message, wParam, lParam);
}

// 0x488530
template
void CopyText<256>(char (&buffer)[256], const char *text);
