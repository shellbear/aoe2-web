// worldplayerscenarioeditorphantom.cpp: see worldplayerscenarioeditorphantom.h.

#include "game/world.h"
#include "game/world/worldplayerscenarioeditorphantom.h"

// 0x759780
WorldPlayerScenarioEditorPhantom::WorldPlayerScenarioEditorPhantom(Result *result, Stream *stream, World *world, WorldPlayerIndexIncludingGaia index)
    : WorldPlayer(result, stream, world, index)
{
}

// 0x759800
WorldPlayerScenarioEditorPhantom::WorldPlayerScenarioEditorPhantom(World *world, const WorldPlayerSettings &settings)
    : WorldPlayer(world, settings)
{
}

// 0x759860
ScenarioPlayerIndexNoGaia WorldPlayerScenarioEditorPhantom::getScenarioPlayerIndex()
{
    return ScenarioPlayerIndexNoGaia(m_index - 1);
}

// 0x759880
void WorldPlayerScenarioEditorPhantom::resetColor()
{
    setColor(m_index - 1);
}
