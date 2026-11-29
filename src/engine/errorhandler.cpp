// errorhandler.cpp: see errorhandler.h.
//
// The file runs from 0x81eab0 to 0x81eb94, between engine/engine.cpp (to
// 0x81eaa6) and engine/filesystem.cpp (from 0x81eba0). Its functions lie in
// the order of their decorated names: the instance of the game's counted
// CopyText for the buffer (ucs2utf8.h), the constructor, then
// Error and Report. Its data follow engine.cpp's in the same order: the
// handler (0xddb688) and the buffer (0xddb690).
//
// The destructor is empty; the linker folded it with every other empty
// function (0x44a090), so its code lies outside this range.

#include "engine/errorhandler.h"

#include <string.h>

#include "Decomp/Placeholders.h"
#include "engine/core/strformat.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "ucs2utf8.h"

// Defined here.

TErrorHandler *g_errorHandler;

// The text of the last formatted error (0xddb690).
static char s_errorText[4096];

// 0x81eab0
// The counted text copy's instance for the buffer (ucs2utf8.h:
// it calls 0x7cbc40, the game's copy, not the C runtime's strncpy_s).
template
void CopyText<4096>(char (&buffer)[4096], const char *text, unsigned int count);

// 0x81ead0
TErrorHandler::TErrorHandler() : m_level(4)
{
}

// 0x44a090 (folded with the other empty functions)
TErrorHandler::~TErrorHandler()
{
}

// 0x81eae0
// The empty text goes through the counted CopyText instance (0x81eab0).
void TErrorHandler::Error(unsigned int level, const char *format, unsigned int count, FormatArgument **arguments,
                          const char *file, int line)
{
    if (format == NULL || format[0] == 0 || count == 0)
        CopyText(s_errorText, "(Empty Error)", sizeof(s_errorText));
    else
        FormatToBuffer(s_errorText, sizeof(s_errorText), format, count, arguments);
    Report(level, s_errorText, file, line);
}

// 0x81eb50
void TErrorHandler::Report(unsigned int level, const char *message, const char *file, int line)
{
    bool empty = isNullOrEmpty(message);
    if (level >= m_level)
        g_osServices->showError(2, "Internal Error", empty ? "(Empty Error Msg)" : message, file, line);
}
