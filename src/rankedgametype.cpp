// rankedgametype.cpp: the kinds of game a ladder counts, by name: the
// unranked game and the two ranked ones (texts 13530 to 13532, "UNRANKED",
// "RANKED: RM", "RANKED: DM"), as RankedGameStatus numbers them
// (game/settings/rankedgamestatus.h).
//
// Original path: not known; rankedgametype.cpp, directly in the source
// directory, and the class's name are provisional (no virtual function, so
// no RTTI). The unit is the class's constructor alone (0x759900, between
// ihookkeyandcommands.cpp's 0x759890 and networkspeeddata.cpp's 0x7599a0)
// and its table, the static initialiser 475 (0x424670), whose data
// (0xaf4f38) lie between game/world/worldplayerfactory.cpp's and
// networkspeeddata.cpp's as its initialiser lies between theirs. No
// instruction reads the table. The entries' destructor is the compiler's
// (0x604af0, the one of game/settings/gameoptions.h's VisibilityEntry, of
// the same shape).

#include <stddef.h>

#include <utility>

#include "engine/reflect/pending.h"

// 0x18 bytes.
class RankedGameType {
public:
    RankedGameType(int id, LocalizedString name);  // 0x759900

    int m_id;                   // +0x0
    LocalizedString m_name;     // +0x4
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(RankedGameType, m_name) == 0x4, "");
static_assert(sizeof(RankedGameType) == 0x18, "");
#endif

// 0x424670 (static initialiser 475)
static RankedGameType s_rankedGameTypes[3] = {
    RankedGameType(0, LocalizedString(13530)),     // "UNRANKED"
    RankedGameType(1, LocalizedString(13531)),     // "RANKED: RM"
    RankedGameType(2, LocalizedString(13532)),     // "RANKED: DM"
};

// 0x759900
RankedGameType::RankedGameType(int id, LocalizedString name) : m_id(id), m_name(std::move(name))
{
}
