// The Windows user-interface functions the game calls, implemented for the
// browser.

#include <windows.h>

#include <stdio.h>

// A message box would block the page; the message goes to the console, and
// the answer is the one a box with only an OK button gives.
int WINAPI MessageBoxA(HWND, LPCSTR text, LPCSTR caption, UINT)
{
    printf("[%s] %s\n", caption != NULL ? caption : "", text != NULL ? text : "");
    return IDOK;
}

// No help files in the page: the topic asked for goes to the console.
BOOL WINAPI WinHelpA(HWND, LPCSTR file, UINT command, ULONG_PTR data)
{
    printf("help: %s, command %u, %s\n", file != NULL ? file : "", command,
           command == HELP_KEY && data != 0 ? reinterpret_cast<const char *>(data) : "");
    return FALSE;
}

// No clipboard of the system's in the page: nothing to paste.
BOOL WINAPI OpenClipboard(HWND)
{
    return FALSE;
}

BOOL WINAPI CloseClipboard(void)
{
    return TRUE;
}

BOOL WINAPI IsClipboardFormatAvailable(UINT)
{
    return FALSE;
}

HANDLE WINAPI GetClipboardData(UINT)
{
    return NULL;
}

BOOL WINAPI SetRect(RECT *rect, int left, int top, int right, int bottom)
{
    if (rect == NULL)
        return FALSE;
    rect->left = left;
    rect->top = top;
    rect->right = right;
    rect->bottom = bottom;
    return TRUE;
}

// --- the input method editor --------------------------------------------------------------

#include <imm.h>

// The browser handles the input of languages written with an input method
// itself; the game's window has no context to take away or give back.
HIMC WINAPI ImmAssociateContext(HWND, HIMC)
{
    return NULL;
}

// No window has an input method context of its own (an EditPanel then
// leaves the method alone), and there is no method's window to tell.
HIMC WINAPI ImmGetContext(HWND)
{
    return NULL;
}

BOOL WINAPI ImmReleaseContext(HWND, HIMC)
{
    return TRUE;
}

BOOL WINAPI ImmNotifyIME(HIMC, DWORD, DWORD, DWORD)
{
    return FALSE;
}

BOOL WINAPI ImmGetOpenStatus(HIMC)
{
    return FALSE;
}

BOOL WINAPI ImmSetOpenStatus(HIMC, BOOL)
{
    return FALSE;
}

HWND WINAPI ImmGetDefaultIMEWnd(HWND)
{
    return NULL;
}

// The game's texts are UTF-8: no byte leads a double-byte character.
BOOL WINAPI IsDBCSLeadByte(BYTE)
{
    return FALSE;
}
