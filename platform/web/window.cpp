// The game's window, its messages and the input, for the browser
// (user32's windows, messages, timers and keys, and the few kernel32
// functions around them).
//
// The game's main window is the page's canvas: its client area is the
// canvas's size, and the canvas's mouse and keyboard events become the
// messages Windows would post to it (platform/web/shell.html's canvas). The
// messages wait in a queue the game's own loop empties (Game::mainLoop,
// PeekMessageW), and that loop gives the browser its turn there: PeekMessageW
// yields to the page (emscripten_sleep, through JavaScript Promise
// Integration, which can pause the program whatever called it: the main
// loop, or code that pumps messages itself, such as
// PanelSystem::RestoreImeUi), at least once a frame; the game's Sleep
// yields for its time. Nothing else in the game blocks.

#include <windows.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include <deque>
#include <map>
#include <string>
#include <vector>

#include <emscripten.h>

// The screen the game sees: as TOSServices reports it (subsystems.cpp).
static const int kScreenWidth = 1366;
static const int kScreenHeight = 768;

// --- windows ------------------------------------------------------------------------------

struct WebClass {
    WNDPROC procedure;
    HCURSOR cursor;
};

struct WebWindow {
    std::wstring className;
    HWND parent;
    WNDPROC procedure;
    DWORD style;
    DWORD exStyle;
    LONG userData;
    RECT rect;                  // in screen coordinates; no frame
    bool visible;
    bool maximized;
    bool invalid;               // a WM_PAINT is due
};

static std::map<std::wstring, WebClass> s_classes;
static std::map<HWND, WebWindow> s_windows;
static uintptr_t s_nextWindow = 0x10000;
static HWND s_mainWindow;
static HWND s_focus;

static WebWindow *WindowOf(HWND window)
{
    std::map<HWND, WebWindow>::iterator found = s_windows.find(window);
    return found != s_windows.end() ? &found->second : NULL;
}

static std::wstring Widen(const char *text)
{
    std::wstring wide;
    for (; text != NULL && *text != 0; text++)
        wide += (wchar_t)(unsigned char)*text;
    return wide;
}

static std::string Narrow(const wchar_t *text)
{
    std::string narrow;
    for (; text != NULL && *text != 0; text++)
        narrow += *text < 0x80 ? (char)*text : '?';
    return narrow;
}

// The system's edit controls (EditPanel's window): the text, the selection,
// the limit and the font are kept here, and the keys of the focused one come
// to it. Windows draws the control over the game's window while it is shown;
// here the page shows it in an element over the canvas, for the shown edit
// control that has the focus (EditOverlaySync).
struct WebEdit {
    std::wstring text;
    DWORD selectionStart;       // the anchor
    DWORD selectionEnd;         // the caret's end
    DWORD limit;
    bool multiline;
    bool password;
    HFONT font;
    int id;                     // the child's identifier, in its notifications
};

static std::map<HWND, WebEdit> s_edits;

static WebEdit *EditOf(HWND window)
{
    std::map<HWND, WebEdit>::iterator found = s_edits.find(window);
    return found != s_edits.end() ? &found->second : NULL;
}

// Replaces the selection with a text, within the limit.
static void EditReplaceSelection(WebEdit &edit, const std::wstring &text)
{
    DWORD start = edit.selectionStart < edit.selectionEnd ? edit.selectionStart : edit.selectionEnd;
    DWORD end = edit.selectionStart < edit.selectionEnd ? edit.selectionEnd : edit.selectionStart;
    if (edit.text.size() - (end - start) + text.size() > edit.limit)
        return;
    edit.text.replace(start, end - start, text);
    edit.selectionStart = edit.selectionEnd = start + (DWORD)text.size();
}

// The keys and mouse buttons held: as of the last input message the program
// took from its queue (GetKeyState, which the edit controls read too), and
// as the page last reported them (GetAsyncKeyState), as Windows keeps them.
static bool s_keys[256];
static bool s_asyncKeys[256];

// A key or button message's change to a state of the keys.
static void TrackKey(bool *keys, UINT message, WPARAM wParam)
{
    switch (message) {
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        keys[wParam & 0xff] = true;
        break;
    case WM_KEYUP:
    case WM_SYSKEYUP:
        keys[wParam & 0xff] = false;
        break;
    case WM_LBUTTONDOWN:
        keys[VK_LBUTTON] = true;
        break;
    case WM_LBUTTONUP:
        keys[VK_LBUTTON] = false;
        break;
    case WM_RBUTTONDOWN:
        keys[VK_RBUTTON] = true;
        break;
    case WM_RBUTTONUP:
        keys[VK_RBUTTON] = false;
        break;
    case WM_MBUTTONDOWN:
        keys[VK_MBUTTON] = true;
        break;
    case WM_MBUTTONUP:
        keys[VK_MBUTTON] = false;
        break;
    }
}

// What a control tells its parent of a change of its text: EN_UPDATE before
// it is shown, EN_CHANGE after (WM_COMMAND, the identifier and the code).
static void EditNotify(HWND window, const WebEdit &edit)
{
    WebWindow *entry = WindowOf(window);
    if (entry == NULL || entry->parent == NULL)
        return;
    SendMessageW(entry->parent, WM_COMMAND, MAKEWPARAM(edit.id, EN_UPDATE), (LPARAM)window);
    SendMessageW(entry->parent, WM_COMMAND, MAKEWPARAM(edit.id, EN_CHANGE), (LPARAM)window);
}

// Moves the caret's end; with Shift held the anchor stays and the selection
// grows, as in an edit control of Windows.
static void EditMoveCaret(WebEdit &edit, DWORD position)
{
    edit.selectionEnd = position;
    if (!s_keys[VK_SHIFT])
        edit.selectionStart = position;
}

