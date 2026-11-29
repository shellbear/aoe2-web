// steam_com_stats.h: the player's statistics and achievements, through Steam
// (TComm_Stats_Steam, by RTTI). Partly reconstructed: only the function that
// adds its command-line options.
//
// Original path: not known; game/comm/providers/steam/steam_com_stats.h is
// provisional.

#pragma once

class CommandLine;

// Adds the category of the statistics' options to the command line
// (0x5c1f80).
void installSteamStatsOptions(CommandLine *commandLine);
