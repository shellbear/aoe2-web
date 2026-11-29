// steamapps.cpp: the game's four applications on Steam (steamapps.h).
//
// Original path: not known; game/steamapps.cpp is provisional. The file
// holds nothing but the four objects: their static initialisers are the
// 407th to the 410th (0x422190 to 0x422220), between game/game.cpp's
// (387 to 406) and the 411th, of the campaign menu's screen, and their data
// (0xaf37e0 to 0xaf3a00, 0x88 bytes each) lies between game.cpp's options
// and that screen's. The initialisers call SteamApp's constructor (0x46fa20)
// and register each object's destructor, which expands SteamApp's inline
// one (0x9a98a0, 0x9a9930, 0x9a99c0, 0x9a9a50). The compiler emits a file's
// initialisers in the order of their decorated names, and the names here
// are chosen to fall in the order of the objects. No function of this file
// reads the objects: game/dlc/gameversionmanager.cpp gives them to the
// packages, the interface asks the second expansion's (0x6d7686, 0x6dcfd0).

#include "game/steamapps.h"

#include "engine/steam/steamapp.h"

// 0x422190 (static initialiser 407)
SteamApp g_steamAppBaseGame(221380, "BASEGAME", 0);
// 0x4221c0 (static initialiser 408)
SteamApp g_steamAppDlc1(239550, "DLC1", 0);
// 0x4221f0 (static initialiser 409)
SteamApp g_steamAppDlc2(355950, "DLC2", 0);
// 0x422220 (static initialiser 410)
SteamApp g_steamAppDlc3(488060, "DLC3", 0);
