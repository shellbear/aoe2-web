// modmanager.h: the mods the game takes its files from (ModManager).
//
// Original path: not known; modmanager.h, among the files directly under the
// source tree where the class's code lies (modmanager.cpp), is provisional.
// The class itself is declared in src/Decomp/Placeholders.h with what is known
// of it, and replaced in the browser (no mods, platform/web/subsystems.cpp).
// Only the function that adds its command-line category is declared here.

#pragma once

class CommandLine;

// Adds the category "ModManager" to the command line (0x7ce410).
void installModManagerOptions(CommandLine *commandLine);
