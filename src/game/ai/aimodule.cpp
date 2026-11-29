// aimodule.cpp: the AI modules' base (aimodule.h): a module's identity, its
// player, and the AI's history log. Reconstructed whole (0x4d7250
// to 0x4d7650): the instance of fprintf at 0x4d7650 is the library's. With
// them the saves' marker writer and the loads' reader (writeMarker and
// readMarker, whose copies lie at 0x4c91c0 and 0x4c9040).
//
// Not written here (the compiler's and the library's):
//   0x4d7410               AIModule's deleting destructor
//   0x4d7440               AIModuleID's deleting destructor

// The log formats with vsprintf and asctime, which /sdl rejects without this.
#define _CRT_SECURE_NO_WARNINGS

#include "game/ai/aimodule.h"

#include "ucs2utf8.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "engine/serialize/streamserializer.h"
#include "game/baseworld.h"

// The executable calls the strcpy_s and strncpy_s templates for 64
// characters out of line (0x4c88b0, 0x4c88d0), as this build does
// too.

// fopen, kept in a function of main.cpp (0x7d4160).
FILE *openLogFile(const char *path, const char *mode);

// A call that must succeed: its failure is the function's. The result is
// const (Result has no move constructor: a copy either way, engine/result.h).
#define RESULT_CHECK(expression)               \
    {                                          \
        const Result checked = (expression);   \
        if (checked.failure)                   \
            return checked;                    \
        checked.inspected = true;              \
    }

// 0x4c9040 (in the build AI's span: see aimodule.h)
// Read only from the version that wrote markers on (the loads pass 12.34);
// an older saved game has none.
Result readMarker(Stream *stream, const char *name, float sinceVersion, short marker)
{
    if (sinceVersion > g_readVersion)
        return Result();
    short read;
    RESULT_CHECK(SRead("", 0, "&readMarker", stream, &read));
    if (read != marker)
        return Result(0, "", 0, "%s Read marker failed %d != %d", name, (int)read, (int)marker);
    return Result("", 0);
}

// 0x4c91c0 (in the build AI's span: see aimodule.h)
Result writeMarker(Stream *stream, const char *name, short marker)
{
    RESULT_CHECK(SWrite("", 0, "writeMarker", stream, &marker));
    return Result();
}

// 0x4d7250
AIModule::AIModule(const char *name, int id, int player, int unused) : m_moduleId(name, id)
{
    m_player = player;
    unk_0x90 = 0;
    unk_0x94 = 0;
    unk_0x98 = 0;
    m_logging = 0;
    unk_0xa0 = 0;
    unk_0xe4 = 5;
    unk_0xe8 = 50;
    unk_0xec = 0;
    CopyText(m_playerName, "Unknown");
    unk_0xa4[0] = 0;
}

// 0x4d7320
AIModuleID::AIModuleID(const char *name, int id)
{
    m_id = id;
    if (name != NULL)
        CopyText(m_name, name, 0x3f);
    else
        CopyText(m_name, "");
}

// 0x4d7370, 0x4d7410 (deleting)
// A logging module closes the modules' log file.
AIModule::~AIModule()
{
    if (m_logging != 0 && g_aiModuleLog != NULL) {
        fclose(g_aiModuleLog);
        g_aiModuleLog = NULL;
    }
    unk_0xa0 = 0;
}

// 0x4d7400, 0x4d7440 (deleting)
AIModuleID::~AIModuleID()
{
}

// 0x4d7470
void AIModule::log(const char *format, ...)
{
    if ((DAT_00aad428 == -1 || DAT_00aad428 == m_player) && g_aiModuleLog != NULL) {
        char text[1024];
        text[0] = 0;
        va_list arguments;
        va_start(arguments, format);
        vsprintf(text, format, arguments);
        if (strlen(text) != 0)
            fprintf(g_aiModuleLog, "P#%d %s: %s\n", m_player, m_moduleId.m_name, text);
        else
            fprintf(g_aiModuleLog, "P#%d\n", m_player);
        fflush(g_aiModuleLog);
    }
}

// 0x4d7540
int AIModule::vfunc_1()
{
    return unk_0x98;
}

// 0x43a3d0 (folded with the game's other empty functions of one argument)
void AIModule::vfunc_2(int unk)
{
}

// 0x4d7550
int AIModule::getPlayer()
{
    return m_player;
}

// 0x4d7560
void AIModule::setLogging(int on)
{
    m_logging = on;
    if (on != 0) {
        if (g_aiModuleLog == NULL) {
            g_aiModuleLog = openLogFile("Logs\\aoeai.txt", "a");
            time_t now;
            time(&now);
            log("Common AI History File Started %s", asctime(gmtime(&now)));
            log("");
        }
    } else if (g_aiModuleLog != NULL) {
        fclose(g_aiModuleLog);
        g_aiModuleLog = NULL;
    }
}

// 0x4d7610
void AIModule::setPlayer(int player, const char *name)
{
    m_player = player;
    if (name != NULL)
        CopyText(m_playerName, name, 0x3f);
    else
        CopyText(m_playerName, "Unknown");
}
