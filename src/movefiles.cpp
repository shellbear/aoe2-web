// movefiles.cpp: the task of the developers' tools that moves the files of
// a folder that match a pattern to another folder (MoveFiles, declared with
// the other tasks in game/filetypes/fileupgrade.h). The upgrade of the
// player's old files runs it on the game's folder at every start
// (Engine::createContent), which finds nothing to move in a new
// installation.
//
// Original path: not known; movefiles.cpp, among the developers' tools that
// lie directly in the source directory, is provisional. The file runs from
// 0x778c30 to 0x779470: the instances of std::basic_stringbuf's members of
// the file in front end at 0x778c30, and RegressionTest's file (0x779470,
// its constructor) follows. In order of their decorated names: the
// constructor, the deleting destructor (0x778d00, the compiler's), getName
// and run. The code lies outside what decomp/scope.tsv puts in scope (the
// developers' tools), but the start of the game runs it.
//
// Not written here: 0x778d00, the deleting destructor.

// formatString's _snprintf, as the original calls it (the secure C runtime
// would warn).
#define _CRT_SECURE_NO_WARNINGS

#include "game/filetypes/fileupgrade.h"

#include <sstream>
#include <string>
#include <vector>

#include "engine/core/log.h"
#include "engine/filesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/localization/common/keyvaluefileparser.h"
#include "engine/result.h"
#include "engine/strings/strings.h"

// 0x778c30
MoveFiles::MoveFiles(const String &from, const String &pattern, const String &to)
    : m_from(from), m_pattern(pattern), m_to(to)
{
}

// 0x778d90
std::string MoveFiles::getName() const
{
    std::stringstream name;
    name << "Move Files:" << m_from.cString() << " : " << m_to.cString() << " : " << m_pattern.cString();
    return name.str();
}

// 0x778f50
// Each file of the pattern in the first folder goes to the second one, and
// the log says so; a move that fails ends the task. The source's name goes
// into its path as a String, the target's as a text, as the executable has
// them. Same 0.88: the frame's slots, and the test of the move's Result,
// which the executable makes as `failed` (setne) and this build as
// `succeeded` (sete), as in LocalizationManager::InitModStrings.
bool MoveFiles::run(const ToolTaskOptions &options)
{
    std::vector<TFileInfo> files;
    g_fileSystem->FindAllMatchingFiles(String("%s\\%s", m_from.cString(), m_pattern.cString()).cString(), &files,
                                       (FindFlags)0x41);
    for (const TFileInfo &file : files) {
        FilePath from(StoragePoint::NONE, String("%s\\%s", m_from.cString(), file.name));
        FilePath to(StoragePoint::NONE, String("%s\\%s", m_to.cString(), file.name.cString()));
        to.makeUnique();
        Result result = g_fileSystem->MoveFile(from, to, false);
        if (!result)
            return result;
        options.log->log(
            formatString("Moved file %s to %s\n", from.getDescription().cString(), to.getDescription().cString()).c_str());
    }
    return Result();
}
