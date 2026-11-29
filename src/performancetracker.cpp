// performancetracker.cpp: PerformanceTracker (performancetracker.h), which
// runs a script of games and measures how long their updates take. Partly
// reconstructed: only its command-line options: the category
// "PerformanceTracker", its one option and the function that adds the
// category, which Engine::create calls twenty-second.
//
// Original path: not known (provisional). The file lies among the files
// directly under the source tree, between launchlevel.cpp and synclogger.cpp,
// and runs from 0x761010 to 0x762d60. It starts with an instance of a template
// (0x761010, std::vector's _Emplace_reallocate for elements of 0x80 bytes),
// where the order of decorated names starts over after the file of
// PaletteResource (to 0x760e70), and at 0x762d60 PlayerMapInfo's constructor
// starts the next file. The game drives the tracker from Game's code:
// 0x761220 makes it (called at 0x62c5e1), 0x761a10 reads the script the
// option names (0x62d234), 0x7617b0 to 0x761900 and 0x762cc0 run in the game's
// loop (0x635b62 and on). Its static initialisers are 481 and 482 (0x424c90,
// 0x424d50), and its data runs from the category (0xaf5330) to the end of its
// option (0xaf53e8).
//
// The adder's name is ours. It lies after 0x761a10 (which reads the script)
// and in front of 0x761ef0 and 0x761f00 (which return the tracker's first and
// second bytes, two flags): 15 of the file's functions lie in front of it and
// 7 after it, and none of their names is known.
// The name takes the form all the adders take: in BaseWorld's and World's
// files the adder sorts between the methods init_sprites and loadDatFile
// (game/baseworld.cpp), where no name starting "add" can.
//
// Not reconstructed yet: everything else from 0x761010 to 0x762d60. Among it,
// 0x7619a0 returns a copy of a String option's value (m_value, at +0x44): a
// member of the option classes that commandline.h does not declare yet, called
// once, at 0x7623fd with this file's option.

#include "performancetracker.h"

#include "engine/core/commandline.h"

// 0x424c90 (static initialiser 481)
// The option RUN_PERFORMANCE_TRACKER=<script>. The tracker reads it where it
// needs it, in functions not reconstructed yet: 0x761a10 its m_set and
// m_value, 0x7623a0 its value through 0x7619a0. The names are ours; they sort
// as the static initialisers' addresses do (the compiler emits a file's
// initialisers, ??__E<name>, in the order of their names).
static CommandLineCategory s_commandLineOptions("PerformanceTracker");   // 0xaf5330
// 0x424d50 (static initialiser 482)
static StringCommandLineHandler s_runPerformanceTracker(&s_commandLineOptions, "RUN_PERFORMANCE_TRACKER",
                                                        "Run performance tracker using the specified script");   // 0xaf5370

// 0x761ed0
void installPerformanceTrackerOptions(CommandLine *commandLine)
{
    commandLine->addCategory(&s_commandLineOptions);
}
