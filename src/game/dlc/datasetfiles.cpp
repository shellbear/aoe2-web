// datasetfiles.cpp: the files of a kind a data set's content has
// (datasetfiles.h).
//
// Original path: not known (provisional). The file's span is not settled:
// the functions here lie from 0x5dfaa0 to 0x5e03b0, in front of
// game/filetypes/gamefileextension.cpp (0x5e03b0); the functions
// from 0x5df090 in front are not identified and not written.
//
// Written here: the file of a name with a kind's extensions (0x5dfaa0), the
// files of a kind (0x5dfdb0), the path of a data set's file by its name
// (0x5dff60, which the AI's scripts' 0x4a43e0 and the scenarios' AI rules
// call), whether a kind may lie in the archives, and the file of a name as
// it is (0x5e01a0).

#include "game/dlc/datasetfiles.h"

#include <vector>

#include "Decomp/Placeholders.h"
#include "engine/filesystem.h"
#include "engine/filesystem/pathutils.h"
#include "engine/filesystem/storagepoint.h"
#include "engine/resource/resourcemanager.h"
#include "engine/strings/strings.h"
#include "game/dlc/gamedataset.h"

// 0x5dfaa0
// In ehstates.py the executable's vector state 1 is set again at
// each way out (its destructor expanded there). The vector held by a const
// reference to the returned temporary: 0.850, not kept. The vector's type is
// shared with gamedataset.h's members (the single-site rule).
// 0.88: the calls, tests and stores follow the executable's in order; the
// executable inlines the vector's destructor at the two ways out (the match
// of the first loop and the empty result share one, the found file of the
// second loop has its own), where the compiler here calls it once at a
// joined exit (the compiler's inlining of a library call; a find_if for the
// first loop does worse).
String findFileWithExtensions(const String &name, unsigned int kind, StoragePoint point, const GameDataSet *dataSet)
{
    String extension = GetExtension(name);
    std::vector<const char *> extensions = dataSet->m_extensions.getAllExtensions(kind);
    for (const char *candidate : extensions) {
        if (extension.EqualsNoCase(candidate))
            return findFile(name, kind, point, dataSet);
    }
    for (const char *candidate : extensions) {
        String fileName("%s%s", name.cString(), candidate);
        String found = findFile(fileName, kind, point, dataSet);
        if (found.Length() != 0)
            return found;
    }
    return String();
}

// 0x5dfdb0
void findDataSetFiles(unsigned int kind, StoragePoint point, const GameDataSet *dataSet,
                      std::vector<TFileInfo> *found, FindFlags flags)
{
    bool archived = isArchivedKind(kind);
    String pattern("*%s", dataSet->m_extensions.getExtension(kind));
    g_fileSystem->FindAllMatchingFiles(pattern.cString(), point, found, flags);
    flags = static_cast<FindFlags>(flags | 0x100);
    if (archived)
        g_fileSystem->FindAllMatchingFiles(pattern.cString(), StoragePoint::DRS, found, flags);
    for (const char *alternative : dataSet->m_extensions.getAlternatives(kind)) {
        String extension(alternative);
        pattern = "*";
        pattern += extension;
        g_fileSystem->FindAllMatchingFiles(pattern.cString(), point, found, flags);
        if (archived)
            g_fileSystem->FindAllMatchingFiles(pattern.cString(), StoragePoint::DRS, found, flags);
    }
}

// 0x5dff60
String findDataSetFile(const String &name, unsigned int kind, StoragePoint point, const GameDataSet *dataSet)
{
    static String s_path;
    s_path.Clear(false);
    bool archived = isArchivedKind(kind);
    String fileName = findFileWithExtensions(name, kind, point, dataSet);
    if (fileName.Length() > 0) {
        s_path = g_modManager->getFilePath(point, fileName, 0);
        if (g_fileSystem->FileExists(s_path.cString(), StoragePoint::NONE))
            return s_path;
    }
    if (archived) {
        if (gResourceManager.GetPathOnDisk(fileName, &s_path) &&
            g_fileSystem->FileExists(s_path.cString(), StoragePoint::NONE))
            return s_path;
        s_path = g_modManager->getFilePath(StoragePoint::DRS, fileName, 0);
        if (g_fileSystem->FileExists(s_path.cString(), StoragePoint::NONE))
            return s_path;
    }
    s_path.Clear(false);
    return s_path;
}

// 0x5e0190
bool isArchivedKind(unsigned int kind)
{
    return kind <= DataSetFileExtensions::AI_PERSONALITY;
}

// 0x5e01a0
// 0.94: the calls, tests and stores follow the executable's; the executable
// has one exception state more (its first, set on entry before any object
// is made, with a second return-value flag) and keeps the data set in a
// register from the start: the frame's bookkeeping only.
String findFile(const String &name, unsigned int kind, StoragePoint point, const GameDataSet *dataSet)
{
    if (g_fileSystem->FileExists(name.cString(), point))
        return name;
    if (isArchivedKind(kind)) {
        String path;
        if (gResourceManager.GetPath(name, &path))
            return name;
        String inFolder("%s\\%s", dataSet->m_dataFolder, name);
        if (g_fileSystem->FileExists(inFolder.cString(), StoragePoint::DRS))
            return inFolder;
    }
    return String();
}
