// The part of Windows' input method manager (imm.h) the reconstructed game
// uses, for the browser build; implemented in platform/web/user32.cpp.

#pragma once

#include <windows.h>

typedef struct HIMC__ *HIMC;

#ifdef __cplusplus
extern "C"
#endif
HIMC WINAPI ImmAssociateContext(HWND hWnd, HIMC hIMC);

#define NI_COMPOSITIONSTR 0x0015
#define CPS_CANCEL 0x0004

#ifdef __cplusplus
extern "C" {
#endif
HIMC WINAPI ImmGetContext(HWND hWnd);
BOOL WINAPI ImmReleaseContext(HWND hWnd, HIMC hIMC);
BOOL WINAPI ImmNotifyIME(HIMC hIMC, DWORD dwAction, DWORD dwIndex, DWORD dwValue);
BOOL WINAPI ImmGetOpenStatus(HIMC hIMC);
BOOL WINAPI ImmSetOpenStatus(HIMC hIMC, BOOL fOpen);
HWND WINAPI ImmGetDefaultIMEWnd(HWND hWnd);
#ifdef __cplusplus
}
#endif
