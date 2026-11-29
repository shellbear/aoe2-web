// What the Microsoft compiler and C runtime give every source file and
// Emscripten does not: forced into each file of the browser build
// (tools/build_web.py), so the game's sources stay as they were written.

#pragma once

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
// time_t: every header of Microsoft's C runtime defines it (corecrt.h);
// Emscripten 7's stdio.h and stdlib.h no longer bring it.
#include <time.h>

// The game's C runtime's rand() (platform/web/crt.cpp) returns 15 bits.
#undef RAND_MAX
#define RAND_MAX 0x7fff

// __FILE__ as a wide string.
#define AOE2_WIDEN_(text) L##text
#define AOE2_WIDEN(text) AOE2_WIDEN_(text)
#define __FILEW__ AOE2_WIDEN(__FILE__)

typedef int errno_t;

// The C runtime's strtok_s is POSIX's strtok_r: the same arguments, the same
// context.
#define strtok_s strtok_r

#ifdef __cplusplus
extern "C" {
#endif
errno_t strcpy_s(char *destination, size_t size, const char *source);
errno_t strcat_s(char *destination, size_t size, const char *source);
errno_t _itoa_s(int value, char *buffer, size_t size, int radix);
int _stricmp(const char *a, const char *b);
int _strnicmp(const char *a, const char *b, size_t count);
int _strnicoll(const char *a, const char *b, size_t count);
errno_t strncpy_s(char *destination, size_t size, const char *source, size_t count);
errno_t memcpy_s(void *destination, size_t destinationSize, const void *source, size_t count);
errno_t _get_pgmptr(char **path);
int vsprintf_s(char *destination, size_t size, const char *format, va_list arguments);
int sprintf_s(char *destination, size_t size, const char *format, ...);
int _snprintf(char *buffer, size_t count, const char *format, ...);
#ifdef __cplusplus
}

template <size_t Size>
inline errno_t strncpy_s(char (&destination)[Size], const char *source, size_t count)
{
    return strncpy_s(destination, Size, source, count);
}

template <size_t Size>
inline errno_t strcpy_s(char (&destination)[Size], const char *source)
{
    return strcpy_s(destination, Size, source);
}

template <size_t Size>
inline errno_t strcat_s(char (&destination)[Size], const char *source)
{
    return strcat_s(destination, Size, source);
}

template <size_t Size>
inline int sprintf_s(char (&destination)[Size], const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    int written = vsnprintf(destination, Size, format, arguments);
    va_end(arguments);
    return written < 0 || (size_t)written >= Size ? -1 : written;
}
#endif
