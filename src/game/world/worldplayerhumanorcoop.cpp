// worldplayerhumanorcoop.cpp: see worldplayerhumanorcoop.h.

#include "game/world.h"
#include "game/world/worldplayerhumanorcoop.h"

#include <stddef.h>

#include "game/comm/commhandler/commplayer.h"

// 0x759610
WorldPlayerHumanOrCoop::WorldPlayerHumanOrCoop(Result *result, Stream *stream, World *world, WorldPlayerIndexIncludingGaia index)
    : WorldPlayer(result, stream, world, index)
{
}

// 0x759690
WorldPlayerHumanOrCoop::WorldPlayerHumanOrCoop(World *world, const WorldPlayerSettings &settings)
    : WorldPlayer(world, settings)
{
}

// 0x7596f0
ScenarioPlayerIndexNoGaia WorldPlayerHumanOrCoop::getScenarioPlayerIndex()
{
    CommPlayer *player = NULL;
    getFirstCommPlayerWithPlace(player);
    return player->getScenarioPlayerIndex();
}

// 0x759730
void WorldPlayerHumanOrCoop::resetColor()
{
    CommPlayer *player = NULL;
    getFirstCommPlayerWithPlace(player);
    setColor(player->getColorIndex());
}
