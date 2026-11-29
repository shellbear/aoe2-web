// ailog.cpp: the computer players' log (ailog.h).
//
// Original path: not known (provisional). The file runs from 0x4d63d0 to
// 0x4d64ef.
//
// Not written here (the compiler's and the library's):
//   0x4d6480               the deleting destructor

// The log formats with vsprintf, which /sdl rejects without this.
#define _CRT_SECURE_NO_WARNINGS

#include "game/ai/ailog.h"

#include <stdarg.h>
#include <stdio.h>

AILog *g_aiLog;

// 0x4d63d0
AILog::AILog()
{
    m_line[0] = 0;
}

// 0x4d6430, 0x4d6480 (deleting)
AILog::~AILog()
{
}

// 0x4d64b0
void AILog::log(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vsprintf(m_line, format, args);
    // The debugging log's own printf-like log (folded with the empty
    // functions: it logs nothing in this build).
    FUN_0044a090(this, "%s", m_line);
}
