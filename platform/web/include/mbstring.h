// mbstring.h for the browser build: what the game uses of the Windows SDK's.
#pragma once

#include <stddef.h>

unsigned char *_mbsupr(unsigned char *text);

// The text functions of multibyte characters, in the "C" locale's single-byte
// code page (platform/web/crt.cpp): a character is a byte.
size_t _mbslen(const unsigned char *text);
unsigned char *_mbsncpy(unsigned char *to, const unsigned char *from, size_t count);
unsigned char *_mbsinc(const unsigned char *current);
unsigned char *_mbsninc(const unsigned char *text, size_t count);
unsigned char *_mbsdec(const unsigned char *start, const unsigned char *current);
unsigned char *_mbschr(const unsigned char *text, unsigned int character);
int _mbscmp(const unsigned char *a, const unsigned char *b);