static LRESULT CALLBACK EditWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    WebEdit *edit = EditOf(window);
    if (edit == NULL)
        return DefWindowProcW(window, message, wParam, lParam);
    DWORD length = (DWORD)edit->text.size();
    std::wstring before = edit->text;
    switch (message) {
    case WM_CHAR:
        if (wParam == VK_BACK) {
            if (edit->selectionStart == edit->selectionEnd && edit->selectionStart > 0)
                edit->selectionStart--;
            EditReplaceSelection(*edit, std::wstring());
        } else if (wParam == VK_RETURN) {
            if (edit->multiline)
                EditReplaceSelection(*edit, std::wstring(1, L'\n'));
        } else if (wParam >= 0x20) {
            EditReplaceSelection(*edit, std::wstring(1, (wchar_t)wParam));
        }
        if (edit->text != before)
            EditNotify(window, *edit);
        return 0;
    case WM_KEYDOWN:
        switch (wParam) {
        case VK_LEFT:
            if (edit->selectionStart != edit->selectionEnd && !s_keys[VK_SHIFT])
                EditMoveCaret(*edit, edit->selectionStart < edit->selectionEnd ? edit->selectionStart
                                                                               : edit->selectionEnd);
            else
                EditMoveCaret(*edit, edit->selectionEnd > 0 ? edit->selectionEnd - 1 : 0);
            break;
        case VK_RIGHT:
            if (edit->selectionStart != edit->selectionEnd && !s_keys[VK_SHIFT])
                EditMoveCaret(*edit, edit->selectionStart > edit->selectionEnd ? edit->selectionStart
                                                                               : edit->selectionEnd);
            else
                EditMoveCaret(*edit, edit->selectionEnd < length ? edit->selectionEnd + 1 : length);
            break;
        case VK_HOME:
            EditMoveCaret(*edit, 0);
            break;
        case VK_END:
            EditMoveCaret(*edit, length);
            break;
        case VK_DELETE:
            if (edit->selectionStart == edit->selectionEnd && edit->selectionEnd < length)
                edit->selectionEnd++;
            EditReplaceSelection(*edit, std::wstring());
            if (edit->text != before)
                EditNotify(window, *edit);
            break;
        }
        return 0;
    case EM_GETSEL:
        if (wParam != 0)
            *reinterpret_cast<DWORD *>(wParam) = edit->selectionStart;
        if (lParam != 0)
            *reinterpret_cast<DWORD *>(lParam) = edit->selectionEnd;
        return MAKELONG(edit->selectionStart, edit->selectionEnd);
    case EM_SETSEL: {
        // (0, -1) selects everything; a start of -1 takes the selection away.
        if ((int)wParam == -1) {
            edit->selectionStart = edit->selectionEnd;
            return 0;
        }
        DWORD start = (DWORD)wParam;
        DWORD end = (int)lParam == -1 ? length : (DWORD)lParam;
        edit->selectionStart = start < length ? start : length;
        edit->selectionEnd = end < length ? end : length;
        return 0;
    }
    case EM_LIMITTEXT:
        edit->limit = wParam != 0 ? (DWORD)wParam : 0x7ffffffe;
        return 0;
    case EM_UNDO:
        return FALSE;
    case WM_SETFONT:
        edit->font = (HFONT)wParam;
        return 0;
    case WM_GETFONT:
        return (LRESULT)edit->font;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

// --- the edit controls on the page ------------------------------------------------------------

// Defined in gdi32.cpp: the canvas's CSS font of a font.
std::string WebFontCss(HFONT font);

// clang-format off
// Shows an edit control's text where Windows would draw the control: an
// element over the canvas at the control's rectangle (in the canvas's
// pixels, scaled as the page scales the canvas), in its font and colours,
// with the selection and a blinking caret, scrolled to keep the caret in
// view. It takes no input: the keys still go through the canvas to the
// control. A `shown` of 0 hides it.
EM_JS(void, WebShowEdit, (int shown, int x, int y, int width, int height, const unsigned *text, int length,
                          int anchor, int caret, const char *font, int textColor, int backgroundColor,
                          int multiline), {
    if (typeof document === 'undefined')
        return;
    var canvas = Module['canvas'];
    if (!canvas)
        return;
    var box = Module['webEditBox'];
    if (!box) {
        box = document.createElement('div');
        box.setAttribute('aria-hidden', 'true');
        box.style.cssText = 'position:absolute;display:none;overflow:hidden;pointer-events:none;' +
                            'box-sizing:border-box;padding:0 1px;transform-origin:0 0;line-height:normal;' +
                            'z-index:1;';
        document.body.appendChild(box);
        var style = document.createElement('style');
        style.textContent = '@keyframes webEditBlink { 50% { visibility: hidden; } }';
        document.head.appendChild(style);
        Module['webEditBox'] = box;
        var place = function () { if (box.webPlace) box.webPlace(); };
        window.addEventListener('resize', place);
        window.addEventListener('scroll', place, true);
    }
    if (!shown) {
        box.style.display = 'none';
        box.webPlace = null;
        return;
    }
    var points = [];
    for (var i = 0; i < length; i++)
        points.push(String.fromCodePoint(HEAPU32[(text >> 2) + i]));
    var start = Math.min(anchor, caret);
    var end = Math.max(anchor, caret);
    var colour = function (c) { return 'rgb(' + (c & 255) + ',' + ((c >> 8) & 255) + ',' + ((c >> 16) & 255) + ')'; };
    var fontCss = UTF8ToString(font);
    box.style.font = fontCss || '13px sans-serif';
    box.style.color = colour(textColor);
    box.style.background = colour(backgroundColor);
    box.style.whiteSpace = multiline ? 'pre-wrap' : 'pre';
    box.style.width = width + 'px';
    box.style.height = height + 'px';
    box.textContent = '';
    var add = function (from, to, selected) {
        if (to <= from)
            return;
        var span = document.createElement('span');
        span.textContent = points.slice(from, to).join('');
        if (selected) {
            span.style.background = '#3399ff';
            span.style.color = '#fff';
        }
        box.appendChild(span);
    };
    var caretMark = document.createElement('span');
    caretMark.style.cssText = 'display:inline-block;width:0;height:1.1em;vertical-align:text-bottom;' +
                              'margin-right:-1px;border-left:1px solid ' + colour(textColor) + ';';
    if (start === end)
        caretMark.style.animation = 'webEditBlink 1.06s step-end infinite';
    add(0, start, false);
    if (caret === start)
        box.appendChild(caretMark);
    add(start, end, true);
    if (caret !== start)
        box.appendChild(caretMark);
    add(end, points.length, false);
    box.webPlace = function () {
        var r = canvas.getBoundingClientRect();
        var scale = r.width / canvas.width;
        box.style.left = (r.left + window.scrollX + x * scale) + 'px';
        box.style.top = (r.top + window.scrollY + y * scale) + 'px';
        box.style.transform = 'scale(' + scale + ')';
    };
    box.webPlace();
    box.style.display = 'block';
    // Windows scrolls a line's text to keep the caret in view.
    var left = caretMark.offsetLeft;
    if (left - box.scrollLeft > width - 3)
        box.scrollLeft = left - width + 3;
    else if (left < box.scrollLeft)
        box.scrollLeft = Math.max(0, left - 1);
    var top = caretMark.offsetTop;
    if (top + caretMark.offsetHeight - box.scrollTop > height)
        box.scrollTop = top + caretMark.offsetHeight - height;
    else if (top < box.scrollTop)
        box.scrollTop = top;
});
// clang-format on

// What the page shows of the edit controls: the last state given to it.
struct WebEditOverlay {
    bool shown;
    HWND window;
    RECT rect;
    std::wstring text;
    DWORD anchor, caret;
    std::string font;
    COLORREF textColor, backgroundColor;
};
static WebEditOverlay s_editOverlay;

// The colours the control's parent gives it, as Windows asks for them before
// the control draws (WM_CTLCOLOREDIT, with the control's context): black on
// white unless the parent sets others.
static void EditColors(HWND window, COLORREF *textColor, COLORREF *backgroundColor)
{
    WebWindow *entry = WindowOf(window);
    HDC context = GetDC(window);
    COLORREF oldText = SetTextColor(context, 0x000000);
    COLORREF oldBackground = SetBkColor(context, 0xffffff);
    if (entry != NULL && entry->parent != NULL)
        SendMessageW(entry->parent, WM_CTLCOLOREDIT, (WPARAM)context, (LPARAM)window);
    *textColor = GetTextColor(context) & 0xffffff;
    *backgroundColor = GetBkColor(context) & 0xffffff;
    SetTextColor(context, oldText);
    SetBkColor(context, oldBackground);
    ReleaseDC(window, context);
}

// Shows the focused edit control while it is shown, as Windows draws it over
// the game's window, and hides it otherwise. Called at each turn the page
// gets; the page is told only of changes.
static void EditOverlaySync()
{
    HWND window = s_focus;
    WebEdit *edit = window != NULL ? EditOf(window) : NULL;
    WebWindow *entry = edit != NULL ? WindowOf(window) : NULL;
    WebWindow *parent = entry != NULL && entry->parent != NULL ? WindowOf(entry->parent) : NULL;
    bool shown = entry != NULL && entry->visible && (parent == NULL || parent->visible);
    if (!shown) {
        if (s_editOverlay.shown) {
            WebShowEdit(0, 0, 0, 0, 0, NULL, 0, 0, 0, "", 0, 0, 0);
            s_editOverlay.shown = false;
            s_editOverlay.window = NULL;
        }
        return;
    }
    WebEditOverlay state = s_editOverlay;
    if (!s_editOverlay.shown || s_editOverlay.window != window)
        EditColors(window, &state.textColor, &state.backgroundColor);
    state.shown = true;
    state.window = window;
    state.rect = entry->rect;
    state.text = edit->password ? std::wstring(edit->text.size(), L'*') : edit->text;
    state.anchor = edit->selectionStart;
    state.caret = edit->selectionEnd;
    state.font = WebFontCss(edit->font);
    if (s_editOverlay.shown && s_editOverlay.window == state.window && s_editOverlay.text == state.text &&
        s_editOverlay.anchor == state.anchor && s_editOverlay.caret == state.caret &&
        s_editOverlay.font == state.font && memcmp(&s_editOverlay.rect, &state.rect, sizeof state.rect) == 0 &&
        s_editOverlay.textColor == state.textColor && s_editOverlay.backgroundColor == state.backgroundColor)
        return;
    s_editOverlay = state;
    std::vector<unsigned> characters(state.text.begin(), state.text.end());
    WebShowEdit(1, state.rect.left, state.rect.top, state.rect.right - state.rect.left,
                state.rect.bottom - state.rect.top, characters.data(), (int)characters.size(), (int)state.anchor,
                (int)state.caret, state.font.c_str(), (int)state.textColor, (int)state.backgroundColor,
                edit->multiline);
}

// The canvas takes the main window's client size; the page scales it.
EM_JS(void, WebSetCanvasSize, (int width, int height), {
    var canvas = Module['canvas'];
    if (canvas) {
        canvas.width = width;
        canvas.height = height;
    }
});

EM_JS(void, WebSetTitle, (const char *title), {
    if (typeof document !== 'undefined')
        document.title = UTF8ToString(title);
});

// The pointer's look over the canvas, as the page's CSS cursor: the arrow
// for a cursor of Windows (every one the game loads is the arrow, as
// LoadCursorW gives it), none for null. The device's own cursor
// (IDirect3DDevice9::ShowCursor, webgl.js) sets it too; the last call wins.
EM_JS(void, WebSetCanvasCursor, (int arrow), {
    var canvas = Module['canvas'];
    if (canvas && canvas.style)
        canvas.style.cursor = arrow ? 'default' : 'none';
    if (typeof Module['pointerLook'] === 'function')
        Module['pointerLook']();
});

ATOM WINAPI RegisterClassW(const WNDCLASSW *windowClass)
{
    if (windowClass == NULL || windowClass->lpszClassName == NULL)
        return 0;
    WebClass &entry = s_classes[windowClass->lpszClassName];
    entry.procedure = windowClass->lpfnWndProc;
    entry.cursor = windowClass->hCursor;
    return (ATOM)s_classes.size();
}

LRESULT WINAPI SendMessageW(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    WebWindow *target = WindowOf(window);
    if (target == NULL || target->procedure == NULL)
        return 0;
    return target->procedure(window, message, wParam, lParam);
}

static LPARAM SizeParameter(const WebWindow &window)
{
    return MAKELPARAM(window.rect.right - window.rect.left, window.rect.bottom - window.rect.top);
}

HWND WINAPI CreateWindowExW(DWORD exStyle, LPCWSTR className, LPCWSTR title, DWORD style, int x, int y, int width,
                            int height, HWND parent, HMENU menu, HINSTANCE, LPVOID)
{
    std::map<std::wstring, WebClass>::iterator found = s_classes.find(className != NULL ? className : L"");
    if (found == s_classes.end() && className != NULL && wcscasecmp(className, L"STATIC") == 0) {
        // The system's class of the static controls (the game makes one,
        // the "InputDisabledWindow"): a window that draws nothing.
        WebClass &entry = s_classes[L"STATIC"];
        entry.procedure = DefWindowProcW;
        entry.cursor = NULL;
        found = s_classes.find(L"STATIC");
    }
    bool isEdit = className != NULL && wcscasecmp(className, L"EDIT") == 0;
    if (found == s_classes.end() && isEdit) {
        WebClass &entry = s_classes[L"EDIT"];
        entry.procedure = EditWindowProc;
        entry.cursor = NULL;
        found = s_classes.find(L"EDIT");
    }
    if (found == s_classes.end()) {
        SetLastError(1407);     // ERROR_CANNOT_FIND_WND_CLASS
        return NULL;
    }
    HWND window = reinterpret_cast<HWND>(s_nextWindow++);
    WebWindow &entry = s_windows[window];
    entry.className = found->first;
    entry.parent = parent;
    entry.procedure = found->second.procedure;
    entry.style = style;
    entry.exStyle = exStyle;
    entry.userData = 0;
    if (x == CW_USEDEFAULT)
        x = 0;
    if (y == CW_USEDEFAULT)
        y = 0;
    if (width == CW_USEDEFAULT)
        width = 1024;
    if (height == CW_USEDEFAULT)
        height = 768;
    entry.rect.left = x;
    entry.rect.top = y;
    entry.rect.right = x + width;
    entry.rect.bottom = y + height;
    entry.visible = false;
    entry.maximized = false;
    entry.invalid = true;
    if (parent == NULL && s_mainWindow == NULL) {
        s_mainWindow = window;
        WebSetCanvasSize(width, height);
        WebSetTitle(Narrow(title).c_str());
    }
    if (isEdit) {
        WebEdit &edit = s_edits[window];
        edit.selectionStart = edit.selectionEnd = 0;
        edit.limit = 30000;
        edit.multiline = (style & ES_MULTILINE) != 0;
        edit.password = (style & ES_PASSWORD) != 0;
        edit.font = NULL;
        edit.id = (int)(intptr_t)menu;
    }
    SendMessageW(window, WM_CREATE, 0, 0);
    return window;
}

HWND WINAPI CreateWindowExA(DWORD exStyle, LPCSTR className, LPCSTR title, DWORD style, int x, int y, int width,
                            int height, HWND parent, HMENU menu, HINSTANCE instance, LPVOID parameter)
{
    return CreateWindowExW(exStyle, Widen(className).c_str(), Widen(title).c_str(), style, x, y, width, height,
                           parent, menu, instance, parameter);
}

BOOL WINAPI DestroyWindow(HWND window)
{
    if (WindowOf(window) == NULL)
        return FALSE;
    SendMessageW(window, WM_DESTROY, 0, 0);
    s_windows.erase(window);
    s_edits.erase(window);
    if (s_focus == window)
        s_focus = NULL;
    if (window == s_mainWindow)
        s_mainWindow = NULL;
    return TRUE;
}

BOOL WINAPI IsWindow(HWND window)
{
    return WindowOf(window) != NULL;
}

BOOL WINAPI IsIconic(HWND)
{
    return FALSE;
}

BOOL WINAPI IsZoomed(HWND window)
{
    WebWindow *entry = WindowOf(window);
    return entry != NULL && entry->maximized;
}

// The first showing activates the window and gives it its size, as Windows
// does.
BOOL WINAPI ShowWindow(HWND window, int command)
{
    WebWindow *entry = WindowOf(window);
    if (entry == NULL)
        return FALSE;
    bool wasVisible = entry->visible;
    entry->visible = command != SW_HIDE;
    entry->maximized = command == SW_MAXIMIZE;
    if (entry->parent != NULL)
        return wasVisible;
    if (entry->visible && !wasVisible) {
        SendMessageW(window, WM_SHOWWINDOW, TRUE, 0);
        SendMessageW(window, WM_ACTIVATEAPP, TRUE, 0);
        SendMessageW(window, WM_ACTIVATE, WA_ACTIVE, 0);
        s_focus = window;
        SendMessageW(window, WM_SETFOCUS, 0, 0);
        WebWindow *shown = WindowOf(window);
        if (shown != NULL)
            SendMessageW(window, WM_SIZE, shown->maximized ? SIZE_MAXIMIZED : SIZE_RESTORED, SizeParameter(*shown));
    }
    return wasVisible;
}

// The demo's locks on the setup screen, again before a paint (demolimits.cpp).
void WebDemoBeforePaint();

BOOL WINAPI UpdateWindow(HWND window)
{
    WebWindow *entry = WindowOf(window);
    if (entry == NULL)
        return FALSE;
    if (entry->invalid) {
        WebDemoBeforePaint();
        SendMessageW(window, WM_PAINT, 0, 0);
        // The page's loading notice goes once the game has painted.
        static bool painted = false;
        if (!painted) {
            painted = true;
            EM_ASM({ Module.gamePainted = true; });
        }
    }
    return TRUE;
}

HWND WINAPI SetFocus(HWND window)
{
    HWND previous = s_focus;
    s_focus = window;
    return previous;
}

BOOL WINAPI SetForegroundWindow(HWND)
{
    return TRUE;
}

BOOL WINAPI BringWindowToTop(HWND)
{
    return TRUE;
}

HWND WINAPI GetLastActivePopup(HWND window)
{
    return window;
}

// No other copy of the game runs in this tab.
HWND WINAPI FindWindowA(LPCSTR, LPCSTR)
{
    return NULL;
}

HWND WINAPI GetFocus(void)
{
    return s_focus;
}

// The page's one window is the active one when it has the focus.
HWND WINAPI GetActiveWindow(void)
{
    return s_focus;
}

BOOL WINAPI SetWindowTextW(HWND window, LPCWSTR text)
{
    if (WebEdit *edit = EditOf(window)) {
        edit->text = text != NULL ? text : L"";
        edit->selectionStart = edit->selectionEnd = 0;
        return TRUE;
    }
    if (window == s_mainWindow)
        WebSetTitle(Narrow(text).c_str());
    return WindowOf(window) != NULL;
}

int WINAPI GetWindowTextLengthW(HWND window)
{
    WebEdit *edit = EditOf(window);
    return edit != NULL ? (int)edit->text.size() : 0;
}

int WINAPI GetWindowTextW(HWND window, LPWSTR text, int size)
{
    if (text == NULL || size <= 0)
        return 0;
    WebEdit *edit = EditOf(window);
    int length = edit != NULL ? (int)edit->text.size() : 0;
    if (length > size - 1)
        length = size - 1;
    if (edit != NULL)
        wmemcpy(text, edit->text.c_str(), length);
    text[length] = 0;
    return length;
}

LRESULT WINAPI CallWindowProcW(WNDPROC procedure, HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    return procedure != NULL ? procedure(window, message, wParam, lParam) : 0;
}

BOOL WINAPI MoveWindow(HWND window, int x, int y, int width, int height, BOOL)
{
    WebWindow *entry = WindowOf(window);
    if (entry == NULL)
        return FALSE;
    entry->rect.left = x;
    entry->rect.top = y;
    entry->rect.right = x + width;
    entry->rect.bottom = y + height;
    return TRUE;
}

BOOL WINAPI MessageBeep(UINT)
{
    return TRUE;
}

BOOL WINAPI SetWindowTextA(HWND window, LPCSTR text)
{
    if (window == s_mainWindow)
        WebSetTitle(text != NULL ? text : "");
    return WindowOf(window) != NULL;
}

LONG WINAPI GetWindowLongW(HWND window, int index)
{
    WebWindow *entry = WindowOf(window);
    if (entry == NULL)
        return 0;
    switch (index) {
    case GWL_STYLE:
        return (LONG)entry->style;
    case GWL_EXSTYLE:
        return (LONG)entry->exStyle;
    case GWL_USERDATA:
        return entry->userData;
    case GWL_WNDPROC:
        return (LONG)(intptr_t)entry->procedure;
    }
    return 0;
}

LONG WINAPI SetWindowLongW(HWND window, int index, LONG value)
{
    WebWindow *entry = WindowOf(window);
    if (entry == NULL)
        return 0;
    LONG previous = GetWindowLongW(window, index);
    switch (index) {
    case GWL_STYLE:
        entry->style = (DWORD)value;
        break;
    case GWL_EXSTYLE:
        entry->exStyle = (DWORD)value;
        break;
    case GWL_USERDATA:
        entry->userData = value;
        break;
    case GWL_WNDPROC:
        entry->procedure = (WNDPROC)(intptr_t)value;
        break;
    }
    return previous;
}

BOOL WINAPI SetWindowPos(HWND window, HWND, int x, int y, int width, int height, UINT flags)
{
    WebWindow *entry = WindowOf(window);
    if (entry == NULL)
        return FALSE;
    int oldWidth = entry->rect.right - entry->rect.left;
    int oldHeight = entry->rect.bottom - entry->rect.top;
    if (!(flags & SWP_NOMOVE)) {
        entry->rect.left = x;
        entry->rect.top = y;
    }
    int newWidth = flags & SWP_NOSIZE ? oldWidth : width;
    int newHeight = flags & SWP_NOSIZE ? oldHeight : height;
    entry->rect.right = entry->rect.left + newWidth;
    entry->rect.bottom = entry->rect.top + newHeight;
    if (newWidth != oldWidth || newHeight != oldHeight) {
        if (window == s_mainWindow)
            WebSetCanvasSize(newWidth, newHeight);
        SendMessageW(window, WM_SIZE, SIZE_RESTORED, SizeParameter(*entry));
    }
    return TRUE;
}

// A window has no frame here: its client area is the window.
BOOL WINAPI AdjustWindowRect(LPRECT, DWORD, BOOL)
{
    return TRUE;
}

BOOL WINAPI GetWindowRect(HWND window, LPRECT rect)
{
    WebWindow *entry = WindowOf(window);
    if (entry == NULL)
        return FALSE;
    *rect = entry->rect;
    return TRUE;
}

BOOL WINAPI GetClientRect(HWND window, LPRECT rect)
{
    WebWindow *entry = WindowOf(window);
    if (entry == NULL)
        return FALSE;
    rect->left = 0;
    rect->top = 0;
    rect->right = entry->rect.right - entry->rect.left;
    rect->bottom = entry->rect.bottom - entry->rect.top;
    return TRUE;
}

BOOL WINAPI InvalidateRect(HWND window, const RECT *, BOOL)
{
    WebWindow *entry = WindowOf(window);
    if (entry != NULL)
        entry->invalid = true;
    return entry != NULL || window == NULL;
}

BOOL WINAPI ValidateRect(HWND window, const RECT *)
{
    WebWindow *entry = WindowOf(window);
    if (entry != NULL)
        entry->invalid = false;
    return TRUE;
}

// The class's cursor, which Windows shows over its windows; null leaves the
// cursor to the program (the draw system's own, MousePointer::reset).
DWORD WINAPI SetClassLongW(HWND window, int index, LONG value)
{
    WebWindow *entry = WindowOf(window);
    if (entry == NULL || index != GCL_HCURSOR)
        return 0;
    WebClass &windowClass = s_classes[entry->className];
    HCURSOR previous = windowClass.cursor;
    windowClass.cursor = reinterpret_cast<HCURSOR>((intptr_t)value);
    if (windowClass.cursor != NULL)
        WebSetCanvasCursor(1);
    return (DWORD)(intptr_t)previous;
}

HCURSOR WINAPI SetCursor(HCURSOR cursor)
{
    static HCURSOR current;
    HCURSOR previous = current;
    current = cursor;
    WebSetCanvasCursor(cursor != NULL);
    return previous;
}

// The page cannot hold the pointer in the canvas (a pointer lock is another
// way of using the mouse): the game's mouse stays free.
BOOL WINAPI ClipCursor(const RECT *)
{
    return TRUE;
}

// Handles for the resources of the program, which the browser does not
// have: never null, never used.
HCURSOR WINAPI LoadCursorW(HINSTANCE, LPCWSTR)
{
    return reinterpret_cast<HCURSOR>(0x1001);
}

HICON WINAPI LoadIconA(HINSTANCE, LPCSTR)
{
    return reinterpret_cast<HICON>(0x1002);
}

HGDIOBJ WINAPI GetStockObject(int)
{
    return reinterpret_cast<HGDIOBJ>(0x1003);
}

// GDI lines (the objects' debugging frames, stat_obj.cpp): not drawn in the
// browser.
BOOL WINAPI MoveToEx(HDC, int, int, LPPOINT point)
{
    if (point != NULL) {
        point->x = 0;
        point->y = 0;
    }
    return TRUE;
}

BOOL WINAPI LineTo(HDC, int, int)
{
    return TRUE;
}

int WINAPI FillRect(HDC, const RECT *, HBRUSH)
{
    return 1;
}

DWORD WINAPI GetWindowThreadProcessId(HWND, LPDWORD processId)
{
    if (processId != NULL)
        *processId = 1;
    return 1;
}

LRESULT WINAPI DefWindowProcW(HWND window, UINT message, WPARAM, LPARAM)
{
    if (message == WM_CLOSE)
        DestroyWindow(window);
    return 0;
}

// --- the screen -------------------------------------------------------------------------

int WINAPI GetSystemMetrics(int index)
{
    switch (index) {
    case SM_CXSCREEN:
    case SM_CXVIRTUALSCREEN:
        return kScreenWidth;
    case SM_CYSCREEN:
    case SM_CYVIRTUALSCREEN:
        return kScreenHeight;
    case SM_CXHSCROLL:
        return 17;
    }
    return 0;
}

BOOL WINAPI SystemParametersInfoW(UINT action, UINT, PVOID value, UINT)
{
    switch (action) {
    case SPI_GETWORKAREA: {
        RECT *area = static_cast<RECT *>(value);
        area->left = 0;
        area->top = 0;
        area->right = kScreenWidth;
        area->bottom = kScreenHeight;
        return TRUE;
    }
    case SPI_GETSCREENSAVEACTIVE:
    case SPI_GETLOWPOWERACTIVE:
        *static_cast<BOOL *>(value) = FALSE;
        return TRUE;
    }
    return TRUE;
}

HMONITOR WINAPI MonitorFromPoint(POINT, DWORD)
{
    return reinterpret_cast<HMONITOR>(1);
}

HMONITOR WINAPI MonitorFromWindow(HWND, DWORD)
{
    return reinterpret_cast<HMONITOR>(1);
}

// The display's mode: the screen's size, 32-bit, at 60 Hz (the draw system
// times its frames by it, TDrawSystem::UpdateRefreshRate).
BOOL WINAPI EnumDisplaySettingsW(LPCWSTR, DWORD mode, DEVMODEW *settings)
{
    if (mode != ENUM_CURRENT_SETTINGS && mode != 0)
        return FALSE;
    WORD size = settings->dmSize;
    memset(settings, 0, sizeof *settings);
    settings->dmSize = size != 0 ? size : sizeof *settings;
    settings->dmFields = 0x00040000 | 0x00080000 | 0x00100000 | 0x00400000;  // DM_BITSPERPEL, DM_PELSWIDTH,
                                                                            // DM_PELSHEIGHT, DM_DISPLAYFREQUENCY
    settings->dmBitsPerPel = 32;
    settings->dmPelsWidth = kScreenWidth;
    settings->dmPelsHeight = kScreenHeight;
    settings->dmDisplayFrequency = 60;
    return TRUE;
}

BOOL WINAPI GetMonitorInfoW(HMONITOR, LPMONITORINFO info)
{
    RECT screen = {0, 0, kScreenWidth, kScreenHeight};
    info->rcMonitor = screen;
    info->rcWork = screen;
    info->dwFlags = MONITORINFOF_PRIMARY;
    return TRUE;
}

// --- messages ---------------------------------------------------------------------------

struct WebTimer {
    HWND window;
    UINT_PTR id;
    UINT elapse;
    TIMERPROC procedure;
    double due;
};

static std::deque<MSG> s_queue;
static std::vector<WebTimer> s_timers;
static unsigned int s_keyCharacters[256];    // the character of each key's last press
static POINT s_cursor;
static double s_lastYield;

static void Post(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    MSG entry;
    entry.hwnd = window;
    entry.message = message;
    entry.wParam = wParam;
    entry.lParam = lParam;
    entry.time = (DWORD)emscripten_get_now();
    entry.pt = s_cursor;
    s_queue.push_back(entry);
}

void WINAPI PostQuitMessage(int exitCode)
{
    Post(NULL, WM_QUIT, (WPARAM)exitCode, 0);
}

UINT_PTR WINAPI SetTimer(HWND window, UINT_PTR id, UINT elapse, TIMERPROC procedure)
{
    for (WebTimer &timer : s_timers) {
        if (timer.window == window && timer.id == id) {
            timer.elapse = elapse;
            timer.procedure = procedure;
            timer.due = emscripten_get_now() + elapse;
            return id;
        }
    }
    WebTimer timer = {window, id, elapse, procedure, emscripten_get_now() + elapse};
    s_timers.push_back(timer);
    return id != 0 ? id : s_timers.size();
}

BOOL WINAPI KillTimer(HWND window, UINT_PTR id)
{
    for (size_t i = 0; i < s_timers.size(); i++) {
        if (s_timers[i].window == window && s_timers[i].id == id) {
            s_timers.erase(s_timers.begin() + i);
            return TRUE;
        }
    }
    return FALSE;
}

// The game's Sleep gives its time to the page there and then (the game's
// three Sleeps, in Game::update, the main loop's wait and TDrawSystem::Paint,
// all run under the main loop, which JSPI can pause). Deferring it
// to the next PeekMessageW would make Game::update's wait for the tick's end, which
// sleeps then spins until the time is up, spin for the whole wait and then
// sleep again: a third of the busy time of a game went to that spin.
void WINAPI Sleep(DWORD milliseconds)
{
    emscripten_sleep(milliseconds);
    s_lastYield = emscripten_get_now();
}

// Yields to the page when it has not yielded for a frame's time (the page
// then runs its events and draws).
static void YieldToPage()
{
    EditOverlaySync();
    double now = emscripten_get_now();
    if (now - s_lastYield >= 16.0) {
        emscripten_sleep(0);
        s_lastYield = emscripten_get_now();
    }
}

// The page's launcher (launcher.cpp): nothing unless the page asks for a game.
void WebLauncherPoll();

BOOL WINAPI PeekMessageW(LPMSG message, HWND window, UINT first, UINT last, UINT remove)
{
    YieldToPage();
    WebLauncherPoll();
    for (std::deque<MSG>::iterator i = s_queue.begin(); i != s_queue.end(); ++i) {
        bool forWindow = window == NULL || i->hwnd == window;
        bool inRange = (first == 0 && last == 0) || (i->message >= first && i->message <= last);
        if (forWindow && inRange) {
            *message = *i;
            if (remove & PM_REMOVE) {
                s_queue.erase(i);
                TrackKey(s_keys, message->message, message->wParam);
            }
            return TRUE;
        }
    }
    // With nothing posted, Windows hands out the timers that are due, then a
    // paint.
    double now = emscripten_get_now();
    for (WebTimer &timer : s_timers) {
        if (now >= timer.due && (window == NULL || timer.window == window)) {
            timer.due = now + timer.elapse;
            message->hwnd = timer.window;
            message->message = WM_TIMER;
            message->wParam = timer.id;
            message->lParam = (LPARAM)(intptr_t)timer.procedure;
            message->time = (DWORD)now;
            message->pt = s_cursor;
            return TRUE;
        }
    }
    for (std::map<HWND, WebWindow>::iterator i = s_windows.begin(); i != s_windows.end(); ++i) {
        if (i->second.invalid && i->second.visible && (window == NULL || i->first == window)) {
            message->hwnd = i->first;
            message->message = WM_PAINT;
            message->wParam = 0;
            message->lParam = 0;
            message->time = (DWORD)now;
            message->pt = s_cursor;
            return TRUE;
        }
    }
    return FALSE;
}

BOOL WINAPI PostMessageW(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (window != NULL && WindowOf(window) == NULL)
        return FALSE;
    Post(window, message, wParam, lParam);
    return TRUE;
}

// The window that gets the mouse's messages while a button is held. The
// canvas gets them anyway while the pointer is over it; it is kept only to
// be given back.
static HWND s_capture;

HWND WINAPI SetCapture(HWND window)
{
    HWND previous = s_capture;
    s_capture = window;
    return previous;
}

BOOL WINAPI ReleaseCapture(void)
{
    s_capture = NULL;
    return TRUE;
}

// A key that makes a character posts it after the key, as WM_CHAR.
BOOL WINAPI TranslateMessage(const MSG *message)
{
    if (message->message != WM_KEYDOWN && message->message != WM_SYSKEYDOWN)
        return FALSE;
    unsigned int character = s_keyCharacters[message->wParam & 0xff];
    if (character == 0)
        return FALSE;
    Post(message->hwnd, WM_CHAR, character, message->lParam);
    return TRUE;
}

LRESULT WINAPI DispatchMessageW(const MSG *message)
{
    if (message->message == WM_TIMER && message->lParam != 0) {
        reinterpret_cast<TIMERPROC>((intptr_t)message->lParam)(message->hwnd, WM_TIMER, message->wParam,
                                                                message->time);
        return 0;
    }
    return SendMessageW(message->hwnd, message->message, message->wParam, message->lParam);
}

// The pointer on the screen: where it last was over the canvas, from the
// main window's corner (a window has no frame here).
// Windows' default: the hotkeys' screen blinks its caret at this rate.
UINT WINAPI GetCaretBlinkTime(void)
{
    return 530;
}

BOOL WINAPI GetCursorPos(POINT *point)
{
    WebWindow *main = WindowOf(s_mainWindow);
    point->x = s_cursor.x + (main != NULL ? main->rect.left : 0);
    point->y = s_cursor.y + (main != NULL ? main->rect.top : 0);
    return TRUE;
}

// The page cannot move the pointer: the game is told it is where it asked
// until the mouse next moves.
BOOL WINAPI SetCursorPos(int x, int y)
{
    WebWindow *main = WindowOf(s_mainWindow);
    s_cursor.x = x - (main != NULL ? main->rect.left : 0);
    s_cursor.y = y - (main != NULL ? main->rect.top : 0);
    return TRUE;
}

BOOL WINAPI ScreenToClient(HWND window, POINT *point)
{
    WebWindow *entry = WindowOf(window);
    if (entry == NULL)
        return FALSE;
    point->x -= entry->rect.left;
    point->y -= entry->rect.top;
    return TRUE;
}

BOOL WINAPI ClientToScreen(HWND window, POINT *point)
{
    WebWindow *entry = WindowOf(window);
    if (entry == NULL)
        return FALSE;
    point->x += entry->rect.left;
    point->y += entry->rect.top;
    return TRUE;
}

SHORT WINAPI GetKeyState(int key)
{
    return s_keys[key & 0xff] ? (SHORT)0x8000 : 0;
}

SHORT WINAPI GetAsyncKeyState(int key)
{
    return s_asyncKeys[key & 0xff] ? (SHORT)0x8000 : 0;
}

// The state of every key as the thread took it from its queue: the high bit
// for a key down (no toggled bits).
BOOL WINAPI GetKeyboardState(BYTE *keys)
{
    for (int key = 0; key < 256; key++)
        keys[key] = s_keys[key] ? 0x80 : 0;
    return TRUE;
}

// The keys' scan codes and names, as Windows has them for a US keyboard
// (the names GetKeyNameText gives; an extended key's 0xe0 prefix is bit 24
// of the key data, 0x1000000).
struct WebKeyName {
    UINT key;
    UINT scanCode;
    const wchar_t *name;
    const wchar_t *extendedName;
};

static const WebKeyName s_keyNames[] = {
    {0x08, 0x0e, L"Backspace", NULL}, {0x09, 0x0f, L"Tab", NULL}, {0x0d, 0x1c, L"Enter", L"Num Enter"},
    {0x10, 0x2a, L"Shift", NULL}, {0x11, 0x1d, L"Ctrl", L"Right Ctrl"}, {0x12, 0x38, L"Alt", L"Right Alt"},
    {0x13, 0x45, L"Pause", NULL}, {0x14, 0x3a, L"Caps Lock", NULL}, {0x1b, 0x01, L"Esc", NULL},
    {0x20, 0x39, L"Space", NULL}, {0x21, 0x49, L"Num 9", L"Page Up"}, {0x22, 0x51, L"Num 3", L"Page Down"},
    {0x23, 0x4f, L"Num 1", L"End"}, {0x24, 0x47, L"Num 7", L"Home"}, {0x25, 0x4b, L"Num 4", L"Left"},
    {0x26, 0x48, L"Num 8", L"Up"}, {0x27, 0x4d, L"Num 6", L"Right"}, {0x28, 0x50, L"Num 2", L"Down"},
    {0x2c, 0x54, L"Sys Req", NULL}, {0x2d, 0x52, L"Num 0", L"Insert"}, {0x2e, 0x53, L"Num Del", L"Delete"},
    {0x30, 0x0b, L"0", NULL}, {0x31, 0x02, L"1", NULL}, {0x32, 0x03, L"2", NULL}, {0x33, 0x04, L"3", NULL},
    {0x34, 0x05, L"4", NULL}, {0x35, 0x06, L"5", NULL}, {0x36, 0x07, L"6", NULL}, {0x37, 0x08, L"7", NULL},
    {0x38, 0x09, L"8", NULL}, {0x39, 0x0a, L"9", NULL},
    {0x41, 0x1e, L"A", NULL}, {0x42, 0x30, L"B", NULL}, {0x43, 0x2e, L"C", NULL}, {0x44, 0x20, L"D", NULL},
    {0x45, 0x12, L"E", NULL}, {0x46, 0x21, L"F", NULL}, {0x47, 0x22, L"G", NULL}, {0x48, 0x23, L"H", NULL},
    {0x49, 0x17, L"I", NULL}, {0x4a, 0x24, L"J", NULL}, {0x4b, 0x25, L"K", NULL}, {0x4c, 0x26, L"L", NULL},
    {0x4d, 0x32, L"M", NULL}, {0x4e, 0x31, L"N", NULL}, {0x4f, 0x18, L"O", NULL}, {0x50, 0x19, L"P", NULL},
    {0x51, 0x10, L"Q", NULL}, {0x52, 0x13, L"R", NULL}, {0x53, 0x1f, L"S", NULL}, {0x54, 0x14, L"T", NULL},
    {0x55, 0x16, L"U", NULL}, {0x56, 0x2f, L"V", NULL}, {0x57, 0x11, L"W", NULL}, {0x58, 0x2d, L"X", NULL},
    {0x59, 0x15, L"Y", NULL}, {0x5a, 0x2c, L"Z", NULL},
    {0x60, 0x52, L"Num 0", L"Insert"}, {0x61, 0x4f, L"Num 1", L"End"}, {0x62, 0x50, L"Num 2", L"Down"},
    {0x63, 0x51, L"Num 3", L"Page Down"}, {0x64, 0x4b, L"Num 4", L"Left"}, {0x65, 0x4c, L"Num 5", NULL},
    {0x66, 0x4d, L"Num 6", L"Right"}, {0x67, 0x47, L"Num 7", L"Home"}, {0x68, 0x48, L"Num 8", L"Up"},
    {0x69, 0x49, L"Num 9", L"Page Up"}, {0x6a, 0x37, L"Num *", L"Prnt Scrn"}, {0x6b, 0x4e, L"Num +", NULL},
    {0x6d, 0x4a, L"Num -", NULL}, {0x6e, 0x53, L"Num Del", L"Delete"}, {0x6f, 0x35, L"/", L"Num /"},
    {0x70, 0x3b, L"F1", NULL}, {0x71, 0x3c, L"F2", NULL}, {0x72, 0x3d, L"F3", NULL}, {0x73, 0x3e, L"F4", NULL},
    {0x74, 0x3f, L"F5", NULL}, {0x75, 0x40, L"F6", NULL}, {0x76, 0x41, L"F7", NULL}, {0x77, 0x42, L"F8", NULL},
    {0x78, 0x43, L"F9", NULL}, {0x79, 0x44, L"F10", NULL}, {0x7a, 0x57, L"F11", NULL}, {0x7b, 0x58, L"F12", NULL},
    {0x90, 0x45, L"Pause", L"Num Lock"}, {0x91, 0x46, L"Scroll Lock", NULL},
    {0xba, 0x27, L";", NULL}, {0xbb, 0x0d, L"=", NULL}, {0xbc, 0x33, L",", NULL}, {0xbd, 0x0c, L"-", NULL},
    {0xbe, 0x34, L".", NULL}, {0xbf, 0x35, L"/", L"Num /"}, {0xc0, 0x29, L"`", NULL}, {0xdb, 0x1a, L"[", NULL},
    {0xdc, 0x2b, L"\\", NULL}, {0xdd, 0x1b, L"]", NULL}, {0xde, 0x28, L"'", NULL},
};

// A virtual key's scan code (the only mapping the game asks for), 0 for a
// key without one.
UINT WINAPI MapVirtualKeyW(UINT code, UINT mapType)
{
    if (mapType != MAPVK_VK_TO_VSC)
        return 0;
    for (const WebKeyName &entry : s_keyNames) {
        if (entry.key == code)
            return entry.scanCode;
    }
    return 0;
}

// The character a key makes without modifiers: a digit or a letter in lower
// case; nothing for the rest.
int WINAPI ToAscii(UINT key, UINT scanCode, const BYTE *keyState, LPWORD character, UINT flags)
{
    if (key >= '0' && key <= '9') {
        *character = (WORD)key;
        return 1;
    }
    if (key >= 'A' && key <= 'Z') {
        *character = (WORD)(key - 'A' + 'a');
        return 1;
    }
    return 0;
}

// The name of a key by its scan code (bits 16 to 23 of the key data, bit 24
// for an extended key; bit 25, "don't care" about left and right, changes
// nothing here). The length copied, 0 for a key without a name.
int WINAPI GetKeyNameTextW(LONG keyData, LPWSTR text, int size)
{
    UINT scanCode = ((UINT)keyData >> 16) & 0xff;
    bool extended = (keyData & 0x1000000) != 0;
    for (const WebKeyName &entry : s_keyNames) {
        if (entry.scanCode != scanCode)
            continue;
        const wchar_t *name = extended ? entry.extendedName : entry.name;
        if (name == NULL)
            continue;
        int length = 0;
        while (name[length] != 0 && length + 1 < size) {
            text[length] = name[length];
            length++;
        }
        if (size > 0)
            text[length] = 0;
        return length;
    }
    if (size > 0)
        text[0] = 0;
    return 0;
}

// The page is the program's only window, and in front while it runs.
HWND WINAPI GetForegroundWindow(void)
{
    return s_mainWindow;
}

// --- the page's input --------------------------------------------------------------------

// What the page's listeners call (platform/web/shell.html sets them up through
// WebListen): a message for the main window, with the key or the mouse
// position, and for a key the character it makes.
extern "C" EMSCRIPTEN_KEEPALIVE void WebInput(UINT message, WPARAM wParam, LPARAM lParam, unsigned int character)
{
    TrackKey(s_asyncKeys, message, wParam);
    if (message == WM_KEYDOWN || message == WM_SYSKEYDOWN)
        s_keyCharacters[wParam & 0xff] = character;
    if (message >= WM_MOUSEMOVE && message <= WM_MBUTTONDBLCLK) {
        s_cursor.x = (short)LOWORD(lParam);
        s_cursor.y = (short)HIWORD(lParam);
    }
    // The keys go to the focused edit control, when one has the focus.
    bool key = message >= WM_KEYFIRST && message <= WM_KEYLAST;
    if (key && s_focus != NULL && EditOf(s_focus) != NULL) {
        Post(s_focus, message, wParam, lParam);
        return;
    }
    if (s_mainWindow != NULL)
        Post(s_mainWindow, message, wParam, lParam);
}

// Sets up the canvas's listeners: the mouse in the canvas's own pixels (the
// page may show it scaled), the keys as Windows' virtual-key codes (the
// browser's keyCode), and the focus.
//
// The pointer held (the browser's pointer lock; Module.capturePointer, asked
// for by the page: unless the player turns it off there): Windows stops the
// pointer at the screen's edge, where the game scrolls its map; a browser's
// goes on, to the system's Dock or the browser's own bars. Held, the
// browser hides its pointer and gives its movements only: the place is kept
// here, in the canvas's pixels and stopped at its edges, the game hears of
// that place, and the pointer's picture (the device's cursor, or an arrow)
// is drawn there by an element over the page. Escape lets it go (the
// browser's rule); with Module.pointerWanted a press on the canvas takes it
// back. Module.pointerPlace(event) gives the place either way, for the
// page's own clicks on the canvas (demo/source.js).
EM_JS(void, WebListen, (void), {
    var canvas = Module['canvas'];
    if (!canvas || canvas.webListening)
        return;
    canvas.webListening = true;
    canvas.tabIndex = 0;
    // Once the program has stopped (exit, abort, a stop), input is dropped:
    // calling in would log an assertion per mouse move and bury the cause.
    var send = function (message, wParam, lParam, character) {
        if (Module['webStopped'])
            return;
        Module['_WebInput'](message, wParam, lParam, character || 0);
    };
    var held = false;       // the canvas holds the pointer
    var at = [0, 0];        // the pointer's place, in the canvas's pixels
    var mark = null;        // the element that shows the pointer while it is held
    var arrow = null;       // the arrow's picture, drawn once
    var position = function (event) {
        if (!held) {
            var box = canvas.getBoundingClientRect();
            at[0] = (event.clientX - box.left) * canvas.width / box.width;
            at[1] = (event.clientY - box.top) * canvas.height / box.height;
        }
        var x = Math.max(0, Math.min(canvas.width - 1, Math.round(at[0])));
        var y = Math.max(0, Math.min(canvas.height - 1, Math.round(at[1])));
        return (x & 0xffff) | ((y & 0xffff) << 16);
    };
    var drawArrow = function () {
        var picture = document.createElement('canvas');
        picture.width = 16;
        picture.height = 24;
        var pen = picture.getContext('2d');
        pen.beginPath();
        pen.moveTo(1.5, 1.5);
        pen.lineTo(1.5, 18.5);
        pen.lineTo(5.7, 14.6);
        pen.lineTo(8.6, 21.2);
        pen.lineTo(11.2, 20.1);
        pen.lineTo(8.3, 13.6);
        pen.lineTo(14, 13.6);
        pen.closePath();
        pen.fillStyle = 'white';
        pen.fill();
        pen.strokeStyle = 'black';
        pen.lineWidth = 1.2;
        pen.stroke();
        return picture.toDataURL();
    };
    // The pointer's picture, as [its address, its hot spot's x and y]: what
    // the canvas's cursor is (the device's picture as webgl.js keeps it in
    // Module.cursorPicture, or the arrow); null when the canvas shows none.
    var pointerPicture = function () {
        var look = canvas.style.cursor || 'default';
        if (look === 'none')
            return null;
        var device = look.indexOf('url(') === 0 ? Module['cursorPicture'] : null;
        return device || [arrow || (arrow = drawArrow()), 1, 1];
    };
    Module['pointerPicture'] = pointerPicture;
    Module['pointerHeld'] = function () { return held; };
    // The held pointer's picture at its place, at the cursor's own size,
    // which the page's scale of the canvas does not change.
    var drawMark = function () {
        if (!mark) {
            if (!held)
                return;
            mark = document.createElement('img');
            mark.id = 'pointer';
            mark.alt = '';
            mark.style.cssText = 'position:fixed;left:0;top:0;z-index:50;pointer-events:none;display:none';
            document.body.appendChild(mark);
        }
        var look = held ? pointerPicture() : null;
        if (!look) {
            mark.style.display = 'none';
            return;
        }
        if (mark.webSource !== look[0]) {
            mark.webSource = look[0];
            mark.src = look[0];
        }
        var box = canvas.getBoundingClientRect();
        var x = box.left + at[0] * box.width / canvas.width - look[1];
        var y = box.top + at[1] * box.height / canvas.height - look[2];
        mark.style.transform = 'translate(' + Math.round(x) + 'px,' + Math.round(y) + 'px)';
        mark.style.display = 'block';
    };
    Module['pointerLook'] = drawMark;
    Module['pointerPlace'] = function (event) {
        var place = position(event);
        return [place & 0xffff, place >>> 16];
    };
    Module['capturePointer'] = function (on) {
        if (on === false) {
            if (document.pointerLockElement === canvas)
                document.exitPointerLock();
            return;
        }
        if (document.pointerLockElement === canvas || !canvas.requestPointerLock)
            return;
        try {
            var asked = canvas.requestPointerLock();
            if (asked && asked.catch)
                asked.catch(function () {});
        } catch (error) {
        }
    };
    document.addEventListener('pointerlockchange', function () {
        held = document.pointerLockElement === canvas;
        at[0] = Math.max(0, Math.min(canvas.width - 1, at[0]));
        at[1] = Math.max(0, Math.min(canvas.height - 1, at[1]));
        drawMark();
        if (typeof Module['onPointerCapture'] === 'function')
            Module['onPointerCapture'](held);
    });
    window.addEventListener('resize', drawMark);
    document.addEventListener('fullscreenchange', drawMark);
    var buttons = function (event) {
        return (event.buttons & 1 ? 0x1 : 0) | (event.buttons & 2 ? 0x2 : 0) | (event.buttons & 4 ? 0x10 : 0)
               | (event.shiftKey ? 0x4 : 0) | (event.ctrlKey ? 0x8 : 0);
    };
    var down = [0x0201, 0x0207, 0x0204];
    var up = [0x0202, 0x0208, 0x0205];
    canvas.addEventListener('mousemove', function (event) {
        if (held) {
            var box = canvas.getBoundingClientRect();
            at[0] = Math.max(0, Math.min(canvas.width - 1, at[0] + event.movementX * canvas.width / box.width));
            at[1] = Math.max(0, Math.min(canvas.height - 1, at[1] + event.movementY * canvas.height / box.height));
            drawMark();
        }
        send(0x0200, buttons(event), position(event));
    });
    canvas.addEventListener('mousedown', function (event) {
        canvas.focus();
        if (Module['pointerWanted'] && !held && !Module['webStopped'])
            Module['capturePointer']();
        if (event.button < 3)
            send(down[event.button], buttons(event), position(event));
        event.preventDefault();
    });
    canvas.addEventListener('mouseup', function (event) {
        if (event.button < 3)
            send(up[event.button], buttons(event), position(event));
        event.preventDefault();
    });
    canvas.addEventListener('contextmenu', function (event) { event.preventDefault(); });
    // The pointer past the canvas's border. The game scrolls its map while
    // the pointer is on the screen's edge, where Windows stops it; a page's
    // pointer goes on past the canvas, and the last place the canvas heard
    // of is seldom its last pixel. So while the pointer is just outside (48
    // CSS pixels; anywhere outside when the page is full screen, the bars
    // beside a game of another shape) the game hears of it at the nearest
    // place of the border, and scrolls; once it is further, or leaves the
    // page, the game hears of it 24 pixels inside, once, and stops. A button
    // pressed on the canvas and let go outside is let go at the border too.
    var past = 0;       // 0 on the canvas, 1 held at the border, 2 let go inside
    var pressed = 0;
    var inside = function (event) {
        var at = position(event);
        var x = Math.max(24, Math.min(canvas.width - 25, at & 0xffff));
        var y = Math.max(24, Math.min(canvas.height - 25, at >>> 16));
        return x | (y << 16);
    };
    canvas.addEventListener('mousedown', function (event) { pressed |= 1 << event.button; });
    canvas.addEventListener('mouseup', function (event) { pressed &= ~(1 << event.button); });
    canvas.addEventListener('mouseenter', function () { past = 0; });
    document.addEventListener('mousemove', function (event) {
        if (event.target === canvas)
            return;
        var box = canvas.getBoundingClientRect();
        var far = Math.max(box.left - event.clientX, event.clientX - box.right, box.top - event.clientY,
                           event.clientY - box.bottom);
        if (document.fullscreenElement || far <= 48 || pressed) {
            past = 1;
            send(0x0200, buttons(event), position(event));
        } else if (past !== 2) {
            past = 2;
            send(0x0200, buttons(event), inside(event));
        }
    });
    document.documentElement.addEventListener('mouseleave', function (event) {
        if (past !== 2 && !pressed) {
            past = 2;
            send(0x0200, 0, inside(event));
        }
    });
    document.addEventListener('mouseup', function (event) {
        if (event.target === canvas || event.button >= 3 || !(pressed & (1 << event.button)))
            return;
        pressed &= ~(1 << event.button);
        send(up[event.button], buttons(event), position(event));
    });
    canvas.addEventListener('wheel', function (event) {
        var delta = event.deltaY < 0 ? 120 : -120;
        send(0x020A, (buttons(event) & 0xffff) | ((delta & 0xffff) << 16), position(event));
        event.preventDefault();
    }, { passive: false });
    var key = function (pressed, event) {
        var system = event.altKey || event.keyCode === 18 || event.keyCode === 121;
        var message = pressed ? (system ? 0x0104 : 0x0100) : (system ? 0x0105 : 0x0101);
        var character = pressed && event.key.length === 1 && !event.ctrlKey ? event.key.charCodeAt(0) : 0;
        if (pressed && event.keyCode === 13)
            character = 13;
        if (pressed && event.keyCode === 8)
            character = 8;
        if (pressed && event.keyCode === 27)
            character = 27;
        send(message, event.keyCode & 0xff, pressed ? 1 : 0xc0000001, character);
        if (!event.metaKey)
            event.preventDefault();
    };
    canvas.addEventListener('keydown', function (event) { key(true, event); });
    canvas.addEventListener('keyup', function (event) { key(false, event); });
    canvas.addEventListener('focus', function () { send(0x001C, 1, 0); send(0x0006, 1, 0); });
    canvas.addEventListener('blur', function () { send(0x0006, 0, 0); send(0x001C, 0, 0); });
});

// --- the process ----------------------------------------------------------------------------

// The game is the only copy in its tab: the mutex never existed before.
HANDLE WINAPI CreateMutexA(LPSECURITY_ATTRIBUTES, BOOL, LPCSTR)
{
    SetLastError(0);
    return reinterpret_cast<HANDLE>(0x2001);
}

// No DLLs: SetProcessDPIAware and the like are not found, and the game goes
// on without them.
HMODULE WINAPI LoadLibraryA(LPCSTR)
{
    return NULL;
}

FARPROC WINAPI GetProcAddress(HMODULE, LPCSTR)
{
    return NULL;
}

BOOL WINAPI FreeLibrary(HMODULE)
{
    return TRUE;
}

void WINAPI GetStartupInfoA(LPSTARTUPINFOA information)
{
    memset(information, 0, sizeof *information);
    information->cb = sizeof *information;
}

DWORD WINAPI GetModuleFileNameA(HMODULE, LPSTR name, DWORD size)
{
    static const char path[] = "C:\\AoE2HD\\AoK HD.exe";
    if (size == 0)
        return 0;
    snprintf(name, size, "%s", path);
    return (DWORD)strlen(name);
}

LPSTR WINAPI GetCommandLineA(void)
{
    static char commandLine[] = "\"C:\\AoE2HD\\AoK HD.exe\"";
    return commandLine;
}

// A restart starts no other program: the page reloads instead (not yet).
BOOL WINAPI CreateProcessA(LPCSTR, LPSTR, LPSECURITY_ATTRIBUTES, LPSECURITY_ATTRIBUTES, BOOL, DWORD, LPVOID, LPCSTR,
                           LPSTARTUPINFOA, LPPROCESS_INFORMATION)
{
    SetLastError(2);
    return FALSE;
}

// What BaseGame's constructor calls once to be sure it runs on Windows Vista
// or later; the answers do not matter.
BOOL WINAPI GetFileInformationByHandleEx(HANDLE, FILE_INFO_BY_HANDLE_CLASS, LPVOID, DWORD)
{
    SetLastError(6);
    return FALSE;
}

HANDLE WINAPI OpenFileById(HANDLE, LPFILE_ID_DESCRIPTOR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD)
{
    SetLastError(6);
    return INVALID_HANDLE_VALUE;
}

// Called by main before WinMain.
void InitWindow()
{
    WebListen();
}
