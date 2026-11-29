// worldplayercomputer.h: a player a computer plays (WorldPlayerComputer, by
// RTTI), derived from WorldPlayer (game/world/worldplayer.h); its factory
// makes it (game/world/worldplayerfactory.h).
//
// Original path: not known; game/world/worldplayercomputer.cpp is
// provisional (after the class; its code runs from about 0x755850 to
// 0x755af0, in front of the factories'). It adds no members (0x270c bytes,
// as WorldPlayer). Its deleting destructor 0x755a40 is the compiler's: the
// linker keeps one copy for the three kinds of player of that size (the
// computer, the human or co-op and the scenario editor's phantom). Partly
// reconstructed: the constructor the factory calls and the two slots of its
// own, and its constructor from a saved game (0x755960, through
// WorldPlayer's 0x73a9f0).

#pragma once

#include "game/world/worldplayer.h"

class WorldPlayerComputer : public WorldPlayer {
public:
    // 0x755960: read back from a saved game by its factory
    // (WorldPlayerFactoryT's slot 0): WorldPlayer's load, nothing of its own.
    WorldPlayerComputer(Result *result, Stream *stream, World *world, WorldPlayerIndexIncludingGaia index);
    // 0x7559e0
    WorldPlayerComputer(World *world, const WorldPlayerSettings &settings);

    // Its first comm player's place and colour.
    ScenarioPlayerIndexNoGaia getScenarioPlayerIndex() override;   // slot 85, 0x755aa0
    void resetColor() override;                                    // slot 84, 0x755ac0
};
