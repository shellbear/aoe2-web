// errorhandler.h: the engine's handler of internal errors. A report names a
// level, a message and the source file and line it comes from; one of the
// handler's level or above is shown to the player in an "Internal Error" box
// (TOSServices), the others are dropped.
//
// Original path: not known; engine/errorhandler.cpp is provisional. The class
// name is from RTTI (Singleton<TErrorHandler>). The engine makes the one
// handler as a subsystem (engine/core/singleton.h); every caller reads it
// through the global it is kept in. The member names are ours.

#pragma once

#include "engine/result.h"

struct FormatArgument;

class TErrorHandler;
// The handler (0xddb688).
extern TErrorHandler *g_errorHandler;

class TErrorHandler {
public:
    TErrorHandler();                    // 0x81ead0
    // Empty; its code is folded with every other empty function (0x44a090).
    ~TErrorHandler();

    static Result create()
    {
        g_errorHandler = new TErrorHandler();
        return Result("", 0);
    }
    static Result destroy()
    {
        delete g_errorHandler;
        g_errorHandler = NULL;
        return Result("", 0);
    }

    // Reports a formatted message: the format with `count` arguments, each
    // given by its address, into a buffer of 4 KB. An empty format reports
    // "(Empty Error)".
    void Error(unsigned int level, const char *format, unsigned int count, FormatArgument **arguments,
               const char *file, int line);
    // Shows the message ("(Empty Error Msg)" for an empty one) when the level
    // is the handler's or above.
    void Report(unsigned int level, const char *message, const char *file, int line);

    unsigned int m_level;   // +0x0, the lowest level shown; 4
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(TErrorHandler) == 0x4, "");
#endif
