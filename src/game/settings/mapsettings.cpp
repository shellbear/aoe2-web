// mapsettings.cpp: a random map's settings and its condition on the number
// of players (mapinfo.h).
//
// Original path: not known; game/settings/mapsettings.cpp is provisional.
// The three functions (0x61db40 to 0x61dbd0) follow mapinfo.cpp's and come
// before multiplayerquickmatchoptions.cpp's: a file of their own, as the
// stack cookie of MapInfo::isChoosable (0x61dad0) shows, which the compiler
// leaves out where it sees these predicates in the same file.

#include "game/settings/mapinfo.h"

// 0x61db40
// The condition on the players is made, then given its value.
MapSettings::MapSettings(int category, int unk4, PlayerCountCondition players, bool unk10)
    : m_category(category), unk_0x4(unk4)
{
    m_players = players;
    unk_0x10 = unk10;
}

// 0x61db70
bool PlayerCountCondition::matches(int count) const
{
    if (m_any)
        return true;
    if (m_equal)
        return m_count == count;
    return m_count != count;
}

// 0x61dba0
bool MapSettings::allows(bool multiplayer) const
{
    if (unk_0x4 == 0)
        return true;
    if (!multiplayer || unk_0x4 != 2)
        return false;
    return true;
}
