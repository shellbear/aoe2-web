// fileupgrade.h: the upgrade of the files an older version of the game left
// in a folder: the player's profiles and hotkeys move from "SaveGame" to
// "Profiles", and multiplayer replays saved with the extension of a saved
// game get the one of a replay. Each step is a task of the developers'
// tools (ToolTask, by RTTI); the engine runs the upgrade on the game's
// folder before it loads the profiles (Engine::createContent), and the
// regression tests run it on a copy of their saved games.
//
// Original path: not known; game/filetypes/fileupgrade.h is provisional.
// ToolTask, MoveFiles and FixMultiPlayerReplayFileExtensions are named by
// RTTI; FileUpgrade, ToolTaskOptions and every member name are ours.

#pragma once

#include <stddef.h>

#include <string>
#include <utility>
#include <vector>

#include "engine/core/refcounted.h"
#include "engine/result.h"
#include "engine/strings/strings.h"

class FilePath;
class LogProxy;

// What a task works on: where it reports, and the folder of the game's
// files. A class: /sdl zeroes it before its constructor runs.
class ToolTaskOptions {
public:
    ToolTaskOptions(LogProxy *log, String directory) : unk_0x0(0), log(log), directory(directory) {}

    int unk_0x0;            // +0x0
    LogProxy *log;          // +0x4
    String directory;       // +0x8
};

// A step of the developers' tools (ToolTask, by RTTI; 8 bytes). Its own file
// is not known: its virtual table is emitted by fileupgrade.cpp, the first
// file that makes one. The destructor's body is empty, as the inlined
// constructors keep its state.
class ToolTask : public RefCounted {
public:
    // Slot 1: the deleting destructor, folded with others (0x433110).
    virtual ~ToolTask() {}
    // Runs the task; false when it failed.
    virtual bool run(const ToolTaskOptions &options) = 0;          // slot 2
    // The task's name, for the reports.
    virtual std::string getName() const = 0;                       // slot 3
};

// Defined in movefiles.cpp.

// Moves the files of a folder that match a pattern to another folder
// (MoveFiles, by RTTI; 0x2c bytes). Its file is the developers' tools'
// (0x778c30 to 0x779470, beside RegressionTest's), outside the code
// decomp/scope.tsv puts in scope.
class MoveFiles : public ToolTask {
public:
    MoveFiles(const String &from, const String &pattern, const String &to);   // 0x778c30
    // Slot 1 is the deleting destructor (0x778d00).
    bool run(const ToolTaskOptions &options) override;                         // slot 2, 0x778f50
    std::string getName() const override;                                      // slot 3, 0x778d90

    String m_from;          // +0x8
    String m_pattern;       // +0x14
    String m_to;            // +0x20
};

// Defined in game/filetypes/fixmultiplayerreplayfileextensions.cpp.

// Gives the multiplayer replays saved as ".msx" and ".msx2" in the folder's
// "SaveGame" the extensions of a replay, ".mgx" and ".mgx2", when they read
// as replays (FixMultiPlayerReplayFileExtensions, by RTTI; 8 bytes). The
// constructor is inline (FileUpgrade::run expands it).
class FixMultiPlayerReplayFileExtensions : public ToolTask {
public:
    // Slot 1 is the deleting destructor, folded with others (0x475850).
    bool run(const ToolTaskOptions &options) override;                         // slot 2, 0x5ee850
    std::string getName() const override;                                      // slot 3, 0x5ee7e0

    // Fixes one file: reads it as a multiplayer saved game and, when that
    // fails, gives it the second extension and reads it as a replay; fails
    // when neither reads.
    Result fixFile(const ToolTaskOptions &options, const std::pair<String, String> &extensions,
                   const FilePath &path);                                       // 0x5ede00
    // Fixes each file of the first extension.
    Result fixFiles(const ToolTaskOptions &options, const std::pair<String, String> &extensions); // 0x5ee3c0
};

// Defined in game/filetypes/fileupgrade.cpp.

// Upgrades the files of a folder (class name not known; it has no data).
class FileUpgrade {
public:
    // Makes the tasks and runs them.
    Result run(const ToolTaskOptions &options);                                 // 0x5ed3d0
    // Runs the tasks in order until one fails ("Failed to run %s").
    Result runTasks(const ToolTaskOptions &options, const std::vector<ref_ptr<ToolTask>> &tasks); // 0x5ed9b0
};

#if AOE2_LAYOUT_CHECKS
static_assert(offsetof(ToolTaskOptions, log) == 0x4, "");
static_assert(offsetof(ToolTaskOptions, directory) == 0x8, "");
static_assert(sizeof(ToolTaskOptions) == 0x14, "");
static_assert(sizeof(ToolTask) == 0x8, "");
static_assert(offsetof(MoveFiles, m_from) == 0x8, "");
static_assert(offsetof(MoveFiles, m_to) == 0x20, "");
static_assert(sizeof(MoveFiles) == 0x2c, "");
static_assert(sizeof(FixMultiPlayerReplayFileExtensions) == 0x8, "");
#endif
