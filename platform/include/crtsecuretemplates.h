// The C runtime's array forms of the secure string functions (strcpy_s(buf,
// src) and the like), forced into every file compare.py compiles (/FI).
//
// The executable calls these out of line (for example strcpy_s<100> at
// 0x5f8ad0, CopyText<255>'s strcpy_s at 0x548ff0), where this toolchain's CRT
// headers declare them inline and /Ob1 expands them. Turning the CRT's own
// overloads off (_CRT_SECURE_CPP_OVERLOAD_SECURE_NAMES=0) and declaring plain,
// non-inline templates here gives the executable's calls.
#pragma once
#include <string.h>
#include <stdio.h>
#include <stdarg.h>

template <size_t N> errno_t strcpy_s(char (&d)[N], const char *s) { return strcpy_s(d, N, s); }
template <size_t N> errno_t strcat_s(char (&d)[N], const char *s) { return strcat_s(d, N, s); }
template <size_t N> errno_t strncpy_s(char (&d)[N], const char *s, size_t c) { return strncpy_s(d, N, s, c); }
template <size_t N> errno_t strncat_s(char (&d)[N], const char *s, size_t c) { return strncat_s(d, N, s, c); }
template <size_t N> int sprintf_s(char (&d)[N], const char *f, ...)
{
    va_list a;
    va_start(a, f);
    int r = vsprintf_s(d, N, f, a);
    va_end(a);
    return r;
}
template <size_t N> int _snprintf_s(char (&d)[N], size_t c, const char *f, ...)
{
    va_list a;
    va_start(a, f);
    int r = _vsnprintf_s(d, N, c, f, a);
    va_end(a);
    return r;
}
