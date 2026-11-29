// steam_com_matchmaking.h: the lobbies of multiplayer games, through Steam
// (TComm_Matchmaking_Steam, by RTTI). Partly reconstructed: only the function
// that adds its command-line options.
//
// Original path: not known; game/comm/providers/steam/steam_com_matchmaking.h
// is provisional.

#pragma once

class CommandLine;

// Adds the category of the matchmaking's options to the command line
// (0x5b6300).
void installSteamMatchmakingOptions(CommandLine *commandLine);
