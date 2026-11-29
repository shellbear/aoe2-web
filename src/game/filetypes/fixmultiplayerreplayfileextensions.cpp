// fixmultiplayerreplayfileextensions.cpp: the task of the upgrade that gives
// multiplayer replays saved as saved games the extensions of a replay
// (FixMultiPlayerReplayFileExtensions, game/filetypes/fileupgrade.h).
// Reconstructed.
//
// Original path: not known; the name is provisional, after the class. The
// file runs from 0x5edac0 to 0x5eeb90, where
// game/programmode/movieprogrammode.cpp starts. The compiler emits a file's
// functions in the order of their decorated names: the templates first
// (0x5edac0 to 0x5edc50), then the standard library's `?_Tidy` (0x5edd80)
// and the class's members, whose names here are chosen to sort as they lie
// (fixFile, fixFiles, getName, run). Its texts lie from 0x9ca9a8 to 0x9caa60.
//
// Not written here, as they come from templates:
//   0x5edac0               LogProxy::Log's instance for a text (defined
//                          here; formatString's code is 0x443200), which
//                          fixFile's report of a fixed file ("Success...
//                          Recovered badly named replay file: %s\n")
//                          instantiates. Its name sorts in front of
//                          `_Range_construct_or_tidy`, so it has a capital
//                          initial
//   0x5edb40               std::vector<std::pair<String, String>>::
//                          _Range_construct_or_tidy, which the constructor
//                          from an initializer list instantiates, and
//   0x5edc50               its _Ucopy (GameOptions' file shares both)
//   0x5edd80               the vector's _Tidy

// formatString's _snprintf.
#define _CRT_SECURE_NO_WARNINGS

#include "game/filetypes/fileupgrade.h"

#include <string>
#include <utility>
#include <vector>

#include "engine/core/log.h"
#include "engine/localization/common/keyvaluefileparser.h"
#include "engine/filesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/result.h"
#include "engine/strings/strings.h"
#include "game/filetypes/savegame/multiplayersavegamefiletype.h"
#include "game/filetypes/savegame/savegamefileextension.h"
#include "game/filetypes/savegame/singleplayersavegamefiletype.h"

// A call whose failure is returned as it is; a success counts as inspected.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }

template <typename... Arguments>
void LogProxy::Log(const char *format, Arguments... arguments)
{
    log(formatString(format, arguments...).c_str());
}

// 0x5ede00
// 0.969 with the file's successes written
// `Result("", 0)` as the executable's were (docs/levers.md, Result's successes).
// A file that reads as a multiplayer saved game is left as it is. Else,
// reported, it gets the pair's second extension (moved, not replaced) and
// is read as a single player's saved game of that extension (a replay):
// reported when it reads, a failure naming both paths when it does not.
Result FixMultiPlayerReplayFileExtensions::fixFile(const ToolTaskOptions &options,
                                                   const std::pair<String, String> &extensions,
                                                   const FilePath &path)
{
    ref_ptr<SaveGameFileExtension> extension;
    RESULT_CHECK(g_multiPlayerSaveGameFileType.pointer->FindExtension(path.getExtension(), &extension));
    ref_ptr<GameFileInfo> info;
    Result result = extension.pointer->readFileInfo(path, &info);
    if (!result) {
        options.log->log(
            formatString("Failed to parse %s, attempting to load as replay", path.getDescription().cString()).c_str());
        FilePath target = path;
        target.setExtension(extensions.second.cString());
        RESULT_CHECK(g_fileSystem->MoveFile(path, target, false));
        ref_ptr<SaveGameFileExtension> replayExtension;
        RESULT_CHECK(g_singlePlayerSaveGameFileType.pointer->FindExtension(extensions.second, &replayExtension));
        result = replayExtension.pointer->readFileInfo(target, &info);
        if (!result)
            return Result(0, "", 0, "Not a valid replay or mp savegame file!: %s,%s", path.getDescription().cString(),
                          target.getDescription().cString());
        options.log->Log("Success...Recovered badly named replay file: %s\n", target.getDescription().cString());
        return Result("", 0);
    }
    return Result("", 0);
}

// 0x5ee3c0
// The files of "SaveGame" with the first extension (the file system's search
// with the flags 0x41), one after the other until one fails. Same 0.93: the
// binary tests the failure through a bool (setne, then test) and keeps its
// locals in other slots.
Result FixMultiPlayerReplayFileExtensions::fixFiles(const ToolTaskOptions &options,
                                                    const std::pair<String, String> &extensions)
{
    std::vector<TFileInfo> found;
    g_fileSystem->FindAllMatchingFiles(
        String("%s\\SaveGame\\*%s", options.directory.cString(), extensions.first.cString()).cString(), &found,
        (FindFlags)0x41);
    for (const TFileInfo &file : found) {
        RESULT_CHECK(fixFile(options, extensions,
                             FilePath(StoragePoint::NONE,
                                      String("%s\\SaveGame\\%s", options.directory.cString(), file.name.cString()))));
    }
    return Result("", 0);
}

// 0x5ee7e0
std::string FixMultiPlayerReplayFileExtensions::getName() const
{
    return "Fix multiplayer replay file extensions";
}

// 0x5ee850
// A failure of one extension is reported to the log, and the task goes on.
// The pairs are the saved game's extension and the replay's. 0.998: the
// executable builds each pair in place with pair's
// own constructor, copying the two texts in (String's copy constructor, the
// second text made first; ehstates.py: states 2 and 5 inside the pair):
// std::pair<String, String> from const temporaries (`static_cast<const
// String &>`). std::make_pair was called out of line and moved them.
bool FixMultiPlayerReplayFileExtensions::run(const ToolTaskOptions &options)
{
    std::vector<std::pair<String, String>> extensions = {
        std::pair<String, String>(static_cast<const String &>(String(".msx")), static_cast<const String &>(String(".mgx"))),
        std::pair<String, String>(static_cast<const String &>(String(".msx2")), static_cast<const String &>(String(".mgx2"))),
    };
    for (const std::pair<String, String> &pair : extensions) {
        Result result = fixFiles(options, pair);
        if (!result)
            options.log->log(result.description().c_str());
    }
    return true;
}
