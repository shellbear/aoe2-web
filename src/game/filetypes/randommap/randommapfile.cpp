// randommapfile.cpp: see randommapfile.h. Partly reconstructed: the
// constructor and the maps with their scenarios.
//
// The file runs from 0x5e1aa0 to about 0x5e2a20, where the extensions'
// file starts. In it: the constructor (0x5e1aa0), the deleting destructor
// (0x5e1d10), the maps with their scenarios (0x5e1ef0) and functions that read a script's header and its settings
// (0x5e1c80, 0x5e1d70 to 0x5e2890), which nothing reached yet calls. Its
// data: the description (0xaad978) and the kind (0xaf2720).

#include "game/filetypes/randommap/randommapfile.h"

#include "engine/core/refcounted.h"
#include "engine/filesystem.h"
#include "engine/filesystem/pathutils.h"
#include "engine/reflect/pending.h"
#include "game/dlc/dlcpackage.h"
#include "game/dlc/gamedataset.h"
#include "game/filetypes/gamefileextension.h"
#include "game/filetypes/randommap/randommapfileextension.h"
#include "game/filetypes/scenario/scenariofiletype.h"
#include "keptoutofline.h"
#include "game/settings/gameoptions.h"

// Defined here.

// 0x41cd40 (static initialiser 304)
ref_ptr<RandomMapFileType> g_randomMapFileType;

// 0x41cd50 (static initialiser 303)
// The kind's description (0xaad978).
static const LocalizedString s_description("IDS_FILE_TYPE_DESCRIPTION_RMS");

// 0x5e1aa0
// The extensions put themselves in the kind's list.
RandomMapFileType::RandomMapFileType() : GameFileType(s_description)
{
    setDefaultExtension(new RmsExtension_Rms(this));
    new RmsExtension_Rms2(this);
    new RmsExtension_Def(this);
    new RmsExtension_Inc(this);
}

// 0x5e1d10 (deleting)
// The scalar deleting destructor of the compiler's destructor (implicit,
// lever ec): the base's destructor called, nothing of its own. The linker
// folded the scenarios' and the saved games' kinds' to this one.
KEPT_OUT_OF_LINE_CALLED(RandomMapFileType::~RandomMapFileType);

// 0x5e1ef0
// 0.87 since this file sees DlcOptions (findScriptInExtension reads it):
// with any inline function that copies its packages' vector in the file
// (its constructor), this build lays this function's releases out
// differently (1.000 without). The original file reads DlcOptions too, so
// the cause is not found yet. The scenario as a cleared
// one-element array (lever ag): 0.865, not kept.
// A map whose scenario cannot be found keeps none: the result is let go.
std::vector<std::pair<ref_ptr<GameFileInfo>, ref_ptr<GameFileInfo>>> RandomMapFileType::findMapsWithScenarios(int kind)
{
    std::vector<std::pair<ref_ptr<GameFileInfo>, ref_ptr<GameFileInfo>>> maps;
    std::vector<ref_ptr<GameFileInfo>> files = findFiles(kind);
    for (ref_ptr<GameFileInfo> file : files) {
        ref_ptr<GameFileInfo> scenario;
        Result result =
            g_scenarioFileType.pointer->findScenarioOfMap(&scenario, file.pointer->m_path, DlcPackage::GetAll(kind));
        result.inspected = true;
        maps.emplace_back(file, scenario);
    }
    return maps;
}

// 0x5e21e0
// A name with an extension is looked for with that one, else with each of
// the kind's extensions in turn.
// The found extension as a cleared one-element array
// (lever ag), 0.941 against 0.940, not kept.
Result RandomMapFileType::findScriptFile(const DlcOptions *options, const char *name, FilePath *path)
{
    if (name == NULL || *name == '\0')
        return Result("", 0, "Empty rms script name");
    String extension = GetExtension(String(name));
    if (extension.Length() != 0) {
        ref_ptr<GameFileExtension> found;
        Result result = FindExtension(extension, &found);
        if (result)
            return findScriptInExtension(options, GetBaseName(String(name)).cString(), path, found);
    }
    for (const ref_ptr<GameFileExtension> &each : m_extensions) {
        const Result result = findScriptInExtension(options, name, path, each);
        if (result)
            return result;
    }
    return Result(0, "", 0, "No such map script: '%s'\n", name);
}

// 0x5e24f0
// 0.78: the calls, their arguments, the tests and the one shared error
// return follow the executable's (the data set's answer read as a
// bool, the path's name assigned a copy, the error written once);
// the executable keeps the data set's answer and the file's information in
// one frame slot and its path 4 bytes lower: frame layout only.
// 0.868 with the information as a one-element array made from NULL
// and cleared again, as the executable clears its slot twice (lever ag).
// The file of the name and the extension: the data set's (GameDataSet's
// findFile) or the random maps' storage point's; the script is taken when
// the content has every package its information needs.
Result findScriptInExtension(const DlcOptions *options, const char *name, FilePath *path,
                             const ref_ptr<GameFileExtension> &extension)
{
    String fileName("%s%s", name, extension.pointer->m_extension.cString());
    FilePath found;
    const bool inDataSet = options->m_dataSet.pointer->findFile(fileName, &found);
    bool exists = false;
    if (!inDataSet) {
        found.m_storagePoint = StoragePoint::RANDOM_MAP_SCRIPTS;
        found.m_fileName = String(fileName);
        exists = g_fileSystem->FileExists(found);
    }
    if (inDataSet || exists) {
        ref_ptr<GameFileInfo> info[1] = {NULL};
        info[0] = NULL;
        const Result result = extension.pointer->readFileInfo(found, &info[0]);
        if (!result)
            return result;
        if (DlcPackage::providesAll(options->m_packages, info[0].pointer->m_packages)) {
            *path = static_cast<FilePath &&>(found);
            return Result();
        }
    }
    return Result(0, "", 0, "Can't find rmsScript: '%s'", fileName.cString());
}
