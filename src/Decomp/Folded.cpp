// The empty functions the linker folded into one body at 0x44a090 (a single
// `ret`) that reconstructed code calls by that placeholder name. Each belongs
// to a file that is not reconstructed yet, where it will be written under its
// own name; until then the one empty body serves them all, as in the
// executable.

#include "Decomp/Placeholders.h"
#include "task.h"
#include "game/baseworld.h"

// 0x44a090
// The registration of reflected types of a part of the game that registers
// none in this build (Engine::createTypes calls it nineteenth).
void FUN_0044a090()
{
}

// 0x44a090
// The command-line options of two parts of the game that have none in this
// build (Engine::create adds them third and nineteenth).
void FUN_0044a090(CommandLine *)
{
}

// 0x44a090
// The AI scripts' actions that do nothing, of one and two arguments
// (set-author-name and the like, up-get-object-data).
void FUN_0044a090(int)
{
}

void FUN_0044a090(int, int)
{
}

// 0x44a090
// The debugging log's printf-like log (TDebuggingLog), which logs nothing in
// this build; the comm handler's queues call it.
void FUN_0044a090(TDebuggingLog *, const char *, ...)
{
}

// 0x44a090
// RGE_Task's destructor (task.h), empty. Kept out of task.cpp: where the
// compiler sees the empty body it drops the calls the task lists make to it
// before deleting a task, which the executable has.
RGE_Task::~RGE_Task()
{
}

// 0x44a090
// GroupAttackPlanner's destructor (game/baseworld.h), empty: out of baseworld.cpp
// for the same reason, ~BaseWorld calls it.
GroupAttackPlanner::~GroupAttackPlanner()
{
}
