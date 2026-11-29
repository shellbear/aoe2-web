// worldplayerhumanorcoop.h: a player one human, or several in co-op, plays
// (WorldPlayerHumanOrCoop, by RTTI), derived from WorldPlayer
// (game/world/worldplayer.h); its factory makes it
// (game/world/worldplayerfactory.h).
//
// Original path: not known; game/world/worldplayerhumanorcoop.cpp is
// provisional (after the class; its code runs from about 0x759610 to
// 0x759780). It adds no members (0x270c bytes); its deleting destructor is
// the computer player's copy (0x755a40, the compiler's). Partly
// reconstructed: the constructor the factory calls and the two slots of its
// own, and its constructor from a saved game (0x759610).

#pragma once

#include "game/world/worldplayer.h"

class WorldPlayerHumanOrCoop : public WorldPlayer {
public:
    // 0x759610: read back from a saved game by its factory
    // (WorldPlayerFactoryT's slot 0): WorldPlayer's load, nothing of its own.
    WorldPlayerHumanOrCoop(Result *result, Stream *stream, World *world, WorldPlayerIndexIncludingGaia index);
    // 0x759690
    WorldPlayerHumanOrCoop(World *world, const WorldPlayerSettings &settings);

    // Its first comm player's place and colour.
    ScenarioPlayerIndexNoGaia getScenarioPlayerIndex() override;   // slot 85, 0x7596f0
    void resetColor() override;                                    // slot 84, 0x759730
};
