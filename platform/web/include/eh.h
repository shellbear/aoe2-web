// Microsoft's <eh.h>, the part the game uses. A structured exception (a
// crash) has no translation in the browser: the translator is accepted and
// never called.

#pragma once

#include <windows.h>

typedef void(__cdecl *_se_translator_function)(unsigned int, struct _EXCEPTION_POINTERS *);

_se_translator_function __cdecl _set_se_translator(_se_translator_function translator);
