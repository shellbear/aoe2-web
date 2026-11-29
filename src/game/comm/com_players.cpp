// com_players.cpp: the players a network provider knows (com_players.h).
//
// Original path: not known (provisional). The file runs from 0x5ab950
// to 0x5abad0:
// - in front of it lies game/comm/com_q.cpp (to 0x5ab950).
// - it starts with CopyText<80> (0x5ab950, ucs2utf8.h's template, `??$`,
//   which sorts first), then the constructor (0x5ab970) and
//   the methods in the order of their names. The destructor is empty and
//   the linker folded it with the game's other empty functions (0x44a090).
// - at 0x5abad0 another instance of a template of the C runtime (a copy
//   into a buffer of 0x800 characters) starts the file of the provider's
//   speed control (game/comm/com_speed.cpp).
// The names are ours, chosen to sort where the functions lie.

#include "game/comm/com_players.h"

#include "ucs2utf8.h"

#include <string.h>

// 0x5ab950
template
void CopyText<80>(char (&buffer)[80], const char *text);

// 0x5ab970
CommProviderPlayers::CommProviderPlayers()
{
    m_count = 0;
    for (int i = 0; i < 100; i++) {
        CopyText(m_entries[i].m_name, "");
        m_entries[i].m_address = NULL;
        m_entries[i].unk_0x5c = 0;
        m_entries[i].unk_0x58 = 0;
        m_entries[i].unk_0x54 = 0;
    }
}

// 0x44a090 (folded with the game's other empty functions)
CommProviderPlayers::~CommProviderPlayers()
{
}

// 0x5ab9d0
void CommProviderPlayers::assignAddress(int index, CommPlayerAddress *address)
{
    if (index >= 0 && index <= m_count)
        m_entries[index].m_address = address;
}

// 0x5aba00
int CommProviderPlayers::count()
{
    return m_count;
}

// 0x5aba10
CommPlayerAddress CommProviderPlayers::getAddress(int index)
{
    if (index >= 0 && index <= m_count)
        return *m_entries[index].m_address;
    return *m_entries[0].m_address;
}

// 0x5aba50
int CommProviderPlayers::increaseCount()
{
    return ++m_count;
}

// 0x5aba60
void CommProviderPlayers::setActive(int index, int active)
{
    if (index >= 0 && index <= m_count)
        m_entries[index].unk_0x5c = active;
}

// 0x5aba90
int CommProviderPlayers::setName(int index, const char *name)
{
    if (index >= 0 && index <= m_count) {
        CopyText(m_entries[index].m_name, name);
        return 1;
    }
    return 0;
}
