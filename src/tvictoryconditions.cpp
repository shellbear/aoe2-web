// tvictoryconditions.cpp: the game's victory conditions
// (TRIBE_Victory_Conditions, victoryconditions.h).
//
// Original path: not known; tvictoryconditions.cpp is provisional. Its code
// (0x869ae0 to 0x869c30) lies in front of TRIBE_Diamond_Map_View's
// constructor (tvw_dmap.cpp's, 0x869c40). The class name is from RTTI; the
// others are ours.

#include "victoryconditions.h"

#include <stddef.h>

#include "game/world/worldplayer.h"

// 0x869ae0
TRIBE_Victory_Conditions::TRIBE_Victory_Conditions(Result *result, WorldPlayerBase *player, Stream *stream,
                                                   bool mapPlayers, unsigned char withVersion)
    : RGE_Victory_Conditions(result, player, stream, mapPlayers, withVersion)
{
}

// 0x869b50
TRIBE_Victory_Conditions::TRIBE_Victory_Conditions(WorldPlayerBase *player) : RGE_Victory_Conditions(player) {}

// 0x869bb0
bool TRIBE_Victory_Conditions::addResearchPoint(unsigned char first, int tech)
{
    RGE_Victory_Point *point = addPoint(first, 0);
    if (point != NULL) {
        point->m_type = 100;
        point->m_amount = tech;
        return true;
    }
    return false;
}

// 0x869be0
void TRIBE_Victory_Conditions::checkPoint(RGE_Victory_Point *point)
{
    if (point->m_type != 100)
        RGE_Victory_Conditions::checkPoint(point);
    else
        checkResearchPoint(point);
}

// 0x869c00
void TRIBE_Victory_Conditions::checkResearchPoint(RGE_Victory_Point *point)
{
    WorldPlayerBase *player = m_player;
    if (player != NULL && point->m_state == 0) {
        if (static_cast<WorldPlayer *>(player)->m_techTree->getTechState((short)point->m_amount) == 3)
            point->m_state = 2;
    }
}
