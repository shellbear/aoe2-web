// team.h: the teams a player can be in.
//
// Original path: not known; game/settings/team.h is provisional. The type's
// name is from RTTI (ReflectEnum<Team::Id>); whether Team is a class or a
// namespace is not known. The names of the values are the texts the
// reflection registers for them (game/settings/team.cpp).

#pragma once

class Team {
public:
    enum Id {
        TEAM_UNRESOLVED = 0,
        TEAM_SELF = 1,
        TEAM_ONE = 2,
        TEAM_TWO = 3,
        TEAM_THREE = 4,
        TEAM_FOUR = 5,
        TEAM_RANDOM = 6,
    };
};

// Registers the enumeration with the reflection (0x6274f0).
void registerTeam();
