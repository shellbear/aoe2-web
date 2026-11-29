// fileupgrade.cpp: the upgrade of an older version's files
// (fileupgrade.h).
//
// Original path: not known; game/filetypes/fileupgrade.cpp is provisional.
// The file runs from 0x5ed3d0 to 0x5edac0. The compiler emits a file's
// functions in the order of their decorated names, templates (`??$`) first:
// the template behind runTasks (0x5edac0, a member template of LogProxy)
// starts that order again, so the tasks' file starts there
// (game/filetypes/fixmultiplayerreplayfileextensions.cpp). In front lie
// 0x5ed370 and 0x5ed390, the constructor and destructor of a lock of the
// comm handler kept out of line (0x57ec60 locks, 0x57f060 unlocks; the
// interface's 0x67b00c and 0x67b623 use them), of this file (as `??0` and
// `??1` they would sort in front of run) or of the one before. Its data:
// ToolTask's and FixMultiPlayerReplayFileExtensions' virtual tables
// (0x9ca940, 0x9ca954), which the compiler emits with the constructors
// run expands, then the texts (0x9ca964 to 0x9ca99c), runTasks' first: the
// source defined runTasks before run.

#include "game/filetypes/fileupgrade.h"

#include <vector>

#include "engine/core/refcounted.h"
#include "engine/result.h"
#include "engine/strings/strings.h"

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

// 0x5ed3d0
// The profiles (Player.nfp) and the hotkeys (player*.hki) move from the
// saved games' folder to the profiles'. Same 0.93: the binary copies the
// failed Result with Result's copy constructor expanded in place, which
// engine/result.h keeps out of line (it says why).
Result FileUpgrade::run(const ToolTaskOptions &options)
{
    std::vector<ref_ptr<ToolTask>> tasks;
    String saveGames("%s\\SaveGame", options.directory.cString());
    String profiles("%s\\Profiles", options.directory.cString());
    tasks.push_back(new MoveFiles(saveGames, "Player.nfp", profiles));
    tasks.push_back(new MoveFiles(saveGames, "player*.hki", profiles));
    tasks.push_back(new FixMultiPlayerReplayFileExtensions());
    RESULT_CHECK(runTasks(options, tasks));
    return Result();
}

// 0x5ed9b0
Result FileUpgrade::runTasks(const ToolTaskOptions &options, const std::vector<ref_ptr<ToolTask>> &tasks)
{
    for (const ref_ptr<ToolTask> &task : tasks) {
        if (!task.pointer->run(options))
            return Result(0, "", 0, "Failed to run %s", task.pointer->getName().c_str());
    }
    return Result();
}
