// timesincelastcall.h: RGE_TimeSinceLastCall, which measures the time between
// the calls of something and can log it to logs\aoetslc.txt.
//
// Original path: not known; timesincelastcall.h, among the files directly
// under the source tree where the class's code lies (timesincelastcall.cpp),
// is provisional. The class name is the one its command-line category takes.
// Only the function that adds the category is declared: the class is not
// reconstructed yet.

#pragma once

class CommandLine;

// Adds the category "RGE_TimeSinceLastCall" to the command line (0x804c20).
void installTimeSinceLastCallOptions(CommandLine *commandLine);
