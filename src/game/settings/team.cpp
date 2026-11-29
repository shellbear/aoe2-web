// team.cpp: the registration of Team::Id (team.h) with the reflection, which
// Engine::createTypes calls twenty-third. Partly reconstructed.
//
// Original path: not known (provisional). The unit's bounds are not settled:
// the registration (0x6274f0) is followed by the functions of VictoryType and
// VictoryAmountType (0x627a80 on), which may share its file.

#include "game/settings/team.h"

#include "engine/reflect/reflect.h"

// 0x6274f0
void registerTeam()
{
    g_reflectRegistry->add(new ReflectEnum<Team::Id>("Team::Id"));
    reflectValue("Team::Id", "TEAM_UNRESOLVED", Team::TEAM_UNRESOLVED);
    reflectValue("Team::Id", "TEAM_SELF", Team::TEAM_SELF);
    reflectValue("Team::Id", "TEAM_ONE", Team::TEAM_ONE);
    reflectValue("Team::Id", "TEAM_TWO", Team::TEAM_TWO);
    reflectValue("Team::Id", "TEAM_THREE", Team::TEAM_THREE);
    reflectValue("Team::Id", "TEAM_FOUR", Team::TEAM_FOUR);
    reflectValue("Team::Id", "TEAM_RANDOM", Team::TEAM_RANDOM);
}
