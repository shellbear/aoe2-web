// worldplayercomputer.cpp: see worldplayercomputer.h.

#include "game/world.h"
#include "game/world/worldplayercomputer.h"

#include "game/comm/commhandler/commplayer.h"
#include "keptoutofline.h"

// 0x755960
WorldPlayerComputer::WorldPlayerComputer(Result *result, Stream *stream, World *world, WorldPlayerIndexIncludingGaia index)
    : WorldPlayer(result, stream, world, index)
{
}

// 0x7559e0
WorldPlayerComputer::WorldPlayerComputer(World *world, const WorldPlayerSettings &settings)
    : WorldPlayer(world, settings)
{
}

// 0x755aa0
ScenarioPlayerIndexNoGaia WorldPlayerComputer::getScenarioPlayerIndex()
{
    return getFirstCommPlayer().pointer->getScenarioPlayerIndex();
}

// 0x755a40 (deleting)
// The scalar deleting destructor of the compiler's destructor: the linker
// keeps this one copy for the human or co-op player and the scenario
// editor's phantom too (their code is the same).
KEPT_OUT_OF_LINE_CALLED(WorldPlayerComputer::~WorldPlayerComputer);

// 0x755ac0
void WorldPlayerComputer::resetColor()
{
    setColor(getFirstCommPlayer().pointer->getColorIndex());
}
