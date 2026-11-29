// randommapscriptcontroller.h: the game's controller of a random map's
// script (TRIBE_RMM_Script_Controller, by RTTI; randommapscriptcontrollerbase.h
// under it): it overrides four of the base's slots.
//
// Original path: game/randommap/randommapscriptcontroller.cpp, the path the
// file's checks pass (0x602b20 and on). The header's name is assumed. The
// class name is from RTTI (vtable 0x9cc4bc); every other name is ours.
// Partly reconstructed: the constructor, the players' places.

#pragma once

#include "engine/filesystem/filepath.h"
#include "game/randommap/randommapscriptcontrollerbase.h"

// 0x40020 bytes, no members of its own. Slot 0 is the deleting destructor
// (0x602ac0); its destructor is the base's.
class TRIBE_RMM_Script_Controller : public RGE_RMM_Script_Controller {
public:
    // 0x602a60
    TRIBE_RMM_Script_Controller(const FilePath &scriptFile);
    // addCommands is declared first so that it is the class's key function;
    // overrides keep the base's slot order whatever theirs.
    void addCommands() override;        // 0x603550
    bool doPlayerPositioning(int *teams, int teamCount) override; // 0x602f30
    // 0x603500: the base's; a create_terrain of the terrain 1 is flat
    // only.
    bool readTerrainGeneration(RMM_Script_Name *command) override;

    // 0x602b20 and 0x602d50: the places of the players' lands along the
    // ring (`where`, by land; 0 to `ring`), the players taken in `order`
    // (1 to 8): each team together, or the players one after the other.
    void placeTeamsTogether(int *where, int *order, int ring, int players, int teamCount);
    void placePlayersInOrder(int *where, int *order, int ring, int players);
};
