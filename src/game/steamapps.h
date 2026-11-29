// steamapps.h: the game's four applications on Steam (engine/steam/
// steamapp.h): the base game and the three expansions sold as DLC. The
// packages of the game (game/dlc/dlcpackage.h) list which of them unlock
// each.
//
// Original path: not known; game/steamapps.cpp is provisional. The objects'
// names are ours, chosen to sort as their static initialisers do.

#pragma once

#include "engine/steam/steamapp.h"

// The base game, Steam application 221380 ("BASEGAME", 0xaf37e0).
extern SteamApp g_steamAppBaseGame;
// The Forgotten, 239550 ("DLC1", 0xaf3868).
extern SteamApp g_steamAppDlc1;
// The African Kingdoms, 355950 ("DLC2", 0xaf38f0).
extern SteamApp g_steamAppDlc2;
// Rise of the Rajas, 488060 ("DLC3", 0xaf3978).
extern SteamApp g_steamAppDlc3;
