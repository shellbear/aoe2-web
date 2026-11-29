// errors.cpp: see errors.h.

#include "engine/core/errors.h"

#include <windows.h>

// 0x40fdf0 (static initialiser 125), 0x428c50 (lambda)
// Nothing in this build calls it; until WinMain replaces it, it says no.
std::function<bool()> g_isRepainting = [] { return false; };

// 0x428d60
void SetIsRepaintingCallback(std::function<bool()> callback)
{
    g_isRepainting = std::move(callback);
}

// 0x428e30
void FatalError(const char *message)
{
    MessageBoxA(NULL, message, "Fatal Error", MB_ICONERROR);
    ExitProcess(1);
}

// 0x428e50
void Warning(const char *message)
{
    MessageBoxA(NULL, message, "Warning", MB_ICONWARNING);
}
