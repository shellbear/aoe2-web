// The part of the Windows Internet API (wininet.h) the reconstructed game
// uses, for the browser build. Not implemented: only a multiplayer game's
// turn asks it (the comm handler's 0x57e5a0), so a call is a stop.

#pragma once

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

BOOL WINAPI InternetGetConnectedState(LPDWORD lpdwFlags, DWORD dwReserved);

#ifdef __cplusplus
}
#endif
