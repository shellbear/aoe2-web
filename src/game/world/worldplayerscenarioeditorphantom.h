// worldplayerscenarioeditorphantom.h: a player of the scenario editor that
// nobody plays (WorldPlayerScenarioEditorPhantom, by RTTI), derived from
// WorldPlayer (game/world/worldplayer.h); its factory makes it
// (game/world/worldplayerfactory.h).
//
// Original path: not known; game/world/worldplayerscenarioeditorphantom.cpp
// is provisional (after the class; its code runs from about 0x759780 to
// 0x759890). It adds no members (0x270c bytes); its deleting destructor is
// the computer player's copy (0x755a40, the compiler's). Partly
// reconstructed: the constructor the factory calls and the two slots of its
// own, and its constructor from a saved game (0x759780).

#pragma once

#include "game/world/worldplayer.h"

class WorldPlayerScenarioEditorPhantom : public WorldPlayer {
public:
    // 0x759780: read back from a saved game by its factory
    // (WorldPlayerFactoryT's slot 0): WorldPlayer's load, nothing of its own.
    WorldPlayerScenarioEditorPhantom(Result *result, Stream *stream, World *world, WorldPlayerIndexIncludingGaia index);
    // 0x759800
    WorldPlayerScenarioEditorPhantom(World *world, const WorldPlayerSettings &settings);

    // Its index less one: the place and the colour of its number.
    ScenarioPlayerIndexNoGaia getScenarioPlayerIndex() override;   // slot 85, 0x759860
    void resetColor() override;                                    // slot 84, 0x759880
};
