// timesincelastcall.cpp: RGE_TimeSinceLastCall (timesincelastcall.h), which
// measures the time between the calls of something, keeps the last hundred
// and can log them. Partly reconstructed: only its command-line options: the
// category "RGE_TimeSinceLastCall", its one option and the function that adds
// the category, which Engine::create calls tenth.
//
// Original path: not known (provisional). The file lies among the files
// directly under the source tree, between pathsys.cpp and command.cpp, and
// runs from 0x804a10 to 0x804c40. It starts with the class's constructor
// (0x804a10), where the order of decorated names starts over: in front of it
// the inline memcpy_s of the C runtime's headers (0x804970, `_memcpy_s`, which
// sorts after the `?` names) ends the file before. Then come the destructor
// (0x804a70), four methods (0x804ac0, 0x804ad0, 0x804b30, 0x804c10) and the
// function that adds the category, the file's last: command.cpp starts at
// 0x804c40. Its static initialisers are 525 and 526 (0x425d20, 0x425de0), and
// its data runs from the category (0xdda010) to the end of its option
// (0xdda0c0).
//
// The adder's name is ours. Its place says only that the original's sorts
// after the names of the class's four methods, which are not known.
// The name takes the form all the adders take: in BaseWorld's and World's
// files the adder sorts between the methods init_sprites and loadDatFile
// (game/baseworld.cpp), where no name starting "add" can.
//
// Not reconstructed yet: the class, which the communications use (0x5abb53
// and on): 0x804a10 the constructor, 0x804a70 the destructor (closes the log
// file), 0x804ac0 the time since the last call, 0x804ad0 the average of the
// last calls, 0x804b30 the call itself (records the time since the last one
// and logs it), 0x804c10 starts the clock again.

#include "timesincelastcall.h"

#include "engine/core/commandline.h"

// 0x425d20 (static initialiser 525)
// The option TSLC, which logs the times to logs\aoetslc.txt. Nothing in this
// build reads it: only its static initialiser writes its m_set. The names are
// ours; they sort as the static initialisers' addresses do (the compiler emits
// a file's initialisers, ??__E<name>, in the order of their names).
static CommandLineCategory s_commandLineOptions("RGE_TimeSinceLastCall");   // 0xdda010
// 0x425de0 (static initialiser 526)
static FlagCommandLineHandler s_tslc(&s_commandLineOptions, "TSLC",
                                     "Log RGE_TimeSinceLastCall to logs\\aoetslc.txt");   // 0xdda050

// 0x804c20
void installTimeSinceLastCallOptions(CommandLine *commandLine)
{
    commandLine->addCategory(&s_commandLineOptions);
}
