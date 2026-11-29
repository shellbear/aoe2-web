// gamecommand.cpp: the kinds of command (gamecommand.h). Partly
// reconstructed: the order of their numbers and GameCommandBase's
// constructor.
//
// Original path: game/command/gamecommand.cpp, the path its checks pass
// (0x56b450). Not reconstructed yet: the rest of the file, from 0x56b370.

#include "game/command/gamecommand.h"

#include <utility>

#include "Decomp/Placeholders.h"
#include "game/baseworld.h"
#include "game/game.h"

// 0x56b0e0
int compareCommandIds(const unsigned char &id, const unsigned char &other)
{
    return id - other;
}

// 0x56b2e0
GameCommandBase::GameCommandBase(unsigned char id, String name) : m_id(id), m_name(std::move(name))
{
}

// 0x56b450
// 0.915 (a log, above the glue bar): the same calls, texts and tests; the
// executable keeps the command and its key in other slots and zeroes the
// text after the lookup, where this build does it before.
void GameCommandTypes::logCommand(unsigned char id, const void *command, int channel, unsigned int turn)
{
    if (!g_syncLogger->FUN_0076bc60(channel))
        return;
    unsigned char key = id;
    String text("   %s at Turn#%d", Find(key)->describe((const char *)command), turn);
    if (g_syncLogger->FUN_0076bc60(channel))
        g_syncLogger->FUN_0053ce20(__FILE__, __LINE__, channel, text.cString()); // :21
    if (channel == 11) {
        if (g_syncLogger->FUN_0076bc60(11)) {
            unsigned long time = g_game->world->m_worldTime;
            g_syncLogger->FUN_0056b100(__FILE__, __LINE__, channel, "      -> sent at %d worldtime\n", time); // :25
        }
    } else if (channel == 12) {
        if (g_syncLogger->FUN_0076bc60(12)) {
            unsigned long time = g_game->world->m_worldTime;
            g_syncLogger->FUN_0056b100(__FILE__, __LINE__, channel, "      <- received at %d worldtime\n", time); // :29
        }
    }
}
