// ailog.h: the computer players' log (AILog, by RTTI): a debugging log with
// a line of text it formats into. The actions' table makes the one log
// (0x4e7a60, g_aiLog) and every script's chat-trace and log-trace reach it.
//
// Original path: not known; game/ai/ailog.h is provisional (the AI's files
// are linked in the order of their names: this code, 0x4d63d0-0x4d64ef, lies
// between the information AI's and the main decision AI's). The class name
// is from RTTI; every other name is ours.

#pragma once

#include "Decomp/Placeholders.h"

// 0x10d8 bytes.
class AILog : public TDebuggingLog {
public:
    AILog();                    // 0x4d63d0
    virtual ~AILog();           // slot 0, 0x4d6480 (deleting), 0x4d6430

    // Formats a line (as printf does) and hands it to the debugging log.
    void log(const char *format, ...);  // 0x4d64b0

    char m_line[1000];          // +0xcf0
};

// The one log (0xadc810).
extern AILog *g_aiLog;

#if AOE2_LAYOUT_CHECKS
#include <stddef.h>
static_assert(offsetof(AILog, m_line) == 0xcf0, "");
static_assert(sizeof(AILog) == 0x10d8, "");
#endif
